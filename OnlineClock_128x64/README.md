# OnlineClock_128x64 —— 纯在线时钟（ESP32-S3-N16R8 + 128×64 P2.5）

无热点、无配网网页、无 WebServer。开机直连 2.4G 路由器 `cxwl`（纯英文名，避开中文 SSID 的编码坑），SNTP 校时后靠板载 RTC 走时，每秒重画一整帧。

> 仓库里的 `WIFI_SSID` / `WIFI_PASS` 是占位符，烧录前改成自己的。

## 一、烧录参数（必须一致）

| 项 | 值 |
|---|---|
| 开发板 | ESP32S3 Dev Module |
| Flash Size | 16MB (128Mb) |
| PSRAM | **OPI PSRAM** |
| Partition | 想传图片背景选 **16M Flash (3MB APP/9.9MB FATFS)**；不用图片可选 Huge APP |
| Upload Speed | 921600 |
| 端口 | CH343P 那个口 |
| USB CDC On Boot | Disabled（否则串口只剩 ROM 那几行） |

## 二、目录放法

```
OnlineClock_128x64/
├── OnlineClock_128x64.ino
├── make_bg_rgb565.py        # 图片转 bg.rgb565 的脚本
├── data/                     # 示例 bg.rgb565（渐变色），可直接上传测试，换图覆盖即可
    └── bg.rgb565
```

## 三、四个表盘（GPIO14 短按循环切换）

| 序号 | 表盘 | 说明 |
|---|---|---|
| 0 | 数字钟 | 七段大字 `HH:MM` + 日期 / 星期 / 秒 / 进度条 |
| 1 | 指针钟 | 12 刻度 + 时分秒针 |
| 2 | 星空背景 | 40 颗彩点，按秒换位置，中央叠 `HH:MM` |
| 3 | 图片背景 | LittleFS `bg.rgb565` 整幅铺底，中央叠 `HH:MM`；没有文件时用渐变兜底 |

长按按键 1 秒：跳出 IP 页 5 秒（看本机地址，手机浏览器输入用）。

## 四、射频关闭模式（治"不定时闪一下"）

`#define RF_OFF_AFTER_SYNC 1` 时：

1. 开机连 WiFi、SNTP 校时成功
2. 再等 20 秒（够你看完屏上的 IP 页），**彻底关掉 WiFi 射频** `WiFi.mode(WIFI_OFF)`
3. 之后只靠板载 RTC 走时，每 6 小时自动开一次射频重新校时，20 秒后再关

右上角状态点随之变色：蓝 = 低干扰模式（射频已关），绿 = 在线，橙 = 离线。

为什么要关：WiFi 每次收发都是一个几十毫安的电流尖峰，同时和 HUB75 的 I2S/DMA 抢 PSRAM 带宽。这两件事都不定时发生，表现出来就是"隔一会儿闪一下"。静态测试不闪、一联网就闪，基本就是它。

关掉射频后：

- 时间照走，精度取决于 RTC（一般每天几秒，6 小时校一次足够）
- 屏上 IP 仍然显示（缓存下来的），标了 `OFF` 说明射频已关
- 想改回常连：把宏改成 `0`

```cpp
#define RF_OFF_AFTER_SYNC 1     // 1=校时后关射频  0=常连
#define RF_RESYNC_HOURS   6     // 关射频后多久重新校时
```

## 五、图片背景怎么做

### 1. 转换（电脑上）

```bash
pip install Pillow
python3 make_bg_rgb565.py 你的图.jpg  ./data/bg.rgb565
```

- 规格：128×64，RGB565，每像素 2 字节，**正好 16384 字节**
- 脚本自动缩放 + 等比裁剪；图太小会模糊，建议原图宽度 ≥256
- 色彩是 RGB565（红 5 位 / 绿 6 位 / 蓝 5 位），高饱和颜色偏艳属正常

### 2. 上传 LittleFS

需要在 Arduino IDE 安装 **ESP32 LittleFS Data Upload** 工具（库管理器搜 `ESP32 LittleFS`），然后：

1. 把 `bg.rgb565` 放到 sketch 目录下的 `data/` 文件夹
2. 菜单「工具」→「ESP32 LittleFS Data Upload」
3. 上传完成后重新烧录主程序即可

> 注意：Partition 必须带 FATFS/LittleFS 分区（上面的 16M 方案可以）。如果选了纯 APP 分区，`data/` 传不进去，图片表盘会一直显示兜底渐变 + `NO bg.rgb565`。

### 3. 校验文件

上传后串口会打：
- `[BG] bg.rgb565 loaded` → 成功
- `[BG] bad size xxxx (expect 16384)` → 字节数不对，重新转
- `[BG] /bg.rgb565 not found` → 没传上去或路径不对

## 六、三个关键参数（定了别乱改）

```cpp
#define BRIGHTNESS  32   // 低于 24 在 1/32 扫屏上会明显"看着在闪"
mxconfig.i2sspeed = HUB75_I2S_CFG::HZ_10M;
mxconfig.min_refresh_rate = 60;   // 绝对不能填 0
```

`min_refresh_rate = 0` 会让库算出异常像素时钟 → 黑屏或乱闪。

## 七、排查

**屏幕黑的**
- PSRAM 选错成 QSPI/未启用 → 换 OPI PSRAM
- 亮度宏被改成很低的数 → 先回 32
- `min_refresh_rate` 被改成 0 → 回 60

**一直停在 `JOIN WIFI`**
- 看屏上第 4 行的 `W` 数字：`W1` 找不到 SSID / `W4` 密码错 / `W6` 反复掉线 / `W254` 射频已被主动关闭（正常）
- 路由器是 5G 专用 SSID：ESP32-S3 只支持 2.4G，开个 2.4G 频段
- SSID 用中文名：部分路由器以 GBK 广播，改用纯英文名
- 密码错：别多空格
- 信号弱：把 `USE_LOW_TX_POWER` 改 `0`，用满功率重烧

**连上但一直 `SYNC NTP`**
- 路由器/光猫拦 UDP 123：工程每 20 秒自动重连、重开 SNTP
- 可把 `configTzTime(...)` 里的服务器换成路由器地址

**画面在两个页面之间来回跳，或开机页的 `B` 数字一直变大**
- 这是**掉电复位**，不是显示问题：`RST` 那一栏会写 `BROWN`
- 屏不要从板子取 5V，单独 5V/≥3A，两路 GND 必须连在一起
- ESP 用独立 5V/2A 充电头 + 短粗 USB 线，别吃电脑 USB 口（限流 500mA）
- 板上 5V 输入端就近并 470µF 电解 + 0.1µF 陶瓷

**画面闪**
- 先把 `BRIGHTNESS` 调到 32～40（低亮度=低占空比，肉眼放大抖动）
- 仍闪：`i2sspeed` 降到 `HZ_8M`，或 `clkphase` 改 `true`
- 别开单缓冲：单缓冲下整帧重画必然每秒黑一下
