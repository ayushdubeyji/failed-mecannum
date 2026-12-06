#!/usr/bin/env python3
"""
flash_remote.py - Automated Flasher & Serial Tool for Waveshare ESP32-S3 Remote Controller.
Supports auto-port detection, continuous plug-and-play wait, high-speed 921,600 baud flashing via
esptool / arduino-cli, and optional serial telemetry monitoring.
"""

import sys
import os
import time
import argparse
import subprocess
import glob

def find_arduino_cli():
    candidates = [
        r"C:\Users\dell\Desktop\code\gyro\arduino-cli.exe",
        r"C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe",
        "arduino-cli"
    ]
    for c in candidates:
        if os.path.isabs(c) and os.path.exists(c):
            return c
        elif not os.path.isabs(c):
            try:
                res = subprocess.run([c, "version"], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
                if res.returncode == 0:
                    return c
            except Exception:
                pass
    return candidates[0]

def detect_ports():
    try:
        import serial.tools.list_ports
        ports = list(serial.tools.list_ports.comports())
        return ports
    except ImportError:
        # Fallback via PowerShell
        cmd = ["powershell", "-NoProfile", "-Command", "[System.IO.Ports.SerialPort]::GetPortNames()"]
        try:
            res = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, check=True)
            names = [line.strip() for line in res.stdout.splitlines() if line.strip()]
            class DummyPort:
                def __init__(self, device):
                    self.device = device
                    self.description = "Serial Port"
                    self.hwid = ""
                    self.vid = None
                    self.pid = None
            return [DummyPort(p) for p in names]
        except Exception:
            return []

def find_esp32_port(wait_timeout=0):
    start = time.time()
    print("[*] Scanning for Waveshare ESP32-S3 remote port...")
    
    while True:
        ports = detect_ports()
        esp_candidates = []
        for p in ports:
            desc = (p.description or "").lower()
            hwid = (p.hwid or "").lower()
            vid = getattr(p, 'vid', None)
            pid = getattr(p, 'pid', None)
            
            # ESP32-S3 Native USB JTAG/CDC: VID 0x303A, PID 0x1001
            # CH340 / CP210x USB-to-UART bridges also common
            if vid == 0x303A or "303a" in hwid or "jtag" in desc or "esp32" in desc or "wch" in desc or "cp210" in desc:
                esp_candidates.append(p.device)
            elif "usb serial" in desc or "usb-serial" in desc:
                esp_candidates.append(p.device)

        if esp_candidates:
            print(f"[+] Found candidate port(s): {', '.join(esp_candidates)}")
            return esp_candidates[0]

        if ports:
            # Fallback to the first available COM port if no specific ESP marker
            first = ports[0].device
            print(f"[!] No explicit ESP32 signature found, using first available: {first}")
            return first

        if wait_timeout <= 0 or (time.time() - start) > wait_timeout:
            break

        time.sleep(1.0)
        sys.stdout.write(".")
        sys.stdout.flush()

    return None

def find_build_binaries(sketch_dir):
    build_dir = os.path.join(sketch_dir, "build", "esp32.esp32.esp32s3")
    if not os.path.exists(build_dir):
        # Check standard sketch dir
        build_dir = os.path.join(sketch_dir, "build")
    
    merged_files = glob.glob(os.path.join(build_dir, "*.merged.bin"))
    bin_files = glob.glob(os.path.join(build_dir, "*.ino.bin"))
    bootloader_files = glob.glob(os.path.join(build_dir, "*.ino.bootloader.bin"))
    partition_files = glob.glob(os.path.join(build_dir, "*.ino.partitions.bin"))
    
    merged_bin = merged_files[0] if merged_files else None
    app_bin = bin_files[0] if bin_files else None
    boot_bin = bootloader_files[0] if bootloader_files else None
    part_bin = partition_files[0] if partition_files else None
    boot_app0 = os.path.join(build_dir, "boot_app0.bin")
    if not os.path.exists(boot_app0):
        boot_app0 = None
    
    return merged_bin, app_bin, boot_bin, part_bin, boot_app0

