"""Build the small PNG resources embedded in the desktop pet.

Outputs (src/res):
  pet.png        512x403, 256-colour RGBA cutout of the supplied character
  fx.png         4 x 64px sprites: gold star, pink heart, blue star, bubble
  bubble_NN.png  pre-rendered speech balloons (2x supersampled)
  app.ico        multi-size application / tray icon
"""
from pathlib import Path
from math import cos, sin, pi
import io
import sys

from PIL import Image, ImageDraw, ImageFont, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
WORK = ROOT / "assets" / "work"
RES = ROOT / "src" / "res"
RES.mkdir(parents=True, exist_ok=True)

# ----------------------------- speech bubbles ------------------------------
PHRASES = [
    "大肥鱼来陪你啦～",
    "摸摸头，今天也辛苦啦！",
    "要记得喝口水，休息一下哦～",
    "嘿嘿，被你抓到啦～",
    "大肥鱼会一直陪着你！",
    "今天也要开开心心的呀～",
    "给你一点蓝色的好运！",
    "哇，是闪闪发光的你！",
    "累了就靠过来歇一会儿吧～",
    "最喜欢和你待在一起啦～",
    "出去散散步，马上回来～",
    "飞起来啦～接住我！",
    "送你一颗大大的爱心！",
]

FONT_CANDIDATES = [
    r"C:\Windows\Fonts\STHUPO.TTF",   # 华文琥珀 - chubby, playful
    r"C:\Windows\Fonts\SIMYOU.TTF",  # 幼圆
    r"C:\Windows\Fonts\msyhbd.ttc",  # 微软雅黑 Bold
]
SS = 4          # supersample for shape drawing
OUT_SCALE = 2   # bubble PNGs are stored at 2x logical resolution
FONT_SIZE = 24  # logical pixels
BODY_H = 56
TAIL_H = 12
PAD_X = 34
MARGIN = 6
RADIUS = 24
BORDER = 2.6
NAVY = (44, 63, 124, 255)
BUBBLE_FILL = (255, 253, 246, 252)
BUBBLE_EDGE = (95, 139, 235, 255)
GOLD = (255, 208, 92, 255)
PINK = (255, 143, 184, 255)
TEXT_FILL = (43, 60, 118, 255)


def find_font():
    for f in FONT_CANDIDATES:
        if Path(f).exists():
            return f
    raise SystemExit("No suitable Chinese font found")


def star_points(cx, cy, r, inner=0.24):
    pts = []
    for i in range(8):
        ang = -pi / 2 + i * pi / 4
        rr = r if i % 2 == 0 else r * inner
        pts.append((cx + cos(ang) * rr, cy + sin(ang) * rr))
    return pts


def draw_star(d, cx, cy, r, fill, outline=None, width=1, inner=0.24):
    d.polygon(star_points(cx, cy, r, inner), fill=fill, outline=outline, width=width)


def draw_heart(d, cx, cy, r, fill):
    # two lobes + a rounded triangle
    d.ellipse((cx - r, cy - r * 0.95, cx, cy + r * 0.05), fill=fill)
    d.ellipse((cx, cy - r * 0.95, cx + r, cy + r * 0.05), fill=fill)
    d.polygon([(cx - r * 0.98, cy - r * 0.12), (cx + r * 0.98, cy - r * 0.12),
               (cx, cy + r * 1.08)], fill=fill)


