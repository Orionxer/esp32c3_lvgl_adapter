idf_component_register(
    SRCS "lvgl_adapter_demo.c"
    INCLUDE_DIRS "."
    REQUIRES esp_lcd esp_lvgl_adapter esp_driver_i2c
)
