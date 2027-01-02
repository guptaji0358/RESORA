"""Folder discovery: which files under a root look like images. No Pillow, no
reports. Symlinked directories are not followed. Junctions are followed, but no
directory is listed twice and a junction back to an ancestor of the root is
ignored, so links cannot loop."""
from __future__ import annotations

import os
import stat
from dataclasses import dataclass, field
from pathlib import Path
from typing import Callable, Collection


@dataclass
class Discovery:
    files: list[Path] = field(default_factory=list)  # sorted, as rooted at the given root
    skipped: int = 0  # files with a non-image extension
    errors: list[str] = field(default_factory=list)  # directories/entries that could not be listed


def _is_junction(entry: os.DirEntry) -> bool:
    # os.path.isjunction needs Python 3.12; the reparse tag works on 3.11 too.
    tag = getattr(entry.stat(follow_symlinks=False), "st_reparse_tag", 0)
    return tag != 0 and tag == getattr(stat, "IO_REPARSE_TAG_MOUNT_POINT", None)


def _identity(path: Path) -> tuple[int, int] | None:
    """(device, file id) of the directory `path` leads to; None when unavailable."""
    try:
        st = os.stat(path)
    except OSError:
        return None
    return (st.st_dev, st.st_ino) if st.st_ino else None


def _leads_above(path: Path, root: Path) -> bool:
    target = os.path.normcase(os.path.realpath(path))
    real_root = os.path.normcase(os.path.realpath(root))
    return real_root.startswith(os.path.join(target, ""))


def discover(
    root: Path,
    recursive: bool,
    extensions: Collection[str],
    check: Callable[[], None] = lambda: None,
    exclude: Collection[str] = (),
) -> Discovery:
    """`extensions` are lowercase with a leading dot. `check` is called per
    directory and per entry so the caller can cancel. `exclude`: absolute directory paths
    (os.path.normcase) that are not entered, nor anything below them."""
    result = Discovery()
    excluded = frozenset(exclude)
    pending = [root]
    junctions: list[Path] = []  # listed after real folders, so real paths win
    visited: set[tuple[int, int]] = set()
    while pending or junctions:
        check()
        directory = pending.pop() if pending else junctions.pop()
        identity = _identity(directory)
        if identity is not None:
            if identity in visited:
                continue
            visited.add(identity)
        try:
            with os.scandir(directory) as it:
                # check() per entry while listing too: one huge folder must not stay silent
                entries = sorted((check() or e for e in it), key=lambda e: e.name.casefold())
        except OSError as exc:
            result.errors.append(f"{directory}: {exc.strerror or exc}")
            continue
        for entry in entries:
            check()
            try:
                if entry.is_dir(follow_symlinks=False):
                    if not recursive or os.path.normcase(os.path.abspath(entry.path)) in excluded:
                        continue
                    child = Path(entry.path)
                    if not _is_junction(entry):
                        pending.append(child)
                    elif _identity(child) is not None and not _leads_above(child, root):
                        junctions.append(child)
                elif entry.is_file():
                    if os.path.splitext(entry.name)[1].lower() in extensions:
                        result.files.append(Path(entry.path))
                    else:
                        result.skipped += 1
            except OSError as exc:
                result.errors.append(f"{entry.path}: {exc.strerror or exc}")
    result.files.sort(key=lambda p: str(p).casefold())
    return result
