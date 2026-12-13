#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_VL53L0X.h>
#include <pico/mutex.h>
#include "pins.h"
#include "i2c_mux.h"
#include "tof_projection_mecanum.h"
#include "src/vl53l5cx/SparkFun_VL53L5CX_Library.h"

namespace MuxToFInternal {
  inline TcaMux *g_mux = nullptr;
  inline bool selectCh4Hook(TwoWire &wire) {
    return (g_mux != nullptr) ? g_mux->selectUnchecked(wire, MUX_CH_TOF_8X8) : true;
  }
}

struct VL0XChannel {
  Adafruit_VL53L0X sensor;
  uint8_t mux_ch = 0;
  bool ready = false;
  uint16_t mm = 0;
  uint32_t last_read_ms = 0;
  uint32_t sample_seq = 0;
  uint16_t buf[5] = {0, 0, 0, 0, 0};
  uint8_t idx = 0;
  uint8_t count = 0;
  uint8_t spike_count = 0;
  uint8_t misses = 0;
};

class MuxToFSuite {
public:
  // Perimeter 4x VL53L0X: [0]=Left (CH0 +90), [1]=Right (CH1 -90), [2]=RL (CH2 +135), [3]=RR (CH3 -135)
  VL0XChannel side[4];

  // Forward 8x8 Mast VL53L5CX (CH4)
  SparkFun_VL53L5CX imager;
  VL53L5CX_ResultsData results;
  bool tof8_ready = false;
  bool tof8_uploading = false;
  uint16_t tof8_mm[64];
  uint16_t col_min_mm[8];
  uint16_t min_front_mm = TofProjectionMecanum::TOF_INVALID_MM;
  uint16_t front_left_zone_mm = TofProjectionMecanum::TOF_INVALID_MM;
  uint16_t front_right_zone_mm = TofProjectionMecanum::TOF_INVALID_MM;
  uint16_t left_clear_mm = TofProjectionMecanum::TOF_INVALID_MM;
  uint16_t right_clear_mm = TofProjectionMecanum::TOF_INVALID_MM;
  uint32_t tof8_last_frame_ms = 0;
  uint32_t tof8_frame_count = 0;
  uint32_t tof8_dropouts = 0;
  uint8_t tof8_read_fails = 0;

  uint32_t last_l0x_retry_ms = 0;
  uint32_t last_l5_retry_ms = 0;
  uint32_t l5_retry_backoff_ms = 2500u;

  MuxToFSuite() {
    side[0].mux_ch = MUX_CH_TOF_LEFT;
    side[1].mux_ch = MUX_CH_TOF_RIGHT;
    side[2].mux_ch = MUX_CH_TOF_RL;
    side[3].mux_ch = MUX_CH_TOF_RR;
    for (int i = 0; i < 64; ++i) tof8_mm[i] = TofProjectionMecanum::TOF_INVALID_MM;
    for (int c = 0; c < 8; ++c) col_min_mm[c] = TofProjectionMecanum::TOF_INVALID_MM;
  }

  void bindBus(TcaMux *mux, mutex_t *i2c_lock) {
    mux_ = mux;
    MuxToFInternal::g_mux = mux;
    SparkFun_VL53L5CX_IO::s_busMutex = i2c_lock;
    SparkFun_VL53L5CX_IO::s_preTransferHook = MuxToFInternal::selectCh4Hook;
  }

  void begin(TwoWire &wire, TcaMux *mux, mutex_t *i2c_lock) {
    bindBus(mux, i2c_lock);
    initSideSensors(wire, i2c_lock, false);
    initMatrix8x8(wire, i2c_lock);
  }

  bool initOneSideSensor(TwoWire &wire, mutex_t *i2c_lock, int i, bool only_missing = false) {
    if (i < 0 || i >= 4) return false;
    if (only_missing && side[i].ready) return true;
    side[i].ready = false;
    bool ok = false;
    {
      ScopedMuxLock lk(i2c_lock, mux_, wire, (int8_t)side[i].mux_ch);
      if (lk.ok) {
        wire.beginTransmission(0x29);
        if (wire.endTransmission() == 0) {
          wire.beginTransmission(0x29);
          wire.write((uint8_t)0xC0);
          uint8_t model_id = 0;
          if (wire.endTransmission(false) == 0 && wire.requestFrom((uint8_t)0x29, (uint8_t)1) == 1) {
            model_id = wire.read();
          }
          if (model_id == 0xEE && side[i].sensor.begin(0x29, false, &wire)) {
            side[i].sensor.configSensor(Adafruit_VL53L0X::VL53L0X_SENSE_HIGH_SPEED);
            side[i].sensor.startRangeContinuous(50);
            side[i].ready = true;
            side[i].last_read_ms = millis();
            side[i].misses = 0;
            ok = true;
          }
        }
      }
    }
    if (SparkFun_VL53L5CX_IO::s_keepaliveHook != nullptr) {
      SparkFun_VL53L5CX_IO::s_keepaliveHook();
    }
    last_l0x_retry_ms = millis();
    return ok;
  }

