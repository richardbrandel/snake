#!/usr/bin/env python3
"""Generate assets/snake_icon.png. Run from the repo root: python3 tools/make_icon.py"""
from PIL import Image, ImageDraw

S = 256
img = Image.new('RGBA', (S, S), (0, 0, 0, 0))
d = ImageDraw.Draw(img)
d.ellipse((4, 4, S - 4, S - 4), fill=(8, 18, 8, 255), outline=(40, 90, 40, 255), width=4)
d.ellipse((38, 40, 218, 210), fill=(46, 92, 30, 255), outline=(18, 40, 12, 255), width=4)
d.polygon([(60, 78), (108, 92), (104, 104), (58, 96)], fill=(20, 44, 14, 255))
d.polygon([(196, 78), (148, 92), (152, 104), (198, 96)], fill=(20, 44, 14, 255))
for cx in (88, 168):
    d.ellipse((cx - 26, 80, cx + 26, 130), fill=(226, 205, 60, 255), outline=(20, 30, 10, 255), width=3)
    d.ellipse((cx - 9, 95, cx + 9, 119), fill=(6, 6, 4, 255))
    d.ellipse((cx - 3, 99, cx + 3, 106), fill=(240, 240, 230, 255))
d.ellipse((52, 138, 204, 208), fill=(70, 6, 10, 255), outline=(16, 8, 6, 255), width=3)
for i in range(7):
    x = 70 + i * 19
    d.polygon([(x, 146), (x + 15, 146), (x + 7, 170)], fill=(240, 235, 210, 255))
    d.polygon([(x + 2, 200), (x + 14, 200), (x + 8, 180)], fill=(240, 235, 210, 255))
d.polygon([(120, 202), (136, 202), (128, 226)], fill=(190, 40, 60, 255))
img.save('assets/snake_icon.png')
print('assets/snake_icon.png', img.size)
