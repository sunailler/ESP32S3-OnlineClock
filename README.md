# 128×64 像素时钟（ESP32-S3 + P2.5 HUB75E）

一块 128×64 的 P2.5 室内全彩 LED 屏 + ESP32-S3-N16R8，开机连 WiFi、SNTP 校时，自己走时；10 个表盘可在屏上按键或网页/手机切换，支持传图片、GIF 动图、TXT 小说滚动，以及 OTA 在线升级。

![小说表盘](docs/novel_preview_128x64.png)

## 表盘

| # | 表盘 | 说明 |
|---|---|---|
| 0 | 数字钟 | 七段字 + 日期/星期/秒 + 进度条 |
| 1 | 指针钟 | 表盘刻度 + 时分秒针 |
| 2 | 彩点 | 星空/抽象背景 |
| 3 | Mario | 逐帧动画资产 |
| 4 | Pokemon | 逐帧动画资产 |
| 5 | 图片轮播 | 网页传 8 张静态图，按设定间隔轮播 |
| 6 | 像素画板 | 网页上画，提交到屏 |
| 7 | 自定义时钟 | 自定义背景 + 精灵 + 效果参数 |
| 8 | 动图 | 3 个槽，每条最多 40 帧 |
| 9 | TXT 小说 | 8 字一行、4 行一屏，逐行上滚，断点续读 |

## 仓库内容

| 目录 | 说明 |
|---|---|
| `WuyongLab_ESP32S3_PixelClock_v1_0/` | **主线固件**：原 WuyongLab/Clockwise 工程 128×64 移植版，10 个表盘 + 动图 + 小说 + OTA |
| `firmware/` | OTA 发版目录：`version.txt` 写版本号，`PixelClock_<版本>.bin` 放固件 |
| `android-app/` | 安卓遥控 App v1.1.0（Kotlin，零第三方依赖）：设备状态 / 128×64 画板 / 图片与动图 / 小说 / OTA |
| `tools/partition-scheme/` | 16MB 自定义分区表 + Windows 一键脚本（解决 "Sketch too big"） |
| `OnlineClock_128x64/` | 早期自研工程：纯 STA 联网 + 4 表盘 |
| `PanelTest128x64/` | 最小依赖点屏测试，用来验证屏能不能稳定亮 |
| `PanelTest128x64_WiFi/` | 带 WiFi 的双缓冲对照测试，排查"联网后是否闪" |
| `docs/` | 128×64 适配改动清单、抗闪说明 |

## 硬件

- 开发板：ESP32-S3-N16R8（16MB Flash + 8MB **OPI PSRAM**），CH343P 串口
- 屏：P2.5-12864-2121-32S-V3.4A，128×64，1/32 扫，ICN2012 行驱 + ICN2037 列驱
- 按键：GPIO14 → GND（内部上拉）
- 供电：5V/2A 以上，**别用电脑 USB 口**。WiFi 发射瞬间掉压会 brownout 重启，表现就是屏闪、乱跳、网页闪断

### 引脚

```
R1=4  G1=5  B1=6  R2=7  G2=15  B2=16
A=17  B=18  C=8  D=9  E=10
CLK=11  LAT=12  OE=13
```

## 烧录（先看分区表这段）

Arduino IDE：板型 `ESP32S3 Dev Module`、Flash `16MB`、PSRAM `OPI PSRAM`、Upload Speed `921600`、USB CDC On Boot 关闭。

固件编出来约 **1.56MB**（core 3.x 比 2.x 大 30% 多），而默认分区方案只给 app **1.2MB**，会直接报：

```
Sketch uses 1565057 bytes (119%) of program storage space. Maximum is 1310720 bytes.
Sketch too big.
```

注意：**把 `partitions.csv` 放在 sketch 目录里是没用的**。core 的 `platform.txt` 确实会把它拷进 build 目录生成 `partitions.bin`，但"Sketch too big"这道闸门看的是 `boards.txt` 里的 `upload.maximum_size`，两者独立。所以必须在 `boards.txt` 里注册一个带 `maximum_size=4194304` 的方案。

### 一键（Windows）

双击 `tools/partition-scheme/install-partition.bat`，然后重启 IDE，Partition Scheme 选 `16M Flash - 4MB APP x2 / 8MB LittleFS`。编译输出应变成 `Maximum is 4194304 bytes`。

分区布局：

