"""Group images whose fingerprints are close. Pure logic on plain values.

Candidate search uses the pigeonhole principle: if two 128-bit hashes differ in
at most d bits, then when the hash is cut into d+1 slices at least one slice is
identical. Only items sharing a slice are compared, so large collections do not
need all-pairs work.

Grouping is anchor-based, not chained: the first unassigned item becomes the
anchor and takes every unassigned item within the threshold *of the anchor*.
A -> B -> C chains (A~B, B~C, A not~C) therefore never merge into one group.
The anchor is only the comparison base; it is not a "preferred copy".

An item may carry the fingerprints of the anchor turned or mirrored (`turned`),
so rotated and mirrored copies are candidates too.

Items with clearly different aspect ratios are never matched, so crops and
heavily edited variants are not presented as similar."""
from __future__ import annotations

from dataclasses import dataclass

from .perceptual import HASH_BITS, distance, max_distance

ASPECT_TOLERANCE = 0.03  # relative difference of width/height allowed between matches
NEAR_IDENTICAL, VERY_SIMILAR = 97.0, 93.0  # similarity percent boundaries of the categories
CATEGORY_NEAR, CATEGORY_VERY, CATEGORY_SIMILAR = "Nearly identical", "Very similar", "Similar"


@dataclass(frozen=True)
class Item:
    key: int       # caller's index
    bits: int      # fingerprint
    aspect: float  # width / height
    turned: tuple[int, ...] = ()  # fingerprints of the turned / mirrored picture (index 0 = `bits`)


@dataclass(frozen=True)
class Match:
    key: int
    distance: int  # to the anchor (0 for the anchor itself)
    orientation: int = 0  # how the anchor must be turned to match this member


def category(similarity_percent: float) -> str:
    if similarity_percent >= NEAR_IDENTICAL:
        return CATEGORY_NEAR
    return CATEGORY_VERY if similarity_percent >= VERY_SIMILAR else CATEGORY_SIMILAR


def _aspect_ok(a: float, b: float) -> bool:
    return abs(a - b) / max(a, b) <= ASPECT_TOLERANCE


def cluster(items: list[Item], min_similarity: float, check=lambda: None,
            progress=lambda done, total: None) -> list[list[Match]]:
    """Groups of >= 2 items, anchor first, then by ascending distance."""
    limit = max_distance(min_similarity)
    slices = min(limit + 1, HASH_BITS)
    width = -(-HASH_BITS // slices)
    mask = (1 << width) - 1
    # At low thresholds the slices are so narrow that the buckets would name each item
    # several times over; comparing with every later item directly is then far cheaper.
    bucketed = slices < (1 << width) // 2
    buckets: dict[tuple[int, int], list[int]] = {}
    for position, item in enumerate(items if bucketed else []):
        for s in range(slices):
            buckets.setdefault((s, (item.bits >> (s * width)) & mask), []).append(position)
    taken = [False] * len(items)
    groups: list[list[Match]] = []
    for position, anchor in enumerate(items):
        if position % 64 == 0:
            check()
            progress(position, len(items))
        if taken[position]:
            continue
        near: dict[int, tuple[int, int]] = {}  # position -> (distance, orientation)
        for turn, bits in enumerate(anchor.turned or (anchor.bits,)):
            aspect = 1.0 / anchor.aspect if turn >= 4 else anchor.aspect  # 4..7 swap width and height
            if bucketed:
                candidates = (o for s in range(slices) for o in buckets.get((s, (bits >> (s * width)) & mask), ()))
            else:  # an earlier unmatched item cannot match this one either
                candidates = range(position + 1, len(items))
            for other in candidates:
                if other == position or taken[other]:
                    continue
                d = distance(bits, items[other].bits)
                if d <= limit and (other not in near or d < near[other][0]) and _aspect_ok(aspect, items[other].aspect):
                    near[other] = (d, turn)
        if not near:
            continue
        taken[position] = True
        for other in near:
            taken[other] = True
        members = sorted(near.items(), key=lambda kv: (kv[1][0], kv[0]))
        groups.append([Match(anchor.key, 0)] + [Match(items[o].key, d, turn) for o, (d, turn) in members])
    return groups
