#pragma once
#include <stdint.h>

enum UiThemeId : uint8_t {
  THEME_OBSIDIAN = 0,
  THEME_TITANIUM,
  THEME_AVIONICS,
  THEME_AMBER,
  THEME_STEALTH,
  THEME_DAYLIGHT,
  THEME_COUNT
};

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | ((uint16_t)b >> 3));
}

struct UiThemePalette {
  const char *name;
  uint16_t bg;
  uint16_t bgGradBot;
  uint16_t card;
  uint16_t cardBot;
  uint16_t cardSel;
  uint16_t cardSelBot;
  uint16_t border;
  uint16_t borderHi;
  uint16_t grid;
  uint16_t gridDim;
  uint16_t text;
  uint16_t textSub;
  uint16_t textMuted;
  uint16_t accent;
  uint16_t accent2;
  uint16_t ok;
  uint16_t warn;
  uint16_t danger;
  uint16_t stripBg;
  uint16_t stripCard;
  uint16_t stripDiv;
  uint16_t swatch[3];
  bool isLight;
};

static const UiThemePalette UI_THEMES[THEME_COUNT] = {
  // 0: OBSIDIAN — Deep slate glass cockpit with cobalt & emerald accents
  {
    "OBSIDIAN",
    rgb565(9, 12, 17),     rgb565(14, 19, 28),
    rgb565(20, 27, 39),    rgb565(15, 21, 31),
    rgb565(26, 38, 56),    rgb565(19, 29, 44),
    rgb565(38, 50, 70),    rgb565(56, 189, 248),
    rgb565(30, 42, 60),    rgb565(18, 25, 36),
    rgb565(241, 245, 249), rgb565(168, 184, 204), rgb565(100, 116, 139),
    rgb565(56, 189, 248),  rgb565(96, 165, 250),
    rgb565(16, 185, 129),  rgb565(245, 158, 11),  rgb565(239, 68, 68),
    rgb565(6, 9, 13),      rgb565(16, 22, 33),    rgb565(42, 62, 92),
    {rgb565(15, 21, 31), rgb565(56, 189, 248), rgb565(16, 185, 129)},
    false
  },
  // 1: TITANIUM — Brushed CNC gunmetal & safety-orange hardware telemetry
  {
    "TITANIUM",
    rgb565(16, 18, 22),    rgb565(23, 26, 33),
    rgb565(29, 34, 43),    rgb565(22, 26, 34),
    rgb565(44, 34, 30),    rgb565(32, 25, 23),
    rgb565(54, 62, 74),    rgb565(255, 92, 26),
    rgb565(40, 46, 56),    rgb565(25, 29, 36),
    rgb565(248, 250, 252), rgb565(203, 213, 225), rgb565(113, 126, 145),
    rgb565(255, 92, 26),   rgb565(251, 146, 60),
    rgb565(34, 197, 94),   rgb565(245, 158, 11),  rgb565(239, 68, 68),
    rgb565(11, 13, 16),    rgb565(24, 28, 35),    rgb565(72, 54, 46),
    {rgb565(29, 34, 43), rgb565(255, 92, 26), rgb565(203, 213, 225)},
    false
  },
  // 2: AVIONICS — Aerospace primary flight display (midnight blue & avionics teal)
  {
    "AVIONICS",
    rgb565(6, 13, 26),     rgb565(11, 22, 42),
    rgb565(15, 31, 56),    rgb565(11, 24, 45),
    rgb565(20, 46, 80),    rgb565(14, 34, 62),
    rgb565(32, 62, 102),   rgb565(0, 212, 170),
    rgb565(24, 48, 82),    rgb565(14, 28, 48),
    rgb565(240, 249, 255), rgb565(165, 210, 235), rgb565(94, 136, 175),
    rgb565(0, 212, 170),   rgb565(56, 189, 248),
    rgb565(16, 185, 129),  rgb565(250, 204, 21),  rgb565(244, 63, 94),
    rgb565(4, 9, 18),      rgb565(12, 25, 48),    rgb565(30, 74, 108),
    {rgb565(15, 31, 56), rgb565(0, 212, 170), rgb565(56, 189, 248)},
    false
  },
  // 3: AMBER — Flight-deck night-vision phosphor amber
  {
    "AMBER NV",
    rgb565(11, 8, 5),      rgb565(18, 13, 8),
    rgb565(25, 18, 11),    rgb565(19, 14, 9),
    rgb565(44, 30, 14),    rgb565(32, 22, 10),
    rgb565(64, 46, 22),    rgb565(255, 176, 0),
    rgb565(42, 30, 15),    rgb565(24, 17, 9),
    rgb565(255, 234, 194), rgb565(225, 182, 112), rgb565(145, 110, 62),
    rgb565(255, 176, 0),   rgb565(245, 158, 11),
    rgb565(163, 230, 53),  rgb565(251, 146, 60),  rgb565(239, 68, 68),
    rgb565(7, 5, 3),       rgb565(22, 16, 10),    rgb565(76, 52, 22),
    {rgb565(25, 18, 11), rgb565(255, 176, 0), rgb565(255, 234, 194)},
    false
  },
  // 4: STEALTH — Low-glare tactical matte emerald
  {
    "STEALTH",
    rgb565(5, 8, 6),       rgb565(9, 15, 11),
    rgb565(13, 22, 16),    rgb565(10, 17, 12),
    rgb565(20, 38, 27),    rgb565(14, 28, 20),
    rgb565(30, 52, 38),    rgb565(52, 211, 153),
    rgb565(22, 38, 28),    rgb565(12, 22, 16),
    rgb565(220, 252, 231), rgb565(134, 239, 172), rgb565(74, 122, 92),
    rgb565(52, 211, 153),  rgb565(34, 197, 94),
    rgb565(74, 222, 128),  rgb565(234, 179, 8),   rgb565(220, 38, 38),
    rgb565(3, 5, 4),       rgb565(11, 18, 13),    rgb565(32, 66, 46),
    {rgb565(13, 22, 16), rgb565(52, 211, 153), rgb565(74, 222, 128)},
    false
  },
  // 5: DAYLIGHT — Sunlight-readable matte precision light mode
  {
    "DAYLIGHT",
    rgb565(236, 240, 245), rgb565(224, 231, 239),
    rgb565(255, 255, 255), rgb565(246, 248, 252),
    rgb565(219, 234, 254), rgb565(199, 222, 252),
    rgb565(198, 210, 224), rgb565(2, 132, 199),
    rgb565(206, 216, 228), rgb565(224, 231, 240),
    rgb565(15, 23, 42),    rgb565(51, 65, 85),    rgb565(100, 116, 139),
    rgb565(2, 132, 199),   rgb565(37, 99, 235),
    rgb565(5, 150, 105),   rgb565(217, 119, 6),   rgb565(220, 38, 38),
    rgb565(220, 227, 236), rgb565(255, 255, 255), rgb565(148, 163, 184),
    {rgb565(255, 255, 255), rgb565(2, 132, 199), rgb565(15, 23, 42)},
    true
  },
};

