# ESP32 Slint

ESP32-P4 smart home dashboard using [Slint](https://slint.dev/) on ESP-IDF, with an optional Arduino/LovyanGFX port.

## Features

- 800×1280 JD9365 MIPI-DSI display
- GSL3680 capacitive touch
- Slint UI (`ui/home.slint`) rendered on-device
- Device toggles, tab navigation, and system arm/disarm controls

## ESP-IDF build

Requires ESP-IDF with ESP32-P4 support.

```bash
idf.py set-target esp32p4
idf.py build flash monitor
```

## Arduino port

See [`arduino_lovyan_home_nexus/README.md`](arduino_lovyan_home_nexus/README.md) for the LovyanGFX-based Arduino sketch.

## Project layout

- `main/` — ESP-IDF application, display/touch drivers, Slint integration
- `ui/` — Slint UI definitions
- `components/slint_ui/` — Slint component build glue
- `arduino_lovyan_home_nexus/` — standalone Arduino IDE sketch
