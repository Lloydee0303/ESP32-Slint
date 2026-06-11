// ============================================================
//  Home Nexus — app_main
//  ESP32-P4 · Slint 1.16.x · ESP-IDF 5.3+
//
//  IMPORTANT: slint-esp.cpp ends run_event_loop() with
//  vTaskDelete(NULL), which means the Slint event loop is
//  designed to run in its OWN FreeRTOS task — not in app_main.
//  We create a dedicated high-priority task for it.
// ============================================================

#include <stdio.h>
#include <span>
#include <optional>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch.h"
#include "esp_log.h"
#include "esp_heap_caps.h"

#include "slint-esp.h"
#include "home.h"   // generated from home.slint by slint_target_sources()

static const char *TAG = "home-nexus";

static constexpr uint32_t LCD_H_RES = 800;
static constexpr uint32_t LCD_V_RES = 1280;

extern "C" {
    esp_lcd_panel_handle_t  board_lcd_init(void);
    esp_lcd_touch_handle_t  board_touch_init(void);
}

// ── Slint UI task ─────────────────────────────────────────────
// slint-esp's run_event_loop() calls vTaskDelete(NULL) when done,
// so it MUST run in its own FreeRTOS task, not in app_main.
static void slint_ui_task(void *arg)
{
    ESP_LOGI(TAG, "Slint UI task started");

    // Create UI and set initial values
    auto ui = AppWindow::create();
    ui->set_current_time(slint::SharedString("12:00"));
    ui->set_greeting(slint::SharedString("Good Evening"));
    ui->set_outdoor_temp(28.0f);
    ui->set_indoor_temp(24.0f);
    ui->set_humidity(75.0f);
    ui->set_wifi_connected(true);
    ui->set_system_armed(false);

    // Wire callbacks
    ui->on_toggle_device([](slint::SharedString id, bool state) {
        ESP_LOGI("home-nexus", "Toggle device: %s -> %s", id.data(), state ? "ON" : "OFF");
    });
    ui->on_tab_changed([](int idx) {
        ESP_LOGI("home-nexus", "Tab -> %d", idx);
    });
    ui->on_arm_system([&ui](bool armed) {
        ui->set_system_armed(armed);
        ESP_LOGI("home-nexus", "System %s", armed ? "ARMED" : "DISARMED");
    });

    // show() + run_event_loop() — run_event_loop() blocks then calls
    // vTaskDelete(NULL), so this task is self-deleting.
    ui->show();
    slint::run_event_loop();
    // Never reached — run_event_loop() deletes this task via vTaskDelete(NULL)
}

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "Home Nexus starting...");

    // ── 1. Hardware init ──────────────────────────────────
    esp_lcd_panel_handle_t panel = board_lcd_init();
    ESP_LOGI(TAG, "board_lcd_init returned panel=%p", panel);
    esp_lcd_touch_handle_t touch = board_touch_init();
    ESP_LOGI(TAG, "board_touch_init returned touch=%p", touch);

    if (!panel) {
        ESP_LOGE(TAG, "LCD panel not initialised");
        abort();
    }

    // ── 2. Allocate frame-buffers in PSRAM ────────────────
    const size_t buf_pixels = LCD_H_RES * LCD_V_RES;
    auto *buf1_raw = static_cast<slint::platform::Rgb565Pixel *>(
        heap_caps_malloc(buf_pixels * sizeof(slint::platform::Rgb565Pixel),
                         MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    auto *buf2_raw = static_cast<slint::platform::Rgb565Pixel *>(
        heap_caps_malloc(buf_pixels * sizeof(slint::platform::Rgb565Pixel),
                         MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));

    if (!buf1_raw || !buf2_raw) {
        ESP_LOGE(TAG, "Failed to allocate frame buffers");
        abort();
    }
    ESP_LOGI(TAG, "Frame buffers: buf1=%p buf2=%p", buf1_raw, buf2_raw);

    std::span<slint::platform::Rgb565Pixel> buffer1(buf1_raw, buf_pixels);
    std::span<slint::platform::Rgb565Pixel> buffer2(buf2_raw, buf_pixels);

    // ── 3. Initialise Slint platform ─────────────────────
    slint_esp_init(SlintPlatformConfiguration {
        .size         = slint::PhysicalSize({ LCD_H_RES, LCD_V_RES }),
        .panel_handle = panel,
        .touch_handle = touch,
        .buffer1      = buffer1,
        .buffer2      = buffer2,
        .byte_swap    = true,
    });
    ESP_LOGI(TAG, "slint_esp_init completed");

    // ── 4. Launch Slint UI in its own task ────────────────
    // Stack: 8KB is enough for Slint's event loop overhead.
    // Priority: one below the highest (configMAX_PRIORITIES - 2) to
    // keep the watchdog task happy.
    xTaskCreate(
        slint_ui_task,
        "slint_ui",
        32768,                          // stack words (Slint needs ~20KB+)
        nullptr,                        // no arg needed
        configMAX_PRIORITIES - 2,       // high priority
        nullptr                         // no handle needed
    );

    ESP_LOGI(TAG, "Slint UI task launched — app_main exiting normally");
    // app_main returns here; the slint_ui_task keeps running independently.
}