  void initSideSensors(TwoWire &wire, mutex_t *i2c_lock, bool only_missing) {
    if (mux_) mux_->invalidate();
    for (int i = 0; i < 4; ++i) {
      if (only_missing && side[i].ready) continue;
      initOneSideSensor(wire, i2c_lock, i, only_missing);
      delay(15);
    }
    last_l0x_retry_ms = millis();
  }

  bool initMatrix8x8(TwoWire &wire, mutex_t *i2c_lock) {
    tof8_ready = false;
    auto bumpBackoff = [this]() {
      last_l5_retry_ms = millis();
      l5_retry_backoff_ms = (l5_retry_backoff_ms < 5000u) ? 5000u : (l5_retry_backoff_ms * 2u);
      if (l5_retry_backoff_ms > 30000u) l5_retry_backoff_ms = 30000u;
    };
    bool ch4_acked = false;
    {
      if (mux_) mux_->invalidate();
      ScopedMuxLock lk(i2c_lock, mux_, wire, MUX_CH_TOF_8X8);
      if (!lk.ok) {
        bumpBackoff();
        return false;
      }
      wire.beginTransmission(0x29);
      if (wire.endTransmission() != 0) {
        // Fast abort if CH4 NACKs 0x29 while mux is alive and SDA is idle HIGH
        if (digitalRead(PIN_I2C1_SDA) == LOW && mux_) {
          mux_->recoverBus(wire, PIN_I2C1_SDA, PIN_I2C1_SCL);
          if (mux_->selectUnchecked(wire, MUX_CH_TOF_8X8)) {
            wire.beginTransmission(0x29);
            ch4_acked = (wire.endTransmission() == 0);
          }
        }
        if (!ch4_acked) {
          bumpBackoff();
          return false;
        }
      }
      ch4_acked = true;
    }

    if (tof8_dropouts > 0 && mux_) {
      uint32_t clk = (tof8_dropouts >= 3) ? 100000u : ((tof8_dropouts >= 2) ? 150000u : 250000u);
      mux_->clock_hz = clk;
      ScopedMuxLock lk(i2c_lock, mux_, wire, MUX_CH_TOF_8X8);
      wire.setClock(clk);
    }

    tof8_uploading = true;
    // begin() transfers ~84KB ULD firmware across 64-byte mutexed chunks so Core 0 AHRS stays responsive
    bool ok = imager.begin(0x29, wire);
    tof8_uploading = false;
    if (!ok) {
      if (ch4_acked) tof8_dropouts++;
      bumpBackoff();
      return false;
    }

    imager.setWireMaxPacketSize(64);
    bool prof_ok = true;
    prof_ok &= imager.setResolution(VL53L5CX_RESOLUTION_8X8);
    prof_ok &= imager.setRangingFrequency(15);
    prof_ok &= imager.setSharpenerPercent(20u);
    prof_ok &= imager.startRanging();
    if (!prof_ok) {
      if (ch4_acked) tof8_dropouts++;
      bumpBackoff();
      return false;
    }

    tof8_ready = true;
    tof8_read_fails = 0;
    l5_retry_backoff_ms = 2500u;
    tof8_last_frame_ms = millis();
    last_l5_retry_ms = tof8_last_frame_ms;
    return true;
  }

