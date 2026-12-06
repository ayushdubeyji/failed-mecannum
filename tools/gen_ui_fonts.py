#!/usr/bin/env python3
"""Generate packed 4-bit anti-aliased PROGMEM bitmap fonts for ESP32-S3 ST7789 HUD."""

from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

OUT_HDR = Path(r"C:\Users\dell\Desktop\rover\s3_remote\ui_fonts.h")

FONTS = [
    ("FONT_MICRO", r"C:\Windows\Fonts\segoeuib.ttf", 10),
    ("FONT_UI", r"C:\Windows\Fonts\segoeuib.ttf", 12),
    ("FONT_BOLD", r"C:\Windows\Fonts\segoeuib.ttf", 14),
    ("FONT_MONO", r"C:\Windows\Fonts\consolab.ttf", 15),
    ("FONT_HERO", r"C:\Windows\Fonts\segoeuib.ttf", 19),
]

FIRST_CH = 0x20
LAST_CH = 0x7F  # 0x7F = degree symbol (°)


def pack_font(name: str, ttf_path: str, px_size: int) -> tuple[str, int]:
    font = ImageFont.truetype(ttf_path, px_size)
    ascent_m, descent_m = font.getmetrics()
    line_h = max(px_size + 2, ascent_m + descent_m)
    ascent = ascent_m

    # Measure max height across ASCII + deg to ensure canvas fits comfortably
    cw, ch = 64, 64
    base_x, base_y = 20, 44

    bitmap_bytes = bytearray()
    glyph_entries = []

    for code in range(FIRST_CH, LAST_CH + 1):
        ch_str = "\u00B0" if code == 0x7F else chr(code)
        img = Image.new("L", (cw, ch), 0)
        draw = ImageDraw.Draw(img)
        draw.text((base_x, base_y), ch_str, font=font, fill=255, anchor="ls")
        bbox = img.getbbox()
        x_adv = max(1, min(127, int(round(font.getlength(ch_str)))))

        if bbox is None:
            glyph_entries.append((len(bitmap_bytes), 0, 0, x_adv, 0, 0, ch_str))
            continue

        bx0, by0, bx1, by1 = bbox
        gw = min(63, bx1 - bx0)
        gh = min(63, by1 - by0)
        x_off = max(-64, min(63, bx0 - base_x))
        y_off = max(-64, min(63, by0 - base_y))
        off = len(bitmap_bytes)

        px_data = img.load()
        cur_byte = 0
        has_hi = False
        for r in range(gh):
            for c in range(gw):
                v = px_data[bx0 + c, by0 + r]
                if px_size <= 13:
                    if v < 40:
                        v = 0
                    elif v >= 155:
                        v = 255
                    else:
                        v = int(round(((v - 40) / 115.0) * 255.0))
                else:
                    v = int(round(((v / 255.0) ** 0.75) * 255.0)) if v > 18 else 0
                q = (v + 8) // 17  # 0..15 quantized 4-bit alpha
                if q > 15:
                    q = 15
                if not has_hi:
                    cur_byte = (q << 4) & 0xF0
                    has_hi = True
                else:
                    bitmap_bytes.append(cur_byte | (q & 0x0F))
                    has_hi = False
        if has_hi:
            bitmap_bytes.append(cur_byte)

        glyph_entries.append((off, gw, gh, x_adv, x_off, y_off, ch_str))

    lines = []
    lines.append(f"static const uint8_t {name}_BITMAP[] PROGMEM = {{")
    for i in range(0, len(bitmap_bytes), 16):
        chunk = ", ".join(f"0x{b:02X}" for b in bitmap_bytes[i : i + 16])
        lines.append(f"  {chunk},")
    lines.append("};")
    lines.append("")
    lines.append(f"static const UiGlyph {name}_GLYPHS[] PROGMEM = {{")
    for idx, (off, gw, gh, x_adv, x_off, y_off, ch_str) in enumerate(glyph_entries):
        code = FIRST_CH + idx
        safe_lbl = "deg" if code == 0x7F else ("bsl" if code == 0x5C else ch_str)
        lines.append(f"  {{{off}, {gw}, {gh}, {x_adv}, {x_off}, {y_off}}}, // 0x{code:02X} '{safe_lbl}'")
    lines.append("};")
    lines.append("")
    lines.append(f"static const UiFont {name} = {{")
    lines.append(f"  {name}_BITMAP, {name}_GLYPHS, {line_h}, {ascent}, 0x{FIRST_CH:02X}, 0x{LAST_CH:02X}")
    lines.append("};")
    lines.append("")
    return "\n".join(lines), len(bitmap_bytes)


def main() -> None:
    hdr = [
        "#pragma once",
        "#include <stdint.h>",
        "#if defined(ARDUINO)",
        "  #include <pgmspace.h>",
        "#else",
        "  #ifndef PROGMEM",
        "    #define PROGMEM",
        "  #endif",
        "  #ifndef pgm_read_byte",
        "    #define pgm_read_byte(addr) (*(const uint8_t *)(addr))",
        "  #endif",
        "#endif",
        "",
        "struct UiGlyph {",
        "  uint32_t offset;",
        "  uint8_t w;",
        "  uint8_t h;",
        "  uint8_t xAdv;",
        "  int8_t xOff;",
        "  int8_t yOff;",
        "};",
        "",
        "struct UiFont {",
        "  const uint8_t *bitmap;",
        "  const UiGlyph *glyphs;",
        "  uint8_t lineH;",
        "  uint8_t ascent;",
        "  uint8_t firstChar;",
        "  uint8_t lastChar;",
        "};",
        "",
    ]

    total_bytes = 0
    for name, path, sz in FONTS:
        block, bcount = pack_font(name, path, sz)
        hdr.append(block)
        total_bytes += bcount
        print(f"{name}: {bcount} bitmap bytes")

    OUT_HDR.write_text("\n".join(hdr), encoding="utf-8")
    print(f"Wrote {OUT_HDR} (total bitmap data: {total_bytes} bytes)")


if __name__ == "__main__":
    main()
