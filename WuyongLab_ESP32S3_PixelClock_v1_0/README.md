# WuyongLab 128×64 像素时钟 · 动图 + TXT 小说 + OTA 在线升级

在 WuyongLab_ESP32S3_PixelClock_v1_0（已适配 128×64、已加 IP 显示与复位诊断）基础上，
新增了 **GIF / 动态 WebP 动图** 表盘、**TXT 小说滚动播放** 表盘，以及 **OTA 在线升级**（以后不用插线烧录）。

## 怎么用

1. 把本文件夹里的四个文件（`WuyongLab_ESP32S3_PixelClock_v1_0.ino`、`web_ui.h`、`novel_font.h`、`partitions.csv`）
   复制进你原来那个工程文件夹，覆盖同名文件。**`gfx/` 文件夹保持不动**（Mario / Pokemon 素材还在里面）。
2. Arduino IDE：板型 `ESP32S3 Dev Module`、Flash `16MB`、PSRAM `OPI PSRAM`、Upload 921600、USB CDC On Boot 关闭。
   **分区表不用在菜单里选**：草图目录里放了 `partitions.csv`，IDE 会自动用它（两个 4MB 应用区 + 7.9MB LittleFS）。
3. 打开串口 115200 看到 IP 后，手机或电脑浏览器进 `http://设备IP/studio`，
   点顶部 **动图** 或 **TXT 小说** 标签。

`novel_font.h` 是中文点阵字库（1.2MB 源码 / 241KB 数据），编译时会多花十几秒，属正常。

## 动图说明

- 页面上选 GIF → 浏览器用 `ImageDecoder` 逐帧拆开 → 每帧缩成 128×64、转 RGB565 → 循环预览
- 显示「原帧数 → 取样帧数 · 建议 fps · 体积」，点「上传到空位」才写入屏
- 最多 3 条（`/anim0.bin ~ /anim2.bin`），每条最多 40 帧、fps 2~15；超过 40 帧会等间隔抽样
- 屏上播放不解码：每帧 `seek(8 + n×16384)` 读 16KB 直接上屏，只用一份缓冲，不吃 PSRAM
- 文件格式：8 字节头（`'A' 'N' 版本1 fps 帧数低 帧数高 0 0`）+ 帧序列，板子校验不过会自动删除
- 上传先写 `/animtmp.bin`，校验通过才改名，不会把已有动图覆盖成半截
- 大动图（40 帧约 640KB）要写十几秒 Flash，这期间画面会停住，属正常
- 「旋转90°」按钮：竖拍的图/动图先在浏览器里转正再裁切

## TXT 小说说明

- 屏上排版：**8 字一行、4 行一屏**，16×16 中文点阵，每格滚动上移一格，最右 1px 是阅读进度条
- 编码：网页端自动识别 UTF-8 / GBK（先严格 UTF-8，失败回退 GBK，再回退宽松 UTF-8），统一转成 UTF-8 上传
- 上限 **2MB**（约 100 万字），超过就分卷；数据存 `/novel.txt`
- 自动折行：满 8 字换行，标点也算一格；`\r` 忽略、缩进空格和空行跳过
- 速度 10 档，由快到慢：6000 / 4500 / 3400 / 2600 / 2000 / 1500 / 1100 / 800 / 600 / 450 ms 每行
- 断点续读：每 60 秒把偏移写进 `/novel.pos`（只在 `/novel.pos` 写 4 字节，减少 Flash 磨损），
  断电重启接着上次的位置读；「从头开始」会清掉这个偏移
- 读完自动从头循环
- 字库里没有的生僻字显示成小方框；GB2312 收录 6763 字，日常小说基本够用

## 表盘

数字时钟 / 模拟指针 / 彩点动态 / Mario 像素风 / Pokemon 图鉴 / 图片轮播 / 像素画板 / 自定义时钟 / **动图** / **TXT 小说**。
GPIO14：短按息屏，长按 1.2 秒屏上显示本机 IP 8 秒。

## 供电

这块屏 + ESP32-S3 在 WiFi 发射瞬间电流会跳到 300mA 以上，电脑 USB 口带不动会掉压重启（屏闪、乱跳）。
换 5V/2A 手机充电器供电即稳定。
## OTA 在线升级

分区表改成 `app0 / app1` 两个 4MB 槽 + `otadata`，升级时写"另一个"槽，写坏了还能跑回旧的。

三个入口，都在浏览器 `http://设备IP/studio` → 顶部 **固件升级** 标签：

1. **上传 .bin（最稳，不依赖外网）**：Arduino IDE → 项目 → 导出已编译的二进制文件，
   生成 `WuyongLab_ESP32S3_PixelClock_v1_0.ino.bin`，选它 → 上传 .bin 升级 → 进度条走完自动重启。
2. **检查更新 / 下载并安装**：设备自己去取 `firmware/version.txt` 比对版本，有新版本就下 `firmware/PixelClock_<版本>.bin`。
   默认地址是 `https://raw.githubusercontent.com/sunailler/ESP32S3-OnlineClock/main/firmware`，
   国内被墙的话在"更新地址"里换成镜像或自己的服务器，点保存会写进 NVS。
3. **串口救砖**：OTA 写失败不会砖，串口重烧即可。

发版的约定（要设备自动更新就照这个来）：

- 改 `#define FW_VERSION "1.3.0"` 里的版本号
- 把导出的 .bin 改名成 `PixelClock_<版本>.bin` 放进 `firmware/`
- `firmware/version.txt` 写成同一个版本号

注意：

- **刷这一版必须用 USB 线**（分区表变了，OTA 还没生效）。刷完 LittleFS 会重新格式化，
  之前传的图片/动图/小说要重传一次。
- 升级过程屏会卡住几十秒（在下 2MB 多固件），进度条走完自动重启，别断电。
- 证书不校验（`setInsecure`），省 40KB RAM；固件完整性由 Update 的长度校验兜底，只往这个仓库的地址拉就没事。
