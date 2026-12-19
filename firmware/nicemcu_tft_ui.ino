/* NiceMCU-32S DEV2.0 / XH32S - TFT + capacitive touch UI
 * ST7789 240x320 + CST816D, using firmware/BoardConfig.h.
 * This demo is read-only: it renders board/touch status and does not control Android.
 * Dependency: Arduino_GFX Library for Arduino (PlatformIO lib_deps).
 */
#include <Arduino.h>
#include <Wire.h>
#include <Arduino_GFX_Library.h>
#include "BoardConfig.h"

Arduino_DataBus *bus = new Arduino_ESP32SPI(
    board::TFT_DC, board::TFT_CS, board::TFT_SCLK,
    board::TFT_MOSI, GFX_NOT_DEFINED);
Arduino_GFX *gfx = new Arduino_ST7789(
    bus, GFX_NOT_DEFINED, 0 /* portrait */, true /* IPS */);

struct TouchPoint { bool pressed; uint16_t x; uint16_t y; };
static TouchPoint lastTouch{false, 0, 0};
static uint32_t lastDraw = 0;

bool readTouch(TouchPoint &point) {
  uint8_t data[5] = {0};
  Wire.beginTransmission(board::TOUCH_ADDRESS);
  Wire.write(0x02); // finger count, event/x high, x low, y high, y low
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(board::TOUCH_ADDRESS, (uint8_t)5) != 5) {
    point.pressed = false;
    return false;
  }
  for (uint8_t i = 0; i < 5; ++i) data[i] = Wire.read();
  const uint8_t fingers = data[0] & 0x0F;
  point.pressed = fingers != 0;
  point.x = ((uint16_t)(data[1] & 0x0F) << 8) | data[2];
  point.y = ((uint16_t)(data[3] & 0x0F) << 8) | data[4];
  if (point.x >= board::TFT_WIDTH) point.x = board::TFT_WIDTH - 1;
  if (point.y >= board::TFT_HEIGHT) point.y = board::TFT_HEIGHT - 1;
  return true;
}

void drawUi(const TouchPoint &touch, bool touchBusOk) {
  gfx->fillScreen(BLACK);
  gfx->setTextColor(WHITE);
  gfx->setTextSize(2);
  gfx->setCursor(12, 12);
  gfx->println("NiceMCU 32S");
  gfx->setTextSize(1);
  gfx->setCursor(12, 38);
  gfx->println("DEV2.0 / XH32S  |  TFT + TOUCH");
  gfx->drawFastHLine(8, 56, 224, CYAN);

  gfx->setCursor(12, 76);
  gfx->setTextColor(GREEN);
  gfx->print("ST7789: "); gfx->println("READY");
  gfx->setCursor(12, 94);
  gfx->setTextColor(touchBusOk ? GREEN : RED);
  gfx->print("CST816D: "); gfx->println(touchBusOk ? "READY" : "ERROR");

  gfx->setTextColor(WHITE);
  gfx->setCursor(12, 124);
  gfx->print("Touch: "); gfx->println(touch.pressed ? "DOWN" : "UP");
  gfx->setCursor(12, 142);
  gfx->print("X: "); gfx->print(touch.x); gfx->print("  Y: "); gfx->println(touch.y);
  gfx->setCursor(12, 166);
  gfx->print("I2C: 0x15  SDA:"); gfx->print(board::TOUCH_SDA);
  gfx->setCursor(12, 182);
  gfx->print("SCL:"); gfx->print(board::TOUCH_SCL); gfx->print(" INT:"); gfx->println(board::TOUCH_INT);

  gfx->drawRoundRect(12, 218, 216, 48, 6, BLUE);
  gfx->setCursor(27, 237);
  gfx->setTextColor(WHITE);
  gfx->println("Read-only diagnostic UI");
  gfx->setTextSize(1);
  gfx->setCursor(12, 294);
  gfx->setTextColor(LIGHTGREY);
  gfx->println("No Android commands are sent");
}

void setup() {
  Serial.begin(115200);
  pinMode(board::STARTUP_PULSE_PIN, OUTPUT);
  digitalWrite(board::STARTUP_PULSE_PIN, LOW);
  delay(20);
  digitalWrite(board::STARTUP_PULSE_PIN, HIGH);

  Wire.begin(board::TOUCH_SDA, board::TOUCH_SCL, 400000);
  pinMode(board::TOUCH_INT, INPUT);
  pinMode(board::BACKLIGHT_PIN, OUTPUT);
  ledcAttach(board::BACKLIGHT_PIN, board::BACKLIGHT_PWM_HZ, 8);
  ledcWrite(board::BACKLIGHT_PIN, 255);

  gfx->begin();
  gfx->setRotation(0);
  TouchPoint point{};
  const bool touchOk = readTouch(point);
  drawUi(point, touchOk);
}

void loop() {
  if (millis() - lastDraw < 50) return;
  lastDraw = millis();
  TouchPoint point{};
  const bool touchOk = readTouch(point);
  if (point.pressed != lastTouch.pressed || point.x != lastTouch.x || point.y != lastTouch.y) {
    lastTouch = point;
    drawUi(point, touchOk);
    Serial.printf("touch=%s x=%u y=%u bus=%s\n", point.pressed ? "down" : "up", point.x, point.y, touchOk ? "ok" : "error");
  }
}
