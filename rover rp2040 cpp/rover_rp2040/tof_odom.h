#pragma once
#include <math.h>
#include <stdint.h>

/** Snapshot of multiplexed 8-sector VL53L5CX + 4x VL53L0X ranges for Core 0 RF2O odometry. */
struct TofOdomSnapshot {
  bool l5_ok = false;
  uint32_t l5_seq = 0;
  uint32_t l5_ms = 0;
  uint16_t col_min_mm[8] = {4000, 4000, 4000, 4000, 4000, 4000, 4000, 4000};
  uint16_t l0x_mm[4] = {0, 0, 0, 0};       // 0=Left(+90), 1=Right(-90), 2=RL(+135), 3=RR(-135)
  uint32_t l0x_seq[4] = {0, 0, 0, 0};
  uint32_t l0x_ms[4] = {0, 0, 0, 0};
};

/**
 * Encoderless 2D Range-Flow (RF2O-style) + 100 Hz ESKF Information Filter.
 * Frame convention: ROS2 REP-103 base_link (+X Forward, +Y Left, +Z Up / +Yaw CCW).
 */
class TofRangeFlowOdom {
public:
  static constexpr int NUM_L5_RAYS = 8;
  static constexpr int NUM_L0X_RAYS = 4;
  static constexpr float DEG_TO_RAD_F = 0.01745329252f;
  static constexpr float RAD_TO_DEG_F = 57.29577951f;
  static constexpr float L5_DTHETA = (45.0f * DEG_TO_RAD_F) / 8.0f;
  static constexpr float NOMINAL_MAX_MPS = 0.85f;   // ~850 mm/s @ 100% forward cmd
  static constexpr float STRAFE_EFF_RATIO = 0.78f;  // Lateral mecanum roller efficiency

  struct L0xExtrinsic {
    float mx_m;
    float my_m;
    float ux;
    float uy;
  };

  float vxBodyMps = 0.0f;
  float vyBodyMps = 0.0f;
  float speedMps = 0.0f;
  float travelDirDeg = 0.0f;       // Body-frame velocity azimuth (+Left, -Right, 0=Fwd)
  float worldTravelDirDeg = 0.0f;  // World-frame velocity azimuth
  float odomXm = 0.0f;
  float odomYm = 0.0f;
  float slipRatio = 0.0f;          // [0..1]: 1.0 = full wheel stall / slip
  float obsX = 0.0f;               // ToF Fisher observability along body X
  float obsY = 0.0f;               // ToF Fisher observability along body Y
  bool tofOdomLocked = false;
  uint32_t lastUpdateMs = 0;

  void resetPose() {
    vxBodyMps = 0.0f;
    vyBodyMps = 0.0f;
    speedMps = 0.0f;
    travelDirDeg = 0.0f;
    odomXm = 0.0f;
    odomYm = 0.0f;
    slipRatio = 0.0f;
    hasPrevL5 = false;
    for (int i = 0; i < NUM_L0X_RAYS; ++i) {
      hasPrevL0x[i] = false;
      dpsiL0x[i] = 0.0f;
    }
    dpsiL5 = 0.0f;
  }

