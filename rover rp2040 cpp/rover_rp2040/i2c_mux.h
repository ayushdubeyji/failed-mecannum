#pragma once
#include <Arduino.h>
#include <Wire.h>
#if defined(ARDUINO_ARCH_RP2040)
#include <pico/mutex.h>
#endif
#include "pins.h"

class TcaMux {
public:
  uint8_t addr;
  int8_t cached_ch = -1;
  uint32_t clock_hz = ROVER_I2C_FREQ;

  explicit TcaMux(uint8_t i2c_addr = TCA9548A_ADDR) : addr(i2c_addr) {}

  bool selectUnchecked(TwoWire &wire, int8_t ch) {
    if (ch == cached_ch) return true;
    uint8_t mask = (ch >= 0 && ch < 8) ? (uint8_t)(1U << (uint8_t)ch) : 0U;
    wire.beginTransmission(addr);
    wire.write(mask);
    if (wire.endTransmission() != 0) {
      cached_ch = -1;
      return false;
    }
    cached_ch = ch;
    return true;
  }

  void invalidate() { cached_ch = -1; }

  bool probe(TwoWire &wire, int8_t ch, uint8_t dev_addr) {
    if (ch >= 0) {
      if (!selectUnchecked(wire, ch)) return false;
    }
    wire.beginTransmission(dev_addr);
    return (wire.endTransmission() == 0);
  }

  bool probeMux(TwoWire &wire) {
    wire.beginTransmission(addr);
    return (wire.endTransmission() == 0);
  }

  void disableAll(TwoWire &wire) {
    wire.beginTransmission(addr);
    wire.write((uint8_t)0x00);
    wire.endTransmission();
    cached_ch = -1;
  }

  void recoverBus(TwoWire &wire, uint8_t sda_pin, uint8_t scl_pin) {
    wire.end();
    pinMode(sda_pin, INPUT_PULLUP);
    pinMode(scl_pin, INPUT_PULLUP);
    delay(2);
    if (digitalRead(sda_pin) == LOW) {
      pinMode(scl_pin, OUTPUT);
      for (int p = 0; p < 9; ++p) {
        digitalWrite(scl_pin, LOW);
        delayMicroseconds(6);
        digitalWrite(scl_pin, HIGH);
        delayMicroseconds(6);
        if (digitalRead(sda_pin) == HIGH) break;
      }
      pinMode(sda_pin, OUTPUT);
      digitalWrite(sda_pin, LOW);
      delayMicroseconds(6);
      digitalWrite(scl_pin, HIGH);
      delayMicroseconds(6);
      pinMode(sda_pin, INPUT_PULLUP);
      pinMode(scl_pin, INPUT_PULLUP);
      delay(1);
    }
    wire.setSDA(sda_pin);
    wire.setSCL(scl_pin);
    wire.setTimeout(25, true);
    wire.begin();
    wire.setClock(clock_hz);
    cached_ch = -1;
  }
};

#if defined(ARDUINO_ARCH_RP2040)
struct ScopedMuxLock {
  mutex_t *mtx;
  bool ok = false;
  ScopedMuxLock(mutex_t *m, TcaMux *mux, TwoWire &w, int8_t ch) : mtx(m) {
    if (mtx) mutex_enter_blocking(mtx);
    ok = (mux != nullptr) ? mux->selectUnchecked(w, ch) : true;
  }
  ~ScopedMuxLock() {
    if (mtx) mutex_exit(mtx);
  }
};
#endif
