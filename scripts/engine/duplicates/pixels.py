"""Full decode of one image for pixel comparison. The file is only opened for reading.

The picture is returned as it is displayed (EXIF orientation applied, first frame) in RGBA.
`exact_safe` is False when that conversion cannot prove pixel identity (animation, CMYK,
high bit depth): such images can still be "visually the same", never "pixel identical"."""
from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path

from PIL import Image, ImageOps

from ..imaging.metadata import no_pixel_limit
from .perceptual import MAX_DECODE_PIXELS, FingerprintError

EXACT_MODES = frozenset({"1", "L", "LA", "P", "RGB", "RGBA"})

# The 8 ways a picture can be turned or mirrored. Index 0 = unchanged; 4..7 swap width and height.
ORIENTATIONS: tuple[tuple[Image.Transpose | None, str], ...] = (
    (None, ""),
    (Image.Transpose.FLIP_LEFT_RIGHT, "mirrored"),
    (Image.Transpose.FLIP_TOP_BOTTOM, "flipped"),
    (Image.Transpose.ROTATE_180, "rotated 180°"),
    (Image.Transpose.TRANSPOSE, "mirrored and rotated 90° left"),
    (Image.Transpose.ROTATE_90, "rotated 90° left"),
    (Image.Transpose.ROTATE_270, "rotated 90° right"),
    (Image.Transpose.TRANSVERSE, "mirrored and rotated 90° right"),
)


@dataclass(frozen=True)
class Picture:
    image: Image.Image  # RGBA
    exact_safe: bool
    profile: bytes  # embedded colour profile; the same numbers under another profile look different


def orient(image: Image.Image, orientation: int) -> Image.Image:
    method = ORIENTATIONS[orientation][0]
    return image if method is None else image.transpose(method)


def load(path: Path) -> Picture:
    """Raises FingerprintError like the fingerprint loader does."""
    try:
        with no_pixel_limit(), Image.open(path) as opened:
            width, height = opened.size
            if width * height > MAX_DECODE_PIXELS:
                raise FingerprintError("too_large", f"{width}x{height} is too large to compare visually")
            exact_safe = opened.mode in EXACT_MODES and not getattr(opened, "is_animated", False)
            profile = opened.info.get("icc_profile") or b""
            img = ImageOps.exif_transpose(opened)
            if img.mode.startswith("I"):  # 16/32-bit grey: scale, a plain convert would clip to white
                img = img.convert("I").point(lambda v: v * (1 / 256)).convert("L")
            return Picture(img.convert("RGBA"), exact_safe, profile)
    except FingerprintError:
        raise
    except OSError as exc:
        raise FingerprintError("unreadable" if exc.errno is not None else "corrupted", str(exc)) from exc
    except Exception as exc:  # Pillow raises many types on damaged data
        raise FingerprintError("corrupted", f"{type(exc).__name__}: {exc}") from exc
