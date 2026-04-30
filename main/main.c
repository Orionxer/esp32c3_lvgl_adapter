#include <inttypes.h>

#include "esp_err.h"
#include "esp_log.h"
#include "esp_lv_adapter.h"
#include "lvgl.h"
#include "demos/lv_demos.h"

#include "lvgl_adapter_init.h"

#include "player_ui.h"

static const char *TAG = "main";

void app_main(void)
{
    lv_display_t *display = lvgl_adapter_init_display();
    ESP_ERROR_CHECK(display ? ESP_OK : ESP_FAIL);

    ESP_ERROR_CHECK(esp_lv_adapter_lock(-1));
#if 0
#if 1
    lv_demo_benchmark_set_end_cb(benchmark_end_cb);
    lv_demo_benchmark();
#else
    lv_demo_widgets();
#endif
#else
    player_ui_init();
#endif
    esp_lv_adapter_unlock();

    ESP_LOGI(TAG, "LVGL demo started");
}
