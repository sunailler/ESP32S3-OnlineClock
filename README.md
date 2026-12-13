# ESP32-S3 OnlineClock — 128×64 HUB75E 像素时钟

用 **ESP32-S3-N16R8**（16MB Flash + 8MB OPI PSRAM）驱动 **128×64 室内 P2.5 HUB75E** 屏，做一个开机直连路由器、SNTP 对时的在线时钟。

屏型号：`P2.5-12864-2121-32S-V3.4A`，SMD2121，1/32 扫，行驱 ICN2012 + 列驱 ICN2037（双锁存，无需 FM6126A 初始化）。

## 工程目录

| 目录 | 用途 |
|---|---|
| `OnlineClock_128x64/` | **主工程**。纯 STA 直连、无热点无网页服务，4 个表盘 |
| `PanelTest128x64/` | 静态画面测试，验证屏体本身与扫描参数 |
| `PanelTest128x64_WiFi/` | 双缓冲 + 周期重绘 + 可选热点对照测试 |
| `WuyongLab_ESP32S3_PixelClock_v1_0/` | 原始 PixelClock 工程移植到 128×64 的版本（见下方说明，本仓库只放说明文件） |
| `docs/` | 适配与抗闪改动清单 |

## 快速开始

1. Arduino IDE 2.x，板型选 **ESP32S3 Dev Module**
2. Flash Size = **16MB**，PSRAM = **OPI PSRAM**（选错起不来）
3. Partition = `16M Flash (3MB APP/9.9MB FATFS)`
4. Upload Speed = 921600
5. 把 `OnlineClock_128x64.ino` 里的 `WIFI_SSID` / `WIFI_PASS` 改成你自己的 2.4GHz 网络

> 仓库里的 WiFi 名和密码是占位符 `YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD`，必须改。

## 主工程功能

- 四个表盘，GPIO14 短按循环：数字钟 / 指针钟 / 星空背景 / 图片背景
- 长按 1 秒：调出 IP 页 5 秒
- 断网不影响走时（RTC 续走），右上角状态点：绿=在线，橙=离线
- 复位诊断：`RTC_DATA_ATTR` 启动计数 + `esp_reset_reason`，屏上 / 串口都能看

## 引脚（已实测点亮）

```
R1=4  G1=5  B1=6   R2=7  G2=15 B2=16
A=17  B=18  C=8    D=9   E=10
CLK=11  LAT=12  OE=13      按键=14 (INPUT_PULLUP, 另一端接 GND)
```

## 三条硬规则（踩过的坑）

```cpp
#define BRIGHTNESS  32                  // 低于 24，1/32 扫的低占空比会肉眼可见抖动
mxconfig.i2sspeed = HUB75_I2S_CFG::HZ_10M;
mxconfig.min_reset_rate = 60;           // 实为 min_refresh_rate，见下方说明
mxconfig.double_buff = true;            // 单缓冲整帧重画必然每秒黑一下
```

- 真实参数名是 `mxconfig.min_refresh_rate = 60;`，**绝对不能填 0**，0 会算出异常像素时钟 → 黑屏/乱闪。
- 双缓冲下每帧必须把 **整幅画面** 画进后备缓冲，不能"静态部分只画一次"，否则前后缓冲交替出黑屏。

## 图片背景

`OnlineClock_128x64/make_bg_rgb565.py` 把任意图片转成 128×64、RGB565、16384 字节的 `bg.rgb565`，用 **ESP32 LittleFS Data Upload** 传到板子文件系统，第四个表盘就会以它为底图。

没有该文件时自动用深蓝渐变兜底，不会黑屏。

## WuyongLab 原工程说明

这个目录下只放了说明文件，源码（约 100 KB 的单文件草图 + 56 KB 的 `web_ui.h`）没有上传，原因：

- 它必须配合原项目的 `gfx/` 资产头文件（`gfx/assets.h`、`gfx/Super_Mario_Bros__24pt7b.h`、`gfx/cf0x06_assets.h`、`gfx/PKMN_RBYGSC4pt7b.h`）以及 `project_identity.h/.cpp`、`integrity_guard.h` 才能编译，这些文件不在仓库内，单独拉下来也编不过。
- 单文件体量太大，不适合塞在仓库根目录。

它的实际改动已全部记录在 `docs/` 下两份文档里。如果确实需要归档源码，在本地把 `WuyongLab_ESP32S3_PixelClock_v1_0.ino` 和 `web_ui.h` 放进这个目录后 `git add / commit / push` 即可。

## License

个人项目，代码可自由参考。第三方库版权归原作者。
