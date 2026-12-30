# TASK-018 Phase 7: manual hardware checklist (saved record, NOT to be run)

**2026-12-30 [U]:** the user will not run these (cannot provide the hardware as a solo developer). Kept as a backup in case hardware or help becomes available. Every case is UNTESTED; do not propose or schedule them unless the user asks.

Written 2026-12-30. The user chose to keep these open. Use test folders and copies of images only.
Never use E: for removal tests (it holds Qt). For each run record: date, result, error text, files left in the destination folder.

For every case: export a dashboard once to the destination, then re-export over it while causing the fault.
Pass = a clear error, no crash or hang, and the old or new `.resora` is still recoverable
(a leftover `.tmp` counts; see KNOWN_ISSUES 2026-12-30).

| # | Case | How | Result |
|---|---|---|---|
| 1 | USB removal during export (Bundled and Linked) | Spare stick; pull while the progress bar moves (use a large collection) | not run |
| 2 | USB removal during open | Open a large Bundled file from the stick, pull mid-extraction | not run |
| 3 | Power loss during export | Only on a machine you can afford to reset; spare drive; hold the power button mid-export | not run |
| 4 | NAS or real network drop | Export to a share on another machine, unplug the cable mid-export, then reconnect | not run |
| 5 | Third-party antivirus | Install one, repeat export/open of a large file several times (only Defender was tested) | not run |
| 6 | Full real volume | A spare stick filled to a few MB free, export a collection larger than that | not run |
