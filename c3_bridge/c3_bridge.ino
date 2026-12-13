#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Preferences.h>
#include <Adafruit_NeoPixel.h>
#include "rover_link.h"
#include "arm_link.h"

// ==============================================================================
// Hardware Configuration for LOLIN C3 Mini (ESP32-C3)
// ==============================================================================

// UART0 to RP2040-Zero (GP0 TX -> C3 RX 20, GP1 RX <- C3 TX 21)
#define UART_RP_RX                  20
#define UART_RP_TX                  21
#define UART_RP_BAUD                ROVER_UART0_BAUD_DEFAULT  // 921600

// WS2812 RGB LED Strip
#define STATUS_LED_PIN              5
#define STATUS_LED_COUNT            40
#define STATUS_LED_MAX_BRIGHTNESS   70   // Hardware brightness capped at 70 (~27%)

// LED Layout Configuration:
// 0 = Continuous perimeter ring (LED 0..39 around chassis)
// 1 = Dual lateral runners (Left runner 0..19, Right runner 20..39)
#ifndef LED_LAYOUT_LATERAL_RUNNERS
#define LED_LAYOUT_LATERAL_RUNNERS  0
#endif

// Optional wheel pulse counter interrupts on GPIO 0, 1, 3, 4 (disabled by default)
#define ENABLE_C3_ENCODERS          0
#define PIN_ENC_FL                  0
#define PIN_ENC_FR                  1
#define PIN_ENC_RL                  3
#define PIN_ENC_RR                  4

// ==============================================================================
// State & Peripherals
// ==============================================================================
#define SerialRP Serial0
static uint32_t rp_raw_bytes = 0;
static uint8_t last_rp_cov = 0;
static uint8_t last_rp_cal = 0;
static uint16_t last_rp_seq = 0;
static uint16_t last_rp_t4 = 0;
Adafruit_NeoPixel strip(STATUS_LED_COUNT, STATUS_LED_PIN, NEO_GRB + NEO_KHZ800);

RoverFrameParser rp_parser;
uint8_t tx_frame_buf[ROVER_LINK_MAX_FRAME_SIZE];
uint8_t tx_cb_buf[ROVER_LINK_MAX_FRAME_SIZE];

uint8_t remoteMac[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
bool remoteKnown = false;
uint32_t lastRemoteRecvMs = 0;

// Wire-compatible 46-byte telemetry packet expected by s3_remote/rover_proto.h
typedef struct __attribute__((packed)) {
  uint8_t magic;
  uint8_t type;
  int16_t q[4];
  int16_t gyro[3];
  int16_t acc[3];
  uint16_t ultraMm;
  uint16_t tofMm[2];
  int16_t wheelMmS[4];
  int16_t posCm[2];
  uint16_t batMv;
  uint8_t calFlags;
  uint8_t magCoverage;
  uint16_t seq;
} S3TelemWirePkt;

static_assert(sizeof(RoverPkt) == 12, "RoverPkt must be 12 bytes");
static_assert(sizeof(TelemPkt) == 54, "TelemPkt must be 54 bytes");
static_assert(sizeof(S3TelemWirePkt) == 46, "S3TelemWirePkt must be 46 bytes");
static_assert(sizeof(Tof8ColPkt) == 20, "Tof8ColPkt must be 20 bytes");
static_assert(sizeof(MecanumExtPkt) == 38, "MecanumExtPkt must be 38 bytes");
static_assert(sizeof(EncoderPkt) == 17, "EncoderPkt must be 17 bytes");

// Thread-safe ESP-NOW RX queue (callback -> loop)
static constexpr uint8_t ESP_RX_Q_CAP = 16;
struct EspRxSlot {
  uint8_t mac[6];
  uint8_t len;
  uint8_t data[64];
};
static EspRxSlot esp_rx_q[ESP_RX_Q_CAP];
static volatile uint8_t esp_rx_head = 0;
static volatile uint8_t esp_rx_tail = 0;
static portMUX_TYPE esp_rx_mux = portMUX_INITIALIZER_UNLOCKED;

static uint8_t c3_home_ch = 1;
static uint8_t c3_active_ch = 1;
static uint32_t esp_rx_count = 0;
static uint32_t rp_rx_count = 0;
static uint32_t lastRpRecvMs = 0;
static const uint8_t BCAST_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static bool has_cached_s3_telem = false;
static S3TelemWirePkt cached_s3_telem = {};
static MecanumExtPkt cached_mec_ext = {
  PKT_MAGIC, PKT_TELEM_EXT, {0, 0}, {0, 0, 0, 0, 0},
  {4000, 4000, 4000, 4000, 4000, 4000, 4000, 4000},
  MODE_NORMAL, AUTO_CRUISE_CLEAR, 0, 0, 0
};
static bool has_tof8_cols = false;
static uint8_t reported_rp_mode = MODE_NORMAL;
static uint32_t last_mec_ext_send_ms = 0;
static uint32_t last_s3_telem_send_ms = 0;
static uint32_t last_esp_tx_ms = 0;

static inline bool is_rp_alive(uint32_t now_ms) {
  return (rp_rx_count > 0 && lastRpRecvMs != 0 && (now_ms - lastRpRecvMs < 1500UL));
}

static inline esp_err_t c3_esp_send(const uint8_t *dst_mac, const void *data, size_t len) {
  if (!dst_mac || !data || len == 0) return ESP_ERR_INVALID_ARG;
  esp_err_t err = esp_now_send(dst_mac, (const uint8_t *)data, len);
  if (err == ESP_OK) last_esp_tx_ms = millis();
  return err;
}

DriveMode cached_mode = MODE_NORMAL;
AutoNavState current_auto_state = AUTO_CRUISE_CLEAR;
float cached_heading = 0.0f;
bool cached_crash_prot = true;
bool cached_impact = false;

// 6-DOF Robotic Arm Telemetry & State Cache
int16_t cached_arm_cdeg[6] = {0, 2000, 3500, 1500, 0, 2000};
uint16_t cached_arm_pwm[6] = {1500, 1500, 1500, 1500, 1500, 1500};
uint8_t cached_arm_state = ARM_STATE_IDLE;
uint32_t lastArmRecvMs = 0;

// Optional encoder tick counters
#if ENABLE_C3_ENCODERS
volatile int32_t enc_counts[4] = {0, 0, 0, 0};
void IRAM_ATTR isr_enc_fl() { enc_counts[0]++; }
void IRAM_ATTR isr_enc_fr() { enc_counts[1]++; }
void IRAM_ATTR isr_enc_rl() { enc_counts[2]++; }
void IRAM_ATTR isr_enc_rr() { enc_counts[3]++; }
#endif

// Forward declarations
void handle_rp2040_frame(uint8_t msg_type, const uint8_t *payload, uint8_t len);
void update_led_state_machine(uint32_t now_ms);

void set_c3_channel(uint8_t ch) {
  if (ch < 1 || ch > 13) ch = 1;
  if (ch == c3_active_ch) return;
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);
  c3_active_ch = ch;
}

