#!/usr/bin/env python3
# SCRIMBLE 2026-12-22: Scrimble's start-up splash pictures (replace Scribus's) from the icon.
# Run from the repo root: python3 android/icon/make_splash.py  (needs Pillow and DejaVu fonts)
import os
from PIL import Image, ImageDraw, ImageFont
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
icon = Image.open(os.path.join(ROOT, "android", "icon", "scrimble-icon-1024.png")).convert("RGBA").resize((200, 200), Image.LANCZOS)
serif = "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf"
sans = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
out_dir = os.path.join(ROOT, "resources", "iconsets", "1_7_0", "images")
for name, bg, fg, sub in (("light", (255, 255, 255, 255), (30, 30, 30, 255), (90, 90, 90, 255)),
                          ("dark", (34, 34, 34, 255), (240, 240, 240, 255), (170, 170, 170, 255))):
    img = Image.new("RGBA", (490, 454), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, 475, 409], fill=bg)  # Scribus's splash area is 476 x 410 at the top left
    img.paste(icon, (138, 40), icon)
    d.rectangle([137, 39, 338, 240], outline=(150, 150, 150, 255), width=1)  # keeps the white half visible
    title = ImageFont.truetype(serif, 58)
    tw = d.textlength("Scrimble", font=title)
    d.text(((476 - tw) / 2, 262), "Scrimble", font=title, fill=fg)
    small = ImageFont.truetype(sans, 18)
    t2 = "Page layout for your phone"
    d.text(((476 - d.textlength(t2, font=small)) / 2, 340), t2, font=small, fill=sub)
    img.save(os.path.join(out_dir, "scrimble_splash_%s.png" % name), optimize=True)
