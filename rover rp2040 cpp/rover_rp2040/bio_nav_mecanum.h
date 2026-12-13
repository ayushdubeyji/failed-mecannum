#pragma once
#include <math.h>
#include <stdint.h>
#include "local_map_2d.h"

namespace BioNavMecanum {

static constexpr float PI_F = 3.14159265359f;
static constexpr float TWO_PI_F = 6.28318530718f;
static constexpr float DEG2RAD_F = 0.01745329252f;

inline float clampF(float v, float lo, float hi) {
  if (!isfinite(v)) return lo;
  return (v < lo) ? lo : ((v > hi) ? hi : v);
}

inline float wrapPi(float a) {
  if (!isfinite(a)) return 0.0f;
  a = fmodf(a + PI_F, TWO_PI_F);
  if (a < 0.0f) a += TWO_PI_F;
  return a - PI_F;
}

inline int16_t clampPm(float v) {
  if (!isfinite(v)) return 0;
  if (v < -1000.0f) return -1000;
  if (v > 1000.0f) return 1000;
  return static_cast<int16_t>(lroundf(v));
}

enum class Gait : uint8_t {
  FORAGE_CRUISE = 0,
  PROWL_WEAVE = 1,
  CURIOUS_INSPECT = 2
};

struct Input {
  uint32_t now_ms = 0;
  float dt_sec = 0.01f;
  float base_fwd_pm = 520.0f;
  float max_cap_pm = 650.0f;
  float scurve_kp = 0.85f;
  uint16_t stop_mm = 230u;
  uint16_t caution_mm = 550u;
  uint16_t cruise_mm = 950u;

  uint16_t col_min_mm[8] = {2000u, 2000u, 2000u, 2000u, 2000u, 2000u, 2000u, 2000u};
  uint16_t min_front_mm = 2000u;
  uint16_t left_clear_mm = 2000u;
  uint16_t right_clear_mm = 2000u;
  uint16_t side_left_mm = 0u;   // CH0 +90 deg VL53L0X (0 = offline/far)
  uint16_t side_right_mm = 0u;  // CH1 -90 deg VL53L0X

  bool imu_ok = false;
  float yaw_rad = 0.0f;
  float gz_radps = 0.0f;
  float odom_x_m = 0.0f;
  float odom_y_m = 0.0f;
  bool allow_curiosity = true;
  const LocalMap2D* map = nullptr;
};

struct Output {
  int16_t left_pm = 0;
  int16_t right_pm = 0;
  float out_y = 0.0f;         // Normalized tank forward [-1..+1]
  float out_z = 0.0f;         // Normalized tank steer (+ left / - right)
  float target_yaw_rate = 0.0f;
  float best_sector_norm = 0.0f;  // [-1..+1] (+ left, - right) for Pan look-ahead
  Gait gait = Gait::FORAGE_CRUISE;
};

struct State {
  float col_ema_mm[8] = {1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800};
  float front_ema_mm = 1800.0f;
  float prev_front_ema_mm = 1800.0f;
  bool ema_init = false;

  float fwd_ema = 0.0f;
  float ccw_ema = 0.0f;

  // Turn commitment hysteresis prevents corner oscillation
  float commit_dir = 0.0f;
  uint32_t commit_until_ms = 0;

  // Spatial map curiosity + organic foraging sweep
  float forage_phase = 0.0f;
  uint32_t last_map_eval_ms = 0;
  float map_curiosity_yaw = 0.0f;
  bool has_map_curiosity = false;
  uint32_t inspect_until_ms = 0;

  void reset() {
    for (int i = 0; i < 8; ++i) col_ema_mm[i] = 1800.0f;
    front_ema_mm = 1800.0f;
    prev_front_ema_mm = 1800.0f;
    ema_init = false;
    fwd_ema = 0.0f;
    ccw_ema = 0.0f;
    commit_dir = 0.0f;
    commit_until_ms = 0;
    forage_phase = 0.0f;
    last_map_eval_ms = 0;
    map_curiosity_yaw = 0.0f;
    has_map_curiosity = false;
    inspect_until_ms = 0;
  }

