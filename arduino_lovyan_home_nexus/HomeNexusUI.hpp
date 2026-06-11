#pragma once

#include "LGFX_HomeNexus.hpp"

enum class Screen : uint8_t {
    Home,
    Energy,
    Devices,
    Profile,
};

struct Rect {
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;

    bool contains(int16_t px, int16_t py) const
    {
        return px >= x && px < x + w && py >= y && py < y + h;
    }
};

class HomeNexusUI {
public:
    explicit HomeNexusUI(LGFX_HomeNexus &display) : _lcd(display) {}

    void begin()
    {
        _lcd.setColorDepth(16);
        _lcd.setTextDatum(textdatum_t::top_left);
        draw();
    }

    void draw()
    {
        _lcd.startWrite();
        _lcd.fillScreen(C_BG);
        drawGlow();
        drawStatusBar();
        switch (_screen) {
        case Screen::Home: drawHome(); break;
        case Screen::Energy: drawEnergy(); break;
        case Screen::Devices: drawDevices(); break;
        case Screen::Profile: drawProfile(); break;
        }
        drawBottomNav();
        _lcd.endWrite();
    }

    void handleTouch(int16_t x, int16_t y)
    {
        if (y >= 1200) {
            const int tab = x / 200;
            if (tab >= 0 && tab <= 3) {
                _screen = static_cast<Screen>(tab);
                draw();
            }
            return;
        }

        if (_screen == Screen::Home) {
            for (uint8_t i = 0; i < 8; ++i) {
                if (_homeButtons[i].contains(x, y)) {
                    _homeOn[i] = !_homeOn[i];
                    draw();
                    return;
                }
            }
        }

        if (_screen == Screen::Devices) {
            for (uint8_t i = 0; i < 9; ++i) {
                if (_deviceRows[i].contains(x, y)) {
                    _deviceOn[i] = !_deviceOn[i];
                    draw();
                    return;
                }
            }
        }
    }

private:
    LGFX_HomeNexus &_lcd;
    Screen _screen = Screen::Home;

    Rect _homeButtons[8] {};
    Rect _deviceRows[9] {};
    bool _homeOn[8] = { true, false, true, false, true, false, true, false };
    bool _deviceOn[9] = { true, true, false, false, false, true, true, true, true };

    static constexpr uint16_t C_BG = 0x080B;
    static constexpr uint16_t C_PANEL = 0x118F;
    static constexpr uint16_t C_PANEL2 = 0x09CC;
    static constexpr uint16_t C_CYAN = 0x06DF;
    static constexpr uint16_t C_GREEN = 0x05F3;
    static constexpr uint16_t C_TEXT = 0xDFFF;
    static constexpr uint16_t C_MUTED = 0x7BEF;
    static constexpr uint16_t C_LINE = 0x2A96;

    void text(const char *s, int x, int y, int size, uint16_t color)
    {
        _lcd.setTextColor(color, C_BG);
        _lcd.setTextSize(size);
        _lcd.drawString(s, x, y);
    }

    void card(int x, int y, int w, int h, uint16_t fill = C_PANEL, uint16_t line = C_LINE)
    {
        _lcd.fillRoundRect(x, y, w, h, 8, fill);
        _lcd.drawRoundRect(x, y, w, h, 8, line);
    }

    void drawGlow()
    {
        for (int r = 180; r > 0; r -= 18) {
            _lcd.drawCircle(70, 90, r, _lcd.color565(0, 24 + r / 8, 50 + r / 5));
        }
    }

    void drawStatusBar()
    {
        text("Good Evening", 24, 18, 2, C_TEXT);
        text("12:00", 620, 18, 2, C_CYAN);
        text("WiFi", 700, 18, 2, C_GREEN);
    }

    void drawHome()
    {
        card(24, 74, 752, 180, _lcd.color565(4, 18, 43), _lcd.color565(0, 96, 160));
        text("28 C", 54, 112, 5, C_TEXT);
        text("PARTLY CLOUDY - CEBU", 58, 190, 2, C_MUTED);
        text("Humidity 75%", 520, 128, 2, C_MUTED);
        text("Indoor 24 C", 520, 164, 2, C_MUTED);

        text("ROOMS", 24, 284, 2, C_MUTED);
        const char *rooms[] = { "Living Room", "Bedroom", "Kitchen", "Bathroom" };
        for (int i = 0; i < 4; ++i) {
            int x = 24 + (i % 2) * 386;
            int y = 324 + (i / 2) * 150;
            _homeButtons[i] = { (int16_t)x, (int16_t)y, 366, 126 };
            drawTile(x, y, 366, 126, rooms[i], i == 3 ? "1 DEVICE" : "3 DEVICES", _homeOn[i]);
        }

        text("QUICK CONTROLS", 24, 636, 2, C_MUTED);
        const char *controls[] = { "LIGHTS", "A/C", "DOOR", "CAMS" };
        for (int i = 0; i < 4; ++i) {
            int x = 24 + i * 190;
            _homeButtons[4 + i] = { (int16_t)x, 676, 172, 130 };
            drawTile(x, 676, 172, 130, controls[i], _homeOn[4 + i] ? "ON" : "OFF", _homeOn[4 + i]);
        }

        text("ENERGY TODAY", 24, 840, 2, C_MUTED);
        card(24, 880, 752, 170, _lcd.color565(3, 24, 18), _lcd.color565(0, 100, 70));
        text("CONSUMPTION", 52, 908, 2, C_GREEN);
        text("4.2 kWh", 640, 908, 2, C_TEXT);
        const uint8_t bars[] = { 55, 70, 40, 85, 60, 75, 35, 80, 90, 50, 65, 45 };
        for (int i = 0; i < 12; ++i) {
            int h = bars[i];
            int x = 70 + i * 54;
            _lcd.fillRoundRect(x, 1020 - h, 30, h, 4, C_CYAN);
        }
    }

