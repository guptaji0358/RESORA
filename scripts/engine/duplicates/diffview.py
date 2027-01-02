"""The "where do they differ" picture: the second image dimmed, differing areas in red.

Written as a new PNG wherever the caller asks; the compared files are only read."""
from __future__ import annotations

from pathlib import Path

from PIL import Image, ImageEnhance

from .features import CHANGED_LEVEL, Alignment, Described
from .pixels import Picture, orient
from .verify import changed_mask, difference, same_aspect

MAX_EDGE = 2048
MARK = (255, 45, 45)


def render(a: Picture, b: Picture, orientation: int, output: Path) -> float | None:
    """Percent of the picture that differs; None (nothing written) when the framing differs."""
    first, second = orient(a.image, orientation), b.image
    if not same_aspect(first, second):
        return None
    scale = min(1.0, MAX_EDGE / max(second.size))
    size = (max(1, round(second.width * scale)), max(1, round(second.height * scale)))
    mask = changed_mask(difference(first, second, size))
    base = second.resize(size, Image.Resampling.BOX) if second.size != size else second
    flat = Image.new("RGB", size, "white")
    flat.paste(base, mask=base.getchannel("A"))
    dimmed = ImageEnhance.Brightness(flat.convert("L").convert("RGB")).enhance(0.55)
    dimmed.paste(Image.new("RGB", size, MARK), mask=mask)
    dimmed.save(output, "PNG")
    return round(100.0 * mask.histogram()[255] / (size[0] * size[1]), 2)


def render_aligned(first: Described, second: Described, found: Alignment, output: Path) -> tuple[float, float]:
    """For crops: the second image dimmed, red where it differs from the matching part of the
    first. Areas with no counterpart in the first image are tinted. Returns (percent red, percent tinted)."""
    import cv2
    import numpy as np

    if found.mirrored:
        second = second.mirror()  # work in the matched frame; flipped back before saving
    height, width = second.grey.shape
    inverse = cv2.invertAffineTransform(found.matrix)
    warped = cv2.warpAffine(first.grey, inverse, (width, height), flags=cv2.INTER_LINEAR)
    inside = cv2.warpAffine(np.full(first.grey.shape, 255, np.uint8), inverse, (width, height),
                            flags=cv2.INTER_NEAREST)
    inside = cv2.erode(inside, np.ones((5, 5), np.uint8)) > 0
    delta = cv2.absdiff(cv2.GaussianBlur(second.grey, (5, 5), 0), cv2.GaussianBlur(warped, (5, 5), 0))
    differs = inside & (delta > CHANGED_LEVEL)
    shown = np.repeat((second.grey * 0.55).astype(np.uint8)[:, :, None], 3, axis=2)
    shown[~inside] = (shown[~inside] // 2) + np.array((20, 40, 90), np.uint8)  # not part of the first image
    shown[differs] = MARK
    if found.mirrored:
        shown = shown[:, ::-1].copy()
    Image.fromarray(shown, "RGB").save(output, "PNG")
    return round(100.0 * float(differs.mean()), 2), round(100.0 * float((~inside).mean()), 2)