def make_bubble(text, font_path, index):
    s = SS
    font = ImageFont.truetype(font_path, FONT_SIZE * s)
    tmp = ImageDraw.Draw(Image.new("RGBA", (10, 10)))
    tb = tmp.textbbox((0, 0), text, font=font, anchor="lt")
    tw = tb[2] - tb[0]
    th = tb[3] - tb[1]
    # logical dimensions (the text is measured at SS scale)
    text_w_log = tw / s
    bw_log = PAD_X * 2 + text_w_log
    W_log = MARGIN * 2 + bw_log
    H_log = MARGIN * 2 + BODY_H + TAIL_H
    W, H = int(round(W_log * s)), int(round(H_log * s))
    x0, y0 = MARGIN * s, MARGIN * s
    x1, y1 = x0 + bw_log * s, y0 + BODY_H * s
    cx = (x0 + x1) / 2
    tail_bottom = y1 + TAIL_H * s - 2 * s
    bw = int(BORDER * s)

    # Tail polygon with rounded tip (drawn under the body)
    tail = [(cx - 10 * s, y1 - 3 * s), (cx + 10 * s, y1 - 3 * s), (cx + 1.5 * s, tail_bottom)]
    # Shadow layer
    shadow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ds = ImageDraw.Draw(shadow)
    ds.rounded_rectangle((x0 + 1 * s, y0 + 4 * s, x1 + 1 * s, y1 + 4 * s), radius=RADIUS * s,
                         fill=(40, 62, 120, 95))
    ds.polygon([(tail[0][0] + 1 * s, tail[0][1] + 4 * s), (tail[1][0] + 1 * s, tail[1][1] + 4 * s),
                (tail[2][0] + 1 * s, tail[2][1] + 4 * s)], fill=(40, 62, 120, 95))
    shadow = shadow.filter(ImageFilter.GaussianBlur(4.2 * s))

    # Shape mask = body + tail, used to draw a clean unified outline
    mask = Image.new("L", (W, H), 0)
    dm = ImageDraw.Draw(mask)
    dm.rounded_rectangle((x0, y0, x1, y1), radius=RADIUS * s, fill=255)
    dm.polygon(tail, fill=255)
    # round the tail tip
    tx, ty = tail[2]
    dm.ellipse((tx - 1.8 * s, ty - 2.0 * s, tx + 1.8 * s, ty + 1.2 * s), fill=255)

    shape = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    # outline = dilated mask minus mask, using MaxFilter for a smooth stroke
    dil = mask.filter(ImageFilter.MaxFilter(bw * 2 + 1))
    edge_arr = Image.eval(dil, lambda p: 255 if p > 24 else 0)
    edge = Image.new("RGBA", (W, H), BUBBLE_EDGE)
    edge.putalpha(edge_arr)
    body = Image.new("RGBA", (W, H), BUBBLE_FILL)
    body.putalpha(mask)
    shape.alpha_composite(edge)
    shape.alpha_composite(body)

    # Text + little ornaments
    layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    text_x = (MARGIN + PAD_X) * s
    d.text((text_x, y0 + BODY_H * s / 2 - 0.5 * s), text, font=font, fill=TEXT_FILL, anchor="lm")
    # gold star (left) and pink heart (right)
    draw_star(d, x0 + 16.5 * s, y0 + BODY_H * s * 0.5, 7.2 * s, GOLD)
    draw_star(d, x0 + 16.5 * s, y0 + BODY_H * s * 0.5, 2.4 * s, (255, 250, 224, 255))
    draw_heart(d, x1 - 16.5 * s, y0 + BODY_H * s * 0.5 + 0.5 * s, 5.8 * s, PINK)
    # tiny highlight on heart
    d.ellipse((x1 - 20.4 * s, y0 + BODY_H * s * 0.5 - 2.0 * s,
               x1 - 17.0 * s, y0 + BODY_H * s * 0.5 + 0.6 * s), fill=(255, 214, 230, 210))

    comp = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    comp.alpha_composite(shadow)
    comp.alpha_composite(shape)
    comp.alpha_composite(layer)
    comp = comp.resize((int(round(W / s * OUT_SCALE)), int(round(H / s * OUT_SCALE))), Image.LANCZOS)
    # 128 colours keeps balloons tiny while preserving smooth edges
    q = comp.quantize(colors=128, method=Image.FASTOCTREE, dither=Image.Dither.NONE)
    out = RES / f"bubble_{index:02d}.png"
    q.save(out, optimize=True)
    return out, comp


