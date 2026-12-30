"""Second stage of the similar search: look at the real pixels of every candidate.

Adds to each non-anchor row of a similar group its `verdict` against the group's
first image ("unchecked" when a file could not be decoded). One anchor and one
member are held in memory at a time."""
from __future__ import annotations

from pathlib import Path
from typing import Any, Callable

from .perceptual import FingerprintError
from .pixels import load
from .verify import compare

UNCHECKED = "unchecked"


def verify_groups(groups: list[dict[str, Any]], check: Callable[[], None],
                  progress: Callable[[int, int, str], None]) -> None:
    total = sum(len(g["files"]) - 1 for g in groups)
    done = 0
    for group in groups:
        anchor, *members = group["files"]
        check()
        try:
            base = load(Path(anchor["path"]))
        except FingerprintError:
            base = None
        for row in members:
            check()
            row["verdict"] = UNCHECKED
            if base is not None:
                try:
                    result = compare(base, load(Path(row["path"])), row["orientation"])
                    row["verdict"], row["difference"] = result.verdict, result.mean
                except FingerprintError:
                    pass
            done += 1
            progress(done, total, row["name"])
