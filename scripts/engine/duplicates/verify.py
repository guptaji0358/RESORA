"""Pixel-level verdict on two decoded pictures (see pixels.Picture). Pure functions.

PIXEL_IDENTICAL: every displayed pixel is equal.
VISUALLY_SAME:   equal within recompression / resampling noise when both are brought to a
                 common size (at most WORK_EDGE px on the long side).
SIMILAR_ONLY:    anything else. A local edit is caught by the worst-tile limit even when the
                 average over the whole picture is small. Changes too small to survive the
                 reduction to WORK_EDGE can be missed, so VISUALLY_SAME is not a proof."""
from __future__ import annotations

from dataclasses import dataclass

from PIL import Image, ImageChops, ImageFilter, ImageStat

from .pixels import ORIENTATIONS, Picture, orient

PIXEL_IDENTICAL, VISUALLY_SAME, SIMILAR_ONLY = "pixel_identical", "visually_same", "similar_only"
ASPECT_TOLERANCE = 0.03
WORK_EDGE = 1024
TILES = 32
MEAN_LIMIT = 6.0         # average difference (0..255) over the whole picture
TILE_MEAN_LIMIT = 24.0   # average difference in the worst of TILES x TILES areas
CHANGED_LEVEL = 24       # a pixel (after a small blur) counts as visibly different above this


@dataclass(frozen=True)
class Verdict:
    verdict: str
    mean: float  # 0..255
    worst_tile: float
    same_framing: bool = True


def _planes(image: Image.Image, size: tuple[int, int]) -> list[Image.Image]:
    """RGB as seen on white, plus the alpha channel (transparent is not the same as white)."""
    small = image if image.size == size else image.resize(size, Image.Resampling.BOX)
    alpha = small.getchannel("A")
    flat = Image.new("RGB", size, "white")
    flat.paste(small, mask=alpha)
    return [*flat.split(), alpha]


def difference(a: Image.Image, b: Image.Image, size: tuple[int, int]) -> Image.Image:
    """Greyscale map: per pixel the largest difference of any channel."""
    out: Image.Image | None = None
    for first, second in zip(_planes(a, size), _planes(b, size)):
        delta = ImageChops.difference(first, second)
        out = delta if out is None else ImageChops.lighter(out, delta)
    return out


def changed_mask(delta: Image.Image) -> Image.Image:
    """255 where the pictures visibly differ, 0 elsewhere."""
    return delta.filter(ImageFilter.BoxBlur(1)).point(lambda v: 255 if v > CHANGED_LEVEL else 0)


def same_aspect(a: Image.Image, b: Image.Image) -> bool:
    first, second = a.width / a.height, b.width / b.height
    return abs(first - second) / max(first, second) <= ASPECT_TOLERANCE


def best_orientation(a: Image.Image, b: Image.Image) -> int:
    """How `a` must be turned to look most like `b` (0 when unchanged is as good as any)."""
    probe = (64, 64)
    small_a, small_b = a.resize(probe, Image.Resampling.BOX), b.resize(probe, Image.Resampling.BOX)
    best, best_score = 0, None
    for index in range(len(ORIENTATIONS)):
        turned = orient(small_a, index)
        aspect = (a.height / a.width) if index >= 4 else (a.width / a.height)
        if abs(aspect - b.width / b.height) / max(aspect, b.width / b.height) > ASPECT_TOLERANCE:
            continue
        score = ImageStat.Stat(difference(turned, small_b, probe)).mean[0]
        if best_score is None or score < best_score - 0.5:
            best, best_score = index, score
    return best


def compare(a: Picture, b: Picture, orientation: int = 0) -> Verdict:
    """Compare `b` with `a` turned by `orientation`."""
    first, second = orient(a.image, orientation), b.image
    if (a.exact_safe and b.exact_safe and a.profile == b.profile and first.size == second.size
            and first.tobytes() == second.tobytes()):
        return Verdict(PIXEL_IDENTICAL, 0.0, 0.0)
    if not same_aspect(first, second):
        return Verdict(SIMILAR_ONLY, 255.0, 255.0, same_framing=False)
    width, height = min(first, second, key=lambda i: i.width * i.height).size
    scale = min(1.0, WORK_EDGE / max(width, height))
    size = (max(1, round(width * scale)), max(1, round(height * scale)))
    delta = difference(first, second, size)
    mean = ImageStat.Stat(delta).mean[0]
    worst = delta.convert("F").resize((TILES, TILES), Image.Resampling.BOX).getextrema()[1]
    same = mean <= MEAN_LIMIT and worst <= TILE_MEAN_LIMIT
    return Verdict(VISUALLY_SAME if same else SIMILAR_ONLY, round(mean, 2), round(worst, 2))
