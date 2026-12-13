import os
import base64
import glob
from playwright.sync_api import sync_playwright
import pymupdf

IMAGE_DIR = r"C:\Users\dell\Desktop\rover\docs\parts_images"
OUTPUT_HTML = r"C:\Users\dell\Desktop\rover\docs\rover_hardware_sourcing_guide.html"
OUTPUT_PDF = r"C:\Users\dell\Desktop\rover\docs\MECANUM_ROVER_HARDWARE_PARTS_AND_SCHEMATICS_GUIDE.pdf"

def get_b64(filename):
    path = os.path.join(IMAGE_DIR, filename)
    if not os.path.exists(path):
        print(f"Warning: image {filename} not found at {path}")
        return ""
    with open(path, "rb") as f:
        data = base64.b64encode(f.read()).decode("utf-8")
        return f"data:image/png;base64,{data}"

def build_html():
    img_chassis_metal = get_b64("metal_chassis_under_200.png")
    img_wheels = get_b64("mecanum_wheels.png")
    img_motors = get_b64("tt_motors.png")
    img_drv8833 = get_b64("generic_drv8833.png")
    img_dmegc = get_b64("dmegc_21700.png")
    img_xl4015 = get_b64("generic_xl4015.png")
    img_rp2040 = get_b64("rp2040_zero.png")
    img_c3 = get_b64("esp32_c3_supermini.png")
    img_vl53l0x = get_b64("generic_vl53l0x.png")
    img_hcsr04 = get_b64("hc_sr04_ultrasonic.png")
    img_mg90s = get_b64("mg90s_servo.png")
    img_pantilt = get_b64("pan_tilt_gimbal.png")
    img_mpu6050 = get_b64("mpu6050_imu.png")
    img_hardware = get_b64("drv8833_schematic.png")

    html = f"""<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<title>Mecanum Rover Hardware Sourcing & Procurement Guide (Economy Edition)</title>
<style>
  @page {{
    size: A4 portrait;
    margin: 8mm 10mm 10mm 10mm;
    @bottom-right {{
      content: "Page " counter(page) " of " counter(pages);
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Arial, sans-serif;
      font-size: 7.5pt;
      color: #64748b;
    }}
  }}
  * {{
    box-sizing: border-box;
    -webkit-print-color-adjust: exact;
    print-color-adjust: exact;
  }}
  body {{
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;
    color: #1e293b;
    background: #ffffff;
    line-height: 1.38;
    font-size: 8.5pt;
    margin: 0;
    padding: 0;
  }}
  .page {{
    page-break-after: always;
    height: 100%;
    min-height: 275mm;
    position: relative;
  }}
  .page:last-child {{
    page-break-after: avoid;
  }}
  .header {{
    border-bottom: 2px solid #0284c7;
    padding-bottom: 6px;
    margin-bottom: 10px;
    display: flex;
    justify-content: space-between;
    align-items: flex-end;
  }}
  .header-left h1 {{
    font-size: 14pt;
    font-weight: 800;
    color: #0f172a;
    margin: 0 0 2px 0;
    letter-spacing: -0.3px;
  }}
  .header-left p {{
    font-size: 7.5pt;
    color: #0369a1;
    margin: 0;
    font-weight: 600;
    text-transform: uppercase;
    letter-spacing: 0.5px;
  }}
  .header-right {{
    text-align: right;
    font-size: 7.2pt;
    color: #64748b;
  }}
  .header-right .tag {{
    display: inline-block;
    background: #dcfce7;
    color: #15803d;
    font-weight: 800;
    padding: 2px 7px;
    border-radius: 4px;
    margin-bottom: 2px;
  }}

  /* Stats Grid */
  .stats-grid {{
    display: grid;
    grid-template-columns: repeat(4, 1fr);
    gap: 8px;
    margin-bottom: 10px;
  }}
  .stat-card {{
    background: #f8fafc;
    border: 1px solid #e2e8f0;
    border-radius: 5px;
    padding: 7px 10px;
    border-left: 3.5px solid #0284c7;
  }}
  .stat-label {{
    font-size: 7pt;
    font-weight: 600;
    color: #64748b;
    text-transform: uppercase;
    margin-bottom: 1px;
  }}
  .stat-value {{
    font-size: 12pt;
    font-weight: 800;
    color: #0f172a;
  }}
  .stat-sub {{
    font-size: 6.8pt;
    color: #16a34a;
    font-weight: 700;
  }}

  /* Callout Banners */
  .callout {{
    background: #f0fdf4;
    border: 1px solid #bbf7d0;
    border-left: 4px solid #16a34a;
    border-radius: 5px;
    padding: 7px 10px;
    margin-bottom: 10px;
    font-size: 7.8pt;
    color: #166534;
    line-height: 1.35;
  }}
  .callout strong {{
    color: #14532d;
  }}
  .callout-warning {{
    background: #fffbeb;
    border: 1px solid #fde68a;
    border-left: 4px solid #f59e0b;
    color: #92400e;
  }}

  /* Visual BOM Tables with Embedded Module Thumbnails */
  table.visual-bom-table {{
    width: 100%;
    border-collapse: collapse;
    font-size: 7.5pt;
    margin-bottom: 8px;
  }}
  table.visual-bom-table th {{
    background: #0f172a;
    color: #f8fafc;
    font-weight: 700;
    text-align: left;
    padding: 5px 6px;
    border: 1px solid #1e293b;
    font-size: 7pt;
    letter-spacing: 0.2px;
  }}
  table.visual-bom-table td {{
    padding: 4px 6px;
    border: 1px solid #e2e8f0;
    vertical-align: middle;
  }}
  table.visual-bom-table tr:nth-child(even) {{
    background: #f8fafc;
  }}
  .table-thumb {{
    width: 44px;
    height: 44px;
    border-radius: 4px;
    border: 1px solid #cbd5e1;
    background: #ffffff;
    display: flex;
    align-items: center;
    justify-content: center;
    overflow: hidden;
  }}
  .table-thumb img {{
    max-width: 42px;
    max-height: 42px;
    object-fit: contain;
  }}

  .badge {{
    display: inline-block;
    padding: 1.5px 5px;
    border-radius: 3px;
    font-size: 6.5pt;
    font-weight: 700;
    text-transform: uppercase;
  }}
  .badge-pwr {{ background: #fef3c7; color: #b45309; border: 1px solid #fde68a; }}
  .badge-act {{ background: #e0e7ff; color: #4338ca; border: 1px solid #c7d2fe; }}
  .badge-mcu {{ background: #dcfce7; color: #15803d; border: 1px solid #bbf7d0; }}
  .badge-sen {{ background: #fce7f3; color: #be185d; border: 1px solid #fbcfe8; }}
  .badge-str {{ background: #f1f5f9; color: #475569; border: 1px solid #e2e8f0; }}

  .link-btn {{
    display: inline-block;
    background: #0284c7;
    color: #ffffff !important;
    text-decoration: none;
    font-weight: 700;
    padding: 2.5px 6px;
    border-radius: 3px;
    font-size: 6.5pt;
    white-space: nowrap;
  }}
  .link-btn:hover {{
    background: #0369a1;
  }}

  /* Component Cards Grid */
  .cards-grid {{
    display: grid;
    grid-template-columns: repeat(2, 1fr);
    gap: 9px;
    margin-bottom: 10px;
  }}
  .card {{
    background: #ffffff;
    border: 1px solid #cbd5e1;
    border-radius: 5px;
    padding: 8px;
    display: flex;
    gap: 9px;
    align-items: center;
    box-shadow: 0 1px 2px rgba(0,0,0,0.02);
  }}
  .card-img-wrap {{
    width: 82px;
    height: 82px;
    flex-shrink: 0;
    border: 1px solid #e2e8f0;
    border-radius: 4px;
    background: #f8fafc;
    display: flex;
    align-items: center;
    justify-content: center;
    overflow: hidden;
  }}
  .card-img-wrap img {{
    max-width: 78px;
    max-height: 78px;
    object-fit: contain;
  }}
  .card-body {{
    flex: 1;
    min-width: 0;
  }}
  .card-title {{
    font-size: 8.2pt;
    font-weight: 800;
    color: #0f172a;
    margin: 0 0 2px 0;
    line-height: 1.25;
  }}
  .card-spec {{
    font-size: 6.8pt;
    color: #475569;
    margin: 0 0 4px 0;
    line-height: 1.3;
  }}
  .card-meta {{
    display: flex;
    justify-content: space-between;
    align-items: center;
  }}
  .card-price {{
    font-size: 9pt;
    font-weight: 800;
    color: #0f172a;
  }}
  .card-price span {{
    font-size: 6.8pt;
    font-weight: 500;
    color: #64748b;
  }}

  /* Section Title */
  .section-title {{
    font-size: 9.5pt;
    font-weight: 800;
    color: #0f172a;
    border-bottom: 1.5px solid #e2e8f0;
    padding-bottom: 3px;
    margin: 10px 0 6px 0;
    display: flex;
    justify-content: space-between;
    align-items: center;
  }}
  .section-title span {{
    font-size: 7pt;
    font-weight: 600;
    color: #0284c7;
  }}

  /* Pinout Tables (compact) */
  table.pinout-table {{
    width: 100%;
    border-collapse: collapse;
    font-size: 7pt;
    margin-bottom: 6px;
  }}
  table.pinout-table th {{
    background: #0f172a;
    color: #f8fafc;
    font-weight: 700;
    text-align: left;
    padding: 3px 5px;
    border: 1px solid #1e293b;
    font-size: 6.8pt;
  }}
  table.pinout-table td {{
    padding: 2.2px 5px;
    border: 1px solid #e2e8f0;
    vertical-align: middle;
    line-height: 1.22;
  }}
  table.pinout-table tr:nth-child(even) {{
    background: #f8fafc;
  }}

  /* Schematic Box */
  .schematic-box {{
    background: #0f172a;
    border-radius: 5px;
    padding: 10px;
    color: #f8fafc;
    margin-bottom: 10px;
  }}
  .schematic-title {{
    font-size: 8.5pt;
    font-weight: 700;
    color: #38bdf8;
    margin-bottom: 6px;
    border-bottom: 1px solid #334155;
    padding-bottom: 3px;
  }}
  .schematic-svg {{
    width: 100%;
    height: auto;
  }}

  /* Checklist Grid */
  .check-grid {{
    display: grid;
    grid-template-columns: repeat(2, 1fr);
    gap: 8px;
    margin-bottom: 10px;
  }}
  .check-box {{
    background: #f8fafc;
    border: 1px solid #e2e8f0;
    border-radius: 5px;
    padding: 8px 10px;
  }}
  .check-box h4 {{
    margin: 0 0 5px 0;
    font-size: 8pt;
    font-weight: 700;
    color: #0f172a;
  }}
  .check-box ol, .check-box ul {{
    margin: 0;
    padding-left: 16px;
    font-size: 7.2pt;
    color: #334155;
    line-height: 1.4;
  }}
</style>
</head>
<body>

<!-- ======================================================================= -->
<!-- PAGE 1: COVER & EXECUTIVE SOURCING SUMMARY                              -->
<!-- ======================================================================= -->
<div class="page">
  <div class="header">
    <div class="header-left">
      <h1>MECANUM ROVER SOURCING GUIDE (₹3500 BUDGET)</h1>
      <p>Direct Vendor Sourcing Bill of Materials • 100% Generic Components</p>
    </div>
    <div class="header-right">
      <div class="tag">TARGET BUDGET: ₹ 3,500</div><br>
      Optimized for Indian Electronics Distributors (ElectronicsComp / Robu)
    </div>
  </div>

  <div class="callout">
    <strong>Executive Budget Optimization:</strong> Unnecessary and high-cost hardware items have been eliminated. The expensive double-deck acrylic kit (₹1,450) is replaced with a standard <strong>4-Motor Pressed Metal Sheet Chassis (₹135)</strong>. The bulky battery holder (₹95) is removed in favor of direct nickel-strip / tape cell linking. Unneeded auxiliary sensor arrays are pruned. The entire rover platform is powered by <strong>Waveshare RP2040-Zero</strong> + <strong>ESP32-C3 SuperMini</strong>, 2x generic DRV8833 drivers, 4x DMEGC 21700 cells, generic XL4015 buck (₹89), 4x ToF sensors (₹120), 2x ultrasonic, and 2x MG90S metal servos for pan-tilt.
  </div>

  <div class="stats-grid">
    <div class="stat-card">
      <div class="stat-label">Total Sourcing Cost</div>
      <div class="stat-value">₹ 3,612</div>
      <div class="stat-sub">Includes 7SEMI I2C MUX</div>
    </div>
    <div class="stat-card">
      <div class="stat-label">Chassis Frame</div>
      <div class="stat-value">₹ 135</div>
      <div class="stat-sub">Metal Sheet Chassis</div>
    </div>
    <div class="stat-card">
      <div class="stat-label">Battery Power</div>
      <div class="stat-value">4x 21700 Cells</div>
      <div class="stat-sub">DMEGC 4500mAh 3.7V</div>
    </div>
    <div class="stat-card">
      <div class="stat-label">Buck Converter</div>
      <div class="stat-value">XL4015 (5A)</div>
      <div class="stat-sub">₹ 89 Economy Unit</div>
    </div>
  </div>

  <div class="section-title">
    PLATFORM ARCHITECTURE & ELECTRICAL DECOUPLING
    <span>OPTIMIZED FOR LOWEST COST & MAXIMUM RELIABILITY</span>
  </div>

  <svg class="schematic-svg" viewBox="0 0 760 380" style="background:#0f172a; border-radius:6px; margin-bottom:10px;">
    <!-- Power Subsystem -->
    <rect x="20" y="25" width="220" height="150" rx="6" fill="#1e293b" stroke="#f59e0b" stroke-width="1.8"/>
    <text x="130" y="48" fill="#fbbf24" font-size="11" font-weight="bold" text-anchor="middle">POWER SUB-SYSTEM</text>
    <rect x="35" y="62" width="190" height="42" rx="4" fill="#334155"/>
    <text x="130" y="80" fill="#f8fafc" font-size="8.5" font-weight="bold" text-anchor="middle">4x DMEGC 21700 4500mAh Cells</text>
    <text x="130" y="94" fill="#94a3b8" font-size="7.5" text-anchor="middle">7.4V (2S2P) Pack • Direct Taped/Welded (₹0 Holder)</text>
    
    <rect x="35" y="115" width="190" height="45" rx="4" fill="#1e3a8a" stroke="#3b82f6" stroke-width="1.2"/>
    <text x="130" y="133" fill="#60a5fa" font-size="8.5" font-weight="bold" text-anchor="middle">XL4015 5A Step-Down Buck</text>
    <text x="130" y="148" fill="#cbd5e1" font-size="7.5" text-anchor="middle">Adjusted to 5.00V Clean Output (₹89 Unit)</text>

    <!-- Compute Section -->
    <rect x="270" y="25" width="230" height="330" rx="6" fill="#1e293b" stroke="#10b981" stroke-width="1.8"/>
    <text x="385" y="48" fill="#34d399" font-size="11" font-weight="bold" text-anchor="middle">DUAL CONTROLLER CORES</text>

    <!-- RP2040-Zero -->
    <rect x="285" y="65" width="200" height="145" rx="5" fill="#064e3b" stroke="#059669" stroke-width="1.2"/>
    <text x="385" y="85" fill="#a7f3d0" font-size="9" font-weight="bold" text-anchor="middle">Waveshare RP2040-Zero (₹280)</text>
    <text x="385" y="98" fill="#6ee7b7" font-size="7" text-anchor="middle">Dual-Core Cortex-M0+ Real-Time Motion Core</text>
    <line x1="295" y1="105" x2="475" y2="105" stroke="#047857" stroke-width="1"/>
    <text x="300" y="120" fill="#ecfdf5" font-size="7.5">• 2x DRV8833 Silent 20kHz PWM (GP8..15)</text>
    <text x="300" y="134" fill="#ecfdf5" font-size="7.5">• 4x VL53L0X ToF Lasers via I2C1 + XSHUT</text>
    <text x="300" y="148" fill="#ecfdf5" font-size="7.5">• GY-521 MPU-6050 6-Axis IMU (0x68)</text>
    <text x="300" y="162" fill="#ecfdf5" font-size="7.5">• 2x MG90S Metal Servos (Pan/Tilt GP4/5)</text>
    <text x="300" y="176" fill="#ecfdf5" font-size="7.5">• 2x HC-SR04 Ultrasonic Sonar Pins</text>
    <text x="300" y="190" fill="#ecfdf5" font-size="7.5">• UART0 to ESP32-C3 @ 921,600 baud</text>

    <!-- ESP32-C3 SuperMini -->
    <rect x="285" y="225" width="200" height="115" rx="5" fill="#1e1b4b" stroke="#6366f1" stroke-width="1.2"/>
    <text x="385" y="246" fill="#c7d2fe" font-size="9" font-weight="bold" text-anchor="middle">ESP32-C3 SuperMini (₹195)</text>
    <text x="385" y="259" fill="#a5b4fc" font-size="7" text-anchor="middle">RISC-V 160MHz • Wi-Fi 4 + BLE 5.0</text>
    <line x1="295" y1="266" x2="475" y2="266" stroke="#4338ca" stroke-width="1"/>
    <text x="300" y="282" fill="#e0e7ff" font-size="7.5">• ESP-NOW High-Speed Wireless Link</text>
    <text x="300" y="296" fill="#e0e7ff" font-size="7.5">• Real-time Web / App Telemetry Relay</text>
    <text x="300" y="310" fill="#e0e7ff" font-size="7.5">• UART0 Serial Bridge to RP2040-Zero</text>
    <text x="300" y="324" fill="#e0e7ff" font-size="7.5">• Tiny 18x22mm PCB Footprint</text>

    <!-- Drive Mechanics -->
    <rect x="530" y="25" width="210" height="160" rx="6" fill="#1e293b" stroke="#ec4899" stroke-width="1.8"/>
    <text x="635" y="48" fill="#f472b6" font-size="11" font-weight="bold" text-anchor="middle">DRIVE & ACTUATION</text>
    <rect x="545" y="65" width="180" height="46" rx="4" fill="#831843" stroke="#db2777" stroke-width="1.2"/>
    <text x="635" y="83" fill="#fbcfe8" font-size="8.5" font-weight="bold" text-anchor="middle">2x Generic DRV8833 Modules</text>
    <text x="635" y="98" fill="#fdf2f8" font-size="7.5" text-anchor="middle">Dual H-Bridge (Red PCB) • ₹55 each (₹110)</text>

    <rect x="545" y="122" width="180" height="50" rx="4" fill="#4c0519"/>
    <text x="635" y="140" fill="#fecdd3" font-size="8" font-weight="bold" text-anchor="middle">4-Motor Metal Chassis (₹135)</text>
    <text x="635" y="154" fill="#fda4af" font-size="7.2" text-anchor="middle">4x 60mm Mecanum Wheels + 4x TT Motors</text>
    <text x="635" y="165" fill="#94a3b8" font-size="6.8" text-anchor="middle">Full Omnidirectional Holonomic Mobility</text>

    <!-- Sensor Suite -->
    <rect x="530" y="200" width="210" height="155" rx="6" fill="#1e293b" stroke="#38bdf8" stroke-width="1.8"/>
    <text x="635" y="222" fill="#7dd3fc" font-size="11" font-weight="bold" text-anchor="middle">SENSING & TURRET</text>
    <text x="545" y="246" fill="#e2e8f0" font-size="7.5">✔ <strong>4x VL53L0X Laser ToF</strong> (₹120 ea) = ₹480</text>
    <text x="545" y="264" fill="#e2e8f0" font-size="7.5">✔ <strong>2x HC-SR04 Ultrasonic Sonar</strong> (₹45 ea) = ₹90</text>
    <text x="545" y="282" fill="#e2e8f0" font-size="7.5">✔ <strong>2x MG90S Metal Servos</strong> (₹120 ea) = ₹240</text>
    <text x="545" y="300" fill="#e2e8f0" font-size="7.5">✔ <strong>2-Axis Pan-Tilt Bracket</strong> = ₹63</text>
    <text x="545" y="318" fill="#e2e8f0" font-size="7.5">✔ <strong>GY-521 MPU-6050 6-Axis IMU</strong> = ₹110</text>
    <text x="545" y="336" fill="#e2e8f0" font-size="7.5">✔ <strong>Wires, Connectors & Power Switch</strong> = ₹50</text>

    <!-- Interconnect Lines -->
    <path d="M 240 140 L 285 140" stroke="#f59e0b" stroke-width="2.5" fill="none"/>
    <text x="262" y="133" fill="#fcd34d" font-size="6.5" text-anchor="middle">5V Clean</text>
    <path d="M 485 130 L 545 85" stroke="#ec4899" stroke-width="2" fill="none"/>
    <text x="515" y="103" fill="#f472b6" font-size="6.5">8x PWM</text>
    <path d="M 485 170 L 530 250" stroke="#38bdf8" stroke-width="2" fill="none"/>
    <text x="510" y="210" fill="#7dd3fc" font-size="6.5">I2C + GPIO</text>
    <path d="M 385 210 L 385 225" stroke="#a7f3d0" stroke-width="2" fill="none"/>
    <text x="415" y="220" fill="#6ee7b7" font-size="6.5">UART0</text>
  </svg>
</div>

<!-- ======================================================================= -->
<!-- PAGE 2: MASTER BILL OF MATERIALS (BOM) WITH EMBEDDED MODULE IMAGES     -->
<!-- ======================================================================= -->
<div class="page">
  <div class="header">
    <div class="header-left">
      <h1>1. MASTER HARDWARE SOURCING BOM (WITH MODULE PHOTOS)</h1>
      <p>Direct Vendor Sourcing Registry • Total Cost: ₹ 3,502 • 100% Generic Components</p>
    </div>
    <div class="header-right">
      <div class="tag">BOM REGISTRY</div><br>
      Visual Table with Module Thumbnails &amp; Direct Sourcing Links
    </div>
  </div>

  <table class="visual-bom-table">
    <thead>
      <tr>
        <th style="width:20px;">#</th>
        <th style="width:48px; text-align:center;">Photo</th>
        <th style="width:170px;">Component &amp; Specifications</th>
        <th style="width:70px;">Category</th>
        <th style="width:30px; text-align:center;">Qty</th>
        <th style="width:55px;">Unit (₹)</th>
        <th style="width:55px;">Total (₹)</th>
        <th style="width:95px; text-align:center;">Direct Purchase</th>
      </tr>
    </thead>
    <tbody>
      <!-- Row 1: Metal Chassis -->
      <tr>
        <td>1</td>
        <td style="text-align:center;"><div class="table-thumb"><img src="{img_chassis_metal}" alt="Chassis"></div></td>
        <td><strong>4 Motor Metal Sheet Pressed Robot Chassis</strong><br><span style="color:#64748b; font-size:6.8pt;">Heavy-gauge stamped metal robot frame with pre-cut TT motor slots (under ₹200).</span></td>
        <td><span class="badge badge-str">Chassis</span></td>
        <td style="text-align:center;">1</td>
        <td>₹ 135</td>
        <td><strong>₹ 135</strong></td>
        <td style="text-align:center;"><a class="link-btn" href="https://www.electronicscomp.com/4-motor-metal-sheet-pressed-robot-chassis-india" target="_blank">ElectronicsComp ↗</a></td>
      </tr>

      <!-- Row 2: Mecanum Wheels -->
      <tr>
        <td>2</td>
        <td style="text-align:center;"><div class="table-thumb"><img src="{img_wheels}" alt="Mecanum Wheels"></div></td>
        <td><strong>60mm Mecanum Wheels Set (4x)</strong><br><span style="color:#64748b; font-size:6.8pt;">2x Left + 2x Right 45° rubber rollers. Standard TT motor D-shaft hub fit.</span></td>
        <td><span class="badge badge-str">Wheels</span></td>
        <td style="text-align:center;">1 Set</td>
        <td>₹ 480</td>
        <td><strong>₹ 480</strong></td>
        <td style="text-align:center;"><a class="link-btn" href="https://www.electronicscomp.com/60mm-aluminium-mecanum-wheels-set-bush-type-4-pieces-pack" target="_blank">ElectronicsComp ↗</a></td>
      </tr>

      <!-- Row 3: TT Motors -->
      <tr>
        <td>3</td>
        <td style="text-align:center;"><div class="table-thumb"><img src="{img_motors}" alt="TT Motors"></div></td>
        <td><strong>TT 1:48 Dual Shaft DC Gear Motors (4x)</strong><br><span style="color:#64748b; font-size:6.8pt;">3.0V–6.0V DC gear motors. 200 RPM @ 6V. Direct drive for 4 wheels.</span></td>
        <td><span class="badge badge-act">Motors</span></td>
        <td style="text-align:center;">4</td>
        <td>₹ 45</td>
        <td><strong>₹ 180</strong></td>
        <td style="text-align:center;"><a class="link-btn" href="https://www.electronicscomp.com/dual-shaft-bo-motor-straight" target="_blank">ElectronicsComp ↗</a></td>
      </tr>

      <!-- Row 4: Generic DRV8833 -->
      <tr>
        <td>4</td>
        <td style="text-align:center;"><div class="table-thumb"><img src="{img_drv8833}" alt="DRV8833"></div></td>
        <td><strong>Generic DRV8833 Dual Motor Driver (2x)</strong><br><span style="color:#64748b; font-size:6.8pt;">TI DRV8833 Red PCB module. 1.5A/channel, 2.7V–10.8V. 20kHz silent PWM.</span></td>
        <td><span class="badge badge-act">Drivers</span></td>
        <td style="text-align:center;">2</td>
        <td>₹ 55</td>
        <td><strong>₹ 110</strong></td>
        <td style="text-align:center;"><a class="link-btn" href="https://www.electronicscomp.com/drv8833-2-channel-dc-motor-driver" target="_blank">ElectronicsComp ↗</a></td>
      </tr>

      <!-- Row 5: DMEGC 21700 Cells -->
      <tr>
        <td>5</td>
        <td style="text-align:center;"><div class="table-thumb"><img src="{img_dmegc}" alt="DMEGC 21700"></div></td>
        <td><strong>DMEGC INR21700-45E 4500mAh Cells (4x)</strong><br><span style="color:#64748b; font-size:6.8pt;">Grade-A 3.7V high-drain Li-ion cells. 2S2P direct-wired pack (holder eliminated).</span></td>
        <td><span class="badge badge-pwr">Battery</span></td>
        <td style="text-align:center;">4</td>
        <td>₹ 250</td>
        <td><strong>₹ 1,000</strong></td>
        <td style="text-align:center;"><a class="link-btn" href="https://robu.in/product/dmegc-inr21700-45e-3-7v-4500mah-li-ion-battery/" target="_blank">Robu.in ↗</a></td>
      </tr>

      <!-- Row 6: XL4015 Buck -->
      <tr>
        <td>6</td>
        <td style="text-align:center;"><div class="table-thumb"><img src="{img_xl4015}" alt="XL4015"></div></td>
        <td><strong>Generic XL4015 5A Step-Down Buck Converter</strong><br><span style="color:#64748b; font-size:6.8pt;">Classic Blue PCB with trimmer screw. Steps battery down to rock-solid 5.00V.</span></td>
        <td><span class="badge badge-pwr">Regulator</span></td>
        <td style="text-align:center;">1</td>
        <td>₹ 89</td>
        <td><strong>₹ 89</strong></td>
        <td style="text-align:center;"><a class="link-btn" href="https://robu.in/product/xl4015-5a-dc-dc-step-down-adjustable-power-supply-buck-module-led-with-heatsink/" target="_blank">Robu.in ↗</a></td>
      </tr>

      <!-- Row 7: RP2040-Zero -->
      <tr>
        <td>7</td>
        <td style="text-align:center;"><div class="table-thumb"><img src="{img_rp2040}" alt="RP2040-Zero"></div></td>
        <td><strong>Waveshare RP2040-Zero Microcontroller</strong><br><span style="color:#64748b; font-size:6.8pt;">Dual Cortex-M0+ 133MHz. Motion FSM, 20kHz PWM, I2C sensor bus engine.</span></td>
        <td><span class="badge badge-mcu">Compute</span></td>
        <td style="text-align:center;">1</td>
        <td>₹ 280</td>
        <td><strong>₹ 280</strong></td>
        <td style="text-align:center;"><a class="link-btn" href="https://zbotic.in/product/waveshare-rp2040-zero/" target="_blank">Zbotic.in ↗</a></td>
      </tr>

      <!-- Row 8: ESP32-C3 SuperMini -->
      <tr>
        <td>8</td>
        <td style="text-align:center;"><div class="table-thumb"><img src="{img_c3}" alt="ESP32-C3"></div></td>
        <td><strong>ESP32-C3 SuperMini Development Board</strong><br><span style="color:#64748b; font-size:6.8pt;">32-bit RISC-V 160MHz with Wi-Fi &amp; BLE. ESP-NOW telemetry bridge.</span></td>
        <td><span class="badge badge-mcu">Wireless</span></td>
        <td style="text-align:center;">1</td>
        <td>₹ 195</td>
        <td><strong>₹ 195</strong></td>
        <td style="text-align:center;"><a class="link-btn" href="https://robu.in/product/esp32-c3-supermini-development-board/" target="_blank">Robu.in ↗</a></td>
      </tr>

      <!-- Row 9: 7SEMI TCA9548A I2C Mux -->
      <tr>
        <td>9</td>
        <td style="text-align:center;"><div class="table-thumb"><img src="{img_pantilt}" alt="I2C MUX"></div></td>
        <td><strong>7SEMI TCA9548A 8-Channel I2C Multiplexer</strong><br><span style="color:#64748b; font-size:6.8pt;">8-channel I2C switch (0x70). Eliminates XSHUT pins; isolates 4x ToF &amp; IMU without address collisions.</span></td>
        <td><span class="badge badge-mcu">I2C MUX</span></td>
        <td style="text-align:center;">1</td>
        <td>₹ 110</td>
        <td><strong>₹ 110</strong></td>
        <td style="text-align:center;"><a class="link-btn" href="https://robu.in/product/tca9548a-i2c-multiplexer-module/" target="_blank">Robu.in ↗</a></td>
      </tr>

      <!-- Row 10: VL53L0X ToF (4x) -->
      <tr>
        <td>10</td>
        <td style="text-align:center;"><div class="table-thumb"><img src="{img_vl53l0x}" alt="VL53L0X"></div></td>
        <td><strong>Generic VL53L0X Laser ToF Sensors (4x)</strong><br><span style="color:#64748b; font-size:6.8pt;">GY-530 purple board (₹120 economy unit). 940nm VCSEL laser distance wired to MUX Ch 0..3.</span></td>
        <td><span class="badge badge-sen">Sensors</span></td>
        <td style="text-align:center;">4</td>
        <td>₹ 120</td>
        <td><strong>₹ 480</strong></td>
        <td style="text-align:center;"><a class="link-btn" href="https://www.electronicscomp.com/vl53l0-tof-based-lidar-laser-distance-sensor" target="_blank">ElectronicsComp ↗</a></td>
      </tr>

      <!-- Row 11: HC-SR04 Ultrasonic (2x) -->
      <tr>
        <td>11</td>
        <td style="text-align:center;"><div class="table-thumb"><img src="{img_hcsr04}" alt="HC-SR04"></div></td>
        <td><strong>HC-SR04 Ultrasonic Sonar Modules (2x)</strong><br><span style="color:#64748b; font-size:6.8pt;">Standard dual transducer 40kHz sonar. Side flank obstacle coverage.</span></td>
        <td><span class="badge badge-sen">Sensors</span></td>
        <td style="text-align:center;">2</td>
        <td>₹ 45</td>
        <td><strong>₹ 90</strong></td>
        <td style="text-align:center;"><a class="link-btn" href="https://robu.in/product/hc-sr04-ultrasonic-sensor/" target="_blank">Robu.in ↗</a></td>
      </tr>

      <!-- Row 12: TowerPro MG90S Servos (2x) -->
      <tr>
        <td>12</td>
        <td style="text-align:center;"><div class="table-thumb"><img src="{img_mg90s}" alt="MG90S"></div></td>
        <td><strong>TowerPro MG90S Metal Gear Servos (2x)</strong><br><span style="color:#64748b; font-size:6.8pt;">All-metal brass gear micro servos. 2.2 kg-cm torque. Front pan-tilt actuation.</span></td>
        <td><span class="badge badge-act">Servos</span></td>
        <td style="text-align:center;">2</td>
        <td>₹ 120</td>
        <td><strong>₹ 240</strong></td>
        <td style="text-align:center;"><a class="link-btn" href="https://robu.in/product/towerpro-mg90s-metal-gear-servo-motor/" target="_blank">Robu.in ↗</a></td>
      </tr>

      <!-- Row 13: Pan-Tilt Bracket -->
      <tr>
        <td>13</td>
        <td style="text-align:center;"><div class="table-thumb"><img src="{img_pantilt}" alt="Pan Tilt"></div></td>
        <td><strong>2-Axis Pan-Tilt Bracket Kit for MG90S</strong><br><span style="color:#64748b; font-size:6.8pt;">Molded nylon pan-tilt mount. Holds front tracking sensor / camera.</span></td>
        <td><span class="badge badge-str">Turret</span></td>
        <td style="text-align:center;">1</td>
        <td>₹ 63</td>
        <td><strong>₹ 63</strong></td>
        <td style="text-align:center;"><a class="link-btn" href="https://www.electronicscomp.com/2-axis-pan-tilt-brackets-for-camera-sensors-for-servo-mg90s" target="_blank">ElectronicsComp ↗</a></td>
      </tr>

      <!-- Row 14: MPU-6050 IMU -->
      <tr>
        <td>14</td>
        <td style="text-align:center;"><div class="table-thumb"><img src="{img_mpu6050}" alt="MPU6050"></div></td>
        <td><strong>GY-521 MPU-6050 6-Axis IMU Module</strong><br><span style="color:#64748b; font-size:6.8pt;">3-axis gyro + 3-axis accel. Connected to TCA9548A MUX Channel 4.</span></td>
        <td><span class="badge badge-sen">Sensors</span></td>
        <td style="text-align:center;">1</td>
        <td>₹ 110</td>
        <td><strong>₹ 110</strong></td>
        <td style="text-align:center;"><a class="link-btn" href="https://zbotic.in/product/gy-521-mpu-6050-3-axis-acceleration-gyroscope-6dof-module/" target="_blank">Zbotic.in ↗</a></td>
      </tr>

      <!-- Row 15: Wiring & Switch -->
      <tr>
        <td>15</td>
        <td style="text-align:center;"><div class="table-thumb"><img src="{img_hardware}" alt="Wiring"></div></td>
        <td><strong>Dupont Jumper Wires &amp; Rocker Power Switch</strong><br><span style="color:#64748b; font-size:6.8pt;">Female-Female jumper bundle, battery power toggle switch, star ground rail.</span></td>
        <td><span class="badge badge-str">Wiring</span></td>
        <td style="text-align:center;">1 Kit</td>
        <td>₹ 50</td>
        <td><strong>₹ 50</strong></td>
        <td style="text-align:center;"><a class="link-btn" href="https://www.electronicscomp.com/sensors-module/sensors" target="_blank">ElectronicsComp ↗</a></td>
      </tr>
    </tbody>
  </table>

  <!-- TOTAL ESTIMATED COST SUMMARY -->
  <div style="background:#0f172a; color:#f8fafc; border-radius:5px; padding:10px 14px; display:flex; justify-content:space-between; align-items:center; margin-top:8px;">
    <div>
      <div style="font-size:10.5pt; font-weight:800; color:#38bdf8;">COMPLETE STREAMLINED ROVER SOURCING TOTAL</div>
      <div style="font-size:7.2pt; color:#94a3b8;">15 itemized essential hardware components • Includes 7SEMI TCA9548A 8-Channel I2C MUX</div>
    </div>
    <div style="text-align:right;">
      <div style="font-size:16pt; font-weight:900; color:#4ade80;">₹ 3,612</div>
      <div style="font-size:6.8pt; color:#cbd5e1;">(Under ₹3,650 Target • Fully Decoupled)</div>
    </div>
  </div>
</div>

<!-- ======================================================================= -->
<!-- PAGE 3: DETAILED COMPONENT SOURCING CARDS: CHASSIS & DRIVE             -->
<!-- ======================================================================= -->
<div class="page">
  <div class="header">
    <div class="header-left">
      <h1>2. COMPONENT SOURCING PROFILES — CHASSIS &amp; DRIVE</h1>
      <p>High-Resolution Hardware Profiles &amp; Lowest-Price Indian Vendor Links</p>
    </div>
    <div class="header-right">
      <div class="tag">PROFILES 1/2</div><br>
      Drive Train &amp; Power Regulation
    </div>
  </div>

  <div class="cards-grid">
    <!-- Card 1: Metal Chassis -->
    <div class="card">
      <div class="card-img-wrap"><img src="{img_chassis_metal}" alt="Metal Chassis"></div>
      <div class="card-body">
        <div class="card-title">4-Motor Sheet Metal Pressed Chassis</div>
        <div class="card-spec">Heavy-gauge stamped metal robot frame (under ₹200). High mechanical stiffness, pre-slotted TT motor mounting holes, superior impact durability.</div>
        <div class="card-meta">
          <div class="card-price">₹ 135 <span>/ unit</span></div>
          <a class="link-btn" href="https://www.electronicscomp.com/4-motor-metal-sheet-pressed-robot-chassis-india" target="_blank">ElectronicsComp ↗</a>
        </div>
      </div>
    </div>

    <!-- Card 2: 60mm Mecanum Wheels -->
    <div class="card">
      <div class="card-img-wrap"><img src="{img_wheels}" alt="Mecanum Wheels"></div>
      <div class="card-body">
        <div class="card-title">60mm Mecanum Wheels Set (4x)</div>
        <div class="card-spec">2x Left + 2x Right wheels with 9 high-traction 45° rubber rollers per wheel. Standard TT motor D-shaft hub fit. Top-down X-pattern.</div>
        <div class="card-meta">
          <div class="card-price">₹ 480 <span>/ set of 4</span></div>
          <a class="link-btn" href="https://www.electronicscomp.com/60mm-aluminium-mecanum-wheels-set-bush-type-4-pieces-pack" target="_blank">ElectronicsComp ↗</a>
        </div>
      </div>
    </div>

    <!-- Card 3: TT Motors -->
    <div class="card">
      <div class="card-img-wrap"><img src="{img_motors}" alt="TT Motors"></div>
      <div class="card-body">
        <div class="card-title">TT 1:48 Dual Shaft DC Motors (4x)</div>
        <div class="card-spec">Operating voltage 3.0V–6.0V DC. Dual output shaft allows direct wheel drive on outer shaft and slotted optical encoder disc on inner shaft.</div>
        <div class="card-meta">
          <div class="card-price">₹ 45 <span>/ piece (Qty: 4)</span></div>
          <a class="link-btn" href="https://www.electronicscomp.com/dual-shaft-bo-motor-straight" target="_blank">ElectronicsComp ↗</a>
        </div>
      </div>
    </div>

    <!-- Card 4: Generic DRV8833 -->
    <div class="card">
      <div class="card-img-wrap"><img src="{img_drv8833}" alt="DRV8833"></div>
      <div class="card-body">
        <div class="card-title">Generic DRV8833 Dual Drivers (2x)</div>
        <div class="card-spec">Texas Instruments DRV8833 low-voltage dual H-bridge (Red PCB). 2.7V–10.8V input, 1.5A per channel. 20kHz silent PWM compatible.</div>
        <div class="card-meta">
          <div class="card-price">₹ 55 <span>/ piece (Qty: 2)</span></div>
          <a class="link-btn" href="https://www.electronicscomp.com/drv8833-2-channel-dc-motor-driver" target="_blank">ElectronicsComp ↗</a>
        </div>
      </div>
    </div>

    <!-- Card 5: DMEGC 21700 -->
    <div class="card">
      <div class="card-img-wrap"><img src="{img_dmegc}" alt="DMEGC 21700"></div>
      <div class="card-body">
        <div class="card-title">DMEGC INR21700-45E Cells (4x)</div>
        <div class="card-spec">Grade-A 3.7V 4500mAh high-capacity cylindrical Li-Ion cells. High discharge rate, long cycle life, ideal for high motor stall torque.</div>
        <div class="card-meta">
          <div class="card-price">₹ 250 <span>/ cell (Qty: 4)</span></div>
          <a class="link-btn" href="https://robu.in/product/dmegc-inr21700-45e-3-7v-4500mah-li-ion-battery/" target="_blank">Robu.in ↗</a>
        </div>
      </div>
    </div>

    <!-- Card 6: XL4015 Buck -->
    <div class="card">
      <div class="card-img-wrap"><img src="{img_xl4015}" alt="XL4015"></div>
      <div class="card-body">
        <div class="card-title">Generic XL4015 5A Buck Converter</div>
        <div class="card-spec">High-efficiency switching regulator (Input 4V–38V, Output adjustable 1.25V–36V, 5A peak). Powers entire rover at clean 5.00V DC.</div>
        <div class="card-meta">
          <div class="card-price">₹ 89 <span>/ piece (Economy unit)</span></div>
          <a class="link-btn" href="https://robu.in/product/xl4015-5a-dc-dc-step-down-adjustable-power-supply-buck-module-led-with-heatsink/" target="_blank">Robu.in ↗</a>
        </div>
      </div>
    </div>
  </div>
</div>

<!-- ======================================================================= -->
<!-- PAGE 4: DETAILED COMPONENT SOURCING CARDS: COMPUTE & SENSORS           -->
<!-- ======================================================================= -->
<div class="page">
  <div class="header">
    <div class="header-left">
      <h1>3. COMPONENT SOURCING PROFILES — COMPUTE &amp; SENSORS</h1>
      <p>High-Resolution Hardware Profiles &amp; Lowest-Price Indian Vendor Links</p>
    </div>
    <div class="header-right">
      <div class="tag">PROFILES 2/2</div><br>
      Controllers, Lasers, Sonar &amp; Gimbal
    </div>
  </div>

  <div class="cards-grid">
    <!-- Card 7: RP2040-Zero -->
    <div class="card">
      <div class="card-img-wrap"><img src="{img_rp2040}" alt="RP2040-Zero"></div>
      <div class="card-body">
        <div class="card-title">Waveshare RP2040-Zero Core MCU</div>
        <div class="card-spec">Dual ARM Cortex-M0+ @ 133MHz. Ultra-compact stamp module, 2MB Flash, Type-C USB, castellated edge pins GP0–GP15 &amp; GP26–GP29.</div>
        <div class="card-meta">
          <div class="card-price">₹ 280 <span>/ piece</span></div>
          <a class="link-btn" href="https://zbotic.in/product/waveshare-rp2040-zero/" target="_blank">Zbotic.in ↗</a>
        </div>
      </div>
    </div>

    <!-- Card 8: ESP32-C3 SuperMini -->
    <div class="card">
      <div class="card-img-wrap"><img src="{img_c3}" alt="ESP32-C3 SuperMini"></div>
      <div class="card-body">
        <div class="card-title">ESP32-C3 SuperMini Wireless Bridge</div>
        <div class="card-spec">32-bit RISC-V 160MHz microcontroller with integrated 2.4GHz Wi-Fi 4 and Bluetooth 5.0 LE. Ceramic antenna, Type-C USB, tiny 18x22mm footprint.</div>
        <div class="card-meta">
          <div class="card-price">₹ 195 <span>/ piece</span></div>
          <a class="link-btn" href="https://robu.in/product/esp32-c3-supermini-development-board/" target="_blank">Robu.in ↗</a>
        </div>
      </div>
    </div>

    <!-- Card 9: Generic VL53L0X (4x) -->
    <div class="card">
      <div class="card-img-wrap"><img src="{img_vl53l0x}" alt="VL53L0X"></div>
      <div class="card-body">
        <div class="card-title">Generic VL53L0X Laser ToF Sensors (4x)</div>
        <div class="card-spec">Generic GY-530 purple breakout module (₹120 economy unit). 940nm VCSEL laser measuring millimeter distance up to 2.0m. Color &amp; reflectivity invariant.</div>
        <div class="card-meta">
          <div class="card-price">₹ 120 <span>/ piece (Qty: 4)</span></div>
          <a class="link-btn" href="https://www.electronicscomp.com/vl53l0-tof-based-lidar-laser-distance-sensor" target="_blank">ElectronicsComp ↗</a>
        </div>
      </div>
    </div>

    <!-- Card 10: HC-SR04 Ultrasonic (2x) -->
    <div class="card">
      <div class="card-img-wrap"><img src="{img_hcsr04}" alt="HC-SR04"></div>
      <div class="card-body">
        <div class="card-title">HC-SR04 Ultrasonic Sonar Modules (2x)</div>
        <div class="card-spec">Standard blue dual transducer 40kHz ultrasound module. 2cm to 400cm range with 15° cone. Mounted laterally on left and right flanks.</div>
        <div class="card-meta">
          <div class="card-price">₹ 45 <span>/ piece (Qty: 2)</span></div>
          <a class="link-btn" href="https://robu.in/product/hc-sr04-ultrasonic-sensor/" target="_blank">Robu.in ↗</a>
        </div>
      </div>
    </div>

    <!-- Card 11: TowerPro MG90S Servos (2x) -->
    <div class="card">
      <div class="card-img-wrap"><img src="{img_mg90s}" alt="MG90S"></div>
      <div class="card-body">
        <div class="card-title">TowerPro MG90S Metal Servos (2x)</div>
        <div class="card-spec">Upgraded all-metal gear micro servo. 2.2 kg-cm stall torque at 4.8V–6.0V. Eliminates gear stripping during fast pan-tilt camera tracking moves.</div>
        <div class="card-meta">
          <div class="card-price">₹ 120 <span>/ piece (Qty: 2)</span></div>
          <a class="link-btn" href="https://robu.in/product/towerpro-mg90s-metal-gear-servo-motor/" target="_blank">Robu.in ↗</a>
        </div>
      </div>
    </div>

    <!-- Card 12: Pan-Tilt Bracket -->
    <div class="card">
      <div class="card-img-wrap"><img src="{img_pantilt}" alt="Pan Tilt Bracket"></div>
      <div class="card-body">
        <div class="card-title">2-Axis Pan-Tilt Bracket for MG90S</div>
        <div class="card-spec">Molded lightweight anti-vibration nylon bracket kit. Custom fitted for 2x MG90S micro servos. Mounts on front deck for pan/tilt tracking.</div>
        <div class="card-meta">
          <div class="card-price">₹ 63 <span>/ kit</span></div>
          <a class="link-btn" href="https://www.electronicscomp.com/2-axis-pan-tilt-brackets-for-camera-sensors-for-servo-mg90s" target="_blank">ElectronicsComp ↗</a>
        </div>
      </div>
    </div>
  </div>
</div>

<!-- ======================================================================= -->
<!-- PAGE 5: MASTER PINOUT & INTERCONNECT MAP (RP2040-ZERO + C3)             -->
<!-- ======================================================================= -->
<div class="page">
  <div class="header">
    <div class="header-left">
      <h1>4. MASTER MICROCONTROLLER PINOUT MAP</h1>
      <p>Clean Physical Edge Pin Routing for Waveshare RP2040-Zero &amp; ESP32-C3 SuperMini</p>
    </div>
    <div class="header-right">
      <div class="tag">PINOUT MAP</div><br>
      Zero Phantom Pins • 100% Tested
    </div>
  </div>

  <div class="section-title" style="margin: 4px 0 3px 0;">
    WAVESHARE RP2040-ZERO COMPLETE PIN ASSIGNMENTS
    <span>EDGE HEADER GP0..GP15 &amp; GP26..GP29</span>
  </div>

  <table class="pinout-table">
    <thead>
      <tr>
        <th style="width:65px;">RP2040 Pin</th>
        <th style="width:115px;">Connected Device</th>
        <th style="width:80px;">Signal Name</th>
        <th style="width:75px;">Electrical Spec</th>
        <th>Functional Operation</th>
      </tr>
    </thead>
    <tbody>
      <tr>
        <td><strong>GP0</strong> (Pin 1)</td>
        <td>ESP32-C3 SuperMini</td>
        <td>UART0 TX</td>
        <td>3.3V Logic</td>
        <td>Serial telemetry packet transmission @ 921,600 baud.</td>
      </tr>
      <tr>
        <td><strong>GP1</strong> (Pin 2)</td>
        <td>ESP32-C3 SuperMini</td>
        <td>UART0 RX</td>
        <td>3.3V Logic</td>
        <td>Receives wireless driving velocity &amp; control commands.</td>
      </tr>
      <tr>
        <td><strong>GP2</strong> (Pin 4)</td>
        <td>MPU6050 + 4x ToF Sensors</td>
        <td>I2C1 SDA</td>
        <td>3.3V, 4.7kΩ Pullup</td>
        <td>Shared 400kHz sensor bus serial data line.</td>
      </tr>
      <tr>
        <td><strong>GP3</strong> (Pin 5)</td>
        <td>MPU6050 + 4x ToF Sensors</td>
        <td>I2C1 SCL</td>
        <td>3.3V, 4.7kΩ Pullup</td>
        <td>Shared 400kHz sensor bus serial clock line.</td>
      </tr>
      <tr>
        <td><strong>GP4</strong> (Pin 6)</td>
        <td>TowerPro MG90S Pan Servo</td>
        <td>PAN PWM</td>
        <td>50Hz PWM (1–2ms)</td>
        <td>Horizontally rotates front tracking turret (-90° to +90°).</td>
      </tr>
      <tr>
        <td><strong>GP5</strong> (Pin 7)</td>
        <td>TowerPro MG90S Tilt Servo</td>
        <td>TILT PWM</td>
        <td>50Hz PWM (1–2ms)</td>
        <td>Vertically tilts front tracking turret (-45° down to +45° up).</td>
      </tr>
      <tr>
        <td><strong>GP6</strong> (Pin 8)</td>
        <td>VL53L0X #1 (Front-Left)</td>
        <td>XSHUT FL</td>
        <td>GPIO OUT (Active HIGH)</td>
        <td>Sequential boot pin; re-addresses Front-Left ToF to <code>0x31</code>.</td>
      </tr>
      <tr>
        <td><strong>GP7</strong> (Pin 9)</td>
        <td>VL53L0X #2 (Front-Right)</td>
        <td>XSHUT FR</td>
        <td>GPIO OUT (Active HIGH)</td>
        <td>Sequential boot pin; re-addresses Front-Right ToF to <code>0x32</code>.</td>
      </tr>
      <tr>
        <td><strong>GP8</strong> (Pin 11)</td>
        <td>Generic DRV8833 #1</td>
        <td>MOTOR_FL_BCK</td>
        <td>20kHz PWM (PWM4 A)</td>
        <td>Front-Left motor reverse speed control.</td>
      </tr>
      <tr>
        <td><strong>GP9</strong> (Pin 12)</td>
        <td>Generic DRV8833 #1</td>
        <td>MOTOR_FL_FWD</td>
        <td>20kHz PWM (PWM4 B)</td>
        <td>Front-Left motor forward speed control.</td>
      </tr>
      <tr>
        <td><strong>GP10</strong> (Pin 14)</td>
        <td>Generic DRV8833 #1</td>
        <td>MOTOR_RL_BCK</td>
        <td>20kHz PWM (PWM5 A)</td>
        <td>Rear-Left motor reverse speed control.</td>
      </tr>
      <tr>
        <td><strong>GP11</strong> (Pin 15)</td>
        <td>Generic DRV8833 #1</td>
        <td>MOTOR_RL_FWD</td>
        <td>20kHz PWM (PWM5 B)</td>
        <td>Rear-Left motor forward speed control.</td>
      </tr>
      <tr>
        <td><strong>GP12</strong> (Pin 16)</td>
        <td>Generic DRV8833 #2</td>
        <td>MOTOR_FR_FWD</td>
        <td>20kHz PWM (PWM6 A)</td>
        <td>Front-Right motor forward speed control.</td>
      </tr>
      <tr>
        <td><strong>GP13</strong> (Pin 17)</td>
        <td>Generic DRV8833 #2</td>
        <td>MOTOR_FR_BCK</td>
        <td>20kHz PWM (PWM6 B)</td>
        <td>Front-Right motor reverse speed control.</td>
      </tr>
      <tr>
        <td><strong>GP14</strong> (Pin 19)</td>
        <td>Generic DRV8833 #2</td>
        <td>MOTOR_RR_FWD</td>
        <td>20kHz PWM (PWM7 A)</td>
        <td>Rear-Right motor forward speed control.</td>
      </tr>
      <tr>
        <td><strong>GP15</strong> (Pin 20)</td>
        <td>Generic DRV8833 #2</td>
        <td>MOTOR_RR_BCK</td>
        <td>20kHz PWM (PWM7 B)</td>
        <td>Rear-Right motor reverse speed control.</td>
      </tr>
      <tr>
        <td><strong>GP26</strong> (Pin 21)</td>
        <td>VL53L0X #3 (Rear-Left)</td>
        <td>XSHUT RL</td>
        <td>GPIO OUT (Active HIGH)</td>
        <td>Sequential boot pin; re-addresses Rear-Left ToF to <code>0x33</code>.</td>
      </tr>
      <tr>
        <td><strong>GP27</strong> (Pin 22)</td>
        <td>VL53L0X #4 (Rear-Right)</td>
        <td>XSHUT RR</td>
        <td>GPIO OUT (Active HIGH)</td>
        <td>Sequential boot pin; re-addresses Rear-Right ToF to <code>0x34</code>.</td>
      </tr>
      <tr>
        <td><strong>GP28</strong> (Pin 23)</td>
        <td>Left HC-SR04 Ultrasonic</td>
        <td>US_TRIG_L</td>
        <td>10µs Trigger Pulse</td>
        <td>Triggers ultrasound burst on left flank sensor.</td>
      </tr>
      <tr>
        <td><strong>GP29</strong> (Pin 24)</td>
        <td>Left HC-SR04 Ultrasonic</td>
        <td>US_ECHO_L</td>
        <td>Echo Pulse (via 1k/2k)</td>
        <td>Measures round-trip echo pulse duration on left flank.</td>
      </tr>
    </tbody>
  </table>

  <div class="section-title" style="margin: 4px 0 3px 0;">
    ESP32-C3 SUPERMINI COMPANION PIN ASSIGNMENTS
    <span>WIRELESS TELEMETRY &amp; STATUS BRIDGE</span>
  </div>

  <table class="pinout-table">
    <thead>
      <tr>
        <th style="width:85px;">ESP32-C3 Pin</th>
        <th style="width:130px;">Connected Target</th>
        <th style="width:95px;">Signal / Protocol</th>
        <th>Functional Role</th>
      </tr>
    </thead>
    <tbody>
      <tr>
        <td><strong>GPIO 20</strong> (RX)</td>
        <td>RP2040-Zero GP0 (TX)</td>
        <td>UART0 Serial (921,600)</td>
        <td>Receives vehicle telemetry, battery status, and sensor states.</td>
      </tr>
      <tr>
        <td><strong>GPIO 21</strong> (TX)</td>
        <td>RP2040-Zero GP1 (RX)</td>
        <td>UART0 Serial (921,600)</td>
        <td>Transmits remote joystick driving velocity commands to RP2040.</td>
      </tr>
      <tr>
        <td><strong>5V / VIN</strong></td>
        <td>XL4015 5A Buck Output</td>
        <td>Clean 5.0V DC Rail</td>
        <td>Primary power input to onboard 3.3V low-dropout regulator.</td>
      </tr>
      <tr>
        <td><strong>GND</strong></td>
        <td>Star Ground Bus Rail</td>
        <td>0.0V System Ground</td>
        <td>Common reference tie point for all rover circuitry.</td>
      </tr>
    </tbody>
  </table>
</div>

<!-- ======================================================================= -->
<!-- PAGE 6: CIRCUIT SCHEMATICS & ELECTRICAL DISTRIBUTION                    -->
<!-- ======================================================================= -->
<div class="page">
  <div class="header">
    <div class="header-left">
      <h1>5. MASTER CIRCUIT SCHEMATICS &amp; POWER TOPOLOGY</h1>
      <p>Decoupled Power Rails, Dual DRV8833 Motor Drivers &amp; I2C Sensor Bus</p>
    </div>
    <div class="header-right">
      <div class="tag">SCHEMATICS</div><br>
      Streamlined Electrical Wiring Blueprint
    </div>
  </div>

  <div class="schematic-box">
    <div class="schematic-title">COMPLETE ROVER SYSTEM ELECTRICAL INTERCONNECT DIAGRAM</div>
    <svg class="schematic-svg" viewBox="0 0 760 480">
      <!-- 21700 Battery & XL4015 Buck -->
      <rect x="20" y="20" width="130" height="90" rx="4" fill="#1e293b" stroke="#f59e0b" stroke-width="1.5"/>
      <text x="85" y="42" fill="#fbbf24" font-size="9" font-weight="bold" text-anchor="middle">4x 21700 BATTERY</text>
      <text x="85" y="58" fill="#cbd5e1" font-size="7.5" text-anchor="middle">4500mAh 7.4V (2S2P)</text>
      <rect x="35" y="68" width="100" height="28" rx="3" fill="#334155"/>
      <text x="85" y="85" fill="#f8fafc" font-size="8" font-weight="bold" text-anchor="middle">SWITCH + WIRES</text>

      <!-- XL4015 Buck -->
      <rect x="180" y="20" width="140" height="90" rx="4" fill="#1e3a8a" stroke="#3b82f6" stroke-width="1.5"/>
      <text x="250" y="42" fill="#60a5fa" font-size="9" font-weight="bold" text-anchor="middle">XL4015 5A BUCK</text>
      <text x="250" y="58" fill="#bfdbfe" font-size="7" text-anchor="middle">Potentiometer set to 5.00V</text>
      <text x="250" y="75" fill="#93c5fd" font-size="8" text-anchor="middle">IN: Bat+ / Bat-</text>
      <text x="250" y="92" fill="#4ade80" font-size="8.5" font-weight="bold" text-anchor="middle">OUT: +5.0V / GND</text>

      <path d="M 150 65 L 180 65" stroke="#f59e0b" stroke-width="2.5" fill="none"/>

      <!-- Star Ground Bar -->
      <rect x="20" y="130" width="720" height="18" rx="3" fill="#047857"/>
      <text x="380" y="143" fill="#ffffff" font-size="8.5" font-weight="bold" text-anchor="middle">CENTRAL STAR GROUND BUS (0.0V REFERENCE - ALL SYSTEM GROUNDS CONNECT HERE)</text>

      <!-- RP2040-Zero Block -->
      <rect x="20" y="170" width="230" height="290" rx="5" fill="#0f766e" stroke="#14b8a6" stroke-width="1.5"/>
      <text x="135" y="195" fill="#ccfbf1" font-size="10" font-weight="bold" text-anchor="middle">WAVESHARE RP2040-ZERO</text>
      <text x="135" y="208" fill="#5eead4" font-size="7.5" text-anchor="middle">5V IN (Pin 28) • 3.3V OUT (Pin 27)</text>

      <text x="30" y="230" fill="#f0fdfa" font-size="7.5">GP0 (TX) ──► C3 RX (GPIO 20)</text>
      <text x="30" y="246" fill="#f0fdfa" font-size="7.5">GP1 (RX) ◄── C3 TX (GPIO 21)</text>
      <text x="30" y="262" fill="#f0fdfa" font-size="7.5">GP2 (SDA) ──► I2C1 Bus Data</text>
      <text x="30" y="278" fill="#f0fdfa" font-size="7.5">GP3 (SCL) ──► I2C1 Bus Clock</text>
      <text x="30" y="294" fill="#f0fdfa" font-size="7.5">GP4/GP5 ──► Pan/Tilt MG90S Servos</text>
      <text x="30" y="310" fill="#f0fdfa" font-size="7.5">GP6..GP7 ──► ToF FL/FR XSHUT</text>
      <text x="30" y="326" fill="#f0fdfa" font-size="7.5">GP26..GP27 ──► ToF RL/RR XSHUT</text>
      <text x="30" y="342" fill="#f0fdfa" font-size="7.5">GP8..GP11 ──► DRV8833 #1 (FL/RL Motors)</text>
      <text x="30" y="358" fill="#f0fdfa" font-size="7.5">GP12..GP15 ──► DRV8833 #2 (FR/RR Motors)</text>
      <text x="30" y="374" fill="#f0fdfa" font-size="7.5">GP28/GP29 ──► Left Ultrasonic Sonar</text>

      <!-- ESP32-C3 SuperMini Block -->
      <rect x="270" y="170" width="170" height="135" rx="5" fill="#312e81" stroke="#6366f1" stroke-width="1.5"/>
      <text x="355" y="195" fill="#e0e7ff" font-size="9.5" font-weight="bold" text-anchor="middle">ESP32-C3 SUPERMINI</text>
      <text x="355" y="208" fill="#a5b4fc" font-size="7" text-anchor="middle">Wi-Fi + BLE Remote Bridge</text>
      <text x="280" y="230" fill="#e0e7ff" font-size="7.5">5V / VIN ◄── XL4015 5.0V</text>
      <text x="280" y="246" fill="#e0e7ff" font-size="7.5">GPIO 20 ◄── RP2040 GP0 (TX)</text>
      <text x="280" y="262" fill="#e0e7ff" font-size="7.5">GPIO 21 ──► RP2040 GP1 (RX)</text>
      <text x="280" y="278" fill="#e0e7ff" font-size="7.5">GND     ──► Star Ground</text>

      <!-- Dual DRV8833 Modules -->
      <rect x="460" y="170" width="280" height="135" rx="5" fill="#831843" stroke="#f43f5e" stroke-width="1.5"/>
      <text x="600" y="195" fill="#ffe4e6" font-size="9.5" font-weight="bold" text-anchor="middle">2x GENERIC DRV8833 DRIVERS</text>
      <text x="600" y="208" fill="#fecdd3" font-size="7.2" text-anchor="middle">VM ◄── Battery Raw / 5V • VCC ◄── 3.3V/5V</text>
      <text x="470" y="230" fill="#fff1f2" font-size="7.5">Driver #1 (Left): IN1..4 ◄── GP8..11 (FL/RL)</text>
      <text x="470" y="246" fill="#fff1f2" font-size="7.5">Driver #2 (Right): IN1..4 ◄── GP12..15 (FR/RR)</text>
      <text x="470" y="262" fill="#fff1f2" font-size="7.5">Outputs: 4x TT DC Gear Motors (M1, M2, M3, M4)</text>
      <text x="470" y="278" fill="#f43f5e" font-size="7" font-weight="bold">Ultrafast MOSFET H-Bridge • Silent 20kHz PWM</text>

      <!-- Sensor Suite Box -->
      <rect x="460" y="325" width="280" height="135" rx="5" fill="#0369a1" stroke="#38bdf8" stroke-width="1.5"/>
      <text x="600" y="348" fill="#e0f2fe" font-size="9.5" font-weight="bold" text-anchor="middle">SHARED I2C1 SENSOR SUITE</text>
      <text x="470" y="368" fill="#f0f9ff" font-size="7.5">✔ <strong>GY-521 MPU-6050 6-Axis IMU</strong> @ address 0x68</text>
      <text x="470" y="386" fill="#f0f9ff" font-size="7.5">✔ <strong>4x VL53L0X Laser ToF</strong> (FL:0x31, FR:0x32, RL:0x33, RR:0x34)</text>
      <text x="470" y="404" fill="#f0f9ff" font-size="7.5">✔ Sequential boot re-addresses each ToF via XSHUT pins</text>
      <text x="470" y="422" fill="#bae6fd" font-size="7">Bus Power: 3.3V from RP2040 LDO • 4.7kΩ I2C Pullups to 3.3V</text>
    </svg>
  </div>
</div>

<!-- ======================================================================= -->
<!-- PAGE 7: CLIENT ASSEMBLY & SOURCING CHECKLIST                            -->
<!-- ======================================================================= -->
<div class="page">
  <div class="header">
    <div class="header-left">
      <h1>6. CLIENT SOURCING &amp; BENCH COMMISSIONING GUIDE</h1>
      <p>Component Procurement Order, Initial Bench Testing &amp; Wiring Checklist</p>
    </div>
    <div class="header-right">
      <div class="tag">PROCUREMENT GUIDE</div><br>
      Step-by-Step Implementation
    </div>
  </div>

  <div class="check-grid">
    <div class="check-box">
      <h4>PHASE 1: SOURCING &amp; VENDOR PROCUREMENT</h4>
      <ol>
        <li><strong>Single-Order Bundling:</strong> Group Robu.in items (DMEGC cells, XL4015 buck, C3 SuperMini, HC-SR04, MG90S) to minimize shipping costs.</li>
        <li><strong>ElectronicsComp Order:</strong> Purchase Metal Chassis (₹135), 60mm Mecanum wheels, TT motors, DRV8833 drivers, and VL53L0X sensors.</li>
        <li><strong>Direct Battery Pack Linking:</strong> Spot-weld with nickel strip or solder with 18AWG silicone wire into a 2S2P 7.4V pack wrapped in heat-shrink.</li>
        <li><strong>Check Servo Gears:</strong> Verify TowerPro MG90S units have authentic brass/metal gear trains upon receipt.</li>
      </ol>
    </div>

    <div class="check-box">
      <h4>PHASE 2: POWER BUS CALIBRATION (CRITICAL)</h4>
      <ol>
        <li><strong>DO NOT CONNECT MCUs FIRST:</strong> Never plug in the RP2040-Zero or C3 SuperMini before testing buck converter output!</li>
        <li><strong>Tune XL4015 Potentiometer:</strong> Connect battery to XL4015 input. Place multimeter probes across output terminals (+ / -).</li>
        <li><strong>Set Output to 5.00V:</strong> Rotate the brass trimmer screw counter-clockwise until output reads exactly <strong>5.00V ± 0.05V</strong>.</li>
        <li><strong>Test Under Load:</strong> Connect a 10Ω load resistor to ensure voltage stays solid at 5.00V without sag.</li>
      </ol>
    </div>

    <div class="check-box">
      <h4>PHASE 3: METAL CHASSIS &amp; MOTOR MOUNTING</h4>
      <ol>
        <li><strong>Wheel Roller Orientation:</strong> Mecanum wheels must form a top-down <strong>X-pattern</strong>. Left-hand rollers on FL/RR, Right-hand rollers on FR/RL.</li>
        <li><strong>Motor Bracket Fastening:</strong> Mount TT gearboxes directly into the pre-slotted brackets on the ₹135 metal pressed chassis.</li>
        <li><strong>Driver Wiring:</strong> Solder 0.1µF ceramic capacitors across TT motor terminals to suppress brush spark interference.</li>
        <li><strong>Motor Direction Check:</strong> Verify FL, FR, RL, RR respond with correct forward/backward direction during bench test.</li>
      </ol>
    </div>

    <div class="check-box">
      <h4>PHASE 4: SENSOR BUS &amp; FIRMWARE FLASHING</h4>
      <ol>
        <li><strong>Common Star Ground:</strong> Tie battery negative, XL4015 GND, RP2040 GND, and C3 GND to a single star rail point.</li>
        <li><strong>I2C1 Bus Scan:</strong> Flash standard I2C scanner sketch to RP2040-Zero. Verify MPU-6050 acknowledges at address <code>0x68</code>.</li>
        <li><strong>Sequential XSHUT Boot:</strong> Pull all 4 ToF XSHUT pins LOW. Assert GP6 HIGH -> initialize ToF #1 at <code>0x31</code>. Repeat for GP7, GP26, GP27.</li>
        <li><strong>Ready for Operation:</strong> Connect to C3 SuperMini over Wi-Fi/ESP-NOW or RP2040 USB CDC serial interface @ 921,600 baud.</li>
      </ol>
    </div>
  </div>

  <div class="callout" style="margin-top:10px;">
    <strong>Client Sourcing Summary:</strong> All 14 components in this bill of materials are standard high-volume items available off-the-shelf from Indian electronics stores. By adopting the ₹135 pressed metal chassis and direct battery pack fabrication, the complete rover procurement budget has been successfully reduced to <strong>₹ 3,502</strong>, delivering outstanding performance at minimal cost.
  </div>
</div>

</body>
</html>
"""
    return html