inline const UiThemePalette &uiTheme(uint8_t idx) {
  return UI_THEMES[idx < THEME_COUNT ? idx : 0];
}

inline uint16_t lerp565(uint16_t c0, uint16_t c1, uint8_t t8) {
  if (t8 == 0) return c0;
  if (t8 == 255) return c1;
  uint32_t it = 255u - t8;
  uint32_t r = ((uint32_t)((c0 >> 11) & 31u) * it + (uint32_t)((c1 >> 11) & 31u) * t8 + 127u) / 255u;
  uint32_t g = ((uint32_t)((c0 >> 5) & 63u) * it + (uint32_t)((c1 >> 5) & 63u) * t8 + 127u) / 255u;
  uint32_t b = ((uint32_t)(c0 & 31u) * it + (uint32_t)(c1 & 31u) * t8 + 127u) / 255u;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

inline uint16_t thermalRange565(uint16_t mm, const UiThemePalette &th) {
  if (mm < 220u) return th.danger;
  if (mm < 480u) {
    uint8_t t = (uint8_t)(((uint32_t)(mm - 220u) * 255u) / 260u);
    return lerp565(th.danger, th.warn, t);
  }
  if (mm < 900u) {
    uint8_t t = (uint8_t)(((uint32_t)(mm - 480u) * 255u) / 420u);
    return lerp565(th.warn, th.ok, t);
  }
  if (mm < 1750u) {
    uint8_t t = (uint8_t)(((uint32_t)(mm - 900u) * 255u) / 850u);
    return lerp565(th.ok, th.accent, t);
  }
  return lerp565(th.accent, th.grid, 110);
}
