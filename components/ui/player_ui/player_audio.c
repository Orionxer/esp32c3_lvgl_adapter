#include "player_audio.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "esp_check.h"
#include "esp_codec_dev.h"
#include "esp_codec_dev_defaults.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_spiffs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#define PLAYER_AUDIO_I2S_NUM       I2S_NUM_0
#define PLAYER_AUDIO_I2S_MCLK      GPIO_NUM_10
#define PLAYER_AUDIO_I2S_BCLK      GPIO_NUM_8
#define PLAYER_AUDIO_I2S_WS        GPIO_NUM_12
#define PLAYER_AUDIO_I2S_DOUT      GPIO_NUM_11
#define PLAYER_AUDIO_I2S_DIN       GPIO_NUM_7
#define PLAYER_AUDIO_PA_CTRL       GPIO_NUM_13
#define PLAYER_AUDIO_MCLK_MULTIPLE 384
#define PLAYER_AUDIO_READ_SIZE     4096
#define PLAYER_AUDIO_STEREO_BUF_SIZE (PLAYER_AUDIO_READ_SIZE * PLAYER_AUDIO_I2S_CHANNELS / PLAYER_AUDIO_CHANNELS)
#define PLAYER_AUDIO_TASK_STACK    4096
#define PLAYER_AUDIO_TASK_PRIO     7
#define PLAYER_AUDIO_SPIFFS_BASE   "/spiffs"

typedef struct {
    i2s_chan_handle_t tx_handle;
    esp_codec_dev_handle_t codec_handle;
    FILE *file;
    SemaphoreHandle_t lock;
    TaskHandle_t task;
    uint32_t data_size;
    uint32_t position;
    uint8_t volume;
    bool initialized;
    bool playing;
    bool spiffs_mounted;
} player_audio_t;

static const char *TAG = "player_audio";
extern i2c_master_bus_handle_t lvgl_adapter_get_i2c_bus(void);

static player_audio_t g_audio = {
    .volume = 62,
};

static esp_err_t mount_spiffs(void);
static esp_err_t init_i2s(void);
static esp_err_t init_codec(void);
static void audio_task(void *arg);
static void close_file_locked(void);

bool player_audio_init(void)
{
    if(g_audio.initialized) {
        return true;
    }

    g_audio.lock = xSemaphoreCreateMutex();
    if(g_audio.lock == NULL) {
        ESP_LOGE(TAG, "Create audio lock failed");
        return false;
    }

    if(mount_spiffs() != ESP_OK || init_i2s() != ESP_OK || init_codec() != ESP_OK) {
        ESP_LOGE(TAG, "Audio init failed");
        return false;
    }

    if(xTaskCreate(audio_task, "player_audio", PLAYER_AUDIO_TASK_STACK, NULL,
                   PLAYER_AUDIO_TASK_PRIO, &g_audio.task) != pdPASS) {
        ESP_LOGE(TAG, "Create audio task failed");
        return false;
    }

    g_audio.initialized = true;
    return true;
}

bool player_audio_load(const char *path)
{
    if(path == NULL || !player_audio_init()) {
        return false;
    }

    FILE *file = fopen(path, "rb");
    if(file == NULL) {
        ESP_LOGE(TAG, "Open PCM failed: %s", path);
        return false;
    }

    if(fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return false;
    }

    long file_size = ftell(file);
    if(file_size <= 0) {
        fclose(file);
        return false;
    }
    rewind(file);

    xSemaphoreTake(g_audio.lock, portMAX_DELAY);
    close_file_locked();
    g_audio.file = file;
    g_audio.data_size = (uint32_t)file_size;
    g_audio.position = 0;
    g_audio.playing = false;
    xSemaphoreGive(g_audio.lock);

    ESP_LOGI(TAG, "Loaded %s, %ld bytes", path, file_size);
    return true;
}

void player_audio_play(void)
{
    player_audio_set_playing(true);
}

void player_audio_pause(void)
{
    player_audio_set_playing(false);
}

void player_audio_set_playing(bool playing)
{
    if(!g_audio.initialized) {
        return;
    }

    xSemaphoreTake(g_audio.lock, portMAX_DELAY);
    if(g_audio.file != NULL && g_audio.position < g_audio.data_size) {
        g_audio.playing = playing;
    }
    xSemaphoreGive(g_audio.lock);
}

bool player_audio_is_playing(void)
{
    bool playing;

    if(!g_audio.initialized) {
        return false;
    }

    xSemaphoreTake(g_audio.lock, portMAX_DELAY);
    playing = g_audio.playing;
    xSemaphoreGive(g_audio.lock);

    return playing;
}

void player_audio_seek(uint32_t seconds)
{
    uint32_t byte_pos = seconds * PLAYER_AUDIO_SAMPLE_RATE * PLAYER_AUDIO_CHANNELS * PLAYER_AUDIO_SAMPLE_SIZE;

    if(!g_audio.initialized) {
        return;
    }

    byte_pos -= byte_pos % PLAYER_AUDIO_SAMPLE_SIZE;
    xSemaphoreTake(g_audio.lock, portMAX_DELAY);
    if(g_audio.file != NULL) {
        if(byte_pos > g_audio.data_size) {
            byte_pos = g_audio.data_size;
        }
        if(fseek(g_audio.file, (long)byte_pos, SEEK_SET) == 0) {
            g_audio.position = byte_pos;
            if(g_audio.position >= g_audio.data_size) {
                g_audio.playing = false;
            }
        }
    }
    xSemaphoreGive(g_audio.lock);
}

