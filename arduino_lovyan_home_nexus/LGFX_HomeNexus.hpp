#pragma once

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

// LovyanGFX's ESP32-P4 MIPI support is version-sensitive. This config follows
// the current custom-device pattern and keeps the original project timings in
// one place so compile errors are easy to localize if your library differs.
#if __has_include(<lgfx/v1/platforms/esp32p4/Bus_MIPI.hpp>)
#include <lgfx/v1/platforms/esp32p4/Bus_MIPI.hpp>
#endif

#if __has_include(<lgfx/v1/platforms/esp32p4/Panel_MIPI.hpp>)
#include <lgfx/v1/platforms/esp32p4/Panel_MIPI.hpp>
#endif

static constexpr int LCD_H_RES = 800;
static constexpr int LCD_V_RES = 1280;
static constexpr int LCD_BACKLIGHT_GPIO = 23;
static constexpr int LCD_RST_GPIO = 27;

class LGFX_HomeNexus : public lgfx::LGFX_Device {
#if defined (LGFX_USE_V1) && __has_include(<lgfx/v1/platforms/esp32p4/Bus_MIPI.hpp>) && __has_include(<lgfx/v1/platforms/esp32p4/Panel_MIPI.hpp>)
    lgfx::Bus_MIPI _bus;
    lgfx::Panel_MIPI _panel;

public:
    LGFX_HomeNexus()
    {
        {
            auto cfg = _bus.config();
            cfg.bus_id = 0;
            cfg.num_data_lanes = 2;
            cfg.lane_bit_rate_mbps = 1500;
            _bus.config(cfg);
            _panel.setBus(&_bus);
        }

        {
            auto cfg = _panel.config();
            cfg.panel_width = LCD_H_RES;
            cfg.panel_height = LCD_V_RES;
            cfg.memory_width = LCD_H_RES;
            cfg.memory_height = LCD_V_RES;
            cfg.offset_x = 0;
            cfg.offset_y = 0;
            cfg.offset_rotation = 0;
            cfg.dummy_read_pixel = 8;
            cfg.dummy_read_bits = 1;
            cfg.readable = false;
            cfg.invert = false;
            cfg.rgb_order = false;
            cfg.dlen_16bit = true;
            cfg.bus_shared = false;

            // Timing copied from main/board_init.cpp.
            cfg.freq_write = 60000000;
            cfg.hsync_pulse_width = 20;
            cfg.hsync_back_porch = 20;
            cfg.hsync_front_porch = 40;
            cfg.vsync_pulse_width = 4;
            cfg.vsync_back_porch = 8;
            cfg.vsync_front_porch = 20;

            cfg.pin_rst = LCD_RST_GPIO;
            cfg.pin_busy = -1;
            _panel.config(cfg);
        }

        setPanel(&_panel);
    }
#else
public:
    LGFX_HomeNexus()
    {
        static_assert(false, "This LovyanGFX install does not expose ESP32-P4 Bus_MIPI/Panel_MIPI headers. Install/update LovyanGFX, or adjust LGFX_HomeNexus.hpp for your board package.");
    }
#endif
};
