# 16MB 分区表（4MB app0 + 4MB app1 + 8MB LittleFS）

默认 Arduino 方案只给 app 1.2MB，本工程编出来 1.5MB 出头，会被 "Sketch too big" 挡住。
`partitions.csv` 放在 sketch 目录里只能换分区表，改不了 `upload.maximum_size` 这道闸门，
所以要在 core 的 `boards.txt` 里注册一个带 `upload.maximum_size=4194304` 的菜单项。

## Windows 一键
双击 `install-partition.bat`，它会：
1. 把 `partitions_pixelclock16m.csv` 复制到 `...\Arduino15\packages\esp32\hardware\esp32\<版本>\tools\partitions\`
2. 备份 `boards.txt` 为 `boards.txt.pixelclock.bak`
3. 追加四行菜单项

然后重启 Arduino IDE，Tools → Partition Scheme 选 `16M Flash - 4MB APP x2 / 8MB LittleFS`。

## 手动
把 `boards_append.txt` 的内容追加到 core 目录的 `boards.txt` 末尾，csv 复制到 `tools/partitions/pixelclock16m.csv`。

## 注意
升级 esp32 core 后需重跑；首次烧录会重排分区，LittleFS 被格式化，图片/动图/小说要重传。