  void update(TwoWire &wire, uint32_t now, float tof_pitch_deg, mutex_t *i2c_lock, bool allow_l5_reinit = true) {
    if (mux_) mux_->invalidate();
    // 1. Poll & recover 4x VL53L0X perimeter channels
    bool any_l0x_offline = false;
    for (int i = 0; i < 4; ++i) {
      if (side[i].ready && (now - side[i].last_read_ms > 2500u)) {
        side[i].ready = false;
        side[i].mm = 0;
        side[i].count = 0;
        side[i].idx = 0;
      }
      if (!side[i].ready) any_l0x_offline = true;
    }
    if (any_l0x_offline && (now - last_l0x_retry_ms >= 5000u)) {
      initSideSensors(wire, i2c_lock, true);
    }

    for (int i = 0; i < 4; ++i) {
      if (!side[i].ready) continue;
      bool complete = false;
      uint16_t raw = 0;
      uint8_t st = 0;
      {
        ScopedMuxLock lk(i2c_lock, mux_, wire, (int8_t)side[i].mux_ch);
        if (lk.ok) {
          complete = side[i].sensor.isRangeComplete();
          if (complete) {
            raw = side[i].sensor.readRangeResult();
            st = side[i].sensor.readRangeStatus();
          }
        }
      }
      if (complete) {
        if (st != 4 && raw >= 25 && raw <= 1900) {
          side[i].misses = 0;
          side[i].last_read_ms = now;
          bool is_spike = false;
          if (side[i].mm > 0 && abs((int)raw - (int)side[i].mm) > 250) {
            if (++side[i].spike_count < 2) {
              is_spike = true;
            } else {
              for (int k = 0; k < 5; ++k) side[i].buf[k] = raw;
              side[i].count = 5;
              side[i].idx = 0;
              side[i].spike_count = 0;
              side[i].mm = raw;
            }
          } else {
            side[i].spike_count = 0;
          }
          if (!is_spike) {
            side[i].buf[side[i].idx] = raw;
            side[i].idx = (side[i].idx + 1) % 5;
            if (side[i].count < 5) side[i].count++;
            side[i].mm = computeMedian(side[i].buf, side[i].count);
          }
          side[i].sample_seq++;
        } else {
          if (++side[i].misses >= 4) {
            side[i].mm = 0;
            side[i].count = 0;
            side[i].idx = 0;
          }
        }
      }
    }

    // 2. Poll & recover CH4 VL53L5CX 8x8 Matrix
    if (!tof8_ready) {
      if (allow_l5_reinit && (now - last_l5_retry_ms >= l5_retry_backoff_ms)) {
        initMatrix8x8(wire, i2c_lock);
      }
      return;
    }

    if (imager.isDataReady()) {
      if (imager.getRangingData(&results)) {
        tof8_read_fails = 0;
        tof8_last_frame_ms = now;
        tof8_frame_count++;
        for (int i = 0; i < 64; ++i) {
          const uint8_t st = results.target_status[i];
          const int16_t dist = results.distance_mm[i];
          const bool valid_st = (st == 5u || st == 9u);
          tof8_mm[i] = (!valid_st || dist < 15 || dist >= (int16_t)TofProjectionMecanum::TOF_INVALID_MM)
                           ? TofProjectionMecanum::TOF_INVALID_MM
                           : (uint16_t)dist;
        }
        TofProjectionMecanum::computeClearances(
            tof8_mm, true, tof_pitch_deg,
            col_min_mm, min_front_mm,
            front_left_zone_mm, front_right_zone_mm,
            left_clear_mm, right_clear_mm);
      } else {
        if (++tof8_read_fails >= 6) {
          tof8_read_fails = 0;
          tof8_dropouts++;
          tof8_ready = false;
          last_l5_retry_ms = now;
        }
      }
    } else if (now - tof8_last_frame_ms >= 1500u) {
      tof8_dropouts++;
      tof8_ready = false;
      last_l5_retry_ms = now;
    }
  }

  // Exact telemetry / perimeter accessors
  uint16_t sideLeftMm()  const { return side[0].mm; } // CH0 (+90 deg) -> usMm[0]
  uint16_t sideRightMm() const { return side[1].mm; } // CH1 (-90 deg) -> usMm[1]
  uint16_t rearLeftMm()  const { return side[2].mm; } // CH2 (+135 deg)-> tofMm[2]
  uint16_t rearRightMm() const { return side[3].mm; } // CH3 (-135 deg)-> tofMm[3]

private:
  TcaMux *mux_ = nullptr;

  static uint16_t computeMedian(const uint16_t *buf, uint8_t n) {
    if (n == 0) return 0;
    if (n == 1) return buf[0];
    uint16_t s[5];
    for (uint8_t i = 0; i < n; ++i) s[i] = buf[i];
    for (uint8_t i = 0; i < n - 1; ++i) {
      for (uint8_t j = i + 1; j < n; ++j) {
        if (s[i] > s[j]) { uint16_t t = s[i]; s[i] = s[j]; s[j] = t; }
      }
    }
    return s[n / 2];
  }
};
