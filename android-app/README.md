# 像素时钟遥控器（PixelClock Remote）

替代网页控制台的安卓 App，配套固件 `WuyongLab_ESP32S3_PixelClock_v1.0`（ESP32-S3-N16R8 + 128×64 HUB75E）。
手机和时钟连同一个 2.4G WiFi，装完改成屏上显示的 IP 就能用。

## 能干什么

| 标签页 | 功能 |
| --- | --- |
| 表盘 | 10 个表盘一键切换、上一个/下一个、亮度滑块、轮播速度、重启设备 |
| 图片动图 | 选相册图片 → 缩放转 RGB565 → 写进空槽；选 GIF → 拆帧转 .bin → 上传/播放/删除 |
| 小说 | 选 txt（UTF-8/GBK 自动识别）→ 上传 → 继续/暂停/快慢/从头 |
| 设置 | 设备地址、设备 WiFi 写入、OTA 检查 GitHub 更新 / 传 .bin 升级 |

## 协议（和固件完全一致，改固件时照这个对）

- `GET /api/status` → face, speed, count, storage, slots[8], anims[3], novel{...}
- `POST /api/show?face=N`、`GET /nextface`、`POST /reboot`
- `POST /save`（form：ssid / pass / bright 24~255）
- `POST /api/carousel?speed=ms`
- `POST /api/image?slot=N`（multipart 字段 `file`，内容是 16384 字节 RGB565 **大端**）
- `POST /api/anim/upload?slot=N`：8 字节头 `'A' 'N' 1 fps 帧数低 帧数高 0 0` + 每帧 16384 字节
- `POST /api/anim/show?slot=N`、`POST /api/anim/delete?slot=N`
- `POST /api/novel/upload`（multipart UTF-8 文本）、`POST /api/novel/ctrl?action=play|pause|reset|speed&v=1..10`
- `GET /api/ota`、`GET /api/ota/check`、`POST /api/ota/pull`、`POST /api/ota/upload`

## 自己编译

1. Android Studio（Ladybug 及以上）打开本目录，等 Gradle 同步完。
2. Run 或 Build → Build APK(s)，产物在 `app/build/outputs/apk/debug/`。
3. 只装了 Gradle 命令行也行：`gradle assembleDebug`（JDK 17、SDK 34）。
4. 改默认设备地址：`MainActivity.kt` 里 `Api(prefs.getString("base", "192.168.124.2"))`，或装完在「设置」页改。

## 已知限制

- 动图只吃 GIF。动态 WebP 会提示拆帧失败（`android.graphics.Movie` 不支持），先在电脑或在线工具转成 GIF。
- 每条动图最多 40 帧、2~15fps，超出会被等间隔抽样。
- 小说单本 2MB 上限，超出请分卷。
- 图片只写空槽，不覆盖已有图片；8 个槽满了要先在网页端删。
- 亮度下限 24（再低会看到明显闪烁，是面板 PWM 决定的）。