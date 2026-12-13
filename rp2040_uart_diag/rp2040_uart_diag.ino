#include <Arduino.h>
#include "C:/Users/dell/Desktop/rover/rover rp2040 cpp/rover_rp2040/rover_link.h"

void setup() {
  pinMode(25, OUTPUT);
  digitalWrite(25, HIGH);
  Serial.begin(115200);
  Serial1.setTX(0);
  Serial1.setRX(1);
  Serial1.begin(921600);
}

void loop() {
  static uint32_t last_led = 0, last_tx = 0, last_usb = 0, rx_cnt = 0;
  static uint16_t seq = 0;
  uint32_t now = millis();

  while (Serial1.available() > 0) { Serial1.read(); rx_cnt++; }

  if (now - last_led >= 500) {
    last_led = now;
    digitalWrite(25, !digitalRead(25));
  }
  if (now - last_tx >= 50) {
    last_tx = now;
    TelemPkt t = {};
    t.magic = 0xA7;
    t.type = PKT_TELEM;
    t.q[0] = 16384;
    t.tofMm[4] = 1234;
    t.seq = ++seq;
    uint8_t frame[sizeof(TelemPkt) + 6];
    size_t n = rover_pack_frame(MSG_TELEM, &t, sizeof(t), frame, sizeof(frame));
    if (n > 0) Serial1.write(frame, n);
  }
  if (now - last_usb >= 1000) {
    last_usb = now;
    if (Serial) Serial.printf("[UART_DIAG] seq=%u rx=%lu\n", seq, (unsigned long)rx_cnt);
  }
}
