#include <Arduino.h>
#include <Wire.h>
#include <pico/mutex.h>
#include "pins.h"
#include "rover_link.h"
#include "motor_ctrl.h"
#include "i2c_mux.h"
#include "ahrs.h"
#include "tof_sensors.h"
#include "autonomy.h"

// ==============================================================================
// Multicore Synchronization & Shared State
// ==============================================================================
auto_init_mutex(i2c_mutex);
auto_init_mutex(data_mutex);

// Single-core safe ToF + Control architecture (eliminates Core 1 stack/mutex stalls)
extern TelemPkt shared_telem;

static inline void cdc_write_nb(const char *buf, int len, int cap) {
  if (!Serial || len <= 0) return;
  if (len >= cap) len = cap - 1;
  if (Serial.availableForWrite() >= len) {
    Serial.write((const uint8_t *)buf, (size_t)len);
  }
}

volatile uint8_t boot_stage = 0;

void pump_boot_keepalive(bool force = false) {
  static uint32_t last_ka_ms = 0;
  static uint16_t ka_seq = 0;
  uint32_t now = millis();
  if (!force && (now - last_ka_ms < 120u)) return;
  last_ka_ms = now;
  digitalWrite(PIN_LED_ONBOARD, !digitalRead(PIN_LED_ONBOARD));
  TelemPkt t = {};
  mutex_enter_blocking(&data_mutex);
  t = shared_telem;
  mutex_exit(&data_mutex);
  t.magic = PKT_MAGIC;
  t.type = PKT_TELEM;
  if (t.q[0] == 0 && t.q[1] == 0 && t.q[2] == 0 && t.q[3] == 0) {
    t.q[0] = 16384;
  }
  if (boot_stage < 8u) {
    t.magCoverage = (uint8_t)(200u + boot_stage);
  }
  if (t.seq == 0) t.seq = ++ka_seq;
  uint8_t tx_frame[sizeof(TelemPkt) + 6];
  size_t fl = rover_pack_frame(MSG_TELEM, &t, sizeof(t), tx_frame, sizeof(tx_frame));
  if (fl > 0) {
    Serial1.write(tx_frame, fl);
  }
}

static void pump_boot_keepalive_cb() {
  pump_boot_keepalive(false);
}

volatile bool core0_ready = false;
volatile bool i2c_devices_present = false;

// Shared command from UART to Core 0 control loop
struct SharedCommand {
  bool has_cmd = false;
  float x = 0, y = 0, z = 0, speed = 0;
  DriveMode mode = MODE_NORMAL;
  uint8_t flags = 0;
  uint32_t last_cmd_time = 0;
  bool is_stop = false;
  bool is_single_wheel = false;
  bool single_wheel_active = false;
  uint8_t wheel_idx = 0;
  float wheel_spd = 0;
  bool is_raw_pwm = false;
  bool raw_pwm_active = false;
  float raw_pwm[4] = { 0, 0, 0, 0 };
  bool is_macro = false;
  uint8_t macro_id = 0;
  int8_t macro_dir = 0;
  bool is_heading_reset = false;
  uint8_t calib_cmd = 0;
  uint16_t seq = 0;

  // Queued motor configuration to avoid cross-core racing
  bool has_cfg = false;
  int8_t cfg_invert[4] = { 1, 1, 1, 1 };
  int8_t cfg_strafe_sign = 1;
  int8_t cfg_rot_sign = 1;
  uint32_t cfg_min_duty = 38000;
  float cfg_accel = 25.0f;
  uint32_t cfg_spin_ms = 1400;
};

SharedCommand shared_cmd;

// Shared telemetry from Core 0 to Core 1 UART transmitter
TelemPkt shared_telem = {};
DriveMode shared_active_mode = MODE_NORMAL;
uint16_t shared_col_min[8] = {4000, 4000, 4000, 4000, 4000, 4000, 4000, 4000};
uint16_t shared_tof8_mm[64];
uint16_t shared_min_front = 4000;
uint16_t shared_left_clear = 4000;
uint16_t shared_right_clear = 4000;
uint16_t shared_fl_zone = 4000;
uint16_t shared_fr_zone = 4000;
uint16_t shared_side_left = 0;   // CH0 (+90)
uint16_t shared_side_right = 0;  // CH1 (-90)
uint16_t shared_rl = 0;          // CH2 (+135)
uint16_t shared_rr = 0;          // CH3 (-135)
bool shared_tof8_ok = false;
float shared_heading = 0.0f;
float shared_pitch = 0.0f;
float shared_dynJerk = 0.0f;
TofOdomSnapshot shared_tof_snap = {};
float shared_vx_mps = 0.0f;
float shared_vy_mps = 0.0f;
float shared_speed_mps = 0.0f;
float shared_travel_dir_deg = 0.0f;
float shared_slip_ratio = 0.0f;
float shared_obs_x = 0.0f;
float shared_obs_y = 0.0f;

// Optional single-encoder counter on GP28
volatile int32_t enc_pulse_count = 0;
void isr_encoder_pulse() {
  enc_pulse_count++;
}

// Module instances
TcaMux        i2c_mux(TCA9548A_ADDR);
RoverMotors   motors;
RoverAHRS     ahrs;
MuxToFSuite   tof;
RoverAutonomy autonomy;

// Stream parsers & diagnostics for each serial channel
RoverFrameParser parser_uart0; // ESP32-C3
RoverFrameParser parser_cdc;   // USB CDC (PC Diagnostics / Control)
volatile uint32_t diag_uart0_frames = 0;
volatile uint32_t diag_cdc_frames = 0;
volatile uint32_t diag_uart0_bytes = 0;
volatile bool diag_mux_ok = false;
volatile uint8_t diag_ch_mask = 0;
volatile uint8_t diag_ch_0x29 = 0;
volatile uint8_t diag_ch_0x68 = 0;
volatile uint8_t diag_ch_mag = 0;
volatile bool diag_direct_0x29 = false;
volatile bool diag_direct_0x68 = false;
volatile bool diag_scan_req = false;

bool ensure_i2c1_bus_ready_locked() {
  if (i2c_devices_present) return true;
  pinMode(PIN_I2C1_SDA, INPUT_PULLDOWN);
  pinMode(PIN_I2C1_SCL, INPUT_PULLDOWN);
  delayMicroseconds(50);
  bool sda_hi = (digitalRead(PIN_I2C1_SDA) == HIGH);
  bool scl_hi = (digitalRead(PIN_I2C1_SCL) == HIGH);
  if (scl_hi && !sda_hi) {
    i2c_mux.clock_hz = 100000u;
    i2c_mux.recoverBus(Wire1, PIN_I2C1_SDA, PIN_I2C1_SCL);
    delayMicroseconds(50);
    sda_hi = (digitalRead(PIN_I2C1_SDA) == HIGH);
    scl_hi = (digitalRead(PIN_I2C1_SCL) == HIGH);
  }
  if (!sda_hi || !scl_hi) {
    pinMode(PIN_I2C1_SDA, INPUT);
    pinMode(PIN_I2C1_SCL, INPUT);
    return false;
  }
  i2c_mux.clock_hz = 100000u;
  Wire1.setSDA(PIN_I2C1_SDA);
  Wire1.setSCL(PIN_I2C1_SCL);
  Wire1.setTimeout(25, true);
  Wire1.begin();
  Wire1.setClock(100000u);
  return true;
}