  Output step(const Input& in) {
    Output out{};
    const float dt = clampF(in.dt_sec, 0.002f, 0.050f);
    const float yaw_rad = isfinite(in.yaw_rad) ? in.yaw_rad : 0.0f;
    const float gz_radps = isfinite(in.gz_radps) ? in.gz_radps : 0.0f;
    const float odom_x_m = isfinite(in.odom_x_m) ? in.odom_x_m : 0.0f;
    const float odom_y_m = isfinite(in.odom_y_m) ? in.odom_y_m : 0.0f;

    // 1. Asymmetric Whisker EMA smoothing (fast attack, smooth release)
    const float raw_front = clampF(static_cast<float>(in.min_front_mm), 60.0f, 2600.0f);
    if (!ema_init) {
      for (int c = 0; c < 8; ++c) col_ema_mm[c] = clampF(static_cast<float>(in.col_min_mm[c]), 60.0f, 2600.0f);
      front_ema_mm = raw_front;
      prev_front_ema_mm = raw_front;
      ema_init = true;
    } else {
      for (int c = 0; c < 8; ++c) {
        const float rc = clampF(static_cast<float>(in.col_min_mm[c]), 60.0f, 2600.0f);
        const float a = (rc < col_ema_mm[c]) ? 0.52f : 0.36f;
        col_ema_mm[c] = (1.0f - a) * col_ema_mm[c] + a * rc;
      }
      const float af = (raw_front < front_ema_mm) ? 0.55f : 0.32f;
      prev_front_ema_mm = front_ema_mm;
      front_ema_mm = (1.0f - af) * front_ema_mm + af * raw_front;
    }

    if (in.allow_curiosity && (front_ema_mm - prev_front_ema_mm) > 260.0f &&
        front_ema_mm > 900.0f && in.now_ms > (inspect_until_ms + 3000u)) {
      inspect_until_ms = in.now_ms + 180u;
    }

    // 2. Follow-The-Gap safety-bubbled 8-sector clearance field
    const float stop_f = static_cast<float>(in.stop_mm);
    const float bubble_mm = stop_f + 150.0f;
    float eff_col[8];
    for (int c = 0; c < 8; ++c) eff_col[c] = col_ema_mm[c];
    for (int c = 0; c < 8; ++c) {
      if (col_ema_mm[c] < bubble_mm) {
        if (c > 0 && eff_col[c - 1] > col_ema_mm[c] + 80.0f) eff_col[c - 1] = col_ema_mm[c] + 80.0f;
        if (c < 7 && eff_col[c + 1] > col_ema_mm[c] + 80.0f) eff_col[c + 1] = col_ema_mm[c] + 80.0f;
      }
    }

    if (in.allow_curiosity && in.map != nullptr &&
        (last_map_eval_ms == 0u || (in.now_ms - last_map_eval_ms) >= 320u)) {
      last_map_eval_ms = in.now_ms;
      const CorridorScoreResult nov = in.map->scoreBestCorridor(odom_x_m, odom_y_m, yaw_rad, 0.45f);
      if (nov.found_clear) {
        map_curiosity_yaw = nov.best_yaw_rad;
        has_map_curiosity = true;
      } else {
        has_map_curiosity = false;
      }
    }

    const float caution_f = static_cast<float>(in.caution_mm);
    const float cruise_f = static_cast<float>(in.cruise_mm);
    const float obs_prox = clampF((cruise_f - front_ema_mm) / fmaxf(120.0f, cruise_f - stop_f), 0.0f, 1.0f);

    float best_score = -1e9f;
    float best_sector_norm = 0.0f;
    const bool commit_active = (commit_dir != 0.0f) && (in.now_ms < commit_until_ms);

    for (int w = 0; w <= 5; ++w) {
      const float d0 = eff_col[w], d1 = eff_col[w + 1], d2 = eff_col[w + 2];
      const float d_min = fminf(d0, fminf(d1, d2));
      const float d_mean = (d0 + d1 + d2) * (1.0f / 3.0f);
      const float center_c = static_cast<float>(w) + 1.0f;
      const float sector_dir = (3.5f - center_c) / 2.5f;  // +1 left, -1 right
      const float center_pen = fabsf(sector_dir) * 45.0f;
      const float commit_bonus = (commit_active && (sector_dir * commit_dir > 0.0f)) ? 140.0f : 0.0f;
      const float score = 0.62f * d_min + 0.38f * d_mean + commit_bonus - center_pen;
      if (score > best_score) {
        best_score = score;
        best_sector_norm = sector_dir;
      }
    }
    out.best_sector_norm = best_sector_norm;

    // Incorporate true lateral CH0/CH1 VL53L0X sensors when choosing corner commit direction
    const float sl_eff = (in.side_left_mm >= 25u) ? fminf((float)in.side_left_mm, 1800.0f) : 1800.0f;
    const float sr_eff = (in.side_right_mm >= 25u) ? fminf((float)in.side_right_mm, 1800.0f) : 1800.0f;
    const float left_flank = fminf(fminf((float)in.left_clear_mm, 1800.0f), 0.7f * (float)in.left_clear_mm + 0.3f * sl_eff);
    const float right_flank = fminf(fminf((float)in.right_clear_mm, 1800.0f), 0.7f * (float)in.right_clear_mm + 0.3f * sr_eff);

    if (front_ema_mm < 720.0f) {
      if (!commit_active) {
        const float left_sum = eff_col[0] + eff_col[1] + eff_col[2] + sl_eff * 0.6f;
        const float right_sum = eff_col[5] + eff_col[6] + eff_col[7] + sr_eff * 0.6f;
        commit_dir = (left_sum >= right_sum) ? 1.0f : -1.0f;
        commit_until_ms = in.now_ms + 900u;
      }
    } else if (front_ema_mm > 1050.0f) {
      commit_dir = 0.0f;
      commit_until_ms = 0u;
    }

    // 3. Continuous Tank Steering Synthesis: FTG + Perimeter Flanks + Spatial Curiosity
    const float w_flank = clampF(in.scurve_kp * (left_flank - right_flank) * 0.0018f, -2.0f, 2.0f);
    const float w_gap = best_sector_norm * (1.25f + 1.35f * obs_prox);

    float w_curiosity = 0.0f;
    if (in.allow_curiosity) {
      forage_phase += dt * 0.85f;
      if (forage_phase > TWO_PI_F) forage_phase -= TWO_PI_F;
      const float open_weight = 1.0f - obs_prox;
      if (has_map_curiosity) {
        const float yaw_err = wrapPi(map_curiosity_yaw - yaw_rad);
        w_curiosity = clampF(yaw_err * 0.75f, -0.85f, 0.85f) * (0.35f + 0.65f * open_weight);
      }
      w_curiosity += sinf(forage_phase) * 0.14f * open_weight * open_weight;
    }

    float w_ref = (0.55f * w_gap + 0.45f * w_flank) * (0.30f + 0.70f * obs_prox) +
                  w_curiosity * (1.0f - 0.65f * obs_prox);
    if (commit_active && front_ema_mm < caution_f && fabsf(w_ref) < 0.55f) {
      w_ref = commit_dir * 0.85f;
    }
    w_ref = clampF(w_ref, -2.6f, 2.6f);
    out.target_yaw_rate = w_ref;

    // 4. Cubic Smoothstep Speed-Curvature Modulation
    const float t_speed = clampF((front_ema_mm - stop_f) / fmaxf(120.0f, cruise_f - stop_f), 0.0f, 1.0f);
    const float smooth_t = t_speed * t_speed * (3.0f - 2.0f * t_speed);
    float speed_scale = 0.56f + 0.44f * smooth_t;
    const float curve_slow = 1.0f - 0.22f * clampF(fabsf(w_ref) / 2.6f, 0.0f, 1.0f);

    if (in.now_ms < inspect_until_ms) {
      out.gait = Gait::CURIOUS_INSPECT;
      speed_scale *= 0.84f;
    } else if (obs_prox > 0.35f) {
      out.gait = Gait::PROWL_WEAVE;
    } else {
      out.gait = Gait::FORAGE_CRUISE;
    }

    const float raw_fwd = clampF(in.base_fwd_pm * speed_scale * curve_slow, 0.0f, in.max_cap_pm);
    float raw_ccw = 0.0f;
    if (in.imu_ok) {
      const float g_scale = clampF(in.max_cap_pm / 600.0f, 0.60f, 1.15f);
      raw_ccw = clampF((w_ref * 135.0f + (w_ref - gz_radps) * 62.0f) * g_scale,
                       -0.72f * in.max_cap_pm, 0.72f * in.max_cap_pm);
    } else {
      raw_ccw = clampF(w_ref * 180.0f, -0.68f * in.max_cap_pm, 0.68f * in.max_cap_pm);
    }

    const float alpha_fwd = clampF(dt * 12.0f, 0.08f, 0.40f);
    const float alpha_ccw = clampF(dt * 15.0f, 0.10f, 0.48f);
    fwd_ema += (raw_fwd - fwd_ema) * alpha_fwd;
    ccw_ema += (raw_ccw - ccw_ema) * alpha_ccw;

    float left_cmd = fwd_ema - ccw_ema;
    float right_cmd = fwd_ema + ccw_ema;

    // Anti-hiccup non-zero-crossing forward arc guarantee
    const bool allow_in_place = (front_ema_mm < (stop_f + 70.0f));
    if (!allow_in_place && fwd_ema >= 150.0f) {
      const float min_inner = 110.0f;
      if (left_cmd < min_inner) {
        const float shift = min_inner - left_cmd;
        left_cmd = min_inner;
        right_cmd = fminf(in.max_cap_pm, right_cmd + shift * 0.55f);
      }
      if (right_cmd < min_inner) {
        const float shift = min_inner - right_cmd;
        right_cmd = min_inner;
        left_cmd = fminf(in.max_cap_pm, left_cmd + shift * 0.55f);
      }
    }

    out.left_pm = clampPm(clampF(left_cmd, -in.max_cap_pm, in.max_cap_pm));
    out.right_pm = clampPm(clampF(right_cmd, -in.max_cap_pm, in.max_cap_pm));

    // Normalized RoverMotors tank command: y in [0..1], z in [-1..+1] (+ left, - right)
    const float denom = fmaxf(200.0f, in.max_cap_pm);
    out.out_y = clampF(0.5f * static_cast<float>(out.left_pm + out.right_pm) / denom, -1.0f, 1.0f);
    out.out_z = clampF(0.5f * static_cast<float>(out.right_pm - out.left_pm) / denom, -1.0f, 1.0f);
    return out;
  }
};

// ==============================================================================
// Encoderless Mecanum Stall, Glancing-Wedge & Slip Monitor
// Combines 2WD CasterStuckMonitor 8-col optical flow + IMU linear accel/yaw checks
// ==============================================================================
struct MecanumStuckMonitor {
  float vib_ema = 0.0f;
  float prev_lin_x = 0.0f;
  float prev_lin_y = 0.0f;
  float prev_gz = 0.0f;
  bool has_prev_imu = false;

