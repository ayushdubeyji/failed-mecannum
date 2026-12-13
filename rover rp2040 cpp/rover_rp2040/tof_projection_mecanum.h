#pragma once
#include <math.h>
#include <stdint.h>

namespace TofProjectionMecanum {

static constexpr float DEG2RAD_F = 0.01745329252f;
static constexpr float TOF_MOUNT_X_MM = 0.0f;
static constexpr float TOF_MOUNT_Z_GND_MM = 150.0f;
static constexpr float TOF_FOV_DEG = 45.0f;
static constexpr float GROUND_FILTER_MARGIN_MM = 35.0f;
static constexpr float CEILING_FILTER_MAX_MM = 480.0f;
static constexpr uint16_t TOF_INVALID_MM = 4000u;

inline void unitRay(int grid_n, int row, int col, float& ux, float& uy, float& uz) {
  if (grid_n <= 0) { ux = 1.0f; uy = 0.0f; uz = 0.0f; return; }
  const float fov_rad = TOF_FOV_DEG * DEG2RAD_F;
  const float step = fov_rad / static_cast<float>(grid_n);
  const float half_idx = 0.5f * static_cast<float>(grid_n - 1);
  const float elev = (half_idx - static_cast<float>(row)) * step;
  const float azim = (half_idx - static_cast<float>(col)) * step;
  ux = 1.0f;
  uy = tanf(azim);
  uz = tanf(elev);
}

inline bool projectCell(int grid_n, int row, int col, uint16_t d_mm, float tof_pitch_deg,
                        float& out_x_rover_mm, float& out_y_rover_mm,
                        float& out_z_gnd_mm, float& out_horiz_mm) {
  if (grid_n <= 0 || d_mm < 15u || d_mm >= TOF_INVALID_MM) {
    return false;
  }
  if (!isfinite(tof_pitch_deg)) tof_pitch_deg = 0.0f;
  float ux = 1.0f, uy = 0.0f, uz = 0.0f;
  unitRay(grid_n, row, col, ux, uy, uz);
  const float pitch_rad = tof_pitch_deg * DEG2RAD_F;
  const float cos_p = cosf(pitch_rad);
  const float sin_p = sinf(pitch_rad);
  const float rx = ux * cos_p + uz * sin_p;
  const float ry = uy;
  const float rz = -ux * sin_p + uz * cos_p;
  const float df = static_cast<float>(d_mm);
  out_x_rover_mm = TOF_MOUNT_X_MM + df * rx;
  out_y_rover_mm = df * ry;
  out_z_gnd_mm = TOF_MOUNT_Z_GND_MM + df * rz;
  out_horiz_mm = df * hypotf(rx, ry);
  return true;
}

inline void computeClearances(const uint16_t cells[64], bool tof_ok, float tof_pitch_deg,
                              uint16_t out_col_min[8], uint16_t& min_front_mm,
                              uint16_t& front_left_zone_mm, uint16_t& front_right_zone_mm,
                              uint16_t& left_clear_mm, uint16_t& right_clear_mm) {
  for (int c = 0; c < 8; ++c) out_col_min[c] = TOF_INVALID_MM;
  if (!tof_ok) {
    min_front_mm = TOF_INVALID_MM;
    front_left_zone_mm = TOF_INVALID_MM;
    front_right_zone_mm = TOF_INVALID_MM;
    left_clear_mm = TOF_INVALID_MM;
    right_clear_mm = TOF_INVALID_MM;
    return;
  }

  for (int r = 0; r < 8; ++r) {
    for (int c = 0; c < 8; ++c) {
      float x_mm = 0.0f, y_mm = 0.0f, z_mm = 0.0f, horiz_mm = 0.0f;
      if (!projectCell(8, r, c, cells[r * 8 + c], tof_pitch_deg, x_mm, y_mm, z_mm, horiz_mm)) {
        continue;
      }
      if (!isfinite(horiz_mm) || !isfinite(z_mm) ||
          z_mm <= GROUND_FILTER_MARGIN_MM || z_mm > CEILING_FILTER_MAX_MM) {
        continue;
      }
      const float clamped_h = (horiz_mm < 15.0f) ? 15.0f : horiz_mm;
      const uint16_t h_u16 = (clamped_h >= static_cast<float>(TOF_INVALID_MM))
                                 ? TOF_INVALID_MM
                                 : static_cast<uint16_t>(lroundf(clamped_h));
      if (h_u16 < out_col_min[c]) out_col_min[c] = h_u16;
    }
  }

  uint16_t fmin = TOF_INVALID_MM;
  for (int c = 2; c < 6; ++c) {
    if (out_col_min[c] < fmin) fmin = out_col_min[c];
  }
  min_front_mm = fmin;

  uint16_t fl_z = TOF_INVALID_MM;
  for (int c = 0; c <= 2; ++c) if (out_col_min[c] < fl_z) fl_z = out_col_min[c];
  uint16_t fr_z = TOF_INVALID_MM;
  for (int c = 5; c <= 7; ++c) if (out_col_min[c] < fr_z) fr_z = out_col_min[c];
  front_left_zone_mm = fl_z;
  front_right_zone_mm = fr_z;

  uint16_t l_min = TOF_INVALID_MM, r_min = TOF_INVALID_MM;
  uint32_t l_sum = 0, r_sum = 0;
  for (int c = 0; c < 4; ++c) {
    uint16_t v = (out_col_min[c] < 2000u) ? out_col_min[c] : 2000u;
    l_sum += v;
    if (out_col_min[c] < l_min) l_min = out_col_min[c];
  }
  for (int c = 4; c < 8; ++c) {
    uint16_t v = (out_col_min[c] < 2000u) ? out_col_min[c] : 2000u;
    r_sum += v;
    if (out_col_min[c] < r_min) r_min = out_col_min[c];
  }
  uint16_t l_mean = static_cast<uint16_t>(l_sum / 4u);
  uint16_t r_mean = static_cast<uint16_t>(r_sum / 4u);
  left_clear_mm = (l_min >= TOF_INVALID_MM) ? TOF_INVALID_MM
                                            : static_cast<uint16_t>(0.65f * l_min + 0.35f * l_mean);
  right_clear_mm = (r_min >= TOF_INVALID_MM) ? TOF_INVALID_MM
                                             : static_cast<uint16_t>(0.65f * r_min + 0.35f * r_mean);
}

}  // namespace TofProjectionMecanum