void send_s3_ack_packet(const uint8_t *dst_mac, uint8_t speed, uint16_t seq) {
  const uint32_t now_ms = millis();
  const bool rp_ok = is_rp_alive(now_ms);
  const DriveMode eff_mode = rp_ok ? (DriveMode)(reported_rp_mode % MODE_COUNT) : cached_mode;
  RoverPkt ack = {};
  ack.magic = PKT_MAGIC;
  ack.type = PKT_ACK;
  ack.mode = eff_mode;
  ack.speed = speed;
  ack.flags = (eff_mode == MODE_AUTO ? FLAG_AUTO : 0) |
              (cached_crash_prot ? 0 : FLAG_CRASH_OFF) |
              (cached_impact ? FLAG_IMPACT : 0) |
              FLAG_C3_BRIDGE |
              (rp_ok ? FLAG_RP_ALIVE : 0);
  ack.seq = seq;
  ack.arg = (int16_t)lroundf(fmodf(cached_heading + 3600.0f, 360.0f));
  ack.x = (int8_t)current_auto_state;
  c3_esp_send(dst_mac, &ack, sizeof(ack));
}

static void clear_stale_rp_cache() {
  if (!has_cached_s3_telem && !has_tof8_cols &&
      !(cached_mec_ext.flags & (FLAG_RP_ALIVE | FLAG_TOF8_OK | FLAG_IMPACT)) &&
      !cached_impact && current_auto_state == AUTO_CRUISE_CLEAR) {
    return;
  }
  has_cached_s3_telem = false;
  has_tof8_cols = false;
  cached_impact = false;
  current_auto_state = AUTO_CRUISE_CLEAR;
  reported_rp_mode = (uint8_t)cached_mode;
  memset(&cached_s3_telem, 0, sizeof(cached_s3_telem));
  memset(cached_mec_ext.usMm, 0, sizeof(cached_mec_ext.usMm));
  memset(cached_mec_ext.tofMm, 0, sizeof(cached_mec_ext.tofMm));
  for (int i = 0; i < 8; i++) cached_mec_ext.colMin[i] = 4000;
  cached_mec_ext.mode = (uint8_t)cached_mode;
  cached_mec_ext.autoState = AUTO_CRUISE_CLEAR;
  cached_mec_ext.flags &= ~(FLAG_RP_ALIVE | FLAG_TOF8_OK | FLAG_IMPACT);
}

// ==============================================================================
// ESP-NOW Receive Callback (Queue only - never block Wi-Fi task on UART/TX)
// ==============================================================================
#if ESP_ARDUINO_VERSION_MAJOR >= 3
void onEspNowRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  const uint8_t *src_mac = info ? info->src_addr : nullptr;
#else
void onEspNowRecv(const uint8_t *src_mac, const uint8_t *data, int len) {
#endif
  if (!src_mac || !data || len < 1 || len > 64) return;
  if (data[0] != PKT_MAGIC && data[0] != ARM_PKT_MAGIC) return;

  portENTER_CRITICAL_SAFE(&esp_rx_mux);
  uint8_t next = (uint8_t)((esp_rx_head + 1U) % ESP_RX_Q_CAP);
  if (next == esp_rx_tail) {
    esp_rx_tail = (uint8_t)((esp_rx_tail + 1U) % ESP_RX_Q_CAP);
  }
  memcpy(esp_rx_q[esp_rx_head].mac, src_mac, 6);
  esp_rx_q[esp_rx_head].len = (uint8_t)len;
  memcpy(esp_rx_q[esp_rx_head].data, data, (size_t)len);
  esp_rx_head = next;
  portEXIT_CRITICAL_SAFE(&esp_rx_mux);
}

