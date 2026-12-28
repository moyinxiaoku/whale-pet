"""Compose README preview images from deterministic final-build snapshots.

Usage: python tools/make_preview.py
Runs dist/大肥鱼桌宠.exe with --snapshot for shots 0..18, then writes
docs/preview.png, docs/states.jpg, docs/idle.jpg and docs/actions.jpg.
This is a documentation-only helper; the pet never needs Python at runtime.
"""
from pathlib import Path
import sys

import struct
import subprocess

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parent.parent
SHOTS = ROOT / "build" / "snapshots"
DOCS = ROOT / "docs"
DOCS.mkdir(parents=True, exist_ok=True)

FONT_REG = r"C:\Windows\Fonts\msyh.ttc"
FONT_BOLD = r"C:\Windows\Fonts\msyhbd.ttc"


def font(path, size, fallback_index=0):
    try:
        return ImageFont.truetype(path, size, index=fallback_index)
    except OSError:
        return ImageFont.truetype(r"C:\Windows\Fonts\segoeui.ttf", size)


def snap_rgba(name):
    """Load a DSHP raw snapshot (premultiplied BGRA) as straight-alpha RGBA."""
    data = (SHOTS / name).read_bytes()
    magic, w, h = struct.unpack("<4sII", data[:12])
    if magic != b"DSHP":
        raise SystemExit(f"bad snapshot {name}")
    arr = np.frombuffer(data, dtype=np.uint8, count=w * h * 4, offset=12).reshape(h, w, 4)
    bgr = arr[..., :3].astype(np.float32)
    a = arr[..., 3].astype(np.float32)
    a3 = np.maximum(a[..., None] / 255.0, 1e-4)
    rgb = np.clip(bgr / a3, 0, 255)
    rgba = np.dstack([rgb[..., 2], rgb[..., 1], rgb[..., 0], a]).round().astype(np.uint8)
    return Image.fromarray(rgba, "RGBA")


def make_snapshots():
    """Ask the release exe for deterministic frames, so no raw files are stored."""
    SHOTS.mkdir(parents=True, exist_ok=True)
    exe = ROOT / "dist" / "大肥鱼桌宠.exe"
    if not exe.exists():
        raise SystemExit("dist/大肥鱼桌宠.exe not found; run tools/build.ps1 first")
    for shot in range(19):
        subprocess.run(
            [str(exe), "--snapshot", str(SHOTS / f"rel_{shot}.raw"), "--shot", str(shot)],
            check=True,
            timeout=20,
        )


def gradient(w, h, top, bottom):
    im = Image.new("RGB", (w, h))
    px = im.load()
    for y in range(h):
        t = y / max(1, h - 1)
        c = tuple(int(top[i] + (bottom[i] - top[i]) * t) for i in range(3))
        for x in range(w):
            px[x, y] = c
    return im


def hero():
    w, h = 1160, 660
    bg = gradient(w, h, (247, 252, 255), (214, 236, 255))
    # soft decorative circles
    overlay = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    od = ImageDraw.Draw(overlay)
    od.ellipse((770, -110, 1230, 350), fill=(255, 255, 255, 115))
    od.ellipse((640, 430, 980, 770), fill=(173, 219, 255, 120))
    od.ellipse((-120, 470, 250, 840), fill=(255, 255, 255, 110))
    overlay = overlay.filter(ImageFilter.GaussianBlur(38))
    bg = Image.alpha_composite(bg.convert("RGBA"), overlay)

    pet = snap_rgba("rel_0.raw")
    # soft contact shadow + white glow behind the sticker
    glow = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse((710, 520, 1110, 600), fill=(31, 86, 140, 70))
    glow = glow.filter(ImageFilter.GaussianBlur(22))
    bg = Image.alpha_composite(bg, glow)
    px, py = 640, 95
    bg.alpha_composite(pet, (px, py))

    d = ImageDraw.Draw(bg)
    f_title = font(FONT_BOLD, 66)
    f_sub = font(FONT_REG, 27)
    f_hi = font(FONT_BOLD, 22)
    f_body = font(FONT_REG, 20)
    d.text((70, 94), "大肥鱼桌宠", font=f_title, fill=(23, 55, 94))
    d.text((74, 188), "一只住在桌面上的鲸鱼女仆", font=f_sub, fill=(54, 96, 139))
    d.rounded_rectangle((72, 246, 300, 284), radius=19, fill=(51, 132, 214))
    d.text((92, 252), "单文件 · 绿色免安装", font=font(FONT_REG, 19), fill=(255, 255, 255))

    exe_kb = (ROOT / "dist" / "大肥鱼桌宠.exe").stat().st_size / 1024
    lines = [
        (f"{int(exe_kb + 0.5)} KB", "Win32 原生单文件，绿色免安装"),
        ("≈ 4 MB", "空闲私有内存；工作集约 14 MB"),
        ("≈ 11%", "单核占用（22 FPS 待机 / 38 FPS 互动）"),
        ("50–200%", "右键菜单或 Ctrl+滚轮调大小，自动记住"),
        ("8 种动作", "自然眨眼/张望 + 伸懒腰、转圈、跳舞等"),
    ]
    y = 334
    for head, body in lines:
        d.ellipse((74, y + 9, 86, y + 21), fill=(51, 132, 214))
        d.text((98, y), head, font=f_hi, fill=(23, 55, 94))
        d.text((236, y + 1), body, font=f_body, fill=(55, 87, 118))
        y += 44
    d.text((74, 606), "左键摸摸 · 拖动搬家 · 拖文件可打开/移到回收站 · 右键「表演时间」点播", font=font(FONT_REG, 18), fill=(80, 111, 141))
    out = DOCS / "preview.png"
    bg.convert("RGB").save(out, optimize=True)
    return out


