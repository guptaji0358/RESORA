"""`scan`: analyse the images in a folder, or in an explicit list of files,
and optionally write CSV/TXT reports.

Arguments (each may also be given as a key of the --params-file object; the
command line wins):
    folder        folder to scan (positional)
    files         (params only) list of image file paths to scan instead of a
                  folder; mutually exclusive with folder. Every listed file
                  becomes a row (a missing/unsupported/corrupted one with
                  status != "ok"); exact duplicates are collapsed and counted.
    --recursive   include subfolders (params: "recursive": bool); default off;
                  ignored (reported false) for a file list
    --csv PATH    write the per-file CSV report
    --txt PATH    write the human-readable TXT report
    --txt-analytics  append the analytics summary to the TXT report
                  (params: "txt_analytics": bool); default off, TXT layout
                  is otherwise unchanged. CSV is never affected.

Result data (small; the per-file table lives in the CSV):
    {"source": "folder"|"files", "folder": path|null, "selected": N|null,
     "duplicates_ignored": N, "recursive", "summary": {total, analyzed, failed, by_status,
     by_resolution, by_format, total_bytes}, "skipped_non_images",
     "discovery_errors": [..first 50..], "analytics": {imaging.analytics}, "reports": {"csv": path|null, "txt": path|null}}

Bad images never fail the job; they are rows with status != "ok". Errors:
invalid_input (exit 3) for a missing folder or a report path that is one of the
scanned files, report_failed (exit 1) when a
report cannot be written.
"""
from __future__ import annotations

import argparse
import os
from datetime import datetime
from pathlib import Path
from typing import Any

from ..command import Command, Context
from ..imaging.analytics import compute_analytics
from ..imaging.collection import analyze_all, gather
from ..protocol import EXIT_INVALID_INPUT, BackendError, flag, heartbeat, text
from ..reports.csv_report import write_csv
from ..reports.summary import summarize
from ..reports.txt_report import write_txt

MAX_DISCOVERY_ERRORS = 50


def add_arguments(p: argparse.ArgumentParser) -> None:
    p.add_argument("folder", nargs="?", help="folder to scan")
    p.add_argument("--recursive", action="store_true", default=None, help="include subfolders")
    p.add_argument("--csv", help="write a CSV report to this path")
    p.add_argument("--txt", help="write a TXT report to this path")
    p.add_argument("--txt-analytics", action="store_true", default=None, help="add the analytics summary to the TXT report")


def _option(args: argparse.Namespace, ctx: Context, name: str, read=text) -> Any:
    value = getattr(args, name)
    return value if value is not None else read(ctx.params, name)


def _report_path(value: Any) -> Path | None:
    return Path(os.path.abspath(value)) if value else None


def _same_file(a: Path, b: Path) -> bool:
    if os.path.normcase(str(a)) == os.path.normcase(str(b)):
        return True
    try:
        return os.path.samefile(a, b)  # other spellings of the same file
    except OSError:
        return False


def _protect_sources(reports: list[Path | None], sources: list[Path]) -> None:
    for report in reports:
        if report and report.exists() and any(_same_file(report, source) for source in sources):
            raise BackendError("invalid_input", f"a report cannot overwrite a scanned file: {report}",
                               EXIT_INVALID_INPUT)


def _write_report(kind: str, write) -> None:
    try:
        write()
    except OSError as exc:
        raise BackendError("report_failed", f"cannot write {kind} report: {exc}") from exc


def run(args: argparse.Namespace, ctx: Context) -> dict[str, Any]:
    files_arg = ctx.params.get("files")
    recursive = _option(args, ctx, "recursive", flag) and files_arg is None
    csv_path, txt_path = _report_path(_option(args, ctx, "csv")), _report_path(_option(args, ctx, "txt"))

    with_analytics = _option(args, ctx, "txt_analytics", flag)

    ctx.emit.progress(0, None, "discovering files")
    tick = heartbeat(ctx.cancel.check, ctx.emit.progress, "discovering files")
    try:
        found = gather(_option(args, ctx, "folder"), files_arg, recursive, tick)
    except ValueError as exc:
        raise BackendError("invalid_input", str(exc), EXIT_INVALID_INPUT) from exc
    files, root = found.files, found.root
    _protect_sources([csv_path, txt_path], files)
    records = analyze_all(files, ctx.cancel.check, ctx.emit.progress)

    summary = summarize(records)
    analytics = compute_analytics(records, found.duplicates)
    if csv_path:
        _write_report("CSV", lambda: write_csv(records, csv_path))
    if txt_path:
        generated = datetime.now().isoformat(timespec="seconds")
        _write_report("TXT", lambda: write_txt(
            records, summary, txt_path, str(root) if root else "", recursive, generated,
            selected_files=None if root else len(files),
            analytics=analytics if with_analytics else None))

    return {
        "source": "folder" if root else "files",
        "folder": str(root) if root else None,
        "selected": None if root else len(files),
        "duplicates_ignored": found.duplicates,
        "recursive": recursive,
        "summary": summary,
        "skipped_non_images": found.skipped,
        "discovery_errors": found.errors[:MAX_DISCOVERY_ERRORS],
        "analytics": analytics,
        "reports": {"csv": str(csv_path) if csv_path else None, "txt": str(txt_path) if txt_path else None},
    }


COMMAND = Command(name="scan", help="analyse image resolutions in a folder", run=run, add_arguments=add_arguments)