void process_esp_now_rx(uint32_t now) {
  EspRxSlot slot;
  bool pending_rover_ack = false;
  uint8_t pending_ack_speed = 0;
  uint16_t pending_ack_seq = 0;

  while (true) {
    bool has_msg = false;
    portENTER_CRITICAL(&esp_rx_mux);
    if (esp_rx_tail != esp_rx_head) {
      slot = esp_rx_q[esp_rx_tail];
      esp_rx_tail = (uint8_t)((esp_rx_tail + 1U) % ESP_RX_Q_CAP);
      has_msg = true;
    }
    portEXIT_CRITICAL(&esp_rx_mux);
    if (!has_msg) break;

    const uint8_t *src_mac = slot.mac;
    const uint8_t *data = slot.data;
    const int len = slot.len;

    const bool is_rover_pkt = (len == (int)sizeof(RoverPkt) && data[0] == PKT_MAGIC &&
                               data[1] >= PKT_PING && data[1] <= PKT_CALIB);
    const bool is_arm_pkt = (data[0] == ARM_PKT_MAGIC &&
                             (len == (int)sizeof(ArmJointCmdPkt) ||
                              len == (int)sizeof(ArmCartCmdPkt) ||
                              len == (int)sizeof(ArmConfigPkt)));
    if (!is_rover_pkt && !is_arm_pkt) continue;

    esp_rx_count++;

    if (!remoteKnown || memcmp(remoteMac, src_mac, 6) != 0) {
      if (esp_now_is_peer_exist(src_mac)) esp_now_del_peer(src_mac);
      esp_now_peer_info_t peer = {};
      memcpy(peer.peer_addr, src_mac, 6);
      peer.channel = 0;
      peer.ifidx = WIFI_IF_STA;
      peer.encrypt = false;
      esp_now_add_peer(&peer);
      memcpy(remoteMac, src_mac, 6);
      remoteKnown = true;
    }
    lastRemoteRecvMs = now;

    if (c3_active_ch != c3_home_ch) {
      c3_home_ch = c3_active_ch;
      Preferences p;
      if (p.begin("c3_net", false)) {
        p.putUChar("ch", c3_home_ch);
        p.end();
      }
    }

    if (is_rover_pkt) {
      RoverPkt pkt;
      memcpy(&pkt, data, sizeof(RoverPkt));
      if (pkt.type == PKT_STOP) {
        if (cached_mode == MODE_AUTO || (pkt.mode % MODE_COUNT) == MODE_AUTO) {
          cached_mode = MODE_NORMAL;
        }
        if (reported_rp_mode == MODE_AUTO) {
          reported_rp_mode = MODE_NORMAL;
        }
      } else if (pkt.type == PKT_DRIVE || pkt.type == PKT_MODE) {
        cached_mode = (DriveMode)(pkt.mode % MODE_COUNT);
      }
      cached_crash_prot = !(pkt.flags & FLAG_CRASH_OFF);

      size_t frame_len = rover_pack_frame(MSG_ROVER_CMD, &pkt, sizeof(RoverPkt),
                                          tx_cb_buf, sizeof(tx_cb_buf));
      if (frame_len > 0 && SerialRP.availableForWrite() >= (int)frame_len) {
        SerialRP.write(tx_cb_buf, frame_len);
      }

      pending_rover_ack = true;
      pending_ack_speed = pkt.speed;
      pending_ack_seq = pkt.seq;
    } else if (is_arm_pkt) {
      lastArmRecvMs = now;
      cached_arm_state = ARM_STATE_MOVING;

      if (len == (int)sizeof(ArmJointCmdPkt)) {
        const ArmJointCmdPkt *aj = (const ArmJointCmdPkt *)data;
        for (int i = 0; i < 6; i++) {
          cached_arm_cdeg[i] = aj->target_cdeg[i];
          cached_arm_pwm[i] = constrain(1500 + (aj->target_cdeg[i] * 10) / 9, 500, 2500);
        }
        size_t fLen = arm_encode_frame(ARM_MSG_JOINT_CMD, aj, sizeof(ArmJointCmdPkt), tx_cb_buf);
        if (fLen > 0 && SerialRP.availableForWrite() >= (int)fLen) {
          SerialRP.write(tx_cb_buf, fLen);
        }
      } else if (len == (int)sizeof(ArmCartCmdPkt)) {
        const ArmCartCmdPkt *ac = (const ArmCartCmdPkt *)data;
        cached_arm_cdeg[0] = constrain(cached_arm_cdeg[0] + (int16_t)ac->dy_mm_s * 3, -9000, 9000);
        cached_arm_cdeg[1] = constrain(cached_arm_cdeg[1] + (int16_t)ac->dx_mm_s * 3, -8500, 8500);
        cached_arm_cdeg[2] = constrain(cached_arm_cdeg[2] + (int16_t)ac->dz_mm_s * 3, -9000, 9000);
        cached_arm_cdeg[3] = constrain(cached_arm_cdeg[3] + (int16_t)ac->dpitch_deg_s * 3, -8500, 8500);
        cached_arm_cdeg[4] = constrain(cached_arm_cdeg[4] + (int16_t)ac->droll_deg_s * 3, -9000, 9000);
        cached_arm_cdeg[5] = (int16_t)ac->grip_pct * 80;
        for (int i = 0; i < 6; i++) {
          cached_arm_pwm[i] = constrain(1500 + (cached_arm_cdeg[i] * 10) / 9, 500, 2500);
        }
        size_t fLen = arm_encode_frame(ARM_MSG_CART_CMD, ac, sizeof(ArmCartCmdPkt), tx_cb_buf);
        if (fLen > 0 && SerialRP.availableForWrite() >= (int)fLen) {
          SerialRP.write(tx_cb_buf, fLen);
        }
      } else if (len == (int)sizeof(ArmConfigPkt)) {
        size_t fLen = arm_encode_frame(ARM_MSG_CONFIG, data, len, tx_cb_buf);
        if (fLen > 0 && SerialRP.availableForWrite() >= (int)fLen) {
          SerialRP.write(tx_cb_buf, fLen);
        }
      }

      ArmTelemPkt telem = {};
      telem.magic = ARM_PKT_MAGIC;
      telem.state = ARM_STATE_MOVING;
      for (int i = 0; i < 6; i++) {
        telem.current_cdeg[i] = cached_arm_cdeg[i];
        telem.pwm_us[i] = cached_arm_pwm[i];
      }
      for (int i = 0; i < 3; i++) telem.gravity_ff_us[i] = 0;
      telem.grip_stalled = 0;
      telem.flags = ARM_FLAG_ENABLE_POWER | ARM_FLAG_GRAVITY_COMP;
      telem.uptime_ms = now;
      c3_esp_send(remoteMac, &telem, sizeof(ArmTelemPkt));
    }
  }

  if (pending_rover_ack && remoteKnown) {
    send_s3_ack_packet(remoteMac, pending_ack_speed, pending_ack_seq);
  }
}

