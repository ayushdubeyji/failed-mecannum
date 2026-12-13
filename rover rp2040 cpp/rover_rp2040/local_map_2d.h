#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "tof_projection_mecanum.h"

struct CorridorScoreResult {
  float best_yaw_rad;
  float best_clear_m;
  float best_score;
  bool found_clear;
};

class LocalMap2D {
 public:
  static constexpr int GRID_DIM = 48;
  static constexpr float CELL_SIZE_M = 0.10f;
  static constexpr int8_t LOG_MIN = -100;
  static constexpr int8_t LOG_MAX = 100;
  static constexpr int8_t FREE_THRESH = -10;
  static constexpr int8_t OCC_THRESH = 20;
  static constexpr int8_t DELTA_FREE = -10;
  static constexpr int8_t DELTA_OCC = 30;
  static constexpr float PI_F = 3.14159265359f;
  static constexpr float TWO_PI_F = 6.28318530718f;

  LocalMap2D() : origin_ix_(0), origin_iy_(0) {
    reset(0.0f, 0.0f);
  }

  static float wrapPi(float a) {
    if (!isfinite(a)) return 0.0f;
    a = fmodf(a + PI_F, TWO_PI_F);
    if (a < 0.0f) a += TWO_PI_F;
    return a - PI_F;
  }

  void reset(float rover_x_m = 0.0f, float rover_y_m = 0.0f) {
    origin_ix_ = floorCell(rover_x_m) - (GRID_DIM / 2);
    origin_iy_ = floorCell(rover_y_m) - (GRID_DIM / 2);
    memset(cells_, 0, sizeof(cells_));
    memset(visited_, 0, sizeof(visited_));
  }

  void recenterAround(float rover_x_m, float rover_y_m) {
    if (!isfinite(rover_x_m) || !isfinite(rover_y_m)) return;
    const int32_t rx = floorCell(rover_x_m) - origin_ix_;
    const int32_t ry = floorCell(rover_y_m) - origin_iy_;
    if (rx >= 10 && rx <= (GRID_DIM - 11) && ry >= 10 && ry <= (GRID_DIM - 11)) {
      return;
    }
    const int32_t shift_x = rx - (GRID_DIM / 2);
    const int32_t shift_y = ry - (GRID_DIM / 2);
    if (shift_x >= GRID_DIM || shift_x <= -GRID_DIM ||
        shift_y >= GRID_DIM || shift_y <= -GRID_DIM) {
      reset(rover_x_m, rover_y_m);
      return;
    }

    // Static scratch avoids 4.6KB stack allocation on RP2040 4KB core stack
    static int8_t next[GRID_DIM * GRID_DIM];
    static uint8_t next_vis[GRID_DIM * GRID_DIM];
    memset(next, 0, sizeof(next));
    memset(next_vis, 0, sizeof(next_vis));
    for (int ny = 0; ny < GRID_DIM; ++ny) {
      const int oy = ny + static_cast<int>(shift_y);
      if (oy < 0 || oy >= GRID_DIM) continue;
      for (int nx = 0; nx < GRID_DIM; ++nx) {
        const int ox = nx + static_cast<int>(shift_x);
        if (ox < 0 || ox >= GRID_DIM) continue;
        next[ny * GRID_DIM + nx] = cells_[oy * GRID_DIM + ox];
        next_vis[ny * GRID_DIM + nx] = visited_[oy * GRID_DIM + ox];
      }
    }
    memcpy(cells_, next, sizeof(cells_));
    memcpy(visited_, next_vis, sizeof(visited_));
    origin_ix_ += shift_x;
    origin_iy_ += shift_y;
  }

  int8_t getCellWorld(float wx_m, float wy_m) const {
    int gx = 0, gy = 0;
    if (!worldToGrid(wx_m, wy_m, gx, gy)) return 0;
    return cells_[gy * GRID_DIM + gx];
  }

  void setCellWorld(float wx_m, float wy_m, int8_t log_odds) {
    int gx = 0, gy = 0;
    if (worldToGrid(wx_m, wy_m, gx, gy)) cells_[gy * GRID_DIM + gx] = log_odds;
  }

