# 固件发布目录（设备自动更新用）

设备点「检查更新」时按这个顺序取东西：

1. 读 `version.txt`（纯文本，一行版本号，例如 `1.3.0`）
2. 和设备的 `FW_VERSION` 比对；不一致就下载 `PixelClock_<版本>.bin`

## 发一版怎么做

1. 改 `WuyongLab_ESP32S3_PixelClock_v1_0/WuyongLab_ESP32S3_PixelClock_v1_0.ino` 里的 `#define FW_VERSION "x.y.z"`
2. Arduino IDE：项目 → 导出已编译的二进制文件
3. 把生成的 `WuyongLab_ESP32S3_PixelClock_v1_0.ino.bin` 改名成 `PixelClock_x.y.z.bin` 传进本目录
4. `version.txt` 改成 `x.y.z`
5. 提交推送；设备点「检查更新」→「下载并安装」

国内访问 raw.githubusercontent.com 不稳的话，在设备的「更新地址」里换成镜像地址即可（会存进 NVS）。