def flash_with_esptool(port, baud, merged_bin, app_bin, boot_bin, part_bin, boot_app0):
    print(f"\n[+] Flashing firmware via esptool directly at {baud} baud...")
    cmd = [
        sys.executable, "-m", "esptool",
        "--chip", "esp32s3",
        "--port", port,
        "--baud", str(baud),
        "--before", "default_reset",
        "--after", "hard_reset",
        "write_flash", "-z",
        "--flash_mode", "dio",
        "--flash_freq", "80m",
        "--flash_size", "16MB"
    ]
    
    if merged_bin and os.path.exists(merged_bin):
        print(f"[*] Flashing turnkey all-in-one merged binary: {merged_bin}")
        cmd.extend(["0x0", merged_bin])
    else:
        # Standard ESP32-S3 individual partition layout
        if boot_bin and os.path.exists(boot_bin):
            cmd.extend(["0x0", boot_bin])
        if part_bin and os.path.exists(part_bin):
            cmd.extend(["0x8000", part_bin])
        if boot_app0 and os.path.exists(boot_app0):
            cmd.extend(["0xe000", boot_app0])
        if app_bin and os.path.exists(app_bin):
            cmd.extend(["0x10000", app_bin])
        else:
            print("[-] Target app binary missing!")
            return False
        
    print(f"[*] Command: {' '.join(cmd)}")
    res = subprocess.run(cmd)
    return res.returncode == 0

def flash_with_arduino_cli(cli_path, sketch_dir, port):
    print(f"\n[+] Flashing firmware via arduino-cli upload to {port}...")
    fqbn = "esp32:esp32:esp32s3:PSRAM=opi,FlashMode=qio,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,CDCOnBoot=cdc"
    cmd = [
        cli_path, "upload",
        "-p", port,
        "--fqbn", fqbn,
        sketch_dir
    ]
    print(f"[*] Command: {' '.join(cmd)}")
    res = subprocess.run(cmd)
    return res.returncode == 0

def main():
    parser = argparse.ArgumentParser(description="Flash Waveshare ESP32-S3 Remote Controller Firmware")
    parser.add_argument("--port", "-p", help="Serial COM port (e.g. COM14). Auto-detected if omitted.", default=None)
    parser.add_argument("--baud", "-b", type=int, default=921600, help="Baud rate for flashing (default: 921600)")
    parser.add_argument("--wait", "-w", type=int, default=30, help="Seconds to wait for ESP32-S3 connection (default: 30s)")
    parser.add_argument("--sketch", "-s", default=r"C:\Users\dell\Desktop\rover\s3_remote", help="Path to s3_remote sketch folder")
    parser.add_argument("--compile", "-c", action="store_true", help="Compile sketch before flashing")
    parser.add_argument("--monitor", "-m", action="store_true", help="Open serial monitor after flashing")
    args = parser.parse_args()

    cli_path = find_arduino_cli()
    sketch_dir = os.path.abspath(args.sketch)
    
    if args.compile:
        print(f"[*] Compiling sketch: {sketch_dir}")
        fqbn = "esp32:esp32:esp32s3:PSRAM=opi,FlashMode=qio,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,CDCOnBoot=cdc"
        compile_cmd = [cli_path, "compile", "--fqbn", fqbn, "--export-binaries", sketch_dir]
        c_res = subprocess.run(compile_cmd)
        if c_res.returncode != 0:
            print("[-] Compilation failed! Aborting flash.")
            sys.exit(1)
        print("[+] Compilation succeeded.")

    port = args.port
    if not port:
        port = find_esp32_port(wait_timeout=args.wait)

    if not port:
        print(f"\n[-] Error: No ESP32-S3 remote detected on any COM port within {args.wait}s.")
        print("[*] Please connect the Waveshare ESP32-S3 Remote via USB-C and re-run.")
        sys.exit(1)

    print(f"\n[+] Selected Port: {port}")
    merged_bin, app_bin, boot_bin, part_bin, boot_app0 = find_build_binaries(sketch_dir)
    success = False

    target_found = (merged_bin and os.path.exists(merged_bin)) or (app_bin and os.path.exists(app_bin))
    if target_found:
        if merged_bin:
            print(f"[+] Found turnkey merged binary: {merged_bin}")
        else:
            print(f"[+] Found app binary: {app_bin}")
        try:
            success = flash_with_esptool(port, args.baud, merged_bin, app_bin, boot_bin, part_bin, boot_app0)
        except Exception as e:
            print(f"[!] esptool encountered an issue: {e}. Falling back to arduino-cli...")
            success = False

    if not success:
        print("[*] Attempting flash via arduino-cli...")
        success = flash_with_arduino_cli(cli_path, sketch_dir, port)

    if success:
        print("\n===========================================================")
        print(" [SUCCESS] Waveshare ESP32-S3 Remote successfully flashed! ")
        print("===========================================================")
        if args.monitor:
            print(f"[*] Opening serial monitor on {port} @ 115200 baud (Ctrl+C to exit)...")
            try:
                import serial
                with serial.Serial(port, 115200, timeout=1) as ser:
                    while True:
                        line = ser.readline()
                        if line:
                            sys.stdout.write(line.decode('utf-8', errors='replace'))
            except KeyboardInterrupt:
                print("\n[*] Monitor closed.")
    else:
        print("\n[-] Flashing failed. Check USB connection and driver.")
        sys.exit(1)

if __name__ == "__main__":
    main()
