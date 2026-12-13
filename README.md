# 纯在线时钟（ESP32-S3 + 128×64 P2.5 HUB75E）

一块 128×64 的 P2.5 室内全彩 LED 屏，配 ESP32-S3-N16R8，开机自动连 WiFi、SNTP 校时，然后自己走时。四个表盘：七段数字钟、指针钟、星空背景、图片背景，GPIO14 按键切换。

## 仓库内容

| 目录 | 说明 |
|---|---|
| `OnlineClock_128x64/` | **主线工程**：纯 STA 联网 + 4 表盘 + 图片背景 + 射频关闭 |
| `PanelTest128x64/` | 静态测试草图：验证屏能不能稳定点亮（最小依赖） |
| `PanelTest128x64_WiFi/` | 带 WiFi 的双缓冲测试：用来对比"联网前后会不会闪" |
| `docs/` | 128×64 适配改动清单、抗闪改动说明 |
| `WuyongLab_ESP32S3_PixelClock_v1_0/` | 原「像素时钟」工作室工程说明（源码未上传，原因见目录内 README） |

## 硬件

- 开发板：泰斯凯/智赞 ESP32-S3-N16R8（16MB Flash + 8MB OPI PSRAM），CH343P 串口
- 屏：P2.5-12864-2121-32S-V3.4A，128×64 点，1/32 扫，ICN2012 行驱 + ICN2037 列驱
- 按键：GPIO14 → GND（内部上拉）

### 引脚

```
R1=4  G1=5  B1=6  R2=7  G2=15  B2=16
A=17  B=18  C=8  D=9  E=10
CLK=11  LAT=12  OE=13
```

## 烧录

Arduino IDE，板型 `ESP32S3 Dev Module`，Flash 16MB，**PSRAM 选 OPI PSRAM**，Upload Speed 921600。

> 仓库里的 WiFi 名和密码是 `YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD` 占位符，烧之前改成自己的（只能连 2.4G）。

## 踩过的三条硬规则

```cpp
mxconfig.min_refresh_rate = 60;   // 绝对不能填 0
mxconfig.double_buff      = true; // 双缓冲下每帧必须整幅重画
#define BRIGHTNESS 32             // 低于 24 会明显看到抖动
```

详细的烧录参数、表盘说明、图片背景制作、排查表都在 `OnlineClock_128x64/README.md`。

## 许可证

个人项目，随意参考。
