#include "display_ui.h"
#include "ui_gfx.h"

using namespace UiGfx;

#define CW 240
#define CH 156
#define STRIP_Y 156

static const char *MODE_NAMES_REMOTE[MODE_COUNT] = {
  "NORMAL", "CRAWL", "CRUISE", "SPORT", "FIELD", "HEAD-LCK", "DRIFT", "ORBIT", "TANK", "AUTO"
};
static const char *AUTO_STATE_WORDS[AUTO_STATE_COUNT] = {
  "CRUISE", "THINKING", "PLANNING", "VEER L", "VEER R", "CREEP",
  "STUCK", "REVERSE", "ESCAPE", "PIVOT", "WALL", "REFLEX",
  "H-STRAFE", "H-DIAG", "H-ORBIT", "H-SHIMMY"
};
static const char *AIR_AXIS_NAMES[6] = {"Std P/R", "Swap R/P", "Inv Pit", "Inv Rol", "Inv Both", "Swap Inv"};
static const char *DEV_NAMES[DEV_COUNT] = {"MECANUM", "ARM 6-DOF", "2WD ROVER"};
static const char *R2WD_MODE_NAMES[4] = {"MANUAL", "S-CURVE", "EYES-CLS", "AUTO-NAV"};
static const uint8_t R2WD_MODE_CYCLE[7] = {
  R2WD_MODE_MANUAL, R2WD_MODE_SCURVE, R2WD_MODE_AUTO_MAP,
  R2WD_MODE_SEMI_AUTO, R2WD_MODE_ROS2_NAV, R2WD_MODE_TABLE, R2WD_MODE_ANIMAL
};

static uint8_t r2wdModeStep(uint8_t mode, int dir) {
  int idx = 0;
  for (int i = 0; i < 7; i++) if (R2WD_MODE_CYCLE[i] == mode) idx = i;
  idx = (idx + (dir > 0 ? 1 : 6)) % 7;
  return R2WD_MODE_CYCLE[idx];
}

static const char *ARM_CTRL_NAMES[4] = {"Joint Jog", "Cartesian", "Air Tilt", "Presets"};
static const char *ARM_JOINT_NAMES[6] = {"J1 Base", "J2 Shld", "J3 Elbw", "J4 WrPit", "J5 WrRol", "J6 Claw"};
static const char *ARM_PRESET_NAMES[7] = {"Home", "Candle", "Pick", "Grasp", "Place L", "Place R", "Stow"};
static const char *ARM_CAL_REF_NAMES[5] = {"-90\x7F", "-45\x7F", "0\x7F Ctr", "+45\x7F", "+90\x7F"};
static const char *ARM_CLAW_MODE_NAMES[3] = {"180 POS", "360 CONT", "360 STOP"};

static const char *r2wdModeLabel(uint8_t mode) {
  if (mode == R2WD_MODE_TABLE) return "TABLE";
  if (mode == R2WD_MODE_AUTO_MAP) return "AUTO MAP";
  if (mode == R2WD_MODE_ANIMAL) return "ANIMAL";
  if (mode == R2WD_MODE_ROS2_NAV) return "ROS2 NAV";
  if (mode == R2WD_MODE_SEMI_AUTO) return "SEMI-AUTO";
  return (mode < 4) ? R2WD_MODE_NAMES[mode] : (mode == R2WD_MODE_ESTOP ? "E-STOP" : "BENCH");
}

static const char *MENU_ITEMS[DisplayUI::MENU_ITEM_COUNT] = {
  "Target Device", "Arm Ctrl Mode", "Arm Sel Joint", "Arm Preset",
  "Cal Ref Angle", "Servo Trim us", "J6 Claw Mode", "Claw Stroke", "Claw Jog/Zero",
  "Drive Mode", "Semi-Auto Mode", "Auto Speed", "Crash Protect", "Control Input", "Air Gyro Axis", "Speed Limit", "Deadzone", "Expo Curve",
  "Trim Fwd/Back", "Trim Strafe", "Trim Yaw", "Gyro Smooth", "Brightness",
  "Haptics", "Haptic Str",
  "Enc Mode", "Enc Repeat", "Enc DT Pin", "Enc Sens",
  "Cal Joystick", "Cal Air Tilt", "Level Rover", "Zero Yaw",
  "2WD Mode", "2WD Max PWM", "2WD 360 Scan", "2WD Ret Home", "2WD Mag Fuse",
  "2WD Inv Left", "2WD Inv Right", "2WD Rear Guard",
  "Save Settings", "Exit Menu", "2WD ToF View", "UI Theme", "IO8 Trigger"
};

void DisplayUI::begin() {
  pinMode(LCD_BL_PIN, OUTPUT);
  digitalWrite(LCD_BL_PIN, HIGH);
  pinMode(LCD_RST_PIN, OUTPUT);
  digitalWrite(LCD_RST_PIN, HIGH); delay(20);
  digitalWrite(LCD_RST_PIN, LOW);  delay(60);
  digitalWrite(LCD_RST_PIN, HIGH); delay(120);
  pinMode(LCD_DC_PIN, OUTPUT);
  digitalWrite(LCD_DC_PIN, HIGH);

  bus = new Arduino_ESP32SPI(LCD_DC_PIN, GFX_NOT_DEFINED, LCD_SCLK_PIN, LCD_MOSI_PIN);
  // Rotation 2 (180 deg): damaged top 8 mm becomes the bottom dock (y >= 156).
  tft = new Arduino_ST7789(bus, LCD_RST_PIN, 2, true, LCD_WIDTH, LCD_HEIGHT, 0, 0, 0, 80);
  tft->begin(40000000);
  tft->invertDisplay(false);

  canvas = new Arduino_Canvas(LCD_WIDTH, LCD_HEIGHT, tft, 0, 0);
  if (!canvas->begin(GFX_SKIP_OUTPUT_BEGIN) || !canvas->getFramebuffer()) {
    delete canvas;
    canvas = new Arduino_Canvas(CW, CH, tft, 0, 0);
    canvas->begin(GFX_SKIP_OUTPUT_BEGIN);
  }

  uint16_t *fb = canvas ? canvas->getFramebuffer() : nullptr;
  const UiThemePalette &th = uiTheme(THEME_OBSIDIAN);
  if (fb) {
    fillRectVGrad(fb, 0, 0, FB_W, FB_H, th.bg, th.bgGradBot);
    drawCircleAA(fb, 120.0f, 82.0f, 44.0f, th.border, 190);
    drawCircleAA(fb, 120.0f, 82.0f, 32.0f, th.accent, 140);
    drawTextAA(fb, FONT_HERO, 120, 62, "AETHER RC", th.text, ALIGN_CENTER);
    drawTextAA(fb, FONT_MICRO, 120, 88, "ESP32-S3 FLIGHT DECK", th.accent, ALIGN_CENTER);
    drawCapsuleBar(fb, 60, 114, 120, 6, 0.72f, th.card, th.accent);
    drawTextAA(fb, FONT_MICRO, 120, 178, "INITIALIZING TELEMETRY...", th.textMuted, ALIGN_CENTER);
    canvas->flush();
    delay(320);
  } else {
    tft->fillScreen(0x0000);
  }
  setBacklight(85);
}

void DisplayUI::setBacklight(uint8_t percent) {
  analogWrite(LCD_BL_PIN, constrain(percent, 5, 100) * 255 / 100);
}

void DisplayUI::bar(int x, int y, int w, int h, int val, int maxv, uint16_t col) {
  uint16_t *fb = canvas ? canvas->getFramebuffer() : nullptr;
  if (!fb) return;
  float frac = (maxv > 0) ? ((float)val / (float)maxv) : 0.0f;
  drawCapsuleBar(fb, x, y, w, h, frac, rgb565(22, 30, 42), col);
}

void DisplayUI::drawHeader(const RemoteTelemetry &tm, const char *title, int pageIdx, int pageCount) {
  uint16_t *fb = canvas->getFramebuffer();
  const UiThemePalette &th = uiTheme(tm.uiTheme);
  if (!fb) return;

  fillRectVGrad(fb, 0, 0, FB_W, 17, th.card, th.bg);
  drawHLine(fb, 0, 17, FB_W, th.border, 220);

  uint16_t devCol = (tm.devMode == DEV_ARM) ? th.warn : ((tm.devMode == DEV_ROVER2WD) ? th.accent : th.ok);
  fillRoundRectAA(fb, 4, 4, 3, 10, 1, devCol, devCol);
  drawTextAA(fb, FONT_UI, 10, 3, title, th.text, ALIGN_LEFT);

  if (pageIdx >= 0 && pageCount > 1 && !inMenu) {
    drawPageDots(fb, 118, 7, pageIdx, pageCount, th);
  } else if (inMenu) {
    drawTextAA(fb, FONT_MICRO, 118, 4, "HOLD:EXIT", th.textMuted, ALIGN_CENTER);
  }

  bool isLinked = (tm.devMode == DEV_ARM) ? tm.armLinked : (tm.devMode == DEV_ROVER2WD ? tm.r2wdLinked : tm.linked);
  bool isC3Only = (tm.devMode == DEV_ROVER) && !tm.linked && tm.c3Linked;
  uint16_t lc = isLinked ? th.ok : (isC3Only ? th.warn : ((tm.devMode == DEV_ROVER) ? th.danger : th.warn));
  const char *lTxt = isLinked ? "OK" : (isC3Only ? "C3!" : (tm.devMode == DEV_ROVER ? "OFF" : "SCN"));
  drawSignalIcon(fb, 140, 4, isLinked || isC3Only, lc, th);
  drawTextAA(fb, FONT_MICRO, 151, 4, lTxt, lc, ALIGN_LEFT);

  uint16_t batCol = (tm.vbatPct < 20) ? th.danger : ((tm.vbatPct < 45) ? th.warn : th.ok);
  drawBatteryIcon(fb, 178, 4, tm.vbatPct, batCol, th);
  drawPrintfAA(fb, FONT_UI, 236, 3, (tm.vbatPct < 20) ? th.danger : th.textSub, ALIGN_RIGHT, "%.1fV", tm.vbat);
}

void DisplayUI::drawAttitude(const RemoteTelemetry &tm) {
  const UiThemePalette &th = uiTheme(tm.uiTheme);
  uint16_t *fb = canvas->getFramebuffer();
  drawHeader(tm, "ATTITUDE", 0, 4);
  if (!fb) return;

  static float sRoll = 0.0f, sPitch = 0.0f, sYaw = 0.0f;
  float targetRoll = constrain(tm.imuRollDeg, -65.0f, 65.0f);
  float targetPitch = constrain(tm.imuPitchDeg, -65.0f, 65.0f);
  float targetYaw = fmodf(tm.imuYawDeg + tm.inspectYaw + 3600.0f, 360.0f);

  sRoll += (targetRoll - sRoll) * 0.55f;
  sPitch += (targetPitch - sPitch) * 0.55f;
  float dYaw = targetYaw - sYaw;
  while (dYaw > 180.0f) dYaw -= 360.0f;
  while (dYaw < -180.0f) dYaw += 360.0f;
  sYaw = fmodf(sYaw + dYaw * 0.55f + 360.0f, 360.0f);

  float rRad = sRoll * DEG_TO_RAD * 0.5f;
  float pRad = sPitch * DEG_TO_RAD * 0.5f;
  float zRad = -sYaw * DEG_TO_RAD * 0.5f;
  float cr = cosf(rRad), sr = sinf(rRad);
  float cp = cosf(pRad), sp = sinf(pRad);
  float cz = cosf(zRad), sz = sinf(zRad);

  Quat sRot;
  sRot.w = cr * cp * cz - sr * sp * sz;
  sRot.x = sr * cp * cz + cr * sp * sz;
  sRot.y = cr * sp * cz - sr * cp * sz;
  sRot.z = sr * sp * cz + cr * cp * sz;

  // Recessed dark CAD viewport frame so 3D shaded rover always pops
  fillRoundRectAA(fb, 54, 20, 132, 120, 8, rgb565(8, 12, 18), rgb565(12, 17, 26));
  drawRoundRectAA(fb, 54, 20, 132, 120, 8, th.border, 210);

  if (tm.renderMode == 1) car.draw(canvas, 120, 80, 70.0f, sRot);
  else car.drawPBR(canvas, 120, 80, 360.0f - sYaw, sRoll, sPitch);

  // Avionics AA Compass Bezel
  const float cx = 120.0f, cy = 80.0f;
  drawCircleAA(fb, cx, cy, 56.0f, th.border, 210);
  drawCircleAA(fb, cx, cy, 52.0f, th.gridDim, 140);
  for (int a = 0; a < 360; a += 30) {
    float rad = a * DEG_TO_RAD;
    float sa = sinf(rad), ca = cosf(rad);
    float rIn = (a % 90 == 0) ? 50.0f : 53.0f;
    uint16_t tCol = (a == 0) ? th.ok : ((a % 90 == 0) ? th.accent : th.textMuted);
    drawLineAA(fb, cx + sa * rIn, cy - ca * rIn, cx + sa * 56.5f, cy - ca * 56.5f, tCol, 220);
  }
  drawTextAA(fb, FONT_MICRO, 120, 22, "N", th.ok, ALIGN_CENTER);
  drawTextAA(fb, FONT_MICRO, 168, 76, "E", th.accent, ALIGN_CENTER);
  drawTextAA(fb, FONT_MICRO, 120, 128, "S", th.textMuted, ALIGN_CENTER);
  drawTextAA(fb, FONT_MICRO, 72, 76, "W", th.accent, ALIGN_CENTER);

  float hRad = sYaw * DEG_TO_RAD;
  float hx = cx + sinf(hRad) * 55.0f;
  float hy = cy - cosf(hRad) * 55.0f;
  fillCircleAA(fb, hx, hy, 3.2f, th.ok);

  // Left Attitude Card
  drawCard(fb, 4, 20, 48, 120, 5, th, false);
  drawTextAA(fb, FONT_MICRO, 9, 25, "ROLL", th.textMuted, ALIGN_LEFT);
  drawPrintfAA(fb, FONT_UI, 9, 34, th.text, ALIGN_LEFT, "%+.0f\x7F", sRoll);
  drawTextAA(fb, FONT_MICRO, 9, 51, "PITCH", th.textMuted, ALIGN_LEFT);
  drawPrintfAA(fb, FONT_UI, 9, 60, th.text, ALIGN_LEFT, "%+.0f\x7F", sPitch);
  drawTextAA(fb, FONT_MICRO, 9, 77, "YAW", th.textMuted, ALIGN_LEFT);
  drawPrintfAA(fb, FONT_UI, 9, 86, th.accent, ALIGN_LEFT, "%03.0f\x7F", sYaw);

  const char *card = "N";
  if (sYaw >= 22.5f && sYaw < 67.5f) card = "NE";
  else if (sYaw >= 67.5f && sYaw < 112.5f) card = "E";
  else if (sYaw >= 112.5f && sYaw < 157.5f) card = "SE";
  else if (sYaw >= 157.5f && sYaw < 202.5f) card = "S";
  else if (sYaw >= 202.5f && sYaw < 247.5f) card = "SW";
  else if (sYaw >= 247.5f && sYaw < 292.5f) card = "W";
  else if (sYaw >= 292.5f && sYaw < 337.5f) card = "NW";
  drawPill(fb, 8, 108, 40, 22, th.cardSel, th.accent, card, FONT_BOLD, th.accent);

  // Right Gizmo & Inertial Card
  drawCard(fb, 188, 20, 48, 120, 5, th, false);
  CarRenderer::drawGizmo(canvas, 212, 46, 14, sRot);
  drawTextAA(fb, FONT_MICRO, 193, 75, "GYRO Z", th.textMuted, ALIGN_LEFT);
  drawPrintfAA(fb, FONT_UI, 193, 85, th.text, ALIGN_LEFT, "%+.0f", tm.gyro[2]);
  drawTextAA(fb, FONT_MICRO, 193, 103, "ACC", th.textMuted, ALIGN_LEFT);
  float aMag = sqrtf(tm.acc[0]*tm.acc[0] + tm.acc[1]*tm.acc[1] + tm.acc[2]*tm.acc[2]);
  drawPrintfAA(fb, FONT_UI, 193, 113, th.accent2, ALIGN_LEFT, "%.2fg", aMag);

  // Subtle status footer
  if (tm.roverMode == MODE_AUTO || tm.semiAuto) {
    const char *stWord = (tm.autoState < AUTO_STATE_COUNT) ? AUTO_STATE_WORDS[tm.autoState] : "AUTO";
    drawPrintfAA(fb, FONT_MICRO, 120, 144, th.ok, ALIGN_CENTER, "AUTONOMOUS: %s  |  KNOB:ORBIT", stWord);
  } else if (fabsf(tm.inspectYaw) > 0.5f) {
    drawPrintfAA(fb, FONT_MICRO, 120, 144, th.accent, ALIGN_CENTER, "INSPECT %03.0f\x7F  |  CLICK KNOB TO ZERO", tm.inspectYaw);
  } else {
    drawTextAA(fb, FONT_MICRO, 120, 144, "KNOB:ORBIT 360\x7F  |  SW:MAP  |  HOLD:MENU", th.textMuted, ALIGN_CENTER);
  }
}

