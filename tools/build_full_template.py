import os

OUTPUT_FILE = r"C:\Users\dell\Desktop\rover\tools\template.html"

def make_template():
    with open(OUTPUT_FILE, "w", encoding="utf-8") as f:
        # Write HTML Header and CSS
        f.write("""<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<title>Mecanum Rover - Complete Hardware BOM, Schematics & Parts Reference Guide</title>
<style>
  @import url('https://fonts.googleapis.com/css2?family=Inter:wght@300;400;500;600;700;800&family=JetBrains+Mono:wght@400;500;600&display=swap');

  @page {
    size: A4 portrait;
    margin: 8mm 9mm 10mm 9mm;
    @bottom-right {
      content: "Page " counter(page) " of " counter(pages);
      font-family: 'Inter', sans-serif;
      font-size: 7.2pt;
      color: #64748b;
    }
    @bottom-left {
      content: "Mecanum Rover Hardware BOM, Parts & Schematics Guide | Autonomous Mobile Platform";
      font-family: 'Inter', sans-serif;
      font-size: 7.2pt;
      color: #64748b;
    }
  }

  * {
    box-sizing: border-box;
    margin: 0;
    padding: 0;
  }

  body {
    font-family: 'Inter', -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
    color: #1e293b;
    background: #ffffff;
    font-size: 8.3pt;
    line-height: 1.32;
  }

  .page-break {
    page-break-before: always;
    break-before: page;
  }

  .avoid-break {
    page-break-inside: avoid;
    break-inside: avoid;
  }

  h1, h2, h3, h4 {
    font-weight: 700;
    color: #0f172a;
  }

  h1 {
    font-size: 19pt;
    line-height: 1.18;
    margin-bottom: 2px;
    letter-spacing: -0.5px;
  }

  h2 {
    font-size: 12.5pt;
    border-bottom: 2px solid #0284c7;
    padding-bottom: 2px;
    margin-top: 4px;
    margin-bottom: 5px;
    color: #0369a1;
    display: flex;
    align-items: center;
    gap: 6px;
  }

  h3 {
    font-size: 9.6pt;
    color: #1e293b;
    margin-top: 5px;
    margin-bottom: 2px;
  }

  p {
    margin-bottom: 3px;
    color: #334155;
  }

  code, pre {
    font-family: 'JetBrains Mono', Consolas, monospace;
  }

  code {
    background: #f1f5f9;
    padding: 1px 3px;
    border-radius: 3px;
    font-size: 7.4pt;
    color: #0f766e;
    font-weight: 500;
  }

  pre {
    background: #0f172a;
    color: #e2e8f0;
    padding: 4px 7px;
    border-radius: 4px;
    font-size: 6.6pt;
    line-height: 1.22;
    overflow-x: hidden;
    margin: 2px 0;
  }

  .cover-banner {
    background: linear-gradient(135deg, #0f172a 0%, #1e293b 50%, #0369a1 100%);
    color: #ffffff;
    padding: 12px 14px;
    border-radius: 6px;
    margin-bottom: 6px;
    box-shadow: 0 4px 10px rgba(0,0,0,0.08);
  }

  .cover-banner h1 {
    color: #ffffff;
  }

  .cover-banner .subtitle {
    font-size: 9.2pt;
    color: #38bdf8;
    font-weight: 500;
    margin-top: 2px;
  }

  .meta-grid {
    display: grid;
    grid-template-columns: repeat(4, 1fr);
    gap: 6px;
    margin-top: 6px;
    background: rgba(255, 255, 255, 0.08);
    padding: 5px 8px;
    border-radius: 5px;
    border: 1px solid rgba(255, 255, 255, 0.15);
  }

  .meta-item {
    font-size: 6.8pt;
  }

  .meta-label {
    color: #94a3b8;
    text-transform: uppercase;
    font-size: 5.8pt;
    letter-spacing: 0.5px;
    font-weight: 600;
  }

  .meta-value {
    color: #f8fafc;
    font-weight: 600;
    margin-top: 1px;
  }

  table {
    width: 100%;
    border-collapse: collapse;
    margin: 2px 0 4px 0;
    font-size: 7pt;
    line-height: 1.2;
  }

  th, td {
    padding: 2px 3.5px;
    border: 1px solid #cbd5e1;
    text-align: left;
    vertical-align: middle;
  }

  th {
    background: #f1f5f9;
    color: #0f172a;
    font-weight: 600;
  }

  tr:nth-child(even) {
    background: #f8fafc;
  }

  .badge {
    display: inline-block;
    padding: 1px 4px;
    border-radius: 3px;
    font-size: 6.2pt;
    font-weight: 600;
    text-transform: uppercase;
    letter-spacing: 0.3px;
  }

  .badge-primary { background: #e0f2fe; color: #0369a1; border: 1px solid #bae6fd; }
  .badge-success { background: #dcfce7; color: #15803d; border: 1px solid #bbf7d0; }
  .badge-warning { background: #fef3c7; color: #b45309; border: 1px solid #fde68a; }
  .badge-danger  { background: #fee2e2; color: #b91c1c; border: 1px solid #fecaca; }
  .badge-purple  { background: #f3e8ff; color: #7e22ce; border: 1px solid #e9d5ff; }

  .part-card {
    border: 1px solid #cbd5e1;
    border-radius: 5px;
    padding: 5px 7px;
    margin-bottom: 5px;
    background: #ffffff;
    box-shadow: 0 1px 2px rgba(0,0,0,0.03);
    page-break-inside: avoid;
    break-inside: avoid;
  }

  .part-header {
    display: flex;
    justify-content: space-between;
    align-items: flex-start;
    border-bottom: 1px solid #f1f5f9;
    padding-bottom: 2px;
    margin-bottom: 3px;
  }

  .part-title {
    font-size: 8.8pt;
    font-weight: 700;
    color: #0f172a;
  }

  .part-subtitle {
    font-size: 6.8pt;
    color: #64748b;
    margin-top: 1px;
  }

  .part-grid {
    display: grid;
    grid-template-columns: 85px 1fr;
    gap: 7px;
    align-items: center;
  }

  .part-image-box {
    text-align: center;
    background: #f8fafc;
    border: 1px solid #e2e8f0;
    border-radius: 4px;
    padding: 3px;
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    min-height: 75px;
  }

  .part-image-box img {
    max-width: 78px;
    max-height: 70px;
    object-fit: contain;
    border-radius: 2px;
  }

  .part-image-caption {
    font-size: 5.8pt;
    color: #64748b;
    margin-top: 1px;
    font-weight: 500;
  }

  .part-details {
    display: flex;
    flex-direction: column;
    gap: 2px;
  }

  .spec-grid {
    display: grid;
    grid-template-columns: repeat(3, 1fr);
    gap: 2.5px;
    background: #f8fafc;
    padding: 2.5px 5px;
    border-radius: 3px;
    border: 1px solid #e2e8f0;
    margin: 1px 0;
  }

  .spec-item {
    font-size: 6.6pt;
  }

  .spec-k {
    color: #64748b;
    font-size: 5.8pt;
    text-transform: uppercase;
    font-weight: 600;
  }

  .spec-v {
    color: #0f172a;
    font-weight: 600;
  }

  .part-notes {
    font-size: 6.9pt;
    color: #334155;
    line-height: 1.25;
  }

  .callout {
    background: #eff6ff;
    border-left: 3px solid #0284c7;
    padding: 3px 6px;
    border-radius: 0 4px 4px 0;
    font-size: 6.9pt;
    color: #1e3a8a;
    margin: 3px 0;
  }

  .callout-warning {
    background: #fffbeb;
    border-left: 3px solid #d97706;
    color: #78350f;
  }

  .schematic-container {
    background: #0b1120;
    border: 1px solid #1e293b;
    border-radius: 6px;
    padding: 6px;
    margin: 4px 0;
    page-break-inside: avoid;
    break-inside: avoid;
    box-shadow: 0 4px 8px rgba(0,0,0,0.12);
  }

  .schematic-header {
    color: #38bdf8;
    font-size: 8.6pt;
    font-weight: 700;
    margin-bottom: 3px;
    display: flex;
    justify-content: space-between;
    align-items: center;
    border-bottom: 1px solid #1e293b;
    padding-bottom: 2px;
  }

  .schematic-caption {
    color: #94a3b8;
    font-size: 6.6pt;
    margin-top: 3px;
    line-height: 1.24;
  }
</style>
</head>
<body>
""")

        # PAGE 1: COVER & SYSTEM ELECTRICAL ARCHITECTURE
        f.write("""
<!-- ========================================================================= -->
<!-- PAGE 1: COVER & EXECUTIVE SUMMARY -->
<!-- ========================================================================= -->
<div class="cover-banner">
  <div style="display:flex; justify-content:space-between; align-items:center;">
    <div>
      <span class="badge badge-warning" style="background:#fef3c7; color:#92400e; margin-bottom:4px;">AUTONOMOUS ROBOTICS HARDWARE ENGINEERING • REFERENCE ARCHITECTURE</span>
      <h1>4-Wheel Mecanum Rover</h1>
      <div class="subtitle">Complete Hardware Bill of Materials (BOM), Exact Component Profiles & Electrical Schematics</div>
    </div>
    <div style="text-align:right;">
      <span class="badge badge-success" style="font-size:7.5pt; padding:3px 8px;">VEHICLE ONBOARD SPECIFICATION</span>
      <div style="font-size:6.5pt; color:#cbd5e1; margin-top:3px;">Controller Excluded • Onboard Rover Only</div>
    </div>
  </div>
  <div class="meta-grid">
    <div class="meta-item"><div class="meta-label">Kinematics</div><div class="meta-value">4WD Holonomic Mecanum</div></div>
    <div class="meta-item"><div class="meta-label">Core Coprocessor</div><div class="meta-value">RP2040 DIP-40 / RP2040-Zero</div></div>
    <div class="meta-item"><div class="meta-label">Wireless & Visual</div><div class="meta-value">ESP32-C3 + 74AHCT125 + 40-LED</div></div>
    <div class="meta-item"><div class="meta-label">Motor Drivers</div><div class="meta-value">Dual TI DRV8834 / DRV8833</div></div>
    <div class="meta-item"><div class="meta-label">Companion SBC</div><div class="meta-value">Raspberry Pi 3B+ (ROS 2 Humble)</div></div>
    <div class="meta-item"><div class="meta-label">Camera & Vision</div><div class="meta-value">Arducam IMX519 16MP PDAF</div></div>
    <div class="meta-item"><div class="meta-label">Distance Suite</div><div class="meta-value">5x ToF + 2x US + 24GHz Radar</div></div>
    <div class="meta-item"><div class="meta-label">Audio Pipeline</div><div class="meta-value">Full-Duplex I2S + 3-Mic Mast</div></div>
  </div>
</div>

<h3>System Electrical Architecture & Dual-Bus Power Topology</h3>
<p>
  The platform completely decouples hard real-time motor actuation and high-speed sensor gating from high-level vision and autonomous reasoning. The <strong>Raspberry Pi Pico (RP2040 DIP-40)</strong> serves as the primary hard real-time motor and multi-sensor coprocessor running a dual-core 50Hz control loop with 20kHz silent PWM kinematics, dynamic jerk stiction compensation, and hardware emergency crash stops (with the <strong>Waveshare RP2040-Zero</strong> supported for compact builds). A dedicated <strong>ESP32-C3 SuperMini</strong> bridges low-latency 2.4GHz wireless telemetry (ESP-NOW) and commands a 40-LED WS2812 status ring via a <strong>74AHCT125</strong> level shifter. The <strong>Raspberry Pi 3B+</strong> companion SBC runs Linux, ROS 2 Humble Nav2, CSI camera streaming, and Xiaozhi full-duplex I2S voice autonomy.
</p>

<!-- DUAL BUCK TOPOLOGY BLOCK DIAGRAM (VECTOR SVG) -->
<div class="schematic-container">
  <div class="schematic-header">
    <span>MASTER VEHICLE POWER DISTRIBUTION & DUAL-BUS ISOLATION TOPOLOGY</span>
    <span class="badge badge-success">GALVANIC LOGIC ISOLATION</span>
  </div>
  <svg viewBox="0 0 880 430" width="100%" height="260" style="background:#090d16; border-radius:4px; font-family:'JetBrains Mono',monospace;">
    <rect width="880" height="430" fill="#090d16" />

    <!-- BATTERY BLOCK -->
    <rect x="25" y="160" width="130" height="110" rx="6" fill="#1e293b" stroke="#f59e0b" stroke-width="2"/>
    <text x="90" y="195" fill="#facc15" font-size="11" font-weight="bold" text-anchor="middle">2S / 3S LiPo</text>
    <text x="90" y="215" fill="#cbd5e1" font-size="8" text-anchor="middle">7.4V – 11.1V DC</text>
    <text x="90" y="235" fill="#94a3b8" font-size="7.5" text-anchor="middle">2200mAh 35C</text>
    <text x="90" y="255" fill="#f87171" font-size="7.5" text-anchor="middle">XT60 Connector</text>

    <!-- MAIN DC FEED BUS -->
    <path d="M 155 215 L 220 215" stroke="#f59e0b" stroke-width="3" fill="none"/>
    <circle cx="220" cy="215" r="4" fill="#f59e0b"/>
    <path d="M 220 215 L 220 85 L 260 85" stroke="#38bdf8" stroke-width="2.5" fill="none"/>
    <path d="M 220 215 L 220 345 L 260 345" stroke="#f87171" stroke-width="2.5" fill="none"/>

    <!-- BUCK 1: CLEAN LOGIC -->
    <rect x="260" y="45" width="150" height="80" rx="6" fill="#0f2b48" stroke="#38bdf8" stroke-width="1.8"/>
    <text x="335" y="72" fill="#38bdf8" font-size="10" font-weight="bold" text-anchor="middle">LM2596 BUCK #1</text>
    <text x="335" y="90" fill="#f8fafc" font-size="8.5" font-weight="bold" text-anchor="middle">5.0V / 3.0A CLEAN</text>
    <text x="335" y="108" fill="#94a3b8" font-size="7" text-anchor="middle">Digital Logic & Clock Rail</text>

    <!-- BUCK 2: DIRTY MOTOR -->
    <rect x="260" y="305" width="150" height="80" rx="6" fill="#3b1219" stroke="#f87171" stroke-width="1.8"/>
    <text x="335" y="332" fill="#f87171" font-size="10" font-weight="bold" text-anchor="middle">LM2596 BUCK #2</text>
    <text x="335" y="350" fill="#f8fafc" font-size="8.5" font-weight="bold" text-anchor="middle">5.0V / 5.0A MOTOR</text>
    <text x="335" y="368" fill="#94a3b8" font-size="7" text-anchor="middle">Inductive Surge Isolation</text>

    <!-- CLEAN BUS WIRING -->
    <path d="M 410 85 L 460 85 L 460 145" stroke="#38bdf8" stroke-width="2" fill="none"/>
    <path d="M 410 85 L 630 85 L 630 200" stroke="#38bdf8" stroke-width="2" fill="none"/>
    <path d="M 410 85 L 480 85 L 480 20" stroke="#38bdf8" stroke-width="2" fill="none"/>

    <!-- MAIN COPROCESSOR: RP2040 DIP-40 / ZERO -->
    <rect x="375" y="145" width="170" height="135" rx="6" fill="#182234" stroke="#10b981" stroke-width="2"/>
    <text x="460" y="170" fill="#34d399" font-size="10.5" font-weight="bold" text-anchor="middle">RP2040 (Pico / Zero)</text>
    <text x="460" y="186" fill="#94a3b8" font-size="7.5" text-anchor="middle">Dual M0+ @ 133MHz Core</text>
    <text x="390" y="208" fill="#cbd5e1" font-size="7.2">• 20kHz Silent PWM Kinematics</text>
    <text x="390" y="224" fill="#cbd5e1" font-size="7.2">• I2C1 400kHz Sensor Suite</text>
    <text x="390" y="240" fill="#cbd5e1" font-size="7.2">• Dynamic Jerk Stiction Kick</text>
    <text x="390" y="256" fill="#cbd5e1" font-size="7.2">• Option B 3-Mic PIO I2S</text>
    <text x="390" y="270" fill="#facc15" font-size="7.2">• GP27 Radar Instant E-Stop</text>

    <!-- WIRELESS BRIDGE: ESP32-C3 SUPERMINI -->
    <rect x="235" y="165" width="115" height="95" rx="6" fill="#2e1065" stroke="#a855f7" stroke-width="1.8"/>
    <text x="292" y="190" fill="#c084fc" font-size="9" font-weight="bold" text-anchor="middle">ESP32-C3</text>
    <text x="292" y="205" fill="#94a3b8" font-size="7" text-anchor="middle">SuperMini Bridge</text>
    <text x="292" y="222" fill="#cbd5e1" font-size="6.8" text-anchor="middle">ESP-NOW 2.4GHz</text>
    <text x="292" y="236" fill="#cbd5e1" font-size="6.8" text-anchor="middle">74AHCT125 Shifter</text>
    <text x="292" y="250" fill="#facc15" font-size="6.8" text-anchor="middle">40-LED WS2812 Ring</text>

    <!-- UART0 INTERCONNECT -->
    <path d="M 350 215 L 375 215" stroke="#a855f7" stroke-width="2" stroke-dasharray="3,2" fill="none"/>
    <text x="362" y="210" fill="#c084fc" font-size="6" text-anchor="middle">UART0 921k</text>

    <!-- MOTOR DRIVERS BLOCK: DUAL DRV8834 / DRV8833 -->
    <rect x="630" y="280" width="220" height="135" rx="6" fill="#1e1e24" stroke="#f87171" stroke-width="1.8"/>
    <text x="740" y="304" fill="#f87171" font-size="10" font-weight="bold" text-anchor="middle">Dual DRV8834 / DRV8833</text>
    <text x="740" y="320" fill="#94a3b8" font-size="7.5" text-anchor="middle">Low-Voltage Dual H-Bridges (Config=LOW)</text>
    <path d="M 410 345 L 630 345" stroke="#f87171" stroke-width="2.5" fill="none"/>
    <text x="520" y="340" fill="#f87171" font-size="7">5V / 5A MOTOR POWER</text>
    <text x="640" y="342" fill="#cbd5e1" font-size="7">• Driver 1: Front-Left & Rear-Left TT Motors</text>
    <text x="640" y="358" fill="#cbd5e1" font-size="7">• Driver 2: Front-Right & Rear-Right TT Motors</text>
    <text x="640" y="374" fill="#cbd5e1" font-size="7">• 20kHz PWM Silent Gate Drive (GP8..GP15)</text>
    <text x="640" y="390" fill="#34d399" font-size="7">• Low-Side Current Limiting Protection</text>
    <text x="640" y="405" fill="#facc15" font-size="7">• 4x Mecanum Wheels (60mm, 45° Rollers)</text>

    <!-- COMPANION SBC: RASPBERRY PI 3B+ -->
    <rect x="630" y="20" width="220" height="90" rx="6" fill="#1e1e24" stroke="#0284c7" stroke-width="1.5"/>
    <text x="740" y="42" fill="#38bdf8" font-size="9.5" font-weight="bold" text-anchor="middle">Raspberry Pi 3B+ (Companion SBC)</text>
    <text x="740" y="58" fill="#cbd5e1" font-size="7.2" text-anchor="middle">Arducam IMX519 16MP Camera (CSI Port)</text>
    <text x="740" y="72" fill="#cbd5e1" font-size="7.2" text-anchor="middle">Full-Duplex I2S: 2x INMP441 Mics (Capture)</text>
    <text x="740" y="86" fill="#cbd5e1" font-size="7.2" text-anchor="middle">MAX98357A 3.2W DAC/Amp + 3W Cavity Speaker</text>

    <!-- SENSORS BLOCK -->
    <rect x="630" y="130" width="220" height="130" rx="6" fill="#1e1e24" stroke="#10b981" stroke-width="1.5"/>
    <text x="740" y="152" fill="#34d399" font-size="9.5" font-weight="bold" text-anchor="middle">Distance & Navigation Suite</text>
    <text x="640" y="172" fill="#cbd5e1" font-size="7">• 5x VL53L0X ToF (Addr: 0x31..0x35 via XSHUT)</text>
    <text x="640" y="188" fill="#cbd5e1" font-size="7">• 2x HC-SR04 Ultrasonic (Lateral 1k/2k Dividers)</text>
    <text x="640" y="204" fill="#cbd5e1" font-size="7">• HLK-LD2402 24GHz FMCW Radar (Bumper E-Stop)</text>
    <text x="640" y="220" fill="#cbd5e1" font-size="7">• GY-521 MPU6050 6-DOF IMU (Addr 0x68)</text>
    <text x="640" y="236" fill="#cbd5e1" font-size="7">• MMC5603NJ 3-Axis Electronic Compass (0x30)</text>
    <text x="640" y="250" fill="#facc15" font-size="7">• 2-DOF MG90S Servos (Buck #2 5V Servo Rail)</text>

    <!-- INTERCONNECT ARROWS -->
    <path d="M 545 200 L 630 200" stroke="#10b981" stroke-width="1.8" fill="none"/>
    <text x="585" y="193" fill="#10b981" font-size="6.5" text-anchor="middle">I2C1 + GPIO</text>

    <path d="M 545 240 L 630 320" stroke="#facc15" stroke-width="1.8" fill="none"/>
    <text x="585" y="275" fill="#facc15" font-size="6.5" text-anchor="middle">8x 20kHz PWM</text>

    <path d="M 460 145 L 460 100 L 630 100" stroke="#38bdf8" stroke-width="1.8" stroke-dasharray="3,2" fill="none"/>
    <text x="545" y="93" fill="#38bdf8" font-size="6.5" text-anchor="middle">USB CDC /dev/rover_rp2040</text>

    <!-- GROUND BUS -->
    <rect x="25" y="415" width="830" height="10" rx="3" fill="#334155"/>
    <text x="440" y="423" fill="#f8fafc" font-size="6.5" font-weight="bold" text-anchor="middle">CENTRAL STAR GROUND BUS BAR — UNIFIED 0V REFERENCE (ISOLATED STAR TOPOLOGY ACROSS MOTORS, SENSORS, LOGIC & BATTERY)</text>
  </svg>
  <div class="schematic-caption">
    <strong>Architecture Summary:</strong> Dual galvanic buck converters eliminate electrical noise: Buck #1 (Clean 5V/3A) supplies digital processing, high-speed clocks, and sensor electronics. Buck #2 (Dirty 5V/5A) supplies high-surge inductive motor drivers and MG90S servo gimbals. Ground loops and inductive back-EMF spikes are fully eliminated via central star grounding.
  </div>
</div>
""")

        # PAGE 2: BOM PART A
        f.write("""
<!-- ========================================================================= -->
<!-- PAGE 2: BILL OF MATERIALS (BOM) PART A (ITEMS 1 - 12) -->
<!-- ========================================================================= -->
<div class="page-break"></div>

<h2>1. Master Hardware Bill of Materials (BOM) — Part A</h2>
<p>
  Itemized hardware registry covering chassis structure, wheel kinematics, motor drivers, compute coprocessors, camera vision, and primary laser distance ranging.
</p>

<table>
  <thead>
    <tr>
      <th style="width:25px;">#</th>
      <th style="width:130px;">Component Name</th>
      <th style="width:110px;">Part / Model #</th>
      <th style="width:75px;">Category</th>
      <th style="width:90px;">Interface Bus</th>
      <th style="width:65px;">Operating V</th>
      <th style="width:65px;">Max Current</th>
      <th>Chassis Physical Role & Routing Destination</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td>1</td>
      <td><strong>4WD Double-Deck Chassis Kit</strong></td>
      <td>Alu-Acrylic 200x155</td>
      <td><span class="badge badge-primary">Structural</span></td>
      <td>Mechanical Frame</td>
      <td>N/A</td>
      <td>N/A</td>
      <td>Dual-tier mounting platform; lower deck: motors/battery; upper deck: SBC/MCUs</td>
    </tr>
    <tr>
      <td>2</td>
      <td><strong>60mm Mecanum Wheels (4x)</strong></td>
      <td>60mm 45° Omnidirectional</td>
      <td><span class="badge badge-primary">Kinematics</span></td>
      <td>TT Shaft Coupler</td>
      <td>N/A</td>
      <td>N/A</td>
      <td>2x Left-hand + 2x Right-hand 45° rollers forming top-down X-pattern for holonomic drive</td>
    </tr>
    <tr>
      <td>3</td>
      <td><strong>TT DC Gear Motors (4x)</strong></td>
      <td>1:48 Dual Shaft DC Motor</td>
      <td><span class="badge badge-warning">Actuators</span></td>
      <td>Dual H-Bridge</td>
      <td>3.0V – 6.0V</td>
      <td>800mA / motor</td>
      <td>Direct wheel drive; inner rear shaft couples to LM393 slotted optical speed encoder disc</td>
    </tr>
    <tr>
      <td>4</td>
      <td><strong>2-DOF Pan-Tilt Gimbal Kit</strong></td>
      <td>2x TowerPro MG90S Metal</td>
      <td><span class="badge badge-warning">Actuators</span></td>
      <td>50Hz PWM (GP4, GP5)</td>
      <td>4.8V – 6.0V</td>
      <td>500mA / servo</td>
      <td>Front optical tracking head; co-axially aligns Arducam IMX519 camera with 5th ToF laser</td>
    </tr>
    <tr>
      <td>5</td>
      <td><strong>TI DRV8834 Low-V Dual Driver</strong></td>
      <td>Pololu #2134 Carrier</td>
      <td><span class="badge badge-danger">Motor Driver</span></td>
      <td>20kHz PWM (CONFIG=LOW)</td>
      <td>0.9V – 10.8V</td>
      <td>1.5A / channel</td>
      <td>Primary low-voltage dual H-bridge; drives FL/RL or FR/RR motors with 20kHz silent PWM</td>
    </tr>
    <tr>
      <td>6</td>
      <td><strong>TI DRV8833 Dual H-Bridge</strong></td>
      <td>Pololu #2130 Carrier</td>
      <td><span class="badge badge-danger">Motor Driver</span></td>
      <td>20kHz PWM (IN1..IN4)</td>
      <td>2.7V – 10.8V</td>
      <td>1.2A / channel</td>
      <td>Drop-in dual H-bridge alternative; drives 2 TT motors with onboard current-sense limits</td>
    </tr>
    <tr>
      <td>7a</td>
      <td><strong>Raspberry Pi Pico (DIP-40)</strong></td>
      <td>RP2040 DIP-40 Core</td>
      <td><span class="badge badge-success">Motion Core</span></td>
      <td>GPIO / I2C1 / PIO / USB</td>
      <td>3.3V (5V VSYS)</td>
      <td>100mA</td>
      <td>Primary real-time vehicle controller; 40-pin layout routes all 5x ToF, 2x US, PWM, & dual PIO</td>
    </tr>
    <tr>
      <td>7b</td>
      <td><strong>Waveshare RP2040-Zero</strong></td>
      <td>RP2040 Miniature Module</td>
      <td><span class="badge badge-success">Motion Core</span></td>
      <td>Castellated Edge</td>
      <td>3.3V (5V VSYS)</td>
      <td>95mA</td>
      <td>Ultra-compact alternate coprocessor; routes GP0-GP15 and GP26-GP29 in small builds</td>
    </tr>
    <tr>
      <td>8</td>
      <td><strong>ESP32-C3 SuperMini Bridge</strong></td>
      <td>ESP32-C3FH4 RISC-V</td>
      <td><span class="badge badge-purple">Wireless Bridge</span></td>
      <td>UART0 (921,600 baud)</td>
      <td>3.3V (5V IN)</td>
      <td>280mA Peak</td>
      <td>Receives S3 Air Remote ESP-NOW packets (40Hz) and drives WS2812 12-state visual ring</td>
    </tr>
    <tr>
      <td>9</td>
      <td><strong>Raspberry Pi 3 Model B+</strong></td>
      <td>BCM2837B0 Quad Cortex-A53</td>
      <td><span class="badge badge-success">Companion SBC</span></td>
      <td>USB CDC / CSI / I2S</td>
      <td>5.0V (Clean BEC)</td>
      <td>2.5A Peak</td>
      <td>Runs ROS 2 Humble Nav2, Arducam video feed over port 8081, & Xiaozhi voice client</td>
    </tr>
    <tr>
      <td>10</td>
      <td><strong>Arducam IMX519 16MP Camera</strong></td>
      <td>Sony IMX519 PDAF Module</td>
      <td><span class="badge badge-primary">Vision</span></td>
      <td>15-Pin MIPI CSI-2</td>
      <td>3.3V</td>
      <td>250mA</td>
      <td>Front optical center (x=+11cm); motorized VCM autofocus, 4656x3496, f/1.75 aperture</td>
    </tr>
    <tr>
      <td>11</td>
      <td><strong>VL53L0X Laser ToF Sensors (5x)</strong></td>
      <td>ST VL53L0X Time-of-Flight</td>
      <td><span class="badge badge-primary">Distance Suite</span></td>
      <td>I2C1 (Shared Bus)</td>
      <td>2.8V – 3.3V</td>
      <td>19mA / sensor</td>
      <td>Addresses 0x31..0x35 via sequential XSHUT boot: FL (+45°), FR (-45°), RL (+135°), RR (-135°), PT (Gimbal)</td>
    </tr>
    <tr>
      <td>12</td>
      <td><strong>HC-SR04 Ultrasonic Sensors (2x)</strong></td>
      <td>Dual Transducer Sonar</td>
      <td><span class="badge badge-primary">Distance Suite</span></td>
      <td>Trigger + Echo (Divider)</td>
      <td>5.0V</td>
      <td>15mA / sensor</td>
      <td>Chassis lateral center (y=±51.5mm); 1kΩ/2kΩ resistor divider scales 5V Echo to 3.3V safe GP20/GP22</td>
    </tr>
  </tbody>
</table>

<h3>Kinematics & Wheel Matrix Architecture</h3>
<div class="callout">
  The rover chassis is configured with a longitudinal wheelbase of $L_x = 170\text{ mm}$ and a lateral track width of $L_y = 138\text{ mm}$. The 4 Mecanum wheels have an effective rolling radius of $R = 30.0\text{ mm}$ with 9 rubber-coated $45^\circ$ rollers per wheel. Linear velocity commands $(v_x, v_y)$ and rotational rate $\omega_z$ map directly to individual wheel angular velocities:
</div>
<pre>
[ ω_FL ]   1   [  1   -1   -(Lx + Ly) ] [ vx ]        Where:
[ ω_FR ] = ─ * [  1    1    (Lx + Ly) ] [ vy ]        R = 0.030 m, Lx = 0.085 m, Ly = 0.069 m
[ ω_RL ]   R   [  1    1   -(Lx + Ly) ] [ ωz ]        (Lx + Ly) = 0.154 m
[ ω_RR ]       [  1   -1    (Lx + Ly) ]               20kHz silent PWM eliminates audible coil whine
</pre>
""")

        # PAGE 3: BOM PART B
        f.write("""
<!-- ========================================================================= -->
<!-- PAGE 3: BILL OF MATERIALS (BOM) PART B (ITEMS 13 - 25) -->
<!-- ========================================================================= -->
<div class="page-break"></div>

<h2>1. Master Hardware Bill of Materials (BOM) — Part B</h2>
<p>
  Itemized hardware registry covering orientation sensors, acoustic array, voice output, telemetry visual ring, level shifting, power regulation, and circuit protections.
</p>

<table>
  <thead>
    <tr>
      <th style="width:25px;">#</th>
      <th style="width:130px;">Component Name</th>
      <th style="width:110px;">Part / Model #</th>
      <th style="width:75px;">Category</th>
      <th style="width:90px;">Interface Bus</th>
      <th style="width:65px;">Operating V</th>
      <th style="width:65px;">Max Current</th>
      <th>Chassis Physical Role & Routing Destination</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td>13</td>
      <td><strong>HLK-LD2402 24GHz FMCW Radar</strong></td>
      <td>Hi-Link LD2402 mmWave</td>
      <td><span class="badge badge-primary">Distance Suite</span></td>
      <td>Digital OUT -> GP27</td>
      <td>3.3V – 5.0V</td>
      <td>80mA</td>
      <td>Front bumper millimeter-wave presence detector; active HIGH OUT triggers instant hardware motor brake</td>
    </tr>
    <tr>
      <td>14</td>
      <td><strong>InvenSense MPU6050 6-DOF IMU</strong></td>
      <td>GY-521 3-Axis Accel/Gyro</td>
      <td><span class="badge badge-primary">Motion Sensor</span></td>
      <td>I2C1 (0x68 AD0=GND)</td>
      <td>3.3V</td>
      <td>3.8mA</td>
      <td>Chassis geometric center; provides high-rate angular rates for jerk-gated dead reckoning</td>
    </tr>
    <tr>
      <td>15</td>
      <td><strong>MMC5603NJ / QMC5883L Compass</strong></td>
      <td>3-Axis AMR Magnetometer</td>
      <td><span class="badge badge-primary">Compass</span></td>
      <td>I2C1 (0x30 / 0x0D)</td>
      <td>3.3V</td>
      <td>0.4mA</td>
      <td>Hardwired at 0x30; provides absolute heading lock; calibrated with ellipsoid soft/hard-iron fit</td>
    </tr>
    <tr>
      <td>16</td>
      <td><strong>Option B 3-Mic Acoustic Mast</strong></td>
      <td>3x INMP441 MEMS I2S</td>
      <td><span class="badge badge-purple">Audio Array</span></td>
      <td>RP2040 Dual PIO I2S</td>
      <td>3.3V</td>
      <td>4.2mA (Array)</td>
      <td>5.5cm baseline equilateral triangle elevated 18cm on silicone bobbins; GCC-PHAT TDOA angle detection</td>
    </tr>
    <tr>
      <td>17</td>
      <td><strong>MAX98357A I2S 3.2W DAC / Amp</strong></td>
      <td>Class-D Mono Amplifier</td>
      <td><span class="badge badge-purple">Audio Output</span></td>
      <td>Pi 3B+ I2S (GPIO 18,19,21)</td>
      <td>5.0V (Clean Bus)</td>
      <td>650mA Peak</td>
      <td>Accepts digital PCM from Pi 3B+ for Xiaozhi voice assistant; 92% efficiency filterless output</td>
    </tr>
    <tr>
      <td>18</td>
      <td><strong>3W Micro Cavity Speaker</strong></td>
      <td>31mm Enclosed 4Ω 3W</td>
      <td><span class="badge badge-purple">Audio Output</span></td>
      <td>Direct Differential Out</td>
      <td>Up to 5V Peak</td>
      <td>3.0W Audio</td>
      <td>Acoustically tuned sealed speaker chamber; delivers high vocal intelligibility on the chassis top deck</td>
    </tr>
    <tr>
      <td>19</td>
      <td><strong>40-LED WS2812B RGB Ring / Strip</strong></td>
      <td>5050 SMD Addressable RGB</td>
      <td><span class="badge badge-warning">Visual Ring</span></td>
      <td>ESP32-C3 GPIO 5 (Buffered)</td>
      <td>5.0V (Clean Bus)</td>
      <td>1.2A All-White</td>
      <td>Chassis perimeter visualizer; displays 12-state vehicle status machine (autonomy, faults, battery)</td>
    </tr>
    <tr>
      <td>20</td>
      <td><strong>74AHCT125 Quad Level-Shifter</strong></td>
      <td>Adafruit #1787 DIP-14 IC</td>
      <td><span class="badge badge-success">Level Shifter</span></td>
      <td>High-Speed CMOS Buffer</td>
      <td>5.0V VCC</td>
      <td>10mA (Static)</td>
      <td>Translates ESP32-C3 3.3V GPIO 5 output to clean 5.0V TTL for WS2812 DIN; eliminates LED signal jitter</td>
    </tr>
    <tr>
      <td>21</td>
      <td><strong>LM393 Speed Encoders (2x)</strong></td>
      <td>Dual Slotted IR Optical</td>
      <td><span class="badge badge-primary">Odometry</span></td>
      <td>Digital Pulse Interrupt</td>
      <td>3.3V – 5.0V</td>
      <td>15mA / sensor</td>
      <td>Mounted to inner rear shaft of left/right TT gearboxes with 20-slot discs for closed-loop velocity PID</td>
    </tr>
    <tr>
      <td>22</td>
      <td><strong>LM2596 DC-DC Buck Regulators (2x)</strong></td>
      <td>Step-Down Switcher (Clean/Dirty)</td>
      <td><span class="badge badge-danger">Power Bus</span></td>
      <td>Galvanic Star Isolation</td>
      <td>7.4V -> 5.0V</td>
      <td>3.0A / 5.0A</td>
      <td>Buck #1 (Clean 5V/3A) for Pi, MCUs, sensors; Buck #2 (Dirty 5V/5A) for motor drivers and servos</td>
    </tr>
    <tr>
      <td>23</td>
      <td><strong>2S / 3S LiPo Battery Pack</strong></td>
      <td>7.4V / 11.1V 2200mAh 35C</td>
      <td><span class="badge badge-danger">Power Source</span></td>
      <td>XT60 High-Current Plug</td>
      <td>7.4V – 11.1V</td>
      <td>77A Burst</td>
      <td>Chassis belly mounted for ultra-low center of gravity; provides clean current reserve for heavy motor torque</td>
    </tr>
    <tr>
      <td>24</td>
      <td><strong>Precision Voltage Dividers</strong></td>
      <td>200k/100k & 1k/2k Resistors</td>
      <td><span class="badge badge-primary">Signal Conditioning</span></td>
      <td>Analog ADC & GPIO Logic</td>
      <td>Up to 12.6V</td>
      <td>< 0.1mA</td>
      <td>200k/100k scales battery to RP2040 ADC0 (GP26, Vadc*3); 1k/2k drops 5V ultrasonic echo pulses to 3.3V</td>
    </tr>
    <tr>
      <td>25</td>
      <td><strong>Central Star Ground Bus Bar</strong></td>
      <td>Heavy Copper Ground Rail</td>
      <td><span class="badge badge-primary">Ground Topology</span></td>
      <td>0V Star Reference</td>
      <td>0.0V Ref</td>
      <td>All Return Curr</td>
      <td>Ties all GND nets (Pi, Pico, C3, Drivers, Sensors, Battery) to a single point; eliminates ground loops</td>
    </tr>
  </tbody>
</table>

<h3>Power Rail & Current Budget Allocation</h3>
<table>
  <thead>
    <tr>
      <th>Power Rail</th>
      <th>Source Regulator</th>
      <th>Connected Devices & Loads</th>
      <th>Nominal Draw</th>
      <th>Peak Draw</th>
      <th>Thermal / Electrical Headroom</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><strong>Clean 5.0V Rail</strong></td>
      <td>LM2596 Buck #1 (3.0A)</td>
      <td>Raspberry Pi 3B+, RP2040 Core, ESP32-C3, 74AHCT125, MAX98357A, WS2812 Ring</td>
      <td>1.45 A</td>
      <td>2.45 A</td>
      <td>22.4% Safe Operating Headroom</td>
    </tr>
    <tr>
      <td><strong>Dirty 5.0V Rail</strong></td>
      <td>LM2596 Buck #2 (5.0A)</td>
      <td>2x TI DRV8834 / DRV8833 VM, 4x TT DC Motors, 2x MG90S Gimbal Servos</td>
      <td>1.20 A</td>
      <td>3.80 A (Stall)</td>
      <td>31.6% Inductive Surge Margin</td>
    </tr>
    <tr>
      <td><strong>Clean 3.3V Rail</strong></td>
      <td>RP2040 Internal LDO</td>
      <td>5x VL53L0X ToFs, MPU-6050 IMU, MMC5603 Compass, 3x INMP441 Mic Mast</td>
      <td>125 mA</td>
      <td>190 mA</td>
      <td>36.7% LDO Thermal Margin</td>
    </tr>
    <tr>
      <td><strong>Raw Battery (7.4V - 11.1V)</strong></td>
      <td>2S / 3S LiPo 2200mAh</td>
      <td>Direct input to dual LM2596 Buck Regulators via XT60 connector</td>
      <td>2.10 A</td>
      <td>4.50 A Peak</td>
      <td>17.1x Cell Discharge Margin</td>
    </tr>
  </tbody>
</table>
""")

        # PAGE 4: CHASSIS & ACTUATION PROFILES
        f.write("""
<!-- ========================================================================= -->
<!-- PAGE 4: COMPONENT PROFILES - CHASSIS & ACTUATION -->
<!-- ========================================================================= -->
<div class="page-break"></div>

<h2>2. Chassis, Mechanics & Drive Train Profiles</h2>

<!-- PART 1: CHASSIS -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">4WD Double-Deck Mecanum Robot Chassis Kit</div>
      <div class="part-subtitle">Dual Aluminum/Acrylic Mounting Plates • 200mm × 155mm × 60mm Form Factor</div>
    </div>
    <span class="badge badge-primary">Structural Base</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_MECANUM_CHASSIS__" alt="Mecanum Chassis">
      <div class="part-image-caption">4WD Double-Deck Frame</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Dimensions</div><div class="spec-v">200 × 155 × 60 mm</div></div>
        <div class="spec-item"><div class="spec-k">Wheelbase (Lx)</div><div class="spec-v">170 mm (0.170 m)</div></div>
        <div class="spec-item"><div class="spec-k">Track Width (Ly)</div><div class="spec-v">138 mm (0.138 m)</div></div>
        <div class="spec-item"><div class="spec-k">Deck Clearance</div><div class="spec-v">32 mm Inter-Deck</div></div>
        <div class="spec-item"><div class="spec-k">Chassis Mass</div><div class="spec-v">485 g (Bare Frame)</div></div>
        <div class="spec-item"><div class="spec-k">Payload Capacity</div><div class="spec-v">2.5 kg Maximum</div></div>
      </div>
      <div class="part-notes">
        The chassis provides a rigid dual-deck mounting floor. The lower deck houses the 4 TT gear motors, battery pack, and dual LM2596 buck regulators to keep the center of gravity low. The upper deck mounts the Raspberry Pi Pico (RP2040), ESP32-C3 SuperMini, Raspberry Pi 3B+, 5x VL53L0X ToF brackets, and the elevated microphone mast.
      </div>
    </div>
  </div>
</div>

<!-- PART 2: WHEELS -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">60mm 45° Omnidirectional Mecanum Wheels (4x Set)</div>
      <div class="part-subtitle">High-Traction Rubber Rollers • 2 Left-Hand (L) + 2 Right-Hand (R) Kinematic Pairs</div>
    </div>
    <span class="badge badge-primary">Kinematics</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_MECANUM_WHEELS__" alt="Mecanum Wheels">
      <div class="part-image-caption">60mm 45° Mecanum Wheel</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Outer Diameter</div><div class="spec-v">60 mm (Radius R = 30mm)</div></div>
        <div class="spec-item"><div class="spec-k">Roller Angle</div><div class="spec-v">45° to Axis of Rotation</div></div>
        <div class="spec-item"><div class="spec-k">Roller Count</div><div class="spec-v">9 Rubberized Rollers</div></div>
        <div class="spec-item"><div class="spec-k">Hub Coupling</div><div class="spec-v">Standard TT Motor Flat Shaft</div></div>
        <div class="spec-item"><div class="spec-k">Roller Material</div><div class="spec-v">High-Friction TPU Rubber</div></div>
        <div class="spec-item"><div class="spec-k">Wheel Weight</div><div class="spec-v">42 g / wheel</div></div>
      </div>
      <div class="part-notes">
        Wheels must be mounted so the rollers create an "X" pattern when viewed from the top of the chassis. This vector orientation resolves diagonal traction components into pure forward, lateral strafe, and zero-turn rotational maneuvers without wheel steering geometry.
      </div>
    </div>
  </div>
</div>

<!-- PART 3: MOTORS -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">4x TT Dual-Shaft DC Gearbox Motors</div>
      <div class="part-subtitle">1:48 All-Spur Reduction Ratio • Dual Output Drive & Optical Encoder Shaft</div>
    </div>
    <span class="badge badge-warning">Actuators</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_TT_MOTORS__" alt="TT Gear Motors">
      <div class="part-image-caption">1:48 TT DC Gear Motor</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Gear Ratio</div><div class="spec-v">1:48 Reduction Gearbox</div></div>
        <div class="spec-item"><div class="spec-k">Rated Voltage</div><div class="spec-v">3.0V – 6.0V DC</div></div>
        <div class="spec-item"><div class="spec-k">No-Load Speed</div><div class="spec-v">200 RPM @ 6.0V</div></div>
        <div class="spec-item"><div class="spec-k">Stall Torque</div><div class="spec-v">0.8 kg·cm @ 4.5V</div></div>
        <div class="spec-item"><div class="spec-k">No-Load Current</div><div class="spec-v">70 mA @ 3.0V</div></div>
        <div class="spec-item"><div class="spec-k">Stall Current</div><div class="spec-v">800 mA @ 6.0V</div></div>
      </div>
      <div class="part-notes">
        Driven via 20kHz dual PWM from the RP2040. Dual output shafts allow the outer shaft to couple directly to the Mecanum wheel while the inner shaft drives the slotted optical speed encoder disc for closed-loop velocity tracking.
      </div>
    </div>
  </div>
</div>

<!-- PART 4: GIMBAL -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">2-DOF Pan-Tilt Gimbal with TowerPro MG90S Metal-Gear Servos</div>
      <div class="part-subtitle">Co-Axial Optical Tracking Mount for Arducam IMX519 & 5th VL53L0X ToF Laser</div>
    </div>
    <span class="badge badge-warning">Actuators</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_PAN_TILT_GIMBAL__" alt="Pan-Tilt Gimbal">
      <div class="part-image-caption">2-DOF Pan-Tilt Mount</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Pan Rotation</div><div class="spec-v">180° Range (GP4 PWM)</div></div>
        <div class="spec-item"><div class="spec-k">Tilt Range</div><div class="spec-v">-30° to +60° (GP5 PWM)</div></div>
        <div class="spec-item"><div class="spec-k">Gears</div><div class="spec-v">Full Metal Gear Train</div></div>
        <div class="spec-item"><div class="spec-k">Operating V</div><div class="spec-v">4.8V – 6.0V (Buck #2)</div></div>
        <div class="spec-item"><div class="spec-k">Stall Torque</div><div class="spec-v">2.2 kg·cm @ 6.0V</div></div>
        <div class="spec-item"><div class="spec-k">Control Signal</div><div class="spec-v">50Hz PWM (1000–2000µs)</div></div>
      </div>
      <div class="part-notes">
        The gimbal mounts the Arducam IMX519 camera and 5th VL53L0X ToF sensor co-axially. This enables saccadic target scanning, AprilTag visual docking, and active laser depth confirmation along the optical line of sight. Power is strictly sourced from Buck #2 to prevent brownouts on logic rails.
      </div>
    </div>
  </div>
</div>
""")

        # PAGE 5: MOTOR DRIVERS & SCHEMATICS
        f.write("""
<!-- ========================================================================= -->
<!-- PAGE 5: COMPONENT PROFILES - MOTOR DRIVERS & OFFICIAL SCHEMATICS -->
<!-- ========================================================================= -->
<div class="page-break"></div>

<h2>3. Motor Drivers & H-Bridge Profiles</h2>

<!-- PART 5: DRV8834 -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">TI DRV8834 Low-Voltage Dual H-Bridge Motor Driver Carrier</div>
      <div class="part-subtitle">0.9V to 10.8V Wide Range • Dual MOSFET Bridges • Configurable Dual DC Mode (CONFIG=LOW)</div>
    </div>
    <span class="badge badge-danger">Primary Driver</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_DRV8834_DRIVER__" alt="DRV8834 Driver Carrier">
      <div class="part-image-caption">Pololu DRV8834 Carrier</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Motor Supply (VM)</div><div class="spec-v">0.9V – 10.8V DC</div></div>
        <div class="spec-item"><div class="spec-k">Current / Phase</div><div class="spec-v">1.5A Continuous (2.5A Peak)</div></div>
        <div class="spec-item"><div class="spec-k">Logic Voltage</div><div class="spec-v">2.5V – 5.5V (3.3V Native)</div></div>
        <div class="spec-item"><div class="spec-k">Control Mode</div><div class="spec-v">Dual Bidirectional DC (CONFIG=LOW)</div></div>
        <div class="spec-item"><div class="spec-k">Thermal Protection</div><div class="spec-v">Internal Shutdown + UVLO</div></div>
        <div class="spec-item"><div class="spec-k">PWM Frequency</div><div class="spec-v">Up to 250 kHz (20kHz used)</div></div>
      </div>
      <div class="part-notes">
        The DRV8834 excels in low-voltage battery robotics. By tying the <code>CONFIG</code> pin LOW, the carrier switches from stepper mode into a <strong>Dual Bidirectional Brushed DC Motor Driver</strong>. Inputs <code>STEP</code> and <code>DIR</code> become <code>A-IN1</code> and <code>A-IN2</code>, while <code>M0</code> and <code>M1</code> become <code>B-IN1</code> and <code>B-IN2</code>. This allows the RP2040 to drive two motors per carrier board with full forward/reverse 20kHz silent PWM.
      </div>
    </div>
  </div>
</div>

<!-- MINED OFFICIAL POLOLU DRV8834 SCHEMATIC & PINOUT DIAGRAM -->
<div class="part-card avoid-break">
  <div class="part-header">
    <div>
      <div class="part-title">Official Pololu DRV8834 Carrier Circuit Schematic & Pinout Diagram</div>
      <div class="part-subtitle">Mined Pololu Engineering Schematic (0J4350) • Internal Bridges, Current Sense & Jumper Architecture</div>
    </div>
    <span class="badge badge-success">Mined Official Schematic</span>
  </div>
  <div style="display:flex; justify-content:space-around; align-items:center; padding: 4px 0; background: #f8fafc; border-radius: 4px;">
    <div style="text-align:center; width:55%;">
      <img src="__IMG_DRV8834_SCHEMATIC__" alt="Official Pololu DRV8834 Schematic" style="max-height: 175px; max-width: 98%; object-fit: contain;">
      <div style="font-size:5.8pt; color:#64748b; margin-top:1px;">Official Pololu DRV8834 Schematic Diagram</div>
    </div>
    <div style="text-align:center; width:40%;">
      <img src="__IMG_DRV8834_PINOUT__" alt="Pololu DRV8834 Pinout" style="max-height: 165px; max-width: 95%; object-fit: contain;">
      <div style="font-size:5.8pt; color:#64748b; margin-top:1px;">Carrier Dimensions & Pinout</div>
    </div>
  </div>
</div>

<!-- PART 6: DRV8833 -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">TI DRV8833 Dual H-Bridge Motor Driver Carrier (Drop-In Alternate)</div>
      <div class="part-subtitle">2.7V to 10.8V Dual Brushed DC Motor Driver • Reverse Voltage Protection & Current Limiting</div>
    </div>
    <span class="badge badge-danger">Alternate Driver</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_DRV8833_DRIVER__" alt="DRV8833 Driver Carrier">
      <div class="part-image-caption">Pololu DRV8833 Carrier</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Motor Supply (VM)</div><div class="spec-v">2.7V – 10.8V DC</div></div>
        <div class="spec-item"><div class="spec-k">Continuous Current</div><div class="spec-v">1.2A / channel (2A Peak)</div></div>
        <div class="spec-item"><div class="spec-k">Logic Voltage</div><div class="spec-v">2.7V – 5.5V (3.3V Native)</div></div>
        <div class="spec-item"><div class="spec-k">RDS(on) Resistance</div><div class="spec-v">360 mΩ (Ultra-Low Heat)</div></div>
        <div class="spec-item"><div class="spec-k">Inputs per Bridge</div><div class="spec-v">IN1, IN2 (Direct PWM)</div></div>
        <div class="spec-item"><div class="spec-k">Current Limiting</div><div class="spec-v">Onboard Sense Resistors</div></div>
      </div>
      <div class="part-notes">
        Direct drop-in dual H-bridge alternative to DRV8834. Does not require an external logic supply pin (VCC is generated internally from VM). Features low-side current limiting resistors that prevent motor stall brownouts.
      </div>
    </div>
  </div>
</div>

<!-- MINED OFFICIAL POLOLU DRV8833 SCHEMATIC DIAGRAM -->
<div class="part-card avoid-break">
  <div class="part-header">
    <div>
      <div class="part-title">Official Pololu DRV8833 Carrier Circuit Schematic</div>
      <div class="part-subtitle">Internal H-Bridge Architecture, Reverse Protection MOSFET & Current Sense Topology</div>
    </div>
    <span class="badge badge-success">Mined Schematic</span>
  </div>
  <div style="text-align: center; padding: 4px 0; background: #f8fafc; border-radius: 4px;">
    <img src="__IMG_DRV8833_SCHEMATIC__" alt="DRV8833 Official Schematic" style="max-height: 130px; max-width: 95%; object-fit: contain;">
  </div>
</div>
""")

        # PAGE 6: PROCESSING UNITS & MICROCONTROLLERS
        f.write("""
<!-- ========================================================================= -->
<!-- PAGE 6: COMPONENT PROFILES - COMPUTE & MICROCONTROLLERS -->
<!-- ========================================================================= -->
<div class="page-break"></div>

<h2>4. Processing Units & Microcontrollers</h2>

<!-- PART 7A: RASPBERRY PI PICO DIP-40 -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">Raspberry Pi Pico (RP2040 DIP-40) Microcontroller Board</div>
      <div class="part-subtitle">Dual ARM Cortex-M0+ @ 133MHz • 40-Pin DIP Package • Dual PIO Audio & Sensor Blocks</div>
    </div>
    <span class="badge badge-success">Primary Vehicle Core</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_RASPBERRY_PI_PICO__" alt="Raspberry Pi Pico DIP-40">
      <div class="part-image-caption">Raspberry Pi Pico (DIP-40)</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">CPU Core</div><div class="spec-v">Dual Cortex-M0+ (133MHz)</div></div>
        <div class="spec-item"><div class="spec-k">SRAM Memory</div><div class="spec-v">264 KB Multi-Bank</div></div>
        <div class="spec-item"><div class="spec-k">Onboard Flash</div><div class="spec-v">2 MB QSPI Flash</div></div>
        <div class="spec-item"><div class="spec-k">DIP Pinout</div><div class="spec-v">40-Pin DIP (26 GPIOs)</div></div>
        <div class="spec-item"><div class="spec-k">PIO Blocks</div><div class="spec-v">2x Blocks (8 State Machines)</div></div>
        <div class="spec-item"><div class="spec-k">USB Interface</div><div class="spec-v">Native CDC (/dev/rover_rp2040)</div></div>
      </div>
      <div class="part-notes">
        Selected as primary flight controller (commit <code>0994bcc</code>) to provide dedicated physical pins for 5x VL53L0X XSHUT lines, dual ultrasonic trig/echo pins, dual gimbal PWM slices, and dual-channel PIO I2S for the Option B 3-mic array. Core 0 executes the 50Hz control loop and 20kHz silent PWM kinematics; Core 1 manages I2C1 and sensor fusion under mutex locks.
      </div>
    </div>
  </div>
</div>

<!-- PART 7B: RP2040-ZERO (COMPACT ALTERNATE) -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">Waveshare RP2040-Zero Microcontroller Board (Compact Alternate)</div>
      <div class="part-subtitle">Dual ARM Cortex-M0+ @ 133MHz • Castellated Miniature Module • 2MB Flash</div>
    </div>
    <span class="badge badge-success">Compact Motion Core</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_RP2040_ZERO__" alt="Waveshare RP2040-Zero">
      <div class="part-image-caption">Waveshare RP2040-Zero</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">CPU Core</div><div class="spec-v">Dual Cortex-M0+ (133MHz)</div></div>
        <div class="spec-item"><div class="spec-k">Form Factor</div><div class="spec-v">23.5 × 18 mm Ultra-Mini</div></div>
        <div class="spec-item"><div class="spec-k">Edge Pins</div><div class="spec-v">20 Edge + 10 Solder Pads</div></div>
        <div class="spec-item"><div class="spec-k">Onboard LED</div><div class="spec-v">WS2812 RGB on GP16</div></div>
        <div class="spec-item"><div class="spec-k">USB Port</div><div class="spec-v">Type-C Native CDC</div></div>
        <div class="spec-item"><div class="spec-k">Operating Logic</div><div class="spec-v">3.3V Logic (5V VSYS IN)</div></div>
      </div>
      <div class="part-notes">
        Ultra-compact variant of the RP2040 coprocessor. Ideal for space-constrained builds where GP0-GP15 drive the motor slices and core I2C bus, while bottom solder pads break out GP16-GP22 for peripheral expansion.
      </div>
    </div>
  </div>
</div>

<!-- PART 8: ESP32-C3 SUPERMINI -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">ESP32-C3 SuperMini / LOLIN C3 Mini Development Board</div>
      <div class="part-subtitle">32-Bit RISC-V Single-Core @ 160MHz • 2.4GHz Wi-Fi 4 & BLE 5 • ESP-NOW Receiver</div>
    </div>
    <span class="badge badge-purple">Wireless Bridge</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_ESP32_C3_SUPERMINI__" alt="ESP32-C3 SuperMini">
      <div class="part-image-caption">ESP32-C3 SuperMini</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Processor</div><div class="spec-v">RISC-V 32-bit (160MHz)</div></div>
        <div class="spec-item"><div class="spec-k">Wireless Protocol</div><div class="spec-v">ESP-NOW (0xA7, 40Hz)</div></div>
        <div class="spec-item"><div class="spec-k">Round-Trip Latency</div><div class="spec-v">&lt; 2.5 ms</div></div>
        <div class="spec-item"><div class="spec-k">UART Bridge Speed</div><div class="spec-v">921,600 Baud (CRC16)</div></div>
        <div class="spec-item"><div class="spec-k">Status LED Pin</div><div class="spec-v">GPIO 5 (via 74AHCT125)</div></div>
        <div class="spec-item"><div class="spec-k">Form Factor</div><div class="spec-v">22.5 × 18 mm Ultra-Compact</div></div>
      </div>
      <div class="part-notes">
        Dedicated communication co-processor. Receives raw binary packets from the S3 Remote via ESP-NOW, validates CRC16-CCITT framing, translates commands into high-speed UART0 packets to the RP2040, and drives the 40-LED WS2812 chassis ring.
      </div>
    </div>
  </div>
</div>

<!-- PART 9: RASPBERRY PI 3B+ -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">Raspberry Pi 3 Model B+ Single-Board Computer</div>
      <div class="part-subtitle">Broadcom BCM2837B0 Quad-Core 64-bit Cortex-A53 @ 1.4GHz • High-Level Autonomy SBC</div>
    </div>
    <span class="badge badge-success">Companion SBC</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_RASPBERRY_PI_3B_PLUS__" alt="Raspberry Pi 3B+">
      <div class="part-image-caption">Raspberry Pi 3 Model B+</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">SoC & CPU</div><div class="spec-v">BCM2837B0 Quad Cortex-A53</div></div>
        <div class="spec-item"><div class="spec-k">Clock Frequency</div><div class="spec-v">1.4 GHz</div></div>
        <div class="spec-item"><div class="spec-k">System Memory</div><div class="spec-v">1 GB LPDDR2 SDRAM</div></div>
        <div class="spec-item"><div class="spec-k">Connectivity</div><div class="spec-v">Dual-Band 2.4/5GHz, GbE</div></div>
        <div class="spec-item"><div class="spec-k">Peripherals</div><div class="spec-v">CSI Camera, I2S Audio, 4x USB</div></div>
        <div class="spec-item"><div class="spec-k">Operating System</div><div class="spec-v">Debian Linux / ROS 2 Humble</div></div>
      </div>
      <div class="part-notes">
        Hosts the ROS 2 navigation stack (Nav2), costmap obstacle projection, CSI video streaming over port 8081, and the Xiaozhi voice client. Connects to the RP2040 via native USB CDC serial (<code>/dev/rover_rp2040</code>).
      </div>
    </div>
  </div>
</div>
""")

        # PAGE 7: MASTER INTERCONNECT PINOUT TABLES
        f.write("""
<!-- ========================================================================= -->
<!-- PAGE 7: MASTER INTERCONNECT PINOUT TABLES -->
<!-- ========================================================================= -->
<div class="page-break"></div>

<h2>5. Master Microcontroller Pinout Interconnect Tables</h2>
<p>
  Complete hardware pin mapping detailing physical pin numbers, signal nets, signal directions, logic levels, and physical wire routing targets.
</p>

<h3>Raspberry Pi Pico (RP2040 DIP-40) Master Interconnect Map</h3>
<table>
  <thead>
    <tr>
      <th style="width:50px;">Pico GP</th>
      <th style="width:65px;">DIP Pin #</th>
      <th style="width:110px;">Net / Function</th>
      <th style="width:55px;">Direction</th>
      <th style="width:50px;">Voltage</th>
      <th>Connected Target Peripheral & Wire Routing Details</th>
    </tr>
  </thead>
  <tbody>
    <tr><td><code>GP0</code></td><td>Pin 1</td><td>UART0 TX</td><td>Output</td><td>3.3V</td><td>ESP32-C3 GPIO 21 (UART RX) @ 921,600 baud (CRC16 Telemetry)</td></tr>
    <tr><td><code>GP1</code></td><td>Pin 2</td><td>UART0 RX</td><td>Input</td><td>3.3V</td><td>ESP32-C3 GPIO 20 (UART TX) @ 921,600 baud (CRC16 Commands)</td></tr>
    <tr><td><code>GND</code></td><td>Pin 3</td><td>Ground</td><td>Power</td><td>0V</td><td>Common System Star Ground Bus Bar</td></tr>
    <tr><td><code>GP2</code></td><td>Pin 4</td><td>I2C1 SDA</td><td>Bi-dir</td><td>3.3V</td><td>MPU6050, MMC5603, and 5x VL53L0X SDA lines (400kHz Fast Mode)</td></tr>
    <tr><td><code>GP3</code></td><td>Pin 5</td><td>I2C1 SCL</td><td>Output</td><td>3.3V</td><td>MPU6050, MMC5603, and 5x VL53L0X SCL lines (400kHz Fast Mode)</td></tr>
    <tr><td><code>GP4</code></td><td>Pin 6</td><td>Servo Pan / I2S SCK</td><td>Output</td><td>3.3V</td><td>Pan Servo MG90S 50Hz PWM & Option B 3-Mic Shared SCK line</td></tr>
    <tr><td><code>GP5</code></td><td>Pin 7</td><td>Servo Tilt / I2S WS</td><td>Output</td><td>3.3V</td><td>Tilt Servo MG90S 50Hz PWM & Option B 3-Mic Shared WS word select line</td></tr>
    <tr><td><code>GND</code></td><td>Pin 8</td><td>Ground</td><td>Power</td><td>0V</td><td>Common System Star Ground Bus Bar</td></tr>
    <tr><td><code>GP6</code></td><td>Pin 9</td><td>FL ToF XSHUT</td><td>Output</td><td>3.3V</td><td>Front-Left VL53L0X XSHUT (Assigned dynamic address 0x31)</td></tr>
    <tr><td><code>GP7</code></td><td>Pin 10</td><td>FR ToF XSHUT</td><td>Output</td><td>3.3V</td><td>Front-Right VL53L0X XSHUT (Assigned dynamic address 0x32)</td></tr>
    <tr><td><code>GP8</code></td><td>Pin 11</td><td>Motor FL Backward</td><td>Output</td><td>3.3V</td><td>Driver 1 IN2 (PWM4 A, 20kHz Silent PWM)</td></tr>
    <tr><td><code>GP9</code></td><td>Pin 12</td><td>Motor FL Forward</td><td>Output</td><td>3.3V</td><td>Driver 1 IN1 (PWM4 B, 20kHz Silent PWM)</td></tr>
    <tr><td><code>GND</code></td><td>Pin 13</td><td>Ground</td><td>Power</td><td>0V</td><td>Common System Star Ground Bus Bar</td></tr>
    <tr><td><code>GP10</code></td><td>Pin 14</td><td>Motor RL Backward</td><td>Output</td><td>3.3V</td><td>Driver 1 IN4 (PWM5 A, 20kHz Silent PWM)</td></tr>
    <tr><td><code>GP11</code></td><td>Pin 15</td><td>Motor RL Forward</td><td>Output</td><td>3.3V</td><td>Driver 1 IN3 (PWM5 B, 20kHz Silent PWM)</td></tr>
    <tr><td><code>GP12</code></td><td>Pin 16</td><td>Motor FR Forward</td><td>Output</td><td>3.3V</td><td>Driver 2 IN1 (PWM6 A, 20kHz Silent PWM)</td></tr>
    <tr><td><code>GP13</code></td><td>Pin 17</td><td>Motor FR Backward</td><td>Output</td><td>3.3V</td><td>Driver 2 IN2 (PWM6 B, 20kHz Silent PWM)</td></tr>
    <tr><td><code>GND</code></td><td>Pin 18</td><td>Ground</td><td>Power</td><td>0V</td><td>Common System Star Ground Bus Bar</td></tr>
    <tr><td><code>GP14</code></td><td>Pin 19</td><td>Motor RR Forward</td><td>Output</td><td>3.3V</td><td>Driver 2 IN3 (PWM7 A, 20kHz Silent PWM)</td></tr>
    <tr><td><code>GP15</code></td><td>Pin 20</td><td>Motor RR Backward</td><td>Output</td><td>3.3V</td><td>Driver 2 IN4 (PWM7 B, 20kHz Silent PWM)</td></tr>
    <tr><td><code>GP16</code></td><td>Pin 21</td><td>RL ToF XSHUT</td><td>Output</td><td>3.3V</td><td>Rear-Left VL53L0X XSHUT (+135° dynamic address 0x33)</td></tr>
    <tr><td><code>GP17</code></td><td>Pin 22</td><td>RR ToF XSHUT</td><td>Output</td><td>3.3V</td><td>Rear-Right VL53L0X XSHUT (-135° dynamic address 0x34)</td></tr>
    <tr><td><code>GP18</code></td><td>Pin 23</td><td>PT ToF XSHUT</td><td>Output</td><td>3.3V</td><td>Pan-Tilt 5th VL53L0X XSHUT (Gimbal co-axial address 0x35)</td></tr>
    <tr><td><code>GND</code></td><td>Pin 24</td><td>Ground</td><td>Power</td><td>0V</td><td>Common System Star Ground Bus Bar</td></tr>
    <tr><td><code>GP19</code></td><td>Pin 25</td><td>Left Sonar Trig</td><td>Output</td><td>3.3V</td><td>Left HC-SR04 Trigger pulse (10µs active HIGH pulse)</td></tr>
    <tr><td><code>GP20</code></td><td>Pin 26</td><td>Left Sonar Echo</td><td>Input</td><td>3.3V</td><td>From Left HC-SR04 Echo via 1kΩ / 2kΩ voltage divider (3.3V safe)</td></tr>
    <tr><td><code>GP21</code></td><td>Pin 27</td><td>Right Sonar Trig</td><td>Output</td><td>3.3V</td><td>Right HC-SR04 Trigger pulse (10µs active HIGH pulse)</td></tr>
    <tr><td><code>GND</code></td><td>Pin 28</td><td>Ground</td><td>Power</td><td>0V</td><td>Common System Star Ground Bus Bar</td></tr>
    <tr><td><code>GP22</code></td><td>Pin 29</td><td>Right Sonar Echo</td><td>Input</td><td>3.3V</td><td>From Right HC-SR04 Echo via 1kΩ / 2kΩ voltage divider (3.3V safe)</td></tr>
    <tr><td><code>GP25</code></td><td>Internal</td><td>Onboard LED</td><td>Output</td><td>3.3V</td><td>Raspberry Pi Pico Green Status Heartbeat LED</td></tr>
    <tr><td><code>GP26</code></td><td>Pin 31</td><td>ADC0 Vbat Sense</td><td>Input</td><td>0-3.3V</td><td>From Battery 200kΩ / 100kΩ precision divider (Vbat = Vadc * 3.0)</td></tr>
    <tr><td><code>GP27</code></td><td>Pin 32</td><td>Radar Motion In</td><td>Input</td><td>3.3V</td><td>HLK-LD2402 Digital OUT (HIGH = Obstacle E-Stop crash halt)</td></tr>
    <tr><td><code>GP28</code></td><td>Pin 34</td><td>PIO I2S Data 0</td><td>Input</td><td>3.3V</td><td>Option B Mic 1 (Left Ch) + Mic 2 (Right Ch) shared SD line</td></tr>
    <tr><td><code>GP29</code></td><td>Pin 35</td><td>PIO I2S Data 1</td><td>Input</td><td>3.3V</td><td>Option B Mic 3 (Left Ch) dedicated SD line</td></tr>
    <tr><td><code>3V3</code></td><td>Pin 36</td><td>Sensor Power Out</td><td>Power</td><td>3.3V</td><td>Clean 3.3V sensor supply rail for 5x ToFs, IMU, Compass (Max 300mA)</td></tr>
    <tr><td><code>GND</code></td><td>Pin 38</td><td>Ground</td><td>Power</td><td>0V</td><td>Common System Star Ground Bus Bar</td></tr>
    <tr><td><code>VSYS</code></td><td>Pin 39</td><td>Main Power In</td><td>Power</td><td>5.0V</td><td>Connected to Buck #1 Clean 5.0V Rail (powers onboard SMPS)</td></tr>
    <tr><td><code>VBUS</code></td><td>Pin 40</td><td>USB 5V In</td><td>Power</td><td>5.0V</td><td>Micro-B USB 5V rail (isolated from VSYS via onboard Schottky)</td></tr>
  </tbody>
</table>

<div style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin-top:4px;">
  <div>
    <h3>ESP32-C3 SuperMini Pin Map</h3>
    <table>
      <thead>
        <tr><th style="width:65px;">C3 Pin</th><th style="width:75px;">Net</th><th>Target Peripheral Routing</th></tr>
      </thead>
      <tbody>
        <tr><td><code>5V / VBUS</code></td><td>5V IN</td><td>Buck #1 Clean Logic Bus (5.0V DC)</td></tr>
        <tr><td><code>GND</code></td><td>0V</td><td>Common Star Ground Bus Bar</td></tr>
        <tr><td><code>GPIO 5</code></td><td>WS2812 DIN</td><td>To 74AHCT125 Pin 2 (1A) -> 40-LED Strip</td></tr>
        <tr><td><code>GPIO 20</code></td><td>UART0 RX</td><td>Connected to RP2040 GP0 (TX0) @ 921,600 baud</td></tr>
        <tr><td><code>GPIO 21</code></td><td>UART0 TX</td><td>Connected to RP2040 GP1 (RX0) @ 921,600 baud</td></tr>
      </tbody>
    </table>
  </div>
  <div>
    <h3>Raspberry Pi 3B+ Audio / Vision Map</h3>
    <table>
      <thead>
        <tr><th style="width:65px;">Pi Pin</th><th style="width:75px;">BCM GPIO</th><th>Peripheral Signal Routing</th></tr>
      </thead>
      <tbody>
        <tr><td><code>Pin 1 / 2</code></td><td>3.3V / 5.0V</td><td>Power rails for Mics and MAX98357A Amp</td></tr>
        <tr><td><code>Pin 6</code></td><td>GND</td><td>Common System Star Ground Bus Bar</td></tr>
        <tr><td><code>Pin 12</code></td><td>GPIO 18</td><td>I2S BCLK (Shared to 2x Mics & MAX98357A)</td></tr>
        <tr><td><code>Pin 35</code></td><td>GPIO 19</td><td>I2S LRC / WS (Shared to 2x Mics & MAX98357A)</td></tr>
        <tr><td><code>Pin 38</code></td><td>GPIO 20</td><td>I2S DIN (From 2x INMP441 Stereo Mics)</td></tr>
        <tr><td><code>Pin 40</code></td><td>GPIO 21</td><td>I2S DOUT (To MAX98357A Mono Amplifier)</td></tr>
        <tr><td><code>CSI Port</code></td><td>MIPI CSI-2</td><td>15-Pin FPC Ribbon to Arducam IMX519 Camera</td></tr>
      </tbody>
    </table>
  </div>
</div>
""")

        # PAGE 8: DISTANCE & RANGING SENSORS
        f.write("""
<!-- ========================================================================= -->
<!-- PAGE 8: COMPONENT PROFILES - DISTANCE & RANGING SENSORS -->
<!-- ========================================================================= -->
<div class="page-break"></div>

<h2>6. Distance & Ranging Sensors Suite</h2>

<!-- PART 10: VL53L0X -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">STMicroelectronics VL53L0X FlightSense Time-of-Flight Sensors (5x Suite)</div>
      <div class="part-subtitle">940nm Invisible VCSEL Laser • 20mm to 2000mm Absolute Range • Dynamic Address Re-mapping</div>
    </div>
    <span class="badge badge-primary">Laser Distance</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_VL53L0X_TOF__" alt="VL53L0X Sensor">
      <div class="part-image-caption">VL53L0X Laser ToF</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Wavelength</div><div class="spec-v">940 nm VCSEL (Class 1)</div></div>
        <div class="spec-item"><div class="spec-k">Measurement Range</div><div class="spec-v">20 mm – 2000 mm</div></div>
        <div class="spec-item"><div class="spec-k">Field of View (FOV)</div><div class="spec-v">25° Conical Cone</div></div>
        <div class="spec-item"><div class="spec-k">Dynamic Addrs</div><div class="spec-v">0x31, 0x32, 0x33, 0x34, 0x35</div></div>
        <div class="spec-item"><div class="spec-k">Ranging Time</div><div class="spec-v">33 ms Budget (30Hz)</div></div>
        <div class="spec-item"><div class="spec-k">Supply Voltage</div><div class="spec-v">2.8V – 3.3V Logic</div></div>
      </div>
      <div class="part-notes">
        All 5 sensors share the same I2C lines (<code>GP2/GP3</code>). During boot, the RP2040 pulls all 5 XSHUT lines LOW. It then releases each sensor individually, writing a new unique I2C address (<code>0x31</code> through <code>0x35</code>) before powering up the next. This provides full 360-degree obstacle detection (FL, FR, RL, RR) plus target tracking on the Pan-Tilt gimbal without address collisions.
      </div>
    </div>
  </div>
</div>

<!-- PART 11: HC-SR04 -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">HC-SR04 Ultrasonic Distance Ranging Modules (2x Lateral Suite)</div>
      <div class="part-subtitle">40 kHz Ultrasonic Transducers • 20mm to 4000mm Range • 1kΩ / 2kΩ Echo Voltage Divider</div>
    </div>
    <span class="badge badge-primary">Acoustic Sonar</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_HC_SR04_ULTRASONIC__" alt="HC-SR04 Sensor">
      <div class="part-image-caption">HC-SR04 Ultrasonic Module</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Acoustic Frequency</div><div class="spec-v">40 kHz Burst</div></div>
        <div class="spec-item"><div class="spec-k">Detection Range</div><div class="spec-v">20 mm – 4000 mm</div></div>
        <div class="spec-item"><div class="spec-k">Measuring Angle</div><div class="spec-v">15° Cone Beam</div></div>
        <div class="spec-item"><div class="spec-k">Trigger Pulse</div><div class="spec-v">10 µs TTL Pulse (GP19, 21)</div></div>
        <div class="spec-item"><div class="spec-k">Echo Voltage</div><div class="spec-v">5V Pulse -> 3.3V Divider</div></div>
        <div class="spec-item"><div class="spec-k">Chassis Mounting</div><div class="spec-v">Left & Right Flanks</div></div>
      </div>
      <div class="part-notes">
        Mounted laterally on the left ($y=+51.5\text{ mm}$) and right ($y=-51.5\text{ mm}$) chassis flanks. The 5V echo pulse is dropped to 3.33V via a 1kΩ/2kΩ precision resistor divider to protect RP2040 GPIOs. These sensors detect glass walls and acoustic targets that absorb or deflect 940nm laser light.
      </div>
    </div>
  </div>
</div>

<!-- PART 12: HLK-LD2402 RADAR -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">Hi-Link HLK-LD2402 24GHz FMCW mmWave Radar Motion Sensor</div>
      <div class="part-subtitle">24GHz Millimeter-Wave FMCW Transceiver • Penetrates Plastic & Fog • Hardware Instant Stop</div>
    </div>
    <span class="badge badge-primary">Radar Safety</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_LD2402_RADAR__" alt="HLK-LD2402 Radar">
      <div class="part-image-caption">HLK-LD2402 24GHz Radar</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Radar Frequency</div><div class="spec-v">24.00 GHz – 24.25 GHz</div></div>
        <div class="spec-item"><div class="spec-k">Detection Range</div><div class="spec-v">0.15 m – 6.0 m</div></div>
        <div class="spec-item"><div class="spec-k">Azimuth Angle</div><div class="spec-v">±60° Horizontal Field</div></div>
        <div class="spec-item"><div class="spec-k">Output Signal</div><div class="spec-v">Digital OUT to GP27</div></div>
        <div class="spec-item"><div class="spec-k">Response Latency</div><div class="spec-v">&lt; 15 ms Instant Halt</div></div>
        <div class="spec-item"><div class="spec-k">Mounting Point</div><div class="spec-v">Front Bumper Center</div></div>
      </div>
      <div class="part-notes">
        Mounted directly on the front bumper centerline ($x=+11\text{ cm}$). When a human, pet, or solid obstacle enters the emergency threshold zone, the digital OUT pin on <code>GP27</code> drives HIGH, instantly cutting motor PWM to prevent collisions regardless of software stack health.
      </div>
    </div>
  </div>
</div>
""")

        # PAGE 9: INERTIAL, COMPASS, VISION & ACOUSTIC ARRAY
        f.write("""
<!-- ========================================================================= -->
<!-- PAGE 9: COMPONENT PROFILES - INERTIAL, COMPASS, VISION & AUDIO -->
<!-- ========================================================================= -->
<div class="page-break"></div>

<h2>7. Inertial, Magnetic Compass, Vision & Acoustic Array</h2>

<!-- PART 13: MPU6050 -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">InvenSense MPU6050 6-Axis MotionTracking IMU Module</div>
      <div class="part-subtitle">3-Axis MEMS Gyroscope + 3-Axis MEMS Accelerometer • Digital Motion Processor (DMP)</div>
    </div>
    <span class="badge badge-primary">Motion Sensor</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_MPU6050_IMU__" alt="MPU6050 IMU">
      <div class="part-image-caption">GY-521 MPU6050 Module</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Gyroscope Range</div><div class="spec-v">±250, ±500, ±1000, ±2000 °/s</div></div>
        <div class="spec-item"><div class="spec-k">Accel Range</div><div class="spec-v">±2g, ±4g, ±8g, ±16g</div></div>
        <div class="spec-item"><div class="spec-k">I2C Address</div><div class="spec-v">0x68 (AD0 pulled LOW)</div></div>
        <div class="spec-item"><div class="spec-k">Sample Rate</div><div class="spec-v">100 Hz Internal Filter</div></div>
        <div class="spec-item"><div class="spec-k">Jerk Threshold</div><div class="spec-v">dynJerk &gt; 0.045 g</div></div>
        <div class="spec-item"><div class="spec-k">Odometry Gate</div><div class="spec-v">Dynamic Stiction Compensation</div></div>
      </div>
      <div class="part-notes">
        Mounted on the chassis center of rotation. Provides high-rate angular rates and dynamic linear accelerations. Dead-reckoning integration is strictly gated by dynamic jerk to prevent accelerometer drift when stationary on ramps.
      </div>
    </div>
  </div>
</div>

<!-- PART 14: MMC5603 -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">MEMSIC MMC5603 3-Axis High-Accuracy Digital Magnetometer</div>
      <div class="part-subtitle">Monolithic AMR Magnetic Sensor • ±30 Gauss Dynamic Range • 16-bit Resolution</div>
    </div>
    <span class="badge badge-primary">Compass Sensor</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_MMC5603_MAGNETOMETER__" alt="MMC5603 Magnetometer">
      <div class="part-image-caption">Adafruit MMC5603 Breakout</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Magnetic Range</div><div class="spec-v">±30 Gauss Full Scale</div></div>
        <div class="spec-item"><div class="spec-k">Heading Accuracy</div><div class="spec-v">±1.0° with Ellipsoid Fit</div></div>
        <div class="spec-item"><div class="spec-k">I2C Address</div><div class="spec-v">0x30 (Hardwired)</div></div>
        <div class="spec-item"><div class="spec-k">De-Gaussing</div><div class="spec-v">Automatic SET/RESET Strap</div></div>
        <div class="spec-item"><div class="spec-k">Noise Density</div><div class="spec-v">0.4 mGauss Total RMS</div></div>
        <div class="spec-item"><div class="spec-k">Role</div><div class="spec-v">Absolute Heading Lock / FOV</div></div>
      </div>
      <div class="part-notes">
        The MMC5603 address is hardwired at <code>0x30</code>, which is why the 5x VL53L0X ToFs are dynamically assigned to <code>0x31..0x35</code> to avoid collisions. Hard-iron and soft-iron calibration tables are saved in RP2040 LittleFS.
      </div>
    </div>
  </div>
</div>

<!-- PART 15: ARDUCAM IMX519 -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">Arducam IMX519 16MP Autofocus Camera Module</div>
      <div class="part-subtitle">Sony IMX519 16-Megapixel Sensor • Motorized VCM Autofocus (PDAF + CDAF) • 15-Pin MIPI CSI-2</div>
    </div>
    <span class="badge badge-primary">Optical Vision</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_ARDUCAM_IMX519__" alt="Arducam IMX519 Camera">
      <div class="part-image-caption">Arducam 16MP IMX519</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Sensor Resolution</div><div class="spec-v">16 MP (4656 × 3496)</div></div>
        <div class="spec-item"><div class="spec-k">Optical Format</div><div class="spec-v">1/2.53" Sensor Size</div></div>
        <div class="spec-item"><div class="spec-k">Aperture / Lens</div><div class="spec-v">f/1.75 • 4.28mm Focal</div></div>
        <div class="spec-item"><div class="spec-k">Autofocus System</div><div class="spec-v">Motorized VCM (PDAF+CDAF)</div></div>
        <div class="spec-item"><div class="spec-k">Focus Range</div><div class="spec-v">100 mm to Infinity</div></div>
        <div class="spec-item"><div class="spec-k">Ribbon Interface</div><div class="spec-v">15-Pin 1mm Pitch FPC to Pi 3B+</div></div>
      </div>
      <div class="part-notes">
        Mounted co-axially on the 2-DOF Pan-Tilt gimbal alongside the 5th VL53L0X ToF laser sensor. Connected to the Raspberry Pi 3B+ CSI-2 port. Delivers high-framerate video streaming over port 8081 and high-resolution AprilTag visual pose estimation for docking maneuvers.
      </div>
    </div>
  </div>
</div>

<!-- PART 16: OPTION B 3-MIC ARRAY (INMP441) -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">Option B 3-Microphone Triangular Acoustic Array (3x INMP441)</div>
      <div class="part-subtitle">Omnidirectional MEMS I2S Microphones • 5.5cm Baseline Triangular Mast Array • TDOA GCC-PHAT</div>
    </div>
    <span class="badge badge-purple">Acoustic Array</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_INMP441_MIC__" alt="INMP441 MEMS Mic">
      <div class="part-image-caption">INMP441 I2S Microphone</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Array Geometry</div><div class="spec-v">Equilateral Triangle (d=5.5cm)</div></div>
        <div class="spec-item"><div class="spec-k">Sampling Rate</div><div class="spec-v">16.0 kHz 16-bit PCM</div></div>
        <div class="spec-item"><div class="spec-k">Elevation Mast</div><div class="spec-v">18 cm above chassis floor</div></div>
        <div class="spec-item"><div class="spec-k">Damping</div><div class="spec-v">Silicone Rubber Standoffs</div></div>
        <div class="spec-item"><div class="spec-k">RP2040 PIO</div><div class="spec-v">GP4 (SCK), GP5 (WS), GP28/29 (SD)</div></div>
        <div class="spec-item"><div class="spec-k">Algorithm</div><div class="spec-v">GCC-PHAT Acoustic DOA</div></div>
      </div>
      <div class="part-notes">
        Elevating the 3-microphone triangle 18cm above the chassis isolates the acoustic sensors from TT motor brush electrical chatter and acoustic boundary reflections. Dual-channel PIO state machines capture synchronized PCM audio frames.
      </div>
    </div>
  </div>
</div>
""")

        # PAGE 10: AUDIO OUTPUT, TELEMETRY, LEVEL SHIFTER & POWER
        f.write("""
<!-- ========================================================================= -->
<!-- PAGE 10: COMPONENT PROFILES - TELEMETRY, ENCODERS & POWER -->
<!-- ========================================================================= -->
<div class="page-break"></div>

<h2>8. Voice Audio, Telemetry, Level Shifting & Power Regulation</h2>

<!-- PART 17: MAX98357A & SPEAKER -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">MAX98357A 3.2W I2S Class-D DAC/Amp & 3W Cavity Speaker</div>
      <div class="part-subtitle">Direct Digital-to-Speaker Drive • Full-Duplex I2S on Pi 3B+ • Xiaozhi Natural Voice</div>
    </div>
    <span class="badge badge-purple">Voice Feedback</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_MAX98357A_AMP__" alt="MAX98357A Amp">
      <div class="part-image-caption">MAX98357A I2S Mono Amp</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Power Output</div><div class="spec-v">3.2W into 4Ω (5V Supply)</div></div>
        <div class="spec-item"><div class="spec-k">Signal Interface</div><div class="spec-v">I2S (BCLK: 18, LRC: 19, DIN: 21)</div></div>
        <div class="spec-item"><div class="spec-k">Sample Rate</div><div class="spec-v">8 kHz – 96 kHz (16kHz used)</div></div>
        <div class="spec-item"><div class="spec-k">Cavity Speaker</div><div class="spec-v">4Ω 3W Enclosed Cavity</div></div>
        <div class="spec-item"><div class="spec-k">Power Bus</div><div class="spec-v">5V Clean Logic Bus</div></div>
        <div class="spec-item"><div class="spec-k">Efficiency</div><div class="spec-v">92% Filterless Class-D</div></div>
      </div>
      <div class="part-notes">
        Eliminates analog audio noise by accepting direct digital PCM audio from the Raspberry Pi 3B+ hardware I2S bus. The cavity speaker enclosure provides clear vocal reproduction for Xiaozhi voice assistance and synthesized alerts.
      </div>
    </div>
  </div>
</div>

<!-- PART 18: WS2812B & 74AHCT125 -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">40-LED WS2812B RGB Ring & 74AHCT125 Quad Level-Shifter IC</div>
      <div class="part-subtitle">Individually Addressable 5050 RGB LEDs • 12-State Visual Machine • 3.3V-to-5.0V Signal Shifter</div>
    </div>
    <span class="badge badge-warning">Visual Machine</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <div style="display:flex; gap:3px;">
        <img src="__IMG_WS2812B_LEDS__" alt="WS2812 LEDs" style="max-width:40px; max-height:65px;">
        <img src="__IMG_74AHCT125_SHIFTER__" alt="74AHCT125 Shifter" style="max-width:40px; max-height:65px;">
      </div>
      <div class="part-image-caption">WS2812 + 74AHCT125</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">LED Quantity</div><div class="spec-v">40 Addressable LEDs</div></div>
        <div class="spec-item"><div class="spec-k">Color Depth</div><div class="spec-v">24-bit TrueColor (8-bit RGB)</div></div>
        <div class="spec-item"><div class="spec-k">Level Shifter</div><div class="spec-v">74AHCT125 (3.3V to 5.0V)</div></div>
        <div class="spec-item"><div class="spec-k">Refresh Rate</div><div class="spec-v">800 kHz High-Speed NRZ</div></div>
        <div class="spec-item"><div class="spec-k">Control GPIO</div><div class="spec-v">ESP32-C3 GPIO 5 (via 330Ω)</div></div>
        <div class="spec-item"><div class="spec-k">Power Bus</div><div class="spec-v">5.0V Clean Bus (1.2A Max)</div></div>
      </div>
      <div class="part-notes">
        The 74AHCT125 buffer cleanly shifts the ESP32-C3 3.3V GPIO 5 signal to 5.0V logic, preventing flickering and data bit corruption on the 40-LED ring. The ring visualizes 12 autonomous FSM states including obstacle halts, voice active listening, and battery low alarms.
      </div>
    </div>
  </div>
</div>

<!-- PART 19: SPEED ENCODERS -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">LM393 Dual Slotted Optical Speed Encoders (Left & Right)</div>
      <div class="part-subtitle">Infrared Interrupter + LM393 Dual Comparator • 20-Slot Encoder Code Discs</div>
    </div>
    <span class="badge badge-primary">Odometry</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <img src="__IMG_LM393_SPEED_ENCODER__" alt="LM393 Encoder">
      <div class="part-image-caption">LM393 Optical Sensor</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Slot Width</div><div class="spec-v">5.0 mm Optocoupler Gap</div></div>
        <div class="spec-item"><div class="spec-k">Code Disc</div><div class="spec-v">20 Slots / Revolution</div></div>
        <div class="spec-item"><div class="spec-k">Operating V</div><div class="spec-v">3.3V – 5.0V DC</div></div>
        <div class="spec-item"><div class="spec-k">Output Signal</div><div class="spec-v">Clean TTL Digital Pulse</div></div>
        <div class="spec-item"><div class="spec-k">Comparator</div><div class="spec-v">Onboard LM393 Chip</div></div>
        <div class="spec-item"><div class="spec-k">Mounting</div><div class="spec-v">TT Motor Rear Inner Shaft</div></div>
      </div>
      <div class="part-notes">
        Mounted to TT motor rear shafts. Each motor revolution generates 20 pulses, providing 960 pulses per wheel turn (1:48 reduction). RP2040 hardware interrupt routines count ticks to calculate true linear ground speed and trigger dynamic stiction torque kicks.
      </div>
    </div>
  </div>
</div>

<!-- PART 20: POWER REGULATION & BATTERY -->
<div class="part-card">
  <div class="part-header">
    <div>
      <div class="part-title">Dual LM2596 DC-DC Buck Regulators & High-Discharge LiPo Battery</div>
      <div class="part-subtitle">Clean 5V/3A + Motor 5V/5A Dual Power Rails • 2S / 3S 2200mAh 35C High-Discharge Battery</div>
    </div>
    <span class="badge badge-danger">Power Bus</span>
  </div>
  <div class="part-grid">
    <div class="part-image-box">
      <div style="display:flex; gap:3px;">
        <img src="__IMG_LM2596_BUCK__" alt="LM2596 Buck" style="max-width:40px; max-height:65px;">
        <img src="__IMG_LIPO_BATTERY__" alt="LiPo Battery" style="max-width:40px; max-height:65px;">
      </div>
      <div class="part-image-caption">LM2596 + 3S LiPo</div>
    </div>
    <div class="part-details">
      <div class="spec-grid">
        <div class="spec-item"><div class="spec-k">Buck #1 (Clean)</div><div class="spec-v">5.0V / 3.0A Logic Rail</div></div>
        <div class="spec-item"><div class="spec-k">Buck #2 (Motor)</div><div class="spec-v">5.0V / 5.0A High-Surge</div></div>
        <div class="spec-item"><div class="spec-k">LiPo Voltage</div><div class="spec-v">7.4V (2S) – 11.1V (3S)</div></div>
        <div class="spec-item"><div class="spec-k">Capacity / C-Rate</div><div class="spec-v">2200mAh 35C (77A Burst)</div></div>
        <div class="spec-item"><div class="spec-k">Vbat Sense Divider</div><div class="spec-v">200kΩ / 100kΩ (Ratio=3.0)</div></div>
        <div class="spec-item"><div class="spec-k">Switching Freq</div><div class="spec-v">150 kHz PWM Step-Down</div></div>
      </div>
      <div class="part-notes">
        The dual-buck architecture physically separates inductive motor kickback from sensitive compute logic. The 200kΩ/100kΩ divider feeds RP2040 ADC0 (<code>GP26</code>), scaling 12.6V down to 4.2V max with $V_{bat} = V_{adc} \times 3.0$ for instant low-voltage brownout shutdown.
      </div>
    </div>
  </div>
</div>
""")

        # PAGE 11: SCHEMATIC 1 - DRV8834/DRV8833 & MOTORS
        f.write("""
<!-- ========================================================================= -->
<!-- PAGE 11: ELECTRICAL SCHEMATIC 1 - DRV8834/DRV8833 & MOTORS -->
<!-- ========================================================================= -->
<div class="page-break"></div>

<h2>9. Circuit Schematics & Interconnect Diagrams</h2>

<div class="schematic-container">
  <div class="schematic-header">
    <span>SCHEMATIC 1: DUAL DRV8834 / DRV8833 TO 4X MECANUM TT MOTORS</span>
    <span class="badge badge-danger">20kHz SILENT PWM</span>
  </div>
  <svg viewBox="0 0 880 430" width="100%" height="275" style="background:#090d16; border-radius:4px; font-family:'JetBrains Mono',monospace;">
    <rect width="880" height="430" fill="#090d16" />

    <!-- RP2040 Edge Connector Block -->
    <rect x="30" y="50" width="160" height="340" rx="6" fill="#182234" stroke="#10b981" stroke-width="2"/>
    <text x="110" y="80" fill="#34d399" font-size="11" font-weight="bold" text-anchor="middle">RP2040 Core</text>
    <text x="110" y="98" fill="#94a3b8" font-size="8" text-anchor="middle">PWM4..7 Slices</text>

    <!-- Pins on RP2040 -->
    <g fill="#cbd5e1" font-size="8">
      <text x="175" y="130" text-anchor="end">GP9 (FL Fwd) ──►</text>
      <text x="175" y="160" text-anchor="end">GP8 (FL Bck) ──►</text>
      <text x="175" y="195" text-anchor="end">GP11 (RL Fwd) ──►</text>
      <text x="175" y="225" text-anchor="end">GP10 (RL Bck) ──►</text>
      <text x="175" y="260" text-anchor="end">GP12 (FR Fwd) ──►</text>
      <text x="175" y="290" text-anchor="end">GP13 (FR Bck) ──►</text>
      <text x="175" y="325" text-anchor="end">GP14 (RR Fwd) ──►</text>
      <text x="175" y="355" text-anchor="end">GP15 (RR Bck) ──►</text>
    </g>

    <!-- DRIVER 1: LEFT CARRIER (DRV8834 / DRV8833) -->
    <rect x="290" y="80" width="190" height="155" rx="6" fill="#1e1e24" stroke="#f59e0b" stroke-width="2"/>
    <text x="385" y="105" fill="#facc15" font-size="10" font-weight="bold" text-anchor="middle">DRIVER #1 (LEFT MOTORS)</text>
    <text x="385" y="120" fill="#94a3b8" font-size="7.5" text-anchor="middle">DRV8834 / DRV8833 Dual H-Bridge</text>
    <text x="300" y="145" fill="#38bdf8" font-size="7.5">IN1 (A-IN1)</text><text x="470" y="145" fill="#34d399" font-size="7.5" text-anchor="end">OUT1 (A-OUT1)</text>
    <text x="300" y="165" fill="#38bdf8" font-size="7.5">IN2 (A-IN2)</text><text x="470" y="165" fill="#34d399" font-size="7.5" text-anchor="end">OUT2 (A-OUT2)</text>
    <text x="300" y="190" fill="#38bdf8" font-size="7.5">IN3 (B-IN1)</text><text x="470" y="190" fill="#34d399" font-size="7.5" text-anchor="end">OUT3 (B-OUT1)</text>
    <text x="300" y="210" fill="#38bdf8" font-size="7.5">IN4 (B-IN2)</text><text x="470" y="210" fill="#34d399" font-size="7.5" text-anchor="end">OUT4 (B-OUT2)</text>
    <text x="385" y="228" fill="#f87171" font-size="7.5" text-anchor="middle">VM (5-6V Motor Rail) | GND</text>

    <!-- DRIVER 2: RIGHT CARRIER (DRV8834 / DRV8833) -->
    <rect x="290" y="255" width="190" height="155" rx="6" fill="#1e1e24" stroke="#f59e0b" stroke-width="2"/>
    <text x="385" y="280" fill="#facc15" font-size="10" font-weight="bold" text-anchor="middle">DRIVER #2 (RIGHT MOTORS)</text>
    <text x="385" y="295" fill="#94a3b8" font-size="7.5" text-anchor="middle">DRV8834 / DRV8833 Dual H-Bridge</text>
    <text x="300" y="320" fill="#38bdf8" font-size="7.5">IN1 (A-IN1)</text><text x="470" y="320" fill="#34d399" font-size="7.5" text-anchor="end">OUT1 (A-OUT1)</text>
    <text x="300" y="340" fill="#38bdf8" font-size="7.5">IN2 (A-IN2)</text><text x="470" y="340" fill="#34d399" font-size="7.5" text-anchor="end">OUT2 (A-OUT2)</text>
    <text x="300" y="365" fill="#38bdf8" font-size="7.5">IN3 (B-IN1)</text><text x="470" y="365" fill="#34d399" font-size="7.5" text-anchor="end">OUT3 (B-OUT1)</text>
    <text x="300" y="385" fill="#38bdf8" font-size="7.5">IN4 (B-IN2)</text><text x="470" y="385" fill="#34d399" font-size="7.5" text-anchor="end">OUT4 (B-OUT2)</text>
    <text x="385" y="403" fill="#f87171" font-size="7.5" text-anchor="middle">VM (5-6V Motor Rail) | GND</text>

    <!-- WIRING TRACES FROM RP2040 TO DRIVERS -->
    <path d="M 180 128 L 290 142" stroke="#38bdf8" stroke-width="1.5" fill="none"/>
    <path d="M 180 158 L 290 162" stroke="#38bdf8" stroke-width="1.5" fill="none"/>
    <path d="M 180 192 L 290 188" stroke="#38bdf8" stroke-width="1.5" fill="none"/>
    <path d="M 180 222 L 290 208" stroke="#38bdf8" stroke-width="1.5" fill="none"/>

    <path d="M 180 258 L 290 318" stroke="#38bdf8" stroke-width="1.5" fill="none"/>
    <path d="M 180 288 L 290 338" stroke="#38bdf8" stroke-width="1.5" fill="none"/>
    <path d="M 180 322 L 290 363" stroke="#38bdf8" stroke-width="1.5" fill="none"/>
    <path d="M 180 352 L 290 383" stroke="#38bdf8" stroke-width="1.5" fill="none"/>

    <!-- 4X MOTOR MOTORS BLOCK -->
    <rect x="570" y="80" width="120" height="55" rx="5" fill="#182234" stroke="#10b981" stroke-width="1.5"/>
    <text x="630" y="103" fill="#34d399" font-size="9" font-weight="bold" text-anchor="middle">MOTOR 0: FL</text>
    <text x="630" y="118" fill="#94a3b8" font-size="7" text-anchor="middle">Front-Left TT Motor</text>
    <path d="M 480 142 L 570 100" stroke="#facc15" stroke-width="1.5" fill="none"/>
    <path d="M 480 162 L 570 115" stroke="#facc15" stroke-width="1.5" fill="none"/>

    <rect x="570" y="155" width="120" height="55" rx="5" fill="#182234" stroke="#10b981" stroke-width="1.5"/>
    <text x="630" y="178" fill="#34d399" font-size="9" font-weight="bold" text-anchor="middle">MOTOR 2: RL</text>
    <text x="630" y="193" fill="#94a3b8" font-size="7" text-anchor="middle">Rear-Left TT Motor</text>
    <path d="M 480 188 L 570 175" stroke="#facc15" stroke-width="1.5" fill="none"/>
    <path d="M 480 208 L 570 190" stroke="#facc15" stroke-width="1.5" fill="none"/>

    <rect x="570" y="255" width="120" height="55" rx="5" fill="#182234" stroke="#10b981" stroke-width="1.5"/>
    <text x="630" y="278" fill="#34d399" font-size="9" font-weight="bold" text-anchor="middle">MOTOR 1: FR</text>
    <text x="630" y="293" fill="#94a3b8" font-size="7" text-anchor="middle">Front-Right TT Motor</text>
    <path d="M 480 318 L 570 275" stroke="#facc15" stroke-width="1.5" fill="none"/>
    <path d="M 480 338 L 570 290" stroke="#facc15" stroke-width="1.5" fill="none"/>

    <rect x="570" y="330" width="120" height="55" rx="5" fill="#182234" stroke="#10b981" stroke-width="1.5"/>
    <text x="630" y="353" fill="#34d399" font-size="9" font-weight="bold" text-anchor="middle">MOTOR 3: RR</text>
    <text x="630" y="368" fill="#94a3b8" font-size="7" text-anchor="middle">Rear-Right TT Motor</text>
    <path d="M 480 363 L 570 350" stroke="#facc15" stroke-width="1.5" fill="none"/>
    <path d="M 480 383 L 570 365" stroke="#facc15" stroke-width="1.5" fill="none"/>

    <!-- 4X MECANUM WHEELS ON RIGHT -->
    <rect x="730" y="70" width="120" height="325" rx="6" fill="#0f172a" stroke="#38bdf8" stroke-width="1.5"/>
    <text x="790" y="95" fill="#38bdf8" font-size="9" font-weight="bold" text-anchor="middle">4x MECANUM WHEELS</text>
    <text x="790" y="110" fill="#94a3b8" font-size="7" text-anchor="middle">60mm Diameter • 45°</text>
    <circle cx="790" cy="140" r="20" fill="#1e293b" stroke="#facc15" stroke-width="2"/>
    <text x="790" y="144" fill="#facc15" font-size="8" font-weight="bold" text-anchor="middle">FL (Left)</text>
    <circle cx="790" cy="205" r="20" fill="#1e293b" stroke="#facc15" stroke-width="2"/>
    <text x="790" y="209" fill="#facc15" font-size="8" font-weight="bold" text-anchor="middle">RL (Right)</text>
    <circle cx="790" cy="275" r="20" fill="#1e293b" stroke="#facc15" stroke-width="2"/>
    <text x="790" y="279" fill="#facc15" font-size="8" font-weight="bold" text-anchor="middle">FR (Right)</text>
    <circle cx="790" cy="345" r="20" fill="#1e293b" stroke="#facc15" stroke-width="2"/>
    <text x="790" y="349" fill="#facc15" font-size="8" font-weight="bold" text-anchor="middle">RR (Left)</text>
    <text x="790" y="380" fill="#94a3b8" font-size="6.5" text-anchor="middle">Top View: X-Pattern</text>
  </svg>
  <div class="schematic-caption">
    <strong>PWM & Motor Drive Routing:</strong> 8 independent PWM channels on PWM slices 4, 5, 6, and 7 synthesize ultrasonic 20kHz silent motor drive. Driver #1 commands Left motors (FL on GP8/GP9, RL on GP10/GP11). Driver #2 commands Right motors (FR on GP12/GP13, RR on GP14/GP15). Motor power VM is decoupled from digital logic.
  </div>
</div>
""")

        # PAGE 12: SCHEMATIC 2 - SENSOR SUITE & BUS TOPOLOGY
        f.write("""
<!-- ========================================================================= -->
<!-- PAGE 12: ELECTRICAL SCHEMATIC 2 - SENSOR SUITE & BUS TOPOLOGY -->
<!-- ========================================================================= -->
<div class="page-break"></div>

<h2>10. Sensor Suite & Bus Topology Schematics</h2>

<div class="schematic-container">
  <div class="schematic-header">
    <span>SCHEMATIC 2: RP2040-ZERO / PICO SHARED I2C1 BUS & DISTANCE SUITE WIRING</span>
    <span class="badge badge-success">MULTI-SLAVE NO CONFLICT</span>
  </div>
  <svg viewBox="0 0 880 430" width="100%" height="275" style="background:#090d16; border-radius:4px; font-family:'JetBrains Mono',monospace;">
    <rect width="880" height="430" fill="#090d16" />

    <!-- RP2040 Pinout Block -->
    <rect x="25" y="35" width="220" height="360" rx="6" fill="#182234" stroke="#10b981" stroke-width="2"/>
    <text x="135" y="60" fill="#34d399" font-size="11" font-weight="bold" text-anchor="middle">RP2040 Core</text>
    <text x="135" y="78" fill="#94a3b8" font-size="7.5" text-anchor="middle">Sensor Fusion & Gating Engine</text>

    <g fill="#cbd5e1" font-size="7.5">
      <text x="35" y="105">GP2 [Pin 4] (I2C1 SDA)</text><text x="235" y="105" text-anchor="end" fill="#38bdf8">────────►</text>
      <text x="35" y="125">GP3 [Pin 5] (I2C1 SCL)</text><text x="235" y="125" text-anchor="end" fill="#38bdf8">────────►</text>
      <text x="35" y="150">GP6 [Pin 9] (FL XSHUT)</text><text x="235" y="150" text-anchor="end" fill="#facc15">────────►</text>
      <text x="35" y="170">GP7 [Pin 10] (FR XSHUT)</text><text x="235" y="170" text-anchor="end" fill="#facc15">────────►</text>
      <text x="35" y="190">GP16 [Pin 21] (RL XSHUT)</text><text x="235" y="190" text-anchor="end" fill="#facc15">────────►</text>
      <text x="35" y="210">GP17 [Pin 22] (RR XSHUT)</text><text x="235" y="210" text-anchor="end" fill="#facc15">────────►</text>
      <text x="35" y="230">GP18 [Pin 23] (PT XSHUT)</text><text x="235" y="230" text-anchor="end" fill="#facc15">────────►</text>

      <text x="35" y="260">GP19 [Pin 25] (US-L Trig)</text><text x="235" y="260" text-anchor="end" fill="#f472b6">────────►</text>
      <text x="35" y="280">GP20 [Pin 26] (US-L Echo)</text><text x="235" y="280" text-anchor="end" fill="#f472b6">◄───────</text>
      <text x="35" y="300">GP21 [Pin 27] (US-R Trig)</text><text x="235" y="300" text-anchor="end" fill="#f472b6">────────►</text>
      <text x="35" y="320">GP22 [Pin 29] (US-R Echo)</text><text x="235" y="320" text-anchor="end" fill="#f472b6">◄───────</text>

      <text x="35" y="350">GP26 [Pin 31] (ADC0 Vbat)</text><text x="235" y="350" text-anchor="end" fill="#fb923c">◄───────</text>
      <text x="35" y="375">GP27 [Pin 32] (Radar OUT)</text><text x="235" y="375" text-anchor="end" fill="#f87171">◄───────</text>
    </g>

    <!-- SHARED I2C1 BUS TRACES -->
    <path d="M 245 105 L 285 105 L 285 45 L 850 45" stroke="#38bdf8" stroke-width="2" fill="none"/>
    <text x="275" y="40" fill="#38bdf8" font-size="7">SDA (400kHz)</text>
    <path d="M 245 125 L 295 125 L 295 65 L 850 65" stroke="#38bdf8" stroke-width="2" fill="none"/>
    <text x="275" y="60" fill="#38bdf8" font-size="7">SCL (400kHz)</text>

    <!-- 7 I2C SLAVES -->
    <rect x="315" y="80" width="150" height="42" rx="4" fill="#1e1e24" stroke="#38bdf8" stroke-width="1.2"/>
    <text x="390" y="97" fill="#38bdf8" font-size="8" font-weight="bold" text-anchor="middle">MPU6050 6-DOF IMU</text>
    <text x="390" y="112" fill="#94a3b8" font-size="7" text-anchor="middle">Fixed Addr: 0x68 (AD0=GND)</text>

    <rect x="480" y="80" width="165" height="42" rx="4" fill="#1e1e24" stroke="#38bdf8" stroke-width="1.2"/>
    <text x="562" y="97" fill="#38bdf8" font-size="8" font-weight="bold" text-anchor="middle">MMC5603 COMPASS</text>
    <text x="562" y="112" fill="#94a3b8" font-size="7" text-anchor="middle">Hardwired Addr: 0x30</text>

    <rect x="660" y="80" width="195" height="42" rx="4" fill="#1e1e24" stroke="#facc15" stroke-width="1.2"/>
    <text x="757" y="97" fill="#facc15" font-size="8" font-weight="bold" text-anchor="middle">5x VL53L0X ToF ARRAY</text>
    <text x="757" y="112" fill="#94a3b8" font-size="7" text-anchor="middle">Boot 0x29 -> Assign 0x31..0x35</text>

    <!-- SONAR 1K/2K DIVIDERS BLOCK -->
    <rect x="280" y="135" width="280" height="85" rx="5" fill="#1e1e24" stroke="#f472b6" stroke-width="1.2"/>
    <text x="420" y="152" fill="#f472b6" font-size="8" font-weight="bold" text-anchor="middle">DUAL HC-SR04 ULTRASONIC SENSORS</text>
    <text x="290" y="170" fill="#cbd5e1" font-size="7">Left Sonar:  TRIG ◄── GP19 | ECHO (5V) ──► [1kΩ/2kΩ] ──► GP20 (3.3V)</text>
    <text x="290" y="188" fill="#cbd5e1" font-size="7">Right Sonar: TRIG ◄── GP21 | ECHO (5V) ──► [1kΩ/2kΩ] ──► GP22 (3.3V)</text>
    <text x="290" y="206" fill="#94a3b8" font-size="6.8">VCC tied to 5V Clean Logic Bus • Resistor divider prevents 5V latch-up</text>

    <!-- RADAR MODULE BLOCK -->
    <rect x="580" y="135" width="275" height="85" rx="5" fill="#1e1e24" stroke="#f87171" stroke-width="1.2"/>
    <text x="717" y="152" fill="#f87171" font-size="8" font-weight="bold" text-anchor="middle">HLK-LD2402 24GHz FMCW RADAR</text>
    <text x="590" y="170" fill="#cbd5e1" font-size="7">Front Bumper Centerline (x=+11cm)</text>
    <text x="590" y="188" fill="#facc15" font-size="7">Digital OUT ────────► To RP2040 GP27 (Instant E-Stop)</text>
    <text x="590" y="206" fill="#94a3b8" font-size="6.8">Hardware motion gate halts motors in &lt;15ms if obstacle enters buffer</text>

    <!-- BATTERY VOLTAGE DIVIDER BLOCK -->
    <rect x="280" y="235" width="575" height="60" rx="5" fill="#1e1e24" stroke="#fb923c" stroke-width="1.2"/>
    <text x="567" y="252" fill="#fb923c" font-size="8" font-weight="bold" text-anchor="middle">BATTERY VOLTAGE SENSING DIVIDER (ADC0 / GP26)</text>
    <text x="295" y="270" fill="#cbd5e1" font-size="7">Vbat (7.4V - 11.1V) ───[ 200kΩ ]───┬───[ 100kΩ ]─── GND</text>
    <text x="555" y="270" fill="#38bdf8" font-size="7">└───► To RP2040 GP26 (Ratio = 3.0, Vadc = Vbat / 3)</text>
    <text x="295" y="285" fill="#94a3b8" font-size="6.8">Averages 32 oversampled 12-bit ADC readings; triggers soft-warning at 7.0V (2S) / 10.5V (3S)</text>

    <!-- PAN TILT GIMBAL INTERFACE -->
    <rect x="280" y="305" width="575" height="90" rx="5" fill="#1e1e24" stroke="#c084fc" stroke-width="1.2"/>
    <text x="285" y="318" fill="#c084fc" font-size="9" font-weight="bold">PAN-TILT GIMBAL SERVOS (MG90S) & SENSOR MOUNT INTERFACE</text>
    <text x="285" y="338" fill="#cbd5e1" font-size="7.5">Pan Servo: GP4 (50Hz PWM) | Tilt Servo: GP5 (50Hz PWM) • Power from Buck #2 (5V Motor Bus)</text>
    <text x="285" y="355" fill="#cbd5e1" font-size="7.5">Pan-Tilt Gimbal Bracket carries Arducam IMX519 co-axially with 5th VL53L0X ToF laser sensor (Addr 0x35)</text>
    <text x="285" y="372" fill="#38bdf8" font-size="7.5">Enables active optical depth confirmation along the camera optical axis for 3D obstacle projection</text>
    <text x="285" y="388" fill="#34d399" font-size="7">Servo power is fully isolated from 3.3V logic rail to prevent back-EMF twitch resets</text>
  </svg>
  <div class="schematic-caption">
    <strong>Bus Interconnect Summary:</strong> All 7 devices on I2C1 operate concurrently without conflict. The 1kΩ/2kΩ ultrasonic dividers drop 5V echo pulses to a compliant 3.33V level. The 200kΩ/100kΩ battery divider scales up to 12.6V battery peaks safely into the 3.3V ADC range.
  </div>
</div>
""")

        # PAGE 13: SCHEMATIC 3 - SBC & AUDIO / WIRELESS
        f.write("""
<!-- ========================================================================= -->
<!-- PAGE 13: ELECTRICAL SCHEMATIC 3 - SBC & AUDIO / WIRELESS -->
<!-- ========================================================================= -->
<div class="page-break"></div>

<h2>11. Companion SBC, Audio & Wireless Bridge Schematics</h2>

<div class="schematic-container">
  <div class="schematic-header">
    <span>SCHEMATIC 3: RASPBERRY PI 3B+ AUDIO/VISION & ESP32-C3 LED BRIDGE</span>
    <span class="badge badge-purple">I2S AUDIO + CSI + WS2812</span>
  </div>
  <svg viewBox="0 0 880 430" width="100%" height="275" style="background:#090d16; border-radius:4px; font-family:'JetBrains Mono',monospace;">
    <rect width="880" height="430" fill="#090d16" />

    <!-- RASPBERRY PI 3B+ 40-PIN HEADER BLOCK -->
    <rect x="25" y="35" width="240" height="360" rx="6" fill="#182234" stroke="#0284c7" stroke-width="2"/>
    <text x="145" y="60" fill="#38bdf8" font-size="11" font-weight="bold" text-anchor="middle">Raspberry Pi 3B+</text>
    <text x="145" y="78" fill="#94a3b8" font-size="7.5" text-anchor="middle">Autonomy SBC (BCM2837B0)</text>

    <g fill="#cbd5e1" font-size="7.5">
      <text x="35" y="105">Pin 1 [3V3 Power]</text><text x="255" y="105" text-anchor="end" fill="#facc15">────────► 3.3V</text>
      <text x="35" y="125">Pin 2 [5V Power]</text><text x="255" y="125" text-anchor="end" fill="#f87171">────────► 5.0V</text>
      <text x="35" y="145">Pin 6 [GND Ground]</text><text x="255" y="145" text-anchor="end" fill="#64748b">────────► 0V</text>
      <text x="35" y="168" fill="#34d399">Pin 12 [GPIO 18] (BCLK) ──► Shared Clock</text>
      <text x="35" y="188" fill="#34d399">Pin 35 [GPIO 19] (LRC) ──► Shared Frame</text>
      <text x="35" y="208">Pin 38 [GPIO 20] (DIN) ◄─── Mics SD (Capture)</text>
      <text x="35" y="228">Pin 40 [GPIO 21] (DOUT) ──► Amp DIN (Playback)</text>
      <text x="35" y="250" fill="#38bdf8">15-Pin FPC Ribbon ───────► Arducam IMX519</text>
    </g>

    <!-- FULL DUPLEX I2S BUS BLOCK -->
    <rect x="290" y="40" width="270" height="230" rx="6" fill="#1e1e24" stroke="#a855f7" stroke-width="1.5"/>
    <text x="425" y="65" fill="#c084fc" font-size="9.5" font-weight="bold" text-anchor="middle">FULL-DUPLEX I2S AUDIO BUS</text>

    <rect x="305" y="85" width="240" height="65" rx="4" fill="#0f172a" stroke="#10b981" stroke-width="1"/>
    <text x="425" y="103" fill="#34d399" font-size="8" font-weight="bold" text-anchor="middle">2x INMP441 STEREO MICS</text>
    <text x="315" y="120" fill="#cbd5e1" font-size="7">Mic L: L/R Pin tied to GND  ──► Left Channel</text>
    <text x="315" y="135" fill="#cbd5e1" font-size="7">Mic R: L/R Pin tied to 3.3V ──► Right Channel</text>

    <rect x="305" y="160" width="240" height="65" rx="4" fill="#0f172a" stroke="#f59e0b" stroke-width="1"/>
    <text x="425" y="178" fill="#facc15" font-size="8" font-weight="bold" text-anchor="middle">MAX98357A I2S 3.2W DAC / AMP</text>
    <text x="315" y="195" fill="#cbd5e1" font-size="7">BCLK: Pin 12 | LRC: Pin 35 | DIN: Pin 40</text>
    <text x="315" y="210" fill="#cbd5e1" font-size="7">Drives 4Ω 3W Cavity Speaker (Xiaozhi Voice)</text>
    <text x="315" y="240" fill="#94a3b8" font-size="6.5">Full-Duplex: Simultaneous Capture & Voice Playback</text>

    <!-- ARDUCAM IMX519 BLOCK -->
    <rect x="590" y="40" width="260" height="110" rx="6" fill="#1e1e24" stroke="#38bdf8" stroke-width="1.5"/>
    <text x="720" y="65" fill="#38bdf8" font-size="9.5" font-weight="bold" text-anchor="middle">ARDUCAM IMX519 16MP CAMERA</text>
    <text x="605" y="85" fill="#cbd5e1" font-size="7">15-Pin 1mm Pitch MIPI CSI-2 Ribbon Cable</text>
    <text x="605" y="100" fill="#cbd5e1" font-size="7">Contacts facing HDMI Port on Raspberry Pi 3B+</text>
    <text x="605" y="115" fill="#34d399" font-size="7">Motorized Voice-Coil VCM Autofocus (PDAF)</text>
    <text x="605" y="130" fill="#94a3b8" font-size="6.8">Streams snapshot JPEG frames at 80ms to WebGL</text>

    <!-- ESP32-C3 SUPERMINI & 74AHCT125 LED SHIFTER BLOCK -->
    <rect x="290" y="285" width="560" height="110" rx="6" fill="#1e1e24" stroke="#eab308" stroke-width="1.5"/>
    <text x="570" y="308" fill="#facc15" font-size="9.5" font-weight="bold" text-anchor="middle">ESP32-C3 SUPERMINI & 74AHCT125 LEVEL SHIFTER TO 40-LED WS2812 RING</text>

    <rect x="305" y="325" width="130" height="55" rx="4" fill="#0f172a" stroke="#a855f7" stroke-width="1"/>
    <text x="370" y="345" fill="#c084fc" font-size="8" font-weight="bold" text-anchor="middle">ESP32-C3</text>
    <text x="370" y="362" fill="#cbd5e1" font-size="7" text-anchor="middle">GPIO 5 (3.3V Data)</text>

    <path d="M 435 352 L 485 352" stroke="#facc15" stroke-width="2" fill="none"/>
    <text x="460" y="345" fill="#facc15" font-size="6" text-anchor="middle">3.3V Signal</text>

    <rect x="485" y="325" width="160" height="55" rx="4" fill="#0f172a" stroke="#eab308" stroke-width="1"/>
    <text x="565" y="342" fill="#facc15" font-size="8" font-weight="bold" text-anchor="middle">74AHCT125 SHIFTER</text>
    <text x="565" y="358" fill="#cbd5e1" font-size="6.8" text-anchor="middle">VCC = 5V | 1/OE = GND</text>
    <text x="565" y="372" fill="#94a3b8" font-size="6.5" text-anchor="middle">3.3V -> 5.0V Buffer + 330Ω</text>

    <path d="M 645 352 L 695 352" stroke="#34d399" stroke-width="2" fill="none"/>
    <text x="670" y="345" fill="#34d399" font-size="6" text-anchor="middle">5.0V Clean</text>

    <rect x="695" y="325" width="140" height="55" rx="4" fill="#0f172a" stroke="#10b981" stroke-width="1"/>
    <text x="765" y="345" fill="#34d399" font-size="8" font-weight="bold" text-anchor="middle">40-LED WS2812</text>
    <text x="765" y="362" fill="#cbd5e1" font-size="7" text-anchor="middle">Chassis Perimeter Ring</text>
  </svg>
  <div class="schematic-caption">
    <strong>Audio & Visual Interconnect Summary:</strong> Hardware full-duplex I2S operates on the Raspberry Pi 3B+ using shared BCLK (GPIO 18) and LRC (GPIO 19), allowing simultaneous microphone capture and voice synthesis playback without bus collisions. The 74AHCT125 buffers the ESP32-C3 3.3V signal to drive the WS2812 ring cleanly.
  </div>
</div>
""")

        # PAGE 14: SCHEMATIC 4 - OPTION B 3-MIC ACOUSTIC ARRAY
        f.write("""
<!-- ========================================================================= -->
<!-- PAGE 14: ELECTRICAL SCHEMATIC 4 - OPTION B 3-MIC ACOUSTIC ARRAY -->
<!-- ========================================================================= -->
<div class="page-break"></div>

<h2>12. Option B 3-Microphone Acoustic Array Schematics</h2>

<div class="schematic-container">
  <div class="schematic-header">
    <span>SCHEMATIC 4: OPTION B 3-MIC TRIANGULAR MAST ARRAY & PIO I2S ENGINE</span>
    <span class="badge badge-purple">TDOA GCC-PHAT DOA</span>
  </div>
  <svg viewBox="0 0 880 430" width="100%" height="275" style="background:#090d16; border-radius:4px; font-family:'JetBrains Mono',monospace;">
    <rect width="880" height="430" fill="#090d16" />

    <!-- EQUILATERAL TRIANGLE ARRAY ON LEFT -->
    <rect x="30" y="40" width="310" height="350" rx="6" fill="#182234" stroke="#a855f7" stroke-width="2"/>
    <text x="185" y="65" fill="#c084fc" font-size="10" font-weight="bold" text-anchor="middle">TRIANGULAR ACOUSTIC MAST GEOMETRY</text>
    <text x="185" y="82" fill="#94a3b8" font-size="7.5" text-anchor="middle">d = 5.5 cm Baseline • Elevated 18 cm on Silicone Bobbins</text>

    <!-- TRIANGLE GRAPHIC -->
    <polygon points="185,115 115,225 255,225" fill="#0f172a" stroke="#38bdf8" stroke-width="2"/>
    <circle cx="185" cy="115" r="16" fill="#2e1065" stroke="#facc15" stroke-width="2"/>
    <text x="185" y="119" fill="#facc15" font-size="8" font-weight="bold" text-anchor="middle">M1</text>

    <circle cx="115" cy="225" r="16" fill="#2e1065" stroke="#facc15" stroke-width="2"/>
    <text x="115" y="229" fill="#facc15" font-size="8" font-weight="bold" text-anchor="middle">M3</text>

    <circle cx="255" cy="225" r="16" fill="#2e1065" stroke="#facc15" stroke-width="2"/>
    <text x="255" y="229" fill="#facc15" font-size="8" font-weight="bold" text-anchor="middle">M2</text>

    <!-- ANGLE & PIN LABELS -->
    <text x="185" y="145" fill="#38bdf8" font-size="7" text-anchor="middle">Mic 1 (0° Front) L/R=GND</text>
    <text x="75" y="255" fill="#38bdf8" font-size="6.8">Mic 3 (+120° Rear-L) L/R=GND</text>
    <text x="295" y="255" fill="#38bdf8" font-size="6.8" text-anchor="end">Mic 2 (-120° Rear-R) L/R=3V3</text>

    <rect x="45" y="275" width="280" height="95" rx="4" fill="#0f172a" stroke="#334155" stroke-width="1"/>
    <text x="55" y="295" fill="#cbd5e1" font-size="7">• Mic 1 (Front): SD ──► RP2040 GP28 (Left Channel)</text>
    <text x="55" y="312" fill="#cbd5e1" font-size="7">• Mic 2 (Rear-R): SD ──► RP2040 GP28 (Right Channel)</text>
    <text x="55" y="329" fill="#cbd5e1" font-size="7">• Mic 3 (Rear-L): SD ──► RP2040 GP29 (Left Channel)</text>
    <text x="55" y="346" fill="#34d399" font-size="7">• All Mics: SCK ◄── GP4 | WS ◄── GP5</text>
    <text x="55" y="362" fill="#94a3b8" font-size="6.5">Gating: Audio Process Disables During Motor Slew</text>

    <!-- RP2040 PIO I2S CAPTURE ENGINE ON RIGHT -->
    <rect x="370" y="40" width="480" height="350" rx="6" fill="#182234" stroke="#10b981" stroke-width="2"/>
    <text x="610" y="65" fill="#34d399" font-size="10.5" font-weight="bold" text-anchor="middle">RP2040 Dual-Channel PIO I2S Capture Engine</text>

    <!-- PIO STATE MACHINES -->
    <rect x="390" y="85" width="215" height="120" rx="5" fill="#0f172a" stroke="#38bdf8" stroke-width="1.2"/>
    <text x="497" y="105" fill="#38bdf8" font-size="8.5" font-weight="bold" text-anchor="middle">PIO0 State Machine 0</text>
    <text x="405" y="125" fill="#cbd5e1" font-size="7">Pin GP28: Captures Mic 1 (L) & Mic 2 (R)</text>
    <text x="405" y="142" fill="#cbd5e1" font-size="7">Direct DMA Buffer Transfer</text>
    <text x="405" y="160" fill="#facc15" font-size="7">16.0 kHz Sample Clock (GP4)</text>
    <text x="405" y="178" fill="#94a3b8" font-size="6.8">Stereo Interleaved Frame</text>

    <rect x="620" y="85" width="215" height="120" rx="5" fill="#0f172a" stroke="#38bdf8" stroke-width="1.2"/>
    <text x="727" y="105" fill="#38bdf8" font-size="8.5" font-weight="bold" text-anchor="middle">PIO0 State Machine 1</text>
    <text x="635" y="125" fill="#cbd5e1" font-size="7">Pin GP29: Captures Mic 3 (L)</text>
    <text x="635" y="142" fill="#cbd5e1" font-size="7">Direct DMA Buffer Transfer</text>
    <text x="635" y="160" fill="#facc15" font-size="7">Synchronized with SM0 Clock</text>
    <text x="635" y="178" fill="#94a3b8" font-size="6.8">Single-Channel Monophonic</text>

    <!-- GCC-PHAT ALGORITHM BLOCK -->
    <rect x="390" y="220" width="445" height="155" rx="5" fill="#0f172a" stroke="#f59e0b" stroke-width="1.2"/>
    <text x="612" y="240" fill="#facc15" font-size="8.5" font-weight="bold" text-anchor="middle">GCC-PHAT Acoustic DOA Pipeline (RP2040 Core 1 / ROS 2)</text>
    <text x="405" y="260" fill="#cbd5e1" font-size="7">1. Tri-Channel Audio Sampling: Synchronized 512-sample PCM audio window</text>
    <text x="405" y="278" fill="#cbd5e1" font-size="7">2. FFT & Cross-Power Spectrum Phase Transform:</text>
    <text x="425" y="295" fill="#38bdf8" font-size="7">G_PHAT(f) = ( X_i(f) * X_j*(f) ) / | X_i(f) * X_j*(f) |</text>
    <text x="405" y="315" fill="#cbd5e1" font-size="7">3. Inverse FFT computes Time Difference of Arrival (TDOA) between mic pairs</text>
    <text x="405" y="333" fill="#cbd5e1" font-size="7">4. Triangulation resolves sound azimuth θ without front-back ambiguity</text>
    <text x="405" y="352" fill="#34d399" font-size="7">5. Autonomous Turn-to-Voice: Rover yaws holonomically to face speaking human</text>
  </svg>
  <div class="schematic-caption">
    <strong>Option B Array Advantages:</strong> The equilateral triangular array with $d = 5.5\text{ cm}$ provides 3 independent baseline pairs ($M_1-M_2$, $M_2-M_3$, $M_3-M_1$), eliminating acoustic mirror-reflection ambiguities inherent in linear 2-mic arrays. The silicone bobbins and elevated mast decouple structural motor harmonics.
  </div>
</div>
""")

        # PAGE 15: ASSEMBLY, WIRING CHECKLIST & VERIFICATION
        f.write("""
<!-- ========================================================================= -->
<!-- PAGE 15: ASSEMBLY, WIRING CHECKLIST & VERIFICATION -->
<!-- ========================================================================= -->
<div class="page-break"></div>

<h2>13. Bench Assembly, Wiring Checklist & Verification Protocols</h2>
<p>
  Pre-power electrical verification steps, automated firmware bring-up procedures, and hardware failsafe thresholds.
</p>

<h3>1. Pre-Power Electrical Verification Checklist</h3>
<table>
  <thead>
    <tr>
      <th style="width:120px;">Check Category</th>
      <th style="width:130px;">Test Points / Pins</th>
      <th style="width:110px;">Expected Value</th>
      <th style="width:70px;">Risk Level</th>
      <th>Corrective Action if Verification Fails</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><strong>GND Continuity</strong></td>
      <td>RP2040 GND to Pi 3B+ GND to C3 GND to Motor GND</td>
      <td>&lt; 0.3 Ω Resistance</td>
      <td><span class="badge badge-danger">FATAL</span></td>
      <td>Common star ground is missing. Tie all system grounds to the central star bus bar before powering.</td>
    </tr>
    <tr>
      <td><strong>Clean / Dirty Isolation</strong></td>
      <td>Buck #1 5V Rail to Buck #2 5V Rail</td>
      <td>&gt; 100 kΩ (Open)</td>
      <td><span class="badge badge-danger">FATAL</span></td>
      <td>Short circuit between clean logic and motor rail. Inspect buck converter outputs and trace shorts.</td>
    </tr>
    <tr>
      <td><strong>Logic Rail Protection</strong></td>
      <td>RP2040 3V3 Pin to System Ground</td>
      <td>&gt; 500 Ω (Unpowered)</td>
      <td><span class="badge badge-danger">FATAL</span></td>
      <td>Low-impedance short on 3.3V rail. Disconnect ToF sensors sequentially to isolate damaged sensor IC.</td>
    </tr>
    <tr>
      <td><strong>Ultrasonic Dividers</strong></td>
      <td>HC-SR04 Echo Pin to RP2040 GP20 / GP22</td>
      <td>3.33V (from 5V Echo)</td>
      <td><span class="badge badge-warning">HIGH</span></td>
      <td>Check 1kΩ (in-line) and 2kΩ (to GND) resistor values. Direct 5V echo pulse will permanently destroy RP2040 input.</td>
    </tr>
    <tr>
      <td><strong>Battery ADC Divider</strong></td>
      <td>Raw Battery (+) to RP2040 GP26 (ADC0)</td>
      <td>Vadc = Vbat / 3.0</td>
      <td><span class="badge badge-warning">HIGH</span></td>
      <td>Check 200kΩ (high-side) and 100kΩ (low-side) divider. Direct battery voltage (>3.6V) destroys RP2040 ADC0.</td>
    </tr>
    <tr>
      <td><strong>Level Shifter Rail</strong></td>
      <td>74AHCT125 VCC (Pin 14) and 1/OE (Pin 1)</td>
      <td>5.0V VCC, 0V (GND) on OE</td>
      <td><span class="badge badge-warning">HIGH</span></td>
      <td>Ensure 74AHCT125 is powered by 5.0V Clean Bus and output enables are tied to GND for active drive.</td>
    </tr>
    <tr>
      <td><strong>Motor Polarity Check</strong></td>
      <td>DRV8834 / DRV8833 OUT1..OUT4 to TT Motor Terminals</td>
      <td>Correct Forward Vector</td>
      <td><span class="badge badge-primary">MEDIUM</span></td>
      <td>If wheel spins backwards when commanding positive velocity, swap motor leads or invert pin definitions in <code>pins.h</code>.</td>
    </tr>
  </tbody>
</table>

<h3>2. Software Bring-Up & Peripheral Initialization Sequence</h3>
<pre>
[STEP 1: POWER ON]  Buck #1 boots (5.0V Clean) -> RP2040 boots -> LittleFS mounts -> Mutex locks initialize.
[STEP 2: I2C SCAN]  RP2040 asserts GP6, GP7, GP16, GP17, GP18 LOW (All 5 ToFs held in shutdown).
                    I2C1 bus initializes at 400kHz. Verifies MPU6050 (0x68) and MMC5603 (0x30).
[STEP 3: TOF BOOT]  Sequential XSHUT release:
                    -> GP6 HIGH:  FL ToF boots at 0x29 -> re-addressed to 0x31.
                    -> GP7 HIGH:  FR ToF boots at 0x29 -> re-addressed to 0x32.
                    -> GP16 HIGH: RL ToF boots at 0x29 -> re-addressed to 0x33.
                    -> GP17 HIGH: RR ToF boots at 0x29 -> re-addressed to 0x34.
                    -> GP18 HIGH: PT ToF boots at 0x29 -> re-addressed to 0x35.
[STEP 4: PWM INIT]  PWM slices 4, 5, 6, 7 initialize at 20kHz with 0% duty cycle.
[STEP 5: C3 BRIDGE] ESP32-C3 establishes ESP-NOW channel 1 -> initiates 921,600 baud UART0 handshake with RP2040.
[STEP 6: PI 3B+ SBC] Linux kernel boots -> ROS 2 Humble daemon launches -> Arducam CSI streaming begins on :8081.
</pre>

<h3>3. Low-Voltage & Brownout Cutoff Failsafes</h3>
<table>
  <thead>
    <tr>
      <th>Monitored Metric</th>
      <th>Threshold</th>
      <th>Hardware / Firmware Response</th>
      <th>Status LED Indication</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><strong>Battery Warning (2S)</strong></td>
      <td>$V_{bat} &lt; 7.0\text{ V}$ ($V_{cell} &lt; 3.5\text{ V}$)</td>
      <td>Telemetry warning broadcast to remote; throttles motor top speed to 60%</td>
      <td>Flashing Yellow (1Hz)</td>
    </tr>
    <tr>
      <td><strong>Battery Cutoff (2S)</strong></td>
      <td>$V_{bat} &lt; 6.4\text{ V}$ ($V_{cell} &lt; 3.2\text{ V}$)</td>
      <td>Emergency motor cutoff; all PWM slices forced to 0; prevents LiPo cell damage</td>
      <td>Solid Crimson Red</td>
    </tr>
    <tr>
      <td><strong>Battery Warning (3S)</strong></td>
      <td>$V_{bat} &lt; 10.5\text{ V}$ ($V_{cell} &lt; 3.5\text{ V}$)</td>
      <td>Telemetry warning broadcast to remote; throttles motor top speed to 60%</td>
      <td>Flashing Yellow (1Hz)</td>
    </tr>
    <tr>
      <td><strong>Battery Cutoff (3S)</strong></td>
      <td>$V_{bat} &lt; 9.6\text{ V}$ ($V_{cell} &lt; 3.2\text{ V}$)</td>
      <td>Emergency motor cutoff; all PWM slices forced to 0; prevents LiPo cell damage</td>
      <td>Solid Crimson Red</td>
    </tr>
    <tr>
      <td><strong>Front Radar E-Stop</strong></td>
      <td>HLK-LD2402 GP27 == HIGH</td>
      <td>Immediate hardware brake interrupt; disables motor PWM in &lt; 15ms</td>
      <td>Rapid Strobe White/Red</td>
    </tr>
    <tr>
      <td><strong>ESP-NOW Watchdog</strong></td>
      <td>Packet timeout &gt; 250 ms</td>
      <td>Deadman failsafe engages; rover stops motion immediately if control link drops</td>
      <td>Breathing Amber</td>
    </tr>
  </tbody>
</table>

</body>
</html>
""")
    print("Template successfully written to:", OUTPUT_FILE)

if __name__ == "__main__":
    make_template()