// ==============================================================================
// UART0 Binary Frame Processor (RP2040 -> C3)
// ==============================================================================
void handle_rp2040_frame(uint8_t msg_type, const uint8_t *payload, uint8_t len) {
  const uint32_t now_ms = millis();
  rp_rx_count++;
  lastRpRecvMs = now_ms;
  if (msg_type == MSG_TELEM && len >= sizeof(TelemPkt)) {
    TelemPkt telem;
    memcpy(&telem, payload, sizeof(TelemPkt));
    last_rp_cov = telem.magCoverage;
    last_rp_cal = telem.calFlags;
    last_rp_seq = telem.seq;
    last_rp_t4 = telem.tofMm[4];

    current_auto_state = (AutoNavState)(telem.batMv & 0xFF);
    cached_impact = (telem.calFlags & FLAG_IMPACT);

    float q0 = (float)telem.q[0] / 16384.0f;
    float q1 = (float)telem.q[1] / 16384.0f;
    float q2 = (float)telem.q[2] / 16384.0f;
    float q3 = (float)telem.q[3] / 16384.0f;
    float siny_cosp = 2.0f * (q0 * q3 + q1 * q2);
    float cosy_cosp = 1.0f - 2.0f * (q2 * q2 + q3 * q3);
    cached_heading = atan2f(siny_cosp, cosy_cosp) * 57.2957795f;

    // Pack 46-byte wire telemetry struct matching s3_remote/rover_proto.h
    S3TelemWirePkt s3t = {};
    s3t.magic = PKT_MAGIC;
    s3t.type = PKT_TELEM;
    for (int i = 0; i < 4; i++) s3t.q[i] = telem.q[i];
    for (int i = 0; i < 3; i++) {
      s3t.gyro[i] = telem.gyro[i];
      s3t.acc[i] = telem.acc[i];
    }
    uint16_t uL = telem.usMm[0], uR = telem.usMm[1];
    s3t.ultraMm = (uL >= 25 && uR >= 25) ? min(uL, uR) : (uL >= 25 ? uL : uR);
    s3t.tofMm[0] = (telem.tofMm[4] >= 15 && telem.tofMm[4] < 4000) ? telem.tofMm[4] : telem.tofMm[0];
    s3t.tofMm[1] = (telem.tofMm[1] >= 15 && telem.tofMm[1] < 4000) ? telem.tofMm[1] : telem.tofMm[0];
    for (int i = 0; i < 4; i++) s3t.wheelMmS[i] = telem.wheelMmS[i];
    s3t.posCm[0] = telem.posCm[0];
    s3t.posCm[1] = telem.posCm[1];
    s3t.batMv = telem.batMv;
    s3t.calFlags = telem.calFlags;
    s3t.magCoverage = telem.magCoverage;
    s3t.seq = telem.seq;

    cached_s3_telem = s3t;
    has_cached_s3_telem = true;

    cached_mec_ext.magic = PKT_MAGIC;
    cached_mec_ext.type = PKT_TELEM_EXT;
    cached_mec_ext.usMm[0] = telem.usMm[0];
    cached_mec_ext.usMm[1] = telem.usMm[1];
    for (int i = 0; i < 5; i++) cached_mec_ext.tofMm[i] = telem.tofMm[i];
    cached_mec_ext.mode = reported_rp_mode;
    cached_mec_ext.autoState = (uint8_t)current_auto_state;
    cached_mec_ext.flags = (cached_crash_prot ? 0 : FLAG_CRASH_OFF) |
                           (cached_impact ? FLAG_IMPACT : 0) |
                           FLAG_C3_BRIDGE |
                           FLAG_RP_ALIVE |
                           (has_tof8_cols ? FLAG_TOF8_OK : 0);
    cached_mec_ext.seq = telem.seq;

    if (remoteKnown && (now_ms - lastRemoteRecvMs < 2000) && (now_ms - last_s3_telem_send_ms >= 18)) {
      last_s3_telem_send_ms = now_ms;
      c3_esp_send(remoteMac, &s3t, sizeof(S3TelemWirePkt));
    }
  } else if (msg_type == MSG_TOF8 && len >= sizeof(Tof8ColPkt)) {
    Tof8ColPkt t8;
    memcpy(&t8, payload, sizeof(Tof8ColPkt));
    for (int i = 0; i < 8; i++) cached_mec_ext.colMin[i] = t8.col_min_mm[i];
    has_tof8_cols = (t8.tof8_ok != 0);
    reported_rp_mode = t8.mode % MODE_COUNT;
    cached_mec_ext.mode = reported_rp_mode;
    if (has_tof8_cols) cached_mec_ext.flags |= FLAG_TOF8_OK;
    else cached_mec_ext.flags &= ~FLAG_TOF8_OK;
  } else if (msg_type == MSG_ACK && len >= sizeof(RoverPkt)) {
    RoverPkt ack;
    memcpy(&ack, payload, sizeof(RoverPkt));
    ack.flags |= (FLAG_C3_BRIDGE | FLAG_RP_ALIVE);
    if (remoteKnown) {
      c3_esp_send(remoteMac, &ack, sizeof(RoverPkt));
    }
  } else if (msg_type == ARM_MSG_TELEM && len >= sizeof(ArmTelemPkt)) {
    if (remoteKnown) {
      c3_esp_send(remoteMac, payload, sizeof(ArmTelemPkt));
    }
  }
}

// ==============================================================================
// WS2812 Helper Utilities
// ==============================================================================
static inline uint32_t color_rgb(uint8_t r, uint8_t g, uint8_t b) {
  return strip.Color(r, g, b);
}

// Blend between two RGB colors (t: 0..255)
static inline uint32_t color_blend(uint32_t c1, uint32_t c2, uint8_t t) {
  uint8_t r1 = (c1 >> 16) & 0xFF, g1 = (c1 >> 8) & 0xFF, b1 = c1 & 0xFF;
  uint8_t r2 = (c2 >> 16) & 0xFF, g2 = (c2 >> 8) & 0xFF, b2 = c2 & 0xFF;
  uint8_t r = ((uint16_t)r1 * (255 - t) + (uint16_t)r2 * t) / 255;
  uint8_t g = ((uint16_t)g1 * (255 - t) + (uint16_t)g2 * t) / 255;
  uint8_t b = ((uint16_t)b1 * (255 - t) + (uint16_t)b2 * t) / 255;
  return color_rgb(r, g, b);
}