void run_i2c_mux_scan_locked() {
  mutex_enter_blocking(&i2c_mutex);
  diag_direct_0x29 = false;
  diag_direct_0x68 = false;
  if (!ensure_i2c1_bus_ready_locked()) {
    diag_mux_ok = false;
    diag_ch_mask = 0;
    diag_ch_0x29 = 0;
    diag_ch_0x68 = 0;
    diag_ch_mag = 0;
    i2c_mux.invalidate();
    mutex_exit(&i2c_mutex);
    return;
  }
  i2c_mux.invalidate();
  bool m_ok = i2c_mux.probeMux(Wire1);
  if (!m_ok) {
    i2c_mux.clock_hz = 100000u;
    i2c_mux.recoverBus(Wire1, PIN_I2C1_SDA, PIN_I2C1_SCL);
    delay(2);
    m_ok = i2c_mux.probeMux(Wire1);
  }
  uint8_t c29 = 0, c68 = 0, cmg = 0, cany = 0;
  if (m_ok) {
    for (uint8_t ch = 0; ch < 8; ++ch) {
      if (!i2c_mux.selectUnchecked(Wire1, (int8_t)ch)) continue;
      uint8_t bit = (uint8_t)(1U << ch);
      if (i2c_mux.probe(Wire1, -1, 0x29)) { c29 |= bit; cany |= bit; }
      if (i2c_mux.probe(Wire1, -1, 0x68) || i2c_mux.probe(Wire1, -1, 0x69)) { c68 |= bit; cany |= bit; }
      if (i2c_mux.probe(Wire1, -1, 0x0D) || i2c_mux.probe(Wire1, -1, 0x1E) || i2c_mux.probe(Wire1, -1, 0x30)) {
        cmg |= bit; cany |= bit;
      }
    }
    i2c_mux.disableAll(Wire1);
  } else {
    diag_direct_0x29 = i2c_mux.probe(Wire1, -1, 0x29);
    diag_direct_0x68 = i2c_mux.probe(Wire1, -1, 0x68) || i2c_mux.probe(Wire1, -1, 0x69);
  }
  diag_mux_ok = m_ok;
  diag_ch_mask = cany;
  diag_ch_0x29 = c29;
  diag_ch_0x68 = c68;
  diag_ch_mag = cmg;
  i2c_mux.invalidate();
  mutex_exit(&i2c_mutex);
}


// ==============================================================================
// ASCII Command Handler (Fallback & Bench Testing)
// ==============================================================================
void handle_ascii_line(const char *line, size_t len) {
  if (len < 1) return;
  char c = line[0];

  mutex_enter_blocking(&data_mutex);
  if (c == 'D' && len >= 3) {
    float x = 0, y = 0, z = 0, s = 50;
    // format: D,x,y,z,s
    if (sscanf(line, "D,%f,%f,%f,%f", &x, &y, &z, &s) >= 4) {
      shared_cmd.last_cmd_time = millis();
      shared_cmd.has_cmd = true;
      shared_cmd.is_stop = false;
      shared_cmd.is_single_wheel = false;
      shared_cmd.single_wheel_active = false;
      shared_cmd.is_raw_pwm = false;
      shared_cmd.raw_pwm_active = false;
      shared_cmd.is_macro = false;
      shared_cmd.mode = MODE_NORMAL;
      shared_cmd.flags &= ~FLAG_AUTO;
      shared_cmd.x = x; shared_cmd.y = y; shared_cmd.z = z; shared_cmd.speed = s;
    }
  } else if (c == 'S') {
    shared_cmd.last_cmd_time = millis();
    shared_cmd.has_cmd = true;
    shared_cmd.is_stop = true;
    shared_cmd.is_single_wheel = false;
    shared_cmd.single_wheel_active = false;
    shared_cmd.is_raw_pwm = false;
    shared_cmd.raw_pwm_active = false;
    shared_cmd.is_macro = false;
  } else if (c == 'W' && len >= 3) {
    int w = 0; float spd = 0;
    if (sscanf(line, "W,%d,%f", &w, &spd) >= 2) {
      shared_cmd.last_cmd_time = millis();
      shared_cmd.has_cmd = true;
      shared_cmd.is_stop = false;
      shared_cmd.is_macro = false;
      shared_cmd.is_raw_pwm = false;
      shared_cmd.raw_pwm_active = false;
      shared_cmd.is_single_wheel = true;
      shared_cmd.single_wheel_active = true;
      shared_cmd.wheel_idx = (uint8_t)w;
      shared_cmd.wheel_spd = spd;
    }
  } else if (c == 'M' && len >= 3) {
    int mid = 0, dir = 1;
    if (sscanf(line, "M,%d,%d", &mid, &dir) >= 2) {
      shared_cmd.last_cmd_time = millis();
      shared_cmd.has_cmd = true;
      shared_cmd.is_stop = false;
      shared_cmd.is_single_wheel = false;
      shared_cmd.single_wheel_active = false;
      shared_cmd.is_raw_pwm = false;
      shared_cmd.raw_pwm_active = false;
      shared_cmd.is_macro = true;
      shared_cmd.macro_id = (uint8_t)mid;
      shared_cmd.macro_dir = (int8_t)dir;
    }
  } else if (c == 'K' && len >= 10) {
    int inv[4], st, rt, md, sp;
    float ac;
    if (sscanf(line, "K,%d,%d,%d,%d,%d,%d,%d,%f,%d",
               &inv[0], &inv[1], &inv[2], &inv[3], &st, &rt, &md, &ac, &sp) >= 9) {
      shared_cmd.last_cmd_time = millis();
      shared_cmd.has_cfg = true;
      for (int i = 0; i < 4; i++) shared_cmd.cfg_invert[i] = (inv[i] == 1) ? -1 : 1;
      shared_cmd.cfg_strafe_sign = (st == 1) ? -1 : 1;
      shared_cmd.cfg_rot_sign = (rt == 1) ? -1 : 1;
      shared_cmd.cfg_min_duty = (md < 0) ? 0 : (uint32_t)md;
      shared_cmd.cfg_accel = ac;
      shared_cmd.cfg_spin_ms = (sp < 0) ? 200 : (uint32_t)sp;
    }
  } else if (c == 'A' && len >= 3) {
    int md = 0; float sp = 55.0f;
    if (sscanf(line, "A,%d,%f", &md, &sp) >= 1) {
      shared_cmd.last_cmd_time = millis();
      shared_cmd.has_cmd = true;
      shared_cmd.is_stop = false;
      shared_cmd.is_single_wheel = false;
      shared_cmd.single_wheel_active = false;
      shared_cmd.is_raw_pwm = false;
      shared_cmd.raw_pwm_active = false;
      shared_cmd.is_macro = false;
      shared_cmd.mode = (DriveMode)(constrain(md, 0, MODE_COUNT - 1));
      shared_cmd.speed = constrain(sp, 15.0f, 100.0f);
    }
  } else if (strncmp(line, "SCAN", 4) == 0) {
    diag_scan_req = true;
  }
  mutex_exit(&data_mutex);
}

