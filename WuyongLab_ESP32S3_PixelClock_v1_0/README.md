# WuyongLab ESP32S3 PixelClock v1.0（128×64 适配版）

这个目录用来放原 PixelClock 工程的 128×64 移植版源码。

## 目录应有的文件

```
WuyongLab_ESP32S3_PixelClock_v1_0/
├── WuyongLab_ESP32S3_PixelClock_v1_0.ino   ← 主草图（v1.1.2，约 100 KB）
├── web_ui.h                                ← 网页工作室页面（约 56 KB）
└── gfx/                                    ← 原项目资产头文件（本仓库未包含）
    ├── assets.h
    ├── Super_Mario_Bros__24pt7b.h
    ├── cf0x06_assets.h
    └── PKMN_RBYGSC4pt7b.h
```

另需 `project_identity.h/.cpp` 和 `integrity_guard.h`（或启用草图内的 `USE_LOCAL_IDENTITY=1` 内联兜底）。

## 为什么源码没放进仓库

- 缺少 `gfx/` 资产头文件时拉下来也编不过，放进仓库会造成“能下载但用不了”的误解。
- 两份大体量文件（100 KB + 56 KB）不适合放在仓库根目录。

## 怎么补上

```bash
git clone https://github.com/sunailler/ESP32S3-OnlineClock.git
cd ESP32S3-OnlineClock/WuyongLab_ESP32S3_PixelClock_v1_0
# 拷入 .ino 、web_ui.h 、gfx/ 、project_identity.* 、integrity_guard.h
git add . && git commit -m "add legacy pixelclock project" && git push
```

## 这个工程干了什么

在 64×64 原版基础上适配 128×64 长方屏，详见仓库 `docs/` 下两份文档。

主要改动：

- `PANEL_RES_X` 64 → 128，新增 `UI_OX = 32` 把 64×64 场景整体居中
- `min_refresh_rate` 120 → 60（像素量翻倍，不降会 DMA 欠载出彩线）
- 旋转只允许 0 / 2（90°/270° 会把长方形裁半）
- 亮度下限钳位 24、STA 开 modem sleep、发射功率降到 8.5 dBm

> 实用建议：如果只是要一个稳定走时的时钟，直接用仓库里的 `OnlineClock_128x64/`，那个不依赖 `gfx/`，干净得多。
