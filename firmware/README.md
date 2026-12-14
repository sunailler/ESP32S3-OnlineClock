# 固件发布目录（设备自动更新用）

设备点「检查更新」时按这个顺序取东西：

1. 读 `version.txt`（纯文本，一行版本号，例如 `1.3.0`）
2. 和设备的 `FW_VERSION` 比对；不一致就下载 `PixelClock_<版本>.bin`

## 当前已发布

| 版本 | 文件 | 大小 | SHA-256 |
|---|---|---|---|
| 1.3.0 | `PixelClock_1.3.0.bin` | 1,568,048 B | `36b24001c95b29161f2c12b94840583fcbcca67ea911c4ae2532f8695bbf1c16` |

下载地址（设备固件里写死的前缀）：

```text
https://raw.githubusercontent.com/sunailler/ESP32S3-OnlineClock/main/firmware/version.txt
https://raw.githubusercontent.com/sunailler/ESP32S3-OnlineClock/main/firmware/PixelClock_1.3.0.bin
```

两个地址已实测返回 200，`PixelClock_1.3.0.bin` 与本地导出文件的 SHA-256 一致。

## 注意：当前版本就是 1.3.0

设备里的 `FW_VERSION` 是 `1.3.0`，`version.txt` 也是 `1.3.0`，所以现在点「检查更新」会正常返回**“已是最新版本”**——这说明通道打通了。

要真正跑一次 OTA 下载+写入，必须发一个比设备更高的版本：

1. 把固件里 `FW_VERSION` 改成 `1.3.1`
2. 重新编译导出 `.bin`
3. 传成 `PixelClock_1.3.1.bin`，`version.txt` 改成 `1.3.1`
4. 设备点「检查更新」→ 会提示发现 `1.3.1` → 点「下载并安装」

刷上去之后设备会自己重启，`/api/about` 的 `version` 变成 `1.3.1`。

## 发一版怎么做

1. 改 `WuyongLab_ESP32S3_PixelClock_v1_0/WuyongLab_ESP32S3_PixelClock_v1_0.ino` 里的 `#define FW_VERSION "x.y.z"`
2. Arduino IDE：项目 → 导出已编译的二进制文件
3. 把生成的 `WuyongLab_ESP32S3_PixelClock_v1_0.ino.bin` 改名成 `PixelClock_x.y.z.bin` 传进本目录
4. `version.txt` 改成 `x.y.z`
5. 提交推送；设备点「检查更新」→「下载并安装」

## 分区表 bin 不进这里

Arduino 导出的 `...ino.partitions_flashed.bin`（3,072 B）是**分区表**，OTA 不能改分区表，只能整片烧录：

```text
esptool.py --chip esp32s3 --port COM5 write_flash 0x8000 partitions_flashed.bin
```

或者 Arduino IDE 里正常“上传”一次即可（分区表已写进 `partitions.bin`）。

## 镜像地址

国内访问 `raw.githubusercontent.com` 不稳的话，在设备网页或 App 的「更新地址」里换成镜像/自建地址即可（会存进 NVS，重启不丢）。
