#!/usr/bin/env python3
# 把任意图片转成 128×64 的 RGB565 裸文件 bg.rgb565（供 ESP32 LittleFS 上传）
# 用法：
#   pip install Pillow
#   python3 make_bg_rgb565.py 你的图.jpg  ./data/bg.rgb565
# 输出正好 16384 字节 = 128 × 64 × 2。
import sys
from PIL import Image

W, H = 128, 64

def rgb565(r, g, b):
    r5 = (r >> 3) & 0x1F
    g6 = (g >> 2) & 0x3F
    b5 = (b >> 3) & 0x1F
    return (r5 << 11) | (g6 << 5) | b5

def main():
    src = sys.argv[1]
    dst = sys.argv[2] if len(sys.argv) > 2 else "bg.rgb565"
    im = Image.open(src).convert("RGB").resize((W, H), Image.LANCZOS)
    px = im.load()
    out = bytearray()
    for y in range(H):
        for x in range(W):
            r, g, b = px[x, y]
            v = rgb565(r, g, b)
            out += v.to_bytes(2, "little")  # RGB565 低字节在前
    assert len(out) == W * H * 2, len(out)
    with open(dst, "wb") as f:
        f.write(out)
    print(f"OK {dst} {len(out)} bytes")

if __name__ == "__main__":
    main()