// ==============================================================================
// Binary Frame Dispatcher
// ==============================================================================
void handle_binary_frame(uint8_t msg_type, const uint8_t *payload, uint8_t len) {
  if (msg_type == MSG_ROVER_CMD && len >= sizeof(RoverPkt)) {
    RoverPkt pkt;
    memcpy(&pkt, payload, sizeof(RoverPkt));

    mutex_enter_blocking(&data_mutex);
    shared_cmd.last_cmd_time = millis();
    if (pkt.type == PKT_STOP) {
      shared_cmd.has_cmd = true;
      shared_cmd.is_stop = true;
      shared_cmd.is_single_wheel = false;
      shared_cmd.single_wheel_active = false;
      shared_cmd.is_raw_pwm = false;
      shared_cmd.raw_pwm_active = false;
      shared_cmd.is_macro = false;
      shared_cmd.mode = MODE_NORMAL;
      shared_cmd.flags = pkt.flags & ~FLAG_AUTO;
      shared_cmd.x = 0.0f;
      shared_cmd.y = 0.0f;
      shared_cmd.z = 0.0f;
      shared_cmd.seq = pkt.seq;
    } else if (pkt.type == PKT_DRIVE) {
      shared_cmd.has_cmd = true;
      shared_cmd.is_stop = false;
      shared_cmd.is_single_wheel = false;
      shared_cmd.single_wheel_active = false;
      shared_cmd.is_raw_pwm = false;
      shared_cmd.raw_pwm_active = false;
      shared_cmd.is_macro = false;
      shared_cmd.mode = (DriveMode)(pkt.mode % MODE_COUNT);
      shared_cmd.flags = pkt.flags;
      shared_cmd.x = (float)pkt.x;
      shared_cmd.y = (float)pkt.y;
      shared_cmd.z = (float)pkt.z;
      shared_cmd.speed = (float)pkt.speed;
      shared_cmd.seq = pkt.seq;
    } else if (pkt.type == PKT_MODE) {
      shared_cmd.has_cmd = true;
      shared_cmd.is_stop = false;
      shared_cmd.is_single_wheel = false;
      shared_cmd.single_wheel_active = false;
      shared_cmd.is_raw_pwm = false;
      shared_cmd.raw_pwm_active = false;
      shared_cmd.is_macro = false;
      shared_cmd.mode = (DriveMode)(pkt.mode % MODE_COUNT);
      shared_cmd.flags = pkt.flags;
      shared_cmd.speed = (float)pkt.speed;
      shared_cmd.seq = pkt.seq;
    } else if (pkt.type == PKT_ROTATE) {
      // Rotate in place macro
      shared_cmd.has_cmd = true;
      shared_cmd.is_stop = false;
      shared_cmd.is_single_wheel = false;
      shared_cmd.single_wheel_active = false;
      shared_cmd.is_raw_pwm = false;
      shared_cmd.raw_pwm_active = false;
      shared_cmd.is_macro = true;
      shared_cmd.macro_id = 1; // 360 spin
      shared_cmd.macro_dir = (pkt.z >= 0) ? 1 : -1;
      shared_cmd.seq = pkt.seq;
    } else if (pkt.type == PKT_HEADING_RESET) {
      shared_cmd.is_heading_reset = true;
      shared_cmd.seq = pkt.seq;
    } else if (pkt.type == PKT_CALIB) {
      if (pkt.arg == CAL_ZERO_YAW) {
        shared_cmd.is_heading_reset = true;
      } else if (pkt.arg >= CAL_LEVEL && pkt.arg <= CAL_SAVE) {
        shared_cmd.calib_cmd = (uint8_t)pkt.arg;
      }
      shared_cmd.seq = pkt.seq;
    } else if (pkt.type == PKT_PING) {
      shared_cmd.seq = pkt.seq;
    }
    mutex_exit(&data_mutex);
  } else if (msg_type == MSG_RAW_PWM && (len == 4 || len == 8 || len == 16)) {
    float sp[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    if (len == 4) {
      int8_t raw8[4];
      memcpy(raw8, payload, 4);
      for (int i = 0; i < 4; ++i) sp[i] = (float)raw8[i];
    } else if (len == 8) {
      int16_t raw16[4];
      memcpy(raw16, payload, 8);
      for (int i = 0; i < 4; ++i) sp[i] = (float)raw16[i];
    } else {
      memcpy(sp, payload, 16);
    }
    mutex_enter_blocking(&data_mutex);
    shared_cmd.last_cmd_time = millis();
    shared_cmd.has_cmd = true;
    shared_cmd.is_stop = false;
    shared_cmd.is_macro = false;
    shared_cmd.is_single_wheel = false;
    shared_cmd.single_wheel_active = false;
    shared_cmd.is_raw_pwm = true;
    shared_cmd.raw_pwm_active = true;
    for (int i = 0; i < 4; ++i) shared_cmd.raw_pwm[i] = sp[i];
    mutex_exit(&data_mutex);
  } else if (msg_type == MSG_CALIB && len >= 1) {
    uint8_t cc = payload[0];
    mutex_enter_blocking(&data_mutex);
    if (cc == CAL_ZERO_YAW) {
      shared_cmd.is_heading_reset = true;
    } else if (cc >= CAL_LEVEL && cc <= CAL_SAVE) {
      shared_cmd.calib_cmd = cc;
    }
    mutex_exit(&data_mutex);
  } else if (msg_type == MSG_PING) {
    mutex_enter_blocking(&data_mutex);
    shared_cmd.last_cmd_time = millis();
    mutex_exit(&data_mutex);
  } else if (msg_type == MSG_CONFIG && len >= sizeof(ConfigPkt)) {
    ConfigPkt cfg;
    memcpy(&cfg, payload, sizeof(ConfigPkt));
    mutex_enter_blocking(&data_mutex);
    shared_cmd.has_cfg = true;
    for (int i = 0; i < 4; i++) shared_cmd.cfg_invert[i] = cfg.invert[i];
    shared_cmd.cfg_strafe_sign = cfg.strafe_sign;
    shared_cmd.cfg_rot_sign = cfg.rot_sign;
    shared_cmd.cfg_min_duty = cfg.min_duty;
    shared_cmd.cfg_accel = (float)cfg.accel / 10.0f;
    shared_cmd.cfg_spin_ms = cfg.spin_ms;
    mutex_exit(&data_mutex);
  } else if (msg_type == MSG_ENCODER && len >= sizeof(EncoderPkt)) {
    EncoderPkt enc;
    memcpy(&enc, payload, sizeof(EncoderPkt));
    // Optional wheel pulse counts from C3 bridge (valid_mask == 0 when disabled by default)
  }
}

// Streaming parser helper for serial channels
void process_serial_stream(Stream &serial, RoverFrameParser &parser, char *ascii_buf, uint8_t &ascii_idx, bool is_uart0) {
  while (serial.available() > 0) {
    int c = serial.read();
    if (c < 0) break;
    uint8_t b = (uint8_t)c;
    if (is_uart0) diag_uart0_bytes++;

    // Check binary framing
    if (rover_parser_feed(&parser, b)) {
      if (is_uart0) diag_uart0_frames++;
      else diag_cdc_frames++;
      handle_binary_frame(parser.msg_type, parser.payload, parser.len);
      ascii_idx = 0; // Binary frame completion resets ASCII buffer
    }

    // Only process ASCII characters when NOT in middle of a binary frame
    if (parser.state == PARSER_SEEK_SYNC0) {
      if (b == '\n' || b == '\r') {
        if (ascii_idx > 0) {
          ascii_buf[ascii_idx] = '\0';
          handle_ascii_line(ascii_buf, ascii_idx);
          ascii_idx = 0;
        }
      } else if (b >= 32 && b <= 126) {
        if (ascii_idx < 63) {
          ascii_buf[ascii_idx++] = (char)b;
        } else {
          ascii_idx = 0; // Buffer overflow reset
        }
      }
    }
  }
}

// ==============================================================================
// CORE 0: Motor PWM + 100 Hz Control Loop + IMU AHRS + Dead Reckoning
// ==============================================================================
bool init_hw_done = false;
bool init_i2c_started = false;

void setup() {
  // Initialize USB CDC & onboard LED first; defer all external GPIO/UART/PWM/I2C until 800ms
  Serial.begin(115200);

  rover_parser_init(&parser_uart0);
  rover_parser_init(&parser_cdc);

  analogReadResolution(12);
  pinMode(PIN_BATTERY_ADC, INPUT);
  pinMode(PIN_LED_ONBOARD, OUTPUT);
  digitalWrite(PIN_LED_ONBOARD, HIGH);
  pinMode(PIN_ENCODER_OPTIONAL, INPUT_PULLUP);
  for (int i = 0; i < 64; ++i) shared_tof8_mm[i] = TofProjectionMecanum::TOF_INVALID_MM;
}

void loop() {
  static uint32_t last_tick_us = 0;
  static uint32_t last_telem_ms = 0;
  static uint32_t last_ascii_tel_ms = 0;
  static uint32_t last_diag_ms = 0;
  static uint32_t last_blink_ms = 0;
  static char ascii_buf_uart0[64]; static uint8_t ascii_idx_uart0 = 0;
  static char ascii_buf_cdc[64];   static uint8_t ascii_idx_cdc = 0;

  uint32_t now_boot = millis();
  if (!init_hw_done) {
    if (now_boot - last_blink_ms >= 100u) {
      last_blink_ms = now_boot;
      digitalWrite(PIN_LED_ONBOARD, !digitalRead(PIN_LED_ONBOARD));
    }
    if (now_boot < 800u) {
      delay(2);
      return;
    }
    init_hw_done = true;
    Serial1.setTX(PIN_UART0_TX);
    Serial1.setRX(PIN_UART0_RX);
    Serial1.begin(ROVER_UART0_BAUD);
    motors.begin();
    last_tick_us = micros();
    last_telem_ms = now_boot;
    last_ascii_tel_ms = now_boot;
    last_diag_ms = now_boot;
  }

  static uint32_t next_boot_step_ms = 1400u;
  if (boot_stage < 8u && now_boot >= next_boot_step_ms) {
    if (boot_stage == 0u) {
      boot_stage = 1u;
      SparkFun_VL53L5CX_IO::s_keepaliveHook = pump_boot_keepalive_cb;
      pump_boot_keepalive(true);
      {
        const char *bmsg = "[BOOT] probing external I2C1 pull-ups...\n";
        cdc_write_nb(bmsg, (int)strlen(bmsg), 64);
      }
      run_i2c_mux_scan_locked();
      i2c_devices_present = (diag_mux_ok || diag_direct_0x29 || diag_direct_0x68);
      if (i2c_devices_present) {
        if (diag_mux_ok) {
          mutex_enter_blocking(&i2c_mutex);
          i2c_mux.clock_hz = ROVER_I2C_FREQ;
          Wire1.setClock(ROVER_I2C_FREQ);
          if (!i2c_mux.probeMux(Wire1)) {
            i2c_mux.clock_hz = 100000u;
            Wire1.setClock(100000u);
          }
          mutex_exit(&i2c_mutex);
        }
        tof.bindBus(&i2c_mux, &i2c_mutex);
        next_boot_step_ms = millis() + 200u;
      } else {
        mutex_enter_blocking(&i2c_mutex);
        Wire1.end();
        pinMode(PIN_I2C1_SDA, INPUT);
        pinMode(PIN_I2C1_SCL, INPUT);
        mutex_exit(&i2c_mutex);
        boot_stage = 8u;
        init_i2c_started = true;
        core0_ready = true;
      }
      pump_boot_keepalive(true);
    } else if (boot_stage == 1u) {
      boot_stage = 2u;
      pump_boot_keepalive(true);
      ahrs.begin(Wire1, &i2c_mux, &i2c_mutex);
      pump_boot_keepalive(true);
      next_boot_step_ms = millis() + 200u;
    } else if (boot_stage >= 2u && boot_stage <= 5u) {
      int s_idx = (int)(boot_stage - 2u);
      boot_stage++;
      pump_boot_keepalive(true);
      tof.initOneSideSensor(Wire1, &i2c_mutex, s_idx, false);
      pump_boot_keepalive(true);
      next_boot_step_ms = millis() + 200u;
    } else if (boot_stage == 6u) {
      boot_stage = 7u;
      pump_boot_keepalive(true);
      tof.initMatrix8x8(Wire1, &i2c_mutex);
      pump_boot_keepalive(true);
      boot_stage = 8u;
      init_i2c_started = true;
      core0_ready = true;
      {
        char b_line[128];
        int b_len = snprintf(b_line, sizeof(b_line),
                             "[BOOT] clk=%luk mux=%d ch=%02X imu=%d mag=%d@%u i2c_ok=%d\n",
                             (unsigned long)(i2c_mux.clock_hz / 1000u), diag_mux_ok ? 1 : 0,
                             diag_ch_mask, ahrs.imuReady ? 1 : 0, ahrs.magReady ? 1 : 0, (unsigned)ahrs.magMuxCh,
                             i2c_devices_present ? 1 : 0);
        cdc_write_nb(b_line, b_len, sizeof(b_line));
      }
    }
  }
  if (now_boot < 1100u && (now_boot - last_blink_ms >= 100u)) {
    last_blink_ms = now_boot;
    digitalWrite(PIN_LED_ONBOARD, !digitalRead(PIN_LED_ONBOARD));
  }

  // All USB CDC (Serial) and UART0 (Serial1) I/O stays strictly on Core 0 so TinyUSB never contends with Core 1
  process_serial_stream(Serial1, parser_uart0, ascii_buf_uart0, ascii_idx_uart0, true);
  process_serial_stream(Serial,  parser_cdc,   ascii_buf_cdc,   ascii_idx_cdc,  false);

  if (diag_scan_req) {
    diag_scan_req = false;
    bool was_present = i2c_devices_present;
    run_i2c_mux_scan_locked();
    bool now_present = (diag_mux_ok || diag_direct_0x29 || diag_direct_0x68);
    if (now_present) {
      if (diag_mux_ok) {
        mutex_enter_blocking(&i2c_mutex);
        i2c_mux.clock_hz = ROVER_I2C_FREQ;
        Wire1.setClock(ROVER_I2C_FREQ);
        if (!i2c_mux.probeMux(Wire1)) {
          i2c_mux.clock_hz = 100000u;
          Wire1.setClock(100000u);
        }
        mutex_exit(&i2c_mutex);
      }
      i2c_devices_present = true;
      if (!was_present) {
        ahrs.begin(Wire1, &i2c_mux, &i2c_mutex);
        tof.begin(Wire1, &i2c_mux, &i2c_mutex);
      }
    } else {
      i2c_devices_present = false;
      mutex_enter_blocking(&i2c_mutex);
      Wire1.end();
      pinMode(PIN_I2C1_SDA, INPUT);
      pinMode(PIN_I2C1_SCL, INPUT);
      mutex_exit(&i2c_mutex);
    }
  }

  uint32_t now_us = micros();

  // Strict 100 Hz (10 ms) Control Loop with elapsed dt tracking
  if (now_us - last_tick_us >= 10000) {
    float dt_sec = (float)(now_us - last_tick_us) * 1e-6f;
    if (dt_sec < 0.002f) dt_sec = 0.002f;
    else if (dt_sec > 0.080f) dt_sec = 0.080f;
    last_tick_us = now_us;
    uint32_t now_ms = millis();

    // 1. Check for incoming commands from Core 1
    mutex_enter_blocking(&data_mutex);
    if (shared_cmd.has_cfg) {
      motors.setConfig(shared_cmd.cfg_invert, shared_cmd.cfg_strafe_sign, shared_cmd.cfg_rot_sign,
                       shared_cmd.cfg_min_duty, shared_cmd.cfg_accel, shared_cmd.cfg_spin_ms);
      shared_cmd.has_cfg = false;
    }

    DriveMode cur_mode = shared_cmd.mode;
    uint8_t cur_flags = shared_cmd.flags;
    bool crash_prot_on = !(cur_flags & FLAG_CRASH_OFF);
    uint32_t last_cmd_ms = shared_cmd.last_cmd_time;
    float stick_x = shared_cmd.x;
    float stick_y = shared_cmd.y;
    float stick_z = shared_cmd.z;
    float cmd_speed = shared_cmd.speed;

    static float head_lock_target = 0.0f;
    static bool head_lock_inited = false;
    static float strafe_lock_target = 0.0f;
    static bool strafe_lock_active = false;

    if (shared_cmd.is_heading_reset) {
      ahrs.zeroYaw();
      head_lock_inited = false;
      strafe_lock_active = false;
      shared_cmd.is_heading_reset = false;
    }
    if (shared_cmd.calib_cmd != 0) {
      uint8_t cc = shared_cmd.calib_cmd;
      shared_cmd.calib_cmd = 0;
      if (cc == CAL_LEVEL) {
        ahrs.calibrateLevel();
      } else if (cc == CAL_GYRO) {
        ahrs.recalibrateGyro(Wire1, &i2c_mux, &i2c_mutex);
      } else if (cc == CAL_MAG_RESET) {
        ahrs.resetMagCal();
      }
    }

    if (shared_cmd.has_cmd) {
      if (shared_cmd.is_stop) {
        motors.stopAll();
        shared_cmd.is_stop = false;
      } else if (shared_cmd.is_macro) {
        motors.startMacro(shared_cmd.macro_id, shared_cmd.macro_dir);
        shared_cmd.is_macro = false;
      } else if (shared_cmd.is_single_wheel) {
        motors.setSingleWheel(shared_cmd.wheel_idx, shared_cmd.wheel_spd);
        shared_cmd.is_single_wheel = false;
      } else if (shared_cmd.is_raw_pwm) {
        motors.setRawMotors(shared_cmd.raw_pwm);
        shared_cmd.is_raw_pwm = false;
      }
      shared_cmd.has_cmd = false;
    }
    uint16_t cur_col[8];
    uint16_t cur_tof8[64];
    for (int i = 0; i < 8; ++i) cur_col[i] = shared_col_min[i];
    memcpy(cur_tof8, shared_tof8_mm, sizeof(cur_tof8));
    uint16_t cur_min_front = shared_min_front;
    uint16_t cur_l_clr = shared_left_clear;
    uint16_t cur_r_clr = shared_right_clear;
    uint16_t cur_fl_z = shared_fl_zone;
    uint16_t cur_fr_z = shared_fr_zone;
    uint16_t cur_sl = shared_side_left;
    uint16_t cur_sr = shared_side_right;
    uint16_t cur_rl = shared_rl;
    uint16_t cur_rr = shared_rr;
    bool cur_tof8_ok = shared_tof8_ok;
    TofOdomSnapshot cur_tof_snap = shared_tof_snap;
    mutex_exit(&data_mutex);

    // 2. Compute Forward & Strafe Velocities from Mecanum Kinematics + 12-Ray RF2O ToF Fusion
    float fwd_speed = (motors.current[0] + motors.current[1] + motors.current[2] + motors.current[3]) / 4.0f;
    float strafe_speed = (motors.current[0] - motors.current[1] - motors.current[2] + motors.current[3]) / 4.0f;

    if (boot_stage >= 2u && i2c_devices_present) {
      ahrs.step(Wire1, dt_sec, now_ms, motors.isMoving(), fwd_speed, strafe_speed,
                &i2c_mux, &i2c_mutex, &cur_tof_snap);
    }

    // 3. Dispatch All 10 Built Drive Modes, High-Speed Autonomy & Hybrid Tank/Holo Escape
    bool remote_alive = (last_cmd_ms > 0 && (now_ms - last_cmd_ms <= 1000));
    bool manual_override = (fabsf(stick_x) > 8.0f || fabsf(stick_y) > 8.0f || fabsf(stick_z) > 8.0f);
    bool is_auto_mode = (cur_mode == MODE_AUTO) || ((cur_flags & FLAG_AUTO) != 0);
    bool high_speed_auto = ((cur_flags & FLAG_TURBO) != 0) || (cmd_speed >= 78.0f);

    float drive_x = 0.0f, drive_y = 0.0f, drive_z = 0.0f, drive_spd = cmd_speed;
    float accel_mult = 1.0f;
    static float last_auto_x = 0.0f, last_auto_y = 0.0f, last_auto_z = 0.0f;

    if (is_auto_mode) {
      head_lock_inited = false;
      strafe_lock_active = false;
      if (manual_override) {
        drive_x = stick_x;
        drive_y = stick_y;
        drive_z = stick_z;
        drive_spd = (cur_flags & FLAG_TURBO) ? 100.0f : cmd_speed;
        last_auto_x = 0.0f; last_auto_y = 0.0f; last_auto_z = 0.0f;
      } else if (remote_alive) {
        drive_spd = (cur_flags & FLAG_TURBO) ? 100.0f : ((cmd_speed > 5.0f) ? cmd_speed : 55.0f);
        if (cur_flags & FLAG_CRAWL) drive_spd = fminf(drive_spd, 28.0f);
        if (high_speed_auto) accel_mult = 2.0f;
        autonomy.runHybridAutonomous(
            drive_x, drive_y, drive_z, drive_spd,
            cur_col, cur_tof8, cur_tof8_ok,
            cur_min_front, cur_l_clr, cur_r_clr,
            cur_sl, cur_sr, cur_rl, cur_rr,
            ahrs.imuReady, ahrs.pitch, ahrs.heading, ahrs.gzRadps,
            ahrs.linAccX, ahrs.linAccY,
            ahrs.odomX, ahrs.odomY,
            ahrs.impactDir, ahrs.impactUntil,
            last_auto_x, last_auto_y, last_auto_z,
            now_ms, dt_sec,
            high_speed_auto && !(cur_flags & FLAG_CRAWL),
            ahrs.tofOdom.slipRatio, ahrs.tofOdom.tofOdomLocked);
        last_auto_x = drive_x;
        last_auto_y = drive_y;
        last_auto_z = drive_z;
        drive_x *= 100.0f;
        drive_y *= 100.0f;
        drive_z *= 100.0f;
      } else {
        drive_x = 0; drive_y = 0; drive_z = 0;
        last_auto_x = 0; last_auto_y = 0; last_auto_z = 0;
      }
    } else {
      last_auto_x = 0; last_auto_y = 0; last_auto_z = 0;
      float nx = (fabsf(stick_x) < 5.0f) ? 0.0f : constrain(stick_x / 100.0f, -1.0f, 1.0f);
      float ny = (fabsf(stick_y) < 5.0f) ? 0.0f : constrain(stick_y / 100.0f, -1.0f, 1.0f);
      float nz = (fabsf(stick_z) < 5.0f) ? 0.0f : constrain(stick_z / 100.0f, -1.0f, 1.0f);
      drive_spd = (cmd_speed > 5.0f) ? cmd_speed : 55.0f;

      switch (cur_mode) {
        case MODE_NORMAL:
          accel_mult = 1.6f;
          break;
        case MODE_CRAWL:
          drive_spd = fminf(drive_spd, 28.0f);
          accel_mult = 0.45f;
          break;
        case MODE_CRUISE: {
          float m = hypotf(nx, ny);
          if (m > 0.05f) { nx /= m; ny /= m; } else { nx = 0.0f; ny = 0.0f; }
          drive_spd = (cmd_speed > 5.0f) ? fminf(drive_spd, 55.0f) : 48.0f;
          break;
        }
        case MODE_SPORT:
          drive_spd = 100.0f;
          accel_mult = 2.5f;
          break;
        case MODE_FIELD: {
          if (ahrs.imuReady) {
            float r = -ahrs.heading * DEG_TO_RAD;
            float fx = nx * cosf(r) - ny * sinf(r);
            float fy = nx * sinf(r) + ny * cosf(r);
            nx = fx; ny = fy;
          }
          break;
        }
        case MODE_HEADING_LOCK: {
          if (!head_lock_inited || !ahrs.imuReady) {
            head_lock_target = ahrs.heading;
            head_lock_inited = true;
          }
          if (fabsf(nz) > 0.08f) {
            head_lock_target = ahrs.heading;
          } else if (ahrs.imuReady) {
            float hErr = RoverAutonomy::wrapDeg(head_lock_target - ahrs.heading);
            nz = constrain(hErr * 0.035f, -0.70f, 0.70f);
          }
          break;
        }
        case MODE_DRIFT:
          nx = constrain(nx - 0.6f * nz * fabsf(ny), -1.0f, 1.0f);
          break;
        case MODE_ORBIT:
          nz = -0.7f * nx;
          break;
        case MODE_TANK:
          if (fabsf(nx) > fabsf(nz)) nz = nx;
          nx = 0.0f;
          accel_mult = 2.0f;
          break;
        default:
          break;
      }

      if (cur_mode != MODE_HEADING_LOCK) head_lock_inited = false;

      // Active straight-strafe gyro stabilization for holonomic modes
      bool is_pure_strafe = (fabsf(nz) < 0.05f) && (fabsf(nx) > 0.08f || fabsf(ny) > 0.08f);
      if (ahrs.imuReady && is_pure_strafe && cur_mode != MODE_HEADING_LOCK && cur_mode != MODE_TANK) {
        if (!strafe_lock_active) {
          strafe_lock_target = ahrs.heading;
          strafe_lock_active = true;
        }
        float hErr = RoverAutonomy::wrapDeg(strafe_lock_target - ahrs.heading);
        float yawDamp = ahrs.gzRadps * RAD_TO_DEG * 0.002f;
        nz = constrain(nz + hErr * 0.030f - yawDamp, -0.45f, 0.45f);
      } else {
        strafe_lock_active = false;
      }

      // Lateral mecanum roller efficiency compensation (closed-loop adaptive when ToF RF2O locked)
      if (cur_mode != MODE_TANK && fabsf(nx) > 0.05f) {
        float lat_boost = ahrs.tofOdom.tofOdomLocked
                              ? constrain(1.22f + 0.20f * ahrs.tofOdom.slipRatio, 1.15f, 1.42f)
                              : 1.25f;
        nx = constrain(nx * lat_boost, -1.0f, 1.0f);
      }

      if (cur_flags & FLAG_TURBO) {
        drive_spd = 100.0f;
        accel_mult = fmaxf(accel_mult, 3.0f);
      }
      if (cur_flags & FLAG_CRAWL) {
        drive_spd = fminf(drive_spd, 28.0f);
        accel_mult = fminf(accel_mult, 0.50f);
      }

      drive_x = nx * 100.0f;
      drive_y = ny * 100.0f;
      drive_z = nz * 100.0f;
    }

    motors.setTempAccelMult(accel_mult);

    // Apply Multi-Sensor Perimeter Crash Protection (8x8 + 4x VL53L0X + Impact)
    if (crash_prot_on) {
      float norm_x = drive_x / 100.0f;
      float norm_y = drive_y / 100.0f;
      float norm_z = drive_z / 100.0f;
      autonomy.applyCrashProtection(
          norm_x, norm_y, norm_z, drive_spd,
          cur_min_front, cur_sl, cur_sr, cur_rl, cur_rr,
          ahrs.impactDir, ahrs.impactUntil, now_ms);
      drive_x = norm_x * 100.0f;
      drive_y = norm_y * 100.0f;
      drive_z = norm_z * 100.0f;
    }

    // Set motor drive targets if not executing macro, single-wheel, or raw PWM
    if (!motors.macro_active && !shared_cmd.single_wheel_active && !shared_cmd.raw_pwm_active) {
      if (is_auto_mode) {
        if (remote_alive || manual_override) {
          motors.setDrive(drive_x, drive_y, drive_z, drive_spd);
        } else {
          motors.stopAll();
        }
      } else {
        if (remote_alive) {
          motors.setDrive(drive_x, drive_y, drive_z, drive_spd);
        } else {
          motors.stopAll();
        }
      }
    }

    // 4. Step Motor Controller (accel ramp, stiction kick, failsafe)
    motors.step(now_ms);

    // 5. Read Analog Battery & Radar
    uint16_t adc_raw = analogRead(PIN_BATTERY_ADC);
    float v_adc = ((float)adc_raw / 4095.0f) * 3.3f;
    uint16_t bat_mv = (uint16_t)(v_adc * BATTERY_DIVIDER_RATIO * 1000.0f);
    (void)bat_mv;

    // 6. Update Shared Telemetry
    static uint16_t telem_seq = 0;
    mutex_enter_blocking(&data_mutex);
    shared_telem.magic = 0xA7;
    shared_telem.type = PKT_TELEM;
    shared_telem.q[0] = (int16_t)(ahrs.fusion.q0 * 16384.0f);
    shared_telem.q[1] = (int16_t)(ahrs.fusion.q1 * 16384.0f);
    shared_telem.q[2] = (int16_t)(ahrs.fusion.q2 * 16384.0f);
    shared_telem.q[3] = (int16_t)(ahrs.fusion.q3 * 16384.0f);

    for (int i = 0; i < 3; i++) {
      shared_telem.gyro[i] = (int16_t)((ahrs.fusion.gyroRaw[i] - ahrs.fusion.gyroBias[i]) * RAD_TO_DEG * 16.0f);
      shared_telem.acc[i]  = (int16_t)(ahrs.lastAcc[i] * 1000.0f);
    }
    shared_telem.usMm[0] = cur_sl; // CH0 Left (+90 deg)
    shared_telem.usMm[1] = cur_sr; // CH1 Right (-90 deg)
    shared_telem.tofMm[0] = cur_fl_z;
    shared_telem.tofMm[1] = cur_fr_z;
    shared_telem.tofMm[2] = cur_rl; // CH2 RL (+135 deg)
    shared_telem.tofMm[3] = cur_rr; // CH3 RR (-135 deg)
    shared_telem.tofMm[4] = cur_min_front;

    if (ahrs.tofOdom.tofOdomLocked) {
      const float vx_mm = ahrs.tofOdom.vxBodyMps * 1000.0f;
      const float vx_lat = -ahrs.tofOdom.vyBodyMps * 1000.0f; // Right = +x in Mecanum mix
      const float vz_mm = -ahrs.gzRadps * 115.0f;             // Approx chassis radius 115 mm
      shared_telem.wheelMmS[0] = (int16_t)constrain(vx_mm + vx_lat + vz_mm, -2500.0f, 2500.0f);
      shared_telem.wheelMmS[1] = (int16_t)constrain(vx_mm - vx_lat - vz_mm, -2500.0f, 2500.0f);
      shared_telem.wheelMmS[2] = (int16_t)constrain(vx_mm - vx_lat + vz_mm, -2500.0f, 2500.0f);
      shared_telem.wheelMmS[3] = (int16_t)constrain(vx_mm + vx_lat - vz_mm, -2500.0f, 2500.0f);
    } else {
      for (int i = 0; i < 4; i++) {
        shared_telem.wheelMmS[i] = (int16_t)(motors.current[i] * 8.5f);
      }
    }
    float ox_cm = isfinite(ahrs.odomX) ? constrain(ahrs.odomX, -32767.0f, 32767.0f) : 0.0f;
    float oy_cm = isfinite(ahrs.odomY) ? constrain(ahrs.odomY, -32767.0f, 32767.0f) : 0.0f;
    shared_telem.posCm[0] = (int16_t)lroundf(ox_cm);
    shared_telem.posCm[1] = (int16_t)lroundf(oy_cm);
    // Pack autoState in low byte (& 0xFF) for C3/S3 compatibility, battery*100mV in high byte
    uint8_t decivolt = (uint8_t)constrain(bat_mv / 100u, 0u, 255u);
    shared_telem.batMv = ((uint16_t)decivolt << 8) | ((uint16_t)autonomy.autoState & 0xFFu);
    shared_telem.calFlags = (ahrs.imuReady ? CAL_GYRO_OK : 0) |
                            (ahrs.magReady ? CAL_MAG_OK : 0) |
                            (ahrs.tofOdom.tofOdomLocked ? CAL_LEVEL_OK : 0) |
                            (ahrs.fusion.stationary ? CAL_STILL : 0) |
                            (ahrs.impactDir != IMPACT_NONE ? FLAG_IMPACT : 0);
    shared_telem.magCoverage = (boot_stage < 8u) ? (uint8_t)(200u + boot_stage) : (uint8_t)(ahrs.fusion.magCoverage * 100.0f);
    shared_telem.seq = ++telem_seq;

    shared_heading = ahrs.heading;
    shared_pitch = ahrs.pitch;
    shared_dynJerk = ahrs.dynJerk;
    shared_vx_mps = ahrs.tofOdom.vxBodyMps;
    shared_vy_mps = ahrs.tofOdom.vyBodyMps;
    shared_speed_mps = ahrs.tofOdom.speedMps;
    shared_travel_dir_deg = ahrs.tofOdom.worldTravelDirDeg;
    shared_slip_ratio = ahrs.tofOdom.slipRatio;
    shared_obs_x = ahrs.tofOdom.obsX;
    shared_obs_y = ahrs.tofOdom.obsY;
    shared_active_mode = cur_mode;
    mutex_exit(&data_mutex);
  }

  uint32_t now = millis();
  static uint32_t last_tof8_uart_ms = 0;
  static uint32_t last_tof_poll_ms = 0;

  if (init_i2c_started && i2c_devices_present && (now - last_tof_poll_ms >= 28)) {
    last_tof_poll_ms = now;
    tof.update(Wire1, now, isfinite(ahrs.pitch) ? ahrs.pitch : 0.0f, &i2c_mutex, !motors.isMoving());
    for (int i = 0; i < 8; ++i) shared_col_min[i] = tof.col_min_mm[i];
    memcpy(shared_tof8_mm, tof.tof8_mm, sizeof(shared_tof8_mm));
    shared_min_front = tof.min_front_mm;
    shared_left_clear = tof.left_clear_mm;
    shared_right_clear = tof.right_clear_mm;
    shared_fl_zone = tof.front_left_zone_mm;
    shared_fr_zone = tof.front_right_zone_mm;
    shared_side_left = tof.sideLeftMm();
    shared_side_right = tof.sideRightMm();
    shared_rl = tof.rearLeftMm();
    shared_rr = tof.rearRightMm();
    shared_tof8_ok = tof.tof8_ready;
    shared_tof_snap.l5_ok = tof.tof8_ready;
    shared_tof_snap.l5_seq = tof.tof8_frame_count;
    shared_tof_snap.l5_ms = tof.tof8_last_frame_ms;
    for (int i = 0; i < 8; ++i) shared_tof_snap.col_min_mm[i] = tof.col_min_mm[i];
    for (int k = 0; k < 4; ++k) {
      shared_tof_snap.l0x_mm[k] = tof.side[k].mm;
      shared_tof_snap.l0x_seq[k] = tof.side[k].sample_seq;
      shared_tof_snap.l0x_ms[k] = tof.side[k].last_read_ms;
    }
  }

  // 50 Hz Binary Telemetry Dispatch over UART0 (C3 ESP-NOW)
  if (now - last_telem_ms >= 20) {
    last_telem_ms = now;

    TelemPkt t;
    mutex_enter_blocking(&data_mutex);
    t = shared_telem;
    mutex_exit(&data_mutex);

    uint8_t tx_frame[sizeof(TelemPkt) + 6];
    size_t frame_len = rover_pack_frame(MSG_TELEM, &t, sizeof(t), tx_frame, sizeof(tx_frame));
    if (frame_len > 0) {
      Serial1.write(tx_frame, frame_len);
    }
  }

  // 10 Hz 8x8 Column Minimums & Mode Dispatch over UART0 (C3 ESP-NOW -> S3 -> Dashboard)
  if (now - last_tof8_uart_ms >= 100) {
    last_tof8_uart_ms = now;

    Tof8ColPkt t8 = {};
    mutex_enter_blocking(&data_mutex);
    for (int i = 0; i < 8; ++i) t8.col_min_mm[i] = shared_col_min[i];
    t8.tof8_ok = shared_tof8_ok ? 1u : 0u;
    t8.mode = (uint8_t)shared_active_mode;
    t8.seq = shared_telem.seq;
    mutex_exit(&data_mutex);

    uint8_t tx_frame[sizeof(Tof8ColPkt) + 6];
    size_t frame_len = rover_pack_frame(MSG_TOF8, &t8, sizeof(t8), tx_frame, sizeof(tx_frame));
    if (frame_len > 0) {
      Serial1.write(tx_frame, frame_len);
    }
  }

  // 5 Hz ASCII Telemetry on USB CDC
  if (now - last_ascii_tel_ms >= 200) {
    last_ascii_tel_ms = now;
    mutex_enter_blocking(&data_mutex);
    float hd = shared_heading;
    uint16_t u0 = shared_telem.usMm[0];
    uint16_t u1 = shared_telem.usMm[1];
    uint16_t tf0 = shared_telem.tofMm[0];
    uint16_t tf1 = shared_telem.tofMm[1];
    uint16_t tf2 = shared_telem.tofMm[2];
    uint16_t tf3 = shared_telem.tofMm[3];
    uint16_t tf4 = shared_telem.tofMm[4];
    uint16_t st = shared_telem.batMv & 0xFFu;
    uint16_t cols[8];
    for (int i = 0; i < 8; ++i) cols[i] = shared_col_min[i];
    float ovx = shared_vx_mps, ovy = shared_vy_mps, ospd = shared_speed_mps;
    float odir = shared_travel_dir_deg, oslip = shared_slip_ratio;
    float oox = shared_obs_x, ooy = shared_obs_y;
    int16_t px = shared_telem.posCm[0], py = shared_telem.posCm[1];
    mutex_exit(&data_mutex);

    char r_line[160];
    int r_len = snprintf(r_line, sizeof(r_line), "R,%.2f,%u,%u,%u,%u,%u,%u,%u,%d\n", hd, u0, u1, tf0, tf1, tf2, tf3, tf4, (int)st);
    if (Serial) {
      cdc_write_nb(r_line, r_len, sizeof(r_line));
      int c_len = snprintf(r_line, sizeof(r_line), "TOF8,%u,%u,%u,%u,%u,%u,%u,%u\n",
                           cols[0], cols[1], cols[2], cols[3], cols[4], cols[5], cols[6], cols[7]);
      cdc_write_nb(r_line, c_len, sizeof(r_line));
      int o_len = snprintf(r_line, sizeof(r_line), "O,%.3f,%.3f,%.3f,%.1f,%.2f,%.1f,%.1f,%d,%d\n",
                           ovx, ovy, ospd, odir, oslip, oox, ooy, (int)px, (int)py);
      cdc_write_nb(r_line, o_len, sizeof(r_line));
    }
  }

  // 1 Hz Hardware Diagnostics on USB CDC + 2 Hz LED Heartbeat
  static uint32_t last_hb_ms = 0;
  if (now - last_hb_ms >= 500) {
    last_hb_ms = now;
    digitalWrite(PIN_LED_ONBOARD, !digitalRead(PIN_LED_ONBOARD));
  }
  if (now - last_diag_ms >= 1000) {
    last_diag_ms = now;
    if (Serial) {
      bool r_alive = (shared_cmd.last_cmd_time > 0 && (now - shared_cmd.last_cmd_time <= 1000));
      char d_line[192];
      int d_len = snprintf(
          d_line, sizeof(d_line),
          "[DIAG] clk=%luk mux=%d ch=%02X(29:%02X 68:%02X mg:%02X) dir29=%d dir68=%d imu=%d mag=%d@%u l0x=%d%d%d%d tof8=%d uart0_b=%lu u0_f=%lu ovf=%d alive=%d cur=%.0f,%.0f,%.0f,%.0f\n",
          (unsigned long)(i2c_mux.clock_hz / 1000u), diag_mux_ok ? 1 : 0,
          diag_ch_mask, diag_ch_0x29, diag_ch_0x68, diag_ch_mag,
          diag_direct_0x29 ? 1 : 0, diag_direct_0x68 ? 1 : 0,
          ahrs.imuReady ? 1 : 0, ahrs.magReady ? 1 : 0, (unsigned)ahrs.magMuxCh,
          tof.side[0].ready ? 1 : 0, tof.side[1].ready ? 1 : 0, tof.side[2].ready ? 1 : 0, tof.side[3].ready ? 1 : 0,
          tof.tof8_ready ? 1 : 0,
          (unsigned long)diag_uart0_bytes, (unsigned long)diag_uart0_frames,
          Serial1.overflow() ? 1 : 0, r_alive ? 1 : 0,
          motors.current[0], motors.current[1], motors.current[2], motors.current[3]);
      cdc_write_nb(d_line, d_len, sizeof(d_line));
    }
  }
}
