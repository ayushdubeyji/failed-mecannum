#!/usr/bin/env python3
import os
import paramiko

HOST = '192.168.0.111'
USER = 'ayush'
PASS = os.environ.get('SSH_PASSWORD') or 'a199519955A.'

print(f"[*] Connecting to {HOST}...")
ssh = paramiko.SSHClient()
ssh.set_missing_host_key_policy(paramiko.AutoAddPolicy())
ssh.connect(HOST, username=USER, password=PASS, timeout=10)

def run(cmd, sudo=False):
    if sudo:
        cmd = f"echo '{PASS}' | sudo -S bash -c \"{cmd}\""
    stdin, stdout, stderr = ssh.exec_command(cmd, timeout=30)
    out = stdout.read().decode('utf-8', 'ignore').strip()
    return out

print("\n--- BASELINE MEMORY ---")
print(run("free -h"))

print("\n[*] Applying GUI and Desktop Optimizations...")

# 1. Disable GNOME animations
run("DISPLAY=:0 DBUS_SESSION_BUS_ADDRESS=unix:path=/run/user/1000/bus gsettings set org.gnome.desktop.interface enable-animations false || true")

# 2. Mask tracker miners
run("systemctl --user stop tracker-miner-fs-3 tracker-miner-rss-3 tracker-extract-3 2>/dev/null || true")
run("systemctl --user mask tracker-miner-fs-3 tracker-miner-rss-3 tracker-extract-3 2>/dev/null || true")

# 3. Mask Evolution services
run("systemctl --user stop evolution-source-registry evolution-calendar-factory evolution-addressbook-factory 2>/dev/null || true")
run("systemctl --user mask evolution-source-registry evolution-calendar-factory evolution-addressbook-factory 2>/dev/null || true")

# 4. Stop remote desktop & crash reporters
run("systemctl --user stop gnome-remote-desktop 2>/dev/null || true")
run("systemctl --user disable gnome-remote-desktop 2>/dev/null || true")
run("systemctl disable --now apport whoopsie 2>/dev/null || true", sudo=True)

# 5. Kernel RAM tuning & drop caches
run("sysctl -w vm.swappiness=10", sudo=True)
run("sysctl -w vm.vfs_cache_pressure=50", sudo=True)
run("sync; echo 3 > /proc/sys/vm/drop_caches", sudo=True)

print("\n--- OPTIMIZED MEMORY ---")
print(run("free -h"))

print("\n--- TOP 10 MEMORY PROCESSES ---")
print(run("ps aux --sort=-%mem | head -n 11"))

ssh.close()
print("\n[+] Host Ubuntu RAM optimization complete!")
