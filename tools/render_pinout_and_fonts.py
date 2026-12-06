#!/usr/bin/env python3
"""Render exact ui_fonts.h crisp check + visual P1/P2 hardware pinout diagram."""
import re
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

OUT_DIR = Path(r"C:\Users\dell\.gemini\antigravity-cli\brain\fe41dae8-04be-4af2-a1ab-dfbf7a644198")
SCRATCH = OUT_DIR / "scratch"
FONT_HDR = Path(r"C:\Users\dell\Desktop\rover\s3_remote\ui_fonts.h")


def rgb888_to_565(r, g, b):
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def rgb565_to_888(c):
    return (((c >> 11) & 31) * 255 // 31, ((c >> 5) & 63) * 255 // 63, (c & 31) * 255 // 31)


def blend565(bg, fg, a8):
    if a8 == 0:
        return bg
    if a8 == 255:
        return fg
    ia = 255 - a8
    r = (((fg >> 11) & 31) * a8 + ((bg >> 11) & 31) * ia + 127) // 255
    g = (((fg >> 5) & 63) * a8 + ((bg >> 5) & 63) * ia + 127) // 255
    b = ((fg & 31) * a8 + (bg & 31) * ia + 127) // 255
    return (r << 11) | (g << 5) | b


def load_hdr_font(text, name):
    bmp_txt = text.split(f"{name}_BITMAP[]")[1].split("};")[0]
    bmp = [int(x, 16) for x in re.findall(r"0x[0-9A-Fa-f]+", bmp_txt)]
    gly_txt = text.split(f"{name}_GLYPHS[]")[1].split("};")[0]
    glyphs = [tuple(map(int, m)) for m in re.findall(r"\{(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(-?\d+),\s*(-?\d+)\}", gly_txt)]
    ascent = int(re.search(rf"{name}\s*=\s*\{{[^,]+,[^,]+,\s*\d+,\s*(\d+),", text).group(1))
    return bmp, glyphs, ascent


def draw_hdr_text(buf, w, h, fdata, x, y, s, col565):
    bmp, glyphs, ascent = fdata
    cx = x
    by = y + ascent
    for ch in s:
        code = 0x7F if ch == "°" else ord(ch)
        off, gw, gh, xadv, xoff, yoff = glyphs[code - 0x20]
        gx0 = cx + xoff
        gy0 = by + yoff
        for r in range(gh):
            py = gy0 + r
            if py < 0 or py >= h:
                continue
            for c in range(gw):
                px = gx0 + c
                if px < 0 or px >= w:
                    continue
                pidx = r * gw + c
                b = bmp[off + (pidx >> 1)]
                a4 = (b & 0x0F) if (pidx & 1) else (b >> 4)
                if a4:
                    a8 = a4 * 17
                    idx = py * w + px
                    buf[idx] = blend565(buf[idx], col565, a8)
        cx += xadv


def render_font_check():
    txt = FONT_HDR.read_text(encoding="utf-8")
    fonts = {n: load_hdr_font(txt, n) for n in ["FONT_MICRO", "FONT_UI", "FONT_BOLD", "FONT_MONO"]}
    W, H = 240, 240
    bg_obs = rgb888_to_565(9, 12, 17)
    card_obs = rgb888_to_565(20, 27, 39)
    buf = [bg_obs] * (W * H)
    for y in range(20, 145):
        for x in range(8, 232):
            buf[y * W + x] = card_obs
    for y in range(158, 235):
        for x in range(8, 232):
            buf[y * W + x] = rgb888_to_565(16, 22, 33)

    draw_hdr_text(buf, W, H, fonts["FONT_UI"], 14, 26, "AUTO MAP  |  UI Theme: OBSIDIAN", rgb888_to_565(241, 245, 249))
    draw_hdr_text(buf, W, H, fonts["FONT_BOLD"], 14, 48, "TITANIUM  #FF5C1A  141°", rgb888_to_565(255, 92, 26))
    draw_hdr_text(buf, W, H, fonts["FONT_UI"], 14, 72, "TOF 64cm   F-US 85cm   R-US CLR", rgb888_to_565(56, 189, 248))
    draw_hdr_text(buf, W, H, fonts["FONT_MICRO"], 14, 96, "IO7:E-STOP  |  KNOB:PWM  |  SW:3D RADAR", rgb888_to_565(168, 184, 204))
    draw_hdr_text(buf, W, H, fonts["FONT_MICRO"], 14, 115, "WARN RED -> ZERO BLUE BLEED", rgb888_to_565(239, 68, 68))

    draw_hdr_text(buf, W, H, fonts["FONT_MONO"], 14, 164, "AUTO MAP   CH01 OK", rgb888_to_565(16, 185, 129))
    draw_hdr_text(buf, W, H, fonts["FONT_MONO"], 14, 190, "TOF: 64cm HDG141°", rgb888_to_565(56, 189, 248))
    draw_hdr_text(buf, W, H, fonts["FONT_MONO"], 14, 214, "SPD+0.34m/s P: 85%", rgb888_to_565(241, 245, 249))

    im = Image.new("RGB", (W, H))
    im.putdata([rgb565_to_888(c) for c in buf])
    im.resize((480, 480), Image.Resampling.NEAREST).save(SCRATCH / "crisp_fonts_check.png")


def render_pin_diagram():
    W, H = 1320, 820
    im = Image.new("RGB", (W, H), (11, 15, 22))
    d = ImageDraw.Draw(im)

    f_title = ImageFont.truetype(r"C:\Windows\Fonts\segoeuib.ttf", 26)
    f_sub = ImageFont.truetype(r"C:\Windows\Fonts\segoeui.ttf", 16)
    f_hdr = ImageFont.truetype(r"C:\Windows\Fonts\segoeuib.ttf", 18)
    f_pin = ImageFont.truetype(r"C:\Windows\Fonts\consolab.ttf", 12)
    f_pin_hdr = ImageFont.truetype(r"C:\Windows\Fonts\consolab.ttf", 14)
    f_lbl = ImageFont.truetype(r"C:\Windows\Fonts\segoeui.ttf", 14)
    f_bold = ImageFont.truetype(r"C:\Windows\Fonts\segoeuib.ttf", 14)

    # Colors: tag -> (bg, border, text)
    TAGS = {
        "FREE": ((12, 48, 34), (16, 185, 129), (110, 231, 183)),
        "ENC":  ((12, 42, 62), (56, 189, 248), (125, 211, 252)),
        "USED": ((26, 33, 46), (71, 85, 105), (203, 213, 225)),
        "BAD":  ((62, 18, 22), (239, 68, 68), (252, 165, 165)),
        "PWR":  ((48, 36, 14), (245, 158, 11), (253, 224, 71)),
    }

    d.text((32, 22), "Waveshare ESP32-S3-Touch-LCD-2  —  Complete Pin & Encoder Wiring Diagram", fill=(241, 245, 249), font=f_title)
    d.text((32, 56), "Best 2nd Encoder Pin: GPIO 15 (Header P2, Pin 7) + Keep working GPIO 10 (Header P1, Pin 10)  |  Switch SW: GPIO 18 (P1 Pin 6)", fill=(110, 231, 183), font=f_sub)

    # Legend bar
    lx = 32
    for key, desc in [("FREE", "FREE / CLEAN (USE IO15!)"), ("ENC", "ENCODER WIRES"), ("USED", "OCCUPIED PERIPHERALS"), ("BAD", "AVOID (R6 10K GND / USB)"), ("PWR", "POWER / GND")]:
        bg, bd, tc = TAGS[key]
        d.rounded_rectangle([lx, 90, lx + 230, 118], 6, fill=bg, outline=bd, width=2)
        d.text((lx + 10, 96), desc, fill=tc, font=f_bold)
        lx += 245

    # Center PCB silhouette
    bx0, by0, bx1, by1 = 470, 142, 850, 720
    d.rounded_rectangle([bx0, by0, bx1, by1], 14, fill=(20, 27, 39), outline=(56, 189, 248), width=2)
    d.text((660, 162), "ESP32-S3-Touch-LCD-2", fill=(241, 245, 249), font=f_hdr, anchor="mm")
    d.text((660, 185), "16MB Flash | 8MB OPI PSRAM", fill=(148, 163, 184), font=f_lbl, anchor="mm")

    # USB-C port at bottom
    d.rounded_rectangle([610, 690, 710, 725], 5, fill=(51, 65, 85), outline=(148, 163, 184), width=2)
    d.text((660, 707), "USB-C (IO19/20)", fill=(248, 250, 252), font=f_lbl, anchor="mm")

    # Onboard hardwired box inside PCB
    d.rounded_rectangle([498, 212, 822, 430], 8, fill=(14, 19, 28), outline=(51, 65, 85), width=1)
    d.text((660, 228), "ONBOARD HARDWIRED TRACES", fill=(56, 189, 248), font=f_bold, anchor="mm")
    onboard = [
        ("IO47/48", "QMI8658 IMU I2C (4.7K PU)",       "USED"),
        ("IO3",     "QMI8658 INT1 (Internal)",          "USED"),
        ("IO5",     "Battery ADC (200K/100K)",          "USED"),
        ("IO0",     "BOOT Button (Download Mode)",      "USED"),
        ("IO19/20", "USB-C D- / D+ (DO NOT USE)",       "BAD"),
        ("IO17",    "CAM_PWDN + R6 10K GND (LOW)",      "BAD"),
        ("IO16",    "TWI_CLK + R5 4.7K to 3.3V",        "ENC"),
        ("IO21",    "TWI_SDA + R4 4.7K to 3.3V",        "USED"),
    ]
    oy = 248
    for g, nm, k in onboard:
        _, _, tc = TAGS[k]
        d.text((510, oy), f"{g:<8} {nm}", fill=tc, font=f_pin)
        oy += 21

    # Recommended wiring callout inside PCB lower area
    d.rounded_rectangle([498, 448, 822, 668], 8, fill=(12, 42, 32), outline=(16, 185, 129), width=2)
    d.text((660, 468), "RECOMMENDED ENCODER WIRING", fill=(110, 231, 183), font=f_bold, anchor="mm")
    rec_lines = [
        "1. Phase A / CLK : IO10 (P1 Pin 10)  [OK!]",
        "2. Phase B / DT  : IO15 (P2 Pin 7)   [MOVE HERE!]",
        "3. Push SW       : IO18 (P1 Pin 6)   [KEEP]",
        "4. Common GND    : GND  (P1-13 / P2-2)",
        "5. Pull-ups      : Internal 45K (Clean!)",
        "",
        "Firmware now auto-detects IO10 + IO15",
        "(or set CFG -> Enc DT Pin = 10+15).",
        "If continuous knob: Enc Mode = Cont.",
    ]
    ry = 488
    for line in rec_lines:
        d.text((512, ry), line, fill=(220, 252, 231), font=f_lbl)
        ry += 19

    # Header P1 (Left: Pins 1..14)
    p1 = [
        (1,  "IO2",  "Joystick VRx (ADC1)",            "USED"),
        (2,  "IO4",  "Joystick VRy (ADC1)",            "USED"),
        (3,  "IO6",  "Joystick Switch SW",             "USED"),
        (4,  "IO16", "Old Enc CLK (4.7K R5 PU)",       "ENC"),
        (5,  "IO17", "AVOID: 10K R6 Pulldown GND",     "BAD"),
        (6,  "IO18", "Encoder Push Switch (SW)",       "ENC"),
        (7,  "IO21", "Haptic Motor PWM (Q1 Gate)",     "USED"),
        (8,  "IO8",  "Button 2 (Boost/Clutch)",        "USED"),
        (9,  "IO7",  "Button 1 (Brake/E-Stop)",        "USED"),
        (10, "IO10", "Encoder Pin 1 (CLEAN - OK!)",     "ENC"),
        (11, "IO20", "RESERVED: USB-C D+ (No Touch)",  "BAD"),
        (12, "IO19", "RESERVED: USB-C D- (No Touch)",  "BAD"),
        (13, "GND",  "Common System Ground",           "PWR"),
        (14, "5V",   "5V Power Rail",                  "PWR"),
    ]

    p2 = [
        (1,  "3V3",  "3.3V Regulated Power",           "PWR"),
        (2,  "GND",  "Common Ground (LCD / Enc)",      "PWR"),
        (3,  "IO43", "FREE (UART0 TX -ROM boot blip)", "FREE"),
        (4,  "IO44", "FREE (UART0 RX -Clean Spare)",   "FREE"),
        (5,  "IO47", "OCCUPIED: Onboard IMU SCL",      "USED"),
        (6,  "IO48", "OCCUPIED: Onboard IMU SDA",      "USED"),
        (7,  "IO15", "FREE BEST: Move 2nd Enc Here!",  "FREE"),
        (8,  "IO13", "OCCUPIED: ST7789 LCD DC",        "USED"),
        (9,  "IO11", "OCCUPIED: ST7789 LCD MOSI",      "USED"),
        (10, "IO12", "OCCUPIED: ST7789 LCD SCLK",      "USED"),
        (11, "IO14", "OCCUPIED: ST7789 LCD RST",       "USED"),
        (12, "IO9",  "OCCUPIED: ST7789 LCD BL PWM",    "USED"),
        (13, "GND",  "Power Ground",                   "PWR"),
        (14, "VBAT", "LiPo Battery Positive (+)",      "PWR"),
    ]

    d.text((220, 134), "HEADER P1 (14 PINS)", fill=(241, 245, 249), font=f_hdr, anchor="mm")
    d.text((1100, 134), "HEADER P2 (14 PINS)", fill=(241, 245, 249), font=f_hdr, anchor="mm")

    y0 = 152
    rowH = 40
    for idx, (pin, gpio, role, key) in enumerate(p1):
        y = y0 + idx * rowH
        bg, bd, tc = TAGS[key]
        d.rounded_rectangle([24, y, 420, y + 32], 6, fill=bg, outline=bd, width=2 if key in ("ENC", "FREE", "BAD") else 1)
        d.text((34, y + 8), f"P1-{pin:<2}", fill=(148, 163, 184), font=f_pin_hdr)
        d.text((82, y + 8), f"{gpio:<4}", fill=tc, font=f_bold)
        d.text((134, y + 8), role, fill=tc, font=f_lbl)
        # PCB header pad dot + trace wire
        d.line([(420, y + 16), (484, y + 16)], fill=bd, width=2)
        d.ellipse([480, y + 11, 490, y + 21], fill=bd, outline=(255, 255, 255))

    for idx, (pin, gpio, role, key) in enumerate(p2):
        y = y0 + idx * rowH
        bg, bd, tc = TAGS[key]
        d.rounded_rectangle([900, y, 1296, y + 32], 6, fill=bg, outline=bd, width=3 if pin == 7 else (2 if key in ("ENC", "FREE", "BAD") else 1))
        d.text((910, y + 8), f"P2-{pin:<2}", fill=(148, 163, 184), font=f_pin_hdr)
        d.text((958, y + 8), f"{gpio:<4}", fill=tc, font=f_bold)
        d.text((1010, y + 8), role, fill=tc, font=f_lbl)
        d.line([(836, y + 16), (900, y + 16)], fill=bd, width=2)
        d.ellipse([830, y + 11, 840, y + 21], fill=bd, outline=(255, 255, 255))

    d.text((660, 775), "Note: 7-pin ST7789 LCD has CS tied to GND internally, leaving P2 Pin 7 (IO15) 100% free & clean with zero onboard pullup/pulldown resistors.", fill=(148, 163, 184), font=f_sub, anchor="mm")
    im.save(OUT_DIR / "s3_pinout_diagram.png")
    print("GENERATED_PNGS")


if __name__ == "__main__":
    render_font_check()
    render_pin_diagram()
