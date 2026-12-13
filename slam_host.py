"""
Lightweight SOTA host SLAM, VQF IMU tracking, and vectorized Omni MPPI planner.
Designed for <3% real-time CPU usage on a 4th-gen Intel Core i7:
  - VQF 9D orientation & magnetic disturbance rejection (Laidig & Seel 2023)
  - TinySLAM / BreezySLAM likelihood-field 2D scan matcher (Steux & Hamzaoui 2010)
  - Vectorized 2D Holonomic MPPI local planner (reduced N=64 rollouts for low CPU)
"""
from __future__ import annotations

import math
from typing import Dict, List, Optional, Tuple

import numpy as np

try:
    from vqf import VQF as _VQFImpl
except ImportError:
    _VQFImpl = None


L5_FOV_RAD = math.radians(45.0)
L5_DTHETA = L5_FOV_RAD / 8.0
INV_SQRT2 = 0.7071067811865476

# (mount_x_m, mount_y_m, dir_x_body, dir_y_body) matching ROS2 REP-103 base_link
L0X_EXTRINSICS = (
    (0.0, +0.0515, 0.0, +1.0),                 # Left (+90 deg)
    (0.0, -0.0515, 0.0, -1.0),                 # Right (-90 deg)
    (-0.080, +0.0696, -INV_SQRT2, +INV_SQRT2), # Rear-Left (+135 deg)
    (-0.080, -0.0696, -INV_SQRT2, -INV_SQRT2), # Rear-Right (-135 deg)
)


class VqfAttitudeTracker:
    """Wrapper around VQF (when installed) with lightweight pure-NumPy 9D fallback."""

    def __init__(self, nominal_dt: float = 0.02) -> None:
        self.nominal_dt = nominal_dt
        self._vqf = _VQFImpl(gyrTs=nominal_dt, accTs=nominal_dt, magTs=nominal_dt) if _VQFImpl else None
        self.quat = np.array([1.0, 0.0, 0.0, 0.0], dtype=np.float64)
        self.mag_ref_norm: Optional[float] = None
        self.mag_disturbed = False
        self.yaw_deg = 0.0
        self.pitch_deg = 0.0
        self.roll_deg = 0.0

    def update(self, gyro_dps: List[float], acc_g: List[float], mag: Optional[List[float]] = None) -> Dict[str, object]:
        gyr = np.asarray(gyro_dps, dtype=np.float64) * (math.pi / 180.0)
        acc = np.asarray(acc_g, dtype=np.float64) * 9.80665
        has_mag = mag is not None and len(mag) >= 3 and (abs(mag[0]) + abs(mag[1]) + abs(mag[2])) > 1.0
        if has_mag:
            m_vec = np.asarray(mag[:3], dtype=np.float64)
            m_norm = float(np.linalg.norm(m_vec))
            if self.mag_ref_norm is None:
                self.mag_ref_norm = m_norm
            else:
                rel_dev = abs(m_norm - self.mag_ref_norm) / max(1e-3, self.mag_ref_norm)
                self.mag_disturbed = rel_dev > 0.25
                if not self.mag_disturbed:
                    self.mag_ref_norm = 0.98 * self.mag_ref_norm + 0.02 * m_norm
        else:
            m_vec = None

        if self._vqf is not None:
            if has_mag and not self.mag_disturbed:
                self._vqf.update(gyr, acc, m_vec)
                self.quat = self._vqf.getQuat9D()
            else:
                self._vqf.update(gyr, acc)
                self.quat = self._vqf.getQuat6D()
        else:
            self._fallback_step(gyr, acc, m_vec if (has_mag and not self.mag_disturbed) else None)

        w, x, y, z = [float(v) for v in self.quat]
        self.roll_deg = math.degrees(math.atan2(2.0 * (w * x + y * z), 1.0 - 2.0 * (x * x + y * y)))
        s = max(-1.0, min(1.0, 2.0 * (w * y - z * x)))
        self.pitch_deg = math.degrees(math.asin(s))
        self.yaw_deg = math.degrees(math.atan2(2.0 * (w * z + x * y), 1.0 - 2.0 * (y * y + z * z)))
        return {
            "vqf_active": self._vqf is not None,
            "mag_disturbed": self.mag_disturbed,
            "roll_deg": round(self.roll_deg, 2),
            "pitch_deg": round(self.pitch_deg, 2),
            "yaw_deg": round(self.yaw_deg, 2),
        }

    def _fallback_step(self, gyr: np.ndarray, acc: np.ndarray, mag: Optional[np.ndarray]) -> None:
        dt = self.nominal_dt
        w, x, y, z = self.quat
        gx, gy, gz = gyr
        dq = 0.5 * dt * np.array([
            -x * gx - y * gy - z * gz,
             w * gx + y * gz - z * gy,
             w * gy - x * gz + z * gx,
             w * gz + x * gy - y * gx,
        ])
        q = self.quat + dq
        an = float(np.linalg.norm(acc))
        if 4.0 < an < 16.0:
            ax, ay, az = acc / an
            roll_a = math.atan2(ay, az)
            pitch_a = math.atan2(-ax, math.hypot(ay, az))
            yaw_c = math.atan2(2.0 * (q[0] * q[3] + q[1] * q[2]), 1.0 - 2.0 * (q[2] * q[2] + q[3] * q[3]))
            if mag is not None:
                mx, my = float(mag[0]), float(mag[1])
                yaw_m = math.atan2(-my, mx)
                err = ((yaw_m - yaw_c + math.pi) % (2.0 * math.pi)) - math.pi
                yaw_c += 0.02 * err
            cy, sy = math.cos(yaw_c * 0.5), math.sin(yaw_c * 0.5)
            cp, sp = math.cos(pitch_a * 0.5), math.sin(pitch_a * 0.5)
            cr, sr = math.cos(roll_a * 0.5), math.sin(roll_a * 0.5)
            qa = np.array([
                cr * cp * cy + sr * sp * sy,
                sr * cp * cy - cr * sp * sy,
                cr * sp * cy + sr * cp * sy,
                cr * cp * sy - sr * sp * cy,
            ])
            if float(np.dot(q, qa)) < 0.0:
                qa = -qa
            q = 0.96 * q + 0.04 * qa
        self.quat = q / max(1e-9, float(np.linalg.norm(q)))