// Set all LEDs to a uniform color
static void set_all_leds(uint32_t color) {
  for (int i = 0; i < STATUS_LED_COUNT; i++) {
    strip.setPixelColor(i, color);
  }
}

// ==============================================================================
// WS2812 12-State Visual Animation Machine
// ==============================================================================
void update_led_state_machine(uint32_t now_ms) {
  bool link_lost = (!remoteKnown || (now_ms - lastRemoteRecvMs > 1000));
  bool rp_ok = is_rp_alive(now_ms);
  DriveMode eff_mode = rp_ok ? (DriveMode)(reported_rp_mode % MODE_COUNT) : cached_mode;
  bool is_auto = (eff_mode == MODE_AUTO);
  static bool manual_drawn = false;
  static uint32_t last_manual_show_ms = 0;

  // --- Link Lost: Deep Purple Heartbeat Pulse (2 Hz) ---
  if (link_lost) {
    manual_drawn = false;
    uint32_t cycle = now_ms % 500; // 2 Hz cycle
    uint8_t brightness = 0;
    if (cycle < 100) {
      brightness = (uint8_t)((cycle * 255) / 100);
    } else if (cycle < 200) {
      brightness = (uint8_t)(((200 - cycle) * 255) / 100);
    } else if (cycle < 300) {
      brightness = (uint8_t)(((cycle - 200) * 180) / 100);
    } else if (cycle < 400) {
      brightness = (uint8_t)(((400 - cycle) * 180) / 100);
    }
    // #7E22CE = (126, 34, 206)
    uint8_t r = (126 * brightness) / 255;
    uint8_t g = (34  * brightness) / 255;
    uint8_t b = (206 * brightness) / 255;
    set_all_leds(color_rgb(r, g, b));
    strip.show();
    return;
  }

  // --- C3 Linked to S3, RP2040 UART0 Silent: Amber Breathe (1 Hz) ---
  if (!rp_ok) {
    manual_drawn = false;
    uint32_t ph = now_ms % 1000;
    uint8_t br = (ph < 500) ? (uint8_t)((ph * 200) / 500) : (uint8_t)(((1000 - ph) * 200) / 500);
    set_all_leds(color_rgb(br, (uint8_t)(br * 0.45f), 0));
    strip.show();
    return;
  }

  // --- Manual Mode: Dim Ice Blue (#38BDF8) Constant Gentle Glow ---
  if (!is_auto) {
    if (!manual_drawn || (now_ms - last_manual_show_ms >= 1000)) {
      manual_drawn = true;
      last_manual_show_ms = now_ms;
      // #38BDF8 = (56, 189, 248), hardware brightness capped at 70 (~27%)
      set_all_leds(color_rgb(56, 189, 248));
      strip.show();
    }
    return;
  }
  manual_drawn = false;

  // --- 12-State Autonomy Engine Visuals ---
  switch (current_auto_state) {

    // 0: Cruise Clear - Emerald Breathing (#00FF44) at 1 Hz
    case AUTO_CRUISE_CLEAR: {
      uint32_t cycle = now_ms % 1000;
      float phase = (float)cycle / 1000.0f * 6.283185f;
      float breath = 0.25f + 0.75f * (0.5f + 0.5f * sinf(phase));
      uint8_t g = (uint8_t)(255.0f * breath);
      uint8_t r = 0;
      uint8_t b = (uint8_t)(68.0f * breath);
      set_all_leds(color_rgb(r, g, b));
      break;
    }

    // 1: Thinking Scan - Warm Amber Chase (#FFB700)
    case AUTO_THINKING_SCAN: {
      strip.clear();
#if LED_LAYOUT_LATERAL_RUNNERS
      uint8_t head = (now_ms / 35) % 20;
      for (int i = 0; i < 6; i++) {
        int idx = (head - i + 20) % 20;
        uint8_t fade = 255 - (i * 40);
        uint32_t c = color_rgb((255 * fade) / 255, (183 * fade) / 255, 0);
        strip.setPixelColor(idx, c);
        strip.setPixelColor(20 + idx, c);
      }
#else
      uint8_t head = (now_ms / 35) % STATUS_LED_COUNT;
      for (int i = 0; i < 6; i++) {
        int idx = (head - i + STATUS_LED_COUNT) % STATUS_LED_COUNT;
        uint8_t fade = 255 - (i * 40);
        uint8_t r = (255 * fade) / 255;
        uint8_t g = (183 * fade) / 255;
        strip.setPixelColor(idx, color_rgb(r, g, 0));
      }
#endif
      break;
    }

    // 2: Planning Path - Electric Blue Split Wave (#0088FF)
    case AUTO_PLANNING_PATH: {
      strip.clear();
#if LED_LAYOUT_LATERAL_RUNNERS
      uint8_t wave_pos = (now_ms / 35) % 20;
      for (int i = 0; i < 20; i++) {
        int dist = abs(i - (int)wave_pos);
        if (dist < 4) {
          uint8_t bright = 255 - (dist * 60);
          uint32_t c = color_rgb(0, (136 * bright) / 255, (255 * bright) / 255);
          strip.setPixelColor(i, c);
          strip.setPixelColor(20 + i, c);
        }
      }
#else
      int half = STATUS_LED_COUNT / 2;
      uint8_t wave_pos = (now_ms / 40) % half;
      for (int i = 0; i < half; i++) {
        int dist = abs(i - (int)wave_pos);
        if (dist < 4) {
          uint8_t bright = 255 - (dist * 60);
          uint32_t c = color_rgb(0, (136 * bright) / 255, (255 * bright) / 255);
          strip.setPixelColor(i, c);
          strip.setPixelColor(STATUS_LED_COUNT - 1 - i, c);
        }
      }
#endif
      break;
    }

    // 3: Veer Left - Tangerine Orange (#FF5500) Left-directed Wipe
    case AUTO_VEER_LEFT: {
      strip.clear();
#if LED_LAYOUT_LATERAL_RUNNERS
      // Highlight left lateral runner (LED 0..19) with traveling wipe
      uint8_t pos = (now_ms / 30) % 20;
      for (int i = 0; i < 20; i++) {
        int dist = abs(i - (int)pos);
        if (dist < 4) {
          uint8_t b = 255 - dist * 60;
          strip.setPixelColor(i, color_rgb((255 * b) / 255, (85 * b) / 255, 0));
        }
      }
#else
      // Perimeter wipe concentrated on left half (0..19)
      uint8_t pos = (now_ms / 35) % (STATUS_LED_COUNT / 2);
      for (int i = 0; i < (STATUS_LED_COUNT / 2); i++) {
        int dist = abs(i - (int)pos);
        if (dist < 4) {
          uint8_t b = 255 - dist * 60;
          strip.setPixelColor(i, color_rgb((255 * b) / 255, (85 * b) / 255, 0));
        }
      }
#endif
      break;
    }

    // 4: Veer Right - Tangerine Orange (#FF5500) Right-directed Wipe
    case AUTO_VEER_RIGHT: {
      strip.clear();
#if LED_LAYOUT_LATERAL_RUNNERS
      // Highlight right lateral runner (LED 20..39) with traveling wipe
      uint8_t pos = (now_ms / 30) % 20;
      for (int i = 0; i < 20; i++) {
        int dist = abs(i - (int)pos);
        if (dist < 4) {
          uint8_t b = 255 - dist * 60;
          strip.setPixelColor(20 + i, color_rgb((255 * b) / 255, (85 * b) / 255, 0));
        }
      }
#else
      // Perimeter wipe concentrated on right half (20..39)
      int half = STATUS_LED_COUNT / 2;
      uint8_t pos = (now_ms / 35) % half;
      for (int i = 0; i < half; i++) {
        int dist = abs(i - (int)pos);
        if (dist < 4) {
          uint8_t b = 255 - dist * 60;
          strip.setPixelColor(half + i, color_rgb((255 * b) / 255, (85 * b) / 255, 0));
        }
      }
#endif
      break;
    }

    // 5: Cautious Creep - Cyan (#00FFFF) Slow Gentle Pulse
    case AUTO_CAUTIOUS_CREEP: {
      uint32_t cycle = now_ms % 2000;
      float phase = (float)cycle / 2000.0f * 6.283185f;
      float p = 0.15f + 0.35f * (0.5f + 0.5f * sinf(phase));
      uint8_t b = (uint8_t)(255.0f * p);
      set_all_leds(color_rgb(0, b, b));
      break;
    }

    // 6: Stuck Detected - Crimson Red (#FF0000) 5 Hz Strobe
    case AUTO_STUCK_DETECTED: {
      uint32_t cycle = now_ms % 200; // 5 Hz
      if (cycle < 100) {
        set_all_leds(color_rgb(255, 0, 0));
      } else {
        set_all_leds(color_rgb(0, 0, 0));
      }
      break;
    }

    // 7: Reverse Backtrack - Magenta (#FF0088) Reverse Flow
    case AUTO_REVERSE_BACKTRACK: {
      strip.clear();
#if LED_LAYOUT_LATERAL_RUNNERS
      uint8_t head = 19 - ((now_ms / 35) % 20);
      for (int i = 0; i < 6; i++) {
        int idx = (head + i) % 20;
        uint8_t fade = 255 - (i * 40);
        uint32_t c = color_rgb((255 * fade) / 255, 0, (136 * fade) / 255);
        strip.setPixelColor(idx, c);
        strip.setPixelColor(20 + idx, c);
      }
#else
      uint8_t head = (STATUS_LED_COUNT - 1) - ((now_ms / 40) % STATUS_LED_COUNT);
      for (int i = 0; i < 7; i++) {
        int idx = (head + i) % STATUS_LED_COUNT;
        uint8_t fade = 255 - (i * 35);
        strip.setPixelColor(idx, color_rgb((255 * fade) / 255, 0, (136 * fade) / 255));
      }
#endif
      break;
    }

    // 8: S-Curve Escape - Amber/Orange (#FF8800) Alternating Flow
    case AUTO_SCURVE_ESCAPE: {
      strip.clear();
      uint8_t offset = (now_ms / 60) % 6;
      for (int i = 0; i < STATUS_LED_COUNT; i++) {
        if (((i + offset) % 6) < 3) {
          strip.setPixelColor(i, color_rgb(255, 136, 0));
        }
      }
      break;
    }

    // 9: Compass Pivot - Amber Orbit Spin (#FFB700)
    case AUTO_COMPASS_PIVOT: {
      strip.clear();
#if LED_LAYOUT_LATERAL_RUNNERS
      uint8_t head = (now_ms / 25) % 20;
      for (int i = 0; i < 5; i++) {
        int idx_l = (head - i + 20) % 20;
        int idx_r = (19 - ((head - i + 20) % 20));
        strip.setPixelColor(idx_l, color_rgb(255, 183, 0));
        strip.setPixelColor(20 + idx_r, color_rgb(255, 183, 0));
      }
#else
      uint8_t head = (now_ms / 25) % STATUS_LED_COUNT;
      for (int i = 0; i < 5; i++) {
        int idx = (head - i + STATUS_LED_COUNT) % STATUS_LED_COUNT;
        strip.setPixelColor(idx, color_rgb(255, 183, 0));
      }
#endif
      break;
    }

    // 10: Wall Follow - Cyan/Blue Lateral Contour (#00D0FF)
    case AUTO_WALL_FOLLOW: {
      uint32_t cycle = now_ms % 600;
      float phase = (float)cycle / 600.0f * 6.283185f;
      float val = 0.3f + 0.5f * (0.5f + 0.5f * sinf(phase));
      uint8_t g = (uint8_t)(208.0f * val);
      uint8_t b = (uint8_t)(255.0f * val);
      set_all_leds(color_rgb(0, g, b));
      break;
    }

    // 11: Impact Reflex - Immediate 50 ms White Flash (#FFFFFF)
    case AUTO_IMPACT_REFLEX: {
      uint32_t cycle = now_ms % 100;
      if (cycle < 50) {
        set_all_leds(color_rgb(255, 255, 255));
      } else {
        set_all_leds(color_rgb(0, 0, 0));
      }
      break;
    }

    // 12: Holonomic Lateral Strafe Dodge - Neon Magenta Fast Sweep (#FF00AA)
    case AUTO_HOLO_STRAFE: {
      strip.clear();
      uint8_t head = (now_ms / 22) % STATUS_LED_COUNT;
      for (int i = 0; i < 8; i++) {
        int idx = (head - i + STATUS_LED_COUNT) % STATUS_LED_COUNT;
        uint8_t fade = 255 - (i * 28);
        strip.setPixelColor(idx, color_rgb((255 * fade) / 255, 0, (170 * fade) / 255));
      }
      break;
    }

    // 13: Holonomic 45-deg Diagonal Slice - Electric Violet Pulse (#A855F7)
    case AUTO_HOLO_DIAG: {
      strip.clear();
      int half = STATUS_LED_COUNT / 2;
      uint8_t pos = (now_ms / 25) % half;
      for (int i = 0; i < 6; i++) {
        int a = (pos + i) % half;
        int b = (half + pos + i) % STATUS_LED_COUNT;
        uint8_t fade = 255 - (i * 36);
        uint32_t c = color_rgb((168 * fade) / 255, (85 * fade) / 255, (247 * fade) / 255);
        strip.setPixelColor(a, c);
        strip.setPixelColor(b, c);
      }
      break;
    }

    // 14: Holonomic Nose-Locked Corner Orbit - Cyan-Magenta Dual Vortex
    case AUTO_HOLO_ORBIT: {
      strip.clear();
      uint8_t h1 = (now_ms / 20) % STATUS_LED_COUNT;
      uint8_t h2 = (h1 + STATUS_LED_COUNT / 2) % STATUS_LED_COUNT;
      for (int i = 0; i < 6; i++) {
        int idx1 = (h1 - i + STATUS_LED_COUNT) % STATUS_LED_COUNT;
        int idx2 = (h2 + i) % STATUS_LED_COUNT;
        strip.setPixelColor(idx1, color_rgb(0, 220, 255));
        strip.setPixelColor(idx2, color_rgb(255, 0, 170));
      }
      break;
    }

    // 15: Holonomic Shimmy Unwedge + Screw Spin - Amber/White Alternate Strobe
    case AUTO_HOLO_SHIMMY: {
      bool flip = ((now_ms / 90) & 1U) != 0U;
      set_all_leds(flip ? color_rgb(255, 190, 0) : color_rgb(255, 255, 255));
      break;
    }

    default:
      set_all_leds(color_rgb(0, 40, 20));
      break;
  }

  strip.show();
}