  void markVirtualHazardAhead(float rover_x_m, float rover_y_m, float yaw_rad, float dist_m = 0.18f) {
    recenterAround(rover_x_m, rover_y_m);
    const float wx = rover_x_m + dist_m * cosf(yaw_rad);
    const float wy = rover_y_m + dist_m * sinf(yaw_rad);
    int gx = 0, gy = 0;
    if (worldToGrid(wx, wy, gx, gy)) addLogOdds(gx, gy, 60);
  }

  void markVisited(float rover_x_m, float rover_y_m, uint8_t amount = 8u) {
    int gx = 0, gy = 0;
    if (!worldToGrid(rover_x_m, rover_y_m, gx, gy)) return;
    for (int dy = -1; dy <= 1; ++dy) {
      const int ny = gy + dy;
      if (ny < 0 || ny >= GRID_DIM) continue;
      for (int dx = -1; dx <= 1; ++dx) {
        const int nx = gx + dx;
        if (nx < 0 || nx >= GRID_DIM) continue;
        const uint16_t inc = (dx == 0 && dy == 0) ? amount : static_cast<uint16_t>(amount / 2u);
        const uint16_t next = static_cast<uint16_t>(visited_[ny * GRID_DIM + nx]) + inc;
        visited_[ny * GRID_DIM + nx] = (next > 255u) ? 255u : static_cast<uint8_t>(next);
      }
    }
  }

  void decayVisited(uint8_t amount = 1u) {
    for (int i = 0; i < GRID_DIM * GRID_DIM; ++i) {
      visited_[i] = (visited_[i] > amount) ? static_cast<uint8_t>(visited_[i] - amount) : 0u;
    }
  }

  uint8_t getVisitedWorld(float wx_m, float wy_m) const {
    int gx = 0, gy = 0;
    if (!worldToGrid(wx_m, wy_m, gx, gy)) return 0u;
    return visited_[gy * GRID_DIM + gx];
  }

  void raytraceRay(float x0_m, float y0_m, float x1_m, float y1_m, bool mark_hit_occupied) {
    if (!isfinite(x0_m) || !isfinite(y0_m) || !isfinite(x1_m) || !isfinite(y1_m)) return;
    const float dx = x1_m - x0_m;
    const float dy = y1_m - y0_m;
    const float len = hypotf(dx, dy);
    if (len < 0.02f) {
      if (mark_hit_occupied) {
        int gx = 0, gy = 0;
        if (worldToGrid(x1_m, y1_m, gx, gy)) addLogOdds(gx, gy, DELTA_OCC);
      }
      return;
    }

    int end_gx = -1, end_gy = -1;
    const bool end_valid = worldToGrid(x1_m, y1_m, end_gx, end_gy);
    int steps = static_cast<int>(ceilf(len / 0.06f));
    if (steps < 1) steps = 1;
    else if (steps > 160) steps = 160;
    int prev_gx = -1, prev_gy = -1;
    for (int s = 0; s < steps; ++s) {
      const float t = static_cast<float>(s) / static_cast<float>(steps);
      int gx = 0, gy = 0;
      if (!worldToGrid(x0_m + dx * t, y0_m + dy * t, gx, gy)) continue;
      if (gx == prev_gx && gy == prev_gy) continue;
      if (mark_hit_occupied && end_valid && gx == end_gx && gy == end_gy) continue;
      prev_gx = gx;
      prev_gy = gy;
      addLogOdds(gx, gy, DELTA_FREE);
    }
    if (mark_hit_occupied && end_valid) addLogOdds(end_gx, end_gy, DELTA_OCC);
  }

