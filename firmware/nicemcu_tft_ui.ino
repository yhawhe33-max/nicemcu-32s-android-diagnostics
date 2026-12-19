/* NiceMCU-32S DEV2.0 / XH32S - TFT + touch UI with first-boot calibration
 * ST7789 240x320 + CST816D, using firmware/BoardConfig.h.
 * Dependency: Arduino_GFX Library for Arduino (PlatformIO lib_deps).
 */
#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <Arduino_GFX_Library.h>
#include "BoardConfig.h"

Arduino_DataBus *bus = new Arduino_ESP32SPI(
    board::TFT_DC, board::TFT_CS, board::TFT_SCLK,
    board::TFT_MOSI, GFX_NOT_DEFINED);
Arduino_GFX *gfx = new Arduino_ST7789(
    bus, GFX_NOT_DEFINED, 0 /* portrait */, true /* IPS */);
Preferences prefs;

struct RawTouch { bool pressed; uint16_t x; uint16_t y; };
struct TouchPoint { bool pressed; uint16_t x; uint16_t y; };
struct Calibration { int xmin; int xmax; int ymin; int ymax; bool valid; };
static Calibration cal{0, 4095, 0, 4095, false};
static TouchPoint lastTouch{false, 0, 0};
static uint32_t lastDraw = 0;

bool readRawTouch(RawTouch &point) {
  uint8_t data[5] = {0};
  Wire.beginTransmission(board::TOUCH_ADDRESS);
  Wire.write(0x02); // fingers, event/X high, X low, Y high, Y low
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(board::TOUCH_ADDRESS, (uint8_t)5) != 5) {
    point.pressed = false;
    return false;
  }
  for (uint8_t i = 0; i < 5; ++i) data[i] = Wire.read();
  point.pressed = (data[0] & 0x0F) != 0;
  point.x = ((uint16_t)(data[1] & 0x0F) << 8) | data[2];
  point.y = ((uint16_t)(data[3] & 0x0F) << 8) | data[4];
  return true;
}

uint16_t remap(uint16_t value, int low, int high, int outMax) {
  if (high <= low) return 0;
  long mapped = ((long)value - low) * outMax / (high - low);
  if (mapped < 0) mapped = 0;
  if (mapped > outMax) mapped = outMax;
  return (uint16_t)mapped;
}

bool readTouch(TouchPoint &point) {
  RawTouch raw{};
  const bool ok = readRawTouch(raw);
  point.pressed = raw.pressed;
  point.x = remap(raw.x, cal.xmin, cal.xmax, board::TFT_WIDTH - 1);
  point.y = remap(raw.y, cal.ymin, cal.ymax, board::TFT_HEIGHT - 1);
  return ok;
}

void drawTarget(uint16_t x, uint16_t y, bool active) {
  gfx->fillScreen(BLACK);
  gfx->setTextColor(WHITE);
  gfx->setTextSize(2);
  gfx->setCursor(18, 24);
  gfx->println("Touch calibration");
  gfx->setTextSize(1);
  gfx->setCursor(18, 52);
  gfx->println("Touch each target, then release");
  gfx->drawCircle(x, y, 12, active ? GREEN : RED);
  gfx->drawFastHLine(x - 18, y, 36, active ? GREEN : RED);
  gfx->drawFastVLine(x, y - 18, 36, active ? GREEN : RED);
}

bool waitForCalibrationPoint(uint16_t targetX, uint16_t targetY, uint16_t &rawX, uint16_t &rawY) {
  drawTarget(targetX, targetY, false);
  const uint32_t deadline = millis() + 15000;
  RawTouch raw{};
  while (millis() < deadline) {
    if (!readRawTouch(raw)) { delay(20); continue; }
    if (raw.pressed) {
      uint32_t sx = 0, sy = 0; uint8_t samples = 0;
      while (samples < 5 && millis() < deadline) {
        if (readRawTouch(raw) && raw.pressed) { sx += raw.x; sy += raw.y; ++samples; }
        delay(12);
      }
      if (samples == 0) return false;
      rawX = (uint16_t)(sx / samples);
      rawY = (uint16_t)(sy / samples);
      drawTarget(targetX, targetY, true);
      while (readRawTouch(raw) && raw.pressed) delay(20);
      delay(150);
      return true;
    }
    delay(20);
  }
  return false;
}

bool loadCalibration() {
  prefs.begin("touchcal", true);
  cal.xmin = prefs.getInt("xmin", 0);
  cal.xmax = prefs.getInt("xmax", 0);
  cal.ymin = prefs.getInt("ymin", 0);
  cal.ymax = prefs.getInt("ymax", 0);
  cal.valid = prefs.getBool("valid", false) && cal.xmax > cal.xmin && cal.ymax > cal.ymin;
  prefs.end();
  return cal.valid;
}