  uint16_t ref_col_mm[8] = {0};
  uint16_t ref_side_l = 0, ref_side_r = 0, ref_rl = 0, ref_rr = 0;
  float ref_yaw_rad = 0.0f;
  float last_yaw_rad = 0.0f;
  bool has_last_yaw = false;
  float yaw_spin_accum_rad = 0.0f;
  float ckpt_x_m = 0.0f;
  float ckpt_y_m = 0.0f;
  float imu_dv_accum = 0.0f;

  uint32_t window_start_ms = 0;
  bool window_armed = false;
  bool slip_suspected = false;

  void resetWindow() {
    window_start_ms = 0;
    window_armed = false;
    slip_suspected = false;
    has_last_yaw = false;
    yaw_spin_accum_rad = 0.0f;
    imu_dv_accum = 0.0f;
  }

  void reset() {
    vib_ema = 0.0f;
    has_prev_imu = false;
    resetWindow();
  }

  void armWindow(uint32_t now_ms, float x_m, float y_m, float yaw_rad,
                 bool tof8_ok, const uint16_t col_min_mm[8],
                 uint16_t s_l, uint16_t s_r, uint16_t rl, uint16_t rr) {
    window_start_ms = now_ms;
    ref_yaw_rad = yaw_rad;
    last_yaw_rad = yaw_rad;
    has_last_yaw = true;
    yaw_spin_accum_rad = 0.0f;
    ckpt_x_m = x_m;
    ckpt_y_m = y_m;
    imu_dv_accum = 0.0f;
    ref_side_l = s_l; ref_side_r = s_r; ref_rl = rl; ref_rr = rr;
    if (tof8_ok && col_min_mm != nullptr) {
      for (int c = 0; c < 8; ++c) ref_col_mm[c] = col_min_mm[c];
    } else {
      for (int c = 0; c < 8; ++c) ref_col_mm[c] = TofProjectionMecanum::TOF_INVALID_MM;
    }
    window_armed = true;
  }

