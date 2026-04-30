idf_component_register(
    SRCS "main.c" "lvgl_adapter_init.c"
    INCLUDE_DIRS "."
    REQUIRES esp_lcd esp_lvgl_adapter esp_driver_i2c ui lvgl
)
