# PixelClock v1.1 抗闪补丁（4 处改动）

原文件名、原目录结构都不变，直接覆盖 `WuyongLab_ESP32S3_PixelClock_v1_0.ino` 即可编译（`gfx/`、`web_ui.h`、`project_identity.h`、`integrity_guard.h` 照旧放原位）。

## 改动 1：亮度下限钳位（最可能直接解决"看着在闪"）

旧版本可以把亮度存成 10（约 4% 占空比）。1/32 扫的屏每行只点亮极短时间，亮度越低占空比越低，人眼对亮度波动的敏感度被放大，观感就是整屏在抖。

- 新增 `MIN_BRIGHTNESS = 24`
- `loadSettings()`：从 NVS 读出的亮度低于 24 时强制抬到 24
- 网页下发亮度：`constrain(..., 24, 255)`，前端输入框 `min='24'`

也就是说，即使 NVS 里已经存了 10，刷完这版开机就是 24，不用手动改。

## 改动 2：NVS 没存 WiFi 时直接用家里路由器（不再开热点）

`DEFAULT_WIFI_SSID` / `DEFAULT_WIFI_PASS` 改成本地家用 2.4GHz 网络的名称与密码。

- 之前 NVS 是空的 → 开机必进 AP 热点模式（`led`），热点每秒发 10 个信标，还要跑强制门户 DNS
- 现在 NVS 为空 → 直接走 STA 连路由器，网页用路由器分配的 IP 访问（串口会打印）
- 连不上（15 s 超时）→ 仍然自动回落到 AP 热点 `led` / 12345678 / 192.168.4.1，功能不变

想每次都强制用家里这组（忽略网页里存的其它网络）：把 `#define FORCE_HOME_WIFI 0` 改成 `1`。

## 改动 3：降射频功率 + STA 开 modem sleep

- `WiFi.setTxPower(WIFI_POWER_8_5dBm)`：在 `connectWiFi()`、`reconnectWiFiRuntime()`、`startSetupAP()` 每处 `WiFi.mode()` 之后各调一次（放 `setup()` 里调无效，因为那时射频还没初始化）
- STA 路径的 `WiFi.setSleep(false)` → `WiFi.setSleep(true)`

射频发射占空比降下来，和 HUB75 的 I2S/DMA 抢总线、以及瞬时电流冲击都会减小。AP 模式下仍保持 `setSleep(false)`，否则手机连热点会掉线。

## 改动 4：网页亮度输入框下限

`min='0'` → `min='24'`，防止手滑再存个 10 进去。

---

## 烧录后怎么判断

| 现象 | 结论 |
|---|---|
| 开机直接出时钟、串口打印 `WiFi OK http://192.168.x.x` | 走 STA，热点信标这个干扰源已消除 |
| 串口 `WiFi connect failed` 然后屏幕变 `AP IP 192.168.4.1` | 目标 SSID 是 5G 专用，或密码不对 → 路由器开 2.4G 频段再连 |
| 亮度看着比之前亮 | 说明 NVS 里确实是 10，被抬到 24 了 |
| 还是闪 | 把 `i2sspeed` 降到 `HZ_8M`；再不行改 `clkphase = true`；最后手段把 `min_refresh_rate` 保持 60 不动、`latch_blanking` 加到 6 |

## 不动的部分

- 分辨率、扫描、引脚、双缓冲、`min_refresh_rate = 60`、`latch_blanking = 4` 全部保持原样
- 所有表盘（数字/指针/彩虹/Mario/Pokedex/轮播/画板/自定义时钟）逻辑未改
- 网页工作室 `web_ui.h` 不用换