// ==============================================================================
// Arduino Setup & Loop
// ==============================================================================
void setup() {
  Serial.begin(115200);
#if ARDUINO_USB_MODE && ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);
#endif
  // 1. Initialize Hardware UART0 to RP2040 Pico (expanded RX/TX buffers prevent drops/blocking)
  SerialRP.setRxBufferSize(1024);
  SerialRP.setTxBufferSize(512);
  SerialRP.begin(UART_RP_BAUD, SERIAL_8N1, UART_RP_RX, UART_RP_TX);
  rover_parser_init(&rp_parser);

  // 2. Initialize Optional Encoder Pins (disabled by default)
#if ENABLE_C3_ENCODERS
  pinMode(PIN_ENC_FL, INPUT_PULLUP);
  pinMode(PIN_ENC_FR, INPUT_PULLUP);
  pinMode(PIN_ENC_RL, INPUT_PULLUP);
  pinMode(PIN_ENC_RR, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_FL), isr_enc_fl, RISING);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_FR), isr_enc_fr, RISING);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_RL), isr_enc_rl, RISING);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_RR), isr_enc_rr, RISING);
#else
  pinMode(PIN_ENC_FL, INPUT_PULLUP);
  pinMode(PIN_ENC_FR, INPUT_PULLUP);
  pinMode(PIN_ENC_RL, INPUT_PULLUP);
  pinMode(PIN_ENC_RR, INPUT_PULLUP);
