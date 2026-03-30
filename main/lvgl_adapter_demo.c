#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_lcd_io_i2c.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_touch_ft5x06.h"
#include "esp_lv_adapter.h"
#include "lvgl.h"
#include "demos/lv_demos.h"

#define LCD_HOST                SPI2_HOST
#define TOUCH_I2C_HOST          I2C_NUM_0
#define LCD_H_RES               240
#define LCD_V_RES               320
#define LCD_PIXEL_CLOCK_HZ      (20 * 1000 * 1000)
#define LCD_CMD_BITS            8
#define LCD_PARAM_BITS          8
#define LCD_DRAW_BUFFER_HEIGHT  40

/* Set to 1 to rotate the screen 90 degrees clockwise, or 0 to keep the default orientation. */
#define LCD_ENABLE_ROTATE_90    1

#if LCD_ENABLE_ROTATE_90
#define LCD_ROTATION            ESP_LV_ADAPTER_ROTATE_90
#define LCD_SWAP_XY             true
#define LCD_MIRROR_X            true
#define LCD_MIRROR_Y            false
#else
#define LCD_ROTATION            ESP_LV_ADAPTER_ROTATE_0
#define LCD_SWAP_XY             false
#define LCD_MIRROR_X            false
#define LCD_MIRROR_Y            false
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

#define TOUCH_I2C_CLK_HZ        (400 * 1000)
#define TOUCH_I2C_ADDRESS       0x38

#define TOUCH_X_MAX             LCD_H_RES
#define TOUCH_Y_MAX             LCD_V_RES

#if LCD_ENABLE_ROTATE_90
#define TOUCH_SWAP_XY           true
#define TOUCH_MIRROR_X          true
#define TOUCH_MIRROR_Y          false
#else
#define TOUCH_SWAP_XY           false
#define TOUCH_MIRROR_X          false
#define TOUCH_MIRROR_Y          false
#endif

#define LCD_BK_LIGHT_ON_LEVEL   0
#define LCD_BK_LIGHT_OFF_LEVEL  1

static const char *TAG = "lvgl_adapter_demo";

static void lcd_backlight_init(void)
{
    const gpio_config_t bk_gpio_config = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << LCD_PIN_NUM_BK_LIGHT,
    };
    ESP_ERROR_CHECK(gpio_config(&bk_gpio_config));
    ESP_ERROR_CHECK(gpio_set_level(LCD_PIN_NUM_BK_LIGHT, LCD_BK_LIGHT_OFF_LEVEL));
}

static void lcd_init(esp_lcd_panel_handle_t *panel_handle, esp_lcd_panel_io_handle_t *io_handle)
{
    const spi_bus_config_t bus_config = {
        .sclk_io_num = LCD_PIN_NUM_SCLK,
        .mosi_io_num = LCD_PIN_NUM_MOSI,
        .miso_io_num = GPIO_NUM_NC,
        .quadwp_io_num = GPIO_NUM_NC,
        .quadhd_io_num = GPIO_NUM_NC,
        .max_transfer_sz = LCD_H_RES * LCD_DRAW_BUFFER_HEIGHT * sizeof(uint16_t),
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &bus_config, SPI_DMA_CH_AUTO));

    const esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = LCD_PIN_NUM_DC,
        .cs_gpio_num = LCD_PIN_NUM_CS,
        .pclk_hz = LCD_PIXEL_CLOCK_HZ,
        .lcd_cmd_bits = LCD_CMD_BITS,
        .lcd_param_bits = LCD_PARAM_BITS,
        .spi_mode = 0,
        .trans_queue_depth = 10,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, io_handle));

    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = LCD_PIN_NUM_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(*io_handle, &panel_config, panel_handle));

    ESP_ERROR_CHECK(esp_lcd_panel_reset(*panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(*panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(*panel_handle, LCD_SWAP_XY));
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(*panel_handle, LCD_MIRROR_X, LCD_MIRROR_Y));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(*panel_handle, true));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(*panel_handle, true));
    ESP_ERROR_CHECK(gpio_set_level(LCD_PIN_NUM_BK_LIGHT, LCD_BK_LIGHT_ON_LEVEL));
}

