#pragma once
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <math.h>
#include <algorithm>
#include "ui_fonts.h"
#include "ui_theme.h"

namespace UiGfx {

constexpr int FB_W = 240;
constexpr int FB_H = 240;

enum TextAlign : uint8_t {
  ALIGN_LEFT = 0,
  ALIGN_CENTER,
  ALIGN_RIGHT
};

inline uint16_t blend565(uint16_t bg, uint16_t fg, uint8_t a8) {
  if (a8 == 0) return bg;
  if (a8 == 255) return fg;
  const uint32_t rb_bg = bg & 0xF81Fu;
  const uint32_t g_bg = bg & 0x07E0u;
  const uint32_t rb_fg = fg & 0xF81Fu;
  const uint32_t g_fg = fg & 0x07E0u;
  const uint32_t a = a8;
  const uint32_t ia = 255u - a;
  const uint32_t rb = ((rb_fg * a + rb_bg * ia + 0x00800080u) >> 8) & 0xF81Fu;
  const uint32_t g = ((g_fg * a + g_bg * ia + 0x00004000u) >> 8) & 0x07E0u;
  return (uint16_t)(rb | g);
}

inline void putPx(uint16_t *fb, int x, int y, uint16_t col) {
  if ((unsigned)x < FB_W && (unsigned)y < FB_H) {
    fb[y * FB_W + x] = col;
  }
}

inline void putPxA(uint16_t *fb, int x, int y, uint16_t col, uint8_t a8) {
  if ((unsigned)x >= FB_W || (unsigned)y >= FB_H || a8 == 0) return;
  uint16_t &dst = fb[y * FB_W + x];
  dst = (a8 == 255) ? col : blend565(dst, col, a8);
}

inline void drawHLine(uint16_t *fb, int x, int y, int w, uint16_t col, uint8_t a8 = 255) {
  if ((unsigned)y >= FB_H || w <= 0 || a8 == 0) return;
  int x0 = x < 0 ? 0 : x;
  int x1 = (x + w > FB_W) ? FB_W : (x + w);
  if (x0 >= x1) return;
  uint16_t *row = fb + y * FB_W;
  if (a8 == 255) {
    for (int i = x0; i < x1; ++i) row[i] = col;
  } else {
    for (int i = x0; i < x1; ++i) row[i] = blend565(row[i], col, a8);
  }
}

inline void drawVLine(uint16_t *fb, int x, int y, int h, uint16_t col, uint8_t a8 = 255) {
  if ((unsigned)x >= FB_W || h <= 0 || a8 == 0) return;
  int y0 = y < 0 ? 0 : y;
  int y1 = (y + h > FB_H) ? FB_H : (y + h);
  if (y0 >= y1) return;
  if (a8 == 255) {
    for (int j = y0; j < y1; ++j) fb[j * FB_W + x] = col;
  } else {
    for (int j = y0; j < y1; ++j) {
      uint16_t &dst = fb[j * FB_W + x];
      dst = blend565(dst, col, a8);
    }
  }
}

static __attribute__((noinline)) void fillRectVGrad(uint16_t *fb, int x, int y, int w, int h, uint16_t cTop, uint16_t cBot) {
  if (w <= 0 || h <= 0) return;
  int y0 = y < 0 ? 0 : y;
  int y1 = (y + h > FB_H) ? FB_H : (y + h);
  for (int yy = y0; yy < y1; ++yy) {
    uint8_t t = (h > 1) ? (uint8_t)(((yy - y) * 255) / (h - 1)) : 0;
    uint16_t c = (cTop == cBot) ? cTop : lerp565(cTop, cBot, t);
    drawHLine(fb, x, yy, w, c, 255);
  }
}

static __attribute__((noinline)) void fillRoundRectAA(uint16_t *fb, int x, int y, int w, int h, int r, uint16_t cTop, uint16_t cBot) {
  if (w <= 0 || h <= 0) return;
  if (r <= 0) { fillRectVGrad(fb, x, y, w, h, cTop, cBot); return; }
  if (r * 2 > w) r = w / 2;
  if (r * 2 > h) r = h / 2;

  const float rf = (float)r;
  const float xL = (float)x + rf - 0.5f;
  const float xR = (float)(x + w) - rf - 0.5f;
  const float yT = (float)y + rf - 0.5f;
  const float yB = (float)(y + h) - rf - 0.5f;

  int y0 = y < 0 ? 0 : y;
  int y1 = (y + h > FB_H) ? FB_H : (y + h);
  int x0 = x < 0 ? 0 : x;
  int x1 = (x + w > FB_W) ? FB_W : (x + w);

  for (int py = y0; py < y1; ++py) {
    uint8_t gradT = (h > 1) ? (uint8_t)(((py - y) * 255) / (h - 1)) : 0;
    uint16_t rowCol = (cTop == cBot) ? cTop : lerp565(cTop, cBot, gradT);

    float dy = 0.0f;
    if ((float)py < yT) dy = yT - (float)py;
    else if ((float)py > yB) dy = (float)py - yB;

    if (dy <= 0.0f) {
      drawHLine(fb, x0, py, x1 - x0, rowCol, 255);
      continue;
    }

    int innerX0 = x + r;
    int innerX1 = x + w - r;
    if (innerX0 < x0) innerX0 = x0;
    if (innerX1 > x1) innerX1 = x1;
    if (innerX1 > innerX0) {
      drawHLine(fb, innerX0, py, innerX1 - innerX0, rowCol, 255);
    }

    // Left rounded corner pixels
    int lEnd = (x + r < x1) ? (x + r) : x1;
    for (int px = x0; px < lEnd; ++px) {
      float dx = xL - (float)px;
      float d = sqrtf(dx * dx + dy * dy) - rf;
      if (d <= -0.5f) fb[py * FB_W + px] = rowCol;
      else if (d < 0.5f) {
        uint8_t a = (uint8_t)((0.5f - d) * 255.0f);
        putPxA(fb, px, py, rowCol, a);
      }
    }
    // Right rounded corner pixels
    int rStart = (x + w - r > x0) ? (x + w - r) : x0;
    for (int px = rStart; px < x1; ++px) {
      float dx = (float)px - xR;
      float d = sqrtf(dx * dx + dy * dy) - rf;
      if (d <= -0.5f) fb[py * FB_W + px] = rowCol;
      else if (d < 0.5f) {
        uint8_t a = (uint8_t)((0.5f - d) * 255.0f);
        putPxA(fb, px, py, rowCol, a);
      }
    }
  }
}

static __attribute__((noinline)) void drawRoundRectAA(uint16_t *fb, int x, int y, int w, int h, int r, uint16_t col, uint8_t a8 = 255) {
  if (w <= 1 || h <= 1 || a8 == 0) return;
  if (r * 2 > w) r = w / 2;
  if (r * 2 > h) r = h / 2;

  const float rf = (float)r;
  const float xL = (float)x + rf - 0.5f;
  const float xR = (float)(x + w) - rf - 0.5f;
  const float yT = (float)y + rf - 0.5f;
  const float yB = (float)(y + h) - rf - 0.5f;

  // Straight edges
  drawHLine(fb, x + r, y, w - 2 * r, col, a8);
  drawHLine(fb, x + r, y + h - 1, w - 2 * r, col, a8);
  drawVLine(fb, x, y + r, h - 2 * r, col, a8);
  drawVLine(fb, x + w - 1, y + r, h - 2 * r, col, a8);

  if (r <= 0) return;
  auto strokeCorner = [&](int px0, int py0, int px1, int py1, float cx, float cy) {
    for (int py = py0; py < py1; ++py) {
      if ((unsigned)py >= FB_H) continue;
      float dy = (float)py - cy;
      for (int px = px0; px < px1; ++px) {
        if ((unsigned)px >= FB_W) continue;
        float dx = (float)px - cx;
        float dist = fabsf(sqrtf(dx * dx + dy * dy) - (rf - 0.5f));
        if (dist < 1.0f) {
          uint8_t cov = (uint8_t)((1.0f - dist) * (float)a8);
          putPxA(fb, px, py, col, cov);
        }
      }
    }
  };
  strokeCorner(x, y, x + r, y + r, xL, yT);
  strokeCorner(x + w - r, y, x + w, y + r, xR, yT);
  strokeCorner(x, y + h - r, x + r, y + h, xL, yB);
  strokeCorner(x + w - r, y + h - r, x + w, y + h, xR, yB);
}

static __attribute__((noinline)) void drawCard(uint16_t *fb, int x, int y, int w, int h, int r,
                     const UiThemePalette &th, bool active = false, uint16_t accentCol = 0) {
  uint16_t cTop = active ? th.cardSel : th.card;
  uint16_t cBot = active ? th.cardSelBot : th.cardBot;
  fillRoundRectAA(fb, x, y, w, h, r, cTop, cBot);
  if (!th.isLight) {
    drawHLine(fb, x + r, y + 1, w - 2 * r, rgb565(255, 255, 255), active ? 22 : 12);
  }
  uint16_t bCol = active ? (accentCol ? accentCol : th.borderHi) : th.border;
  drawRoundRectAA(fb, x, y, w, h, r, bCol, active ? 225 : 190);
  if (active && accentCol != 0 && h > 8) {
    drawVLine(fb, x + 2, y + r, h - 2 * r, accentCol, 240);
    drawVLine(fb, x + 3, y + r, h - 2 * r, accentCol, 150);
  }
}

static __attribute__((noinline)) void drawLineAA(uint16_t *fb, float x0, float y0, float x1, float y1, uint16_t col, uint8_t a8 = 255) {
  if (a8 == 0) return;
  bool steep = fabsf(y1 - y0) > fabsf(x1 - x0);
  if (steep) { std::swap(x0, y0); std::swap(x1, y1); }
  if (x0 > x1) { std::swap(x0, x1); std::swap(y0, y1); }
  float dx = x1 - x0;
  float dy = y1 - y0;
  float grad = (dx < 1e-4f) ? 1.0f : (dy / dx);

  auto plot = [&](int x, int y, float f) {
    int alpha = (int)(f * (float)a8);
    if (alpha <= 0) return;
    if (alpha > 255) alpha = 255;
    if (steep) putPxA(fb, y, x, col, (uint8_t)alpha);
    else putPxA(fb, x, y, col, (uint8_t)alpha);
  };

  float xend = floorf(x0 + 0.5f);
  float yend = y0 + grad * (xend - x0);
  float xgap = 1.0f - (x0 + 0.5f - floorf(x0 + 0.5f));
  int xpxl1 = (int)xend;
  int ypxl1 = (int)floorf(yend);
  float frac = yend - (float)ypxl1;
  plot(xpxl1, ypxl1, (1.0f - frac) * xgap);
  plot(xpxl1, ypxl1 + 1, frac * xgap);
  float intery = yend + grad;

  xend = floorf(x1 + 0.5f);
  yend = y1 + grad * (xend - x1);
  xgap = x1 + 0.5f - floorf(x1 + 0.5f);
  int xpxl2 = (int)xend;
  int ypxl2 = (int)floorf(yend);
  frac = yend - (float)ypxl2;
  plot(xpxl2, ypxl2, (1.0f - frac) * xgap);
  plot(xpxl2, ypxl2 + 1, frac * xgap);

  for (int x = xpxl1 + 1; x < xpxl2; ++x) {
    int iy = (int)floorf(intery);
    float rf = intery - (float)iy;
    plot(x, iy, 1.0f - rf);
    plot(x, iy + 1, rf);
    intery += grad;
  }
}

static __attribute__((noinline)) void drawLineAAClip(uint16_t *fb, float x0, float y0, float x1, float y1,
                           int cx0, int cy0, int cx1, int cy1, uint16_t col, uint8_t a8 = 255) {
  // Liang-Barsky clip
  float dx = x1 - x0, dy = y1 - y0;
  float t0 = 0.0f, t1 = 1.0f;
  auto clipEdge = [&](float p, float q) -> bool {
    if (fabsf(p) < 1e-6f) return q >= 0.0f;
    float r = q / p;
    if (p < 0.0f) {
      if (r > t1) return false;
      if (r > t0) t0 = r;
    } else {
      if (r < t0) return false;
      if (r < t1) t1 = r;
    }
    return true;
  };
  if (!clipEdge(-dx, x0 - (float)cx0)) return;
  if (!clipEdge(dx, (float)cx1 - x0)) return;
  if (!clipEdge(-dy, y0 - (float)cy0)) return;
  if (!clipEdge(dy, (float)cy1 - y0)) return;
  drawLineAA(fb, x0 + t0 * dx, y0 + t0 * dy, x0 + t1 * dx, y0 + t1 * dy, col, a8);
}

static __attribute__((noinline)) void fillCircleAA(uint16_t *fb, float cx, float cy, float r, uint16_t col, uint8_t a8 = 255) {
  if (r <= 0.0f || a8 == 0) return;
  int x0 = std::max(0, (int)floorf(cx - r - 1.0f));
  int x1 = std::min(FB_W - 1, (int)ceilf(cx + r + 1.0f));
  int y0 = std::max(0, (int)floorf(cy - r - 1.0f));
  int y1 = std::min(FB_H - 1, (int)ceilf(cy + r + 1.0f));
  for (int y = y0; y <= y1; ++y) {
    float dy = (float)y - cy;
    for (int x = x0; x <= x1; ++x) {
      float dx = (float)x - cx;
      float d = sqrtf(dx * dx + dy * dy) - r;
      if (d <= -0.5f) putPxA(fb, x, y, col, a8);
      else if (d < 0.5f) {
        uint8_t cov = (uint8_t)((0.5f - d) * (float)a8);
        putPxA(fb, x, y, col, cov);
      }
    }
  }
}

static __attribute__((noinline)) void drawCircleAA(uint16_t *fb, float cx, float cy, float r, uint16_t col, uint8_t a8 = 255) {
  if (r <= 0.0f || a8 == 0) return;
  int x0 = std::max(0, (int)floorf(cx - r - 1.5f));
  int x1 = std::min(FB_W - 1, (int)ceilf(cx + r + 1.5f));
  int y0 = std::max(0, (int)floorf(cy - r - 1.5f));
  int y1 = std::min(FB_H - 1, (int)ceilf(cy + r + 1.5f));
  for (int y = y0; y <= y1; ++y) {
    float dy = (float)y - cy;
    for (int x = x0; x <= x1; ++x) {
      float dx = (float)x - cx;
      float d = fabsf(sqrtf(dx * dx + dy * dy) - r);
      if (d < 1.0f) {
        uint8_t cov = (uint8_t)((1.0f - d) * (float)a8);
        putPxA(fb, x, y, col, cov);
      }
    }
  }
}

// Bearing angle radians: 0 = Top (Up, -Y), +PI/2 = Right (+X), PI = Bottom (+Y)
static __attribute__((noinline)) void drawBearingArcAA(uint16_t *fb, float cx, float cy, float r,
                             float radStart, float radEnd, float thickness,
                             uint16_t col, uint8_t a8 = 255, int segs = 12) {
  if (segs < 2 || a8 == 0) return;
  float px = cx + sinf(radStart) * r;
  float py = cy - cosf(radStart) * r;
  for (int s = 1; s <= segs; ++s) {
    float ang = radStart + (radEnd - radStart) * ((float)s / (float)segs);
    float nx = cx + sinf(ang) * r;
    float ny = cy - cosf(ang) * r;
    drawLineAAClip(fb, px, py, nx, ny, 0, 0, FB_W - 1, FB_H - 1, col, a8);
    if (thickness >= 1.5f) {
      float px2 = cx + sinf(ang - (radEnd - radStart) / segs) * (r + 1.1f);
      float py2 = cy - cosf(ang - (radEnd - radStart) / segs) * (r + 1.1f);
      float nx2 = cx + sinf(ang) * (r + 1.1f);
      float ny2 = cy - cosf(ang) * (r + 1.1f);
      drawLineAAClip(fb, px2, py2, nx2, ny2, 0, 0, FB_W - 1, FB_H - 1, col, (uint8_t)((int)a8 * 200 / 255));
    }
    px = nx;
    py = ny;
  }
}

static __attribute__((noinline)) void fillTriangleClip(uint16_t *fb, float x0, float y0, float x1, float y1, float x2, float y2,
                             int cx0, int cy0, int cx1, int cy1, uint16_t col, uint8_t a8 = 255) {
  int minX = std::max(cx0, (int)floorf(std::min(x0, std::min(x1, x2))));
  int maxX = std::min(cx1, (int)ceilf(std::max(x0, std::max(x1, x2))));
  int minY = std::max(cy0, (int)floorf(std::min(y0, std::min(y1, y2))));
  int maxY = std::min(cy1, (int)ceilf(std::max(y0, std::max(y1, y2))));
  float area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
  if (fabsf(area) < 0.1f) return;
  float s = (area > 0.0f) ? 1.0f : -1.0f;
  for (int py = minY; py <= maxY; ++py) {
    float fy = (float)py + 0.5f;
    for (int px = minX; px <= maxX; ++px) {
      float fx = (float)px + 0.5f;
      float w0 = ((x1 - x0) * (fy - y0) - (y1 - y0) * (fx - x0)) * s;
      float w1 = ((x2 - x1) * (fy - y1) - (y2 - y1) * (fx - x1)) * s;
      float w2 = ((x0 - x2) * (fy - y2) - (y0 - y2) * (fx - x2)) * s;
      if (w0 >= -0.35f && w1 >= -0.35f && w2 >= -0.35f) {
        putPxA(fb, px, py, col, a8);
      }
    }
  }
  drawLineAAClip(fb, x0, y0, x1, y1, cx0, cy0, cx1, cy1, col, a8);
  drawLineAAClip(fb, x1, y1, x2, y2, cx0, cy0, cx1, cy1, col, a8);
  drawLineAAClip(fb, x2, y2, x0, y0, cx0, cy0, cx1, cy1, col, a8);
}

inline int measureTextAA(const UiFont &font, const char *str) {
  if (!str) return 0;
  int w = 0;
  for (const uint8_t *p = (const uint8_t *)str; *p; ++p) {
    uint8_t ch = *p;
    if (ch < font.firstChar || ch > font.lastChar) ch = '?';
    const UiGlyph &g = font.glyphs[ch - font.firstChar];
    w += g.xAdv;
  }
  return w;
}

static __attribute__((noinline)) void drawTextAA(uint16_t *fb, const UiFont &font, int x, int y, const char *str,
                       uint16_t col, TextAlign align = ALIGN_LEFT, uint8_t a8 = 255) {
  if (!fb || !str || a8 == 0) return;
  int curX = x;
  if (align != ALIGN_LEFT) {
    int tw = measureTextAA(font, str);
    curX = (align == ALIGN_CENTER) ? (x - tw / 2) : (x - tw);
  }
  int baseY = y + font.ascent;
  for (const uint8_t *p = (const uint8_t *)str; *p; ++p) {
    uint8_t ch = *p;
    if (ch < font.firstChar || ch > font.lastChar) ch = '?';
    const UiGlyph &g = font.glyphs[ch - font.firstChar];
    int gx0 = curX + g.xOff;
    int gy0 = baseY + g.yOff;
    for (int r = 0; r < (int)g.h; ++r) {
      int py = gy0 + r;
      if ((unsigned)py >= FB_H) continue;
      int rowBase = r * g.w;
      for (int c = 0; c < (int)g.w; ++c) {
        int px = gx0 + c;
        if ((unsigned)px >= FB_W) continue;
        int pixIdx = rowBase + c;
        uint8_t packed = pgm_read_byte(&font.bitmap[g.offset + (pixIdx >> 1)]);
        uint8_t a4 = (pixIdx & 1) ? (packed & 0x0Fu) : (packed >> 4);
        if (a4 == 0) continue;
        uint8_t alpha = (uint8_t)(((uint16_t)a4 * 17u * a8) / 255u);
        putPxA(fb, px, py, col, alpha);
      }
    }
    curX += g.xAdv;
  }
}

static __attribute__((noinline)) void drawPrintfAA(uint16_t *fb, const UiFont &font, int x, int y, uint16_t col,
                         TextAlign align, const char *fmt, ...) {
  char buf[96];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  drawTextAA(fb, font, x, y, buf, col, align);
}

static __attribute__((noinline)) void drawCapsuleBar(uint16_t *fb, int x, int y, int w, int h, float frac,
                           uint16_t trackCol, uint16_t fillCol) {
  int r = std::max(1, h / 2);
  fillRoundRectAA(fb, x, y, w, h, r, trackCol, trackCol);
  if (frac < 0.0f) frac = 0.0f;
  if (frac > 1.0f) frac = 1.0f;
  int fw = (int)lroundf(frac * (float)w);
  if (fw >= 2) {
    fillRoundRectAA(fb, x, y, fw, h, std::min(r, fw / 2), fillCol, lerp565(fillCol, trackCol, 48));
  }
}

static __attribute__((noinline)) void drawBipolarBar(uint16_t *fb, int x, int y, int w, int h, float signedFrac,
                           uint16_t trackCol, uint16_t posCol, uint16_t negCol, uint16_t tickCol) {
  int r = std::max(1, h / 2);
  fillRoundRectAA(fb, x, y, w, h, r, trackCol, trackCol);
  int mid = x + w / 2;
  drawVLine(fb, mid, y, h, tickCol, 180);
  if (signedFrac > 1.0f) signedFrac = 1.0f;
  if (signedFrac < -1.0f) signedFrac = -1.0f;
  int len = (int)lroundf(fabsf(signedFrac) * (float)(w / 2 - 1));
  if (len >= 2) {
    if (signedFrac > 0.0f) {
      fillRoundRectAA(fb, mid, y + 1, len, h - 2, std::min(r, len / 2), posCol, lerp565(posCol, trackCol, 40));
    } else {
      fillRoundRectAA(fb, mid - len, y + 1, len, h - 2, std::min(r, len / 2), negCol, lerp565(negCol, trackCol, 40));
    }
  }
}

static __attribute__((noinline)) void drawPill(uint16_t *fb, int x, int y, int w, int h,
                     uint16_t bgTint, uint16_t borderCol,
                     const char *label, const UiFont &font, uint16_t textCol,
                     uint16_t dotCol = 0) {
  int r = std::max(2, h / 2 - 1);
  fillRoundRectAA(fb, x, y, w, h, r, bgTint, lerp565(bgTint, borderCol, 24));
  drawRoundRectAA(fb, x, y, w, h, r, borderCol, 220);
  int ty = y + (h - (int)font.ascent) / 2 - 1;
  if (dotCol) {
    fillCircleAA(fb, (float)x + 7.5f, (float)y + (float)h * 0.5f, 2.5f, dotCol);
    drawTextAA(fb, font, x + 13, ty, label, textCol, ALIGN_LEFT);
  } else {
    drawTextAA(fb, font, x + w / 2, ty, label, textCol, ALIGN_CENTER);
  }
}

inline void drawBatteryIcon(uint16_t *fb, int x, int y, int pct, uint16_t fillCol, const UiThemePalette &th) {
  drawRoundRectAA(fb, x, y, 16, 9, 2, th.textSub, 210);
  drawVLine(fb, x + 16, y + 2, 5, th.textSub, 210);
  int fw = ((pct < 0 ? 0 : (pct > 100 ? 100 : pct)) * 12 + 50) / 100;
  if (fw > 0) fillRectVGrad(fb, x + 2, y + 2, fw, 5, fillCol, lerp565(fillCol, th.bg, 50));
}

inline void drawSignalIcon(uint16_t *fb, int x, int y, bool linked, uint16_t col, const UiThemePalette &th) {
  uint16_t offCol = th.grid;
  drawVLine(fb, x, y + 5, 3, linked ? col : offCol, 255);
  drawVLine(fb, x + 1, y + 5, 3, linked ? col : offCol, 255);
  drawVLine(fb, x + 3, y + 3, 5, linked ? col : offCol, 255);
  drawVLine(fb, x + 4, y + 3, 5, linked ? col : offCol, 255);
  drawVLine(fb, x + 6, y + 1, 7, linked ? col : offCol, 255);
  drawVLine(fb, x + 7, y + 1, 7, linked ? col : offCol, 255);
}

inline void drawPageDots(uint16_t *fb, int cx, int y, int activeIdx, int totalCount, const UiThemePalette &th) {
  if (totalCount <= 1) return;
  int totalW = (totalCount - 1) * 7 + 12;
  int sx = cx - totalW / 2;
  for (int i = 0; i < totalCount; ++i) {
    if (i == activeIdx) {
      fillRoundRectAA(fb, sx, y, 10, 3, 1, th.accent, th.accent2);
      sx += 13;
    } else {
      fillCircleAA(fb, (float)sx + 1.5f, (float)y + 1.5f, 1.5f, th.border, 220);
      sx += 7;
    }
  }
}

} // namespace UiGfx