#endif

  // 3. Initialize WS2812 LED Strip
  strip.begin();
  strip.setBrightness(STATUS_LED_MAX_BRIGHTNESS);
  set_all_leds(color_rgb(20, 0, 40)); // Initial boot purple
  strip.show();

  // 4. Initialize ESP-NOW in STA mode with SuperMini RF TX clamp & persisted home channel
  {
    Preferences p;
    if (p.begin("c3_net", true)) {
      uint8_t saved = p.getUChar("ch", 1);
      p.end();
      if (saved >= 1 && saved <= 13) c3_home_ch = saved;
    }
  }
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);
  WiFi.setTxPower(WIFI_POWER_11dBm);
  esp_wifi_set_max_tx_power(44); // 11 dBm prevents C3 SuperMini LDO brownout on ESP-NOW TX
  WiFi.disconnect(false, false);
  delay(30);
  c3_active_ch = 0;
  set_c3_channel(c3_home_ch);

  if (esp_now_init() == ESP_OK) {
    esp_now_register_recv_cb(onEspNowRecv);

    esp_now_peer_info_t bcast = {};
    memcpy(bcast.peer_addr, BCAST_MAC, 6);
    bcast.channel = 0;
    bcast.ifidx = WIFI_IF_STA;
    bcast.encrypt = false;
    esp_now_add_peer(&bcast);
  }
  if (Serial && Serial.availableForWrite() >= 64) {
    Serial.printf("[C3] Ready MAC=%s Ch=%u\n", WiFi.macAddress().c_str(), c3_active_ch);
  }
}

