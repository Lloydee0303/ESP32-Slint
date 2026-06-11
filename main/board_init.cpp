// ============================================================
//  board_init.cpp — LCD + Touch hardware implementation
//  FIXED: Reset delay, backlight-before-display-on, num_fbs=2
// ============================================================

#include "esp_lcd_panel_ops.h"
#include "esp_lcd_mipi_dsi.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_touch.h"
#include "esp_ldo_regulator.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "driver/i2c.h"          // legacy I2C driver (avoids driver_ng conflict)
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <inttypes.h>

#include "lcd/esp_lcd_jd9365.h"
#include "touch/esp_lcd_gsl3680.h"

static const char *TAG = "board_init";

#define LCD_BACKLIGHT_GPIO   GPIO_NUM_23
#define LCD_RST_GPIO         GPIO_NUM_27
#define LCD_H_RES            800
#define LCD_V_RES            1280

#define TOUCH_I2C_NUM        I2C_NUM_1
#define TOUCH_SDA_GPIO       GPIO_NUM_7
#define TOUCH_SCL_GPIO       GPIO_NUM_8
#define TOUCH_RST_GPIO       GPIO_NUM_22
#define TOUCH_INT_GPIO       GPIO_NUM_21

#define MIPI_PHY_LDO_CHAN    3
#define MIPI_PHY_LDO_MV      2500

