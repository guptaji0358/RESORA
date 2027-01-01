"""`difference`: pixel verdict for two images and, optionally, a highlight picture.

Params: "files": [first, second], optional "output" (PNG to create). The verdict
compares the two after turning / mirroring the first as needed. The only file
written is "output", which must not be one of the compared images."""
from __future__ import annotations

import argparse
import os
from pathlib import Path
from typing import Any

from ..command import Command, Context
from ..duplicates.diffview import render, render_aligned
from ..duplicates.features import align_both, describe, load_grey
from ..duplicates.perceptual import FingerprintError
from ..duplicates.pixels import ORIENTATIONS, load
from ..duplicates.verify import SIMILAR_ONLY, best_orientation, compare
from ..protocol import EXIT_INVALID_INPUT, BackendError


def add_arguments(p: argparse.ArgumentParser) -> None:
    p.add_argument("files", nargs="*", help="the two images to compare")
    p.add_argument("--output", default=None, help="PNG file for the highlighted differences")


def _invalid(message: str) -> BackendError:
    return BackendError("invalid_input", message, EXIT_INVALID_INPUT)


def _same_file(a: str, b: str) -> bool:
    try:
        return os.path.samefile(a, b)  # hard links, links and other spellings
    except OSError:
        return False


def run(args: argparse.Namespace, ctx: Context) -> dict[str, Any]:
    files = list(args.files) or ctx.params.get("files")
    output = args.output or ctx.params.get("output")
    if not isinstance(files, list) or len(files) != 2 or any(not isinstance(f, str) or not f for f in files):
        raise _invalid("exactly two image files are required")
    if output is not None:
        if not isinstance(output, str) or not output.lower().endswith(".png"):
            raise _invalid("'output' must be a .png path")
        target = os.path.normcase(os.path.abspath(output))
        if any(target == os.path.normcase(os.path.abspath(f)) or _same_file(output, f) for f in files):
            raise _invalid("'output' must not be one of the compared images")
    ctx.emit.progress(0, 2, "Reading images")
    pictures = []
    for index, name in enumerate(files, start=1):
        ctx.cancel.check()
        try:
            pictures.append(load(Path(name)))
        except FingerprintError as exc:
            raise _invalid(f"{Path(name).name}: {exc.message}") from exc
        ctx.emit.progress(index, 2, "Reading images")
    first, second = pictures
    turn = best_orientation(first.image, second.image)
    result = compare(first, second, turn)
    ctx.cancel.check()
    verdict, found = result.verdict, None
    if verdict == SIMILAR_ONLY:  # possibly a crop or an edit: try to line the pictures up by their detail
        try:
            base, other = (describe(load_grey(Path(name))) for name in files)
        except FingerprintError as exc:
            raise _invalid(exc.message) from exc
        found, aligned = align_both(base, other)
        if aligned is not None:
            verdict, turn = aligned, 0
    changed = None
    if output is not None:
        try:
            if result.same_framing and verdict == result.verdict:
                changed = render(first, second, turn, Path(output))
            elif found is not None:
                changed = render_aligned(base, other, found, Path(output))
        except OSError as exc:
            raise BackendError("output_error", f"could not write the difference picture: {exc}") from exc
    return {"verdict": verdict, "difference": result.mean, "same_framing": result.same_framing,
            "transform": ORIENTATIONS[turn][1], "changed_percent": changed,
            "image": output if changed is not None else None}


COMMAND = Command(name="difference", help="compare two images pixel by pixel", run=run,
                  add_arguments=add_arguments)