uint32_t player_audio_get_position(void)
{
    uint32_t position;

    if(!g_audio.initialized) {
        return 0;
    }

    xSemaphoreTake(g_audio.lock, portMAX_DELAY);
    position = g_audio.position;
    xSemaphoreGive(g_audio.lock);

    return position / (PLAYER_AUDIO_SAMPLE_RATE * PLAYER_AUDIO_CHANNELS * PLAYER_AUDIO_SAMPLE_SIZE);
}

uint32_t player_audio_get_duration(void)
{
    uint32_t data_size;

    if(!g_audio.initialized) {
        return 0;
    }

    xSemaphoreTake(g_audio.lock, portMAX_DELAY);
    data_size = g_audio.data_size;
    xSemaphoreGive(g_audio.lock);

    return data_size / (PLAYER_AUDIO_SAMPLE_RATE * PLAYER_AUDIO_CHANNELS * PLAYER_AUDIO_SAMPLE_SIZE);
}

void player_audio_set_volume(uint8_t volume)
{
    if(volume > 100) {
        volume = 100;
    }

    if(g_audio.initialized && g_audio.codec_handle != NULL) {
        int ret = esp_codec_dev_set_out_vol(g_audio.codec_handle, volume);
        if(ret != ESP_CODEC_DEV_OK) {
            ESP_LOGW(TAG, "Set codec volume failed: %d", ret);
        }
    }

    if(g_audio.lock != NULL) {
        xSemaphoreTake(g_audio.lock, portMAX_DELAY);
        g_audio.volume = volume;
        xSemaphoreGive(g_audio.lock);
    }
    else {
        g_audio.volume = volume;
    }
}

static esp_err_t mount_spiffs(void)
{
    esp_vfs_spiffs_conf_t conf = {
        .base_path = PLAYER_AUDIO_SPIFFS_BASE,
        .partition_label = "storage",
        .max_files = 3,
        .format_if_mount_failed = false,
    };

    esp_err_t ret = esp_vfs_spiffs_register(&conf);
    if(ret == ESP_ERR_INVALID_STATE) {
        g_audio.spiffs_mounted = true;
        return ESP_OK;
    }
    ESP_RETURN_ON_ERROR(ret, TAG, "Mount SPIFFS failed");

    size_t total = 0;
    size_t used = 0;
    ret = esp_spiffs_info(conf.partition_label, &total, &used);
    if(ret == ESP_OK) {
        ESP_LOGI(TAG, "SPIFFS mounted: total=%u, used=%u", (unsigned int)total, (unsigned int)used);
    }
    g_audio.spiffs_mounted = true;
    return ESP_OK;
}

static esp_err_t init_i2s(void)
{
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(PLAYER_AUDIO_I2S_NUM, I2S_ROLE_MASTER);
    chan_cfg.dma_desc_num = 12;
    chan_cfg.dma_frame_num = 480;
    chan_cfg.auto_clear = true;
    ESP_RETURN_ON_ERROR(i2s_new_channel(&chan_cfg, &g_audio.tx_handle, NULL), TAG, "Create I2S TX channel failed");

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(PLAYER_AUDIO_SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = PLAYER_AUDIO_I2S_MCLK,
            .bclk = PLAYER_AUDIO_I2S_BCLK,
            .ws = PLAYER_AUDIO_I2S_WS,
            .dout = PLAYER_AUDIO_I2S_DOUT,
            .din = PLAYER_AUDIO_I2S_DIN,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };
    std_cfg.clk_cfg.mclk_multiple = PLAYER_AUDIO_MCLK_MULTIPLE;
    std_cfg.slot_cfg.slot_mask = I2S_STD_SLOT_BOTH;

    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(g_audio.tx_handle, &std_cfg), TAG, "Init I2S std mode failed");
    ESP_RETURN_ON_ERROR(i2s_channel_enable(g_audio.tx_handle), TAG, "Enable I2S TX failed");
    return ESP_OK;
}