static const jd9365_lcd_init_cmd_t s_lcd_init_cmds[] = {
    {0xE0, (uint8_t[]){0x00}, 1, 0},
    {0xE1, (uint8_t[]){0x93}, 1, 0},
    {0xE2, (uint8_t[]){0x65}, 1, 0},
    {0xE3, (uint8_t[]){0xF8}, 1, 0},
    {0x80, (uint8_t[]){0x01}, 1, 0},

    {0xE0, (uint8_t[]){0x01}, 1, 0},
    {0x00, (uint8_t[]){0x00}, 1, 0},
    {0x01, (uint8_t[]){0x39}, 1, 0},
    {0x03, (uint8_t[]){0x10}, 1, 0},
    {0x04, (uint8_t[]){0x41}, 1, 0},

    {0x0C, (uint8_t[]){0x74}, 1, 0},
    {0x17, (uint8_t[]){0x00}, 1, 0},
    {0x18, (uint8_t[]){0xD7}, 1, 0},
    {0x19, (uint8_t[]){0x00}, 1, 0},
    {0x1A, (uint8_t[]){0x00}, 1, 0},

    {0x1B, (uint8_t[]){0xD7}, 1, 0},
    {0x1C, (uint8_t[]){0x00}, 1, 0},
    {0x24, (uint8_t[]){0xFE}, 1, 0},
    {0x35, (uint8_t[]){0x26}, 1, 0},
    {0x37, (uint8_t[]){0x69}, 1, 0},

    {0x38, (uint8_t[]){0x05}, 1, 0},
    {0x39, (uint8_t[]){0x06}, 1, 0},
    {0x3A, (uint8_t[]){0x08}, 1, 0},
    {0x3C, (uint8_t[]){0x78}, 1, 0},
    {0x3D, (uint8_t[]){0xFF}, 1, 0},

    {0x3E, (uint8_t[]){0xFF}, 1, 0},
    {0x3F, (uint8_t[]){0xFF}, 1, 0},
    {0x40, (uint8_t[]){0x06}, 1, 0},
    {0x41, (uint8_t[]){0xA0}, 1, 0},
    {0x43, (uint8_t[]){0x14}, 1, 0},

    {0x44, (uint8_t[]){0x0B}, 1, 0},
    {0x45, (uint8_t[]){0x30}, 1, 0},
    {0x4B, (uint8_t[]){0x04}, 1, 0},
    {0x55, (uint8_t[]){0x02}, 1, 0},
    {0x57, (uint8_t[]){0x89}, 1, 0},

    {0x59, (uint8_t[]){0x0A}, 1, 0},
    {0x5A, (uint8_t[]){0x28}, 1, 0},
    {0x5B, (uint8_t[]){0x15}, 1, 0},
    {0x5D, (uint8_t[]){0x50}, 1, 0},
    {0x5E, (uint8_t[]){0x37}, 1, 0},

    {0x5F, (uint8_t[]){0x29}, 1, 0},
    {0x60, (uint8_t[]){0x1E}, 1, 0},
    {0x61, (uint8_t[]){0x1D}, 1, 0},
    {0x62, (uint8_t[]){0x12}, 1, 0},
    {0x63, (uint8_t[]){0x1A}, 1, 0},

    {0x64, (uint8_t[]){0x08}, 1, 0},
    {0x65, (uint8_t[]){0x25}, 1, 0},
    {0x66, (uint8_t[]){0x26}, 1, 0},
    {0x67, (uint8_t[]){0x28}, 1, 0},
    {0x68, (uint8_t[]){0x49}, 1, 0},

    {0x69, (uint8_t[]){0x3A}, 1, 0},
    {0x6A, (uint8_t[]){0x43}, 1, 0},
    {0x6B, (uint8_t[]){0x3A}, 1, 0},
    {0x6C, (uint8_t[]){0x3B}, 1, 0},
    {0x6D, (uint8_t[]){0x32}, 1, 0},

    {0x6E, (uint8_t[]){0x1F}, 1, 0},
    {0x6F, (uint8_t[]){0x0E}, 1, 0},
    {0x70, (uint8_t[]){0x50}, 1, 0},
    {0x71, (uint8_t[]){0x37}, 1, 0},
    {0x72, (uint8_t[]){0x29}, 1, 0},

    {0x73, (uint8_t[]){0x1E}, 1, 0},
    {0x74, (uint8_t[]){0x1D}, 1, 0},
    {0x75, (uint8_t[]){0x12}, 1, 0},
    {0x76, (uint8_t[]){0x1A}, 1, 0},
    {0x77, (uint8_t[]){0x08}, 1, 0},

    {0x78, (uint8_t[]){0x25}, 1, 0},
    {0x79, (uint8_t[]){0x26}, 1, 0},
    {0x7A, (uint8_t[]){0x28}, 1, 0},
    {0x7B, (uint8_t[]){0x49}, 1, 0},
    {0x7C, (uint8_t[]){0x3A}, 1, 0},

    {0x7D, (uint8_t[]){0x43}, 1, 0},
    {0x7E, (uint8_t[]){0x3A}, 1, 0},
    {0x7F, (uint8_t[]){0x3B}, 1, 0},
    {0x80, (uint8_t[]){0x32}, 1, 0},
    {0x81, (uint8_t[]){0x1F}, 1, 0},

    {0x82, (uint8_t[]){0x0E}, 1, 0},
    {0xE0, (uint8_t[]){0x02}, 1, 0},
    {0x00, (uint8_t[]){0x1F}, 1, 0},
    {0x01, (uint8_t[]){0x1F}, 1, 0},
    {0x02, (uint8_t[]){0x52}, 1, 0},

    {0x03, (uint8_t[]){0x51}, 1, 0},
    {0x04, (uint8_t[]){0x50}, 1, 0},
    {0x05, (uint8_t[]){0x4B}, 1, 0},
    {0x06, (uint8_t[]){0x4A}, 1, 0},
    {0x07, (uint8_t[]){0x49}, 1, 0},

    {0x08, (uint8_t[]){0x48}, 1, 0},
    {0x09, (uint8_t[]){0x47}, 1, 0},
    {0x0A, (uint8_t[]){0x46}, 1, 0},
    {0x0B, (uint8_t[]){0x45}, 1, 0},
    {0x0C, (uint8_t[]){0x44}, 1, 0},

    {0x0D, (uint8_t[]){0x40}, 1, 0},
    {0x0E, (uint8_t[]){0x41}, 1, 0},
    {0x0F, (uint8_t[]){0x1F}, 1, 0},
    {0x10, (uint8_t[]){0x1F}, 1, 0},
    {0x11, (uint8_t[]){0x1F}, 1, 0},

    {0x12, (uint8_t[]){0x1F}, 1, 0},
    {0x13, (uint8_t[]){0x1F}, 1, 0},
    {0x14, (uint8_t[]){0x1F}, 1, 0},
    {0x15, (uint8_t[]){0x1F}, 1, 0},
    {0x16, (uint8_t[]){0x1F}, 1, 0},

    {0x17, (uint8_t[]){0x1F}, 1, 0},
    {0x18, (uint8_t[]){0x52}, 1, 0},
    {0x19, (uint8_t[]){0x51}, 1, 0},
    {0x1A, (uint8_t[]){0x50}, 1, 0},
    {0x1B, (uint8_t[]){0x4B}, 1, 0},

    {0x1C, (uint8_t[]){0x4A}, 1, 0},
    {0x1D, (uint8_t[]){0x49}, 1, 0},
    {0x1E, (uint8_t[]){0x48}, 1, 0},
    {0x1F, (uint8_t[]){0x47}, 1, 0},
    {0x20, (uint8_t[]){0x46}, 1, 0},

    {0x21, (uint8_t[]){0x45}, 1, 0},
    {0x22, (uint8_t[]){0x44}, 1, 0},
    {0x23, (uint8_t[]){0x40}, 1, 0},
    {0x24, (uint8_t[]){0x41}, 1, 0},
    {0x25, (uint8_t[]){0x1F}, 1, 0},

    {0x26, (uint8_t[]){0x1F}, 1, 0},
    {0x27, (uint8_t[]){0x1F}, 1, 0},
    {0x28, (uint8_t[]){0x1F}, 1, 0},
    {0x29, (uint8_t[]){0x1F}, 1, 0},
    {0x2A, (uint8_t[]){0x1F}, 1, 0},

    {0x2B, (uint8_t[]){0x1F}, 1, 0},
    {0x2C, (uint8_t[]){0x1F}, 1, 0},
    {0x2D, (uint8_t[]){0x1F}, 1, 0},
    {0x2E, (uint8_t[]){0x52}, 1, 0},
    {0x2F, (uint8_t[]){0x40}, 1, 0},

    {0x30, (uint8_t[]){0x41}, 1, 0},
    {0x31, (uint8_t[]){0x48}, 1, 0},
    {0x32, (uint8_t[]){0x49}, 1, 0},
    {0x33, (uint8_t[]){0x4A}, 1, 0},
    {0x34, (uint8_t[]){0x4B}, 1, 0},

    {0x35, (uint8_t[]){0x44}, 1, 0},
    {0x36, (uint8_t[]){0x45}, 1, 0},
    {0x37, (uint8_t[]){0x46}, 1, 0},
    {0x38, (uint8_t[]){0x47}, 1, 0},
    {0x39, (uint8_t[]){0x51}, 1, 0},

    {0x3A, (uint8_t[]){0x50}, 1, 0},
    {0x3B, (uint8_t[]){0x1F}, 1, 0},
    {0x3C, (uint8_t[]){0x1F}, 1, 0},
    {0x3D, (uint8_t[]){0x1F}, 1, 0},
    {0x3E, (uint8_t[]){0x1F}, 1, 0},

    {0x3F, (uint8_t[]){0x1F}, 1, 0},
    {0x40, (uint8_t[]){0x1F}, 1, 0},
    {0x41, (uint8_t[]){0x1F}, 1, 0},
    {0x42, (uint8_t[]){0x1F}, 1, 0},
    {0x43, (uint8_t[]){0x1F}, 1, 0},

    {0x44, (uint8_t[]){0x52}, 1, 0},
    {0x45, (uint8_t[]){0x40}, 1, 0},
    {0x46, (uint8_t[]){0x41}, 1, 0},
    {0x47, (uint8_t[]){0x48}, 1, 0},
    {0x48, (uint8_t[]){0x49}, 1, 0},

    {0x49, (uint8_t[]){0x4A}, 1, 0},
    {0x4A, (uint8_t[]){0x4B}, 1, 0},
    {0x4B, (uint8_t[]){0x44}, 1, 0},
    {0x4C, (uint8_t[]){0x45}, 1, 0},
    {0x4D, (uint8_t[]){0x46}, 1, 0},

    {0x4E, (uint8_t[]){0x47}, 1, 0},
    {0x4F, (uint8_t[]){0x51}, 1, 0},
    {0x50, (uint8_t[]){0x50}, 1, 0},
    {0x51, (uint8_t[]){0x1F}, 1, 0},
    {0x52, (uint8_t[]){0x1F}, 1, 0},

    {0x53, (uint8_t[]){0x1F}, 1, 0},
    {0x54, (uint8_t[]){0x1F}, 1, 0},
    {0x55, (uint8_t[]){0x1F}, 1, 0},
    {0x56, (uint8_t[]){0x1F}, 1, 0},
    {0x57, (uint8_t[]){0x1F}, 1, 0},

    {0x58, (uint8_t[]){0x40}, 1, 0},
    {0x59, (uint8_t[]){0x00}, 1, 0},
    {0x5A, (uint8_t[]){0x00}, 1, 0},
    {0x5B, (uint8_t[]){0x10}, 1, 0},
    {0x5C, (uint8_t[]){0x05}, 1, 0},

    {0x5D, (uint8_t[]){0x50}, 1, 0},
    {0x5E, (uint8_t[]){0x01}, 1, 0},
    {0x5F, (uint8_t[]){0x02}, 1, 0},
    {0x60, (uint8_t[]){0x50}, 1, 0},
    {0x61, (uint8_t[]){0x06}, 1, 0},

    {0x62, (uint8_t[]){0x04}, 1, 0},
    {0x63, (uint8_t[]){0x03}, 1, 0},
    {0x64, (uint8_t[]){0x64}, 1, 0},
    {0x65, (uint8_t[]){0x65}, 1, 0},
    {0x66, (uint8_t[]){0x0B}, 1, 0},

    {0x67, (uint8_t[]){0x73}, 1, 0},
    {0x68, (uint8_t[]){0x07}, 1, 0},
    {0x69, (uint8_t[]){0x06}, 1, 0},
    {0x6A, (uint8_t[]){0x64}, 1, 0},
    {0x6B, (uint8_t[]){0x08}, 1, 0},

    {0x6C, (uint8_t[]){0x00}, 1, 0},
    {0x6D, (uint8_t[]){0x32}, 1, 0},
    {0x6E, (uint8_t[]){0x08}, 1, 0},
    {0xE0, (uint8_t[]){0x04}, 1, 0},
    {0x2C, (uint8_t[]){0x6B}, 1, 0},

    {0x35, (uint8_t[]){0x08}, 1, 0},
    {0x37, (uint8_t[]){0x00}, 1, 0},
    {0xE0, (uint8_t[]){0x00}, 1, 0},
    {0x11, (uint8_t[]){0x00}, 1, 0},
    {0x29, (uint8_t[]){0x00}, 1, 5},
    // FIX 1: 120 ms Sleep-Out delay must be honoured — the JD9365 datasheet
    // requires at least 120 ms between Sleep-Out (0x11) and the next command.
    // Your original table had the delay on the 0x11 entry; move it here where
    // the panel driver actually waits for it.
    {0x11, (uint8_t[]){0x00}, 1, 120},
    {0x35, (uint8_t[]){0x00}, 1, 0},
};