void DisplayUI::drawMap(const RemoteTelemetry &tm) {
  const UiThemePalette &th = uiTheme(tm.uiTheme);
  uint16_t *fb = canvas->getFramebuffer();
  drawHeader(tm, "RADAR MAP", 1, 4);
  if (!fb) return;

  const int vx = 4, vy = 20, vw = 152, vh = 122;
  drawCard(fb, vx, vy, vw, vh, 6, th, false);
  const float cx = (float)(vx + vw / 2), cy = (float)(vy + vh / 2 + 6);
  const float cmPerPx = 2.0f;

  drawCircleAA(fb, cx, cy, 20.0f, th.gridDim, 200);
  drawCircleAA(fb, cx, cy, 40.0f, th.grid, 200);
  drawCircleAA(fb, cx, cy, 56.0f, th.border, 190);
  drawHLine(fb, vx + 4, (int)cy, vw - 8, th.gridDim, 160);
  drawVLine(fb, (int)cx, vy + 4, vh - 8, th.gridDim, 160);

  if (tm.linked && tm.hasTelem) {
    float dTrailSq = (tm.posCm[0] - lastTrailCmX) * (tm.posCm[0] - lastTrailCmX) +
                     (tm.posCm[1] - lastTrailCmY) * (tm.posCm[1] - lastTrailCmY);
    if (dTrailSq >= 16.0f || pathTrailN == 0) {
      lastTrailCmX = tm.posCm[0]; lastTrailCmY = tm.posCm[1];
      pathTrail[pathTrailHead] = {tm.posCm[0], tm.posCm[1]};
      pathTrailHead = (pathTrailHead + 1) % 48;
      if (pathTrailN < 48) pathTrailN++;
    }
  }

  float yaw = tm.imuYawDeg * DEG_TO_RAD;
  if (tm.hasTelem && (tm.calFlags & CAL_MAG_OK)) yaw = (float)tm.roverHeading * DEG_TO_RAD;

  const bool live = tm.linked && tm.hasTelem;
  const uint16_t fwdMm = live ? ((tm.mecTofMm[4] >= 15 && tm.mecTofMm[4] < 4000) ? tm.mecTofMm[4] : tm.tofMm[0]) : 0;
  const uint16_t sideLMm = live ? ((tm.mecUsMm[0] >= 15 && tm.mecUsMm[0] < 4000) ? tm.mecUsMm[0] : tm.ultraMm) : 0;
  const uint16_t sideRMm = live ? ((tm.mecUsMm[1] >= 15 && tm.mecUsMm[1] < 4000) ? tm.mecUsMm[1] : tm.tofMm[1]) : 0;
  const uint16_t rlMm = (live && tm.mecTofMm[2] >= 15 && tm.mecTofMm[2] < 4000) ? tm.mecTofMm[2] : 0;
  const uint16_t rrMm = (live && tm.mecTofMm[3] >= 15 && tm.mecTofMm[3] < 4000) ? tm.mecTofMm[3] : 0;

  struct RayHit { uint16_t mm; float relAng; uint8_t type; float sx; float sy; } rays[5] = {
    {fwdMm,   0.0f,     0,  0.0f,  0.0f},
    {sideLMm, 1.5708f,  1,  0.0f,  5.15f},
    {sideRMm, -1.5708f, 2,  0.0f, -5.15f},
    {rlMm,    2.3562f,  1, -8.0f,  6.96f},
    {rrMm,   -2.3562f,  2, -8.0f, -6.96f}
  };

  if (live) {
    for (int i = 0; i < 5; i++) {
      if (rays[i].mm >= 25 && rays[i].mm <= 1500) {
        float distCm = rays[i].mm / 10.0f;
        float hitAng = yaw + rays[i].relAng;
        float ox = rays[i].sx * cosf(yaw) - rays[i].sy * sinf(yaw);
        float oy = rays[i].sx * sinf(yaw) + rays[i].sy * cosf(yaw);
        float wx = tm.posCm[0] + ox + distCm * cosf(hitAng);
        float wy = tm.posCm[1] + oy + distCm * sinf(hitAng);
        bool found = false;
        for (int d = 0; d < (int)sensorDotCount; d++) {
          float dx = sensorDots[d].x - wx, dy = sensorDots[d].y - wy;
          if (dx * dx + dy * dy < 36.0f) {
            sensorDots[d].x = wx; sensorDots[d].y = wy; sensorDots[d].age = 0;
            found = true; break;
          }
        }
        if (!found) {
          sensorDots[sensorDotHead] = {wx, wy, rays[i].type, 0};
          sensorDotHead = (sensorDotHead + 1) % 48;
          if (sensorDotCount < 48) sensorDotCount++;
        }
      }
    }
    for (int i = 0; i < (int)sensorDotCount; i++) if (sensorDots[i].age < 250) sensorDots[i].age++;
  }

  for (int i = 0; i < (int)pathTrailN - 1; i++) {
    int idx1 = (pathTrailHead - 1 - i + 48) % 48;
    int idx2 = (pathTrailHead - 2 - i + 48) % 48;
    float px1 = cx - (pathTrail[idx1].y - tm.posCm[1]) / cmPerPx;
    float py1 = cy - (pathTrail[idx1].x - tm.posCm[0]) / cmPerPx;
    float px2 = cx - (pathTrail[idx2].y - tm.posCm[1]) / cmPerPx;
    float py2 = cy - (pathTrail[idx2].x - tm.posCm[0]) / cmPerPx;
    drawLineAAClip(fb, px1, py1, px2, py2, vx + 2, vy + 2, vx + vw - 3, vy + vh - 3,
                   (i < 10) ? th.ok : th.accent, (uint8_t)constrain(240 - i * 4, 60, 240));
  }

  float fx = sinf(yaw), fy = -cosf(yaw);
  float lx = -fy, ly = fx;
  uint8_t obsCount = 0;
  for (int i = 0; i < 5; i++) {
    if (!rays[i].mm || rays[i].mm > 1800) continue;
    float d = rays[i].mm / 10.0f / cmPerPx + 8.0f;
    float c = cosf(rays[i].relAng), s = sinf(rays[i].relAng);
    float dx = fx * c + lx * s, dy = fy * c + ly * s;
    float ox = cx + dx * d, oy = cy + dy * d;
    uint16_t rc = thermalRange565(rays[i].mm, th);
    drawLineAAClip(fb, cx + dx * 8.0f, cy + dy * 8.0f, ox, oy, vx + 2, vy + 2, vx + vw - 3, vy + vh - 3, rc, 180);
    if (ox > vx + 3 && ox < vx + vw - 3 && oy > vy + 3 && oy < vy + vh - 3) {
      fillCircleAA(fb, ox, oy, 2.8f, rc);
    }
    obsCount++;
  }

  fillTriangleClip(fb, cx + fx * 9.0f, cy + fy * 9.0f,
                   cx - fx * 5.0f + lx * 5.0f, cy - fy * 5.0f + ly * 5.0f,
                   cx - fx * 5.0f - lx * 5.0f, cy - fy * 5.0f - ly * 5.0f,
                   vx + 2, vy + 2, vx + vw - 3, vy + vh - 3, th.ok);

  // Right summary card
  drawCard(fb, 160, 20, 76, 122, 6, th, false);
  drawPill(fb, 164, 24, 68, 17, th.cardSel, th.accent, MODE_NAMES_REMOTE[tm.roverMode % MODE_COUNT], FONT_MICRO, th.text);
  drawTextAA(fb, FONT_MICRO, 166, 47, "POSE CM", th.textMuted, ALIGN_LEFT);
  drawPrintfAA(fb, FONT_UI, 166, 57, th.text, ALIGN_LEFT, "X %+.0f", tm.posCm[0]);
  drawPrintfAA(fb, FONT_UI, 166, 70, th.text, ALIGN_LEFT, "Y %+.0f", tm.posCm[1]);
  drawTextAA(fb, FONT_MICRO, 166, 89, "8X8 FWD", th.textMuted, ALIGN_LEFT);
  if (live && fwdMm > 0) {
    drawPrintfAA(fb, FONT_UI, 166, 99, thermalRange565(fwdMm, th), ALIGN_LEFT, "%4dmm", fwdMm);
  } else {
    drawTextAA(fb, FONT_UI, 166, 99, "  ---", th.textMuted, ALIGN_LEFT);
  }
  drawPrintfAA(fb, FONT_MICRO, 166, 117, th.accent, ALIGN_LEFT, "OBS:%u  TR:%u", obsCount, pathTrailN);

  drawTextAA(fb, FONT_MICRO, 120, 144, "20/40/60CM RINGS  |  SW:SENSORS", th.textMuted, ALIGN_CENTER);
}

void DisplayUI::drawSensors(const RemoteTelemetry &tm) {
  const UiThemePalette &th = uiTheme(tm.uiTheme);
  uint16_t *fb = canvas->getFramebuffer();
  drawHeader(tm, "SENSORS", 2, 4);
  if (!fb) return;

  const bool live = tm.linked && tm.hasTelem;
  drawCard(fb, 4, 20, 142, 50, 5, th, false);
  const char *names[5] = {"8X8", "FL", "FR", "RL", "RR"};
  uint16_t rawVals[5] = {
    (tm.mecTofMm[4] >= 15 && tm.mecTofMm[4] < 4000) ? tm.mecTofMm[4] : tm.tofMm[0],
    (tm.mecTofMm[0] >= 15 && tm.mecTofMm[0] < 4000) ? tm.mecTofMm[0] : tm.tofMm[0],
    (tm.mecTofMm[1] >= 15 && tm.mecTofMm[1] < 4000) ? tm.mecTofMm[1] : tm.tofMm[1],
    tm.mecTofMm[2],
    tm.mecTofMm[3]
  };
  for (int i = 0; i < 5; i++) {
    int y = 22 + i * 9;
    uint16_t v = (live && rawVals[i] >= 15 && rawVals[i] < 4000) ? rawVals[i] : 0;
    drawTextAA(fb, FONT_MICRO, 8, y, names[i], th.textMuted, ALIGN_LEFT);
    uint16_t col = v ? thermalRange565(v, th) : th.textMuted;
    float frac = v ? constrain((float)v / 2000.0f, 0.04f, 1.0f) : 0.0f;
    drawCapsuleBar(fb, 32, y + 2, 72, 4, frac, th.gridDim, col);
    if (v) drawPrintfAA(fb, FONT_MICRO, 141, y, th.text, ALIGN_RIGHT, "%3dcm", (int)(v / 10));
    else drawTextAA(fb, FONT_MICRO, 141, y, "---", th.textMuted, ALIGN_RIGHT);
  }

  // 8x8 ToF Column Minimums Bar Graph
  drawCard(fb, 149, 20, 87, 50, 5, th, false);
  const bool tof8Live = tm.linked && tm.mecTof8Ok;
  const char *cTitle = !tm.linked ? "NO LINK" : (tm.mecTof8Ok ? "8x8 COLS" : "8x8 OFF");
  uint16_t cTitleCol = !tm.linked ? th.danger : (tm.mecTof8Ok ? th.accent : th.warn);
  drawTextAA(fb, FONT_MICRO, 192, 22, cTitle, cTitleCol, ALIGN_CENTER);
  for (int c = 0; c < 8; c++) {
    int bx = 154 + c * 10;
    uint16_t mm = tof8Live ? tm.mecColMin[c] : 4000;
    if (mm >= 15 && mm < 4000) {
      int bh = constrain((int)(constrain((float)mm / 2000.0f, 0.10f, 1.0f) * 31.0f), 3, 31);
      uint16_t bCol = thermalRange565(mm, th);
      fillRoundRectAA(fb, bx, 66 - bh, 7, bh, 2, bCol, lerp565(bCol, th.bg, 45));
    } else {
      fillRoundRectAA(fb, bx, 63, 7, 3, 1, th.gridDim, th.gridDim);
    }
  }

  // 4 Wheels mini strip
  const char *wn[4] = {"FL", "FR", "RL", "RR"};
  for (int i = 0; i < 4; i++) {
    int x = 4 + i * 59;
    drawCard(fb, x, 73, 55, 24, 4, th, false);
    drawTextAA(fb, FONT_MICRO, x + 5, 76, wn[i], th.textMuted, ALIGN_LEFT);
    if (live) drawPrintfAA(fb, FONT_UI, x + 50, 82, th.accent, ALIGN_RIGHT, "%d", tm.wheelMmS[i]);
    else drawTextAA(fb, FONT_UI, x + 50, 82, "--", th.textMuted, ALIGN_RIGHT);
  }

  // IMU & Calibration Footer Card
  drawCard(fb, 4, 99, 232, 42, 5, th, false);
  if (live) {
    drawPrintfAA(fb, FONT_MICRO, 10, 104, th.textSub, ALIGN_LEFT, "GYR %+.0f %+.0f %+.0f dps", tm.gyro[0], tm.gyro[1], tm.gyro[2]);
    drawPrintfAA(fb, FONT_MICRO, 230, 104, th.accent2, ALIGN_RIGHT, "MAG %3d%%", tm.magCoverage);
  } else {
    drawTextAA(fb, FONT_MICRO, 10, 104, "GYR  --   --   --", th.textMuted, ALIGN_LEFT);
    drawTextAA(fb, FONT_MICRO, 230, 104, "MAG  --%", th.textMuted, ALIGN_RIGHT);
  }
  const char *cn[4] = {"GYRO", "MAG", "LEVEL", "STILL"};
  for (int i = 0; i < 4; i++) {
    bool ok = live && ((tm.calFlags & (1 << i)) != 0);
    int x = 10 + i * 56;
    drawPill(fb, x, 118, 52, 17, ok ? lerp565(th.ok, th.bg, 190) : th.cardBot,
             ok ? th.ok : th.border, cn[i], FONT_MICRO, ok ? th.ok : th.textMuted);
  }
  if (!tm.linked && tm.c3Linked) {
    drawTextAA(fb, FONT_MICRO, 120, 144, "C3 LINKED  |  RP2040 DOWN", th.warn, ALIGN_CENTER);
  } else if (!tm.linked) {
    drawTextAA(fb, FONT_MICRO, 120, 144, "NO ROVER LINK  |  SCANNING", th.danger, ALIGN_CENTER);
  } else {
    drawTextAA(fb, FONT_MICRO, 120, 144, "Mecanum Telemetry  |  SW:DRIVE", th.textMuted, ALIGN_CENTER);
  }
}

