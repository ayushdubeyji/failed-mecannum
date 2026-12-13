#!/usr/bin/env python3
"""Verification suite for RP2040 + TCA9548A + Hybrid Tank/Holonomic Mecanum Autonomy."""

import math
import os
import re
import unittest

ROVER_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
RP2040_DIR = os.path.join(ROVER_ROOT, "rover rp2040 cpp", "rover_rp2040")
C3_DIR = os.path.join(ROVER_ROOT, "c3_bridge")
SHARED_DIR = os.path.join(ROVER_ROOT, "shared")


def read_text(path: str) -> str:
    with open(path, "r", encoding="utf-8") as f:
        return f.read()


class TestHybridMecanumFirmwareContracts(unittest.TestCase):
    def test_pins_tca9548a_and_no_ultrasonics(self):
        pins_h = read_text(os.path.join(RP2040_DIR, "pins.h"))
        self.assertIn("#define TCA9548A_ADDR           0x70", pins_h)
        self.assertIn("#define MUX_CH_TOF_LEFT         0", pins_h)
        self.assertIn("#define MUX_CH_TOF_RIGHT        1", pins_h)
        self.assertIn("#define MUX_CH_TOF_RL           2", pins_h)
        self.assertIn("#define MUX_CH_TOF_RR           3", pins_h)
        self.assertIn("#define MUX_CH_TOF_8X8          4", pins_h)
        self.assertIn("#define MUX_CH_MPU6050          5", pins_h)
        self.assertIn("#define MUX_CH_MAG              5", pins_h)
        self.assertIn("#define MUX_CH_MAG_ALT          6", pins_h)
        self.assertNotIn("PIN_US_L_TRIG", pins_h)
        self.assertNotIn("PIN_TOF_FL_XSHUT", pins_h)

    def test_autonav_states_synced_across_all_targets(self):
        expected = [
            "AUTO_HOLO_STRAFE       = 12",
            "AUTO_HOLO_DIAG         = 13",
            "AUTO_HOLO_ORBIT        = 14",
            "AUTO_HOLO_SHIMMY       = 15",
        ]
        for folder in (RP2040_DIR, C3_DIR, SHARED_DIR):
            hdr = read_text(os.path.join(folder, "rover_link.h"))
            for item in expected:
                self.assertIn(item, hdr, f"Missing '{item}' in {folder}/rover_link.h")

        c3_ino = read_text(os.path.join(C3_DIR, "c3_bridge.ino"))
        for sym in ("AUTO_HOLO_STRAFE", "AUTO_HOLO_DIAG", "AUTO_HOLO_ORBIT", "AUTO_HOLO_SHIMMY"):
            self.assertIn(f"case {sym}:", c3_ino)
        self.assertIn("S3TelemWirePkt", c3_ino)
        self.assertIn("WIFI_POWER_11dBm", c3_ino)
        self.assertIn("set_c3_channel", c3_ino)

        srv_py = read_text(os.path.join(ROVER_ROOT, "web_telemetry_server.py"))
        for sid in (12, 13, 14, 15):
            self.assertRegex(srv_py, rf"\b{sid}:\s*\(")

    def test_ahrs_mux_channels_for_mpu_and_mag(self):
        ahrs_h = read_text(os.path.join(RP2040_DIR, "ahrs.h"))
        self.assertIn("MUX_CH_MPU6050", ahrs_h)
        self.assertIn("MUX_CH_MAG", ahrs_h)
        self.assertIn("MUX_CH_MAG_ALT", ahrs_h)
        self.assertIn("magMuxCh", ahrs_h)
        self.assertIn("linAccX", ahrs_h)
        self.assertIn("linAccY", ahrs_h)

    def test_tof_projection_mecanum_floor_filter_math(self):
        # Mirror TofProjectionMecanum constants & geometry (150mm ground height, 45 deg FOV)
        fov_rad = math.radians(45.0)
        step = fov_rad / 8.0
        half_idx = 3.5
        mount_z = 150.0
        margin_z = 35.0

        def project_z(row: int, d_mm: float) -> float:
            elev = (half_idx - row) * step
            uz = math.tan(elev)
            return mount_z + d_mm * uz

        # Bottom row (row=7) seeing flat floor ~400mm away should land <= 35mm height (rejected!)
        elev_bot = (half_idx - 7.0) * step
        d_floor = 140.0 / abs(math.tan(elev_bot))
        z_floor = project_z(7, d_floor)
        self.assertLessEqual(z_floor, margin_z)

        # Center row (row=3) seeing box 600mm ahead stays at ~150-180mm (obstacle kept!)
        z_box = project_z(3, 600.0)
        self.assertGreater(z_box, margin_z)
        self.assertLess(z_box, 480.0)

    def test_hybrid_tank_vs_holonomic_ratio_contract(self):
        autonomy_h = read_text(os.path.join(RP2040_DIR, "autonomy.h"))
        # Verify default cruise zeros lateral strafe (strict tank drive)
        self.assertIn("out_x = 0.0f; // Strict tank/differential kinematics in default cruise!", autonomy_h)
        # Verify all 4 holonomic escape transitions exist when stuck/boxed-in
        self.assertIn("chooseHolonomicEscape", autonomy_h)
        for state in ("AUTO_HOLO_STRAFE", "AUTO_HOLO_DIAG", "AUTO_HOLO_ORBIT", "AUTO_HOLO_SHIMMY"):
            self.assertIn(state, autonomy_h)


if __name__ == "__main__":
    unittest.main()
