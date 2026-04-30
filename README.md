# LVGL Adapter Demo

## 硬件
[【立创·实战派ESP32-C3】开发板官网链接](https://wiki.lckfb.com/zh-hans/szpi-esp32c3/)

| 模块 | 型号 | 说明 |
| --- | --- | --- |
| 主控芯片 | ESP32-C3 | 低功耗 RISC-V 单核处理器，主频 160MHz，SRAM 400kB，2.4GHz Wi-Fi（802.11 b/g/n），Bluetooth 5（LE） |
| flash 芯片 | MX25L6433FM2I-08G | 8MB 容量 |
| 显示屏 | ST7789 | 2.0 寸，IPS 全视角，分辨率 240x320，SPI 接口 |
| 触摸屏 | FT6336 | 电容触摸，I2C 接口 |
| 姿态传感器 | QMI8658C | 三轴加速度 + 三轴陀螺仪，I2C 接口 |
| 地磁传感器 | QMC5883L | 三轴地磁，I2C 接口 |
| 温湿度传感器 | GXHTC3 | 精度：湿度 ±3%RH，温度 ±0.3°C，I2C 接口 |
| 音频编解码芯片 | ES8311 | ADC + DAC，I2S 音频接口，I2C 控制接口 |
| 音频功放芯片 | NS4150B | 3W 单声道 D 类音频放大器 |
| 麦克风 | ZTS6216 | 模拟输出 |
| 喇叭 | DB1811AB50 | 1811 音腔喇叭，1W |
| USB 转串口芯片 | CH343P | 波特率最大 6Mbps |
| Type-C 接口 | - | 用于供电、程序下载、程序调试 |
| GH1.25 接口 | - | 外拓传感器接口，可为外部传感器提供 5V 和 3.3V，含 USB、GPIO、CAN、UART |
| 按键 | - | 一个复位按键，一个用户自定义按键 |

## 软件环境
- ESP-IDF v5.5.3
- LVGL v9.x
等待补充其他组件信息

## 快速开始
### 克隆仓库
```sh
git clone https://github.com/Orionxer/esp32c3_lvgl_adapter
```

### 激活环境
```sh
source ~/.espressif/tools/activate_idf_v5.5.3.sh
```

### 编译烧录监控
```sh
idf.py build && idf.py -b 3000000 flash && idf.py monitor
```

## 目标
- [x] 添加组件 `espressif/esp_lvgl_adapter`
- [x] 驱动屏幕
- [x] 驱动触摸
- [x] 移植LVGL
- [x] 优化LVGL帧数
- [ ] 旋转90度的时候，画面撕裂较严重，且能看到明显的刷新痕迹（刷新方向为对角线）

## 其他优化
- [x] 劳力士表盘(切换分支)
- [ ] 播放gif动画，[官方例程](https://wiki.lckfb.com/zh-hans/szpi-esp32c3/beginner/comprehensive-routines.html#_17-2-1-%E5%BC%80%E6%9C%BAlogo%E5%88%B6%E4%BD%9C)
- [ ] 圆弧进度条
- [x] 音乐播放器(切换分支) music_player
- [ ] 播放MP4(切换分支)
  

## 参考链接
- [乐鑫官方教程 - ESP LVGL ADAPTER](https://docs.espressif.com/projects/esp-iot-solution/zh_CN/latest/display/tools/esp_lvgl_adapter.html)