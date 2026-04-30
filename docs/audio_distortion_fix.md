# 音频破音修复记录

## 现象
PCM 播放时持续破音/杂音，PCM 文件本身经 ffplay 验证无问题。

## 根因

`esp_codec_dev_open()` 内部调用 `_i2s_data_set_fmt()` → `set_drv_fs()` 会通过 `i2s_channel_reconfig_std_slot()` 和 `i2s_channel_reconfig_std_clock()` **完全覆盖**之前 `init_i2s()` 中的 I2S 配置。

关键：`esp_codec_dev_sample_info_t.mclk_multiple` 字段为 0 时默认使用 256，而 ES8311 codec 的 `mclk_div` 配置为 384。MCLK 不匹配导致 ES8311 coeff_div 选错，时钟失锁 → 持续破音。

```
init_i2s()         → mclk_multiple = 384  ✓
esp_codec_dev_open() → mclk_multiple = 0 → default 256  ✗  (覆盖)
```

## 修复

`esp_codec_dev_sample_info_t` 中显式设置 `mclk_multiple = 384`：

```c
esp_codec_dev_sample_info_t sample_cfg = {
    .bits_per_sample = I2S_DATA_BIT_WIDTH_16BIT,
    .channel = 2,
    .channel_mask = 0x03,
    .sample_rate = 16000,
    .mclk_multiple = 384,  // ← 关键：防止 esp_codec_dev 覆盖为默认 256
};
```

## 同时应用的优化（非根因）

- I2S 从 mono slot 改为 stereo frame（mono→stereo 逐样本复制）
- DMA buffer 增大：`dma_desc_num=12`, `dma_frame_num=480`
- 读缓冲区：2048→4096 bytes
- audio_task 优先级：5→7