class TinySlam2D:
    """
    NumPy TinySLAM / likelihood-field 2D scan matcher + occupancy grid.
    Builds a 160x160 (8.0m x 8.0m @ 5 cm/cell) occupancy map in <0.6 ms/scan on i7.
    """

    def __init__(self, grid_dim: int = 160, cell_m: float = 0.05) -> None:
        self.grid_dim = grid_dim
        self.cell_m = cell_m
        self.half_span_m = 0.5 * grid_dim * cell_m
        self.log_odds = np.zeros((grid_dim, grid_dim), dtype=np.float32)
        self.pose_x = 0.0
        self.pose_y = 0.0
        self.pose_yaw = 0.0
        self.initialized = False
        self.scan_count = 0
        self._last_odom: Optional[Tuple[float, float, float]] = None

    @staticmethod
    def build_scan_points(col_min_mm: List[int], l0x_mm: List[int]) -> np.ndarray:
        """Convert 8 forward VL53L5CX sectors + 4x VL53L0X beams to (N, 2) body-frame hit points (m)."""
        pts: List[Tuple[float, float]] = []
        if col_min_mm and len(col_min_mm) >= 8:
            for c in range(8):
                mm = int(col_min_mm[c])
                if 25 <= mm <= 3200:
                    r_m = mm * 0.001
                    theta = (3.5 - c) * L5_DTHETA
                    pts.append((r_m * math.cos(theta), r_m * math.sin(theta)))
        if l0x_mm and len(l0x_mm) >= 4:
            for k, (mx, my, ux, uy) in enumerate(L0X_EXTRINSICS):
                mm = int(l0x_mm[k])
                if 25 <= mm <= 1750:
                    r_m = mm * 0.001
                    pts.append((mx + r_m * ux, my + r_m * uy))
        if not pts:
            return np.empty((0, 2), dtype=np.float32)
        return np.asarray(pts, dtype=np.float32)

    def _likelihood_field(self) -> np.ndarray:
        """Fast 3x3 max-dilated soft obstacle likelihood field for TinySLAM hole scoring."""
        occ = np.clip((self.log_odds > 0.45).astype(np.float32), 0.0, 1.0)
        padded = np.pad(occ, 1, mode="constant", constant_values=0.0)
        nbr_max = np.maximum.reduce([
            padded[:-2, :-2], padded[:-2, 1:-1], padded[:-2, 2:],
            padded[1:-1, :-2], padded[1:-1, 1:-1], padded[1:-1, 2:],
            padded[2:, :-2], padded[2:, 1:-1], padded[2:, 2:],
        ])
        return np.maximum(occ, 0.55 * nbr_max)

    def _world_to_idx(self, wx: np.ndarray, wy: np.ndarray) -> Tuple[np.ndarray, np.ndarray, np.ndarray]:
        gx = np.floor((wx + self.half_span_m) / self.cell_m).astype(np.int32)
        gy = np.floor((wy + self.half_span_m) / self.cell_m).astype(np.int32)
        valid = (gx >= 0) & (gx < self.grid_dim) & (gy >= 0) & (gy < self.grid_dim)
        return gx, gy, valid

    def step(self, odom_x_m: float, odom_y_m: float, odom_yaw_rad: float,
             scan_pts_body: np.ndarray) -> Tuple[float, float, float]:
        """Update TinySLAM pose via vectorized Monte-Carlo hole search + log-odds map update."""
        if not (math.isfinite(odom_x_m) and math.isfinite(odom_y_m) and math.isfinite(odom_yaw_rad)):
            return self.pose_x, self.pose_y, self.pose_yaw
        if not self.initialized or self._last_odom is None:
            self.pose_x, self.pose_y, self.pose_yaw = odom_x_m, odom_y_m, odom_yaw_rad
            self._last_odom = (odom_x_m, odom_y_m, odom_yaw_rad)
            self.initialized = True
        else:
            px, py, pyaw = self._last_odom
            dx = odom_x_m - px
            dy = odom_y_m - py
            dyaw = ((odom_yaw_rad - pyaw + math.pi) % (2.0 * math.pi)) - math.pi
            self._last_odom = (odom_x_m, odom_y_m, odom_yaw_rad)

            # Rotate odometry delta into SLAM yaw frame to propagate prior
            d_rel = math.hypot(dx, dy)
            ang = math.atan2(dy, dx) - pyaw + self.pose_yaw if d_rel > 1e-6 else self.pose_yaw
            self.pose_x += d_rel * math.cos(ang)
            self.pose_y += d_rel * math.sin(ang)
            self.pose_yaw = ((self.pose_yaw + dyaw + math.pi) % (2.0 * math.pi)) - math.pi

        if scan_pts_body.shape[0] >= 3 and self.scan_count >= 2:
            # TinySLAM vectorized multi-candidate likelihood scoring (33 candidates)
            dxs = np.array([0.0, -0.04, 0.04, 0.0, 0.0, -0.08, 0.08, -0.04, 0.04, -0.04, 0.04], dtype=np.float32)
            dys = np.array([0.0, 0.0, 0.0, -0.04, 0.04, 0.0, 0.0, -0.04, -0.04, 0.04, 0.04], dtype=np.float32)
            dyaws = np.array([0.0, -0.035, 0.035], dtype=np.float32)

            cx = self.pose_x + dxs[:, None]
            cy = self.pose_y + dys[:, None]
            th = self.pose_yaw + dyaws[None, :]
            ct = np.cos(th)[..., None]
            st = np.sin(th)[..., None]
            bx = scan_pts_body[:, 0][None, None, :]
            by = scan_pts_body[:, 1][None, None, :]

            wx = cx[..., None] + bx * ct - by * st
            wy = cy[..., None] + bx * st + by * ct
            gx, gy, valid = self._world_to_idx(wx, wy)
            gx_c = np.clip(gx, 0, self.grid_dim - 1)
            gy_c = np.clip(gy, 0, self.grid_dim - 1)

            field = self._likelihood_field()
            scores = np.sum(np.where(valid, field[gy_c, gx_c], 0.0), axis=2)
            # Gentle quadratic prior toward odometry prediction
            prior_pen = 0.08 * ((dxs[:, None] / 0.05) ** 2 + (dys[:, None] / 0.05) ** 2 + (dyaws[None, :] / 0.05) ** 2)
            total = scores - prior_pen
            best_i, best_j = np.unravel_index(int(np.argmax(total)), total.shape)
            if total[best_i, best_j] > total[0, 0] + 0.15:
                self.pose_x += float(dxs[best_i])
                self.pose_y += float(dys[best_i])
                self.pose_yaw = ((self.pose_yaw + float(dyaws[best_j]) + math.pi) % (2.0 * math.pi)) - math.pi

        if scan_pts_body.shape[0] > 0:
            self._integrate_scan(scan_pts_body)
        self.scan_count += 1
        return self.pose_x, self.pose_y, self.pose_yaw

    def _integrate_scan(self, scan_pts_body: np.ndarray) -> None:
        ct = math.cos(self.pose_yaw)
        st = math.sin(self.pose_yaw)
        wx = self.pose_x + scan_pts_body[:, 0] * ct - scan_pts_body[:, 1] * st
        wy = self.pose_y + scan_pts_body[:, 0] * st + scan_pts_body[:, 1] * ct

        # Carve free space along rays (7 uniform samples per ray) + occupy endpoints
        ts = np.linspace(0.12, 0.88, 7, dtype=np.float32)[:, None]
        fx = self.pose_x + (wx[None, :] - self.pose_x) * ts
        fy = self.pose_y + (wy[None, :] - self.pose_y) * ts
        fgx, fgy, fval = self._world_to_idx(fx, fy)
        self.log_odds[fgy[fval], fgx[fval]] -= 0.18

        hgx, hgy, hval = self._world_to_idx(wx, wy)
        self.log_odds[hgy[hval], hgx[hval]] += 0.65
        np.clip(self.log_odds, -4.0, 5.0, out=self.log_odds)

    def occupied_points(self, max_pts: int = 128) -> List[List[float]]:
        ys, xs = np.where(self.log_odds > 0.75)
        if xs.size == 0:
            return []
        if xs.size > max_pts:
            step = max(1, xs.size // max_pts)
            xs = xs[::step][:max_pts]
            ys = ys[::step][:max_pts]
        wx = (xs.astype(np.float32) + 0.5) * self.cell_m - self.half_span_m
        wy = (ys.astype(np.float32) + 0.5) * self.cell_m - self.half_span_m
        return [[round(float(x), 3), round(float(y), 3)] for x, y in zip(wx, wy)]


class HolonomicMppiPlanner:
    """
    Lightweight vectorized NumPy MPPI planner for smooth omni/70%-tank trajectories.
    Uses N=64 rollouts over 8 steps (<0.4 ms on 4th-gen Core i7).
    """

    def __init__(self, n_samples: int = 64, horizon: int = 8, dt: float = 0.08, temp: float = 0.45) -> None:
        self.n_samples = n_samples
        self.horizon = horizon
        self.dt = dt
        self.temp = temp
        self.rng = np.random.default_rng(42)

    def plan_step(self, slam: TinySlam2D, goal_x_m: Optional[float] = None,
                  goal_y_m: Optional[float] = None, pref_tank: float = 0.7) -> Tuple[float, float, float]:
        """Compute normalized (vx, vy, wz) in [-1..+1] (body +X fwd, +Y left, +Z CCW)."""
        if goal_x_m is None or goal_y_m is None:
            goal_x_m = slam.pose_x + 1.2 * math.cos(slam.pose_yaw)
            goal_y_m = slam.pose_y + 1.2 * math.sin(slam.pose_yaw)

        # Sample control rollouts in body frame: vx [0..0.9], vy [-0.7..0.7], wz [-1.8..1.8]
        vx = np.clip(0.55 + self.rng.normal(0.0, 0.25, size=(self.n_samples, 1)), -0.35, 0.90)
        vy = np.clip(self.rng.normal(0.0, 0.30, size=(self.n_samples, 1)), -0.75, 0.75)
        wz = np.clip(self.rng.normal(0.0, 0.85, size=(self.n_samples, 1)), -1.80, 1.80)

        x = np.full(self.n_samples, slam.pose_x, dtype=np.float32)
        y = np.full(self.n_samples, slam.pose_y, dtype=np.float32)
        yaw = np.full(self.n_samples, slam.pose_yaw, dtype=np.float32)
        cost = np.zeros(self.n_samples, dtype=np.float32)

        occ_grid = slam.log_odds
        gdim = slam.grid_dim
        half = slam.half_span_m
        cell = slam.cell_m

        for _ in range(self.horizon):
            cy = np.cos(yaw)
            sy = np.sin(yaw)
            x += (vx[:, 0] * cy - vy[:, 0] * sy) * self.dt
            y += (vx[:, 0] * sy + vy[:, 0] * cy) * self.dt
            yaw += wz[:, 0] * self.dt

            gx = np.floor((x + half) / cell).astype(np.int32)
            gy = np.floor((y + half) / cell).astype(np.int32)
            in_bounds = (gx >= 0) & (gx < gdim) & (gy >= 0) & (gy < gdim)
            gx_c = np.clip(gx, 0, gdim - 1)
            gy_c = np.clip(gy, 0, gdim - 1)
            lo = np.where(in_bounds, occ_grid[gy_c, gx_c], 1.0)
            cost += np.where(lo > 0.35, 35.0, 0.0)

        dist_goal = np.hypot(goal_x_m - x, goal_y_m - y)
        # Encourage tank-style cruise (low lateral vy) unless obstacle avoidance forces holonomic dodge
        cost += 4.5 * dist_goal + (3.2 * pref_tank) * np.abs(vy[:, 0]) + 0.35 * np.abs(wz[:, 0])
        min_c = float(np.min(cost))
        w = np.exp(-(cost - min_c) / max(0.05, self.temp))
        w /= max(1e-9, float(np.sum(w)))

        u_vx = float(np.sum(w * vx[:, 0])) / 0.90
        u_vy = float(np.sum(w * vy[:, 0])) / 0.75
        u_wz = float(np.sum(w * wz[:, 0])) / 1.80
        return (
            max(-1.0, min(1.0, u_vx)),
            max(-1.0, min(1.0, u_vy)),
            max(-1.0, min(1.0, u_wz)),
        )