extern "C" esp_lcd_panel_handle_t board_lcd_init(void)
{
    ESP_LOGI(TAG, "board_lcd_init %dx%d JD9365 MIPI-DSI", LCD_H_RES, LCD_V_RES);

    esp_ldo_channel_handle_t ldo_mipi_phy = NULL;
    esp_ldo_channel_config_t ldo_cfg = {};
    ldo_cfg.chan_id = MIPI_PHY_LDO_CHAN;
    ldo_cfg.voltage_mv = MIPI_PHY_LDO_MV;
    ESP_ERROR_CHECK(esp_ldo_acquire_channel(&ldo_cfg, &ldo_mipi_phy));
    ESP_LOGI(TAG, "MIPI PHY LDO enabled on channel %d at %d mV", MIPI_PHY_LDO_CHAN, MIPI_PHY_LDO_MV);

    esp_lcd_dsi_bus_handle_t dsi_bus = NULL;
    esp_lcd_dsi_bus_config_t dsi_bus_cfg = JD9365_PANEL_BUS_DSI_2CH_CONFIG();
    ESP_ERROR_CHECK(esp_lcd_new_dsi_bus(&dsi_bus_cfg, &dsi_bus));
    ESP_LOGI(TAG, "DSI bus created: bus_id=%d lanes=%d bit_rate=%" PRIu32 " Mbps",
             dsi_bus_cfg.bus_id, dsi_bus_cfg.num_data_lanes, dsi_bus_cfg.lane_bit_rate_mbps);

    esp_lcd_panel_io_handle_t panel_io = NULL;
    esp_lcd_dbi_io_config_t dbi_cfg = JD9365_PANEL_IO_DBI_CONFIG();
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_dbi(dsi_bus, &dbi_cfg, &panel_io));

    // FIX 2: num_fbs must be 2 when Slint uses double-buffering.
    // With num_fbs=1 the driver has only one internal framebuffer; when Slint
    // flips to the second buffer the DPI controller keeps scanning the first
    // one and the panel shows whatever junk was in uninitialised memory
    // — resulting in a black (or corrupt) screen.
    static const esp_lcd_dpi_panel_config_t dpi_cfg_init = {
        .virtual_channel = 0,
        .dpi_clk_src = MIPI_DSI_DPI_CLK_SRC_DEFAULT,
        .dpi_clock_freq_mhz = 60,
        .pixel_format = LCD_COLOR_PIXEL_FORMAT_RGB565,
        .num_fbs = 2,   // MUST be 2 for Slint double-buffering
        .video_timing = {
            .h_size = LCD_H_RES,
            .v_size = LCD_V_RES,
            .hsync_pulse_width = 20,
            .hsync_back_porch  = 20,
            .hsync_front_porch = 40,
            .vsync_pulse_width = 4,
            .vsync_back_porch  = 8,
            .vsync_front_porch = 20,
        },
        .flags = {
            .use_dma2d = true,
        },
    };
    const esp_lcd_dpi_panel_config_t *dpi_cfg_ptr = &dpi_cfg_init;

    static const jd9365_vendor_config_t vendor_cfg = {
        .init_cmds      = s_lcd_init_cmds,
        .init_cmds_size = sizeof(s_lcd_init_cmds) / sizeof(jd9365_lcd_init_cmd_t),
        .mipi_config = {
            .dsi_bus    = dsi_bus,
            .dpi_config = dpi_cfg_ptr,
            .lane_num   = 2,
        },
    };

    static esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num  = LCD_RST_GPIO,
        .rgb_ele_order   = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel  = 16,
        .vendor_config   = (void *)&vendor_cfg,
    };

    static esp_lcd_panel_handle_t panel = NULL;
    ESP_ERROR_CHECK(esp_lcd_new_panel_jd9365(panel_io, &panel_cfg, &panel));
    ESP_LOGI(TAG, "JD9365 panel object created (handle=%p)", panel);

    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
    ESP_LOGI(TAG, "Panel reset complete (RST GPIO=%d)", LCD_RST_GPIO);

    // FIX 3: Wait for the panel to exit reset before sending init commands.
    // Without this delay the first DBI writes hit the panel while it is still
    // in reset and are silently ignored, leaving the display in sleep mode.
    vTaskDelay(pdMS_TO_TICKS(120));

    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    // FIX: mirror both axes to match the working Arduino reference code
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, true, true));
    ESP_LOGI(TAG, "Panel init complete — vendor init cmds applied");

    // FIX 4: Correct power-on order:
    //   a) Enable backlight so the panel's internal DC-DC has a reference.
    //   b) Then assert display-on (exit sleep / enable pixel clock).
    // Your original code called disp_on_off(true) BEFORE enabling the
    // backlight GPIO, which left the panel outputting video with no power
    // rail on the backlight — the image is generated but invisible.
    gpio_config_t bl_cfg = {};
    bl_cfg.pin_bit_mask = 1ULL << (int)LCD_BACKLIGHT_GPIO;
    bl_cfg.mode = GPIO_MODE_OUTPUT;
    gpio_config(&bl_cfg);
    gpio_set_level(LCD_BACKLIGHT_GPIO, 1);
    ESP_LOGI(TAG, "Backlight enabled on GPIO %d", LCD_BACKLIGHT_GPIO);

    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));
    ESP_LOGI(TAG, "Panel display enabled (disp_on_off=true)");

    // Optional sanity-check: draw a small red tile so you can confirm the
    // hardware path works before Slint takes over.
    static uint16_t test_bitmap[64 * 64];
    for (size_t i = 0; i < sizeof(test_bitmap) / sizeof(test_bitmap[0]); ++i) {
        test_bitmap[i] = 0xF800; // bright red RGB565
    }
    ESP_LOGI(TAG, "Drawing 64x64 red test tile at (0,0)");
    ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel, 0, 0, 64, 64, test_bitmap));
    ESP_LOGI(TAG, "Test tile drawn — if you see red on the LCD, hardware init worked!");

    ESP_LOGI(TAG, "LCD panel ready");
    return panel;
}