void DisplayUI::drawDrive(const RemoteTelemetry &tm) {
  const UiThemePalette &th = uiTheme(tm.uiTheme);
  uint16_t *fb = canvas->getFramebuffer();
  drawHeader(tm, "AIR DRIVE", 3, 4);
  if (!fb) return;

  drawCard(fb, 4, 20, 108, 122, 6, th, false);
  const int cx = 58, cy = 81;
  drawCircleAA(fb, (float)cx, (float)cy, 41.0f, th.border, 220);
  drawCircleAA(fb, (float)cx, (float)cy, 40.0f, th.grid, 160);
  drawCircleAA(fb, (float)cx, (float)cy, 9.0f, th.grid, 200);
  drawHLine(fb, cx - 6, cy, 13, th.border, 200);
  drawVLine(fb, cx, cy - 6, 13, th.border, 200);

  float effP = tm.ctrlPitchDeg, effR = -tm.ctrlRollDeg;
  if (tm.airAxis == 1) { effP = tm.ctrlRollDeg; effR = -tm.ctrlPitchDeg; }
  else if (tm.airAxis == 2) { effP = -tm.ctrlPitchDeg; effR = -tm.ctrlRollDeg; }
  else if (tm.airAxis == 3) { effP = tm.ctrlPitchDeg; effR = tm.ctrlRollDeg; }
  else if (tm.airAxis == 4) { effP = -tm.ctrlPitchDeg; effR = tm.ctrlRollDeg; }
  else if (tm.airAxis == 5) { effP = -tm.ctrlRollDeg; effR = tm.ctrlPitchDeg; }

  float pClamped = constrain(effP, -25.0f, 25.0f);
  float rClamped = constrain(effR, -35.0f, 35.0f);
  int hy = cy - (int)(pClamped * 1.3f);
  float rRad = rClamped * DEG_TO_RAD;
  int hdx = (int)(cosf(rRad) * 24.0f), hdy = (int)(sinf(rRad) * 24.0f);
  drawLineAAClip(fb, (float)(cx - hdx), (float)(hy + hdy), (float)(cx + hdx), (float)(hy - hdy), 6, 22, 110, 140, th.accent, 140);

  int bx = cx + (int)constrain(effR * 1.4f, -35.0f, 35.0f);
  int by = cy - (int)constrain(effP * 1.4f, -35.0f, 35.0f);
  bool inDeadband = (fabsf(effP) <= 3.5f && fabsf(effR) <= 3.5f);
  uint16_t bubbleCol = (tm.isBrake || tm.isEStop) ? th.danger : (tm.deadmanEngaged ? (inDeadband ? th.ok : th.accent) : th.warn);
  drawLineAA(fb, (float)cx, (float)cy, (float)bx, (float)by, th.borderHi, 200);
  fillCircleAA(fb, (float)bx, (float)by, 6.0f, bubbleCol);
  drawCircleAA(fb, (float)bx, (float)by, 6.5f, th.text, 220);

  drawCard(fb, 116, 20, 120, 122, 6, th, false);
  drawPill(fb, 120, 24, 112, 18, th.cardSel, th.accent, MODE_NAMES_REMOTE[tm.roverMode % MODE_COUNT], FONT_UI, th.text);
  drawPrintfAA(fb, FONT_MICRO, 122, 47, th.textSub, ALIGN_LEFT, "PIT %+5.1f\x7F", effP);
  drawPrintfAA(fb, FONT_MICRO, 232, 47, th.textSub, ALIGN_RIGHT, "ROL %+5.1f\x7F", effR);

  float measuredFwd = (tm.wheelMmS[0] + tm.wheelMmS[1] + tm.wheelMmS[2] + tm.wheelMmS[3]) / 4.0f;
  bool isStationary = !tm.linked || !tm.hasTelem || ((tm.calFlags & CAL_STILL) != 0) || (fabsf(measuredFwd) < 2.0f && fabsf(tm.gyro[2]) < 2.0f);
  int dispY = (isStationary || !tm.hasTelem) ? 0 : constrain((int)(measuredFwd * 100.0f / 500.0f), -100, 100);
  int steerVal = (isStationary || !tm.hasTelem || fabsf(tm.gyro[2]) <= 2.0f) ? 0 : constrain((int)(tm.gyro[2] * 100.0f / 180.0f), -100, 100);

  drawTextAA(fb, FONT_MICRO, 122, 62, "THROTTLE", th.textMuted, ALIGN_LEFT);
  drawPrintfAA(fb, FONT_MICRO, 232, 62, th.accent, ALIGN_RIGHT, "%+d%%", dispY);
  drawBipolarBar(fb, 122, 73, 110, 6, dispY / 100.0f, th.gridDim, th.ok, th.accent, th.textMuted);

  drawTextAA(fb, FONT_MICRO, 122, 85, "STEERING", th.textMuted, ALIGN_LEFT);
  drawPrintfAA(fb, FONT_MICRO, 232, 85, th.accent, ALIGN_RIGHT, "%+d%%", steerVal);
  drawBipolarBar(fb, 122, 96, 110, 6, steerVal / 100.0f, th.gridDim, th.ok, th.accent, th.textMuted);

  if (tm.isBrake || tm.isEStop) {
    drawPill(fb, 120, 112, 112, 22, lerp565(th.danger, th.bg, 180), th.danger, "ACTIVE BRAKE", FONT_UI, th.danger, th.danger);
  } else if (tm.deadmanEngaged) {
    drawPill(fb, 120, 112, 112, 22, lerp565(th.ok, th.bg, 180), th.ok, "ENGAGED DRV", FONT_UI, th.ok, th.ok);
  } else {
    drawPill(fb, 120, 112, 112, 22, lerp565(th.warn, th.bg, 190), th.warn, "HOLD IO8 CLUTCH", FONT_MICRO, th.warn, th.warn);
  }
  drawTextAA(fb, FONT_MICRO, 120, 144, "IO7:BRAKE  |  IO8:CLUTCH  |  JOY:MODE", th.textMuted, ALIGN_CENTER);
}

void DisplayUI::drawArm3D(const RemoteTelemetry &tm) {
  const UiThemePalette &th = uiTheme(tm.uiTheme);
  uint16_t *fb = canvas->getFramebuffer();
  drawHeader(tm, "ARM 3D", 0, 3);
  if (!fb) return;

  fillRoundRectAA(fb, 4, 20, 232, 121, 6, rgb565(8, 12, 18), rgb565(13, 19, 28));
  drawRoundRectAA(fb, 4, 20, 232, 121, 6, th.border, 210);
  armRenderer.draw(canvas, 116, 132, 0.39f, tm.armCamYaw, tm.armCamPitch,
                   tm.armJointsDeg, tm.armGripStalled, tm.isEStop);

  const char *stName = "HOLDING";
  uint16_t stCol = th.ok;
  if (tm.isEStop) { stName = "E-STOP"; stCol = th.danger; }
  else if (tm.armGripStalled) { stName = "STALL"; stCol = th.warn; }
  else if (tm.armState == 1) { stName = "MOVING"; stCol = th.accent; }

  drawPill(fb, 158, 24, 72, 17, th.cardSel, stCol, stName, FONT_MICRO, stCol, stCol);
  drawPrintfAA(fb, FONT_UI, 10, 25, th.accent, ALIGN_LEFT, "TCP %+.0f,%+.0f,%+.0f",
               tm.armTcpMm[0], tm.armTcpMm[1], tm.armTcpMm[2]);
  int clawPct = (int)(tm.armJointsDeg[5] * 100.0f / 80.0f);
  if (tm.armCtrlMode == ARM_CTRL_JOINT) {
    drawPrintfAA(fb, FONT_MICRO, 10, 41, th.ok, ALIGN_LEFT, "JOG %s %+.1f\x7F  CLAW %d%%",
                 ARM_JOINT_NAMES[tm.armActiveJoint % 6], tm.armJointsDeg[tm.armActiveJoint % 6], clawPct);
  } else {
    drawPrintfAA(fb, FONT_MICRO, 10, 41, th.textSub, ALIGN_LEFT, "%s  CLAW %d%%",
                 ARM_CTRL_NAMES[tm.armCtrlMode % 4], clawPct);
  }
  drawTextAA(fb, FONT_MICRO, 120, 144, "JOY L/R:JOINT  |  KNOB:NUDGE  |  IO8:CLAW", th.textMuted, ALIGN_CENTER);
}

void DisplayUI::drawArmJoints(const RemoteTelemetry &tm) {
  const UiThemePalette &th = uiTheme(tm.uiTheme);
  uint16_t *fb = canvas->getFramebuffer();
  drawHeader(tm, "ARM JOINTS", 1, 3);
  if (!fb) return;

  const char *jNames[6] = {"J1 Base", "J2 Shld", "J3 Elbw", "J4 WrPit", "J5 WrRol", "J6 Claw"};
  for (int i = 0; i < 6; i++) {
    int y = 19 + i * 20;
    bool sel = (tm.armActiveJoint == i);
    uint16_t jCol = (i == 5) ? th.warn : ((i < 3) ? th.accent : th.ok);
    drawCard(fb, 4, y, 232, 18, 4, th, sel, sel ? jCol : 0);
    drawTextAA(fb, FONT_UI, 12, y + 3, jNames[i], sel ? jCol : th.textSub, ALIGN_LEFT);
    drawPrintfAA(fb, FONT_UI, 92, y + 3, th.text, ALIGN_LEFT, "%+5.1f\x7F", tm.armJointsDeg[i]);
    drawPrintfAA(fb, FONT_MICRO, 174, y + 4, th.accent, ALIGN_RIGHT, "%4dus", tm.armPwmUs[i]);
    float frac = (i == 5) ? (tm.armJointsDeg[5] / 80.0f) : ((tm.armJointsDeg[i] + 90.0f) / 180.0f);
    drawCapsuleBar(fb, 180, y + 6, 48, 6, frac, th.gridDim, jCol);
  }
  drawPrintfAA(fb, FONT_MICRO, 120, 144, th.textMuted, ALIGN_CENTER, "FF J2:%+d J3:%+d J4:%+d us",
               tm.armGravityFfUs[0], tm.armGravityFfUs[1], tm.armGravityFfUs[2]);
}

void DisplayUI::drawArmControl(const RemoteTelemetry &tm) {
  const UiThemePalette &th = uiTheme(tm.uiTheme);
  uint16_t *fb = canvas->getFramebuffer();
  drawHeader(tm, "ARM CTRL", 2, 3);
  if (!fb) return;

  const char *ctrlTitles[4] = {"DISCRETE JOINT JOG", "CARTESIAN IK SPACE", "IMU AIR TILT", "STORED PRESETS"};
  drawCard(fb, 4, 20, 232, 22, 5, th, true, th.accent);
  drawPrintfAA(fb, FONT_BOLD, 12, 24, th.accent, ALIGN_LEFT, "MODE %d/4  %s", tm.armCtrlMode + 1, ctrlTitles[tm.armCtrlMode % 4]);

  drawCard(fb, 4, 46, 232, 94, 6, th, false);
  switch (tm.armCtrlMode) {
    case ARM_CTRL_CARTESIAN:
      drawTextAA(fb, FONT_UI, 12, 54, "JOY X/Y : Fore-Aft & Lateral IK", th.text, ALIGN_LEFT);
      drawTextAA(fb, FONT_UI, 12, 70, "KNOB    : Elevate Tool Z", th.textSub, ALIGN_LEFT);
      drawTextAA(fb, FONT_UI, 12, 86, "IO7/IO8 : Clutch / Toggle Claw", th.textSub, ALIGN_LEFT);
      drawPrintfAA(fb, FONT_UI, 12, 114, th.accent, ALIGN_LEFT, "TCP [%+.0f, %+.0f, %+.0f] mm",
                   tm.armTcpMm[0], tm.armTcpMm[1], tm.armTcpMm[2]);
      break;
    case ARM_CTRL_JOINT:
      drawTextAA(fb, FONT_UI, 12, 54, "JOY L/R : Cycle J1..J6", th.text, ALIGN_LEFT);
      drawTextAA(fb, FONT_UI, 12, 70, "KNOB    : Fine Jog +/- 1.0\x7F", th.textSub, ALIGN_LEFT);
      drawTextAA(fb, FONT_UI, 12, 86, "JOY U/D : Rapid +/- 5.0\x7F", th.textSub, ALIGN_LEFT);
      drawPrintfAA(fb, FONT_UI, 12, 114, th.ok, ALIGN_LEFT, "Active J%d Target %+.1f\x7F",
                   tm.armActiveJoint + 1, tm.armTargetDeg[tm.armActiveJoint]);
      break;
    case ARM_CTRL_AIR_TILT:
      drawTextAA(fb, FONT_UI, 12, 54, "QMI8658 : Wrist Pitch / Roll", th.text, ALIGN_LEFT);
      drawTextAA(fb, FONT_UI, 12, 70, "IO7 BTN : Dead-man Stream", th.textSub, ALIGN_LEFT);
      drawPrintfAA(fb, FONT_UI, 12, 114, th.warn, ALIGN_LEFT, "Remote P:%+.1f\x7F  R:%+.1f\x7F",
                   tm.ctrlPitchDeg, tm.ctrlRollDeg);
      break;
    case ARM_CTRL_PRESETS:
      drawTextAA(fb, FONT_UI, 12, 54, "KNOB : Select Preset Pose", th.text, ALIGN_LEFT);
      drawTextAA(fb, FONT_UI, 12, 70, "JOY  : Execute S-Curve Trajectory", th.textSub, ALIGN_LEFT);
      drawPrintfAA(fb, FONT_BOLD, 12, 108, th.ok, ALIGN_LEFT, "-> %s", ARM_PRESET_NAMES[tm.armPresetIdx % 7]);
      break;
  }
  drawTextAA(fb, FONT_MICRO, 120, 144, "JOY BTN:NEXT MODE  |  SW:VIEW", th.textMuted, ALIGN_CENTER);
}

