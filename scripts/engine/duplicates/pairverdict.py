"""The verdict on two files, shared by the result list and the `difference` command.

The pixel comparison decides first. A pair it calls only similar may be a slight crop, which
the local-detail alignment recognises. Both callers use this, so their wording cannot differ."""
from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path

from .features import Alignment, Described, align_both, describe, load_grey
from .pixels import Picture
from .verify import SIMILAR_ONLY, Verdict, compare


@dataclass(frozen=True)
class PairResult:
    pixels: Verdict
    verdict: str                          # the pixel verdict, or "cropped" / "edited"
    alignment: Alignment | None = None    # how the second file sits in the first, when looked for
    first: Described | None = None
    second: Described | None = None

    @property
    def aligned(self) -> bool:
        """True when the alignment, not the pixel comparison, decided."""
        return self.verdict != self.pixels.verdict


def pair_verdict(a: Path, b: Path, first: Picture, second: Picture, orientation: int) -> PairResult:
    """`first` / `second` are the decoded `a` / `b`. Raises FingerprintError."""
    result = compare(first, second, orientation)
    if result.verdict != SIMILAR_ONLY:
        return PairResult(result, result.verdict)
    base, other = describe(load_grey(a)), describe(load_grey(b))
    found, aligned = align_both(base, other)
    return PairResult(result, aligned or result.verdict, found, base, other)