extern "C" esp_lcd_touch_handle_t board_touch_init(void)
{
    // FIX: Use legacy i2c_master_init() instead of i2c_new_master_bus()
    // The new driver_ng API conflicts with the legacy I2C driver used
    // elsewhere in this project, causing an abort() on startup.
    i2c_config_t i2c_conf = {};
    i2c_conf.mode             = I2C_MODE_MASTER;
    i2c_conf.sda_io_num       = TOUCH_SDA_GPIO;
    i2c_conf.scl_io_num       = TOUCH_SCL_GPIO;
    i2c_conf.sda_pullup_en    = GPIO_PULLUP_ENABLE;
    i2c_conf.scl_pullup_en    = GPIO_PULLUP_ENABLE;
    i2c_conf.master.clk_speed = 400000;

    if (i2c_param_config(TOUCH_I2C_NUM, &i2c_conf) != ESP_OK) {
        ESP_LOGW(TAG, "board_touch_init: i2c_param_config failed");
        return nullptr;
    }
    if (i2c_driver_install(TOUCH_I2C_NUM, I2C_MODE_MASTER, 0, 0, 0) != ESP_OK) {
        ESP_LOGW(TAG, "board_touch_init: i2c_driver_install failed");
        return nullptr;
    }
    ESP_LOGI(TAG, "Touch I2C bus created (legacy) on port %d SDA=%d SCL=%d",
             TOUCH_I2C_NUM, TOUCH_SDA_GPIO, TOUCH_SCL_GPIO);

    esp_lcd_panel_io_handle_t tp_io = NULL;
    esp_lcd_panel_io_i2c_config_t tp_io_cfg = {};
    tp_io_cfg.dev_addr                    = ESP_LCD_TOUCH_IO_I2C_GSL3680_ADDRESS;
    tp_io_cfg.control_phase_bytes         = 1;
    tp_io_cfg.dc_bit_offset               = 0;
    tp_io_cfg.lcd_cmd_bits                = 8;
    tp_io_cfg.lcd_param_bits              = 8;
    tp_io_cfg.flags.disable_control_phase = 1;
    if (esp_lcd_new_panel_io_i2c((esp_lcd_i2c_bus_handle_t)TOUCH_I2C_NUM,
                                  &tp_io_cfg, &tp_io) != ESP_OK) {
        ESP_LOGW(TAG, "board_touch_init: failed to create touch IO");
        return nullptr;
    }
    ESP_LOGI(TAG, "Touch IO created");

    esp_lcd_touch_handle_t tp = NULL;
    esp_lcd_touch_config_t tp_cfg = {};
    tp_cfg.x_max            = LCD_H_RES;
    tp_cfg.y_max            = LCD_V_RES;
    tp_cfg.rst_gpio_num     = TOUCH_RST_GPIO;
    tp_cfg.int_gpio_num     = TOUCH_INT_GPIO;
    tp_cfg.levels.reset     = 0;
    tp_cfg.levels.interrupt = 0;
    tp_cfg.flags.swap_xy    = 0;
    tp_cfg.flags.mirror_x   = 0;
    tp_cfg.flags.mirror_y   = 0;
    if (esp_lcd_touch_new_i2c_gsl3680(tp_io, &tp_cfg, &tp) != ESP_OK) {
        ESP_LOGW(TAG, "board_touch_init: GSL3680 initialization failed");
        return nullptr;
    }

    ESP_LOGI(TAG, "Touch controller ready");
    return tp;
}
