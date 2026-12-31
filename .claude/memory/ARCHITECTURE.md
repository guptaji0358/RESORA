# Architecture summary — re-verified 2026-12-23 against source

Authoritative: the source tree and `.claude/CLAUDE.md`. The old `docs/` specs were removed in `476ba09`; read them with `git show 476ba09^:docs/<file>` only if needed.

## Split [V]
- **GUI** `scripts/gui/`: C++17, Qt 6 Widgets, CMake + Ninja. Presentation only, no image-analysis logic. `imgan_core` static lib holds everything except `main()` so tests link the same code.
- **Engine** `scripts/engine/`: pure Python, `python -m scripts.engine <cmd>`. Never imports Qt; independent of GUI cwd.
- **IPC**: GUI starts the engine via `QProcess`; NDJSON envelopes on stdout (`progress`*, then one `result`/`error`), stderr = diagnostics, exit codes 0/1/2/3/130. Protocol v1; new commands are additive. Image selections pass via a `--params-file` temp JSON.
- Backend discovery: env `IMGAN_PYTHON` + `IMGAN_BACKEND_DIR` (set by `run.bat`), then search upward from the exe, then `python` on PATH.

## Engine layout [V]
`main/cli/params/protocol/command/registry` + `commands/` (analytics, properties, scan, duplicates, selfcheck, contract_test) + `imaging/` (discovery, metadata via Pillow header-only, aspect, classification, analyzer, records, selection, properties, exif_fields, analytics, collection) + `duplicates/` (sources, hashing, perceptual dHash, exact, similar, finder, SQLite cache, savings) + `reports/` (CSV/TXT/summary, atomic write).
Rules: dependencies point downward; feature modules never import each other; no `utils` grab-bag; no global mutable state; only `protocol.py` writes stdout. Enforced by `scripts/tests/test_engine_modules.py`. New command = `commands/<name>.py` + one line in `registry.py`.

## GUI layout [V]
- `scripts/gui/include/` and `scripts/gui/src/` mirror each other. Subfolders: `backend/` (`process`, `dashboard`, `features`, `workflow`), `widgets/` (`analytics`, `charts`, `chrome`, `comparison`, `controls`, `dialogs`, `duplicates`, `insights`, `panels`), `ui/` (theme, brand, icons, uiformat, toolrequest), `locations/` (Saved Locations).
- Includes are qualified, e.g. `"backend/dashboard/dashboardstate.h"`.
- `resora_format` (Qt Core only) is the `.resora` container library in `scripts/gui/{include,src}/resora/`. `imgan_core` links it. The dashboard adapter lives in `imgan_core`.
- Qt-Core-only logic in `backend/` is unit-testable.
- Window: frameless; tool navigation sits in the title bar (`ToolNav` in `AppHeader`); Analyzer steps use a horizontal `PhaseRail`. Shortcuts are listed in `MainWindow`.
- Assets: SVGs in `scripts/Assets/icons`, compiled via `scripts/Assets/resora.qrc`; GUI links `Qt6::Svg`. Icons use two colour tokens (paper `#EFE9DD`, ember `#FF5B2E`).

## Dependencies & packaging [V]
Python deps only in `requirements.txt`. Qt modules explicit in `scripts/gui/CMakeLists.txt`. Python stays `.py` in development; the engine stays packaging-friendly so Nuitka can be adopted later as a separate task. Exe name stays `ImageResolutionAnalyzer.exe` on purpose.

## Tests [V]
- Engine: `unittest` in `scripts/tests/` (`test_*.py`).
- GUI: ctest executables under `scripts/gui/tests/`, one folder per area: `backend/`, `ui/`, `features/`, `dashboard/` (with `fixtures/`), `resora/`. `tools/grab_screens.cpp` renders real windows to PNG for visual inspection (sample data).
- Targets are registered in `scripts/gui/tests/CMakeLists.txt` (`imgan_add_test`, `resora_add_test`).

## 2026-12-30 Visual verification modules [V]
- Engine `duplicates/`: `pixels.py` (full decode, 8 orientations), `verify.py` (verdicts), `verifygroups.py` (scan stage), `diffview.py` (red highlight PNG), `features.py` (OpenCV ORB align; cv2/numpy imported lazily), `cropped.py` + `croppedgroups.py` (crop/edit stage, skipped at threshold 100); command `commands/difference.py`. Fingerprint cache stores 8 hashes (`dstatus` "ok8"; old rows recompute).
- GUI: `widgets/comparison/differenceview.{h,cpp}`, used by Compare and the Duplicate Finder.