void DisplayUI::draw2wdMap(const RemoteTelemetry &tm) {
  const UiThemePalette &th = uiTheme(tm.uiTheme);
  uint16_t *fb = canvas->getFramebuffer();
  drawHeader(tm, "2WD SLAM", 0, 4);
  if (!fb) return;

  const int vx = 4, vy = 20, vw = 136, vh = 122;
  drawCard(fb, vx, vy, vw, vh, 6, th, false);
  const float cx = (float)(vx + vw / 2), cy = (float)(vy + vh / 2);
  const float radPx = 52.0f;

  // Radar range rings (0.9m and 1.8m) & crosshairs
  drawCircleAA(fb, cx, cy, 26.0f, th.gridDim, 210);
  drawCircleAA(fb, cx, cy, 52.0f, th.grid, 210);
  drawHLine(fb, vx + 6, (int)cy, vw - 12, th.gridDim, 140);
  drawVLine(fb, (int)cx, vy + 6, vh - 12, th.gridDim, 140);

  if (tm.r2wdLinked) {
    float dSq = (tm.r2wdXmm - r2wdLastTrailMmX) * (tm.r2wdXmm - r2wdLastTrailMmX) +
                (tm.r2wdYmm - r2wdLastTrailMmY) * (tm.r2wdYmm - r2wdLastTrailMmY);
    if (dSq >= 900.0f || r2wdTrailN == 0) {
      r2wdLastTrailMmX = (float)tm.r2wdXmm;
      r2wdLastTrailMmY = (float)tm.r2wdYmm;
      r2wdTrail[r2wdTrailHead] = {(float)tm.r2wdXmm, (float)tm.r2wdYmm};
      r2wdTrailHead = (r2wdTrailHead + 1) % 64;
      if (r2wdTrailN < 64) r2wdTrailN++;
    }
  }

  float psi = (float)tm.r2wdYawCdeg * ((float)M_PI / 18000.0f);
  bool tofOk = tm.r2wdLinked && ((tm.r2wdStatusFlags & R2WD_STATUS_TOF_OK) != 0);

  if (tofOk && tm.r2wdHasGrid) {
    int dim = (tm.r2wdGridRes == 16) ? 4 : 8;
    int rStart = (dim == 8) ? 1 : 0;
    int rEnd = (dim == 8) ? 5 : 3;
    for (int c = 0; c < dim; c++) {
      uint16_t bestMm = 4000;
      for (int r = rStart; r < rEnd; r++) {
        uint8_t c2 = tm.r2wdGrid2cm[r * dim + c];
        if (c2 < 200) {
          uint16_t mm = (uint16_t)c2 * 20u;
          if (mm >= 40 && mm < bestMm) bestMm = mm;
        }
      }
      if (bestMm >= 40 && bestMm <= 2400) {
        float colAng = (0.5f - ((float)c + 0.5f) / (float)dim) * (45.0f * DEG_TO_RAD);
        float hitAng = psi + colAng;
        float wx = (float)tm.r2wdXmm + 90.0f * cosf(psi) + (float)bestMm * cosf(hitAng);
        float wy = (float)tm.r2wdYmm + 90.0f * sinf(psi) + (float)bestMm * sinf(hitAng);
        bool merged = false;
        for (int i = 0; i < (int)r2wdObsCount; i++) {
          float dx = r2wdObsDots[i].x - wx, dy = r2wdObsDots[i].y - wy;
          if (dx * dx + dy * dy < 6400.0f) {
            r2wdObsDots[i].x = 0.6f * r2wdObsDots[i].x + 0.4f * wx;
            r2wdObsDots[i].y = 0.6f * r2wdObsDots[i].y + 0.4f * wy;
            r2wdObsDots[i].age = 0;
            merged = true; break;
          }
        }
        if (!merged) {
          r2wdObsDots[r2wdObsHead] = {wx, wy, 1, 0};
          r2wdObsHead = (r2wdObsHead + 1) % 64;
          if (r2wdObsCount < 64) r2wdObsCount++;
        }
      }
    }
  }

  const float s = radPx / 1800.0f;
  const float rxMm = (float)tm.r2wdXmm, ryMm = (float)tm.r2wdYmm;

  // World home origin marker
  float hu = cx - (0.0f - ryMm) * s;
  float hv = cy - (0.0f - rxMm) * s;
  if (hu > vx + 5 && hu < vx + vw - 5 && hv > vy + 5 && hv < vy + vh - 5) {
    drawLineAA(fb, hu - 3.0f, hv, hu + 3.0f, hv, th.textMuted, 170);
    drawLineAA(fb, hu, hv - 3.0f, hu, hv + 3.0f, th.textMuted, 170);
  }

  // Persisted obstacles
  for (int i = 0; i < (int)r2wdObsCount; i++) {
    float ou = cx - (r2wdObsDots[i].y - ryMm) * s;
    float ov = cy - (r2wdObsDots[i].x - rxMm) * s;
    if (ou > vx + 3 && ou < vx + vw - 4 && ov > vy + 3 && ov < vy + vh - 4) {
      fillCircleAA(fb, ou, ov, 1.4f, th.warn, 220);
    }
  }

  // Breadcrumb path trail
  for (int i = 0; i < (int)r2wdTrailN - 1; i++) {
    int idx1 = (r2wdTrailHead - 1 - i + 64) % 64;
    int idx2 = (r2wdTrailHead - 2 - i + 64) % 64;
    float u1 = cx - (r2wdTrail[idx1].y - ryMm) * s;
    float v1 = cy - (r2wdTrail[idx1].x - rxMm) * s;
    float u2 = cx - (r2wdTrail[idx2].y - ryMm) * s;
    float v2 = cy - (r2wdTrail[idx2].x - rxMm) * s;
    drawLineAAClip(fb, u1, v1, u2, v2, vx + 2, vy + 2, vx + vw - 3, vy + vh - 3,
                   (i < 16) ? th.ok : th.accent, (uint8_t)constrain(235 - i * 3, 60, 235));
  }

  // Ego-anchored heading chevron & 45-deg VL53L5CX cone
  float du = -sinf(psi), dv = -cosf(psi);
  float nu = -dv, nv = du;

  if (tofOk) {
    float coneLen = constrain((float)min((uint16_t)1600, tm.r2wdMinFrontMm) * s, 12.0f, 44.0f);
    float aL = psi + 0.3927f, aR = psi - 0.3927f;
    float lu = cx - sinf(aL) * coneLen, lv = cy - cosf(aL) * coneLen;
    float ru2 = cx - sinf(aR) * coneLen, rv2 = cy - cosf(aR) * coneLen;
    uint16_t cc = thermalRange565(tm.r2wdMinFrontMm, th);
    fillTriangleClip(fb, cx, cy, lu, lv, ru2, rv2, vx + 2, vy + 2, vx + vw - 3, vy + vh - 3, cc, 42);
    drawLineAAClip(fb, cx, cy, lu, lv, vx + 2, vy + 2, vx + vw - 3, vy + vh - 3, cc, 200);
    drawLineAAClip(fb, cx, cy, ru2, rv2, vx + 2, vy + 2, vx + vw - 3, vy + vh - 3, cc, 200);
    drawLineAAClip(fb, lu, lv, ru2, rv2, vx + 2, vy + 2, vx + vw - 3, vy + vh - 3, cc, 170);
  }

  const bool frontUsActive = tm.r2wdLinked && ((tm.r2wdAuxMask & R2WD_AUX_SENS_US_FRONT) != 0);
  if (frontUsActive) {
    float fLen = (tm.r2wdSideLeftMm < R2WD_TOF_INVALID_MM) ? constrain((float)tm.r2wdSideLeftMm * s, 10.0f, 32.0f) : 28.0f;
    uint16_t fCol = thermalRange565(tm.r2wdSideLeftMm, th);
    drawBearingArcAA(fb, cx, cy, fLen, -psi - 0.36f, -psi + 0.36f, 1.6f, fCol, 210, 8);
  }

  const bool rearActive = tm.r2wdLinked && ((tm.r2wdAuxMask & R2WD_AUX_SENS_US_REAR) != 0);
  const bool rearStop = tm.r2wdLinked && (((tm.r2wdAuxMask & R2WD_AUX_FLAG_REAR_STOP) != 0) || ((tm.r2wdCliffMask & 0x01) != 0));
  if (rearActive) {
    float rLen = (tm.r2wdRearMm < R2WD_TOF_INVALID_MM) ? constrain((float)tm.r2wdRearMm * s, 10.0f, 32.0f) : 28.0f;
    uint16_t rCol = rearStop ? th.danger : thermalRange565(tm.r2wdRearMm, th);
    drawBearingArcAA(fb, cx, cy, rLen, -psi + (float)M_PI - 0.42f, -psi + (float)M_PI + 0.42f, 1.6f, rCol, 210, 8);
  }

  uint16_t arrowCol = tm.r2wdEStop ? th.danger : (tm.r2wdLinked ? th.ok : th.warn);
  fillTriangleClip(fb, cx + du * 8.5f, cy + dv * 8.5f,
                   cx - du * 5.0f - nu * 4.5f, cy - dv * 5.0f - nv * 4.5f,
                   cx - du * 5.0f + nu * 4.5f, cy - dv * 5.0f + nv * 4.5f,
                   vx + 2, vy + 2, vx + vw - 3, vy + vh - 3, arrowCol);

  // Right Telemetry Column (x=144..236)
  const int rx = 144, rw = 92;
  uint16_t mCol = tm.r2wdEStop ? th.danger
                : (tm.r2wdMode == R2WD_MODE_ANIMAL ? th.ok
                   : ((tm.r2wdMode == R2WD_MODE_AUTO_MAP || tm.r2wdMode == R2WD_MODE_SEMI_AUTO) ? th.accent : th.warn));
  drawPill(fb, rx, 20, rw, 19, tm.r2wdEStop ? lerp565(th.danger, th.bg, 180) : th.cardSel,
           mCol, tm.r2wdEStop ? "E-STOP" : r2wdModeLabel(tm.r2wdMode), FONT_UI, mCol, mCol);

  drawCard(fb, rx, 42, rw, 44, 5, th, false);
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 46, tm.r2wdLinked ? th.ok : th.warn, ALIGN_LEFT,
               tm.r2wdLinked ? "CH%02u LIVE" : "SCAN CH%02u", tm.r2wdWifiCh);
  if (!tm.r2wdLinked) {
    drawTextAA(fb, FONT_UI, rx + 6, 57, "TOF  --", th.textMuted, ALIGN_LEFT);
  } else if (tofOk) {
    uint16_t fc = thermalRange565(tm.r2wdMinFrontMm, th);
    if (tm.r2wdMinFrontMm < R2WD_TOF_INVALID_MM) {
      drawPrintfAA(fb, FONT_UI, rx + 6, 57, fc, ALIGN_LEFT, "TOF %3dcm", (int)(tm.r2wdMinFrontMm / 10));
    } else {
      drawTextAA(fb, FONT_UI, rx + 6, 57, "TOF CLEAR", th.ok, ALIGN_LEFT);
    }
  } else {
    drawTextAA(fb, FONT_UI, rx + 6, 57, "TOF INIT", th.danger, ALIGN_LEFT);
  }
  int hdg = ((int)lroundf(tm.r2wdYawCdeg / 100.0f) % 360 + 360) % 360;
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 72, th.textSub, ALIGN_LEFT, "HDG %3d\x7F", hdg);
  drawPrintfAA(fb, FONT_MICRO, rx + rw - 5, 72, th.accent, ALIGN_RIGHT, "%+4.2fm/s", constrain(tm.r2wdLinMms / 1000.0f, -9.9f, 9.9f));

  // Pose, Encoders & US Capsule Bars Card
  drawCard(fb, rx, 89, rw, 53, 5, th, false);
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 94, th.text, ALIGN_LEFT, "X%+.1f Y%+.1f",
               constrain(tm.r2wdXmm / 1000.0f, -9.9f, 9.9f), constrain(tm.r2wdYmm / 1000.0f, -9.9f, 9.9f));
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 106, th.accent2, ALIGN_LEFT, "L%+d R%+d", (int)tm.r2wdEncLeft, (int)tm.r2wdEncRight);

  float fFrac = frontUsActive ? ((tm.r2wdSideLeftMm < R2WD_TOF_INVALID_MM) ? constrain((float)tm.r2wdSideLeftMm / 1500.0f, 0.03f, 1.0f) : 1.0f) : 0.0f;
  float rFrac = rearActive ? (rearStop ? 0.04f : ((tm.r2wdRearMm < R2WD_TOF_INVALID_MM) ? constrain((float)tm.r2wdRearMm / 1500.0f, 0.03f, 1.0f) : 1.0f)) : 0.0f;
  drawTextAA(fb, FONT_MICRO, rx + 6, 118, "F", th.textMuted, ALIGN_LEFT);
  drawCapsuleBar(fb, rx + 15, 121, 30, 5, fFrac, th.gridDim, frontUsActive ? thermalRange565(tm.r2wdSideLeftMm, th) : th.textMuted);
  drawTextAA(fb, FONT_MICRO, rx + 49, 118, "R", th.textMuted, ALIGN_LEFT);
  drawCapsuleBar(fb, rx + 58, 121, 29, 5, rFrac, th.gridDim, rearActive ? (rearStop ? th.danger : thermalRange565(tm.r2wdRearMm, th)) : th.textMuted);
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 130, th.textMuted, ALIGN_LEFT, "PWR %2u%%  %s", tm.r2wdMaxPwmPct, tm.ctrlSource == CTRL_AIR_REMOTE ? "AIR" : "JOY");

  drawTextAA(fb, FONT_MICRO, 120, 144, "SW:PC MAP  |  JOY:MODE  |  IO7:STOP", th.textSub, ALIGN_CENTER);
}

void DisplayUI::draw2wdServerMap(const RemoteTelemetry &tm) {
  const UiThemePalette &th = uiTheme(tm.uiTheme);
  uint16_t *fb = canvas->getFramebuffer();
  drawHeader(tm, "PC MAP", 1, 4);
  if (!fb) return;

  const int mx = 4, my = 19, boxSz = 132;
  drawCard(fb, mx, my, boxSz, boxSz, 5, th, false);
  const int px0 = mx + 2, py0 = my + 2;

  if (tm.srvMapValid) {
    uint16_t freeCol = th.isLight ? rgb565(226, 232, 240) : rgb565(22, 34, 48);
    uint16_t wallCol = th.accent;
    uint16_t surfCol = th.warn;
    for (int r = 0; r < 64; r++) {
      int ry = py0 + (63 - r) * 2;
      int rowOff = r * 64;
      for (int c = 0; c < 64; c++) {
        int idx = rowOff + c;
        uint8_t v = (tm.srvMapBits[idx >> 2] >> ((idx & 3) * 2)) & 0x03;
        if (v == 0) continue;
        uint16_t col = (v == 2) ? wallCol : ((v == 3) ? surfCol : freeCol);
        int rx = px0 + c * 2;
        putPx(fb, rx, ry, col); putPx(fb, rx + 1, ry, col);
        putPx(fb, rx, ry + 1, col); putPx(fb, rx + 1, ry + 1, col);
      }
    }
    float resMm = (tm.srvResMm > 0) ? (float)tm.srvResMm : 125.0f;
    float gx = ((float)tm.srvRoverXmm - (float)tm.srvOriginXmm) / resMm;
    float gy = ((float)tm.srvRoverYmm - (float)tm.srvOriginYmm) / resMm;
    if (gx >= 1.0f && gx <= 62.0f && gy >= 1.0f && gy <= 62.0f) {
      float ru = (float)px0 + gx * 2.0f;
      float rv = (float)py0 + (63.0f - gy) * 2.0f;
      float yaw = (float)tm.srvRoverYawCdeg * ((float)M_PI / 18000.0f);
      float du = cosf(yaw), dv = -sinf(yaw);
      float nu = -dv, nv = du;
      fillTriangleClip(fb, ru + du * 6.5f, rv + dv * 6.5f,
                       ru - du * 4.0f - nu * 4.0f, rv - dv * 4.0f - nv * 4.0f,
                       ru - du * 4.0f + nu * 4.0f, rv - dv * 4.0f + nv * 4.0f,
                       px0, py0, px0 + 127, py0 + 127, tm.r2wdEStop ? th.danger : th.ok);
    }
  } else {
    drawTextAA(fb, FONT_UI, mx + boxSz / 2, my + 56,
               tm.srvWifiConnected ? "SYNCING PC..." : "WAIT WIFI", tm.srvWifiConnected ? th.accent : th.warn, ALIGN_CENTER);
  }

  const int rx = 140, rw = 96;
  uint16_t mCol = tm.r2wdEStop ? th.danger : (tm.r2wdMode == R2WD_MODE_ANIMAL ? th.ok : ((tm.r2wdMode == R2WD_MODE_AUTO_MAP) ? th.accent : th.warn));
  drawPill(fb, rx, 20, rw, 19, tm.r2wdEStop ? lerp565(th.danger, th.bg, 180) : th.cardSel,
           mCol, tm.r2wdEStop ? "E-STOP" : r2wdModeLabel(tm.r2wdMode), FONT_UI, mCol, mCol);

  drawCard(fb, rx, 42, rw, 36, 5, th, false);
  drawTextAA(fb, FONT_MICRO, rx + 6, 46, tm.srvWifiConnected ? "WIFI: LINKED" : "WIFI: SEARCH",
             tm.srvWifiConnected ? th.ok : th.warn, ALIGN_LEFT);
  drawTextAA(fb, FONT_MICRO, rx + 6, 57, tm.srvIpStr, th.accent, ALIGN_LEFT);
  uint32_t ageS = tm.srvMapValid ? ((millis() - tm.srvMapUpdatedMs) / 1000u) : 999u;
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 67, (tm.srvMapValid && ageS <= 5u) ? th.ok : th.warn, ALIGN_LEFT,
               tm.srvMapValid ? "SYNC %lus AGO" : "WAIT SYNC", (unsigned long)ageS);

  drawCard(fb, rx, 81, rw, 62, 5, th, false);
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 86, th.accent, ALIGN_LEFT, "3D SURF  %u", (unsigned)tm.srvSurfels);
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 97, th.ok, ALIGN_LEFT, "FREE     %u", (unsigned)tm.srvFreeCells);
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 108, th.warn, ALIGN_LEFT, "WALLS    %u", (unsigned)tm.srvOccCells);
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 119, th.textSub, ALIGN_LEFT, "GRID %umm", (unsigned)tm.srvResMm);
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 130, th.text, ALIGN_LEFT, "X%+.1f Y%+.1f",
               tm.srvRoverXmm / 1000.0f, tm.srvRoverYmm / 1000.0f);
}

