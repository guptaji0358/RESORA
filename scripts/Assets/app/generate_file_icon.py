"""Generates resora-file.ico: the document icon for .resora files.

A folded-corner page carrying the RESORA mark (geometry shared with resora.ico through
generate_icon.cells) and a ".RESORA" extension badge in the mark's accent colour. The badge text
is drawn only at 48 px and up, where it is legible. Needs Pillow >= 10.1 (sized default font).

Run from anywhere: python scripts/Assets/app/generate_file_icon.py
"""
from __future__ import annotations

from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

from generate_icon import INK, cells  # sibling module; this script's folder is sys.path[0]

HERE = Path(__file__).resolve().parent
PAGE = (250, 248, 244)
FOLD = (214, 209, 200)
SIZES = [16, 24, 32, 48, 64, 128, 256]
SUPERSAMPLE = 8
TEXT_MIN_SIZE = 48
BADGE_TEXT = "RESORA"


def _font(px: int) -> ImageFont.FreeTypeFont | ImageFont.ImageFont:
    for name in ("arialbd.ttf", "arial.ttf"):
        try:
            return ImageFont.truetype(name, px)
        except OSError:
            continue
    return ImageFont.load_default(size=px)


def _accent() -> tuple[int, int, int]:
    """The most saturated colour of the mark (its ember cell), used for the badge."""
    return max((c[4] for c in cells()), key=lambda rgb: max(rgb) - min(rgb))


def render(size: int) -> Image.Image:
    big = size * SUPERSAMPLE
    img = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    x0, y0 = big * 0.14, big * 0.03
    x1, y1 = big * 0.86, big * 0.97
    w, h = x1 - x0, y1 - y0
    fold = w * 0.24
    line = max(1, round(big * 0.012))

    page = [(x0, y0), (x1 - fold, y0), (x1, y0 + fold), (x1, y1), (x0, y1)]
    d.polygon(page, fill=PAGE + (255,), outline=INK + (255,), width=line)
    d.polygon([(x1 - fold, y0), (x1 - fold, y0 + fold), (x1, y0 + fold)],
              fill=FOLD + (255,), outline=INK + (255,), width=line)

    tile = w * 0.56
    tx0 = (x0 + x1 - tile) / 2
    ty0 = y0 + h * 0.12
    d.rounded_rectangle([tx0, ty0, tx0 + tile, ty0 + tile], radius=tile * 0.08, fill=INK + (255,))
    pad = tile * 0.12
    unit = (tile - 2 * pad) / 16
    for x, y, cw, ch, rgb, opacity in cells():
        colour = tuple(round(INK[i] + (rgb[i] - INK[i]) * opacity) for i in range(3))
        d.rectangle([tx0 + pad + x * unit, ty0 + pad + y * unit,
                     tx0 + pad + (x + cw) * unit - 1, ty0 + pad + (y + ch) * unit - 1],
                    fill=colour + (255,))

    bx0, bx1 = x0 + w * 0.14, x1 - w * 0.14
    by1 = y1 - h * 0.06
    by0 = by1 - h * 0.20
    d.rounded_rectangle([bx0, by0, bx1, by1], radius=(by1 - by0) / 2, fill=_accent() + (255,))
    if size >= TEXT_MIN_SIZE:
        font = _font(round((by1 - by0) * 0.62))
        d.text(((bx0 + bx1) / 2, (by0 + by1) / 2), BADGE_TEXT, font=font,
               fill=INK + (255,), anchor="mm")
    return img.resize((size, size), Image.LANCZOS)


if __name__ == "__main__":
    out = HERE / "resora-file.ico"
    frames = {s: render(s) for s in SIZES}
    frames[256].save(out, format="ICO", sizes=[(s, s) for s in SIZES],
                     append_images=[frames[s] for s in SIZES if s != 256])
    print(out)