# -------------------------------- FX sheet ---------------------------------
def make_fx():
    cell = 64
    ss = 4
    sheet = Image.new("RGBA", (cell * 4, cell), (0, 0, 0, 0))

    def canvas():
        return Image.new("RGBA", (cell * ss, cell * ss), (0, 0, 0, 0))

    # 0: warm gold four-point star
    im = canvas()
    d = ImageDraw.Draw(im)
    c = cell * ss / 2
    # soft glow
    glow = Image.new("RGBA", im.size, (0, 0, 0, 0))
    ImageDraw.Draw(glow).ellipse((c - 17 * ss, c - 17 * ss, c + 17 * ss, c + 17 * ss), fill=(255, 214, 110, 120))
    glow = glow.filter(ImageFilter.GaussianBlur(5 * ss))
    im.alpha_composite(glow)
    d = ImageDraw.Draw(im)
    draw_star(d, c, c, 25 * ss, (255, 196, 66, 255), inner=0.20)
    draw_star(d, c, c, 17 * ss, (255, 231, 142, 255), inner=0.22)
    draw_star(d, c, c, 8.5 * ss, (255, 252, 232, 255), inner=0.25)
    sheet.paste(im.resize((cell, cell), Image.LANCZOS), (0, 0))

    # 1: pink heart
    im = canvas()
    glow = Image.new("RGBA", im.size, (0, 0, 0, 0))
    ImageDraw.Draw(glow).ellipse((c - 19 * ss, c - 18 * ss, c + 19 * ss, c + 20 * ss), fill=(255, 150, 190, 110))
    glow = glow.filter(ImageFilter.GaussianBlur(5 * ss))
    im.alpha_composite(glow)
    d = ImageDraw.Draw(im)
    draw_heart(d, c, c + 1 * ss, 22 * ss, (255, 128, 172, 255))
    draw_heart(d, c - 2 * ss, c - 2 * ss, 15 * ss, (255, 176, 205, 255))
    d.ellipse((c - 13 * ss, c - 13 * ss, c - 4 * ss, c - 4 * ss), fill=(255, 232, 240, 235))
    sheet.paste(im.resize((cell, cell), Image.LANCZOS), (cell, 0))

    # 2: blue four-point star
    im = canvas()
    glow = Image.new("RGBA", im.size, (0, 0, 0, 0))
    ImageDraw.Draw(glow).ellipse((c - 17 * ss, c - 17 * ss, c + 17 * ss, c + 17 * ss), fill=(120, 210, 255, 115))
    glow = glow.filter(ImageFilter.GaussianBlur(5 * ss))
    im.alpha_composite(glow)
    d = ImageDraw.Draw(im)
    draw_star(d, c, c, 24 * ss, (84, 178, 255, 255), inner=0.20)
    draw_star(d, c, c, 15 * ss, (164, 226, 255, 255), inner=0.22)
    draw_star(d, c, c, 6.5 * ss, (240, 252, 255, 255), inner=0.25)
    sheet.paste(im.resize((cell, cell), Image.LANCZOS), (cell * 2, 0))

    # 3: glassy bubble
    im = canvas()
    d = ImageDraw.Draw(im)
    d.ellipse((c - 21 * ss, c - 21 * ss, c + 21 * ss, c + 21 * ss), outline=(104, 198, 248, 255), width=int(round(3.6 * ss)))
    d.ellipse((c - 21 * ss, c - 21 * ss, c + 21 * ss, c + 21 * ss), fill=(110, 200, 250, 62))
    d.arc((c - 15 * ss, c - 15 * ss, c + 15 * ss, c + 15 * ss), 200, 260, fill=(245, 253, 255, 240), width=int(round(3.6 * ss)))
    d.ellipse((c - 10.5 * ss, c - 10 * ss, c - 5.5 * ss, c - 5 * ss), fill=(250, 254, 255, 250))
    sheet.paste(im.resize((cell, cell), Image.LANCZOS), (cell * 3, 0))

    path = RES / "fx.png"
    q = sheet.quantize(colors=256, method=Image.FASTOCTREE, dither=Image.Dither.NONE)
    q.save(path, optimize=True)
    return path, sheet