void DisplayUI::draw2wdDrive(const RemoteTelemetry &tm) {
  const UiThemePalette &th = uiTheme(tm.uiTheme);
  uint16_t *fb = canvas->getFramebuffer();
  drawHeader(tm, "2WD DRIVE", 2, 4);
  if (!fb) return;

  drawCard(fb, 4, 20, 106, 122, 6, th, false);
  const float cx = 57.0f, cy = 81.0f;
  drawCircleAA(fb, cx, cy, 40.0f, th.border, 220);
  drawCircleAA(fb, cx, cy, 39.0f, th.grid, 150);
  drawCircleAA(fb, cx, cy, 8.5f, th.grid, 190);
  drawHLine(fb, 51, 81, 13, th.border, 200);
  drawVLine(fb, 57, 75, 13, th.border, 200);

  float effP = tm.ctrlPitchDeg, effR = -tm.ctrlRollDeg;
  if (tm.airAxis == 1) { effP = tm.ctrlRollDeg; effR = -tm.ctrlPitchDeg; }
  else if (tm.airAxis == 2) { effP = -tm.ctrlPitchDeg; effR = -tm.ctrlRollDeg; }
  else if (tm.airAxis == 3) { effP = tm.ctrlPitchDeg; effR = tm.ctrlRollDeg; }
  else if (tm.airAxis == 4) { effP = -tm.ctrlPitchDeg; effR = tm.ctrlRollDeg; }
  else if (tm.airAxis == 5) { effP = -tm.ctrlRollDeg; effR = tm.ctrlPitchDeg; }

  float bx = cx, by = cy;
  uint16_t bubbleCol = th.accent;
  if (tm.ctrlSource == CTRL_AIR_REMOTE) {
    float hy = cy - constrain(effP, -25.0f, 25.0f) * 1.15f;
    float rRad = constrain(effR, -35.0f, 35.0f) * DEG_TO_RAD;
    float hdx = cosf(rRad) * 23.0f, hdy = sinf(rRad) * 23.0f;
    drawLineAAClip(fb, cx - hdx, hy + hdy, cx + hdx, hy - hdy, 7, 22, 107, 138, th.accent, 145);
    bx = cx + constrain(effR * 1.32f, -33.0f, 33.0f);
    by = cy - constrain(effP * 1.32f, -33.0f, 33.0f);
    bool inDeadband = (fabsf(effP) <= 4.0f && fabsf(effR) <= 4.0f);
    bubbleCol = tm.r2wdEStop ? th.danger : (tm.deadmanEngaged ? (inDeadband ? th.ok : th.accent) : th.warn);
  } else {
    bx = cx + constrain((tm.r2wdCmdStrPm / 1000.0f) * 33.0f, -33.0f, 33.0f);
    by = cy - constrain((tm.r2wdCmdThrPm / 1000.0f) * 33.0f, -33.0f, 33.0f);
    bubbleCol = tm.r2wdEStop ? th.danger : (tm.isTurbo ? th.warn : th.ok);
  }
  drawLineAA(fb, cx, cy, bx, by, th.borderHi, 200);
  fillCircleAA(fb, bx, by, 5.8f, bubbleCol);
  drawCircleAA(fb, bx, by, 6.2f, th.text, 220);

  const bool drvFrontUsOk = tm.r2wdLinked && ((tm.r2wdAuxMask & R2WD_AUX_SENS_US_FRONT) != 0);
  const bool drvRearOk = tm.r2wdLinked && ((tm.r2wdAuxMask & R2WD_AUX_SENS_US_REAR) != 0);
  const bool drvRearStop = tm.r2wdLinked && (((tm.r2wdAuxMask & R2WD_AUX_FLAG_REAR_STOP) != 0) || ((tm.r2wdCliffMask & 0x01) != 0));
  if (drvFrontUsOk && tm.r2wdSideLeftMm < 600) {
    drawBearingArcAA(fb, cx, cy, 42.0f, -0.45f, 0.45f, 2.0f, thermalRange565(tm.r2wdSideLeftMm, th), 235, 10);
  }
  if (drvRearOk && (drvRearStop || tm.r2wdRearMm < 600)) {
    drawBearingArcAA(fb, cx, cy, 42.0f, (float)M_PI - 0.50f, (float)M_PI + 0.50f, 2.0f,
                     drvRearStop ? th.danger : thermalRange565(tm.r2wdRearMm, th), 235, 10);
  }

  // US top & bottom micro readouts inside gimbal card
  if (!tm.r2wdLinked) drawTextAA(fb, FONT_MICRO, 10, 24, "F-US --", th.textMuted, ALIGN_LEFT);
  else if (!drvFrontUsOk) drawTextAA(fb, FONT_MICRO, 10, 24, "F-US N/A", th.textMuted, ALIGN_LEFT);
  else if (tm.r2wdSideLeftMm < R2WD_TOF_INVALID_MM) drawPrintfAA(fb, FONT_MICRO, 10, 24, thermalRange565(tm.r2wdSideLeftMm, th), ALIGN_LEFT, "F %dcm", (int)(tm.r2wdSideLeftMm / 10));
  else drawTextAA(fb, FONT_MICRO, 10, 24, "F CLR", th.ok, ALIGN_LEFT);

  if (!tm.r2wdLinked) drawTextAA(fb, FONT_MICRO, 104, 130, "R-US --", th.textMuted, ALIGN_RIGHT);
  else if (!drvRearOk) drawTextAA(fb, FONT_MICRO, 104, 130, "R-US N/A", th.textMuted, ALIGN_RIGHT);
  else if (drvRearStop) drawTextAA(fb, FONT_MICRO, 104, 130, "R STOP!", th.danger, ALIGN_RIGHT);
  else if (tm.r2wdRearMm < R2WD_TOF_INVALID_MM) drawPrintfAA(fb, FONT_MICRO, 104, 130, thermalRange565(tm.r2wdRearMm, th), ALIGN_RIGHT, "R %dcm", (int)(tm.r2wdRearMm / 10));
  else drawTextAA(fb, FONT_MICRO, 104, 130, "R CLR", th.ok, ALIGN_RIGHT);

  // Right Controls Card
  const int rx = 114, rw = 122;
  uint16_t mCol = tm.r2wdEStop ? th.danger : th.accent;
  drawPill(fb, rx, 20, 82, 18, tm.r2wdEStop ? lerp565(th.danger, th.bg, 180) : th.cardSel, mCol,
           tm.r2wdEStop ? "E-STOP" : r2wdModeLabel(tm.r2wdMode), FONT_UI, mCol, mCol);
  const char *srcTag = (tm.ctrlSource == CTRL_AIR_REMOTE)
                         ? (tm.deadmanEngaged ? "AIR*" : "AIR")
                         : (tm.deadmanEngaged ? "AUTO" : "JOY");
  uint16_t srcCol = tm.deadmanEngaged ? th.ok : th.warn;
  drawPill(fb, 199, 20, 37, 18, th.card, th.border, srcTag, FONT_MICRO, srcCol);

  drawCard(fb, rx, 41, rw, 101, 5, th, false);
  drawPrintfAA(fb, FONT_MICRO, rx + 7, 46, th.textSub, ALIGN_LEFT, "PIT %+5.1f\x7F", effP);
  drawPrintfAA(fb, FONT_MICRO, rx + rw - 6, 46, th.textSub, ALIGN_RIGHT, "ROL %+5.1f\x7F", effR);

  int thrPct = tm.r2wdCmdThrPm / 10;
  int strPct = tm.r2wdCmdStrPm / 10;
  drawTextAA(fb, FONT_MICRO, rx + 7, 60, "THROTTLE", th.textMuted, ALIGN_LEFT);
  drawPrintfAA(fb, FONT_MICRO, rx + rw - 6, 60, th.accent, ALIGN_RIGHT, "%+d%%", thrPct);
  drawBipolarBar(fb, rx + 7, 71, rw - 14, 6, thrPct / 100.0f, th.gridDim, th.ok, th.accent, th.textMuted);

  drawTextAA(fb, FONT_MICRO, rx + 7, 83, "STEERING", th.textMuted, ALIGN_LEFT);
  drawPrintfAA(fb, FONT_MICRO, rx + rw - 6, 83, th.accent, ALIGN_RIGHT, "%+d%%", strPct);
  drawBipolarBar(fb, rx + 7, 94, rw - 14, 6, strPct / 100.0f, th.gridDim, th.ok, th.accent, th.textMuted);

  bool drvTofOk = tm.r2wdLinked && ((tm.r2wdStatusFlags & R2WD_STATUS_TOF_OK) != 0);
  drawPrintfAA(fb, FONT_MICRO, rx + 7, 108, th.ok, ALIGN_LEFT, "PWR %u%%", tm.r2wdMaxPwmPct);
  if (!tm.r2wdLinked) drawTextAA(fb, FONT_MICRO, rx + rw - 6, 108, "TOF --", th.textMuted, ALIGN_RIGHT);
  else if (!drvTofOk) drawTextAA(fb, FONT_MICRO, rx + rw - 6, 108, "TOF OFF", th.danger, ALIGN_RIGHT);
  else if (tm.r2wdMinFrontMm >= R2WD_TOF_INVALID_MM) drawTextAA(fb, FONT_MICRO, rx + rw - 6, 108, "TOF CLR", th.ok, ALIGN_RIGHT);
  else drawPrintfAA(fb, FONT_MICRO, rx + rw - 6, 108, thermalRange565(tm.r2wdMinFrontMm, th), ALIGN_RIGHT, "TOF %dcm", (int)(tm.r2wdMinFrontMm / 10));

  drawPrintfAA(fb, FONT_MICRO, rx + 7, 123, th.accent2, ALIGN_LEFT, "SPD %+5.2f m/s", constrain(tm.r2wdLinMms / 1000.0f, -9.99f, 9.99f));

  if (tm.r2wdEStop) {
    drawPill(fb, 26, 118, 188, 22, lerp565(th.danger, th.bg, 150), th.danger, "E-STOP LATCHED  -  PRESS IO7 TO CLEAR", FONT_MICRO, th.text, th.danger);
  }
  drawTextAA(fb, FONT_MICRO, 120, 144, "IO7:STOP | IO8:TRIG | KNOB:PWM", th.textSub, ALIGN_CENTER);
}