  /**
   * 100 Hz prediction + asynchronous ~15/35 Hz ToF RF2O IRLS correction.
   * fwd_speed in [-100..+100] (+fwd), strafe_speed in [-100..+100] (+right per motor_ctrl).
   */
  void step(float dt, uint32_t now_ms, bool stationary, bool motion_active,
            float fwd_speed, float strafe_speed, float gz_radps,
            float lin_acc_x, float lin_acc_y, float heading_deg,
            const TofOdomSnapshot *snap) {
    if (!isfinite(dt) || dt <= 0.0f || dt > 0.25f) return;
    if (!isfinite(fwd_speed)) fwd_speed = 0.0f;
    if (!isfinite(strafe_speed)) strafe_speed = 0.0f;
    if (!isfinite(gz_radps)) gz_radps = 0.0f;
    if (!isfinite(lin_acc_x)) lin_acc_x = 0.0f;
    if (!isfinite(lin_acc_y)) lin_acc_y = 0.0f;
    if (!isfinite(heading_deg)) heading_deg = 0.0f;

    const float vx_cmd = (fwd_speed * 0.01f) * NOMINAL_MAX_MPS;
    const float vy_cmd = -(strafe_speed * 0.01f) * NOMINAL_MAX_MPS * STRAFE_EFF_RATIO;
    const float cmd_mag = hypotf(vx_cmd, vy_cmd);

    const bool zupt = stationary || (!motion_active && cmd_mag < 0.02f);
    if (zupt) {
      vxBodyMps *= 0.65f;
      vyBodyMps *= 0.65f;
      if (hypotf(vxBodyMps, vyBodyMps) < 0.004f) {
        vxBodyMps = 0.0f;
        vyBodyMps = 0.0f;
      }
      speedMps = hypotf(vxBodyMps, vyBodyMps);
      slipRatio *= 0.80f;
      worldTravelDirDeg = wrapDeg(heading_deg);
      dpsiL5 = 0.0f;
      for (int i = 0; i < NUM_L0X_RAYS; ++i) dpsiL0x[i] = 0.0f;
      syncHistoryOnly(snap);
      return;
    }

    // Accumulate gyro delta-yaw between asynchronous ToF updates
    dpsiL5 += gz_radps * dt;
    for (int i = 0; i < NUM_L0X_RAYS; ++i) dpsiL0x[i] += gz_radps * dt;

    // 100 Hz Prediction with IMU linear acceleration + soft motor model prior
    const float ax_c = clampf(lin_acc_x, -5.0f, 5.0f);
    const float ay_c = clampf(lin_acc_y, -5.0f, 5.0f);
    float vx_pred = 0.86f * vxBodyMps + 0.14f * vx_cmd + ax_c * dt * 0.55f;
    float vy_pred = 0.86f * vyBodyMps + 0.14f * vy_cmd + ay_c * dt * 0.55f;

    struct ObsEq {
      float ax;
      float ay;
      float b;
      float base_w;
    };
    ObsEq eqs[NUM_L5_RAYS + NUM_L0X_RAYS];
    int n_eq = 0;

    if (snap != nullptr) {
      // 1) Forward VL53L5CX 8-sector Range-Flow
      if (snap->l5_ok && snap->l5_seq != prevL5Seq) {
        if (hasPrevL5 && snap->l5_ms > prevL5Ms) {
          const float dt_l5 = (float)(snap->l5_ms - prevL5Ms) * 0.001f;
          if (dt_l5 >= 0.025f && dt_l5 <= 0.25f) {
            const float wz_avg = dpsiL5 / dt_l5;
            buildL5Equations(snap->col_min_mm, dt_l5, wz_avg, eqs, n_eq);
          }
        }
        for (int c = 0; c < NUM_L5_RAYS; ++c) prevL5Mm[c] = snap->col_min_mm[c];
        prevL5Seq = snap->l5_seq;
        prevL5Ms = snap->l5_ms;
        hasPrevL5 = true;
        dpsiL5 = 0.0f;
      }

      // 2) Perimeter 4x VL53L0X (CH0 Left, CH1 Right, CH2 RL, CH3 RR)
      static constexpr L0xExtrinsic kL0x[NUM_L0X_RAYS] = {
        {  0.0f,   +0.0515f,  0.0f,        +1.0f },        // CH0 +90 deg
        {  0.0f,   -0.0515f,  0.0f,        -1.0f },        // CH1 -90 deg
        { -0.080f, +0.0696f, -0.70710678f, +0.70710678f }, // CH2 +135 deg
        { -0.080f, -0.0696f, -0.70710678f, -0.70710678f }, // CH3 -135 deg
      };
      for (int k = 0; k < NUM_L0X_RAYS; ++k) {
        const uint16_t cur_mm = snap->l0x_mm[k];
        if (snap->l0x_seq[k] != prevL0xSeq[k]) {
          if (hasPrevL0x[k] && snap->l0x_ms[k] > prevL0xMs[k] &&
              cur_mm >= 25u && cur_mm <= 1750u &&
              prevL0xMm[k] >= 25u && prevL0xMm[k] <= 1750u) {
            const float dt_k = (float)(snap->l0x_ms[k] - prevL0xMs[k]) * 0.001f;
            if (dt_k >= 0.015f && dt_k <= 0.22f) {
              const float dr_dt = ((float)cur_mm - (float)prevL0xMm[k]) * 0.001f / dt_k;
              if (fabsf(dr_dt) <= 1.65f) {
                const float wz_avg = dpsiL0x[k] / dt_k;
                const float rot_gate = 1.0f / (1.0f + (wz_avg * wz_avg) / (0.35f * 0.35f));
                const float lever = wz_avg * (kL0x[k].uy * kL0x[k].mx_m - kL0x[k].ux * kL0x[k].my_m);
                const float rng_w = (cur_mm < 1200u) ? 16.0f : 9.0f;
                if (n_eq < NUM_L5_RAYS + NUM_L0X_RAYS) {
                  eqs[n_eq++] = { kL0x[k].ux, kL0x[k].uy, -dr_dt - lever, rng_w * rot_gate };
                }
              }
            }
          }
          prevL0xMm[k] = cur_mm;
          prevL0xSeq[k] = snap->l0x_seq[k];
          prevL0xMs[k] = snap->l0x_ms[k];
          hasPrevL0x[k] = (cur_mm >= 25u && cur_mm <= 1750u);
          dpsiL0x[k] = 0.0f;
        }
      }
    }

    if (n_eq > 0) {
      // Bayesian Information Filter solve with 3 Cauchy IRLS passes
      constexpr float PRIOR_INFO_X = 10.0f;
      constexpr float PRIOR_INFO_Y = 7.5f;
      float vx_est = vx_pred;
      float vy_est = vy_pred;
      float tof_xx = 0.0f, tof_yy = 0.0f;

      for (int iter = 0; iter < 3; ++iter) {
        float lxx = PRIOR_INFO_X;
        float lyy = PRIOR_INFO_Y;
        float lxy = 0.0f;
        float eta_x = PRIOR_INFO_X * vx_pred;
        float eta_y = PRIOR_INFO_Y * vy_pred;
        tof_xx = 0.0f;
        tof_yy = 0.0f;

        for (int i = 0; i < n_eq; ++i) {
          const float res = eqs[i].ax * vx_est + eqs[i].ay * vy_est - eqs[i].b;
          const float cauchy = 1.0f / (1.0f + (res * res) / (0.09f * 0.09f));
          const float w = eqs[i].base_w * cauchy;
          lxx += w * eqs[i].ax * eqs[i].ax;
          lyy += w * eqs[i].ay * eqs[i].ay;
          lxy += w * eqs[i].ax * eqs[i].ay;
          eta_x += w * eqs[i].ax * eqs[i].b;
          eta_y += w * eqs[i].ay * eqs[i].b;
          tof_xx += w * eqs[i].ax * eqs[i].ax;
          tof_yy += w * eqs[i].ay * eqs[i].ay;
        }

        const float det = lxx * lyy - lxy * lxy;
        if (isfinite(det) && det > 1e-4f) {
          vx_est = (lyy * eta_x - lxy * eta_y) / det;
          vy_est = (lxx * eta_y - lxy * eta_x) / det;
        }
      }

      obsX = tof_xx;
      obsY = tof_yy;
      tofOdomLocked = (tof_xx >= 18.0f || tof_yy >= 12.0f);
      lastUpdateMs = now_ms;

      vx_est = clampf(vx_est, -1.25f, 1.25f);
      vy_est = clampf(vy_est, -1.25f, 1.25f);
      vxBodyMps = 0.45f * vxBodyMps + 0.55f * vx_est;
      vyBodyMps = 0.45f * vyBodyMps + 0.55f * vy_est;
    } else {
      vxBodyMps = clampf(vx_pred, -1.25f, 1.25f);
      vyBodyMps = clampf(vy_pred, -1.25f, 1.25f);
      if (now_ms - lastUpdateMs > 300u) {
        obsX *= 0.85f;
        obsY *= 0.85f;
        tofOdomLocked = (obsX >= 18.0f || obsY >= 12.0f);
      }
    }

    speedMps = hypotf(vxBodyMps, vyBodyMps);
    if (speedMps > 0.025f) {
      travelDirDeg = atan2f(vyBodyMps, vxBodyMps) * RAD_TO_DEG_F;
    } else {
      travelDirDeg = 0.0f;
    }
    worldTravelDirDeg = wrapDeg(heading_deg + travelDirDeg);

    // Slip Ratio Estimation using observed ToF ground speed vs motor command
    if (cmd_mag >= 0.12f && tofOdomLocked) {
      const float align = (vxBodyMps * vx_cmd + vyBodyMps * vy_cmd) / fmaxf(0.01f, cmd_mag * fmaxf(speedMps, 0.01f));
      const float ratio = (align > 0.1f) ? clampf(speedMps / cmd_mag, 0.0f, 1.0f) : 0.0f;
      const float inst_slip = clampf(1.0f - ratio, 0.0f, 1.0f);
      slipRatio = 0.82f * slipRatio + 0.18f * inst_slip;
    } else {
      slipRatio *= 0.90f;
    }

    // 100 Hz World Odometry Integration
    const float th = heading_deg * DEG_TO_RAD_F;
    const float ct = cosf(th);
    const float st = sinf(th);
    odomXm += (vxBodyMps * ct - vyBodyMps * st) * dt;
    odomYm += (vxBodyMps * st + vyBodyMps * ct) * dt;
  }

private:
  uint16_t prevL5Mm[NUM_L5_RAYS] = {4000, 4000, 4000, 4000, 4000, 4000, 4000, 4000};
  uint32_t prevL5Seq = 0;
  uint32_t prevL5Ms = 0;
  bool hasPrevL5 = false;
  float dpsiL5 = 0.0f;