bool runCalibration() {
  const uint16_t tx[4] = {20, board::TFT_WIDTH - 21, board::TFT_WIDTH - 21, 20};
  const uint16_t ty[4] = {20, 20, board::TFT_HEIGHT - 21, board::TFT_HEIGHT - 21};
  uint16_t rx[4] = {0}, ry[4] = {0};
  for (uint8_t i = 0; i < 4; ++i) {
    if (!waitForCalibrationPoint(tx[i], ty[i], rx[i], ry[i])) return false;
  }
  cal.xmin = min(rx[0], rx[3]); cal.xmax = max(rx[1], rx[2]);
  cal.ymin = min(ry[0], ry[1]); cal.ymax = max(ry[2], ry[3]);
  cal.valid = cal.xmax > cal.xmin && cal.ymax > cal.ymin;
  if (!cal.valid) return false;
  prefs.begin("touchcal", false);
  prefs.putInt("xmin", cal.xmin); prefs.putInt("xmax", cal.xmax);
  prefs.putInt("ymin", cal.ymin); prefs.putInt("ymax", cal.ymax);
  prefs.putBool("valid", true);
  prefs.end();
  return true;
}

void drawUi(const TouchPoint &touch, bool touchBusOk) {
  gfx->fillScreen(BLACK);
  gfx->setTextColor(WHITE); gfx->setTextSize(2); gfx->setCursor(12, 12); gfx->println("NiceMCU 32S");
  gfx->setTextSize(1); gfx->setCursor(12, 38); gfx->println("DEV2.0 / XH32S  |  TFT + TOUCH");
  gfx->drawFastHLine(8, 56, 224, CYAN);
  gfx->setCursor(12, 76); gfx->setTextColor(GREEN); gfx->print("ST7789: "); gfx->println("READY");
  gfx->setCursor(12, 94); gfx->setTextColor(touchBusOk ? GREEN : RED); gfx->print("CST816D: "); gfx->println(touchBusOk ? "READY" : "ERROR");
  gfx->setTextColor(WHITE); gfx->setCursor(12, 124); gfx->print("Touch: "); gfx->println(touch.pressed ? "DOWN" : "UP");
  gfx->setCursor(12, 142); gfx->print("X: "); gfx->print(touch.x); gfx->print("  Y: "); gfx->println(touch.y);
  gfx->setCursor(12, 166); gfx->print("I2C: 0x15  SDA:"); gfx->print(board::TOUCH_SDA);
  gfx->setCursor(12, 182); gfx->print("SCL:"); gfx->print(board::TOUCH_SCL); gfx->print(" INT:"); gfx->println(board::TOUCH_INT);
  gfx->setCursor(12, 198); gfx->print("CAL: "); gfx->println(cal.valid ? "SAVED" : "DEFAULT/ERROR");
  gfx->drawRoundRect(12, 218, 216, 48, 6, BLUE); gfx->setCursor(27, 237); gfx->setTextColor(WHITE); gfx->println("Read-only diagnostic UI");
  gfx->setTextSize(1); gfx->setCursor(12, 294); gfx->setTextColor(LIGHTGREY); gfx->println("No Android commands are sent");
}

void setup() {
  Serial.begin(115200);
  pinMode(board::BOOT_PIN, INPUT_PULLUP);
  pinMode(board::STARTUP_PULSE_PIN, OUTPUT); digitalWrite(board::STARTUP_PULSE_PIN, LOW); delay(20); digitalWrite(board::STARTUP_PULSE_PIN, HIGH);
  Wire.begin(board::TOUCH_SDA, board::TOUCH_SCL, 400000); pinMode(board::TOUCH_INT, INPUT);
  ledcAttach(board::BACKLIGHT_PIN, board::BACKLIGHT_PWM_HZ, 8); ledcWrite(board::BACKLIGHT_PIN, 255);
  gfx->begin(); gfx->setRotation(0);
  const bool forceCalibration = digitalRead(board::BOOT_PIN) == LOW;
  if (forceCalibration || !loadCalibration()) {
    if (!runCalibration()) Serial.println("CALIBRATION_FAILED: using raw/default bounds");
  }
  TouchPoint point{}; const bool touchOk = readTouch(point); drawUi(point, touchOk);
  Serial.printf("CALIBRATION xmin=%d xmax=%d ymin=%d ymax=%d\n", cal.xmin, cal.xmax, cal.ymin, cal.ymax);
}

void loop() {
  if (millis() - lastDraw < 50) return;
  lastDraw = millis(); TouchPoint point{}; const bool touchOk = readTouch(point);
  if (point.pressed != lastTouch.pressed || point.x != lastTouch.x || point.y != lastTouch.y) {
    lastTouch = point; drawUi(point, touchOk);
    Serial.printf("touch=%s x=%u y=%u bus=%s\n", point.pressed ? "down" : "up", point.x, point.y, touchOk ? "ok" : "error");
  }
}