void DisplayUI::draw2wdTof3dRays(const RemoteTelemetry &tm, int vx, int vy, int vw, int vh) {
  const UiThemePalette &th = uiTheme(tm.uiTheme);
  uint16_t *fb = canvas->getFramebuffer();
  if (!fb) return;

  fillRoundRectAA(fb, vx, vy, vw, vh, 6, th.isLight ? rgb565(12, 18, 28) : th.cardBot, th.isLight ? rgb565(18, 26, 40) : th.bg);
  drawRoundRectAA(fb, vx, vy, vw, vh, 6, th.border, 210);

  const float az = tm.r2wdTofAzDeg * DEG_TO_RAD;
  const float el = constrain(tm.r2wdTofElDeg, 5.0f, 60.0f) * DEG_TO_RAD;
  const float ca = cosf(az), sa = sinf(az);
  const float ce = cosf(el), se = sinf(el);

  const float camDist = 2.65f, focal = (float)vw * 1.15f;
  const float cx0 = (float)vx + (float)vw * 0.48f, cy0 = (float)vy + (float)vh * 0.56f;

  auto proj = [&](float wx, float wy, float wz, float &sx, float &sy, float &cz) -> bool {
    const float sxp = wx - 0.55f;
    const float x1 = sxp * ca + wy * sa;
    const float y1 = -sxp * sa + wy * ca;
    const float z1 = wz;
    const float rx = x1 * ce + z1 * se;
    const float rz = -x1 * se + z1 * ce;
    const float depth = camDist + rx;
    if (depth < 0.25f) return false;
    cz = depth;
    sx = cx0 - (y1 / depth) * focal;
    sy = cy0 - (rz / depth) * focal;
    return true;
  };

  uint16_t floorCol = th.isLight ? rgb565(34, 48, 68) : th.grid;
  for (int i = 0; i <= 4; ++i) {
    const float fx = 0.25f * (float)i + 0.15f;
    float x0, y0, x1, y1, d0, d1;
    if (proj(fx, -0.45f, -0.15f, x0, y0, d0) && proj(fx, 0.45f, -0.15f, x1, y1, d1)) {
      drawLineAAClip(fb, x0, y0, x1, y1, vx + 2, vy + 2, vx + vw - 3, vy + vh - 3, floorCol, 120);
    }
  }
  for (int i = -2; i <= 2; ++i) {
    const float fy = 0.20f * (float)i;
    float x0, y0, x1, y1, d0, d1;
    if (proj(0.15f, fy, -0.15f, x0, y0, d0) && proj(1.15f, fy, -0.15f, x1, y1, d1)) {
      drawLineAAClip(fb, x0, y0, x1, y1, vx + 2, vy + 2, vx + vw - 3, vy + vh - 3, floorCol, 120);
    }
  }

  const float pcbHalfW = 0.12f, pcbHalfH = 0.08f, pcbBack = -0.05f, pcbFront = 0.0f;
  float pSx[8], pSy[8], pd;
  bool pOk[8];
  const float corners[8][3] = {
    {pcbBack, -pcbHalfW, -pcbHalfH}, {pcbBack, pcbHalfW, -pcbHalfH},
    {pcbBack, pcbHalfW, pcbHalfH},   {pcbBack, -pcbHalfW, pcbHalfH},
    {pcbFront, -pcbHalfW, -pcbHalfH},{pcbFront, pcbHalfW, -pcbHalfH},
    {pcbFront, pcbHalfW, pcbHalfH},  {pcbFront, -pcbHalfW, pcbHalfH}
  };
  for (int k = 0; k < 8; ++k) pOk[k] = proj(corners[k][0], corners[k][1], corners[k][2], pSx[k], pSy[k], pd);
  const uint8_t edges[12][2] = {{0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};
  for (int e = 0; e < 12; ++e) {
    const int a = edges[e][0], b = edges[e][1];
    if (pOk[a] && pOk[b]) drawLineAAClip(fb, pSx[a], pSy[a], pSx[b], pSy[b], vx + 2, vy + 2, vx + vw - 3, vy + vh - 3, th.ok, 210);
  }

  float ox = (float)(vx + vw / 2), oy = (float)(vy + vh / 2), od = 1.0f;
  proj(0.01f, 0.0f, 0.0f, ox, oy, od);

  const int dim = (tm.r2wdGridRes == 16) ? 4 : 8;
  const float halfIdx = 0.5f * (float)(dim - 1);
  const float stepRad = (45.0f * DEG_TO_RAD) / (float)dim;
  struct RayDraw { float sx, sy, depth; uint16_t col; } rays[64];
  int count = 0;

  if (tm.r2wdLinked && (tm.r2wdStatusFlags & R2WD_STATUS_TOF_OK)) {
    for (int r = 0; r < dim; ++r) {
      const float tz = tanf((halfIdx - (float)r) * stepRad);
      for (int c = 0; c < dim; ++c) {
        const uint8_t c2 = tm.r2wdGrid2cm[r * dim + c];
        if (c2 >= 200) continue;
        uint16_t mm = (uint16_t)c2 * 20u;
        if (mm < 40u) continue;
        if (mm > 2000u) mm = 2000u;
        const float ty = tanf((halfIdx - (float)c) * stepRad);
        const float distM = (float)mm * 0.001f;
        float ex, ey, ed;
        if (!proj(distM, distM * ty, distM * tz, ex, ey, ed)) continue;
        rays[count++] = {ex, ey, ed, thermalRange565(mm, th)};
      }
    }
  }
  for (int i = 1; i < count; ++i) {
    RayDraw k = rays[i]; int j = i - 1;
    while (j >= 0 && rays[j].depth < k.depth) { rays[j + 1] = rays[j]; --j; }
    rays[j + 1] = k;
  }
  for (int i = 0; i < count; ++i) {
    float sx = constrain(rays[i].sx, (float)(vx + 3), (float)(vx + vw - 4));
    float sy = constrain(rays[i].sy, (float)(vy + 3), (float)(vy + vh - 4));
    drawLineAAClip(fb, ox, oy, sx, sy, vx + 2, vy + 2, vx + vw - 3, vy + vh - 3, rays[i].col, 155);
    fillCircleAA(fb, sx, sy, 1.8f, rays[i].col, 240);
  }
  fillCircleAA(fb, ox, oy, 2.2f, th.warn);
}

void DisplayUI::draw2wdRadar(const RemoteTelemetry &tm) {
  const UiThemePalette &th = uiTheme(tm.uiTheme);
  uint16_t *fb = canvas->getFramebuffer();
  const int dim = (tm.r2wdGridRes == 16) ? 4 : 8;
  const bool use3d = tm.r2wdTof3dView;
  drawHeader(tm, use3d ? "TOF 3D RAY" : "TOF 8x8", 3, 4);
  if (!fb) return;

  const int vx = 4, vy = 20, vw = 128, vh = 112;
  const int gx = 6, gy = 21, gSize = 104;
  if (use3d) {
    draw2wdTof3dRays(tm, vx, vy, vw, vh);
  } else {
    drawCard(fb, vx, vy, gSize + 6, gSize + 6, 5, th, false);
    const int cellPx = gSize / dim;
    for (int r = 0; r < dim; r++) {
      for (int c = 0; c < dim; c++) {
        uint8_t c2 = tm.r2wdGrid2cm[r * dim + c];
        uint16_t col = th.gridDim;
        if (tm.r2wdLinked && (tm.r2wdStatusFlags & R2WD_STATUS_TOF_OK) && c2 < 200) {
          col = thermalRange565((uint16_t)c2 * 20u, th);
        }
        fillRoundRectAA(fb, gx + 1 + c * cellPx, gy + 1 + r * cellPx, cellPx - 2, cellPx - 2, 2, col, lerp565(col, th.bg, 40));
      }
    }
  }

  if (!tm.r2wdLinked) {
    drawPill(fb, vx + 16, vy + 44, 94, 22, th.card, th.warn, "WAIT ROVER...", FONT_MICRO, th.warn, th.warn);
  } else if (!(tm.r2wdStatusFlags & R2WD_STATUS_TOF_OK)) {
    const char *err = (tm.r2wdTofDiag & 0x80) ? "TOF INIT 84KB" : ((tm.r2wdTofDiag & 0x40) ? "TOF RETRY..." : "TOF OFFLINE");
    drawPill(fb, vx + 12, vy + 44, 104, 22, lerp565(th.danger, th.bg, 180), th.danger, err, FONT_MICRO, th.danger, th.danger);
  }

  // US F/R bars under radar scope
  const bool radFrontUsOk = tm.r2wdLinked && ((tm.r2wdAuxMask & R2WD_AUX_SENS_US_FRONT) != 0);
  const bool radRearOk = tm.r2wdLinked && ((tm.r2wdAuxMask & R2WD_AUX_SENS_US_REAR) != 0);
  const bool radRearStop = tm.r2wdLinked && (((tm.r2wdAuxMask & R2WD_AUX_FLAG_REAR_STOP) != 0) || ((tm.r2wdCliffMask & 0x01) != 0));
  int barY = use3d ? (vy + vh + 4) : (gy + gSize + 9);
  int barW = use3d ? 58 : 49;
  if (radFrontUsOk || radRearOk) {
    float fFr = radFrontUsOk ? ((tm.r2wdSideLeftMm < R2WD_TOF_INVALID_MM) ? constrain((float)tm.r2wdSideLeftMm / 1500.0f, 0.04f, 1.0f) : 1.0f) : 0.0f;
    float rFr = radRearOk ? (radRearStop ? 0.04f : ((tm.r2wdRearMm < R2WD_TOF_INVALID_MM) ? constrain((float)tm.r2wdRearMm / 1500.0f, 0.04f, 1.0f) : 1.0f)) : 0.0f;
    drawCapsuleBar(fb, vx, barY, barW, 6, fFr, th.gridDim, radFrontUsOk ? thermalRange565(tm.r2wdSideLeftMm, th) : th.textMuted);
    drawCapsuleBar(fb, vx + barW + 6, barY, barW, 6, rFr, th.gridDim, radRearOk ? (radRearStop ? th.danger : thermalRange565(tm.r2wdRearMm, th)) : th.textMuted);
  }

  // Right Hardware Diagnostics Card
  const int rx = use3d ? 136 : 118, rw = 236 - rx;
  drawCard(fb, rx, 20, rw, 122, 5, th, false);
  const bool radTofOk = tm.r2wdLinked && ((tm.r2wdStatusFlags & R2WD_STATUS_TOF_OK) != 0);
  if (!tm.r2wdLinked) drawTextAA(fb, FONT_MICRO, rx + 6, 24, "TOF WAIT LINK", th.warn, ALIGN_LEFT);
  else if (radTofOk) drawPrintfAA(fb, FONT_MICRO, rx + 6, 24, th.accent, ALIGN_LEFT, "TOF %dx%d %s", dim, dim, dim == 4 ? "60Hz" : "15Hz");
  else drawTextAA(fb, FONT_MICRO, rx + 6, 24, "TOF OFFLINE", th.danger, ALIGN_LEFT);

  if (!radTofOk) drawTextAA(fb, FONT_UI, rx + 6, 36, "FRN  --", th.textMuted, ALIGN_LEFT);
  else if (tm.r2wdMinFrontMm < R2WD_TOF_INVALID_MM) drawPrintfAA(fb, FONT_UI, rx + 6, 36, thermalRange565(tm.r2wdMinFrontMm, th), ALIGN_LEFT, "FRN %4umm", tm.r2wdMinFrontMm);
  else drawTextAA(fb, FONT_UI, rx + 6, 36, "FRN CLEAR", th.ok, ALIGN_LEFT);

  char lStr[8], rStr[8];
  if (!radTofOk || tm.r2wdLeftClearMm >= R2WD_TOF_INVALID_MM) strcpy(lStr, "---"); else snprintf(lStr, sizeof lStr, "%ucm", (unsigned)(tm.r2wdLeftClearMm / 10));
  if (!radTofOk || tm.r2wdRightClearMm >= R2WD_TOF_INVALID_MM) strcpy(rStr, "---"); else snprintf(rStr, sizeof rStr, "%ucm", (unsigned)(tm.r2wdRightClearMm / 10));
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 51, th.textSub, ALIGN_LEFT, "L:%s  R:%s", lStr, rStr);
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 63, th.accent2, ALIGN_LEFT, "SPD %+4.2fm/s", constrain(tm.r2wdLinMms / 1000.0f, -9.99f, 9.99f));
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 75, th.textSub, ALIGN_LEFT, "TRN %+5.1f d/s", constrain(tm.r2wdAngDps10 / 10.0f, -999.9f, 999.9f));
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 87, th.ok, ALIGN_LEFT, "ENC %+d / %+d", (int)tm.r2wdEncLeft, (int)tm.r2wdEncRight);
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 99, th.text, ALIGN_LEFT, "P:%+3d\x7F R:%+3d\x7F", (int)lroundf(tm.r2wdPitchCdeg / 100.0f), (int)lroundf(tm.r2wdRollCdeg / 100.0f));
  bool imuOk = tm.r2wdLinked && ((tm.r2wdStatusFlags & R2WD_STATUS_IMU_OK) != 0);
  drawPrintfAA(fb, FONT_MICRO, rx + 6, 111, imuOk ? th.ok : th.danger, ALIGN_LEFT, "IMU:%s  CH:%02u", imuOk ? "OK" : "OFF", tm.r2wdWifiCh);
  if (use3d) {
    drawPrintfAA(fb, FONT_MICRO, rx + 6, 123, th.warn, ALIGN_LEFT, "AZ:%+3d EL:%2d", (int)lroundf(tm.r2wdTofAzDeg), (int)lroundf(tm.r2wdTofElDeg));
  } else {
    drawPrintfAA(fb, FONT_MICRO, rx + 6, 123, th.textSub, ALIGN_LEFT, "F:%s R:%s",
                 radFrontUsOk && tm.r2wdSideLeftMm < R2WD_TOF_INVALID_MM ? "US" : "CLR",
                 radRearOk && tm.r2wdRearMm < R2WD_TOF_INVALID_MM ? "US" : "CLR");
  }
  drawTextAA(fb, FONT_MICRO, 120, 144, use3d ? "IO7+KNOB:ORBIT  |  IO7+SW:8x8 GRID" : "IO7+SW:3D RAYS  |  SW:SLAM MAP", th.textSub, ALIGN_CENTER);
}

int DisplayUI::getVisibleMenuList(const RemoteTelemetry &tm, int outVis[]) const {
  int n = 0;
  auto push = [&](int idx) {
    if (n < MENU_ITEM_COUNT) outVis[n++] = idx;
  };
  push(0);  // Target Device
  push(44); // UI Theme (prominent right under Target Device!)
  if (tm.devMode == DEV_ROVER2WD) {
    const int k2wd[] = {33, 45, 43, 34, 38, 39, 40, 35, 36, 37, 13};
    for (int k : k2wd) push(k);
    if (tm.ctrlSource == CTRL_AIR_REMOTE) { push(14); push(21); push(30); }
    push(16); push(17);
  } else if (tm.devMode == DEV_ROVER) {
    const int kmec[] = {9, 10, 11, 12, 15, 13};
    for (int k : kmec) push(k);
    if (tm.ctrlSource == CTRL_AIR_REMOTE) { push(14); push(21); push(30); }
    const int kmec2[] = {16, 17, 18, 19, 20, 31, 32};
    for (int k : kmec2) push(k);
  } else {
    for (int k = 1; k <= 8; k++) push(k);
  }
  const int kCommon[] = {23, 24, 22, 25, 27, 26, 29, 41, 42};
  for (int k : kCommon) push(k);
  return n;
}

void DisplayUI::toggleMenu(const RemoteTelemetry &tm) {
  inMenu = !inMenu;
  if (inMenu) {
    menuDev = tm.devMode;
    menuIndex = (tm.devMode == DEV_ROVER2WD) ? 33 : (tm.devMode == DEV_ROVER ? 9 : 1);
  }
}

void DisplayUI::menuNext(const RemoteTelemetry &tm) {
  if (!inMenu) return;
  int vis[MENU_ITEM_COUNT];
  int n = getVisibleMenuList(tm, vis);
  for (int i = 0; i < n; i++) {
    if (vis[i] == menuIndex) { menuIndex = vis[(i + 1) % n]; return; }
  }
  menuIndex = vis[0];
}

void DisplayUI::menuPrev(const RemoteTelemetry &tm) {
  if (!inMenu) return;
  int vis[MENU_ITEM_COUNT];
  int n = getVisibleMenuList(tm, vis);
  for (int i = 0; i < n; i++) {
    if (vis[i] == menuIndex) { menuIndex = vis[(i + n - 1) % n]; return; }
  }
  menuIndex = vis[0];
}

