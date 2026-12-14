#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""把 web_ui.h 里的 STUDIO_HTML 压成 gzip，生成 studio_gz.h。

改了网页之后必须重跑一次，否则设备发出去的还是旧页面：

    python3 tools/make_studio_gz.py
"""
import gzip
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FW = os.path.join(ROOT, "WuyongLab_ESP32S3_PixelClock_v1_0")
CREDIT = "基于 Clockwise 项目二次开发 · 遵循原许可"


def main() -> None:
    ino = open(os.path.join(FW, "WuyongLab_ESP32S3_PixelClock_v1_0.ino"), encoding="utf-8").read()
    mver = re.search(r'^#define FW_VERSION "([^"]+)"', ino, re.M)
    if not mver:
        raise SystemExit("没在 .ino 里找到 #define FW_VERSION")
    fwver = mver.group(1)

    src = open(os.path.join(FW, "web_ui.h"), encoding="utf-8").read()
    m = re.search(r'R"HTML\((.*)\)HTML"', src, re.S)
    if not m:
        raise SystemExit("web_ui.h 里没找到 R\"HTML(...)HTML\" 原始字符串")
    html = m.group(1).replace("{{PROJECT_CREDIT}}", CREDIT).replace("{{PROJECT_VERSION}}", fwver)
    raw = html.encode("utf-8")
    gz = gzip.compress(raw, 9)

    out = [
        "#pragma once",
        "// 自动生成，勿手改：由 tools/make_studio_gz.py 从 web_ui.h 生成",
        "// 原始 HTML %d 字节，gzip 后 %d 字节" % (len(raw), len(gz)),
        "",
        "// 必须用 #define 而不是 const：handleStudio 与编译期检查走的是预处理#if/#ifdef",
        "#define STUDIO_GZ_LEN %d" % len(gz),
        "static const unsigned char STUDIO_GZ[] PROGMEM = {",
    ]
    for i in range(0, len(gz), 16):
        out.append("  " + ",".join("0x%02x" % b for b in gz[i:i + 16]) + ",")
    out.append("};")
    dst = os.path.join(FW, "studio_gz.h")
    open(dst, "w", encoding="utf-8").write("\n".join(out) + "\n")
    print("生成 %s：版本 %s，%d -> %d 字节（%.0f%%）" % (dst, fwver, len(raw), len(gz), 100.0 * len(gz) / len(raw)))


if __name__ == "__main__":
    main()
