#!/usr/bin/env python3
# SCRIMBLE 2026-12-22: makes the Android launcher icons from the owner's icon (red serif S on a black and white
# vertical split, android/icon/scrimble-icon-1024.png). Owner, Dec 22: "Replace the icon with the S on black and
# white vertical stripe design." Run from the repo root: python3 android/icon/make_icons.py  (needs Pillow)
import os
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "icon", "scrimble-icon-1024.png")
RES = os.path.join(ROOT, "package-source", "res")

# launcher icon sizes (48 dp) and adaptive layer sizes (108 dp) per density
DENSITIES = {"mdpi": 1.0, "hdpi": 1.5, "xhdpi": 2.0, "xxhdpi": 3.0, "xxxhdpi": 4.0}

src = Image.open(SRC).convert("RGBA")
W, H = src.size

# The S: the red pixels of the icon.
px = src.load()
s_mask = Image.new("L", src.size, 0)
mp = s_mask.load()
for y in range(H):
    for x in range(W):
        r, g, b, a = px[x, y]
        redness = r - max(g, b)
        if redness > 40:
            mp[x, y] = min(255, int(redness * 255 / 180))
red = (0xD5, 0x1A, 0x21, 255)
s_layer = Image.new("RGBA", src.size, (0, 0, 0, 0))
s_layer.paste(Image.new("RGBA", src.size, red), (0, 0), s_mask)

# Background layer: the black and white split, split where the icon splits it.
split = W // 2
for x in range(W):
    if px[x, 5][0] > 128:
        split = x
        break
bg = Image.new("RGBA", src.size, (255, 255, 255, 255))
ImageDraw.Draw(bg).rectangle([0, 0, split - 1, H], fill=(0, 0, 0, 255))

# Foreground layer: Android shows the middle 72 of 108 dp of an adaptive icon, so the S is scaled to 2/3
# to look the same size as on the flat icon.
scale = 72.0 / 108.0
small = s_layer.resize((int(W * scale), int(H * scale)), Image.LANCZOS)
fg = Image.new("RGBA", src.size, (0, 0, 0, 0))
fg.paste(small, ((W - small.width) // 2, (H - small.height) // 2), small)

# Monochrome layer for themed icons (Android 13+): the S shape only.
mono = Image.new("RGBA", src.size, (0, 0, 0, 0))
mono.paste(Image.new("RGBA", src.size, (255, 255, 255, 255)), (0, 0), fg.split()[3])

def save(img, folder, name, size):
    d = os.path.join(RES, folder)
    os.makedirs(d, exist_ok=True)
    img.resize((size, size), Image.LANCZOS).save(os.path.join(d, name), optimize=True)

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
<!-- SCRIMBLE 2026-12-22: made by android/icon/make_icons.py -->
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
print("split at x =", split, "of", W)