static void touch_init(i2c_master_bus_handle_t *i2c_bus_handle,
                       esp_lcd_panel_io_handle_t *tp_io_handle,
                       esp_lcd_touch_handle_t *tp_handle)
{
    const i2c_master_bus_config_t i2c_bus_config = {
        .i2c_port = TOUCH_I2C_HOST,
        .sda_io_num = TOUCH_PIN_NUM_SDA,
        .scl_io_num = TOUCH_PIN_NUM_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_bus_config, i2c_bus_handle));
    ESP_ERROR_CHECK(i2c_master_probe(*i2c_bus_handle, TOUCH_I2C_ADDRESS, 1000));

    const esp_lcd_panel_io_i2c_config_t io_config = ESP_LCD_TOUCH_IO_I2C_FT5x06_CONFIG();
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c(*i2c_bus_handle, &io_config, tp_io_handle));

    const esp_lcd_touch_config_t touch_config = {
        .x_max = TOUCH_X_MAX,
        .y_max = TOUCH_Y_MAX,
        .rst_gpio_num = TOUCH_PIN_NUM_RST,
        .int_gpio_num = TOUCH_PIN_NUM_INT,
        .levels = {
            .reset = 0,
            .interrupt = 0,
        },
        .flags = {
            .swap_xy = TOUCH_SWAP_XY,
            .mirror_x = TOUCH_MIRROR_X,
            .mirror_y = TOUCH_MIRROR_Y,
        },
    };
    ESP_ERROR_CHECK(esp_lcd_touch_new_i2c_ft5x06(*tp_io_handle, &touch_config, tp_handle));
}

void app_main(void)
{
    esp_lcd_panel_handle_t panel_handle = NULL;
    esp_lcd_panel_io_handle_t io_handle = NULL;
    esp_lcd_panel_io_handle_t touch_io_handle = NULL;
    esp_lcd_touch_handle_t touch_handle = NULL;
    i2c_master_bus_handle_t touch_i2c_bus = NULL;

    ESP_LOGI(TAG, "Initialize ST7789 panel and esp_lvgl_adapter");

    lcd_backlight_init();
    lcd_init(&panel_handle, &io_handle);
    touch_init(&touch_i2c_bus, &touch_io_handle, &touch_handle);

    const esp_lv_adapter_config_t adapter_config = ESP_LV_ADAPTER_DEFAULT_CONFIG();
    ESP_ERROR_CHECK(esp_lv_adapter_init(&adapter_config));

    esp_lv_adapter_display_config_t display_config =
        ESP_LV_ADAPTER_DISPLAY_SPI_WITHOUT_PSRAM_DEFAULT_CONFIG(
            panel_handle, io_handle, LCD_H_RES, LCD_V_RES, LCD_ROTATION);
    display_config.profile.buffer_height = LCD_DRAW_BUFFER_HEIGHT;

    lv_display_t *display = esp_lv_adapter_register_display(&display_config);
    ESP_ERROR_CHECK(display ? ESP_OK : ESP_FAIL);

    const esp_lv_adapter_touch_config_t touch_config =
        ESP_LV_ADAPTER_TOUCH_DEFAULT_CONFIG(display, touch_handle);
    lv_indev_t *touch = esp_lv_adapter_register_touch(&touch_config);
    ESP_ERROR_CHECK(touch ? ESP_OK : ESP_FAIL);

    ESP_ERROR_CHECK(esp_lv_adapter_start());

    ESP_ERROR_CHECK(esp_lv_adapter_lock(-1));
    lv_display_set_default(display);
    // lv_demo_benchmark();
    lv_demo_widgets();
    esp_lv_adapter_unlock();

    ESP_LOGI(TAG, "LVGL benchmark demo started");
}