  uint16_t prevL0xMm[NUM_L0X_RAYS] = {0, 0, 0, 0};
  uint32_t prevL0xSeq[NUM_L0X_RAYS] = {0, 0, 0, 0};
  uint32_t prevL0xMs[NUM_L0X_RAYS] = {0, 0, 0, 0};
  bool hasPrevL0x[NUM_L0X_RAYS] = {false, false, false, false};
  float dpsiL0x[NUM_L0X_RAYS] = {0.0f, 0.0f, 0.0f, 0.0f};

  template <typename EqT>
  void buildL5Equations(const uint16_t cur_mm[NUM_L5_RAYS], float dt_l5, float wz_avg,
                        EqT *eqs, int &n_eq) const {
    auto validL5 = [](uint16_t mm) { return mm >= 35u && mm <= 3400u; };
    for (int c = 0; c < NUM_L5_RAYS; ++c) {
      if (!validL5(cur_mm[c]) || !validL5(prevL5Mm[c])) continue;
      const float r_cur = (float)cur_mm[c] * 0.001f;
      const float r_prv = (float)prevL5Mm[c] * 0.001f;
      const float r_mid = 0.5f * (r_cur + r_prv);
      const float r_t = (r_cur - r_prv) / dt_l5;

      // Angular derivative dr/dtheta (column c-1 is +dtheta left, c+1 is -dtheta right)
      float r_theta = 0.0f;
      const float edge_lim = fmaxf(0.18f, 0.22f * r_mid);
      const bool l_ok = (c > 0) && validL5(cur_mm[c - 1]);
      const bool r_ok = (c < NUM_L5_RAYS - 1) && validL5(cur_mm[c + 1]);
      if (l_ok && r_ok) {
        const float rl = (float)cur_mm[c - 1] * 0.001f;
        const float rr = (float)cur_mm[c + 1] * 0.001f;
        if (fabsf(rl - rr) > 2.0f * edge_lim) continue; // Jump edge discontinuity
        r_theta = (rl - rr) / (2.0f * L5_DTHETA);
      } else if (l_ok) {
        const float rl = (float)cur_mm[c - 1] * 0.001f;
        if (fabsf(rl - r_cur) > edge_lim) continue;
        r_theta = (rl - r_cur) / L5_DTHETA;
      } else if (r_ok) {
        const float rr = (float)cur_mm[c + 1] * 0.001f;
        if (fabsf(r_cur - rr) > edge_lim) continue;
        r_theta = (r_cur - rr) / L5_DTHETA;
      }

      const float slope = clampf(r_theta / fmaxf(0.08f, r_mid), -2.4f, 2.4f);
      const float theta = (3.5f - (float)c) * L5_DTHETA;
      const float ct = cosf(theta);
      const float st = sinf(theta);
      const float ax = ct + slope * st;
      const float ay = st - slope * ct;
      const float b = -(r_t - r_theta * wz_avg);
      if (fabsf(b) > 1.85f) continue;

      const float w = (r_mid < 1.8f) ? 14.0f : 7.0f;
      if (n_eq < NUM_L5_RAYS + NUM_L0X_RAYS) {
        eqs[n_eq++] = { ax, ay, b, w };
      }
    }
  }

