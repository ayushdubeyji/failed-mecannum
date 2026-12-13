#include <Arduino.h>

// Minimal Wired USB-Serial -> 2x DRV8833 Motor Test Firmware (No C3, No I2C, No ToF, No Servos)
// FL: GP9 FWD, GP8 BCK  (DRV8833-L IN2/IN1)
// FR: GP12 FWD, GP13 BCK (DRV8833-R IN1/IN2)
// RL: GP11 FWD, GP10 BCK (DRV8833-L IN4/IN3)
// RR: GP14 FWD, GP15 BCK (DRV8833-R IN3/IN4)

static const uint8_t PIN_FWD[4] = {9, 12, 11, 14};
static const uint8_t PIN_BCK[4] = {8, 13, 10, 15};

int target_pct[4] = {0, 0, 0, 0};
uint32_t last_cmd_ms = 0;

void applyWheel(int idx, int pct) {
  if (idx < 0 || idx > 3) return;
  pct = constrain(pct, -100, 100);
  target_pct[idx] = pct;
  if (pct > 0) {
    uint32_t duty = (uint32_t)map(pct, 1, 100, 18000, 65535);
    analogWrite(PIN_BCK[idx], 0);
    analogWrite(PIN_FWD[idx], duty);
  } else if (pct < 0) {
    uint32_t duty = (uint32_t)map(-pct, 1, 100, 18000, 65535);
    analogWrite(PIN_FWD[idx], 0);
    analogWrite(PIN_BCK[idx], duty);
  } else {
    analogWrite(PIN_FWD[idx], 0);
    analogWrite(PIN_BCK[idx], 0);
  }
}

void stopAll() {
  for (int i = 0; i < 4; i++) applyWheel(i, 0);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, HIGH);

  analogWriteFreq(20000);
  analogWriteRange(65535);
  for (int i = 0; i < 4; i++) {
    pinMode(PIN_FWD[i], OUTPUT);
    pinMode(PIN_BCK[i], OUTPUT);
    analogWrite(PIN_FWD[i], 0);
    analogWrite(PIN_BCK[i], 0);
  }
  last_cmd_ms = millis();
}

void loop() {
  static char buf[64];
  static uint8_t idx = 0;
  static uint32_t last_blink_ms = 0;
  static uint32_t last_tel_ms = 0;
  uint32_t now = millis();

  while (Serial.available() > 0) {
    int c = Serial.read();
    if (c < 0) break;
    if (c == '\n' || c == '\r') {
      if (idx > 0) {
        buf[idx] = '\0';
        last_cmd_ms = now;
        if (buf[0] == 'S' || buf[0] == 's') {
          stopAll();
        } else if (buf[0] == 'W') {
          int w = 0, spd = 0;
          if (sscanf(buf, "W,%d,%d", &w, &spd) == 2) {
            stopAll();
            applyWheel(w, spd);
          }
        } else if (buf[0] == 'D') {
          int f0 = 0, f1 = 0, r0 = 0, r1 = 0;
          if (sscanf(buf, "D,%d,%d,%d,%d", &f0, &f1, &r0, &r1) == 4) {
            applyWheel(0, f0);
            applyWheel(1, f1);
            applyWheel(2, r0);
            applyWheel(3, r1);
          }
        }
        Serial.printf("ACK,%d,%d,%d,%d\n", target_pct[0], target_pct[1], target_pct[2], target_pct[3]);
        idx = 0;
      }
    } else if (c >= 32 && c <= 126 && idx < sizeof(buf) - 1) {
      buf[idx++] = (char)c;
    }
  }

  // Safety failsafe if no command/keepalive for 2.0s
  if (now - last_cmd_ms > 2000u) {
    bool moving = false;
    for (int i = 0; i < 4; i++) {
      if (target_pct[i] != 0) moving = true;
    }
    if (moving) stopAll();
  }

  if (now - last_blink_ms >= 250u) {
    last_blink_ms = now;
    digitalWrite(PIN_LED, !digitalRead(PIN_LED));
  }

  if (now - last_tel_ms >= 250u) {
    last_tel_ms = now;
    if (Serial) {
      Serial.printf("STAT,%d,%d,%d,%d\n", target_pct[0], target_pct[1], target_pct[2], target_pct[3]);
    }
  }
  delay(2);
}