void loop() {
  uint32_t now = millis();

  // 0. Drain ESP-NOW RX Queue & Sweep Channels / Beacon While Unlinked
  process_esp_now_rx(now);

  bool link_lost = (!remoteKnown || (now - lastRemoteRecvMs >= 1200));
  static uint32_t last_hop_ms = 0;
  static uint32_t last_beacon_ms = 0;
  static uint32_t hop_idx = 0;
  static uint16_t beacon_seq = 0;

  if (link_lost && (now - last_hop_ms >= 180)) {
    last_hop_ms = now;
    const uint8_t prio[5] = {c3_home_ch, 1, 10, 6, 11};
    uint8_t next_ch = ((hop_idx % 6) < 5) ? prio[hop_idx % 6] : (uint8_t)(((hop_idx / 6) % 13) + 1);
    hop_idx++;
    set_c3_channel(next_ch);
    send_s3_ack_packet(BCAST_MAC, 50, ++beacon_seq);
    if (has_cached_s3_telem && is_rp_alive(now) && (now - last_esp_tx_ms >= 4)) {
      c3_esp_send(BCAST_MAC, &cached_s3_telem, sizeof(S3TelemWirePkt));
    }
    last_beacon_ms = now;
  } else if (link_lost && (now - last_beacon_ms >= 60)) {
    last_beacon_ms = now;
    send_s3_ack_packet(BCAST_MAC, 50, ++beacon_seq);
  } else if (!link_lost && !is_rp_alive(now) && (now - last_beacon_ms >= 250)) {
    last_beacon_ms = now;
    send_s3_ack_packet(remoteMac, 0, ++beacon_seq);
  }

  // 1. Read UART0 bytes from RP2040 Pico
  while (SerialRP.available()) {
    uint8_t b = (uint8_t)SerialRP.read();
    rp_raw_bytes++;
    if (rover_parser_feed(&rp_parser, b)) {
      handle_rp2040_frame(rp_parser.msg_type, rp_parser.payload, rp_parser.len);
    }
  }
  now = millis();

  if (!is_rp_alive(now)) {
    clear_stale_rp_cache();
  } else if (remoteKnown && has_cached_s3_telem && (now - lastRemoteRecvMs < 2000) &&
             (now - last_mec_ext_send_ms >= 50) && (now - last_esp_tx_ms >= 4)) {
    last_mec_ext_send_ms = now;
    c3_esp_send(remoteMac, &cached_mec_ext, sizeof(MecanumExtPkt));
  }

  static uint32_t last_diag_ms = 0;
  if (now - last_diag_ms >= 1000) {
    last_diag_ms = now;
    if (Serial && Serial.availableForWrite() >= 64) {
      Serial.printf("[C3] ch=%u linked=%u rp_alive=%u esp_rx=%lu rp_rx=%lu raw=%lu crc=%lu lcov=%u lseq=%u lcal=%02X lt4=%u\n",
                    c3_active_ch, link_lost ? 0U : 1U, is_rp_alive(now) ? 1U : 0U,
                    (unsigned long)esp_rx_count, (unsigned long)rp_rx_count,
                    (unsigned long)rp_raw_bytes, (unsigned long)rp_parser.crc_errors,
                    (unsigned)last_rp_cov, (unsigned)last_rp_seq,
                    (unsigned)last_rp_cal, (unsigned)last_rp_t4);
    }
  }

  // 2. Optional Encoder Telemetry Dispatch (20 Hz, gated by ENABLE_C3_ENCODERS)
#if ENABLE_C3_ENCODERS
  static uint32_t last_enc_ms = 0;
  if (now - last_enc_ms >= 50) {
    last_enc_ms = now;
    EncoderPkt epkt = {};
    epkt.valid_mask = 0x0F;
    epkt.enc_count[0] = enc_counts[0];
    epkt.enc_count[1] = enc_counts[1];
    epkt.enc_count[2] = enc_counts[2];
    epkt.enc_count[3] = enc_counts[3];
    size_t f_len = rover_pack_frame(MSG_ENCODER, &epkt, sizeof(EncoderPkt),
                                    tx_frame_buf, sizeof(tx_frame_buf));
    if (f_len > 0 && SerialRP.availableForWrite() >= (int)f_len) {
      SerialRP.write(tx_frame_buf, f_len);
    }
  }
#endif

  // 3. WS2812 LED State Machine Ticker (30 Hz)
  static uint32_t last_led_ms = 0;
  if (now - last_led_ms >= 33) {
    last_led_ms = now;
    update_led_state_machine(now);
  }

  // 4. Periodic Arm Telemetry Dispatch (30 Hz) when remote is active and in arm mode
  if (remoteKnown && lastArmRecvMs != 0 && (now - lastArmRecvMs < 2500)) {
    static uint32_t lastArmStreamMs = 0;
    if (now - lastArmStreamMs >= 33) {
      lastArmStreamMs = now;
      ArmTelemPkt telem = {};
      telem.magic = ARM_PKT_MAGIC;
      telem.state = (now - lastArmRecvMs < 300) ? ARM_STATE_MOVING : ARM_STATE_HOLDING;
      for (int i = 0; i < 6; i++) {
        telem.current_cdeg[i] = cached_arm_cdeg[i];
        telem.pwm_us[i] = cached_arm_pwm[i];
      }
      for (int i = 0; i < 3; i++) telem.gravity_ff_us[i] = 0;
      telem.grip_stalled = 0;
      telem.flags = ARM_FLAG_ENABLE_POWER | ARM_FLAG_GRAVITY_COMP;
      telem.uptime_ms = now;
      c3_esp_send(remoteMac, &telem, sizeof(ArmTelemPkt));
    }
  }
}