  bool update(uint32_t now_ms, float dt_sec, bool imu_ok,
              float lin_x_mps2, float lin_y_mps2, float gz_radps,
              float x_m, float y_m, float yaw_rad,
              float cmd_x, float cmd_y, float cmd_z,
              bool tof8_ok, const uint16_t col_min_mm[8],
              uint16_t s_l, uint16_t s_r, uint16_t rl, uint16_t rr,
              bool& out_rollback, float& out_ckpt_x_m, float& out_ckpt_y_m,
              float rf2o_slip = 0.0f, bool rf2o_locked = false) {
    out_rollback = false;
    out_ckpt_x_m = x_m;
    out_ckpt_y_m = y_m;
    const float dt = clampF(dt_sec, 0.002f, 0.100f);
    if (!isfinite(lin_x_mps2)) lin_x_mps2 = 0.0f;
    if (!isfinite(lin_y_mps2)) lin_y_mps2 = 0.0f;
    if (!isfinite(gz_radps)) gz_radps = 0.0f;
    if (!isfinite(yaw_rad)) yaw_rad = 0.0f;

    if (imu_ok) {
      if (has_prev_imu) {
        const float dv = fabsf(lin_x_mps2 - prev_lin_x) + fabsf(lin_y_mps2 - prev_lin_y) + 2.0f * fabsf(gz_radps - prev_gz);
        vib_ema = 0.80f * vib_ema + 0.20f * dv;
      }
      prev_lin_x = lin_x_mps2;
      prev_lin_y = lin_y_mps2;
      prev_gz = gz_radps;
      has_prev_imu = true;
    }

    const float trans_mag = hypotf(cmd_x, cmd_y);
    const bool intended_straight = (fabsf(cmd_y) > 0.28f && fabsf(cmd_x) < 0.20f && fabsf(cmd_z) < 0.22f);
    const bool intended_pivot = (fabsf(cmd_z) >= 0.45f && trans_mag < 0.20f);
    const bool driving_strongly = (trans_mag >= 0.25f || fabsf(cmd_z) >= 0.45f);

    if (!driving_strongly) {
      resetWindow();
      return false;
    }
    if (!window_armed) {
      armWindow(now_ms, x_m, y_m, yaw_rad, tof8_ok, col_min_mm, s_l, s_r, rl, rr);
      return false;
    }

    if (has_last_yaw) yaw_spin_accum_rad += fabsf(wrapPi(yaw_rad - last_yaw_rad));
    last_yaw_rad = yaw_rad;
    has_last_yaw = true;
    if (imu_ok) imu_dv_accum += hypotf(lin_x_mps2, lin_y_mps2) * dt;

    const float net_yaw_change = fabsf(wrapPi(yaw_rad - ref_yaw_rad));
    const bool uncommanded_spin = intended_straight && imu_ok &&
                                  ((net_yaw_change >= 0.22f) || (yaw_spin_accum_rad >= 0.28f));

    if (!intended_straight && !intended_pivot && net_yaw_change >= 0.18f) {
      armWindow(now_ms, x_m, y_m, yaw_rad, tof8_ok, col_min_mm, s_l, s_r, rl, rr);
      return false;
    }

    const uint32_t win_ms = now_ms - window_start_ms;
    if (win_ms < 220u) return false;

    uint16_t col_deltas[8];
    uint8_t valid_cols = 0;
    if (tof8_ok && col_min_mm != nullptr) {
      for (int c = 0; c < 8; ++c) {
        if (col_min_mm[c] < 2400u && ref_col_mm[c] < 2400u) {
          col_deltas[valid_cols++] = (col_min_mm[c] > ref_col_mm[c])
                                         ? (col_min_mm[c] - ref_col_mm[c])
                                         : (ref_col_mm[c] - col_min_mm[c]);
        }
      }
    }

    uint16_t median_col_delta = 65535u;
    if (valid_cols >= 2u) {
      for (uint8_t i = 1; i < valid_cols; ++i) {
        uint16_t k = col_deltas[i];
        int j = static_cast<int>(i) - 1;
        while (j >= 0 && col_deltas[j] > k) { col_deltas[j + 1] = col_deltas[j]; --j; }
        col_deltas[j + 1] = k;
      }
      median_col_delta = col_deltas[valid_cols / 2u];
    }

    auto steadyPair = [](uint16_t cur, uint16_t ref) -> bool {
      return (cur < 25u || ref < 25u) || (abs((int)cur - (int)ref) < 25);
    };
    const bool perim_stationary = steadyPair(s_l, ref_side_l) && steadyPair(s_r, ref_side_r) &&
                                    steadyPair(rl, ref_rl) && steadyPair(rr, ref_rr);
    const bool tof_stationary = (valid_cols >= 2u) && (median_col_delta < 35u) && perim_stationary;
    const bool rf2o_stalled = rf2o_locked && (trans_mag >= 0.25f) && (rf2o_slip >= 0.78f);

    slip_suspected = uncommanded_spin || rf2o_stalled || (tof_stationary && imu_ok && imu_dv_accum < 0.12f);

    if (win_ms < 420u) return false;

    const bool pivot_wedged = intended_pivot && imu_ok && (fabsf(gz_radps) < 0.12f) && (net_yaw_change < 0.10f);
    const bool trans_stalled = (trans_mag >= 0.30f) && (tof_stationary || rf2o_stalled) &&
                               ((imu_ok && imu_dv_accum < 0.14f) || (vib_ema > 0.45f) || rf2o_stalled || win_ms >= 850u);
    if (win_ms < 520u && !rf2o_stalled && !uncommanded_spin) return false;
    if (uncommanded_spin || pivot_wedged || trans_stalled) {
      out_rollback = true;
      out_ckpt_x_m = ckpt_x_m;
      out_ckpt_y_m = ckpt_y_m;
      resetWindow();
      return true;
    }

    if (win_ms >= 900u) {
      armWindow(now_ms, x_m, y_m, yaw_rad, tof8_ok, col_min_mm, s_l, s_r, rl, rr);
    }
    return false;
  }
};

}  // namespace BioNavMecanum