# --------------------------------- icons -----------------------------------
def make_icon():
    cut = Image.open(WORK / "cut2.png").convert("RGBA")
    # circular portrait: face + halo, centred on the head
    size = 512
    head = cut.crop((150, 0, 500, 350)).resize((size, size), Image.LANCZOS)
    bg = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    # radial sky-blue plate
    d = ImageDraw.Draw(bg)
    for i in range(size, 0, -1):
        t = i / size
        rr = int(60 + 45 * (1 - t))
        gg = int(130 + 80 * (1 - t))
        bb = int(225 + 25 * (1 - t))
        d.ellipse((size / 2 - i / 2, size / 2 - i / 2, size / 2 + i / 2, size / 2 + i / 2), fill=(rr, gg, bb, 255))
    plate = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    ImageDraw.Draw(plate).ellipse((18, 18, size - 18, size - 18), fill=(255, 255, 255, 255))
    bg.alpha_composite(plate)
    pic = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    pic.alpha_composite(head)
    # crop character inside a circle
    cmask = Image.new("L", (size, size), 0)
    ImageDraw.Draw(cmask).ellipse((28, 28, size - 28, size - 28), fill=255)
    pic.putalpha(Image.composite(pic.getchannel("A"), Image.new("L", (size, size), 0), cmask))
    bg.alpha_composite(pic)
    bg = bg.resize((256, 256), Image.LANCZOS)
    bg = bg.quantize(colors=128, method=Image.FASTOCTREE, dither=Image.Dither.NONE)
    ico = RES / "app.ico"
    bg.save(ico, format="ICO", sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
    bg.convert("RGBA").save(WORK / "icon_preview.png")
    return ico


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    # --- pet ---------------------------------------------------------------
    cut = Image.open(WORK / "cut2.png").convert("RGBA")
    # clean faint alpha noise, then resize to the display master (aspect preserved)
    import numpy as np
    arr = np.asarray(cut).copy()
    arr[..., 3][arr[..., 3] < 4] = 0
    cut = Image.fromarray(arr, "RGBA")
    target_w = 512
    target_h = round(target_w * cut.height / cut.width)
    pet = cut.resize((target_w, target_h), Image.LANCZOS)
    q = pet.quantize(colors=256, method=Image.FASTOCTREE, dither=Image.Dither.FLOYDSTEINBERG)
    q.save(RES / "pet.png", optimize=True)
    pet.save(WORK / "pet_rgba_master.png")
    print("pet", pet.size, "px", (RES / "pet.png").stat().st_size, "bytes")

    # --- fx ----------------------------------------------------------------
    path, sheet = make_fx()
    sheet.save(WORK / "fx_preview.png")
    print("fx", path.stat().st_size, "bytes")

    # --- bubbles -----------------------------------------------------------
    font_path = find_font()
    print("bubble font:", Path(font_path).name)
    previews = []
    for i, phrase in enumerate(PHRASES):
        path, comp = make_bubble(phrase, font_path, i)
        previews.append(comp)
        print(f"bubble {i:02d}", comp.size, path.stat().st_size, "bytes", phrase)

    # contact sheet on a calm desktop-like background
    max_w = max(im.width for im in previews)
    total_h = sum(im.height + 10 for im in previews) + 20
    sheet_bg = Image.new("RGBA", (max_w + 40, total_h), (44, 62, 88, 255))
    y = 12
    for im in previews:
        sheet_bg.alpha_composite(im, (20, y))
        y += im.height + 10
    sheet_bg.convert("RGB").save(WORK / "bubbles_preview.jpg", quality=94)

    # --- icon --------------------------------------------------------------
    ico = make_icon()
    print("icon", ico.stat().st_size, "bytes")


if __name__ == "__main__":
    main()
