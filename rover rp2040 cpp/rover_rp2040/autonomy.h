#pragma once
#include <Arduino.h>
#include <math.h>
#include "rover_link.h"
#include "pins.h"
#include "tof_projection_mecanum.h"
#include "local_map_2d.h"
#include "bio_nav_mecanum.h"

// ==============================================================================
// Hybrid Mecanum Autonomy Engine
//  - Default (~70%+): 2WD BioNav tank cruise (x=0, S-curve FTG + LocalMap2D)
//  - When Trapped / Stalled: Holonomic Mecanum Escapes (Strafe/Diag/Orbit/Shimmy)
// ==============================================================================
class RoverAutonomy {
public:
  AutoNavState autoState = AUTO_CRUISE_CLEAR;
  uint32_t autoStateStart = 0;
  uint32_t autoStateUntil = 0;
  float autoTargetHeading = 0.0f;
  int autoEscapeDir = 1;       // +1 Left (-x in Mecanum) / -1 Right (+x in Mecanum)
  float panLookDeg = 0.0f;     // Suggests GP4 servo look angle [-18..+18 deg]

  LocalMap2D localMap;
  BioNavMecanum::State bioNav;
  BioNavMecanum::MecanumStuckMonitor stuckMon;

  uint32_t lastEscapeMs = 0;
  uint8_t escapeRepeatCount = 0;
  uint32_t cleanDriveSinceMs = 0;
  uint32_t stallCooldownUntilMs = 0;
  uint32_t lastMapDecayMs = 0;
  float orbitStartYawRad = 0.0f;
  float holoLockYawRad = 0.0f;
  bool holoDiagForward = false;

  static inline float wrapDeg(float a) {
    if (!isfinite(a)) return 0.0f;
    a = fmodf(a + 180.0f, 360.0f);
    if (a < 0.0f) a += 360.0f;
    return a - 180.0f;
  }

  // Updated Multi-Sensor Crash Protection (8x8 + 4x VL53L0X + IMU Impact)
  void applyCrashProtection(float &x, float &y, float &z, float cur_spd,
                            uint16_t minFrontMm, uint16_t sideLeftMm, uint16_t sideRightMm,
                            uint16_t rlMm, uint16_t rrMm,
                            uint8_t impactDir, uint32_t impactUntil, uint32_t now_ms) {
    if (!isfinite(x)) x = 0.0f;
    if (!isfinite(y)) y = 0.0f;
    if (!isfinite(z)) z = 0.0f;
    if (!isfinite(cur_spd)) cur_spd = 0.0f;
    // 1. Physical IMU impact reflex overrides motion into obstacle
    if (now_ms < impactUntil && impactDir == IMPACT_FRONT && y > 0.0f) {
      y = -0.30f;
      return;
    }
    if (now_ms < impactUntil && impactDir == IMPACT_REAR && y < 0.0f) {
      y = 0.30f;
      return;
    }

    const float v_scale = cur_spd / 100.0f;
    const float v_fwd = fabsf(y) * v_scale;
    const float inertiaLeadMm = v_fwd * 70.0f * 1.4f;

    // 2. Forward guard using 8x8 floor-filtered minFrontMm (0 deg)
    const float stopF = 175.0f + inertiaLeadMm * 0.5f;
    const float warnF = 480.0f;
    if (y > 0.0f && minFrontMm >= 15u && minFrontMm < TofProjectionMecanum::TOF_INVALID_MM) {
      if ((float)minFrontMm <= stopF) {
        y = 0.0f;
      } else if ((float)minFrontMm < warnF) {
        y *= constrain(((float)minFrontMm - stopF) / fmaxf(1.0f, warnF - stopF), 0.0f, 1.0f);
      }
    }

    // 3. Rear-diagonal guard using CH2 (RL +135) & CH3 (RR -135)
    uint16_t dR = 0;
    if (rlMm > 0 && rrMm > 0) dR = (rlMm < rrMm) ? rlMm : rrMm;
    else dR = (rlMm > 0) ? rlMm : rrMm;
    const float stopR = 165.0f + inertiaLeadMm * 0.4f;
    const float warnR = 400.0f;
    if (y < 0.0f && dR >= 20u) {
      if ((float)dR <= stopR) {
        y = 0.0f;
      } else if ((float)dR < warnR) {
        y *= constrain(((float)dR - stopR) / fmaxf(1.0f, warnR - stopR), 0.0f, 1.0f);
      }
    }

    // 4. Lateral strafe guards using CH0 Left (+90) and CH1 Right (-90)
    // Note: x < 0 is Left, x > 0 is Right
    if (x < 0.0f && sideLeftMm >= 25u) {
      if (sideLeftMm <= 145u) x = 0.0f;
      else if (sideLeftMm < 340u) x *= constrain(((float)sideLeftMm - 145.0f) / 195.0f, 0.0f, 1.0f);
    }
    if (x > 0.0f && sideRightMm >= 25u) {
      if (sideRightMm <= 145u) x = 0.0f;
      else if (sideRightMm < 340u) x *= constrain(((float)sideRightMm - 145.0f) / 195.0f, 0.0f, 1.0f);
    }
  }