  void updateFromMecanumSensors(float rover_x_m, float rover_y_m, float rover_yaw_rad,
                                const uint16_t tof8_mm[64], bool tof8_ok, float tof_pitch_deg,
                                uint16_t left_mm, bool left_ok,
                                uint16_t right_mm, bool right_ok,
                                uint16_t rl_mm, bool rl_ok,
                                uint16_t rr_mm, bool rr_ok) {
    if (!isfinite(rover_x_m) || !isfinite(rover_y_m) || !isfinite(rover_yaw_rad)) return;
    if (!isfinite(tof_pitch_deg)) tof_pitch_deg = 0.0f;
    recenterAround(rover_x_m, rover_y_m);
    const float cy = cosf(rover_yaw_rad);
    const float sy = sinf(rover_yaw_rad);

    // 1. Forward 8x8 VL53L5CX Mast at (x=0, y=0)
    if (tof8_ok && tof8_mm != nullptr) {
      for (int c = 0; c < 8; ++c) {
        bool has_hit = false;
        float best_horiz_mm = 1e9f;
        float hit_rx_m = 0.0f, hit_ry_m = 0.0f;
        bool open_horizon = false;

        for (int r = 0; r < 8; ++r) {
          const uint16_t d_mm = tof8_mm[r * 8 + c];
          if (d_mm >= TofProjectionMecanum::TOF_INVALID_MM) {
            if (r >= 3 && r <= 4) open_horizon = true;
            continue;
          }
          float rx_mm = 0.0f, ry_mm = 0.0f, rz_mm = 0.0f, horiz_mm = 0.0f;
          if (!TofProjectionMecanum::projectCell(8, r, c, d_mm, tof_pitch_deg, rx_mm, ry_mm, rz_mm, horiz_mm)) {
            continue;
          }
          if (rz_mm <= TofProjectionMecanum::GROUND_FILTER_MARGIN_MM ||
              rz_mm > TofProjectionMecanum::CEILING_FILTER_MAX_MM) {
            continue;
          }
          if (horiz_mm < best_horiz_mm) {
            best_horiz_mm = horiz_mm;
            hit_rx_m = rx_mm * 0.001f;
            hit_ry_m = ry_mm * 0.001f;
            has_hit = true;
          }
        }

        if (has_hit) {
          const float wx = rover_x_m + hit_rx_m * cy - hit_ry_m * sy;
          const float wy = rover_y_m + hit_rx_m * sy + hit_ry_m * cy;
          raytraceRay(rover_x_m, rover_y_m, wx, wy, true);
        } else if (open_horizon) {
          float ux = 1.0f, uy = 0.0f, uz = 0.0f;
          TofProjectionMecanum::unitRay(8, 4, c, ux, uy, uz);
          const float fx = 1.80f * ux;
          const float fy = 1.80f * uy;
          raytraceRay(rover_x_m, rover_y_m, rover_x_m + fx * cy - fy * sy,
                      rover_y_m + fx * sy + fy * cy, false);
        }
      }
    }

    // 2. 4x Perimeter VL53L0X rays at exact ROS2 REP-103 mounts
    auto integrateSingle = [&](float mx_m, float my_m, float dx_b, float dy_b,
                               uint16_t dist_mm, bool ok, float clear_free_m) {
      if (!ok || dist_mm == 0u) return;
      const float sx = rover_x_m + mx_m * cy - my_m * sy;
      const float sy_w = rover_y_m + mx_m * sy + my_m * cy;
      const float dx_w = dx_b * cy - dy_b * sy;
      const float dy_w = dx_b * sy + dy_b * cy;
      if (dist_mm >= 20u && dist_mm < 1900u) {
        const float dm = static_cast<float>(dist_mm) * 0.001f;
        raytraceRay(sx, sy_w, sx + dm * dx_w, sy_w + dm * dy_w, true);
      } else {
        raytraceRay(sx, sy_w, sx + clear_free_m * dx_w, sy_w + clear_free_m * dy_w, false);
      }
    };

    static constexpr float INV_SQRT2 = 0.70710678f;
    integrateSingle(0.0f,    +0.0515f,  0.0f,      +1.0f,      left_mm,  left_ok,  1.20f); // CH0 +90 deg
    integrateSingle(0.0f,    -0.0515f,  0.0f,      -1.0f,      right_mm, right_ok, 1.20f); // CH1 -90 deg
    integrateSingle(-0.080f, +0.0696f, -INV_SQRT2, +INV_SQRT2, rl_mm,    rl_ok,    1.00f); // CH2 +135 deg
    integrateSingle(-0.080f, -0.0696f, -INV_SQRT2, -INV_SQRT2, rr_mm,    rr_ok,    1.00f); // CH3 -135 deg
  }

