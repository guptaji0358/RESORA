"""Third stage of the similar search: add cropped and edited copies to the groups.

Existing groups may gain rows (verdict "cropped" or "edited" against their first
image); images related only this way form new groups without a similarity score."""
from __future__ import annotations

from pathlib import Path
from typing import Any, Callable

from .cropped import find_cropped
from .pixels import ORIENTATIONS

CATEGORY_CROPPED = "Cropped or edited"


def add_cropped(groups: list[dict[str, Any]], images: list[Path], entry: Callable[[Path], dict[str, Any]],
                check: Callable[[], None], progress: Callable[[int, int, str], None]) -> None:
    """`images`: every decodable distinct image. `entry`: the plain result row of a path."""
    grouped = {f["path"] for g in groups for f in g["files"]}
    anchors = {g["files"][0]["path"]: g for g in groups}
    bases = [p for p in images if str(p) in anchors]
    others = [p for p in images if str(p) not in grouped]
    for base, members in find_cropped(bases, others, check, progress):
        group = anchors.get(str(base))
        if group is None:
            first = entry(base)
            first.update({"similarity": -1, "category": CATEGORY_CROPPED, "anchor": True})
            group = {"id": f"s{len(groups) + 1}", "category": CATEGORY_CROPPED, "files": [first]}
            groups.append(group)
        for path, found in members:
            row = entry(path)
            row.update({"similarity": -1, "category": CATEGORY_CROPPED, "anchor": False,
                        "transform": ORIENTATIONS[1][1] if found.mirrored else "",
                        "verdict": found.verdict, "coverage": round(100.0 * found.coverage, 1)})
            group["files"].append(row)
        group["count"] = len(group["files"])
        group["total_bytes"] = sum(f["file_size"] for f in group["files"])
