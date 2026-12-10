#!/usr/bin/env python3
import sys
from pathlib import Path
from PIL import Image

W, H = 56, 66
COLORS = 63
ALPHA = 128


def rgb565(rgb):
    r, g, b = rgb
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def main():
    src = Path(sys.argv[1] if len(sys.argv) > 1 else "budgie.png")
    dst = Path(sys.argv[2] if len(sys.argv) > 2 else "src/budgie_img.h")
    im = Image.open(src).convert("RGBA")
    bbox = im.getchannel("A").getbbox()
    if bbox:
        im = im.crop(bbox)
    im = im.resize((W, H), Image.Resampling.LANCZOS)
    alpha = im.getchannel("A")
    rgb = im.convert("RGB")
    q = rgb.quantize(colors=COLORS, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    qp = q.getpalette()[:COLORS * 3]
    pixels = list(q.getdata())
    amask = list(alpha.getdata())

    pal = [0]
    for i in range(COLORS):
        pal.append(rgb565((qp[i * 3], qp[i * 3 + 1], qp[i * 3 + 2])))
    while len(pal) < 64:
        pal.append(0)

    idx = [0 if amask[i] < ALPHA else pixels[i] + 1 for i in range(W * H)]

    lines = [
        "#ifndef BUDGIE_IMG_H",
        "#define BUDGIE_IMG_H",
        "#include \"compat.h\"",
        "",
        "#define BUDGIE_W %d" % W,
        "#define BUDGIE_H %d" % H,
        "",
        "static const CODE uint16_t budgie_pal[64] = {",
    ]
    for i in range(0, 64, 8):
        lines.append("    " + ", ".join("0x%04X" % v for v in pal[i:i + 8]) + ",")
    lines += ["};", "", "static const CODE uint8_t budgie_img[%d] = {" % (W * H)]
    for i in range(0, len(idx), 20):
        lines.append("    " + ", ".join("%d" % v for v in idx[i:i + 20]) + ",")
    lines += ["};", "", "#endif", ""]
    dst.write_text("\n".join(lines), encoding="ascii")
    print("%s: %dx%d, %d colors, %d bytes" % (dst, W, H, COLORS, len(idx)))


if __name__ == "__main__":
    main()
