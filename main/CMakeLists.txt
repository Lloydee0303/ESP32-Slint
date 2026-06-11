idf_component_register(
    SRCS
        "main.cpp"
        "board_init.cpp"
        "lcd/esp_lcd_jd9365.c"
        "touch/esp_lcd_gsl3680.c"
        "touch/gsl_point_id.c"
    INCLUDE_DIRS "."
    REQUIRES
        esp_lcd
        esp_lcd_touch
        esp_timer
        freertos
        driver
        slint__slint
        espressif__esp_lcd_touch
)

slint_target_sources(${COMPONENT_LIB} ../ui/home.slint)