  void syncHistoryOnly(const TofOdomSnapshot *snap) {
    if (snap == nullptr) return;
    if (snap->l5_ok && snap->l5_seq != prevL5Seq) {
      for (int c = 0; c < NUM_L5_RAYS; ++c) prevL5Mm[c] = snap->col_min_mm[c];
      prevL5Seq = snap->l5_seq;
      prevL5Ms = snap->l5_ms;
      hasPrevL5 = true;
    }
    for (int k = 0; k < NUM_L0X_RAYS; ++k) {
      if (snap->l0x_seq[k] != prevL0xSeq[k]) {
        prevL0xMm[k] = snap->l0x_mm[k];
        prevL0xSeq[k] = snap->l0x_seq[k];
        prevL0xMs[k] = snap->l0x_ms[k];
        hasPrevL0x[k] = (snap->l0x_mm[k] >= 25u && snap->l0x_mm[k] <= 1750u);
      }
    }
  }

  static inline float clampf(float v, float lo, float hi) {
    if (!isfinite(v)) return lo;
    return (v < lo) ? lo : ((v > hi) ? hi : v);
  }

  static inline float wrapDeg(float a) {
    if (!isfinite(a)) return 0.0f;
    a = fmodf(a + 180.0f, 360.0f);
    if (a < 0.0f) a += 360.0f;
    return a - 180.0f;
  }
};
