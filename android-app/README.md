# 像素时钟控制台（Android，v1.2.0）

配套本仓库 `WuyongLab_ESP32S3_PixelClock_v1_0/` 固件的手机遥控 App：

- 设备连接与状态查看、表盘切换、亮度、轮播间隔
- 128×64 像素画板，可边画边推、可保存进设备
- 图片 8 槽上传 / 删除、GIF 动图 3 槽上传 / 播放 / 删除
- TXT 小说上传与播放控制
- OTA：检查更新、上传 `.bin`、重启、清 WiFi

## 下载 / 安装

- 仓库内归档：`android-app/apk/PixelClockRemote-v1.2.0.apk`（865 KB，debug 签名，覆盖安装即可，不用卸载旧版）
- 要求 Android 8.0（API 26）及以上
- 包名 `com.cxwl.pixelapp`，与早期的 `com.cxwl.pixelclock` 可共存

装好后在「设备」页填设备 IP（`http://192.168.124.x`，屏上会显示），点连接。


## 和 Naodong-Clock 是什么关系

本 App 的**页面结构和交互参考** `WuyongLab/Naodong-Clock`：连接 → 画板 → 媒体 → 小说 → 设置，同样是「手机端编码，屏上只显示」。

但不能直接把那个项目的 App 搬过来，原因有三条：

1. `WuyongLab/Naodong-Clock` 仓库里只有 `02_FIRMWARE/`、`03_GAMES/`、`docs/`、`tools/`，README 里写的 `01_APP/`（Flutter）**并没有提交进仓库**，没有可复制的源码。
2. 它是 **64×64** 屏，本项目的屏是 **128×64**，所有图片/动图的像素格式、字节数都不一样。
3. 它跑 **Platform API 1.12**（`/api/v1/*`、WBP3 动图、WYL-PKG/3 游戏包、mDNS），本项目固件是早期 v1.0 系列，接口是 `/api/status`、`/api/image?slot=`、`/api/anim/upload?slot=` 这一套，两者不通用。

所以本 App 是**按本项目固件接口重写**的：结构借鉴，协议全部对齐 128×64 固件。

## 与 Naodong 的对应关系

| Naodong 的能力 | 本项目对应实现 | 说明 |
|---|---|---|
| 连接 / mDNS 发现 | 手填 IP + 记住上次地址 | 本固件没有 mDNS，不做假发现 |
| 实时画板（64×64） | 画板（128×64） | 走 `/api/pixels`（RGB565 十六进制）与 `/api/drawing/frame` |
| Custom Clock 图层 / Sprite | 不支持 | 本固件自定义时钟走网页，参数多，App 不复刻 |
| 媒体（WBP3 动图） | GIF 动图 → 8 字节头 + RGB565 帧 | 本固件只吃这种老格式 |
| 媒体（轮播 / 插播） | 图片 8 槽轮播 | 无插播任务 |
| 小说 / 文本 | TXT 滚动 | 本固件独有，Naodong 没有 |
| 游戏 ROM 导入 | 不支持 | 本固件无 WVM1 运行时 |
| 设备设置 | 亮度、轮播、重启、清 WiFi | 时区/NTP 仍走网页 |

## 接口对照

| 功能 | 请求 | 载荷 |
|---|---|---|
| 状态 | `GET /api/status` | JSON：face / speed / storage / slots / anims / novel |
| 切表盘 | `POST /api/show?face=N` | 表单 |
| 亮度 | `POST /save` | `bright=24..255` |
| 轮播 | `POST /api/carousel?speed=ms` | 表单，200~60000 |
| 图片上传 | `POST /api/image?slot=N` | multipart `file`，**16384 字节** RGB565 大端 |
| 图片删除 | `POST /api/delete?slot=N` | 表单 |
| 画板整帧 | `POST /api/drawing/frame?live=1` | multipart，16384 字节 |
| 画板局部 | `POST /api/pixels` | `d=x,y,RRGGBB;...`（**实际按 RGB565 十六进制解析**） |
| 画板保存 | `POST /api/drawing/save` | 空表单 |
| 动图上传 | `POST /api/anim/upload?slot=N` | multipart，`'A''N' 1 fps 帧数低 帧数高 0 0` + N×16384 |
| 动图播放/删除 | `POST /api/anim/show?slot=N`、`/api/anim/delete?slot=N` | 表单 |
| 小说上传 | `POST /api/novel/upload` | multipart，≤2MB |
| 小说控制 | `POST /api/novel/ctrl` | `action=play/pause/reset/speed`，`v=1..10` |
| OTA | `GET /api/ota`、`/api/ota/check`、`POST /api/ota/pull`、`/api/ota/upload` | 见固件 README |
| 设备信息 | `GET /api/about` | JSON |
| 重启 / 清 WiFi | `POST /reboot`、`GET /resetwifi` | — |

图片和动图都是 **RGB565 大端**（高字节在前），尺寸固定 128×64，单帧 16384 字节。手机端负责缩放、裁切、拆帧，屏上不解码。

## v1.2.0 改了什么

主要解决「电脑网页能传 TXT，手机 App 一直提示上传失败」：

- 读文件先查 `OpenableColumns.SIZE`，再走 `openFileDescriptor + FileChannel`；微信/QQ/网盘转存的 `content://` 虚拟文件不再读到 0 字节
- 0 字节、小于 16 字节、超过 2MB 在 App 侧直接拦下，不发废包
- 失败时弹窗给出 `HTTP 状态码 + 固件原文`，不再只有一句「上传失败」
- 上传成功后自动 `GET /api/status` 复核 `novel.size`，实际写入不足 80% 就报「没写进 LittleFS」，并提示先 `/api/fs/format`
- `/api/novel/upload` 返回 404 时自动回退 `/api/novel`
- 上传超时 60s → 90s

详见 `CHANGELOG.md`。


## 编译

要求 JDK 17、Android SDK 34、Gradle 8.7（AGP 8.5.2）。

```bash
cd android-app
./gradlew assembleDebug        # 产物在 app/build/outputs/apk/debug/
```

`local.properties` 里写 `sdk.dir=...`，不进仓库。

验证：

```bash
./gradlew testDebugUnitTest    # Robolectric 启动 + 五个页面全量 inflate
```

## 版本 1.1.0 为什么重写

1.0.x 是 Kotlin + Material Components + OkHttp，装到真机启动就闪退，Robolectric 却全过，本机又没有 `/dev/kvm` 起不了模拟器，查不出根因。

1.1.0 直接换掉所有可疑项：

- 去掉 Material / AppCompat / OkHttp，**零第三方依赖**，只用平台 `View`、`HttpURLConnection`
- 主题用系统内置 `@android:style/Theme.Material.NoActionBar`，不自定义主题和样式
- 界面全部代码构建，不走 XML inflate
- 全局 `UncaughtExceptionHandler` 把堆栈写到 `Android/data/com.cxwl.pixelapp/files/last_crash.txt`，「设置」页可直接看到并清空

包名换成 `com.cxwl.pixelapp`，和旧版 `com.cxwl.pixelclock` 互不干扰，可以并存对比。

## 已知限制

- 没有 mDNS/广播发现，只能手填 IP；路由器重启后 IP 变了要重填
- 画板实时推送按 260ms 节流，一次最多 700 个像素；大面积涂抹会分批到屏
- GIF 走 `android.graphics.Movie`，只支持 GIF87a/89a，动态 WebP 不行
- 图片缩放是双线性采样，不是像素级 nearest，但落屏前会重新量化到 RGB565
- 固件 `NO FS`（LittleFS 未挂载）时，所有上传都会失败，App 无法绕过