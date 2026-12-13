#!/usr/bin/env python3
"""Unit tests for Mecanum (0xA7) Dashboard <-> S3 Remote <-> C3 <-> RP2040 bridge."""

import math
import os
import socket
import struct
import sys
import threading
import unittest
from fastapi.testclient import TestClient

ROVER_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
if ROVER_ROOT not in sys.path:
    sys.path.insert(0, ROVER_ROOT)

import slam_host  # noqa: E402
import web_telemetry_server as wts  # noqa: E402


class TestMecanumS3Bridge(unittest.TestCase):
    def setUp(self):
        wts.latest_telemetry["c3_linked"] = False
        wts.latest_telemetry["rp_alive"] = False
        wts.latest_telemetry["link_type"] = "Initializing..."
        wts.latest_telemetry["tof8_cols"] = [4000] * 8
        wts.latest_telemetry["mode"] = 0

    def test_pack_rover_pkt_12_bytes(self):
        pkt = wts._pack_rover_pkt(wts.PKT_TYPE_DRIVE, -25, 80, 15, 65, 4, wts.FLAG_CRASH_OFF, 0)
        self.assertEqual(len(pkt), 12)
        magic, ptype, x, y, z, spd, mode, flags, arg, seq = struct.unpack("<BBbbbBBBhH", pkt)
        self.assertEqual(magic, 0xA7)
        self.assertEqual(ptype, wts.PKT_TYPE_DRIVE)
        self.assertEqual((x, y, z), (-25, 80, 15))
        self.assertEqual((spd, mode, flags, arg), (65, 4, wts.FLAG_CRASH_OFF, 0))
        self.assertGreaterEqual(seq, 1)

    def test_telem_46_and_ext_38_and_ack_12_concat(self):
        # 46-byte TelemPkt: q = identity (w=1 -> 16384), yaw=0, acc_z=1000mg
        telem46 = struct.pack(
            "<BB4h3h3hH2H4h2hHBBH",
            0xA7, 8,
            16384, 0, 0, 0,
            16, -32, 48,
            0, 0, 1000,
            320, 450, 460,
            120, 130, 110, 140,
            45, -12,
            (78 << 8) | 12,  # 7.8V, AUTO_HOLO_STRAFE = 12
            0x07, 88, 101
        )
        self.assertEqual(len(telem46), 46)

        ext38 = struct.pack(
            "<BB2H5H8HBBBBH",
            0xA7, 10,
            310, 520,
            410, 420, 610, 620, 280,
            280, 290, 310, 400, 500, 600, 700, 800,
            5, 12, wts.FLAG_C3_BRIDGE | wts.FLAG_RP_ALIVE | wts.FLAG_TOF8_OK, 0, 101
        )
        self.assertEqual(len(ext38), 38)

        ack12 = struct.pack(
            "<BBbbbBBBhH",
            0xA7, 2,
            12, 0, 0, 60, 5, wts.FLAG_C3_BRIDGE | wts.FLAG_RP_ALIVE, 0, 102
        )
        self.assertEqual(len(ack12), 12)

        parsed = wts.process_binary_mecanum_bytes(telem46 + ext38 + ack12, link_label="S3-UDP")
        self.assertEqual(parsed, 3)
        self.assertTrue(wts.latest_telemetry["c3_linked"])
        self.assertTrue(wts.latest_telemetry["rp_alive"])
        self.assertIn("S3->C3->RP2040", wts.latest_telemetry["link_type"])
        self.assertEqual(wts.latest_telemetry["us_l_mm"], 310)
        self.assertEqual(wts.latest_telemetry["us_r_mm"], 520)
        self.assertEqual(wts.latest_telemetry["tof_rl_mm"], 610)
        self.assertEqual(wts.latest_telemetry["tof_rr_mm"], 620)
        self.assertEqual(wts.latest_telemetry["tof_pt_mm"], 280)
        self.assertEqual(wts.latest_telemetry["tof8_cols"], [280, 290, 310, 400, 500, 600, 700, 800])
        self.assertEqual(wts.latest_telemetry["mode"], 5)
        self.assertEqual(wts.latest_telemetry["auto_state_id"], 12)
        self.assertEqual(wts.latest_telemetry["pos_x"], 0.45)
        self.assertEqual(wts.latest_telemetry["pos_y"], -0.12)

    def test_c3_only_ack_reports_rp2040_down(self):
        ack_c3_only = struct.pack(
            "<BBbbbBBBhH",
            0xA7, 2,
            0, 0, 0, 50, 0, wts.FLAG_C3_BRIDGE, 0, 5
        )
        parsed = wts.process_binary_mecanum_bytes(ack_c3_only, link_label="S3-HTTP")
        self.assertEqual(parsed, 1)
        self.assertTrue(wts.latest_telemetry["c3_linked"])
        self.assertFalse(wts.latest_telemetry["rp_alive"])
        self.assertIn("C3 Only - RP2040 Down", wts.latest_telemetry["link_type"])

    def test_framed_rover_link_stream_and_bad_crc_rejected(self):
        payload_54 = struct.pack(
            "<BB4h3h3h2H5H4h2hHBBH",
            0xA7, 8,
            16384, 0, 0, 0,
            0, 0, 0,
            0, 0, 1000,
            300, 400,
            410, 420, 510, 520, 250,
            0, 0, 0, 0,
            10, 20,
            (75 << 8) | 0, 0x03, 95, 77
        )
        self.assertEqual(len(payload_54), 54)
        frame = wts._pack_rover_link_frame(0x02, payload_54)

        bad_frame = bytearray(frame)
        bad_frame[-1] ^= 0xFF
        self.assertEqual(wts.process_binary_mecanum_bytes(bytes(bad_frame), link_label="S3-COM"), 0)

        dec = wts.MecanumStreamDecoder(link_label="S3-COM:COM14")
        noisy = b"[REMOTE] Booting...\r\n" + frame[:17]
        self.assertEqual(dec.feed(noisy), 0)
        self.assertEqual(dec.feed(frame[17:]), 1)
        self.assertEqual(wts.latest_telemetry["tof_rl_mm"], 510)
        self.assertEqual(wts.latest_telemetry["tof_rr_mm"], 520)
        self.assertTrue(wts.latest_telemetry["rp_alive"])

    def test_wiring_docs_match_pins_h(self):
        with open(os.path.join(ROVER_ROOT, "master_wiring_guide.md"), "r", encoding="utf-8") as f:
            mwg = f.read()
        self.assertIn("UART0 TX ───►┤  1 [GP0]", mwg)
        self.assertIn("UART0 RX ◄───┤  2 [GP1]", mwg)
        self.assertIn("**GPIO 20 (RX)** | **Pico GP0 (UART0 TX)**", mwg)
        self.assertIn("**GPIO 21 (TX)** | **Pico GP1 (UART0 RX)**", mwg)

        with open(os.path.join(ROVER_ROOT, "COMPREHENSIVE_WIRING_GUIDE.md"), "r", encoding="utf-8") as f:
            cwg = f.read()
        self.assertIn("**GP0** (UART0 TX) | ESP32-C3 `GPIO 20` (RX)", cwg)
        self.assertIn("**GP1** (UART0 RX) | ESP32-C3 `GPIO 21` (TX)", cwg)

    def test_ws_commands_emit_12b_0xa7_packets_to_s3_bridge(self):
        rx_sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        rx_sock.bind(("127.0.0.1", 0))
        rx_sock.settimeout(1.0)
        port = rx_sock.getsockname()[1]

        orig_ip = wts.s3_bridge_ip
        orig_port = wts.s3_bridge_udp_port
        orig_is_self = wts._is_self_ip
        orig_last_rx = wts.last_s3_rx_time
        try:
            wts.s3_bridge_ip = "127.0.0.1"
            wts.s3_bridge_udp_port = port
            wts.last_s3_rx_time = 1e12
            wts._is_self_ip = lambda _ip: False

            client = TestClient(wts.app)
            r = client.get("/api/s3/status")
            self.assertEqual(r.status_code, 200)
            self.assertEqual(r.json()["s3_bridge_ip"], "127.0.0.1")

            with client.websocket_connect("/ws/telemetry") as ws:
                ws.send_json({"type": "control", "vx": 0.5, "vy": -0.25, "vz": 0.4, "speed": 75, "mode": 1})
                pkt1, _ = rx_sock.recvfrom(64)
                self.assertEqual(len(pkt1), 12)
                m, pt, x, y, z, spd, md, fl, arg, _ = struct.unpack("<BBbbbBBBhH", pkt1)
                self.assertEqual((m, pt, x, y, z, spd, md), (0xA7, wts.PKT_TYPE_DRIVE, -25, 50, 20, 75, 1))

                ws.send_json({"type": "set_mode", "mode": 9, "crash_prot": False})
                pkt2, _ = rx_sock.recvfrom(64)
                m, pt, x, y, z, spd, md, fl, arg, _ = struct.unpack("<BBbbbBBBhH", pkt2)
                self.assertEqual((m, pt, md, fl), (0xA7, wts.PKT_TYPE_MODE, 9, wts.FLAG_CRASH_OFF))

                ws.send_json({"type": "estop"})
                pkt3, _ = rx_sock.recvfrom(64)
                m, pt, x, y, z, spd, md, fl, arg, _ = struct.unpack("<BBbbbBBBhH", pkt3)
                self.assertEqual((m, pt, x, y, z), (0xA7, wts.PKT_TYPE_STOP, 0, 0, 0))
        finally:
            rx_sock.close()
            wts.s3_bridge_ip = orig_ip
            wts.s3_bridge_udp_port = orig_port
            wts._is_self_ip = orig_is_self
            wts.last_s3_rx_time = orig_last_rx

    def test_framed_mecanum_ext_38_and_crash_prot_and_auto_stop(self):
        ext38 = struct.pack(
            "<BB2H5H8HBBBBH",
            0xA7, 10,
            250, 350,
            400, 410, 500, 510, 220,
            220, 240, 260, 280, 300, 320, 340, 360,
            9, 13, wts.FLAG_C3_BRIDGE | wts.FLAG_RP_ALIVE | wts.FLAG_TOF8_OK, 0, 202
        )
        frame38 = wts._pack_rover_link_frame(0x0A, ext38)
        dec = wts.MecanumStreamDecoder(link_label="S3-COM:COM9")
        self.assertEqual(dec.feed(b"[CTRL-TILT] R:+0.0 P:+0.0\r\n" + frame38), 1)
        self.assertEqual(wts.latest_telemetry["tof_rl_mm"], 500)
        self.assertEqual(wts.latest_telemetry["tof8_cols"][0], 220)
        self.assertEqual(wts.latest_telemetry["mode"], 9)
        self.assertEqual(wts.latest_telemetry["tof_r_mm"], 410)
        self.assertEqual(wts.latest_telemetry["tof_cm"], 22.0)
        self.assertTrue(wts.latest_telemetry["tof8_ok"])
        self.assertTrue(wts.latest_telemetry["crash_prot"])

        # Verify FLAG_CRASH_OFF propagates from MecanumExtPkt
        ext38_off = struct.pack(
            "<BB2H5H8HBBBBH",
            0xA7, 10,
            250, 350,
            400, 410, 500, 510, 220,
            220, 240, 260, 280, 300, 320, 340, 360,
            8, 0, wts.FLAG_C3_BRIDGE | wts.FLAG_RP_ALIVE | wts.FLAG_CRASH_OFF, 0, 203
        )
        self.assertEqual(wts.process_binary_mecanum_bytes(ext38_off, link_label="S3-UDP"), 1)
        self.assertFalse(wts.latest_telemetry["crash_prot"])
        self.assertEqual(wts.latest_telemetry["mode"], 8)

        # Verify link expiry after 2.5s silence
        wts.last_mec_rx_time = 100.0
        wts._expire_stale_mec_link(103.0)
        self.assertFalse(wts.latest_telemetry["c3_linked"])
        self.assertFalse(wts.latest_telemetry["rp_alive"])
        self.assertIn("Offline", wts.latest_telemetry["link_type"])

        # Verify crash_prot=False persists across control packets & zero-vel control in MODE_AUTO sends PKT_DRIVE
        rx_sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        rx_sock.bind(("127.0.0.1", 0))
        rx_sock.settimeout(1.0)
        port = rx_sock.getsockname()[1]

        orig_ip = wts.s3_bridge_ip
        orig_port = wts.s3_bridge_udp_port
        orig_is_self = wts._is_self_ip
        orig_last_rx = wts.last_s3_rx_time
        orig_cp = wts.latest_telemetry.get("crash_prot", True)
        try:
            wts.s3_bridge_ip = "127.0.0.1"
            wts.s3_bridge_udp_port = port
            wts.last_s3_rx_time = 1e12
            wts._is_self_ip = lambda _ip: False

            client = TestClient(wts.app)
            with client.websocket_connect("/ws/telemetry") as ws:
                ws.send_json({"type": "set_mode", "mode": 9, "crash_prot": False})
                _, _ = rx_sock.recvfrom(64)

                # Release key in MODE_AUTO -> should send PKT_TYPE_DRIVE (0,0,0) with FLAG_CRASH_OFF
                ws.send_json({"type": "control", "vx": 0.0, "vy": 0.0, "vz": 0.0, "speed": 60, "mode": 9})
                pkt_auto, _ = rx_sock.recvfrom(64)
                _, pt, _, _, _, _, md, fl, _, _ = struct.unpack("<BBbbbBBBhH", pkt_auto)
                self.assertEqual(pt, wts.PKT_TYPE_DRIVE)
                self.assertEqual(md, 9)
                self.assertTrue(bool(fl & wts.FLAG_CRASH_OFF))

                # Release key in MODE_TANK (8) -> should send PKT_TYPE_DRIVE (0,0,0) preserving mode 8
                ws.send_json({"type": "control", "vx": 0.0, "vy": 0.0, "vz": 0.0, "speed": 60, "mode": 8})
                pkt_tank, _ = rx_sock.recvfrom(64)
                _, pt_t, _, _, _, _, md_t, fl_t, _, _ = struct.unpack("<BBbbbBBBhH", pkt_tank)
                self.assertEqual(pt_t, wts.PKT_TYPE_DRIVE)
                self.assertEqual(md_t, 8)
                self.assertTrue(bool(fl_t & wts.FLAG_CRASH_OFF))

                # Both heading_reset and reset_heading aliases emit PKT_TYPE_HEADING_RESET
                ws.send_json({"type": "reset_heading"})
                pkt_hr, _ = rx_sock.recvfrom(64)
                _, pt_hr, _, _, _, _, _, fl_hr, _, _ = struct.unpack("<BBbbbBBBhH", pkt_hr)
                self.assertEqual(pt_hr, wts.PKT_TYPE_HEADING_RESET)
                self.assertTrue(bool(fl_hr & wts.FLAG_CRASH_OFF))

                # Explicit estop -> PKT_TYPE_STOP with mode 0
                ws.send_json({"type": "estop"})
                pkt_stop, _ = rx_sock.recvfrom(64)
                _, pt_s, _, _, _, _, md_s, _, _, _ = struct.unpack("<BBbbbBBBhH", pkt_stop)
                self.assertEqual(pt_s, wts.PKT_TYPE_STOP)
                self.assertEqual(md_s, 0)
        finally:
            rx_sock.close()
            wts.s3_bridge_ip = orig_ip
            wts.s3_bridge_udp_port = orig_port
            wts._is_self_ip = orig_is_self
            wts.last_s3_rx_time = orig_last_rx
            wts.latest_telemetry["crash_prot"] = orig_cp

    def test_struct_sizes_flags_and_auto_states_parity(self):
        self.assertEqual(struct.calcsize("<BBbbbBBBhH"), 12)
        self.assertEqual(struct.calcsize("<BB4h3h3hH2H4h2hHBBH"), 46)
        self.assertEqual(struct.calcsize("<BB4h3h3h2H5H4h2hHBBH"), 54)
        self.assertEqual(struct.calcsize("<BB2H5H8HBBBBH"), 38)
        self.assertEqual(struct.calcsize("<8HBBH"), 20)

        self.assertEqual(wts.FLAG_TURBO, 0x01)
        self.assertEqual(wts.FLAG_CRAWL, 0x02)
        self.assertEqual(wts.FLAG_AUTO, 0x04)
        self.assertEqual(wts.FLAG_CRASH_OFF, 0x08)
        self.assertEqual(wts.FLAG_IMPACT, 0x10)
        self.assertEqual(wts.FLAG_RP_ALIVE, 0x20)
        self.assertEqual(wts.FLAG_C3_BRIDGE, 0x40)
        self.assertEqual(wts.FLAG_TOF8_OK, 0x80)
        self.assertEqual(set(wts.AUTO_STATES.keys()), set(range(16)))

    def test_tof8_col_pkt_and_tof_geometry(self):
        tof8_payload = struct.pack("<8HBBH", 300, 320, 340, 360, 380, 400, 420, 440, 1, 4, 99)
        frame = wts._pack_rover_link_frame(wts.MSG_TOF8, tof8_payload)
        self.assertEqual(wts.process_binary_mecanum_bytes(frame, link_label="S3-COM"), 1)
        self.assertTrue(wts.latest_telemetry["tof8_ok"])
        self.assertEqual(wts.latest_telemetry["tof8_cols"][0], 300)
        self.assertEqual(wts.latest_telemetry["tof_mm"], 300)
        self.assertEqual(wts.latest_telemetry["mode"], 4)

        tof8_bad = struct.pack("<8HBBH", 300, 320, 340, 360, 380, 400, 420, 440, 0, 4, 100)
        self.assertEqual(wts.process_binary_mecanum_bytes(wts._pack_rover_link_frame(wts.MSG_TOF8, tof8_bad), link_label="S3-COM"), 1)
        self.assertFalse(wts.latest_telemetry["tof8_ok"])
        self.assertEqual(wts.latest_telemetry["tof8_cols"], [4000] * 8)
        self.assertIsNone(wts.latest_telemetry["tof_mm"])

        # SLAM extrinsics: 4x VL53L0X (+90, -90, +135, -135) + 8x8 mast (0 deg)
        pts = slam_host.TinySlam2D.build_scan_points([1000] * 8, [500, 600, 700, 800])
        self.assertEqual(pts.shape, (12, 2))
        # Left (+90 deg) at (0, +0.0515 + 0.5)
        self.assertAlmostEqual(float(pts[8, 0]), 0.0, places=3)
        self.assertAlmostEqual(float(pts[8, 1]), 0.5515, places=3)
        # Right (-90 deg) at (0, -0.0515 - 0.6)
        self.assertAlmostEqual(float(pts[9, 0]), 0.0, places=3)
        self.assertAlmostEqual(float(pts[9, 1]), -0.6515, places=3)
        # RL (+135 deg) at (-0.080 - 0.7/sqrt(2), +0.0696 + 0.7/sqrt(2))
        self.assertAlmostEqual(float(pts[10, 0]), -0.080 - 0.7 * slam_host.INV_SQRT2, places=3)
        self.assertAlmostEqual(float(pts[10, 1]), 0.0696 + 0.7 * slam_host.INV_SQRT2, places=3)

        # update_sensory_memory uses exact 4x VL53L0X + 8x8 mast (not phantom FL/FR)
        wts.obstacle_memory.clear()
        wts.latest_telemetry["us_l_mm"] = 500
        wts.latest_telemetry["us_r_mm"] = 0
        wts.latest_telemetry["tof_rl_mm"] = 0
        wts.latest_telemetry["tof_rr_mm"] = 0
        wts.latest_telemetry["tof_fl_mm"] = 400
        wts.latest_telemetry["tof_fr_mm"] = 400
        wts.latest_telemetry["tof_pt_mm"] = 0
        wts.latest_telemetry["tof8_cols"] = [4000] * 8
        wts.update_sensory_memory(0.0, 0.0, 0.0, 500, 400, 400)
        self.assertEqual(len(wts.obstacle_memory), 1)
        self.assertAlmostEqual(wts.obstacle_memory[0][0], 0.0, delta=0.002)
        self.assertAlmostEqual(wts.obstacle_memory[0][1], 0.5515, delta=0.002)

    def test_stale_telemetry_cleared_on_disconnect_and_serial_lock(self):
        ext38 = struct.pack(
            "<BB2H5H8HBBBBH",
            0xA7, 10,
            250, 350,
            400, 410, 500, 510, 220,
            220, 240, 260, 280, 300, 320, 340, 360,
            3, 0, wts.FLAG_C3_BRIDGE | wts.FLAG_RP_ALIVE | wts.FLAG_TOF8_OK, 0, 11
        )
        self.assertEqual(wts.process_binary_mecanum_bytes(ext38, link_label="S3-UDP"), 1)
        self.assertTrue(wts.latest_telemetry["tof8_ok"])
        self.assertEqual(wts.latest_telemetry["us_l_mm"], 250)

        # RP2040 down while C3 still linked -> clears stale sensor telemetry
        ack_c3_only = struct.pack("<BBbbbBBBhH", 0xA7, 2, 0, 0, 0, 50, 0, wts.FLAG_C3_BRIDGE, 0, 12)
        self.assertEqual(wts.process_binary_mecanum_bytes(ack_c3_only, link_label="S3-UDP"), 1)
        self.assertTrue(wts.latest_telemetry["c3_linked"])
        self.assertFalse(wts.latest_telemetry["rp_alive"])
        self.assertFalse(wts.latest_telemetry["tof8_ok"])
        self.assertEqual(wts.latest_telemetry["us_l_mm"], 0)
        self.assertEqual(wts.latest_telemetry["tof8_cols"], [4000] * 8)
        self.assertIsNone(wts.latest_telemetry["tof_mm"])

        # Re-populate then expire link after 2.5s
        self.assertEqual(wts.process_binary_mecanum_bytes(ext38, link_label="S3-UDP"), 1)
        wts.last_mec_rx_time = 100.0
        wts._expire_stale_mec_link(103.0)
        self.assertFalse(wts.latest_telemetry["c3_linked"])
        self.assertFalse(wts.latest_telemetry["rp_alive"])
        self.assertFalse(wts.latest_telemetry["tof8_ok"])
        self.assertEqual(wts.latest_telemetry["us_l_mm"], 0)
        self.assertIsNone(wts.latest_telemetry["tof_mm"])

        # Serial write uses s3_serial_lock and clears conn on write error
        class _FailWriteSerial:
            def __init__(self):
                self.locked_during_write = False
                self.closed = False

            def write(self, _data):
                self.locked_during_write = not wts.s3_serial_lock.acquire(blocking=False)
                if not self.locked_during_write:
                    wts.s3_serial_lock.release()
                raise OSError("disconnected")

            def close(self):
                self.closed = True

        fake = _FailWriteSerial()
        orig_conn = wts.s3_serial_conn
        orig_port = wts.s3_serial_port_name
        try:
            with wts.s3_serial_lock:
                wts.s3_serial_conn = fake
                wts.s3_serial_port_name = "COM99"
            wts._send_rover_raw_packet(wts._pack_rover_pkt(wts.PKT_TYPE_PING, 0, 0, 0, 50, 0, 0, 0))
            self.assertTrue(fake.locked_during_write)
            self.assertTrue(fake.closed)
            self.assertIsNone(wts.s3_serial_conn)
            self.assertIsNone(wts.s3_serial_port_name)
        finally:
            with wts.s3_serial_lock:
                wts.s3_serial_conn = orig_conn
                wts.s3_serial_port_name = orig_port


if __name__ == "__main__":
    unittest.main()
