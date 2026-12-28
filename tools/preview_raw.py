"""Composite a DSHP raw snapshot (premultiplied BGRA) over a test backdrop.

Usage:
  preview_raw.py in.raw out.png [dark|teal|white|desk]
  preview_raw.py --sheet out.jpg dark in1.raw in2.raw ...
"""
import sys
import struct
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw


def read_raw(path):
    data = Path(path).read_bytes()
    magic, w, h = struct.unpack("<4sII", data[:12])
    if magic != b"DSHP":
        raise SystemExit(f"bad raw file {path}")
    arr = np.frombuffer(data, dtype=np.uint8, count=w * h * 4, offset=12).reshape(h, w, 4)
    return arr  # B,G,R,A premultiplied


def backdrop(w, h, kind):
    if kind == "dark":
        y = np.linspace(0, 1, h)[:, None, None]
        x = np.linspace(0, 1, w)[None, :, None]
        top = np.array([0.075, 0.105, 0.16]).reshape(1, 1, 3)
        bottom = np.array([0.105, 0.14, 0.20]).reshape(1, 1, 3)
        base = top * (1 - y) + bottom * y
        base = np.broadcast_to(base, (h, w, 3)).copy()
        base += 0.018 * np.sin(x * 6.0) * np.cos(y * 4.0)
        img = Image.fromarray(np.clip(base * 255, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
        d = ImageDraw.Draw(img)
        # fake desktop touches, kept away from the pet
        d.rectangle((0, 0, w, 16), fill=(20, 26, 36, 255))
        d.rectangle((0, h - 16, w, h), fill=(16, 22, 32, 255))
        return img
    if kind == "teal":
        return Image.new("RGBA", (w, h), (26, 157, 160, 255))
    if kind == "light":
        return Image.new("RGBA", (w, h), (232, 236, 242, 255))
    if kind == "white":
        return Image.new("RGBA", (w, h), (254, 254, 254, 255))
    raise SystemExit("unknown backdrop")


def composite(raw, kind):
    arr = read_raw(raw)
    h, w = arr.shape[:2]
    bg = backdrop(w, h, kind)
    # premultiplied BGRA -> RGB over backdrop
    b = arr[..., 0].astype(np.float32)
    g = arr[..., 1].astype(np.float32)
    r = arr[..., 2].astype(np.float32)
    a = arr[..., 3].astype(np.float32) / 255.0
    base = np.asarray(bg.convert("RGB")).astype(np.float32)
    out = np.stack([r, g, b], axis=-1) + base * (1 - a[..., None])
    res = Image.fromarray(np.clip(out + 0.5, 0, 255).astype(np.uint8), "RGB")
    return res


def main():
    args = sys.argv[1:]
    if args and args[0] == "--sheet":
        out = args[1]
        kind = args[2]
        raws = args[3:]
        tiles = [composite(p, kind) for p in raws]
        cols = 2 if len(tiles) > 1 else 1
        rows = (len(tiles) + cols - 1) // cols
        w, h = tiles[0].size
        gap = 12
        sheet = Image.new("RGB", (cols * w + (cols + 1) * gap, rows * h + (rows + 1) * gap), (10, 12, 16))
        for i, t in enumerate(tiles):
            x = gap + (i % cols) * (w + gap)
            y = gap + (i // cols) * (h + gap)
            sheet.paste(t, (x, y))
        sheet.save(out, quality=95)
    else:
        raw, out = args[0], args[1]
        kind = args[2] if len(args) > 2 else "dark"
        composite(raw, kind).save(out)


if __name__ == "__main__":
    main()
