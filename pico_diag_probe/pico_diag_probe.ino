#include <Arduino.h>
#include <Wire.h>

// Isolated Single-Core Hardware Probe for 40-pin Raspberry Pi Pico
// Tests: USB CDC, GP25 LED, I2C1 (GP2/GP3) + TCA9548A (0x70) CH0..CH7,
// raw MPU6050/Mag/VL53x register IDs, UART0 (GP0/GP1 921600), and DRV8833 (GP8..GP15).

static const uint8_t MOTOR_FWD[4] = {9, 12, 11, 14};
static const uint8_t MOTOR_BCK[4] = {8, 13, 10, 15};
static const char *MOTOR_NAMES[4] = {"FL(GP8/9)", "FR(GP12/13)", "RL(GP10/11)", "RR(GP14/15)"};

uint32_t uart0_rx_bytes = 0;
uint32_t uart0_magic_hits = 0;
int8_t test_wheel = -1;
uint32_t test_until_ms = 0;

uint8_t readReg(uint8_t addr, uint8_t reg, bool *ok = nullptr) {
  Wire1.beginTransmission(addr);
  Wire1.write(reg);
  if (Wire1.endTransmission(false) != 0) {
    if (ok) *ok = false;
    return 0;
  }
  if (Wire1.requestFrom((int)addr, 1) != 1) {
    if (ok) *ok = false;
    return 0;
  }
  if (ok) *ok = true;
  return Wire1.read();
}

bool probeAddr(uint8_t addr) {
  Wire1.beginTransmission(addr);
  return (Wire1.endTransmission() == 0);
}

void runI2cScan() {
  Wire1.end();
  pinMode(2, INPUT_PULLUP);
  pinMode(3, INPUT_PULLUP);
  bool sda_idle = digitalRead(2);
  bool scl_idle = digitalRead(3);
  if (!sda_idle || !scl_idle) {
    Serial.printf("[PROBE] I2C1 BUS HELD LOW! GP2(SDA)=%d GP3(SCL)=%d (check wiring/pullups/power)\n",
                  sda_idle ? 1 : 0, scl_idle ? 1 : 0);
    return;
  }
  Wire1.setSDA(2);
  Wire1.setSCL(3);
  Wire1.begin();
  Wire1.setClock(100000);
  bool mux_ok = probeAddr(0x70);
  Serial.printf("[PROBE] pins(GP2=%d GP3=%d) mux_0x70=%d dir(29:%d 68:%d 0D:%d)\n",
                sda_idle ? 1 : 0, scl_idle ? 1 : 0, mux_ok ? 1 : 0,
                probeAddr(0x29) ? 1 : 0, probeAddr(0x68) ? 1 : 0, probeAddr(0x0D) ? 1 : 0);

  if (!mux_ok) return;

  for (uint8_t ch = 0; ch < 8; ch++) {
    Wire1.beginTransmission(0x70);
    Wire1.write((uint8_t)(1U << ch));
    if (Wire1.endTransmission() != 0) continue;

    String found = "";
    for (uint8_t a = 0x08; a <= 0x77; a++) {
      if (a == 0x70) continue;
      if (probeAddr(a)) {
        char buf[16];
        snprintf(buf, sizeof(buf), "0x%02X", a);
        if (found.length() > 0) found += ",";
        found += buf;
        if (a == 0x68 || a == 0x69) {
          bool ok = false;
          uint8_t who = readReg(a, 0x75, &ok);
          snprintf(buf, sizeof(buf), "(w:%02X)", ok ? who : 0xFF);
          found += buf;
        } else if (a == 0x29) {
          bool ok = false;
          uint8_t id0 = readReg(a, 0xC0, &ok);
          snprintf(buf, sizeof(buf), "(id:%02X)", ok ? id0 : 0xFF);
          found += buf;
        }
      }
    }
    if (found.length() > 0) {
      Serial.printf("  CH%u -> %s\n", ch, found.c_str());
    }
  }
  Wire1.beginTransmission(0x70);
  Wire1.write((uint8_t)0x00);
  Wire1.endTransmission();
}

void stopMotors() {
  for (int i = 0; i < 4; i++) {
    digitalWrite(MOTOR_FWD[i], LOW);
    digitalWrite(MOTOR_BCK[i], LOW);
  }
  test_wheel = -1;
}

void setup() {
  Serial.begin(115200);
  pinMode(25, OUTPUT);
  for (int i = 0; i < 4; i++) {
    pinMode(MOTOR_FWD[i], OUTPUT);
    pinMode(MOTOR_BCK[i], OUTPUT);
  }
  stopMotors();

  Serial1.setTX(0);
  Serial1.setRX(1);
  Serial1.begin(921600);

  Wire1.setSDA(2);
  Wire1.setSCL(3);
  Wire1.setTimeout(25);
}

void loop() {
  static uint32_t last_scan_ms = 0;
  static uint32_t last_blink_ms = 0;
  uint32_t now = millis();

  while (Serial1.available() > 0) {
    int b = Serial1.read();
    if (b >= 0) {
      uart0_rx_bytes++;
      if ((uint8_t)b == 0xA5) uart0_magic_hits++;
    }
  }

  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c >= '0' && c <= '3') {
      stopMotors();
      test_wheel = c - '0';
      digitalWrite(MOTOR_FWD[test_wheel], HIGH);
      test_until_ms = now + 500;
      Serial.printf("[MOTOR] Driving %s FWD 500ms\n", MOTOR_NAMES[test_wheel]);
    } else if (c == 's' || c == 'S') {
      stopMotors();
      Serial.println("[MOTOR] STOP ALL");
    } else if (c == 'i' || c == 'I') {
      runI2cScan();
    }
  }

  if (test_wheel >= 0 && now >= test_until_ms) {
    stopMotors();
    Serial.println("[MOTOR] Pulse complete");
  }

  if (now - last_blink_ms >= 250) {
    last_blink_ms = now;
    digitalWrite(25, !digitalRead(25));
  }

  if (now - last_scan_ms >= 2000) {
    last_scan_ms = now;
    if (Serial) {
      runI2cScan();
      Serial.printf("[UART0] rx_bytes=%lu magic_0xA5=%lu | type '0'..'3' motor pulse, 'i' scan\n",
                    (unsigned long)uart0_rx_bytes, (unsigned long)uart0_magic_hits);
    }
  }
  delay(2);
}
