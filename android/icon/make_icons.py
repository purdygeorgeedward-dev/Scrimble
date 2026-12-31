#!/usr/bin/env python3
# RESTART 2026-12-26: makes the Android launcher icons from the owner's icon (red serif S on a half black, half white
# square, android/icon/scrimble-icon-512.png). Owner, Dec 26: "Yes" to putting it in as the app icon on android-restart.
# Based on android-port's android/icon/make_icons.py (Dec 22). Run from the repo root: python3 android/icon/make_icons.py
# (needs Pillow). Writes android/package-source/res/mipmap-*/.
# 2026-12-26: owner sent the glossy, shaded red S ("The s is the new icon.", "Push all of it and build it"). It is now
# scrimble-icon-512.png; the earlier flat S is kept as scrimble-icon-512-flat.png. The S layer now keeps the icon's own
# shading instead of one flat red.
import math
import os
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "icon", "scrimble-icon-512.png")
RES = os.path.join(ROOT, "package-source", "res")

# launcher icon sizes (48 dp) and adaptive layer sizes (108 dp) per density
DENSITIES = {"mdpi": 1.0, "hdpi": 1.5, "xhdpi": 2.0, "xxhdpi": 3.0, "xxxhdpi": 4.0}

src = Image.open(SRC).convert("RGBA")
W, H = src.size
px = src.load()

# The S: the red pixels of the icon, as a soft mask, drawn in the icon's own red.
s_mask = Image.new("L", src.size, 0)
mp = s_mask.load()
max_dist = 0.0
for y in range(H):
    for x in range(W):
        r, g, b, a = px[x, y]
        redness = r - max(g, b)
        if redness > 40:
            mp[x, y] = min(255, int(redness * 255 / 180))
            max_dist = max(max_dist, math.hypot(x - W / 2 + 0.5, y - H / 2 + 0.5))
# red = (249, 2, 1, 255)
# s_layer = Image.new("RGBA", src.size, (0, 0, 0, 0))
# s_layer.paste(Image.new("RGBA", src.size, red), (0, 0), s_mask)
s_layer = Image.new("RGBA", src.size, (0, 0, 0, 0))
s_layer.paste(src, (0, 0), s_mask)

# Background layer: black left, white right, split where the icon splits it (full bleed, 108 dp).
split = W // 2
for x in range(W):
    if px[x, 5][0] > 128:
        split = x
        break
bg = Image.new("RGBA", src.size, (255, 255, 255, 255))
ImageDraw.Draw(bg).rectangle([0, 0, split - 1, H], fill=(0, 0, 0, 255))

# Foreground layer: every pixel of the S kept inside Android's safe zone, the 66 dp circle in the middle of the
# 108 dp layer, so no launcher mask (circle, squircle, teardrop) cuts it.
safe_radius = (66.0 / 2) / 108.0 * W
scale = min(1.0, safe_radius / max_dist)
small = s_layer.resize((max(1, int(W * scale)), max(1, int(H * scale))), Image.LANCZOS)
fg = Image.new("RGBA", src.size, (0, 0, 0, 0))
fg.paste(small, ((W - small.width) // 2, (H - small.height) // 2), small)

# Monochrome layer for themed icons (Android 13+): the S shape only.
mono = Image.new("RGBA", src.size, (0, 0, 0, 0))
mono.paste(Image.new("RGBA", src.size, (255, 255, 255, 255)), (0, 0), fg.split()[3])

def save(img, folder, name, size):
    d = os.path.join(RES, folder)
    os.makedirs(d, exist_ok=True)
    img.resize((size, size), Image.LANCZOS).save(os.path.join(d, name), optimize=True)

# Older launchers: the whole square as drawn, and a round version.
circle = Image.new("L", src.size, 0)
ImageDraw.Draw(circle).ellipse([0, 0, W - 1, H - 1], fill=255)
round_icon = Image.new("RGBA", src.size, (0, 0, 0, 0))
round_icon.paste(src, (0, 0), circle)

for name, k in DENSITIES.items():
    folder = "mipmap-" + name
    save(src, folder, "ic_launcher.png", int(48 * k))
    save(round_icon, folder, "ic_launcher_round.png", int(48 * k))
    save(bg, folder, "ic_launcher_background.png", int(108 * k))
    save(fg, folder, "ic_launcher_foreground.png", int(108 * k))
    save(mono, folder, "ic_launcher_monochrome.png", int(108 * k))

adaptive = """<?xml version="1.0" encoding="utf-8"?>
<!-- RESTART 2026-12-26: made by android/icon/make_icons.py -->
<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">
    <background android:drawable="@mipmap/ic_launcher_background" />
    <foreground android:drawable="@mipmap/ic_launcher_foreground" />
    <monochrome android:drawable="@mipmap/ic_launcher_monochrome" />
</adaptive-icon>
"""
d = os.path.join(RES, "mipmap-anydpi-v26")
os.makedirs(d, exist_ok=True)
for n in ("ic_launcher.xml", "ic_launcher_round.xml"):
    with open(os.path.join(d, n), "w") as f:
        f.write(adaptive)
print("split at x =", split, "of", W, "; S scaled to", round(scale, 3), "in the adaptive foreground")