  void runHybridAutonomous(float &out_x, float &out_y, float &out_z, float &out_spd,
                           const uint16_t col_min_mm[8], const uint16_t tof8_mm[64], bool tof8_ok,
                           uint16_t min_front_mm, uint16_t left_clear_mm, uint16_t right_clear_mm,
                           uint16_t side_left_mm, uint16_t side_right_mm,
                           uint16_t rl_mm, uint16_t rr_mm,
                           bool imu_ok, float pitch_deg, float heading_deg, float gz_radps,
                           float lin_acc_x, float lin_acc_y,
                           float &odom_x_cm, float &odom_y_cm,
                           uint8_t impactDir, uint32_t impactUntil,
                           float last_applied_x, float last_applied_y, float last_applied_z,
                           uint32_t now_ms, float dt_sec = 0.01f,
                           bool high_speed_auto = false,
                           float rf2o_slip = 0.0f, bool rf2o_locked = false) {
    if (!isfinite(dt_sec) || dt_sec <= 0.0f) dt_sec = 0.01f;
    if (!isfinite(pitch_deg)) pitch_deg = 0.0f;
    if (!isfinite(heading_deg)) heading_deg = 0.0f;
    if (!isfinite(gz_radps)) gz_radps = 0.0f;
    if (!isfinite(lin_acc_x)) lin_acc_x = 0.0f;
    if (!isfinite(lin_acc_y)) lin_acc_y = 0.0f;
    if (!isfinite(odom_x_cm)) odom_x_cm = 0.0f;
    if (!isfinite(odom_y_cm)) odom_y_cm = 0.0f;
    if (!isfinite(rf2o_slip)) rf2o_slip = 0.0f;
    const float odom_x_m = odom_x_cm * 0.01f;
    const float odom_y_m = odom_y_cm * 0.01f;
    const float yaw_rad = heading_deg * BioNavMecanum::DEG2RAD_F;

    // Update 48x48 LocalMap2D with 8x8 mast + 4x perimeter VL53L0X
    localMap.updateFromMecanumSensors(
        odom_x_m, odom_y_m, yaw_rad, tof8_mm, tof8_ok, pitch_deg,
        side_left_mm, (side_left_mm > 0), side_right_mm, (side_right_mm > 0),
        rl_mm, (rl_mm > 0), rr_mm, (rr_mm > 0));
    localMap.markVisited(odom_x_m, odom_y_m, 4u);
    if (now_ms - lastMapDecayMs >= 2000u) {
      lastMapDecayMs = now_ms;
      localMap.decayVisited(1u);
    }

    // Priority 1: Physical collision impact reflex
    if (now_ms < impactUntil && impactDir != IMPACT_NONE && autoState != AUTO_IMPACT_REFLEX) {
      autoState = AUTO_IMPACT_REFLEX;
      autoStateStart = now_ms;
      autoStateUntil = now_ms + 500u;
    }

    // Check Stall / Slip / Wedge via MecanumStuckMonitor
    bool rollback = false;
    float ckpt_x = odom_x_m, ckpt_y = odom_y_m;
    const bool stall_raw = stuckMon.update(
        now_ms, dt_sec, imu_ok, lin_acc_x, lin_acc_y, gz_radps,
        odom_x_m, odom_y_m, yaw_rad,
        last_applied_x, last_applied_y, last_applied_z,
        tof8_ok, col_min_mm, side_left_mm, side_right_mm, rl_mm, rr_mm,
        rollback, ckpt_x, ckpt_y, rf2o_slip, rf2o_locked);
    if (rollback) {
      odom_x_cm = ckpt_x * 100.0f;
      odom_y_cm = ckpt_y * 100.0f;
      localMap.markVirtualHazardAhead(ckpt_x, ckpt_y, yaw_rad, 0.18f);
    }

    const bool cooldown_active = (now_ms < stallCooldownUntilMs);
    const bool stall_tripped = stall_raw && !cooldown_active;

    const uint16_t STOP_F = high_speed_auto ? 265u : 230u;
    const uint16_t sl = (side_left_mm >= 25u) ? side_left_mm : 2000u;
    const uint16_t sr = (side_right_mm >= 25u) ? side_right_mm : 2000u;
    const uint16_t r_min = (rl_mm >= 25u && rr_mm >= 25u) ? min(rl_mm, rr_mm)
                                                          : ((rl_mm >= 25u) ? rl_mm : ((rr_mm >= 25u) ? rr_mm : 2000u));
    const bool front_blocked = (min_front_mm < STOP_F);
    const bool rear_tight = (r_min < 260u);
    const bool sides_tight = (sl < 340u && sr < 340u);

    const bool in_tank_cruise =
        (autoState == AUTO_CRUISE_CLEAR || autoState == AUTO_THINKING_SCAN ||
         autoState == AUTO_VEER_LEFT || autoState == AUTO_VEER_RIGHT ||
         autoState == AUTO_CAUTIOUS_CREEP || autoState == AUTO_WALL_FOLLOW);

    // Track repeated interruptions inside 7.5s window to escalate to crazy holonomic unstick
    if (in_tank_cruise && (front_blocked || stall_tripped)) {
      if (lastEscapeMs != 0 && (now_ms - lastEscapeMs) <= 7500u) {
        if (escapeRepeatCount < 8) ++escapeRepeatCount;
      } else {
        escapeRepeatCount = 1;
      }
      lastEscapeMs = now_ms;
      cleanDriveSinceMs = 0;

      // Pick dominant escape direction (+1 = Left, -1 = Right)
      const uint16_t left_score = sl + min(left_clear_mm, (uint16_t)1200u);
      const uint16_t right_score = sr + min(right_clear_mm, (uint16_t)1200u);
      autoEscapeDir = (left_score >= right_score) ? 1 : -1;

      const CorridorScoreResult best = localMap.scoreBestCorridor(odom_x_m, odom_y_m, yaw_rad, 0.35f);
      autoTargetHeading = best.found_clear
                              ? (best.best_yaw_rad / BioNavMecanum::DEG2RAD_F)
                              : wrapDeg(heading_deg + (float)autoEscapeDir * 115.0f);

      // Escalation decision:
      // 1) Completely trapped / stalled / boxed-in -> Deploy Holonomic Mecanum Super-Moves!
      if (stall_tripped || escapeRepeatCount >= 2 || (rear_tight && (sl >= 360u || sr >= 360u)) || sides_tight) {
        chooseHolonomicEscape(min_front_mm, sl, sr, rl_mm, rr_mm, yaw_rad, now_ms);
      } else if (!rear_tight) {
        // 2) Mild dead-end with rear open -> stay Tank-style (reverse + compass pivot)
        autoState = AUTO_REVERSE_BACKTRACK;
        autoStateStart = now_ms;
        autoStateUntil = now_ms + 380u;
      } else {
        autoState = AUTO_COMPASS_PIVOT;
        autoStateStart = now_ms;
        autoStateUntil = now_ms + 900u;
      }
    }

    // Reset repeat escalation counter after 2.5s of clean tank cruising
    if (in_tank_cruise && !front_blocked && !stall_raw) {
      if (cleanDriveSinceMs == 0) cleanDriveSinceMs = now_ms;
      if (now_ms - cleanDriveSinceMs >= 2500u) escapeRepeatCount = 0;
    }

    // --- Execute Current State ---
    switch (autoState) {
      case AUTO_IMPACT_REFLEX: {
        out_x = (impactDir == IMPACT_LEFT) ? 0.65f : ((impactDir == IMPACT_RIGHT) ? -0.65f : 0.0f);
        out_y = (impactDir == IMPACT_REAR) ? 0.65f : -0.70f;
        out_z = (impactDir == IMPACT_LEFT) ? -0.45f : 0.45f;
        out_spd = max(out_spd, 65.0f);
        panLookDeg = 0.0f;
        if (now_ms >= autoStateUntil) {
          chooseHolonomicEscape(min_front_mm, sl, sr, rl_mm, rr_mm, yaw_rad, now_ms);
        }
        break;
      }

      case AUTO_REVERSE_BACKTRACK: {
        out_x = 0.0f;
        out_y = -0.62f;
        out_z = -0.18f * (float)autoEscapeDir;
        panLookDeg = (float)autoEscapeDir * 12.0f;
        const bool front_cleared = (now_ms - autoStateStart >= 220u) && (min_front_mm > 450u);
        if (now_ms >= autoStateUntil || rear_tight || front_cleared || stall_tripped) {
          if (stall_tripped) {
            chooseHolonomicEscape(min_front_mm, sl, sr, rl_mm, rr_mm, yaw_rad, now_ms);
          } else {
            autoState = AUTO_COMPASS_PIVOT;
            autoStateStart = now_ms;
            autoStateUntil = now_ms + 950u;
          }
        }
        break;
      }

      case AUTO_COMPASS_PIVOT: {
        out_x = 0.0f;
        out_y = 0.0f;
        const float hErr = wrapDeg(autoTargetHeading - heading_deg);
        out_z = constrain(hErr * 0.030f + 0.36f * (float)autoEscapeDir, -0.82f, 0.82f);
        panLookDeg = constrain(hErr * 0.25f, -18.0f, 18.0f);
        if ((fabsf(hErr) < 16.0f && min_front_mm > 340u) || now_ms >= autoStateUntil) {
          resumeTankBioNav(now_ms);
        } else if (stall_tripped) {
          chooseHolonomicEscape(min_front_mm, sl, sr, rl_mm, rr_mm, yaw_rad, now_ms);
        }
        break;
      }

      // ---- CRAZY HOLONOMIC ESCAPE SUITE (12..15) ----
      case AUTO_HOLO_STRAFE: {
        // Pure orthogonal sidestep (x = -0.85 Left / +0.85 Right) while gyro holds heading!
        const uint32_t elapsed = now_ms - autoStateStart;
        const float yawErr = wrapDeg((holoLockYawRad / BioNavMecanum::DEG2RAD_F) - heading_deg);
        out_x = -0.86f * (float)autoEscapeDir; // autoEscapeDir=+1 (Left) -> x < 0
        out_y = 0.0f;
        out_z = imu_ok ? constrain(yawErr * 0.025f, -0.30f, 0.30f) : 0.0f;
        out_spd = max(out_spd, 68.0f);
        panLookDeg = (float)autoEscapeDir * 16.0f;

        const uint16_t targetSide = (autoEscapeDir > 0) ? sl : sr;
        if ((elapsed >= 220u && min_front_mm > 480u) || targetSide < 180u || elapsed >= 780u) {
          if (min_front_mm > 380u) resumeTankBioNav(now_ms);
          else enterOrbitOrShimmy(min_front_mm, yaw_rad, now_ms);
        } else if (stall_tripped) {
          autoState = AUTO_HOLO_SHIMMY;
          autoStateStart = now_ms;
          autoStateUntil = now_ms + 1150u;
        }
        break;
      }

      case AUTO_HOLO_DIAG: {
        // 45-deg Mecanum Diagonal Slice away from corner obstacle
        const uint32_t elapsed = now_ms - autoStateStart;
        out_x = -0.78f * (float)autoEscapeDir;
        out_y = holoDiagForward ? 0.45f : -0.52f;
        out_z = 0.0f;
        out_spd = max(out_spd, 70.0f);
        panLookDeg = (float)autoEscapeDir * 14.0f;

        const uint16_t targetSide = (autoEscapeDir > 0) ? sl : sr;
        if ((elapsed >= 240u && min_front_mm > 480u) || targetSide < 175u ||
            (!holoDiagForward && r_min < 175u) || elapsed >= 750u) {
          if (min_front_mm > 380u) resumeTankBioNav(now_ms);
          else enterOrbitOrShimmy(min_front_mm, yaw_rad, now_ms);
        }
        break;
      }

      case AUTO_HOLO_ORBIT: {
        // Nose-locked crabbing orbit around obstacle corner while sweeping 8x8 sensor!
        const uint32_t elapsed = now_ms - autoStateStart;
        out_x = -0.74f * (float)autoEscapeDir;
        out_y = -0.14f;
        out_z = -0.46f * (float)autoEscapeDir; // Counter-rotate nose toward gap
        out_spd = max(out_spd, 68.0f);
        panLookDeg = -(float)autoEscapeDir * 12.0f;

        if ((elapsed >= 280u && min_front_mm > 560u) || elapsed >= 980u || stall_tripped) {
          if (min_front_mm > 400u) resumeTankBioNav(now_ms);
          else {
            autoState = AUTO_HOLO_SHIMMY;
            autoStateStart = now_ms;
            autoStateUntil = now_ms + 1150u;
          }
        }
        break;
      }

      case AUTO_HOLO_SHIMMY: {
        // Last-resort shear shake (0..420ms) + high-torque screw spin (420..1200ms)
        const uint32_t elapsed = now_ms - autoStateStart;
        out_spd = max(out_spd, 78.0f);
        panLookDeg = 0.0f;
        if (elapsed < 420u) {
          const float pulse = (((elapsed / 140u) & 1u) != 0u) ? 0.90f : -0.90f;
          out_x = pulse;
          out_y = rear_tight ? 0.25f : -0.38f;
          out_z = -pulse * 0.22f;
        } else {
          out_x = 0.0f;
          out_y = 0.0f;
          const float hErr = wrapDeg(autoTargetHeading - heading_deg);
          out_z = (fabsf(hErr) > 18.0f) ? constrain(hErr * 0.04f + 0.55f * (float)autoEscapeDir, -0.92f, 0.92f)
                                        : (0.85f * (float)autoEscapeDir);
          if ((elapsed >= 650u && min_front_mm > 460u) || now_ms >= autoStateUntil) {
            resumeTankBioNav(now_ms);
          }
        }
        break;
      }

      // ---- DEFAULT ~70%+ TANK / BIO-INSPIRED CRUISE ----
      case AUTO_CRUISE_CLEAR:
      case AUTO_THINKING_SCAN:
      case AUTO_VEER_LEFT:
      case AUTO_VEER_RIGHT:
      case AUTO_CAUTIOUS_CREEP:
      case AUTO_WALL_FOLLOW:
      default: {
        BioNavMecanum::Input bi{};
        bi.now_ms = now_ms;
        bi.dt_sec = dt_sec;
        if (high_speed_auto) {
          bi.base_fwd_pm = constrain(out_spd * 10.0f, 780.0f, 1000.0f);
          bi.max_cap_pm = 1000.0f;
          bi.caution_mm = 680u;
          bi.cruise_mm = 1350u;
          bi.scurve_kp = 1.05f;
          out_spd = constrain(out_spd, 78.0f, 100.0f);
        } else {
          const float cap_pm = constrain(out_spd * 10.0f, 320.0f, 820.0f);
          bi.base_fwd_pm = cap_pm;
          bi.max_cap_pm = fmaxf(cap_pm, 720.0f);
          bi.scurve_kp = 0.85f;
        }
        bi.stop_mm = STOP_F;
        for (int c = 0; c < 8; ++c) bi.col_min_mm[c] = col_min_mm[c];
        bi.min_front_mm = min_front_mm;
        bi.left_clear_mm = left_clear_mm;
        bi.right_clear_mm = right_clear_mm;
        bi.side_left_mm = side_left_mm;
        bi.side_right_mm = side_right_mm;
        bi.imu_ok = imu_ok;
        bi.yaw_rad = yaw_rad;
        bi.gz_radps = gz_radps;
        bi.odom_x_m = odom_x_m;
        bi.odom_y_m = odom_y_m;
        bi.allow_curiosity = true;
        bi.map = &localMap;

        const BioNavMecanum::Output bo = bioNav.step(bi);
        out_x = 0.0f; // Strict tank/differential kinematics in default cruise!
        out_y = bo.out_y;
        out_z = bo.out_z;
        panLookDeg = constrain(bo.best_sector_norm * 18.0f, -18.0f, 18.0f);

        if (bo.gait == BioNavMecanum::Gait::CURIOUS_INSPECT) {
          autoState = AUTO_THINKING_SCAN;
        } else if (fabsf(bo.out_z) >= 0.16f) {
          autoState = (bo.out_z > 0.0f) ? AUTO_VEER_LEFT : AUTO_VEER_RIGHT;
        } else if (min_front_mm < 520u) {
          autoState = AUTO_CAUTIOUS_CREEP;
        } else {
          autoState = AUTO_CRUISE_CLEAR;
        }
        break;
      }
    }
  }

private:
  void chooseHolonomicEscape(uint16_t min_f, uint16_t sl, uint16_t sr,
                             uint16_t rl, uint16_t rr, float yaw_rad, uint32_t now_ms) {
    holoLockYawRad = yaw_rad;
    orbitStartYawRad = yaw_rad;
    const uint16_t openSide = (autoEscapeDir > 0) ? sl : sr;
    const uint16_t openRearDiag = (autoEscapeDir > 0) ? (rl >= 25u ? rl : 1200u) : (rr >= 25u ? rr : 1200u);

    if (escapeRepeatCount >= 3 || (sl < 260u && sr < 260u && min_f < 260u)) {
      autoState = AUTO_HOLO_SHIMMY;
      autoStateStart = now_ms;
      autoStateUntil = now_ms + 1150u;
    } else if (openSide >= 420u && min_f < 250u && openRearDiag >= 420u) {
      holoDiagForward = false;
      autoState = AUTO_HOLO_DIAG;
      autoStateStart = now_ms;
      autoStateUntil = now_ms + 720u;
    } else if (openSide >= 360u && (escapeRepeatCount == 1)) {
      autoState = AUTO_HOLO_STRAFE;
      autoStateStart = now_ms;
      autoStateUntil = now_ms + 750u;
    } else if (openSide >= 340u) {
      autoState = AUTO_HOLO_ORBIT;
      autoStateStart = now_ms;
      autoStateUntil = now_ms + 920u;
    } else {
      autoState = AUTO_HOLO_SHIMMY;
      autoStateStart = now_ms;
      autoStateUntil = now_ms + 1150u;
    }
  }

  void enterOrbitOrShimmy(uint16_t min_f, float yaw_rad, uint32_t now_ms) {
    orbitStartYawRad = yaw_rad;
    if (escapeRepeatCount < 2 && min_f >= 180u) {
      autoState = AUTO_HOLO_ORBIT;
      autoStateStart = now_ms;
      autoStateUntil = now_ms + 880u;
    } else {
      autoState = AUTO_HOLO_SHIMMY;
      autoStateStart = now_ms;
      autoStateUntil = now_ms + 1100u;
    }
  }

  void resumeTankBioNav(uint32_t now_ms) {
    autoState = AUTO_CRUISE_CLEAR;
    autoStateStart = now_ms;
    autoStateUntil = now_ms;
    bioNav.reset();
    stuckMon.resetWindow();
    stallCooldownUntilMs = now_ms + 420u;
    cleanDriveSinceMs = now_ms;
  }
};
