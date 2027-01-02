"""Local image features (OpenCV ORB) to recognise a cropped, bordered or edited copy.

`describe` reduces a picture to keypoints; `align` finds how one picture sits inside
another and how much of the shared area really is equal. OpenCV and NumPy are
imported inside the functions so that commands which never match crops do not load them."""
from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
from typing import Any

from PIL import Image, ImageOps

from ..imaging.metadata import no_pixel_limit
from .perceptual import MAX_DECODE_PIXELS, FingerprintError

WORK_EDGE = 1024
FEATURES = 1200
MIN_MATCHES = 20
MIN_INLIERS = 15
MIN_INLIER_SHARE = 0.25   # the pixel check afterwards is what rejects chance fits
MAX_SCALE = 10.0          # a transform beyond this (either way) is a collapsed chance fit, not a resize
MIN_OVERLAP = 0.25        # of the second picture's area that must lie inside the first
CHANGED_LEVEL = 40        # grey levels (after a blur) that count as a different pixel
CROP_CHANGED_MAX = 0.02   # share of the shared area that may differ for a clean crop
EDIT_CHANGED_MAX = 0.35   # more than this and they are different pictures of one scene

SAME_FRAME_SHARE = 0.97   # both pictures show (nearly) all of each other: not a crop
CROPPED, EDITED = "cropped", "edited"


@dataclass
class Described:
    grey: Any          # uint8 array, long side <= WORK_EDGE
    points: Any        # N x 2 float32
    descriptors: Any   # N x 32 uint8, or None when the picture has no usable detail
    _mirror: Described | None = None

    def mirror(self) -> Described:
        """The same picture flipped left to right (described once, on first use)."""
        if self._mirror is None:
            self._mirror = describe(Image.fromarray(self.grey[:, ::-1].copy()))
        return self._mirror


@dataclass
class Alignment:
    verdict: str       # CROPPED or EDITED
    matrix: Any        # 2x3: maps second-picture coordinates into the first (work scale)
    changed: float     # share of the shared area that differs
    coverage: float    # share of the first picture that the second one shows
    same_frame: bool = False
    mirrored: bool = False  # `matrix` then maps the mirrored second picture


def load_grey(path: Path) -> Image.Image:
    """Greyscale, turned as displayed, long side <= WORK_EDGE. Raises FingerprintError."""
    try:
        with no_pixel_limit(), Image.open(path) as opened:
            opened.draft("L", (WORK_EDGE, WORK_EDGE))  # JPEG: decode at reduced scale
            if opened.width * opened.height > MAX_DECODE_PIXELS:
                raise FingerprintError("too_large", f"{opened.width}x{opened.height} is too large to compare visually")
            img = ImageOps.exif_transpose(opened)
            if img.mode in ("RGBA", "LA", "P") or "transparency" in img.info:
                rgba = img.convert("RGBA")
                img = Image.new("RGB", rgba.size, "white")
                img.paste(rgba, mask=rgba.getchannel("A"))
            grey = img.convert("L")
            grey.thumbnail((WORK_EDGE, WORK_EDGE), Image.Resampling.LANCZOS)
            return grey
    except FingerprintError:
        raise
    except OSError as exc:
        raise FingerprintError("unreadable" if exc.errno is not None else "corrupted", str(exc)) from exc
    except Exception as exc:  # Pillow raises many types on damaged data
        raise FingerprintError("corrupted", f"{type(exc).__name__}: {exc}") from exc


def describe(grey: Image.Image) -> Described:
    import cv2
    import numpy as np

    pixels = np.asarray(grey, dtype=np.uint8)
    points, descriptors = cv2.ORB_create(nfeatures=FEATURES, fastThreshold=10).detectAndCompute(pixels, None)
    return Described(pixels, np.float32([p.pt for p in points]).reshape(-1, 2), descriptors)


def align(first: Described, second: Described) -> Alignment | None:
    """How `second` sits in `first` (shift, scale, rotation, mirroring). None when they are not related.

    The detail descriptors do not survive mirroring, so the flipped `second` is tried when the
    picture as it is does not fit. One horizontal flip covers vertical ones (plus rotation)."""
    found = _fit(first, second)
    if found is None and first.descriptors is not None and second.descriptors is not None:
        found = _fit(first, second.mirror())
        if found is not None:
            found.mirrored = True
    return found


def _fit(first: Described, second: Described) -> Alignment | None:
    """`align` without mirroring."""
    import cv2
    import numpy as np

    if first.descriptors is None or second.descriptors is None:
        return None
    pairs = cv2.BFMatcher(cv2.NORM_HAMMING).knnMatch(second.descriptors, first.descriptors, k=2)
    good = [p[0] for p in pairs if len(p) == 2 and p[0].distance < 0.75 * p[1].distance]
    if len(good) < MIN_MATCHES:
        return None
    source = second.points[[m.queryIdx for m in good]]
    target = first.points[[m.trainIdx for m in good]]
    matrix, inliers = cv2.estimateAffinePartial2D(source, target, method=cv2.RANSAC, ransacReprojThreshold=3.0)
    if matrix is None or inliers.sum() < max(MIN_INLIERS, MIN_INLIER_SHARE * len(good)):
        return None
    scale = float(np.hypot(matrix[0, 0], matrix[1, 0]))
    if not 1.0 / MAX_SCALE <= scale <= MAX_SCALE:
        return None
    height, width = first.grey.shape
    warped = cv2.warpAffine(second.grey, matrix, (width, height), flags=cv2.INTER_LINEAR)
    inside = cv2.warpAffine(np.full(second.grey.shape, 255, np.uint8), matrix, (width, height), flags=cv2.INTER_NEAREST)
    inside = cv2.erode(inside, np.ones((5, 5), np.uint8)) > 0  # resampled edges are not evidence
    shared = int(inside.sum())
    second_area = second.grey.size * scale * scale
    if shared == 0 or shared < MIN_OVERLAP * second_area:
        return None
    delta = cv2.absdiff(cv2.GaussianBlur(first.grey, (5, 5), 0), cv2.GaussianBlur(warped, (5, 5), 0))
    changed = float((delta[inside] > CHANGED_LEVEL).mean())
    if changed > EDIT_CHANGED_MAX:
        return None
    coverage = shared / first.grey.size
    same_frame = coverage >= SAME_FRAME_SHARE and shared >= SAME_FRAME_SHARE * second_area
    verdict = CROPPED if changed <= CROP_CHANGED_MAX and not same_frame else EDITED
    return Alignment(verdict, matrix, changed, coverage, same_frame)


def align_both(first: Described, second: Described) -> tuple[Alignment | None, str | None]:
    """(alignment of `second` in `first`, verdict of the pair). Matching is lopsided, so both
    directions are tried and the verdict is the same whichever picture comes first. The verdict
    is None when the pictures are unrelated or when either direction finds the whole of each in
    the other: that is not a crop, and the pixel comparison's verdict stands."""
    forward = align(first, second)
    found = [a for a in (forward, align(second, first)) if a is not None]
    if not found or any(a.same_frame for a in found):
        return forward, None
    return forward, CROPPED if all(a.verdict == CROPPED for a in found) else EDITED