    void drawTile(int x, int y, int w, int h, const char *title, const char *sub, bool on)
    {
        card(x, y, w, h, on ? C_PANEL2 : C_PANEL, on ? C_CYAN : C_LINE);
        text(title, x + 20, y + 24, 2, C_TEXT);
        text(sub, x + 20, y + 72, 2, on ? C_CYAN : C_MUTED);
        _lcd.fillRoundRect(x + w - 74, y + 22, 50, 28, 14, on ? C_CYAN : _lcd.color565(35, 35, 42));
        _lcd.fillCircle(x + w - (on ? 38 : 62), y + 36, 10, C_TEXT);
    }

    void drawEnergy()
    {
        text("ENERGY", 24, 92, 4, C_TEXT);
        card(24, 160, 752, 260, _lcd.color565(3, 24, 18), _lcd.color565(0, 110, 80));
        text("TODAY", 54, 198, 2, C_MUTED);
        text("4.2 kWh", 54, 246, 5, C_GREEN);
        text("Solar offset 31%", 54, 340, 2, C_TEXT);
        card(24, 456, 752, 250);
        text("PEAK LOAD", 54, 496, 2, C_MUTED);
        text("1.8 kW at 17:00", 54, 548, 3, C_TEXT);
    }

    void drawDevices()
    {
        text("DEVICES", 24, 92, 4, C_TEXT);
        const char *names[] = {
            "Ceiling Light", "Smart TV", "Speaker", "Bedside Lamp", "Air Conditioner",
            "Coffee Maker", "Under Cabinet", "Front Door Lock", "Front Camera"
        };
        for (int i = 0; i < 9; ++i) {
            int y = 160 + i * 92;
            _deviceRows[i] = { 24, (int16_t)y, 752, 76 };
            drawDeviceRow(y, names[i], _deviceOn[i]);
        }
    }

    void drawDeviceRow(int y, const char *name, bool on)
    {
        card(24, y, 752, 76, on ? C_PANEL2 : C_PANEL, on ? C_CYAN : C_LINE);
        text(name, 54, y + 18, 2, C_TEXT);
        text(on ? "ONLINE" : "IDLE", 54, y + 46, 1, on ? C_CYAN : C_MUTED);
        _lcd.fillRoundRect(704, y + 24, 48, 28, 14, on ? C_CYAN : _lcd.color565(35, 35, 42));
        _lcd.fillCircle(on ? 738 : 718, y + 38, 10, C_TEXT);
    }

    void drawProfile()
    {
        text("PROFILE", 24, 92, 4, C_TEXT);
        card(24, 160, 752, 180);
        text("Home Nexus", 54, 200, 4, C_TEXT);
        text("System armed: no", 54, 282, 2, C_MUTED);
        card(24, 376, 752, 220);
        text("Network", 54, 416, 3, C_TEXT);
        text("WiFi connected", 54, 480, 2, C_GREEN);
    }

    void drawBottomNav()
    {
        _lcd.fillRect(0, 1200, 800, 80, _lcd.color565(6, 8, 16));
        _lcd.drawLine(0, 1200, 800, 1200, C_LINE);
        const char *tabs[] = { "HOME", "ENERGY", "DEVICES", "PROFILE" };
        for (int i = 0; i < 4; ++i) {
            bool active = static_cast<int>(_screen) == i;
            int x = i * 200;
            if (active) {
                _lcd.fillRoundRect(x + 14, 1210, 172, 58, 8, _lcd.color565(0, 24, 34));
                _lcd.drawRoundRect(x + 14, 1210, 172, 58, 8, C_LINE);
            }
            _lcd.setTextDatum(textdatum_t::middle_center);
            _lcd.setTextColor(active ? C_CYAN : C_MUTED, _lcd.color565(6, 8, 16));
            _lcd.setTextSize(2);
            _lcd.drawString(tabs[i], x + 100, 1240);
            _lcd.setTextDatum(textdatum_t::top_left);
        }
    }
};
