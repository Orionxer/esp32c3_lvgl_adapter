#include <inttypes.h>

#include "esp_err.h"
#include "esp_log.h"
#include "esp_lv_adapter.h"
#include "lvgl.h"
#include "demos/lv_demos.h"

#include "lvgl_adapter_init.h"

#include "watch_ui.h"

static const char *TAG = "main";

void benchmark_end_cb(const lv_demo_benchmark_summary_t *summary)
{
    printf("            Scene                 CPU      FPS\n");
    printf("------------------------------+---------+--------\n");

    for (lv_demo_benchmark_scene_dsc_t *scene = summary->scenes; scene->create_cb != NULL; scene++) {
        if (scene->measurement_cnt == 0) {
            continue;
        }

        uint32_t count = scene->measurement_cnt;
        printf("%-30s %6" PRIu32 "%% %6" PRIu32 "fps\n",
               scene->name, scene->cpu_avg_usage / count, scene->fps_avg / count);
    }

    if (summary->valid_scene_cnt > 0) {
        uint32_t valid_cnt = summary->valid_scene_cnt;
        printf("%-30s %6" PRIu32 "%% %6" PRIu32 "fps\n",
               "All scenes avg.", summary->total_avg_cpu / valid_cnt, summary->total_avg_fps / valid_cnt);
    }

    lv_demo_benchmark_summary_display(summary);
}

void app_main(void)
{
    lv_display_t *display = lvgl_adapter_init_display();
    ESP_ERROR_CHECK(display ? ESP_OK : ESP_FAIL);

    ESP_ERROR_CHECK(esp_lv_adapter_lock(-1));
    lv_sysmon_show_performance(display);
#if 0
#if 1
    lv_demo_benchmark_set_end_cb(benchmark_end_cb);
    lv_demo_benchmark();
#else
    lv_demo_widgets();
#endif
#else
    // 初始化日期
    init_watch_day(30);
    // 初始化时间
    init_watch_time(10, 35, 30);
    // 初始化表盘
    watch_ui_init();
#endif
    esp_lv_adapter_unlock();

    ESP_LOGI(TAG, "LVGL demo started");
}
