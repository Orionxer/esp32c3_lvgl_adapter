#pragma once

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/spi_master.h"
#include "esp_lv_adapter.h"
#include "lvgl.h"

#define LCD_HOST                SPI2_HOST
#define TOUCH_I2C_HOST          I2C_NUM_0
#define LCD_H_RES               240
#define LCD_V_RES               320
#define LCD_PIXEL_CLOCK_HZ      (80 * 1000 * 1000)
#define LCD_CMD_BITS            8
#define LCD_PARAM_BITS          8
#define LCD_DRAW_BUFFER_HEIGHT  320

/* Set to 1 to rotate the screen 90 degrees clockwise, or 0 to keep the default orientation. */
#define LCD_ENABLE_ROTATE_90    1

#if LCD_ENABLE_ROTATE_90
#define LCD_ROTATION            ESP_LV_ADAPTER_ROTATE_90
#define LCD_SWAP_XY             true
#define LCD_MIRROR_X            true
#define LCD_MIRROR_Y            false
#define TOUCH_SWAP_XY           true
#define TOUCH_MIRROR_X          true
#define TOUCH_MIRROR_Y          false
#else
#define LCD_ROTATION            ESP_LV_ADAPTER_ROTATE_0
#define LCD_SWAP_XY             false
#define LCD_MIRROR_X            false
#define LCD_MIRROR_Y            false
#define TOUCH_SWAP_XY           false
#define TOUCH_MIRROR_X          false
#define TOUCH_MIRROR_Y          false
#endif

#define LCD_PIN_NUM_SCLK        GPIO_NUM_3
#define LCD_PIN_NUM_MOSI        GPIO_NUM_5
#define LCD_PIN_NUM_DC          GPIO_NUM_6
#define LCD_PIN_NUM_CS          GPIO_NUM_4
#define LCD_PIN_NUM_RST         GPIO_NUM_NC
#define LCD_PIN_NUM_BK_LIGHT    GPIO_NUM_2
#define TOUCH_PIN_NUM_SDA       GPIO_NUM_0
#define TOUCH_PIN_NUM_SCL       GPIO_NUM_1
#define TOUCH_PIN_NUM_RST       GPIO_NUM_NC
#define TOUCH_PIN_NUM_INT       GPIO_NUM_NC

#define TOUCH_I2C_ADDRESS       0x38

#define TOUCH_X_MAX             LCD_H_RES
#define TOUCH_Y_MAX             LCD_V_RES

#define LCD_BK_LIGHT_ON_LEVEL   0
#define LCD_BK_LIGHT_OFF_LEVEL  1

lv_display_t *lvgl_adapter_init_display(void);
i2c_master_bus_handle_t lvgl_adapter_get_i2c_bus(void);