def states():
    labels = [
        ("rel_0.raw", "待机", "轻轻浮动、呼吸摇摆"),
        ("rel_1.raw", "问好", "“大肥鱼来陪你啦～”"),
        ("rel_2.raw", "被摸", "“嘿嘿，被你抓到啦～”"),
        ("rel_3.raw", "比心", "“送你一颗大大的爱心！”"),
    ]
    cw, ch, lh = 500, 458, 56
    canvas = Image.new("RGB", (cw * 2, (ch + lh) * 2), (236, 246, 255))
    d = ImageDraw.Draw(canvas)
    f_lab = font(FONT_BOLD, 24)
    f_sub = font(FONT_REG, 17)
    for i, (name, title, sub) in enumerate(labels):
        col, row = i % 2, i // 2
        x0, y0 = col * cw, row * (ch + lh)
        # per-panel vertical gradient
        panel = gradient(cw, ch, (245, 251, 255) if i % 2 == 0 else (238, 248, 255), (206, 231, 253))
        pet = snap_rgba(name)
        panel.paste(pet, (0, 0), pet)
        canvas.paste(panel, (x0, y0))
        d.rectangle((x0, y0 + ch, x0 + cw, y0 + ch + lh), fill=(250, 253, 255))
        d.text((x0 + 22, y0 + ch + 10), title, font=f_lab, fill=(23, 55, 94))
        d.text((x0 + 104, y0 + ch + 19), sub, font=f_sub, fill=(74, 105, 135))
    out = DOCS / "states.jpg"
    canvas.save(out, quality=86, optimize=True, progressive=True)
    return out


def actions():
    labels = [
        ("rel_8.raw", "伸懒腰", "“伸个懒腰～舒服！”"),
        ("rel_9.raw", "转圈圈", "“转圈圈～看我转！”"),
        ("rel_10.raw", "跳舞", "“音乐响起来啦～跳舞！”"),
        ("rel_11.raw", "打盹", "“呼…呼…打个盹～”"),
        ("rel_12.raw", "躲猫猫", "“找到你啦！”"),
        ("rel_14.raw", "蹦蹦跳", "“蹦蹦跳跳，心情超好！”"),
        ("rel_15.raw", "摇呀摇", "“像海草一样摇呀摇～”"),
        ("rel_16.raw", "东张西望", "“左看看，右看看…”"),
        ("rel_6.raw", "干饭", "“啊呜～一大碗米饭！”"),
    ]
    cw, ch, lh = 500, 458, 56
    cols = 3
    rows = 3
    canvas = Image.new("RGB", (cw * cols, (ch + lh) * rows), (236, 246, 255))
    d = ImageDraw.Draw(canvas)
    f_lab = font(FONT_BOLD, 24)
    f_sub = font(FONT_REG, 17)
    for i, (name, title, sub) in enumerate(labels):
        col, row = i % cols, i // cols
        x0, y0 = col * cw, row * (ch + lh)
        panel = gradient(cw, ch, (245, 251, 255) if i % 2 == 0 else (238, 248, 255), (206, 231, 253))
        pet = snap_rgba(name)
        panel.paste(pet, (0, 0), pet)
        canvas.paste(panel, (x0, y0))
        d.rectangle((x0, y0 + ch, x0 + cw, y0 + ch + lh), fill=(250, 253, 255))
        d.text((x0 + 22, y0 + ch + 10), title, font=f_lab, fill=(23, 55, 94))
        d.text((x0 + 118, y0 + ch + 19), sub, font=f_sub, fill=(74, 105, 135))
    out = DOCS / "actions.jpg"
    canvas.save(out, quality=86, optimize=True, progressive=True)
    return out


def idle():
    labels = [
        ("rel_0.raw", "安静待机", "轻轻呼吸、身体慢慢摇摆"),
        ("rel_17.raw", "自然眨眼", "隔几秒眨一次，偶尔连眨两下"),
        ("rel_18.raw", "歪头张望", "不时东张西望，像在观察你"),
    ]
    cw, ch, lh = 500, 458, 56
    cols = 3
    canvas = Image.new("RGB", (cw * cols, ch + lh), (236, 246, 255))
    d = ImageDraw.Draw(canvas)
    f_lab = font(FONT_BOLD, 24)
    f_sub = font(FONT_REG, 17)
    for i, (name, title, sub) in enumerate(labels):
        x0, y0 = i * cw, 0
        panel = gradient(cw, ch, (245, 251, 255) if i % 2 == 0 else (238, 248, 255), (206, 231, 253))
        pet = snap_rgba(name)
        panel.paste(pet, (0, 0), pet)
        canvas.paste(panel, (x0, y0))
        d.rectangle((x0, y0 + ch, x0 + cw, y0 + ch + lh), fill=(250, 253, 255))
        d.text((x0 + 22, y0 + ch + 10), title, font=f_lab, fill=(23, 55, 94))
        d.text((x0 + 134, y0 + ch + 19), sub, font=f_sub, fill=(74, 105, 135))
    out = DOCS / "idle.jpg"
    canvas.save(out, quality=86, optimize=True, progressive=True)
    return out


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    make_snapshots()
    for out in (hero(), states(), idle(), actions()):
        print(out.name, out.stat().st_size, "bytes")


if __name__ == "__main__":
    main()
