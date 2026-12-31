#!/usr/bin/env python3
"""Draws docs/cover.png (the box, 160x216) and docs/hero.png (the home screen's hero, no text): python3 cover.py"""
import os
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "tools"))
from metadata import glyph  # noqa: E402

K, W = (0, 0, 0), (255, 255, 255)
GOLD, CREAM, GDARK = (255, 190, 50), (255, 229, 165), (150, 100, 0)
GREY, LIGHT, SDARK = (176, 176, 184), (236, 236, 240), (92, 92, 104)
WALL, WOOD, WOODL, WOODD = (20, 52, 92), (136, 112, 0), (232, 200, 96), (70, 50, 0)
BLUE, PINK, SKY = (56, 188, 255), (255, 170, 180), (56, 150, 230)


def cat(d, x, y, body, belly, dark, look, stripes):
    """a cat's head and paws over the edge of a shelf; x = middle, y = the shelf"""
    for s in (-1, 1):
        d.polygon([(x + s * 33, y - 30), (x + s * 30, y - 68), (x + s * 8, y - 48)], fill=body, outline=K, width=2)
        d.polygon([(x + s * 28, y - 40), (x + s * 27, y - 59), (x + s * 15, y - 48)], fill=PINK)
    d.ellipse([x - 36, y - 54, x + 36, y + 4], fill=body, outline=K, width=2)
    if stripes:
        for dx in (-9, 0, 9):
            d.rectangle([x + dx - 1, y - 51 + abs(dx) // 6, x + dx + 2, y - 40 - abs(dx) // 3], fill=dark)
        for s in (-1, 1):
            for j in (0, 8):
                d.line([(x + s * 33, y - 22 + j), (x + s * 24, y - 20 + j)], fill=dark, width=3)
    d.ellipse([x - 17, y - 24, x + 17, y + 1], fill=belly)
    for s in (-1, 1):
        cx = x + s * 15
        d.ellipse([cx - 9, y - 41, cx + 9, y - 21], fill=W, outline=K, width=2)
        d.ellipse([cx - 4 + look, y - 38, cx + 4 + look, y - 24], fill=K)
        d.rectangle([cx - 2 + look, y - 36, cx + look, y - 34], fill=W)
        for j in (-3, 3):
            d.line([(x + s * 20, y - 13 + j // 2), (x + s * 42, y - 13 + j * 2)], fill=K if body == GOLD else W, width=1)
    d.polygon([(x - 4, y - 20), (x + 4, y - 20), (x, y - 15)], fill=PINK, outline=K)
    d.arc([x - 9, y - 18, x, y - 9], 0, 180, fill=K, width=2)
    d.arc([x, y - 18, x + 9, y - 9], 0, 180, fill=K, width=2)


def paw(d, x, y, body, belly):
    d.rounded_rectangle([x - 9, y - 9, x + 9, y + 9], 7, fill=body, outline=K, width=2)
    d.rectangle([x - 5, y + 3, x + 5, y + 6], fill=belly)
    for dx in (-3, 3):
        d.line([(x + dx, y + 2), (x + dx, y + 7)], fill=K)


def shelf(d, x0, x1, y):
    d.rectangle([x0, y, x1, y + 12], fill=WOOD, outline=K, width=2)
    d.rectangle([x0 + 2, y + 2, x1 - 2, y + 4], fill=WOODL)


def vase(size=76, angle=-28):
    m = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    d = ImageDraw.Draw(m)
    c = size // 2
    d.rectangle([c - 10, c - 27, c + 10, c - 21], fill=W, outline=K, width=2)
    d.rectangle([c - 6, c - 22, c + 6, c - 10], fill=BLUE, outline=K, width=2)
    d.ellipse([c - 18, c - 14, c + 18, c + 22], fill=BLUE, outline=K, width=2)
    d.rectangle([c - 16, c, c + 16, c + 7], fill=W)
    for i in range(-14, 15, 7):
        d.rectangle([c + i, c + 2, c + i + 2, c + 5], fill=BLUE)
    d.rectangle([c - 10, c + 20, c + 10, c + 25], fill=W, outline=K, width=2)
    return m.rotate(angle, Image.NEAREST)


def window(d, x, y, w, h):
    d.rectangle([x, y, x + w, y + h], fill=W, outline=K, width=2)
    d.rectangle([x + 5, y + 5, x + w - 5, y + h - 5], fill=SKY)
    d.ellipse([x + w - 30, y + 10, x + w - 12, y + 28], fill=CREAM)
    d.rectangle([x + w // 2 - 2, y + 4, x + w // 2 + 1, y + h - 4], fill=W)
    d.rectangle([x + 4, y + h // 2 - 2, x + w - 4, y + h // 2 + 1], fill=W)


def title(im, text, y, s):
    """the kit's letters, cream over gold, with a thick black edge"""
    d = ImageDraw.Draw(im)
    x = (im.width - (len(text) * 6 - 1) * s) // 2
    cells = []
    for ch in text:
        rows, top = glyph(ch)
        if ch == "Ķ":
            rows = rows + [".#..."]             # a clear comma under it, also at 44 x 60
        cells += [(x + i * s, y + (j - top) * s, j - top) for j, r in enumerate(rows) for i, v in enumerate(r) if v == "#"]
        x += 6 * s
    for a, b, _ in cells:
        d.rectangle([a - 3, b - 3, a + s + 2, b + s + 3], fill=K)
    for a, b, j in cells:
        d.rectangle([a, b, a + s - 1, b + s - 1], fill=CREAM if j < 3 else GOLD)


def cover():
    im = Image.new("RGB", (160, 216), WALL)
    d = ImageDraw.Draw(im)
    shelf(d, -4, 164, 154)
    cat(d, 44, 155, GREY, LIGHT, SDARK, 4, True)
    cat(d, 117, 155, GOLD, CREAM, GDARK, -4, False)
    shelf(d, -4, 164, 154)
    for x, b, l in ((22, GREY, LIGHT), (62, GREY, LIGHT), (100, GOLD, CREAM), (138, GOLD, CREAM)):
        paw(d, x, 158, b, l)
    v = vase()
    im.paste(v, (42, 151), v)
    title(im, "KAĶU", 8, 5)
    title(im, "NEDARBI", 63, 3)
    ImageDraw.Draw(im).rectangle([0, 0, 159, 215], outline=K, width=2)
    return im


def hero():
    im = Image.new("RGB", (256, 144), WALL)
    d = ImageDraw.Draw(im)
    window(d, 18, 14, 74, 66)
    cat(d, 148, 81, GREY, LIGHT, SDARK, 4, True)
    cat(d, 218, 81, GOLD, CREAM, GDARK, -4, False)
    shelf(d, 100, 260, 80)
    for x, b, l in ((126, GREY, LIGHT), (166, GREY, LIGHT), (201, GOLD, CREAM), (239, GOLD, CREAM)):
        paw(d, x, 84, b, l)
    v = vase(70)
    im.paste(v, (149, 74), v)
    return im


if __name__ == "__main__":
    os.makedirs(os.path.join(HERE, "docs"), exist_ok=True)
    cover().save(os.path.join(HERE, "docs", "cover.png"))
    h = Image.new("RGB", (256, 240), WALL)      # the kit cuts the middle 144 rows out of a 256x240 picture
    h.paste(hero(), (0, 48))
    h.save(os.path.join(HERE, "docs", "hero.png"))
