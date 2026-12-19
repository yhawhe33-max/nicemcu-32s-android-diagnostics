#pragma once
namespace board {
constexpr int TFT_WIDTH=240, TFT_HEIGHT=320;
constexpr int TFT_MOSI=13, TFT_SCLK=14, TFT_CS=15, TFT_DC=12;
constexpr int TOUCH_SDA=33, TOUCH_SCL=32, TOUCH_INT=36;
constexpr unsigned char TOUCH_ADDRESS=0x15;
constexpr int BACKLIGHT_PIN=25, BOOT_PIN=0, BOARD_ADC_PIN=34;
constexpr int STARTUP_PULSE_PIN=2;
constexpr unsigned long TFT_SPI_HZ=24000000, BACKLIGHT_PWM_HZ=400;
}
