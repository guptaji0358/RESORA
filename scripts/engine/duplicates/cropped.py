"""Find cropped, bordered or edited copies that the fingerprint search cannot see.

Works on the images that are not already a member of a similar group: the first
image of each group may take more members, then the remaining images (largest
first) may form new groups. Only an image outside every group becomes a member,
so no file is listed twice. Small collections compare every pair; larger ones
first ask a feature index which images are worth a comparison."""
from __future__ import annotations

from collections import Counter
from pathlib import Path
from typing import Any, Callable

from .features import Alignment, Described, align_both, describe, load_grey
from .perceptual import FingerprintError
from .verify import SIMILAR_ONLY

DIRECT_LIMIT = 60      # up to this many images every pair is compared
CANDIDATES = 12        # per base image, when the index is used
NEIGHBOURS = 4
LSH = {"algorithm": 6, "table_number": 4, "key_size": 20, "multi_probe_level": 0}  # FLANN hash index
CLOSE = 50             # Hamming distance (of 256) below which a neighbour counts as a vote
MIN_VOTES = 4


def _index(described: list[Described]):
    import cv2

    matcher = cv2.FlannBasedMatcher(dict(LSH), {"checks": 32})
    positions = [i for i, d in enumerate(described) if d.descriptors is not None]
    matcher.add([described[i].descriptors for i in positions])
    matcher.train()
    return matcher, positions


def _candidates(base: int, described: list[Described], free: set[int], index) -> list[int]:
    if index is None:
        return sorted(free - {base})
    matcher, positions = index
    chosen: list[int] = []
    mirrored = described[base].mirror().descriptors  # the index holds the pictures as they are
    for descriptors in (described[base].descriptors, mirrored):
        if descriptors is None:
            continue
        votes: Counter[int] = Counter()
        for found in matcher.knnMatch(descriptors, k=NEIGHBOURS):
            votes.update({positions[m.imgIdx] for m in found if m.distance < CLOSE})
        ranked = (i for i, n in votes.most_common() if i in free and i != base and n >= MIN_VOTES)
        chosen.extend(i for _, i in zip(range(CANDIDATES), ranked) if i not in chosen)
    return chosen


def find_cropped(
    bases: list[Path], others: list[Path], check: Callable[[], None],
    progress: Callable[[int, int, str], None],
) -> list[tuple[Path, list[tuple[Path, Alignment]]]]:
    """[(base, [(member, alignment), ...])]. `bases` anchor existing groups; `others` are ungrouped."""
    if not others or len(bases) + len(others) < 2:
        return []
    paths: list[Path] = []
    described: list[Described] = []
    total = len(bases) + len(others)
    for number, path in enumerate(bases + others, start=1):
        check()
        try:
            described.append(describe(load_grey(path)))
            paths.append(path)
        except FingerprintError:
            pass
        progress(number, total, path.name)
    free = {i for i, p in enumerate(paths) if p not in set(bases) and described[i].descriptors is not None}
    index = _index(described) if len(paths) > DIRECT_LIMIT and free else None
    order = sorted(range(len(paths)), key=lambda i: (i in free, -described[i].grey.size, str(paths[i]).casefold()))
    found: list[tuple[Path, list[tuple[Path, Alignment]]]] = []
    for number, base in enumerate(order, start=1):
        check()
        progress(number, len(order), paths[base].name)
        if not free:
            break
        if described[base].descriptors is None:
            continue
        was_free = base in free
        free.discard(base)  # a base is never also a member
        members = []
        for other in _candidates(base, described, free, index):
            check()
            result, verdict = align_both(described[base], described[other])
            if result is not None:
                result.verdict = verdict or SIMILAR_ONLY
                members.append((paths[other], result))
                free.discard(other)
        if members:
            found.append((paths[base], members))
        elif was_free:
            free.add(base)  # unrelated so far: a later base may still take it
    return found
