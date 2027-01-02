"""Second stage of the similar search: look at the real pixels of every candidate.

Adds to each non-anchor row of a similar group its `verdict` against the group's
first image ("unchecked" when a file could not be decoded). One anchor and one
member are held in memory at a time."""
from __future__ import annotations

from pathlib import Path
from typing import Any, Callable

from .pairverdict import pair_verdict
from .perceptual import FingerprintError
from .pixels import ORIENTATIONS, load
from .similar import category
from .verify import PIXEL_IDENTICAL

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
                    pair = pair_verdict(Path(anchor["path"]), Path(row["path"]), base,
                                        load(Path(row["path"])), row["orientation"])
                    row["verdict"], row["difference"] = pair.verdict, pair.pixels.mean
                    if pair.aligned:
                        turn = 1 if pair.alignment is not None and pair.alignment.mirrored else 0
                        row["orientation"], row["transform"] = turn, ORIENTATIONS[turn][1]
                    if pair.verdict == PIXEL_IDENTICAL:  # certain: the fingerprint score must not say less
                        row["similarity"], row["category"] = 100.0, category(100.0)
                except FingerprintError:
                    pass
            done += 1
            progress(done, total, row["name"])
        if members:
            group["lowest_similarity"] = min(row["similarity"] for row in members)
            group["category"] = category(group["lowest_similarity"])
