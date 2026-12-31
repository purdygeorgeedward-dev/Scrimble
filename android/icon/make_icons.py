#!/usr/bin/env python3
# 2026-12-31: use the owner's approved complete red-S/paper artwork.
# Keep the source PNG unchanged. Generate only Android-required sizes and masks.
import math
from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "icon" / "scrimble-icon-512.png"
RES = ROOT / "package-source" / "res"
DENSITIES = {"mdpi": 1.0, "hdpi": 1.5, "xhdpi": 2.0, "xxhdpi": 3.0, "xxxhdpi": 4.0}
src = Image.open(SRC).convert("RGBA")
W, H = src.size
assert (W, H) == (512, 512), "Approved launcher artwork must be 512x512"
p = src.load()

# Retain the source's paper texture, depth and original contact shadow together.
# Scale the complete composite so the red letter fits Android's 66dp safe circle.
# Padding is edge extension of the supplied artwork, not a redrawn background.
sig = Image.new("L", src.size)
mp = sig.load()
max_dist = 0.0
for y in range(H):
    for x in range(W):
        r, g, b, a = p[x, y]
        redness = r - max(g, b)
        if redness > 40 and a:
            mp[x, y] = min(a, int(min(255, redness * 255 / 180)))
            max_dist = max(max_dist, math.hypot(x - (W - 1)/2, y - (H - 1)/2))
assert max_dist > 0
safe_radius = (66.0 / 2) / 108.0 * W
scale = min(1.0, (safe_radius - 2) / max_dist)
side = int(W * scale)
small = src.resize((side, side), Image.Resampling.LANCZOS)
offset = (W - side) // 2
sp = small.load()
# Extend existing edge pixels through the adaptive icon bleed area.
bg = Image.new("RGBA", src.size)
bp = bg.load()
for y in range(H):
    for x in range(W):
        bp[x,y] = sp[min(side-1,max(0,x-offset)),min(side-1,max(0,y-offset))]
# Keep the full approved composite on a single layer; avoid extracting the
# letter or losing its shadow. Adaptive foreground can be transparent.
fg = Image.new("RGBA", src.size, (0,0,0,0))
mono_mask = Image.new("L", src.size, 0)
mono_mask.paste(sig.resize((side,side), Image.Resampling.LANCZOS),(offset,offset))
mono = Image.new("RGBA", src.size, (255,255,255,0))
mono.putalpha(mono_mask)

# Legacy square icons use the unmodified source composition. The legacy round
# variant uses the same safe central 72dp view as adaptive launchers.
crop_side = round(W*72/108)
c = (W-crop_side)//2
round_icon = bg.crop((c,c,c+crop_side,c+crop_side)).resize(src.size,Image.Resampling.LANCZOS)
circle = Image.new("L",src.size,0)
ImageDraw.Draw(circle).ellipse((0,0,W-1,H-1),fill=255)
round_icon.putalpha(circle)

def save(img, folder, name, size):
    d=RES/folder
    d.mkdir(parents=True,exist_ok=True)
    img.resize((size,size),Image.Resampling.LANCZOS).save(d/name,optimize=True)

for name,k in DENSITIES.items():
    folder="mipmap-"+name
    save(src,folder,"ic_launcher.png",int(48*k))
    save(round_icon,folder,"ic_launcher_round.png",int(48*k))
    save(bg,folder,"ic_launcher_background.png",int(108*k))
    save(fg,folder,"ic_launcher_foreground.png",int(108*k))
    save(mono,folder,"ic_launcher_monochrome.png",int(108*k))

adaptive = """<?xml version="1.0" encoding="utf-8"?>
<!-- 2026-12-31: complete approved paper artwork, with Android safe zone -->
<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">
    <background android:drawable="@mipmap/ic_launcher_background" />
    <foreground android:drawable="@mipmap/ic_launcher_foreground" />
    <monochrome android:drawable="@mipmap/ic_launcher_monochrome" />
</adaptive-icon>
"""
d=RES/"mipmap-anydpi-v26"
d.mkdir(parents=True,exist_ok=True)
for name in ("ic_launcher.xml","ic_launcher_round.xml"):
    (d/name).write_text(adaptive,encoding="utf-8")
print("Approved composite scaled within Android safe circle:", round(scale,3))
