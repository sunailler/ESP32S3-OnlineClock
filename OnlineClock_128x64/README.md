# OnlineClock_128x64 —— 纯在线时钟（ESP32-S3-N16R8 + 128×64 P2.5）

无热点、无配网网页、无 WebServer。开机直连路由器，SNTP 校时后靠板载 RTC 走时，每秒重画一整帧。

## 一、烧录参数（必须一致）

| 项 | 值 |
|---|---|
| 开发板 | ESP32S3 Dev Module |
| Flash Size | 16MB (128Mb) |
| PSRAM | **OPI PSRAM** |
| Partition | 想传图片背景选 **16M Flash (3MB APP/9.9MB FATFS)**；不用图片可选 Huge APP |
| Upload Speed | 921600 |
| 端口 | CH343P 那个口 |

## 二、目录放法

```
OnlineClock_128x64/
├── OnlineClock_128x64.ino
├── make_bg_rgb565.py        # 图片转 bg.rgb565 的脚本
└── data/                     # 上传 LittleFS 时放 bg.rgb565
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

## 四、图片背景怎么做

### 1. 转换（电脑上）

```bash
pip install Pillow
python3 make_bg_rgb565.py 你的图.jpg  ./data/bg.rgb565
```

- 规格：128×64，RGB565，每像素 2 字节，**正好 16384 字节**
- 脚本自动缩放；图太小会模糊，建议原图宽度 ≥256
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

## 五、三个关键参数（定了别乱改）

```cpp
#define BRIGHTNESS  32   // 低于 24 在 1/32 扫屏上会明显"看着在闪"
mxconfig.i2sspeed = HUB75_I2S_CFG::HZ_10M;
mxconfig.min_refresh_rate = 60;   // 绝对不能填 0
```

`min_refresh_rate = 0` 会让库算出异常像素时钟 → 黑屏或乱闪。

## 六、排查

**屏幕黑的**
- PSRAM 选错成 QSPI/未启用 → 换 OPI PSRAM
- 亮度宏被改成很低的数 → 先回 32
- `min_refresh_rate` 被改成 0 → 回 60

**一直停在 `JOIN WIFI`**
- 路由器是 5G 专用 SSID：ESP32-S3 只支持 2.4G，开个 2.4G 频段
- 密码错：别多空格
- 中文 SSID 编译乱码：用文件里注释掉的 UTF-8 转义写法

**连上但一直 `SYNC NTP`**
- 路由器/光猫拦 UDP 123：工程每 60 秒自动重开一次 SNTP
- 可把 `configTzTime(...)` 里的服务器换成路由器地址

**画面闪**
- 先把 `BRIGHTNESS` 调到 32～40（低亮度=低占空比，肉眼放大抖动）
- 仍闪：`i2sspeed` 降到 `HZ_8M`，或 `clkphase` 改 `true`
- 别开单缓冲：单缓冲下整帧重画必然每秒黑一下
