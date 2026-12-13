#!/usr/bin/env python3
"""
Automated Pi 3B+ setup script:
1. Waits for 192.168.0.103 to come online (SSH port 22 open)
2. Installs Arducam IMX519 Pivariety kernel driver and libcamera packages
3. Configures /boot/config.txt for IMX519 and I2S Duplex Soundcard
4. Installs audio/voice prerequisites (openWakeWord, ALSA utilities, websockets)
"""

import os
import sys
import time
import socket
import paramiko

PI_HOST = "192.168.0.103"
PI_USER = "ayush"
PI_PASS = os.environ.get("PI_PASSWORD") or os.environ.get("SSH_PASSWORD") or "a199519955A."
KEY_PATH = os.path.expanduser("~/.ssh/id_ed25519")

def wait_for_pi(timeout_sec=None):
    print(f"[*] Waiting for Raspberry Pi 3B+ at {PI_HOST}:22 (daemon mode)...")
    start = time.time()
    while True:
        if timeout_sec and (time.time() - start >= timeout_sec):
            print("[-] Timeout waiting for Pi 3B+.")
            return False
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.settimeout(2.0)
        try:
            s.connect((PI_HOST, 22))
            s.close()
            print(f"[+] Pi 3B+ is ONLINE at {PI_HOST}:22!")
            return True
        except (socket.timeout, ConnectionRefusedError, OSError):
            pass
        finally:
            s.close()
        time.sleep(5)
        elapsed = int(time.time() - start)
        if elapsed > 0 and elapsed % 120 == 0:
            print(f"    ... waiting for Pi 3B+ ({elapsed}s elapsed)")

def connect_ssh():
    client = paramiko.SSHClient()
    client.set_missing_host_key_policy(paramiko.AutoAddPolicy())
    if os.path.exists(KEY_PATH):
        try:
            client.connect(PI_HOST, username=PI_USER, key_filename=KEY_PATH, timeout=10)
            return client
        except Exception:
            pass
    client.connect(PI_HOST, username=PI_USER, password=PI_PASS, timeout=15, look_for_keys=False, allow_agent=False)
    return client

def run_cmd(client, cmd, sudo=False):
    if sudo:
        cmd = f"echo '{PI_PASS}' | sudo -S bash -c \"{cmd}\""
    print(f"[CMD] {cmd[:80]}...")
    stdin, stdout, stderr = client.exec_command(cmd, timeout=300)
    out = stdout.read().decode('utf-8', 'ignore')
    err = stderr.read().decode('utf-8', 'ignore')
    if out.strip():
        print(f"[OUT] {out.strip()[:200]}")
    if err.strip() and "password" not in err.lower():
        print(f"[ERR] {err.strip()[:200]}")
    return out, err

def main():
    if not wait_for_pi():
        sys.exit(1)
    
    print("[*] Connecting via SSH...")
    ssh = connect_ssh()
    print("[+] SSH Connected successfully!")

    # 1. System info & Kernel check
    out, _ = run_cmd(ssh, "uname -a")
    print(f"[+] Kernel: {out.strip()}")

    # 2. Check /boot/config.txt vs /boot/firmware/config.txt
    out, _ = run_cmd(ssh, "test -f /boot/firmware/config.txt && echo firmware || echo boot")
    cfg_path = "/boot/firmware/config.txt" if "firmware" in out else "/boot/config.txt"
    print(f"[+] Active config path: {cfg_path}")

    # 3. Add dtoverlays for IMX519 and Duplex I2S Soundcard
    overlay_block = """
# Mecanum Rover Hardware Overlays
camera_auto_detect=0
dtoverlay=imx519
dtoverlay=googlevoicehat-soundcard
dtparam=i2c_arm=on
dtparam=i2s=on
"""
    cmd_append = f"grep -q 'dtoverlay=imx519' {cfg_path} || echo '{overlay_block.strip()}' >> {cfg_path}"
    run_cmd(ssh, cmd_append, sudo=True)
    print("[+] Configured hardware overlays in config.txt")

    # 4. Download and install Arducam Pivariety package script
    print("[*] Downloading Arducam Pivariety install script...")
    run_cmd(ssh, "wget -O /tmp/install_pivariety_pkgs.sh https://github.com/ArduCAM/Arducam-Pivariety-V4L2-Driver/releases/download/install_script/install_pivariety_pkgs.sh && chmod +x /tmp/install_pivariety_pkgs.sh")
    
    # 5. Install IMX519 driver
    print("[*] Installing IMX519 kernel driver & libcamera...")
    run_cmd(ssh, "/tmp/install_pivariety_pkgs.sh -p imx519_kernel_driver", sudo=True)
    run_cmd(ssh, "/tmp/install_pivariety_pkgs.sh -p libcamera_dev", sudo=True)
    run_cmd(ssh, "/tmp/install_pivariety_pkgs.sh -p libcamera_apps", sudo=True)

    # 6. Install Audio / Voice Python packages
    print("[*] Installing audio / voice dependencies...")
    run_cmd(ssh, "apt-get update && apt-get install -y python3-pip python3-numpy portaudio19-dev libasound2-dev alsa-utils sox", sudo=True)
    run_cmd(ssh, "pip3 install --break-system-packages websockets sounddevice openwakeword || pip3 install websockets sounddevice openwakeword")

    # 7. Check camera detection
    out, _ = run_cmd(ssh, "dmesg | grep -i imx519 || libcamera-still --list-cameras || true")
    print("[+] Camera check result:", out.strip())

    ssh.close()
    print("[+] All Pi 3B+ Pivariety and audio prerequisites installed!")

if __name__ == "__main__":
    main()
