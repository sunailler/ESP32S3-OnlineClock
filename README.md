# 纯在线时钟（ESP32-S3 + 128×64 P2.5 HUB75E）

一块 128×64 的 P2.5 室内全彩 LED 屏，配 ESP32-S3-N16R8，开机自动连 WiFi、SNTP 校时，然后自己走时。四个表盘：七段数字钟、指针钟、星空背景、图片背景，GPIO14 按键切换。

## 仓库内容

| 目录 | 说明 |
|---|---|
| `WuyongLab_ESP32S3_PixelClock_v1_0/` | **功能最全的版本**：原 WuyongLab/Clockwise 工程 128×64 移植，保留全部原表盘，新增网页传静态图、GIF 动图、TXT 小说滚动 |
| `OnlineClock_128x64/` | 自研主线工程：纯 STA 联网 + 4 表盘 + 图片背景 + 射频关闭 |
| `PanelTest128x64/` | 静态测试草图：验证屏能不能稳定点亮（最小依赖） |
| `PanelTest128x64_WiFi/` | 带 WiFi 的双缓冲测试：用来对比"联网前后会不会闪" |
| `docs/` | 128×64 适配改动清单、抗闪改动说明 |

## 硬件

- 开发板：泰斯凯/智赞 ESP32-S3-N16R8（16MB Flash + 8MB OPI PSRAM），CH343P 串口
- 屏：P2.5-12864-2121-32S-V3.4A，128×64 点，1/32 扫，ICN2012 行驱 + ICN2037 列驱
- 按键：GPIO14 → GND（内部上拉）
- 供电：5V/2A 以上，**不要用电脑 USB 口**（WiFi 发射瞬间掉压会 brownout 重启，表现就是屏闪、乱跳）

### 引脚

```
R1=4  G1=5  B1=6  R2=7  G2=15  B2=16
A=17  B=18  C=8  D=9  E=10
CLK=11  LAT=12  OE=13
```

## 烧录

Arduino IDE，板型 `ESP32S3 Dev Module`，Flash 16MB，**PSRAM 选 OPI PSRAM**，Upload Speed 921600。

> 仓库里的 WiFi 名和密码是 `YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD` 占位符，烧之前改成自己的（只能连 2.4G）。

## WuyongLab 完整版（10 个表盘）

`WuyongLab_ESP32S3_PixelClock_v1_0/` 保留原工程全部表盘
（数字钟 / 指针 / 彩点 / Mario / Pokemon 图片轮播 / 像素画板 / 自定义时钟），另加两个新表盘：

- **动图**：浏览器把 GIF 拆帧 → 缩成 128×64 → RGB565 打包上传到 `/anim0~2.bin`；屏上不解码，每帧 `seek(8+n×16384)` 读 16KB 直接上屏，不占 PSRAM
- **TXT 小说**：8 字一行、4 行一屏，逐行上滚；自动识别 UTF-8 / GBK；上限 2MB；每 60 秒记一次阅读位置，断电续读

![小说表盘](docs/novel_preview_128x64.png)

仍需自备原工程的 `gfx/` 资产头文件（Mario / Pokemon 素材头文件），详见该目录 README。

## 踩过的三条硬规则

```cpp
mxconfig.min_refresh_rate = 60;   // 绝对不能填 0
mxconfig.double_buff      = true; // 双缓冲下每帧必须整幅重画
#define BRIGHTNESS 32             // 低于 24 会明显看到抖动
```

详细的烧录参数、表盘说明、图片背景制作、排查表都在 `OnlineClock_128x64/README.md`。

## 许可证

个人项目，随意参考。