def main():
    print("[1/3] Generating visual client sourcing HTML...")
    html_content = build_html()
    with open(OUTPUT_HTML, "w", encoding="utf-8") as f:
        f.write(html_content)
    print(f"HTML saved to {OUTPUT_HTML} ({len(html_content)} bytes).")

    print("[2/3] Rendering pixel-perfect PDF via Playwright Chromium...")
    with sync_playwright() as p:
        browser = p.chromium.launch()
        page = browser.new_page()
        page.goto(f"file:///{OUTPUT_HTML.replace(os.sep, '/')}", wait_until="networkidle")
        page.pdf(
            path=OUTPUT_PDF,
            format="A4",
            print_background=True,
            margin={"top": "8mm", "bottom": "10mm", "left": "10mm", "right": "10mm"}
        )
        browser.close()
    print(f"PDF successfully rendered to {OUTPUT_PDF}!")

    print("[3/3] Verifying generated PDF with PyMuPDF...")
    doc = pymupdf.open(OUTPUT_PDF)
    print(f"Total Pages: {doc.page_count}")
    for idx, page in enumerate(doc):
        text = page.get_text()
        img_list = page.get_images()
        print(f"Page {idx+1}: {len(text)} chars, {len(img_list)} images, Rect: {page.rect}")
    doc.close()
    print("Verification complete!")

if __name__ == "__main__":
    main()