| 分区 | 偏移 | 大小 | 用途 |
|---|---|---|---|
| nvs | 0x9000 | 20KB | 设置 |
| otadata | 0xe000 | 8KB | OTA 启动标记 |
| app0 | 0x10000 | 4MB | 当前固件 |
| app1 | 0x410000 | 4MB | OTA 新固件 |
| spiffs | 0x810000 | 8MB | LittleFS：图片/动图/小说 |

首次烧这种分区表，LittleFS 会被格式化，之前传的素材要重传。升级 esp32 core 后菜单项会丢，需要重跑脚本。

## 第一次联网

源码里的 WiFi 是占位符：

```cpp
static const char *DEFAULT_WIFI_SSID = "YOUR_WIFI_SSID";
static const char *DEFAULT_WIFI_PASS = "YOUR_WIFI_PASSWORD";
#define FORCE_HOME_WIFI 0   // 1 = 每次开机都强制用上面这组，忽略网页里存的
```

ESP32-S3 只支持 2.4G。连不上时固件会自己开热点兜底：SSID `led`、密码 `12345678`、地址 `http://192.168.4.1`，在里面重填凭据即可。注意**一旦连上路由器，这个热点就会关掉**，此时 `192.168.4.1` 是打不开的，要用屏上显示的新 IP。

串口 115200 会打印诊断，连不上时可直接看出原因：

```
[WiFi] status=1 (NO_SSID_AVAIL 扫不到这个 SSID)
[WARN] 15 秒没连上，开始扫描诊断
[WiFi] 扫描到 14 个热点
[WiFi] 扫描结果里没有 "cxwl"……
[OK] WiFi connected  IP=192.168.124.105  gw=192.168.124.1  rssi=-60 dBm  ch=6
```

状态码：1 扫不到 / 4 被拒或超时 / 6 密码错 / 5 连上又掉。加密值 `enc` 4=WPA2、5=WPA/WPA2、7·8=WPA3（WPA3-only 会握手失败，路由器改 WPA2-PSK）。

## 网页与 OTA

设备上跑一个 `WebServer`，浏览器打开屏上的 IP 就能用：传静态图（8 槽）、传 GIF（3 槽，手机端拆帧成 RGB565）、传 TXT（UTF-8/GBK 自动识别，上限 2MB）、切表盘、调亮度与轮播速度、改 WiFi。

OTA 有三个入口：

- 网页传 `.bin`（最稳）
- `GET /api/ota/check` 读 `firmware/version.txt`，`POST /api/ota/pull` 下载 `firmware/PixelClock_<版本>.bin`
- 翻车了就用 USB 线重烧

发版就把新 `.bin` 和 `version.txt` 一起提交到 `firmware/`。

## 手机 App

`android-app/` 是配套的安卓遥控台，v1.1.0 重写成 Kotlin + 平台 View、零第三方依赖：设备状态与表盘切换、128×64 画板（可边画边推）、图片 8 槽与 GIF 动图 3 槽、TXT 小说与播放控制、OTA 与重启。

交互结构参考 `WuyongLab/Naodong-Clock`，但协议按本项目固件重写：那个仓库只有 64×64 固件与 Platform API 1.12，且 README 里提到的 `01_APP/` 并未提交，没有可直接复用的 App 源码。对照表见 `android-app/README.md`。

## 踩过的坑

1. **Arduino IDE 会自动插函数原型**，插在"第一个函数定义"之前。所以任何函数都不能写在结构体定义上面，否则会 `'CustomClockConfig' was not declared`。
2. **core 3.x 把 `HTTPClient::begin` 的参数从 `Client&` 改成了 `NetworkClient&`**。用 `PixelNetClient` 别名按版本切换，别用函数模板——模板生成的自动原型不带 `template` 那行，反而编不过。
3. **别把 `min_refresh_rate` 填 0**（黑屏）、**别关双缓冲**（必闪）、**亮度别低于 24**（1/32 扫占空比太低，肉眼看就是抖）。
4. **`esp_core_dump_flash: No core dump partition found!`** 是自定义分区表没留 coredump 区的正常提示，不影响使用。

## 已知问题

- 安卓 App 没有 mDNS 自动发现，只能手填 IP；路由器重启换了地址要重填。
- 动图只吃 GIF，动态 WebP 会在拆帧阶段报错。
- 小说单本 2MB 上限，超出请分卷。

## 许可证

个人项目，随意参考。