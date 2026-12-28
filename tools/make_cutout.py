"""Build a clean, self-contained RGBA cutout from the supplied sticker.

The source is a JPEG sticker on an off-white background.  Character whites must
stay opaque, while the pale golden halo should melt into the desktop, so we use
two masks: an opaque "solid" mask (character + caption) and white-matte alpha
estimation for the golden halo, rays, sparkles and water droplets.
"""
from collections import deque
from pathlib import Path
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "assets" / "source.jpg"
OUT = ROOT / "assets" / "work"
OUT.mkdir(parents=True, exist_ok=True)


def flood_exterior(mask):
    """Return pixels of ~mask reachable from the image border."""
    h, w = mask.shape
    ext = np.zeros((h, w), bool)
    dq = deque()
    for x in range(w):
        for y in (0, h - 1):
            if not mask[y, x] and not ext[y, x]:
                ext[y, x] = True
                dq.append((y, x))
    for y in range(h):
        for x in (0, w - 1):
            if not mask[y, x] and not ext[y, x]:
                ext[y, x] = True
                dq.append((y, x))
    while dq:
        y, x = dq.popleft()
        for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            ny, nx = y + dy, x + dx
            if 0 <= ny < h and 0 <= nx < w and not mask[ny, nx] and not ext[ny, nx]:
                ext[ny, nx] = True
                dq.append((ny, nx))
    return ext


def largest_component(mask):
    h, w = mask.shape
    seen = np.zeros((h, w), bool)
    best = []
    for sy in range(h):
        for sx in range(w):
            if mask[sy, sx] and not seen[sy, sx]:
                seen[sy, sx] = True
                dq = deque([(sy, sx)])
                comp = [(sy, sx)]
                while dq:
                    y, x = dq.popleft()
                    for dy in (-1, 0, 1):
                        for dx in (-1, 0, 1):
                            ny, nx = y + dy, x + dx
                            if 0 <= ny < h and 0 <= nx < w and mask[ny, nx] and not seen[ny, nx]:
                                seen[ny, nx] = True
                                dq.append((ny, nx))
                                comp.append((ny, nx))
                if len(comp) > len(best):
                    best = comp
    out = np.zeros((h, w), bool)
    for y, x in best:
        out[y, x] = True
    return out


def dilate(mask, radius):
    im = Image.fromarray((mask * 255).astype(np.uint8))
    return np.asarray(im.filter(ImageFilter.MaxFilter(2 * radius + 1))) > 0


def main():
    im = Image.open(SRC).convert("RGB")
    p = np.asarray(im).astype(np.float32)
    h, w = p.shape[:2]
    r, g, b = p[..., 0], p[..., 1], p[..., 2]
    mx = p.max(2)
    mn = p.min(2)
    chroma = mx - mn
    lum = 0.299 * r + 0.587 * g + 0.114 * b

    # 1. Dense core: hair, skin, dress, leaves, tail (not white cloth, not halo gold).
    gold = (r > 232) & (g > 195) & (b < 238) & ((r - b) > 14) & ((g - b) > 5)
    dense = ((lum < 205) | (chroma > 58)) & ~gold
    dense[470:, :] = False                    # caption is handled separately
    core = largest_component(dense)
    core = dilate(core, 1)
    # Skin and white cloth are warm / near-white and were intentionally left
    # out of the dense mask above. Add small hand-checked interior zones so
    # the hands, cuffs, face, blouse and apron stay fully opaque.
    zones = Image.new("L", (w, h), 0)
    dz = ImageDraw.Draw(zones)
    for pts in [
        [(225, 145), (300, 135), (380, 140), (440, 170), (445, 235),
         (415, 280), (365, 305), (295, 305), (240, 275), (218, 215)],
        [(280, 340), (435, 340), (462, 385), (462, 495), (432, 528),
         (298, 532), (258, 497), (258, 440), (274, 385)],
        [(110, 310), (270, 310), (296, 430), (280, 525), (85, 525),
         (62, 472), (76, 398), (98, 340)],
        [(400, 320), (552, 320), (585, 380), (585, 470), (552, 510),
         (425, 528), (395, 470), (398, 360)],
        [(300, 262), (405, 262), (420, 360), (290, 360)],
    ]:
        dz.polygon(pts, fill=255)
    core |= np.asarray(zones) > 0
    # Fill enclosed whites (apron, blouse, face highlights, skin).
    ext = flood_exterior(core)
    solid_char = ~ext
    # Only keep the character component's filled area: remove anything that
    # became solid only because of the image border (none by construction).

    # 2. The supplied sticker carries the meme caption "鱼爱世人" across the
    #    lower skirt.  It is not part of the character, so it is dropped and
    #    the character is gracefully ended just above the caption.
    solid = solid_char.copy()

    # 3. White-matte for the remaining (halo, rays, sparkles, droplets).
    d = 255.0 - mn
    alpha = np.clip((d - 2.0) / 78.0, 0.0, 1.0) ** 0.9
    # soft transition near the opaque silhouette
    alpha = np.maximum(alpha, solid.astype(np.float32))
    alpha[solid] = 1.0
    # no residue in barely-off-white JPEG background
    alpha[(d < 2.2) & ~solid] = 0.0
    # Clean bottom end with a short soft feather, ending before the caption.
    yy = np.arange(h, dtype=np.float32)[:, None]
    fade_top, fade_end = 480.0, 505.0
    bottom = np.clip((fade_end - yy) / (fade_end - fade_top), 0.0, 1.0)
    bottom = bottom * bottom * (3.0 - 2.0 * bottom)
    alpha *= bottom
    solid &= yy < fade_end

    a3 = alpha[..., None]
    safe = np.maximum(a3, 1e-4)
    unpre = 255.0 - (255.0 - p) / safe
    unpre = np.clip(unpre, 0, 255)
    rgb = np.where(solid[..., None], p, unpre)
    rgba = np.dstack([rgb, alpha * 255.0]).round().astype(np.uint8)
    out_im = Image.fromarray(rgba, "RGBA")
    # trim empty margins (alpha <= 6) on all sides
    arr_a = np.asarray(out_im.getchannel("A"))
    ys, xs = np.where(arr_a > 6)
    bbox = (int(xs.min()), int(ys.min()), int(xs.max()) + 1, int(ys.max()) + 1)
    print("bbox", bbox)
    out_im = out_im.crop(bbox)
    out_im.save(OUT / "cut2.png")

    for name, col in [("dark", (28, 42, 60, 255)), ("teal", (25, 148, 166, 255)),
                      ("gray", (110, 110, 115, 255)), ("white", (255, 255, 255, 255))]:
        bg = Image.new("RGBA", out_im.size, col)
        bg.alpha_composite(out_im)
        bg.convert("RGB").save(OUT / ("prev2_" + name + ".jpg"), quality=93)
    # also a full-frame preview on white, to compare with the original
    canvas = Image.new("RGBA", (w, h), (255, 255, 255, 255))
    canvas.alpha_composite(out_im, (bbox[0], bbox[1]))
    canvas.convert("RGB").save(OUT / "prev2_full_white.jpg", quality=93)
    Image.fromarray((solid * 255).astype(np.uint8)).save(OUT / "mask_solid.png")
    Image.fromarray((alpha * 255).astype(np.uint8)).save(OUT / "mask_alpha.png")


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    main()
