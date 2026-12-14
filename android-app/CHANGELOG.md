# 更新记录

## v1.2.0（2026-12-14）

针对「电脑网页能传 TXT，手机 App 一直提示上传失败」做的加固：

- 读文件改为先查 `OpenableColumns.SIZE`，再走 `openFileDescriptor` + `FileChannel`，微信 / QQ / 网盘转存的 `content://` 虚拟文件不再读到 0 字节
- 0 字节、小于 16 字节、超过 2MB 在 App 侧直接拦下，不再把废包发给设备
- 失败时弹窗给出 `HTTP 状态码 + 固件原文`，不再只有一句「上传失败」
- 上传成功后自动 `GET /api/status` 复核 `novel.size`，实际写入不足 80% 就报「文件没写进 LittleFS」并提示先格式化
- `/api/novel/upload` 返回 404 时自动回退 `/api/novel`，兼容把路由挂短的固件版本
- 上传超时从 60s 放宽到 90s，适配掉线边缘的 2.4G 链路
- 版本号 1.2.0（versionCode 4）

## v1.1.0

- 首个可用版本：设备 / 画板 / 媒体 / 小说 / 设置 五页，零第三方依赖
