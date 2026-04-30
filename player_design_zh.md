# ESP32-C3 音乐播放器实现说明

## 概述

本项目参考 `/home/orionxer/lvgl/lv_port_pc_vscode/src/player_ui`，在 ESP-IDF + LVGL 工程中实现了一个用于 `320x240` 横屏显示的极简音乐播放器界面。

界面分为左右两个区域：

- 左侧区域：可滑动歌曲列表和固定音量入口按钮。
- 右侧区域：当前歌曲信息、播放进度控制、时间显示和播放控制按钮。

实现代码位于 `components/ui/player_ui/`，并通过 `components/ui/CMakeLists.txt` 接入现有 `ui` 组件。

## 屏幕与布局

- 屏幕尺寸：`320x240`。
- 左侧区域宽度：`128`。
- 右侧区域宽度：`192`。
- 整体采用深色、克制的播放器风格。
- 为适配当前 ESP32-C3 工程，字体使用 sdkconfig 中已启用的 LVGL 内置字体：
  - `lv_font_montserrat_12`
  - `lv_font_montserrat_14`
  - `lv_font_montserrat_20`

参考工程中使用的 `lv_font_montserrat_16` 和 `lv_font_montserrat_18` 在当前 sdkconfig 中未启用，因此本工程没有依赖这两个字体，避免额外修改字体配置。

## 左侧歌曲列表

左侧区域上方是歌曲列表，下方是固定音量按钮。

- 歌曲数量：`8`。
- 每一行只显示歌曲名称。
- 左侧列表不显示歌手名称。
- 单行尺寸：`96x34`。
- 行间距：`38px`。
- 歌曲名字体：`lv_font_montserrat_14`。
- 当前选中歌曲使用更亮的背景色。
- 歌曲列表支持纵向滑动，隐藏滚动条。

从右侧上一首/下一首按钮切歌时，左侧列表会自动滚动，让当前选中歌曲进入可见范围：

```c
lv_obj_scroll_to_view(g_player_ui.song_buttons[g_player_ui.current_song], LV_ANIM_ON);
```

## 右侧播放器区域

右侧区域显示：

- 当前歌曲名称。
- 当前歌手名称。
- 播放进度滑动条。
- 已播放时间。
- 剩余时间。
- 上一首、播放/暂停、下一首按钮。

歌曲数据来自本地 `g_songs` 数组：

- `title`：歌曲名称。
- `artist`：歌手名称。
- `duration_sec`：歌曲时长，单位为秒。

切换当前歌曲时，通过 `update_song_view()` 统一刷新右侧信息和左侧选中态。

## 播放进度条

播放进度使用 `lv_slider`，因此可以支持触控拖动。

- 尺寸：`148x13`。
- 隐藏 knob 圆点。
- 滑动条加粗，方便触控。
- 拖动时实时更新已播放时间和剩余时间。
- 松开后提交新的播放进度到 `progress_sec`。
- 用户拖动期间，定时器不会抢占进度更新。

关键事件：

- `LV_EVENT_PRESSED`：进入拖动状态。
- `LV_EVENT_VALUE_CHANGED`：预览时间显示。
- `LV_EVENT_RELEASED` / `LV_EVENT_PRESS_LOST`：提交新的播放进度。

## 播放控制按钮

右侧底部有三个白色圆形按钮：

- 上一首。
- 播放/暂停。
- 下一首。

按钮图标使用 LVGL 内置 symbol 字体。

交互行为：

- 播放/暂停按钮切换 `playing` 状态。
- 上一首从第一首继续切换时，会循环到最后一首。
- 下一首从最后一首继续切换时，会循环到第一首。
- 上一首/下一首会将播放进度重置为 `0`。
- 上一首/下一首会刷新右侧歌曲信息和左侧选中高亮。

## 音量入口按钮

左下角音量控制按钮是一个固定的白色圆形按钮。

- 尺寸：`42x42`。
- 图标：`LV_SYMBOL_VOLUME_MAX`。
- 点击后打开音量弹窗。

该按钮固定在左侧底部，不跟随歌曲列表滚动。

## 音量弹窗

点击左下角音量按钮后显示音量弹窗。

弹窗行为：

- 使用全屏半透明遮罩。
- 弹窗居中显示。
- 点击弹窗外部区域关闭弹窗。
- 点击弹窗内部不会关闭弹窗。

弹窗内容：

- 当前音量百分比。
- 横向音量滑动条。
- 白色音量图标。

弹窗尺寸：`190x132`。

## 音量滑动条

音量控制使用 `lv_slider`。

- 范围：`0-100`。
- 尺寸：`150x18`。
- 隐藏 knob 圆点。
- 滑动条加粗，方便触控。
- 在 `LV_EVENT_VALUE_CHANGED` 中更新百分比和音量图标。

## 音量图标

音量弹窗下方显示音量图标。

音量图标分为三档：

- `0%`：`LV_SYMBOL_MUTE`
- `1-50%`：`LV_SYMBOL_VOLUME_MID`
- `51-100%`：`LV_SYMBOL_VOLUME_MAX`

图标 label 使用固定尺寸和位置，音量变化时只更新图标文本，减少不同 symbol 宽度变化造成的视觉跳动。

## 构建接入

播放器模块采用独立目录组织：

- `components/ui/player_ui/player_ui.c`
- `components/ui/player_ui/player_ui.h`

`components/ui/CMakeLists.txt` 中添加播放器源码和 include 目录：

```cmake
idf_component_register(
    SRCS "ui.c" "watch_ui/watch_ui.c" "player_ui/player_ui.c" ${BEKEN_GENERATOR_SOURCES}
    INCLUDE_DIRS "include" "watch_ui" "player_ui" ${BEKEN_GENERATOR_INCLUDE_DIRS}
    REQUIRES lvgl
)
```

`main/main.c` 中加载播放器 UI：

```c
#include "player_ui.h"

player_ui_init();
```

原有 `watch_ui` 代码仍保留在工程中，只是当前启动入口切换为播放器界面。

## ESP-IDF 验证

本工程要求所有 `idf.py` 命令都在 tmux 会话内执行，并先激活 IDF 环境：

```sh
source ~/.espressif/tools/activate_idf_v5.5.3.sh
```

首次验证时已确认 target：

```sh
grep -rn TARGET sdkconfig
```

结果为：

```text
CONFIG_IDF_TARGET="esp32c3"
CONFIG_IDF_TARGET_ESP32C3=y
```

随后在 tmux 会话内执行：

```sh
idf.py build
```

构建结果：

- 构建通过。
- 生成固件：`build/lvgl_adapter_demo.bin`。
- 固件大小：`0xa4220`。
- factory 分区剩余：约 `36%`。

构建过程中存在 Beken 自动生成页面中的未使用变量 warning，属于既有生成代码警告，与播放器模块无关。

## 当前限制

- 当前实现是 UI 和交互模拟，不包含真实音频解码或 I2S 播放。
- 播放进度由 `lv_timer` 每秒递增模拟。
- 音量值仅保存在 UI 状态中，尚未绑定真实音频输出增益。
- 歌曲列表为本地静态数组，尚未接入文件系统或媒体扫描。