  CorridorScoreResult scoreBestCorridor(float rover_x_m, float rover_y_m,
                                        float current_yaw_rad,
                                        float min_clear_m = 0.30f) const {
    CorridorScoreResult best = {current_yaw_rad, 0.0f, -1e9f, false};
    for (int deg = 0; deg < 360; deg += 5) {
      const float theta = wrapPi(static_cast<float>(deg) * (PI_F / 180.0f));
      const float dir_x = cosf(theta);
      const float dir_y = sinf(theta);
      const float perp_x = -dir_y * 0.10f;
      const float perp_y = dir_x * 0.10f;

      float clear_m = 1.80f;
      int free_center = 0, free_flanks = 0, unknown_frontier = 0;
      uint32_t visited_sum = 0;
      for (int step = 1; step <= 18; ++step) {
        const float r = static_cast<float>(step) * 0.10f;
        const float cx = rover_x_m + r * dir_x;
        const float cy = rover_y_m + r * dir_y;
        const int8_t c_val = getCellWorld(cx, cy);
        const int8_t l_val = getCellWorld(cx + perp_x, cy + perp_y);
        const int8_t r_val = getCellWorld(cx - perp_x, cy - perp_y);
        if (c_val >= OCC_THRESH || l_val >= OCC_THRESH || r_val >= OCC_THRESH) {
          clear_m = r - 0.10f;
          break;
        }
        if (c_val <= FREE_THRESH) ++free_center;
        else if (c_val > FREE_THRESH && c_val < OCC_THRESH && step >= 4) ++unknown_frontier;
        if (l_val <= FREE_THRESH) ++free_flanks;
        if (r_val <= FREE_THRESH) ++free_flanks;
        visited_sum += getVisitedWorld(cx, cy);
      }

      const float turn_cost = fabsf(wrapPi(theta - current_yaw_rad));
      const float score = clear_m * 100.0f +
                          static_cast<float>(free_center) * 8.0f +
                          static_cast<float>(free_flanks) * 2.0f +
                          static_cast<float>(unknown_frontier) * 2.5f -
                          static_cast<float>(visited_sum) * 0.045f -
                          turn_cost * 3.0f;
      if (score > best.best_score) {
        best.best_score = score;
        best.best_yaw_rad = theta;
        best.best_clear_m = clear_m;
        best.found_clear = (clear_m >= min_clear_m);
      }
    }
    return best;
  }

  void countStates(int& free_cnt, int& occ_cnt, int& unknown_cnt) const {
    free_cnt = 0; occ_cnt = 0; unknown_cnt = 0;
    for (int i = 0; i < GRID_DIM * GRID_DIM; ++i) {
      if (cells_[i] <= FREE_THRESH) ++free_cnt;
      else if (cells_[i] >= OCC_THRESH) ++occ_cnt;
      else ++unknown_cnt;
    }
  }

 private:
  int32_t origin_ix_;
  int32_t origin_iy_;
  int8_t cells_[GRID_DIM * GRID_DIM];
  uint8_t visited_[GRID_DIM * GRID_DIM];

  static int32_t floorCell(float coord_m) {
    if (!isfinite(coord_m)) return 0;
    if (coord_m < -1000.0f) coord_m = -1000.0f;
    else if (coord_m > 1000.0f) coord_m = 1000.0f;
    return static_cast<int32_t>(floorf(coord_m / CELL_SIZE_M));
  }

  bool worldToGrid(float wx_m, float wy_m, int& gx, int& gy) const {
    const int32_t ix = floorCell(wx_m) - origin_ix_;
    const int32_t iy = floorCell(wy_m) - origin_iy_;
    if (ix < 0 || ix >= GRID_DIM || iy < 0 || iy >= GRID_DIM) return false;
    gx = static_cast<int>(ix);
    gy = static_cast<int>(iy);
    return true;
  }

  void addLogOdds(int gx, int gy, int8_t delta) {
    int val = static_cast<int>(cells_[gy * GRID_DIM + gx]) + static_cast<int>(delta);
    if (val < LOG_MIN) val = LOG_MIN;
    if (val > LOG_MAX) val = LOG_MAX;
    cells_[gy * GRID_DIM + gx] = static_cast<int8_t>(val);
  }
};