static esp_err_t init_codec(void)
{
    i2c_master_bus_handle_t i2c_bus = lvgl_adapter_get_i2c_bus();
    if(i2c_bus == NULL) {
        ESP_LOGE(TAG, "I2C bus is not ready");
        return ESP_ERR_INVALID_STATE;
    }

    audio_codec_i2c_cfg_t i2c_cfg = {
        .port = I2C_NUM_0,
        .addr = ES8311_CODEC_DEFAULT_ADDR,
        .bus_handle = i2c_bus,
    };
    const audio_codec_ctrl_if_t *ctrl_if = audio_codec_new_i2c_ctrl(&i2c_cfg);
    ESP_RETURN_ON_FALSE(ctrl_if != NULL, ESP_FAIL, TAG, "Create codec I2C control failed");

    audio_codec_i2s_cfg_t i2s_cfg = {
        .port = PLAYER_AUDIO_I2S_NUM,
        .rx_handle = NULL,
        .tx_handle = g_audio.tx_handle,
    };
    const audio_codec_data_if_t *data_if = audio_codec_new_i2s_data(&i2s_cfg);
    ESP_RETURN_ON_FALSE(data_if != NULL, ESP_FAIL, TAG, "Create codec I2S data failed");

    const audio_codec_gpio_if_t *gpio_if = audio_codec_new_gpio();
    ESP_RETURN_ON_FALSE(gpio_if != NULL, ESP_FAIL, TAG, "Create codec GPIO interface failed");

    es8311_codec_cfg_t es8311_cfg = {
        .ctrl_if = ctrl_if,
        .gpio_if = gpio_if,
        .codec_mode = ESP_CODEC_DEV_WORK_MODE_DAC,
        .pa_pin = PLAYER_AUDIO_PA_CTRL,
        .pa_reverted = false,
        .master_mode = false,
        .use_mclk = true,
        .hw_gain = {
            .pa_voltage = 5.0,
            .codec_dac_voltage = 3.3,
        },
        .mclk_div = PLAYER_AUDIO_MCLK_MULTIPLE,
    };
    const audio_codec_if_t *codec_if = es8311_codec_new(&es8311_cfg);
    ESP_RETURN_ON_FALSE(codec_if != NULL, ESP_FAIL, TAG, "Create ES8311 interface failed");

    esp_codec_dev_cfg_t dev_cfg = {
        .dev_type = ESP_CODEC_DEV_TYPE_OUT,
        .codec_if = codec_if,
        .data_if = data_if,
    };
    g_audio.codec_handle = esp_codec_dev_new(&dev_cfg);
    ESP_RETURN_ON_FALSE(g_audio.codec_handle != NULL, ESP_FAIL, TAG, "Create codec device failed");

    esp_codec_dev_sample_info_t sample_cfg = {
        .bits_per_sample = I2S_DATA_BIT_WIDTH_16BIT,
        .channel = PLAYER_AUDIO_I2S_CHANNELS,
        .channel_mask = 0x03,
        .sample_rate = PLAYER_AUDIO_SAMPLE_RATE,
        .mclk_multiple = PLAYER_AUDIO_MCLK_MULTIPLE,
    };
    int ret = esp_codec_dev_open(g_audio.codec_handle, &sample_cfg);
    ESP_RETURN_ON_FALSE(ret == ESP_CODEC_DEV_OK, ESP_FAIL, TAG, "Open codec device failed: %d", ret);

    player_audio_set_volume(g_audio.volume);
    ESP_LOGI(TAG, "ES8311 codec ready");
    return ESP_OK;
}

static void audio_task(void *arg)
{
    (void)arg;

    int16_t *mono_buf = malloc(PLAYER_AUDIO_READ_SIZE);
    int16_t *stereo_buf = malloc(PLAYER_AUDIO_STEREO_BUF_SIZE);
    if(mono_buf == NULL || stereo_buf == NULL) {
        ESP_LOGE(TAG, "No memory for audio buffer");
        free(mono_buf);
        free(stereo_buf);
        vTaskDelete(NULL);
        return;
    }

    while(1) {
        xSemaphoreTake(g_audio.lock, portMAX_DELAY);
        if(!g_audio.playing || g_audio.file == NULL) {
            xSemaphoreGive(g_audio.lock);
            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }

        size_t read_size = fread(mono_buf, 1, PLAYER_AUDIO_READ_SIZE, g_audio.file);
        read_size -= read_size % PLAYER_AUDIO_SAMPLE_SIZE;
        if(read_size == 0) {
            g_audio.playing = false;
            xSemaphoreGive(g_audio.lock);
            continue;
        }

        g_audio.position += (uint32_t)read_size;
        if(g_audio.position >= g_audio.data_size) {
            g_audio.position = g_audio.data_size;
        }
        xSemaphoreGive(g_audio.lock);

        size_t sample_count = read_size / PLAYER_AUDIO_SAMPLE_SIZE;
        for(size_t i = 0; i < sample_count; i++) {
            stereo_buf[i * 2] = mono_buf[i];
            stereo_buf[i * 2 + 1] = mono_buf[i];
        }

        int ret = esp_codec_dev_write(g_audio.codec_handle, stereo_buf, (int)(sample_count * PLAYER_AUDIO_SAMPLE_SIZE * PLAYER_AUDIO_I2S_CHANNELS));
        if(ret != ESP_CODEC_DEV_OK) {
            ESP_LOGW(TAG, "Write audio failed: %d", ret);
            vTaskDelay(pdMS_TO_TICKS(20));
        }
    }
}

static void close_file_locked(void)
{
    if(g_audio.file != NULL) {
        fclose(g_audio.file);
        g_audio.file = NULL;
    }
    g_audio.data_size = 0;
    g_audio.position = 0;
    g_audio.playing = false;
}