void DisplayUI::drawMenu(const RemoteTelemetry &tm) {
  const UiThemePalette &th = uiTheme(tm.uiTheme);
  uint16_t *fb = canvas->getFramebuffer();
  const int rows = 5, rowH = 26, top = 21;
  int vis[MENU_ITEM_COUNT];
  int nVis = getVisibleMenuList(tm, vis);
  int pos = 0;
  for (int k = 0; k < nVis; k++) {
    if (vis[k] == menuIndex) { pos = k; break; }
  }
  char mTitle[20];
  snprintf(mTitle, sizeof(mTitle), "CFG %d/%d", pos + 1, nVis);
  drawHeader(tm, mTitle);
  if (!fb) return;

  int first = constrain(pos - rows / 2, 0, max(0, nVis - rows));
  for (int r = 0; r < rows && (first + r) < nVis; r++) {
    int i = vis[first + r], y = top + r * rowH;
    bool sel = (i == menuIndex);
    drawCard(fb, 4, y, 226, rowH - 3, 5, th, sel, sel ? th.accent : 0);
    drawTextAA(fb, FONT_UI, 13, y + 6, MENU_ITEMS[i], sel ? th.text : th.textSub, ALIGN_LEFT);

    const int rx = 224;
    switch (i) {
      case 0: drawTextAA(fb, FONT_BOLD, rx, y + 5, DEV_NAMES[tm.devMode % DEV_COUNT], th.accent, ALIGN_RIGHT); break;
      case 1: drawTextAA(fb, FONT_UI, rx, y + 6, ARM_CTRL_NAMES[tm.armCtrlMode % 4], th.accent, ALIGN_RIGHT); break;
      case 2: drawTextAA(fb, FONT_UI, rx, y + 6, ARM_JOINT_NAMES[tm.armActiveJoint % 6], th.ok, ALIGN_RIGHT); break;
      case 3: drawTextAA(fb, FONT_UI, rx, y + 6, ARM_PRESET_NAMES[tm.armPresetIdx % 7], th.warn, ALIGN_RIGHT); break;
      case 4: drawTextAA(fb, FONT_UI, rx, y + 6, ARM_CAL_REF_NAMES[tm.armCalRefIdx % 5], th.accent, ALIGN_RIGHT); break;
      case 5: {
        uint8_t aj = tm.armActiveJoint % 6;
        if (aj == 5 && tm.armClawMode != 0) drawPrintfAA(fb, FONT_UI, rx, y + 6, th.warn, ALIGN_RIGHT, "Stop %dus", 1500 + tm.armTrimUs[5]);
        else drawPrintfAA(fb, FONT_UI, rx, y + 6, th.ok, ALIGN_RIGHT, "J%d %+dus", aj + 1, tm.armTrimUs[aj]);
        break;
      }
      case 6: drawTextAA(fb, FONT_UI, rx, y + 6, ARM_CLAW_MODE_NAMES[tm.armClawMode % 3], th.warn, ALIGN_RIGHT); break;
      case 7: drawPrintfAA(fb, FONT_UI, rx, y + 6, th.accent, ALIGN_RIGHT, "%dms", tm.armClawStrokeMs); break;
      case 8: drawTextAA(fb, FONT_MICRO, rx, y + 7, "L:Opn R:Cls C:0", th.warn, ALIGN_RIGHT); break;
      case 9: drawTextAA(fb, FONT_UI, rx, y + 6, MODE_NAMES_REMOTE[tm.roverMode % MODE_COUNT], th.warn, ALIGN_RIGHT); break;
      case 10: drawTextAA(fb, FONT_UI, rx, y + 6, tm.semiAuto ? "ON (TANK)" : "OFF", tm.semiAuto ? th.ok : th.textMuted, ALIGN_RIGHT); break;
      case 11: drawPrintfAA(fb, FONT_UI, rx, y + 6, th.ok, ALIGN_RIGHT, "%d%%", tm.autoSpeed); break;
      case 12: drawTextAA(fb, FONT_UI, rx, y + 6, tm.crashProtect ? "ON (ALL)" : "OFF", tm.crashProtect ? th.ok : th.danger, ALIGN_RIGHT); break;
      case 13: drawTextAA(fb, FONT_UI, rx, y + 6, tm.ctrlSource == CTRL_JOYSTICK ? "Joystick" : "Air Tilt", th.accent, ALIGN_RIGHT); break;
      case 14: drawTextAA(fb, FONT_UI, rx, y + 6, AIR_AXIS_NAMES[tm.airAxis % 6], th.ok, ALIGN_RIGHT); break;
      case 15:
        drawPrintfAA(fb, FONT_UI, rx - 46, y + 6, th.ok, ALIGN_RIGHT, "%d%%", tm.speedLimit);
        drawCapsuleBar(fb, rx - 42, y + 9, 42, 5, tm.speedLimit / 100.0f, th.gridDim, th.ok);
        break;
      case 16: drawPrintfAA(fb, FONT_UI, rx, y + 6, th.accent, ALIGN_RIGHT, "%d%%", tm.deadzonePct); break;
      case 17: {
        const char *expStr = (tm.expoPct >= 80) ? "Precise" : (tm.expoPct >= 50 ? "Sport" : (tm.expoPct >= 20 ? "Mild" : "Linear"));
        drawPrintfAA(fb, FONT_UI, rx, y + 6, th.warn, ALIGN_RIGHT, "%s %d%%", expStr, tm.expoPct);
        break;
      }
      case 18: drawPrintfAA(fb, FONT_UI, rx, y + 6, tm.trimFwd ? th.accent : th.textMuted, ALIGN_RIGHT, "%+d%%", tm.trimFwd); break;
      case 19: drawPrintfAA(fb, FONT_UI, rx, y + 6, tm.trimStrafe ? th.accent : th.textMuted, ALIGN_RIGHT, "%+d%%", tm.trimStrafe); break;
      case 20: drawPrintfAA(fb, FONT_UI, rx, y + 6, tm.trimYaw ? th.accent : th.textMuted, ALIGN_RIGHT, "%+d%%", tm.trimYaw); break;
      case 21: drawPrintfAA(fb, FONT_UI, rx, y + 6, th.ok, ALIGN_RIGHT, "%d / 10", tm.gyroSmoothing); break;
      case 22:
        drawPrintfAA(fb, FONT_UI, rx - 46, y + 6, th.accent, ALIGN_RIGHT, "%d%%", tm.brightness);
        drawCapsuleBar(fb, rx - 42, y + 9, 42, 5, tm.brightness / 100.0f, th.gridDim, th.accent);
        break;
      case 23: drawTextAA(fb, FONT_UI, rx, y + 6, tm.hapticsOn ? "ON" : "OFF", tm.hapticsOn ? th.ok : th.danger, ALIGN_RIGHT); break;
      case 24: drawPrintfAA(fb, FONT_UI, rx, y + 6, tm.hapticStrength ? th.ok : th.danger, ALIGN_RIGHT, "%d%%", tm.hapticStrength); break;
      case 25: {
        const char *mNames[3] = {"Jog", "3Way", "Cont"};
        drawPrintfAA(fb, FONT_UI, rx, y + 6, th.accent, ALIGN_RIGHT, "%s C%uD%u", mNames[tm.encMode % 3], tm.encRawClk ? 1u : 0u, tm.encRawDt ? 1u : 0u);
        break;
      }
      case 26: {
        const char *repNames[4] = {"OFF", "Norm", "Fast", "Slow"};
        drawTextAA(fb, FONT_UI, rx, y + 6, repNames[tm.encRepeat % 4], tm.encRepeat ? th.ok : th.textMuted, ALIGN_RIGHT);
        break;
      }
      case 27: {
        const char *pinNames[4] = {"Auto", "IO10", "IO17", "10+15"};
        drawTextAA(fb, FONT_UI, rx, y + 6, pinNames[tm.encDtPin % 4], th.warn, ALIGN_RIGHT);
        break;
      }
      case 28: {
        const char *sensNames[3] = {"High", "Norm", "Low"};
        drawTextAA(fb, FONT_UI, rx, y + 6, sensNames[tm.encSens % 3], th.accent, ALIGN_RIGHT);
        break;
      }
      case 29: case 30: case 32: drawTextAA(fb, FONT_MICRO, rx, y + 7, "CLICK TO RUN", th.accent, ALIGN_RIGHT); break;
      case 31: drawTextAA(fb, FONT_UI, rx, y + 6, (tm.calFlags & CAL_LEVEL_OK) ? "DONE" : "CLICK", (tm.calFlags & CAL_LEVEL_OK) ? th.ok : th.textMuted, ALIGN_RIGHT); break;
      case 33: drawTextAA(fb, FONT_BOLD, rx, y + 5, r2wdModeLabel(tm.r2wdMode), th.warn, ALIGN_RIGHT); break;
      case 34: {
        uint16_t pwmCol = (tm.r2wdMaxPwmPct > 85) ? th.warn : th.ok;
        drawPrintfAA(fb, FONT_UI, rx - 46, y + 6, pwmCol, ALIGN_RIGHT, "%2u%%", tm.r2wdMaxPwmPct);
        drawCapsuleBar(fb, rx - 42, y + 9, 42, 5, (float)tm.r2wdMaxPwmPct / 95.0f, th.gridDim, pwmCol);
        break;
      }
      case 35: drawTextAA(fb, FONT_MICRO, rx, y + 7, "TRIGGER", th.accent, ALIGN_RIGHT); break;
      case 36: drawTextAA(fb, FONT_UI, rx, y + 6, tm.r2wdReturnHome ? "ACTIVE" : "OFF", tm.r2wdReturnHome ? th.warn : th.textMuted, ALIGN_RIGHT); break;
      case 37: drawTextAA(fb, FONT_UI, rx, y + 6, tm.r2wdUseMag ? "ON" : "OFF", tm.r2wdUseMag ? th.ok : th.danger, ALIGN_RIGHT); break;
      case 38: drawTextAA(fb, FONT_UI, rx, y + 6, tm.r2wdInvLeft ? "INVERT" : "NORM", tm.r2wdInvLeft ? th.warn : th.textMuted, ALIGN_RIGHT); break;
      case 39: drawTextAA(fb, FONT_UI, rx, y + 6, tm.r2wdInvRight ? "INVERT" : "NORM", tm.r2wdInvRight ? th.warn : th.textMuted, ALIGN_RIGHT); break;
      case 40: drawTextAA(fb, FONT_UI, rx, y + 6, tm.r2wdRearGuard ? "ON" : "OFF", tm.r2wdRearGuard ? th.ok : th.danger, ALIGN_RIGHT); break;
      case 41: drawTextAA(fb, FONT_BOLD, rx, y + 5, "SAVE NVS", th.ok, ALIGN_RIGHT); break;
      case 42: drawTextAA(fb, FONT_UI, rx, y + 6, "EXIT", th.textMuted, ALIGN_RIGHT); break;
      case 43: drawTextAA(fb, FONT_UI, rx, y + 6, tm.r2wdTof3dView ? "3D 64-RAY" : "8x8 GRID", th.accent, ALIGN_RIGHT); break;
      case 44: {
        // Theme selector name + 3 crisp rounded palette swatches
        drawTextAA(fb, FONT_BOLD, rx - 30, y + 5, th.name, th.accent, ALIGN_RIGHT);
        for (int s = 0; s < 3; ++s) {
          int sx = rx - 24 + s * 9;
          fillRoundRectAA(fb, sx, y + 6, 7, 11, 2, th.swatch[s], th.swatch[s]);
          drawRoundRectAA(fb, sx, y + 6, 7, 11, 2, th.borderHi, 200);
        }
        break;
      }
      case 45:
        drawTextAA(fb, FONT_BOLD, rx, y + 5, (tm.r2wdTrigMode == R2WD_MODE_SEMI_AUTO) ? "SEMI-AUTO" : "EYES-CLS", th.ok, ALIGN_RIGHT);
        break;
      default: break;
    }
  }

  if (nVis > rows) {
    int barH = rows * rowH - 4;
    int thumbH = max(14, barH * rows / nVis);
    int thumbY = top + (barH - thumbH) * first / (nVis - rows);
    fillRoundRectAA(fb, 234, top, 3, barH, 1, th.gridDim, th.gridDim);
    fillRoundRectAA(fb, 234, thumbY, 3, thumbH, 1, th.accent, th.accent2);
  }
}

static inline uint16_t boostBottomCol(uint16_t col, const UiThemePalette &th) {
  return lerp565(col, th.isLight ? (uint16_t)0x0000 : (uint16_t)0xFFFF, 175);
}

void DisplayUI::drawStrip(const RemoteTelemetry &tm) {
  uint16_t *fb = canvas ? canvas->getFramebuffer() : nullptr;
  if (!fb || canvas->height() < LCD_HEIGHT) return;
  const UiThemePalette &th = uiTheme(tm.uiTheme);
  const uint16_t dockBg = th.isLight ? (uint16_t)0xFFFF : (uint16_t)0x0000;
  const uint16_t dockCard = th.isLight ? rgb565(248, 250, 252) : rgb565(2, 4, 7);
  const uint16_t dockTextPure = th.isLight ? (uint16_t)0x0000 : (uint16_t)0xFFFF;

  drawHLine(fb, 0, STRIP_Y, FB_W, boostBottomCol(th.accent, th), 255);
  drawHLine(fb, 0, STRIP_Y + 1, FB_W, th.borderHi, 220);
  fillRectVGrad(fb, 0, STRIP_Y + 2, FB_W, FB_H - STRIP_Y - 2, dockBg, dockBg);

  char buf[3][28];
  uint16_t rowCols[3] = {th.text, th.text, th.accent2};
  uint16_t railCols[3] = {th.accent, th.border, th.accent2};

  if (tm.devMode == DEV_ARM) {
    snprintf(buf[0], sizeof buf[0], "TCP X%+.0f Y%+.0f", tm.armTcpMm[0], tm.armTcpMm[1]);
    const char *stWord = tm.isEStop ? "E-STOP" : (tm.armGripStalled ? "STALL" : (tm.armState == 1 ? "MOVING" : "HOLDING"));
    int gripPct = (int)(tm.armJointsDeg[5] * 100.0f / 80.0f);
    snprintf(buf[1], sizeof buf[1], "Z%+.0f  %-7s", tm.armTcpMm[2], stWord);
    snprintf(buf[2], sizeof buf[2], "CLAW %2d%%  BAT %.1fV", gripPct, tm.vbat);
    rowCols[1] = tm.isEStop ? th.danger : (tm.armGripStalled ? th.warn : th.ok);
    railCols[0] = th.warn; railCols[1] = rowCols[1]; railCols[2] = th.accent;
  } else if (tm.devMode == DEV_ROVER2WD) {
    const uint8_t effDispMode = (!tm.r2wdEStop && tm.ctrlSource == CTRL_JOYSTICK && tm.deadmanEngaged)
                                    ? tm.r2wdTrigMode
                                    : tm.r2wdMode;
    const char *stStr = tm.r2wdEStop
                            ? "E-STOP"
                            : ((tm.r2wdStatusFlags & R2WD_STATUS_360_SPIN_ACTIVE) ? "360SCAN" : r2wdModeLabel(effDispMode));
    const bool tofOk = (tm.r2wdStatusFlags & R2WD_STATUS_TOF_OK) != 0;
    const char *inTag = (tm.ctrlSource == CTRL_AIR_REMOTE)
                            ? (tm.deadmanEngaged ? "AIR*" : "AIR")
                            : (tm.deadmanEngaged ? "TRIG" : "JOY");
    if (!tm.r2wdLinked) {
      snprintf(buf[0], sizeof buf[0], "2WD WAIT  CH%02u", tm.r2wdWifiCh);
      snprintf(buf[1], sizeof buf[1], "MODE: %-10s", stStr);
      snprintf(buf[2], sizeof buf[2], "PWR:%3u%%  IN:%s", tm.r2wdMaxPwmPct, inTag);
      rowCols[0] = th.warn; railCols[0] = th.warn;
      rowCols[1] = th.textSub; railCols[1] = th.border;
      rowCols[2] = th.accent; railCols[2] = th.accent;
    } else {
      snprintf(buf[0], sizeof buf[0], "%-9s  CH%02u OK", tm.r2wdEStop ? "E-STOP!" : stStr, tm.r2wdWifiCh);
      int hdg = ((int)lroundf(tm.r2wdYawCdeg / 100.0f) % 360 + 360) % 360;
      const bool sHasFrontUs = (tm.r2wdAuxMask & R2WD_AUX_SENS_US_FRONT) != 0;
      const bool sHasRear = (tm.r2wdAuxMask & R2WD_AUX_SENS_US_REAR) != 0;
      const bool sRearStop = ((tm.r2wdAuxMask & R2WD_AUX_FLAG_REAR_STOP) != 0) || ((tm.r2wdCliffMask & 0x01) != 0);
      const bool sFrontDanger = sHasFrontUs && (tm.r2wdSideLeftMm < 200 || (tm.r2wdSideLeftMm < 350 && tm.r2wdCmdThrPm > 120));
      const bool sRearDanger = sHasRear && (sRearStop || tm.r2wdRearMm < 250 || (tm.r2wdRearMm < 450 && tm.r2wdCmdThrPm < -120));
      const bool sRearWarn = sHasRear && (tm.r2wdRearMm < 600 && tm.r2wdCmdThrPm < -120);

      if (sRearDanger) {
        if (sRearStop) snprintf(buf[1], sizeof buf[1], "R-US!STOP! %3dcm", (int)(min(tm.r2wdRearMm, (uint16_t)9990) / 10));
        else snprintf(buf[1], sizeof buf[1], "R-US!%3dcm HDG%3d\x7F", (int)(tm.r2wdRearMm / 10), hdg);
        rowCols[1] = th.danger;
      } else if (sFrontDanger) {
        snprintf(buf[1], sizeof buf[1], "F-US!%3dcm HDG%3d\x7F", (int)(tm.r2wdSideLeftMm / 10), hdg);
        rowCols[1] = th.danger;
      } else if (!tofOk) {
        if (tm.r2wdTofDiag & 0x80)      snprintf(buf[1], sizeof buf[1], "TOF: LOADING FW");
        else if (tm.r2wdTofDiag & 0x40) snprintf(buf[1], sizeof buf[1], "TOF: STARTING");
        else if (tm.r2wdI2cCount == 0)  snprintf(buf[1], sizeof buf[1], "I2C ERR 19/23");
        else                            snprintf(buf[1], sizeof buf[1], "TOF OFFLINE");
        rowCols[1] = th.danger;
      } else if (sRearWarn) {
        snprintf(buf[1], sizeof buf[1], "R-US:%3dcm HDG%3d\x7F", (int)(tm.r2wdRearMm / 10), hdg);
        rowCols[1] = th.warn;
      } else if (tm.r2wdMinFrontMm >= R2WD_TOF_INVALID_MM) {
        snprintf(buf[1], sizeof buf[1], "TOF:CLR  HDG%3d\x7F", hdg);
        rowCols[1] = th.ok;
      } else {
        snprintf(buf[1], sizeof buf[1], "TOF:%3dcm HDG%3d\x7F", (int)(tm.r2wdMinFrontMm / 10), hdg);
        rowCols[1] = thermalRange565(tm.r2wdMinFrontMm, th);
      }

      float spdMs = constrain(tm.r2wdLinMms / 1000.0f, -9.99f, 9.99f);
      snprintf(buf[2], sizeof buf[2], "SPD%+5.2fm/s P:%3u%%", spdMs, tm.r2wdMaxPwmPct);
      rowCols[0] = tm.r2wdEStop ? th.danger : th.ok;
      railCols[0] = rowCols[0];
      railCols[1] = rowCols[1];
      rowCols[2] = th.text;
      railCols[2] = th.accent;
    }
  } else {
    float v = 0;
    for (int i = 0; i < 4; i++) v += abs(tm.wheelMmS[i]) / 4.0f;
    if (!tm.linked) {
      if (tm.c3Linked) {
        snprintf(buf[0], sizeof buf[0], "C3 OK / RP2040 DOWN");
        rowCols[0] = th.warn;
        railCols[0] = th.warn;
      } else {
        snprintf(buf[0], sizeof buf[0], "NO C3 LINK  BAT %.1fV", tm.vbat);
        rowCols[0] = th.danger;
        railCols[0] = th.danger;
      }
    } else {
      snprintf(buf[0], sizeof buf[0], "SPD %4.2f  BAT %.1fV", v / 1000.0f, tm.vbat);
      rowCols[0] = (tm.vbatPct < 20) ? th.danger : th.text;
      railCols[0] = th.ok;
    }
    bool isAuto = (tm.roverMode == MODE_AUTO || tm.semiAuto);
    const char *mWord = isAuto ? ((tm.autoState < AUTO_STATE_COUNT) ? AUTO_STATE_WORDS[tm.autoState] : "AUTO") : MODE_NAMES_REMOTE[tm.roverMode % MODE_COUNT];
    snprintf(buf[1], sizeof buf[1], "HDG %3d\x7F  %-8s", tm.roverHeading, mWord);
    char usStr[8], tofStr[8];
    uint16_t sideMin = (tm.mecUsMm[0] >= 15 && tm.mecUsMm[1] >= 15) ? min(tm.mecUsMm[0], tm.mecUsMm[1]) : max(tm.mecUsMm[0], tm.mecUsMm[1]);
    uint16_t sideVal = tm.linked ? ((sideMin > 0) ? sideMin : tm.ultraMm) : 0;
    if (sideVal > 0 && sideVal < 4000) snprintf(usStr, sizeof usStr, "%3dcm", sideVal / 10); else strcpy(usStr, "---");
    uint16_t fwdVal = tm.linked ? ((tm.mecTofMm[4] >= 15 && tm.mecTofMm[4] < 4000) ? tm.mecTofMm[4]
                      : ((tm.tofMm[0] > 0 && tm.tofMm[1] > 0) ? min(tm.tofMm[0], tm.tofMm[1]) : max(tm.tofMm[0], tm.tofMm[1]))) : 0;
    if (fwdVal > 0 && fwdVal < 4000) snprintf(tofStr, sizeof tofStr, "%3dcm", fwdVal / 10); else strcpy(tofStr, "---");
    snprintf(buf[2], sizeof buf[2], "8X8 %s LR %s", tofStr, usStr);
    rowCols[1] = isAuto ? th.ok : th.accent;
    rowCols[2] = th.textSub;
    railCols[1] = rowCols[1]; railCols[2] = th.accent;
  }

  for (int i = 0; i < 3; i++) {
    int y = STRIP_Y + 3 + i * 26;
    uint16_t hiInk = (rowCols[i] == th.text || rowCols[i] == th.textSub) ? dockTextPure : boostBottomCol(rowCols[i], th);
    uint16_t hiRail = boostBottomCol(railCols[i], th);
    uint16_t hiRim = lerp565(hiRail, dockTextPure, 70);
    fillRoundRectAA(fb, 3, y, 234, 24, 4, dockCard, dockBg);
    drawRoundRectAA(fb, 3, y, 234, 24, 4, hiRim, 255);
    drawRoundRectAA(fb, 4, y + 1, 232, 22, 3, hiRail, 170);
    fillRoundRectAA(fb, 6, y + 3, 6, 18, 2, hiRail, hiRail);
    drawTextAA(fb, FONT_MONO, 16, y + 5, buf[i], hiInk, ALIGN_LEFT);
  }
}

