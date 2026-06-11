# Home Nexus Arduino LovyanGFX Port

This folder is a separate Arduino IDE sketch port of the Slint ESP-IDF project.
The original project is untouched.

## Goal

- ESP32-P4
- 800 x 1280 JD9365 MIPI-DSI panel
- GSL3680 I2C touch
- LovyanGFX-rendered Home Nexus UI

## Files

- `arduino_lovyan_home_nexus.ino` - Arduino entry point and app loop.
- `LGFX_HomeNexus.hpp` - LovyanGFX display configuration for the ESP32-P4 MIPI panel.
- `HomeNexusUI.hpp` - Hand-drawn replacement for the Slint UI.
- `lcd/*` - copied JD9365 panel driver from the ESP-IDF project.
- `touch/*` - copied GSL3680 touch driver from the ESP-IDF project.

## Arduino IDE setup

Install:

- ESP32 board package 3.x or newer with ESP32-P4 support.
- LovyanGFX 1.2.21 or newer.

Select an ESP32-P4 board profile, enable PSRAM if your board menu exposes it, and compile this sketch.

## Notes

The Slint `.slint` files cannot be reused directly by LovyanGFX. This port redraws the same kind of dashboard manually with LovyanGFX primitives.

ESP32-P4 MIPI-DSI support in Arduino/LovyanGFX is newer than the ESP-IDF path. If the LovyanGFX MIPI class names or config fields differ in your installed version, adjust `LGFX_HomeNexus.hpp`; the panel constants are carried over from the working ESP-IDF setup.
