
#include <Arduino.h>
#include <Wire.h>

#include "LGFX_HomeNexus.hpp"
#include "HomeNexusUI.hpp"

// These are copied from the working ESP-IDF project. The current sketch uses
// LovyanGFX for display output. Touch is kept as a small Arduino I2C reader
// so the UI can switch tabs and toggle controls without pulling in Slint.
static constexpr int TOUCH_SDA_GPIO = 7;
static constexpr int TOUCH_SCL_GPIO = 8;
static constexpr int TOUCH_RST_GPIO = 22;
static constexpr int TOUCH_INT_GPIO = 21;
static constexpr uint8_t GSL3680_ADDR = 0x40;

LGFX_HomeNexus lcd;
HomeNexusUI ui(lcd);

static bool readTouchPoint(int16_t &x, int16_t &y)
{
    // Many GSL3680 firmwares expose the first point at registers 0x80..0x87.
    // If your panel needs firmware upload, port touch/esp_lcd_gsl3680.c into
    // this sketch and replace this compact reader with that driver.
    Wire.beginTransmission(GSL3680_ADDR);
    Wire.write(0x80);
    if (Wire.endTransmission(false) != 0) {
        return false;
    }

    const uint8_t wanted = 8;
    if (Wire.requestFrom(GSL3680_ADDR, wanted) != wanted) {
        return false;
    }

    uint8_t b[wanted];
    for (uint8_t i = 0; i < wanted; ++i) {
        b[i] = Wire.read();
    }

    uint8_t fingers = b[0] & 0x0F;
    if (fingers == 0) {
        return false;
    }

    x = ((b[5] & 0x0F) << 8) | b[4];
    y = ((b[7] & 0x0F) << 8) | b[6];

    if (x < 0 || x >= LCD_H_RES || y < 0 || y >= LCD_V_RES) {
        return false;
    }
    return true;
}

void setup()
{
    Serial.begin(115200);
    delay(250);
    Serial.println("Home Nexus Arduino LovyanGFX port");

    pinMode(LCD_BACKLIGHT_GPIO, OUTPUT);
    digitalWrite(LCD_BACKLIGHT_GPIO, HIGH);

    pinMode(TOUCH_RST_GPIO, OUTPUT);
    digitalWrite(TOUCH_RST_GPIO, LOW);
    delay(20);
    digitalWrite(TOUCH_RST_GPIO, HIGH);
    delay(120);

    Wire.begin(TOUCH_SDA_GPIO, TOUCH_SCL_GPIO, 400000);
    pinMode(TOUCH_INT_GPIO, INPUT);

    lcd.init();
    lcd.setRotation(0);
    lcd.fillScreen(TFT_BLACK);
    ui.begin();
}

void loop()
{
    static uint32_t lastTouchMs = 0;
    int16_t x = 0;
    int16_t y = 0;

    if (millis() - lastTouchMs > 180 && readTouchPoint(x, y)) {
        lastTouchMs = millis();
        Serial.printf("touch %d,%d\n", x, y);
        ui.handleTouch(x, y);
    }

    delay(10);
}