void DisplayUI::render(const RemoteTelemetry &tm) {
  uint16_t *fb = canvas ? canvas->getFramebuffer() : nullptr;
  const UiThemePalette &th = uiTheme(tm.uiTheme);
  if (fb) {
    fillRectVGrad(fb, 0, 0, FB_W, CH, th.bg, th.bgGradBot);
  } else {
    canvas->fillScreen(0x0000);
  }

  if (inMenu) drawMenu(tm);
  else if (tm.devMode == DEV_ARM) {
    switch (view) {
      case VIEW_ARM_3D:      drawArm3D(tm); break;
      case VIEW_ARM_JOINTS:  drawArmJoints(tm); break;
      case VIEW_ARM_CONTROL: drawArmControl(tm); break;
      default:               drawArm3D(tm); break;
    }
  } else if (tm.devMode == DEV_ROVER2WD) {
    switch (view) {
      case VIEW_R2WD_MAP:        draw2wdMap(tm); break;
      case VIEW_R2WD_SERVER_MAP: draw2wdServerMap(tm); break;
      case VIEW_R2WD_DRIVE:      draw2wdDrive(tm); break;
      case VIEW_R2WD_RADAR:      draw2wdRadar(tm); break;
      default:                   draw2wdMap(tm); break;
    }
  } else {
    switch (view) {
      case VIEW_ATTITUDE: drawAttitude(tm); break;
      case VIEW_MAP:      drawMap(tm); break;
      case VIEW_SENSORS:  drawSensors(tm); break;
      case VIEW_DRIVE:    drawDrive(tm); break;
      default:            drawAttitude(tm); break;
    }
  }
  drawStrip(tm);
  canvas->flush();
}

int DisplayUI::menuSelect(RemoteTelemetry &tm) {
  if (!inMenu) return ACT_NONE;
  switch (menuIndex) {
    case 0:
      tm.devMode = (tm.devMode + 1) % DEV_COUNT;
      setDeviceMode(tm.devMode);
      return ACT_DEV_TARGET;
    case 1:
      tm.armCtrlMode = (tm.armCtrlMode + 1) % 4;
      return ACT_ARM_CTRL_MODE;
    case 2:
      tm.armActiveJoint = (tm.armActiveJoint + 1) % 6;
      return ACT_ARM_SEL_JOINT;
    case 3: return ACT_ARM_PRESET;
    case 4:
      tm.armCalRefIdx = (tm.armCalRefIdx + 1) % 5;
      return ACT_ARM_CAL_ANGLE;
    case 5: {
      uint8_t aj = tm.armActiveJoint % 6;
      tm.armTrimUs[aj] = 0;
      return ACT_ARM_TRIM_US;
    }
    case 6:
      tm.armClawMode = (tm.armClawMode + 1) % 3;
      return ACT_ARM_CLAW_MODE;
    case 7:
      tm.armClawStrokeMs = (tm.armClawStrokeMs >= 1000) ? 240 : tm.armClawStrokeMs + 80;
      return ACT_ARM_CLAW_STROKE;
    case 8:
      tm.armClawJogCmd = 2;
      return ACT_ARM_CLAW_JOG;
    case 9:
      tm.roverMode = (tm.roverMode + 1) % MODE_COUNT;
      tm.semiAuto = (tm.roverMode == MODE_AUTO);
      return ACT_MODE;
    case 10:
      tm.semiAuto = !tm.semiAuto;
      tm.roverMode = tm.semiAuto ? MODE_AUTO : MODE_TANK;
      return ACT_SEMI_AUTO;
    case 11: tm.autoSpeed = (tm.autoSpeed >= 100) ? 5 : tm.autoSpeed + 5; return ACT_AUTO_SPEED;
    case 12: tm.crashProtect = !tm.crashProtect; return ACT_CRASH_PROT;
    case 13: tm.ctrlSource = (tm.ctrlSource == CTRL_JOYSTICK) ? CTRL_AIR_REMOTE : CTRL_JOYSTICK; return ACT_CTRL;
    case 14: tm.airAxis = (tm.airAxis + 1) % 6; return ACT_AIR_AXIS;
    case 15: tm.speedLimit = (tm.speedLimit >= 100) ? 10 : tm.speedLimit + 5; return ACT_SPEED;
    case 16: tm.deadzonePct = (tm.deadzonePct >= 20) ? 2 : tm.deadzonePct + 2; return ACT_DEADZONE;
    case 17: tm.expoPct = (tm.expoPct >= 90) ? 0 : tm.expoPct + 15; return ACT_EXPO;
    case 18: tm.trimFwd = (tm.trimFwd >= 10) ? -10 : tm.trimFwd + 2; return ACT_TRIM_FWD;
    case 19: tm.trimStrafe = (tm.trimStrafe >= 10) ? -10 : tm.trimStrafe + 2; return ACT_TRIM_STR;
    case 20: tm.trimYaw = (tm.trimYaw >= 10) ? -10 : tm.trimYaw + 2; return ACT_TRIM_YAW;
    case 21: tm.gyroSmoothing = (tm.gyroSmoothing >= 10) ? 1 : tm.gyroSmoothing + 1; return ACT_GYRO_SMOOTH;
    case 22: tm.brightness = (tm.brightness >= 100) ? 10 : tm.brightness + 10; setBacklight(tm.brightness); return ACT_BRIGHT;
    case 23: tm.hapticsOn = !tm.hapticsOn; return ACT_HAPTICS;
    case 24: tm.hapticStrength = (tm.hapticStrength >= 100) ? 0 : tm.hapticStrength + 10; return ACT_HAPTIC_STR;
    case 25: tm.encMode = (tm.encMode + 1) % 3; return ACT_ENC_MODE;
    case 26: tm.encRepeat = (tm.encRepeat + 1) % 4; return ACT_ENC_REPEAT;
    case 27: tm.encDtPin = (tm.encDtPin + 1) % 4; return ACT_ENC_PIN;
    case 28: tm.encSens = (tm.encSens + 1) % 3; return ACT_ENC_SENS;
    case 29: return ACT_CAL_JOY;
    case 30: return ACT_CAL_AIR;
    case 31: return ACT_CAL_LEVEL;
    case 32: return ACT_ZERO_YAW;
    case 33:
      tm.r2wdMode = r2wdModeStep(tm.r2wdMode, 1);
      tm.r2wdEStop = false;
      return ACT_R2WD_MODE;
    case 34:
      tm.r2wdMaxPwmPct = (tm.r2wdMaxPwmPct >= 95) ? 15 : min((int)tm.r2wdMaxPwmPct + 5, 95);
      return ACT_R2WD_MAX_PWM;
    case 35: return ACT_R2WD_SCAN360;
    case 36: tm.r2wdReturnHome = !tm.r2wdReturnHome; return ACT_R2WD_RET_HOME;
    case 37: tm.r2wdUseMag = !tm.r2wdUseMag; return ACT_R2WD_MAG_FUSE;
    case 38: tm.r2wdInvLeft = !tm.r2wdInvLeft; return ACT_R2WD_INV_L;
    case 39: tm.r2wdInvRight = !tm.r2wdInvRight; return ACT_R2WD_INV_R;
    case 40: tm.r2wdRearGuard = !tm.r2wdRearGuard; return ACT_R2WD_REAR_GUARD;
    case 41: return ACT_SAVE_SETTINGS;
    case 42: inMenu = false; return ACT_EXIT;
    case 43: tm.r2wdTof3dView = !tm.r2wdTof3dView; return ACT_R2WD_TOF_VIEW;
    case 44:
      tm.uiTheme = (tm.uiTheme + 1) % THEME_COUNT;
      return ACT_UI_THEME;
    case 45:
      tm.r2wdTrigMode = (tm.r2wdTrigMode == R2WD_MODE_SEMI_AUTO) ? R2WD_MODE_SCURVE : R2WD_MODE_SEMI_AUTO;
      return ACT_R2WD_TRIG_MODE;
  }
  return ACT_NONE;
}

int DisplayUI::menuAdjust(RemoteTelemetry &tm, int dir) {
  if (!inMenu) return ACT_NONE;
  switch (menuIndex) {
    case 0:
      tm.devMode = (tm.devMode + (dir > 0 ? 1 : DEV_COUNT - 1)) % DEV_COUNT;
      setDeviceMode(tm.devMode);
      return ACT_DEV_TARGET;
    case 1:
      tm.armCtrlMode = (tm.armCtrlMode + (dir > 0 ? 1 : 3)) % 4;
      return ACT_ARM_CTRL_MODE;
    case 2:
      tm.armActiveJoint = (tm.armActiveJoint + (dir > 0 ? 1 : 5)) % 6;
      return ACT_ARM_SEL_JOINT;
    case 3:
      tm.armPresetIdx = (tm.armPresetIdx + (dir > 0 ? 1 : 6)) % 7;
      return ACT_ARM_PRESET;
    case 4:
      tm.armCalRefIdx = (tm.armCalRefIdx + (dir > 0 ? 1 : 4)) % 5;
      return ACT_ARM_CAL_ANGLE;
    case 5: {
      uint8_t aj = tm.armActiveJoint % 6;
      tm.armTrimUs[aj] = constrain((int)tm.armTrimUs[aj] + dir * 10, -350, 350);
      return ACT_ARM_TRIM_US;
    }
    case 6: tm.armClawMode = (tm.armClawMode + (dir > 0 ? 1 : 2)) % 3; return ACT_ARM_CLAW_MODE;
    case 7: tm.armClawStrokeMs = constrain((int)tm.armClawStrokeMs + dir * 40, 160, 2000); return ACT_ARM_CLAW_STROKE;
    case 8: tm.armClawJogCmd = (dir > 0) ? 1 : -1; return ACT_ARM_CLAW_JOG;
    case 9:
      tm.roverMode = (tm.roverMode + (dir > 0 ? 1 : MODE_COUNT - 1)) % MODE_COUNT;
      tm.semiAuto = (tm.roverMode == MODE_AUTO);
      return ACT_MODE;
    case 10: tm.semiAuto = (dir > 0); tm.roverMode = tm.semiAuto ? MODE_AUTO : MODE_TANK; return ACT_SEMI_AUTO;
    case 11: tm.autoSpeed = constrain((int)tm.autoSpeed + dir * 5, 5, 100); return ACT_AUTO_SPEED;
    case 12: tm.crashProtect = (dir > 0); return ACT_CRASH_PROT;
    case 13: tm.ctrlSource = (tm.ctrlSource == CTRL_JOYSTICK) ? CTRL_AIR_REMOTE : CTRL_JOYSTICK; return ACT_CTRL;
    case 14: tm.airAxis = (tm.airAxis + (dir > 0 ? 1 : 5)) % 6; return ACT_AIR_AXIS;
    case 15: tm.speedLimit = constrain((int)tm.speedLimit + dir * 5, 10, 100); return ACT_SPEED;
    case 16: tm.deadzonePct = constrain((int)tm.deadzonePct + dir * 2, 2, 20); return ACT_DEADZONE;
    case 17: tm.expoPct = constrain((int)tm.expoPct + dir * 15, 0, 90); return ACT_EXPO;
    case 18: tm.trimFwd = constrain((int)tm.trimFwd + dir * 2, -10, 10); return ACT_TRIM_FWD;
    case 19: tm.trimStrafe = constrain((int)tm.trimStrafe + dir * 2, -10, 10); return ACT_TRIM_STR;
    case 20: tm.trimYaw = constrain((int)tm.trimYaw + dir * 2, -10, 10); return ACT_TRIM_YAW;
    case 21: tm.gyroSmoothing = constrain((int)tm.gyroSmoothing + dir, 1, 10); return ACT_GYRO_SMOOTH;
    case 22:
      tm.brightness = constrain((int)tm.brightness + dir * 10, 10, 100);
      setBacklight(tm.brightness);
      return ACT_BRIGHT;
    case 23: tm.hapticsOn = (dir > 0); return ACT_HAPTICS;
    case 24: tm.hapticStrength = constrain((int)tm.hapticStrength + dir * 10, 0, 100); return ACT_HAPTIC_STR;
    case 25: tm.encMode = (tm.encMode + (dir > 0 ? 1 : 2)) % 3; return ACT_ENC_MODE;
    case 26: tm.encRepeat = (tm.encRepeat + (dir > 0 ? 1 : 3)) % 4; return ACT_ENC_REPEAT;
    case 27: tm.encDtPin = (tm.encDtPin + (dir > 0 ? 1 : 3)) % 4; return ACT_ENC_PIN;
    case 28: tm.encSens = (tm.encSens + (dir > 0 ? 1 : 2)) % 3; return ACT_ENC_SENS;
    case 33:
      tm.r2wdMode = r2wdModeStep(tm.r2wdMode, dir);
      tm.r2wdEStop = false;
      return ACT_R2WD_MODE;
    case 34: tm.r2wdMaxPwmPct = constrain((int)tm.r2wdMaxPwmPct + dir * 5, 15, 95); return ACT_R2WD_MAX_PWM;
    case 35: return ACT_R2WD_SCAN360;
    case 36: tm.r2wdReturnHome = (dir > 0); return ACT_R2WD_RET_HOME;
    case 37: tm.r2wdUseMag = (dir > 0); return ACT_R2WD_MAG_FUSE;
    case 38: tm.r2wdInvLeft = (dir > 0); return ACT_R2WD_INV_L;
    case 39: tm.r2wdInvRight = (dir > 0); return ACT_R2WD_INV_R;
    case 40: tm.r2wdRearGuard = (dir > 0); return ACT_R2WD_REAR_GUARD;
    case 43: tm.r2wdTof3dView = (dir > 0); return ACT_R2WD_TOF_VIEW;
    case 44:
      tm.uiTheme = (tm.uiTheme + (dir > 0 ? 1 : THEME_COUNT - 1)) % THEME_COUNT;
      return ACT_UI_THEME;
    case 45:
      tm.r2wdTrigMode = (tm.r2wdTrigMode == R2WD_MODE_SEMI_AUTO) ? R2WD_MODE_SCURVE : R2WD_MODE_SEMI_AUTO;
      return ACT_R2WD_TRIG_MODE;
    default: break;
  }
  return ACT_NONE;
}
