"""Write a text file via a temp name + rename, so a killed run never leaves a
half-written report under the final name (docs/BACKEND_CONTRACT.md section 6)."""
from __future__ import annotations

import os
import tempfile
from pathlib import Path
from typing import Callable, TextIO


def atomic_write(path: Path, write: Callable[[TextIO], None], encoding: str = "utf-8", newline: str | None = None) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    # A new, unused name: an existing `<report>.tmp` may be the user's own file.
    handle, name = tempfile.mkstemp(prefix=path.name + ".", suffix=".tmp", dir=path.parent)
    temp = Path(name)
    try:
        # backslashreplace: NTFS allows unpaired surrogates in names; they must not fail a report.
        with open(handle, "w", encoding=encoding, errors="backslashreplace", newline=newline) as fh:
            write(fh)
        os.replace(temp, path)
    except BaseException:
        temp.unlink(missing_ok=True)
        raise
