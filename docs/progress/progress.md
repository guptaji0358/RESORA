# RESORA — Project Progress

**Project:** RESORA  
**Scope:** Branch main (through PR #19) and the documented roadmap in .claude/memory  
**Review:** `rev-20270101-180000` at 2027-01-01T18:00:00+05:30  
**Dashboard:** [progress.html](progress.html)

## Summary

| Measure | Value |
|---|---|
| Completed (verified) | 39 / 39 (100.0%) |
| Partial (not completed; finish the listed step, do not restart) | 0 (0.0%) |
| Needs verification | 0 (0.0%) |
| Remaining | 0 (0.0%) |
| Calculation method | equal |

## Completed

- [x] **TASK-018: .resora Phase 7: reliability and compatibility** — Localhost share and disconnect checks, a Defender soak and virtual-disk full-volume and force-detach tests passed. Known limit (accepted): killing RESORA during an overwrite can leave no file at the destination; both versions remain as .tmp files. Leftover temp files are reported at the next export to the same destination, never removed. Closed by user decision: The user chose not to run the real-hardware cases (cannot provide the hardware as a solo developer); they are out of scope and remain UNTESTED. Checklist kept in .claude/memory/manual-tests/phase7-hardware-checklist.md.
- [x] **TASK-001: Engine scan, classification and CSV/TXT reports** — 128 unittest tests OK in this review
- [x] **TASK-002: Import: folder, single, multiple images, drag-drop** — tst_mainwindow 7 passed in ctest
- [x] **TASK-003: Saved Locations with path suggestions** — tst_dialogs 19, tst_widgets 21 passed in ctest
- [x] **TASK-004: Advanced Image Properties** — 8 passed, 0 failed (exit 0)
- [x] **TASK-005: Resolution Analytics engine command** — test_analytics within the 128 engine tests
- [x] **TASK-006: Analytics Dashboard and Detailed View** — Populated Dashboard (6 TOTAL IMAGES, 213.94 KB STORAGE USED, 2.52 MP, 1717x1224, Resolution Distribution) and Detailed View (35.66 KB avg, LARGEST FILE row) visually verified from real 6-image scan.
- [x] **TASK-007: Image Comparison (two images, synced zoom/pan)** — Loaded landscape_hd.png (1920x1080) and uhd_4k.png (3840x2160), exercised Sync zoom (ACTUAL SIZE -> 100% both panes), Sync pan drag, and verified INSIGHTS (4.00x pixels, 10.66 KB vs 28.85 KB, 16:9).
- [x] **TASK-008: Comparison Insights redesign** — tst_insights 10/10 passed in ctest
- [x] **TASK-009: Duplicate Finder detection (SHA-256 exact, dHash similar)** — 8 passed, 0 failed (exit 0)
- [x] **TASK-010: Duplicate Finder page layout and group hierarchy** — Inspected 1180x800 and 960x640 renders (main_dup_results_1180x800.png, main_dup_results_960x640.png).
- [x] **TASK-011: UI refinement (layout and spacing)** — 21 passed, 0 failed; tst_dialogs.exe 19 passed, 0 failed
- [x] **TASK-012: .resora Phase 1: file format foundation** — tst_resorafile passed in ctest
- [x] **TASK-013: .resora Phase 2: bundled export** — tst_bundledexport passed in ctest
- [x] **TASK-014: .resora Phase 3: linked export** — tst_linkedexport passed in ctest
- [x] **TASK-015: .resora Phase 4: import engine** — tst_resoraimport.exe and tst_resoraui.exe exited 0.
- [x] **TASK-016: .resora Phase 5: dashboard integration** — tst_dashboardstate passed in ctest
- [x] **TASK-017: .resora Phase 6: export and import UI** — tst_resoraui.exe exited 0.
- [x] **TASK-020: Linked export: source edit during rename window** — 2026-12-24 Phase 7 decisions: linked rename-window gap recorded
- [x] **TASK-021: .resora import: stale cache sweep** — sweepStaleCache declared in resoraimport.h:147
- [x] **TASK-022: Real-volume export tests** — Fixed requireMode() from void to bool and moved QSKIP to each test slot.
- [x] **TASK-027: Real-volume export test on a test VHD (branch Claude/realvolume-export-tests)** — Built tst_exportrealvolume.exe from Claude/realvolume-export-tests (02ab411) and ran elevated on 128 MiB (<= 256 MiB) NTFS VHD (Z:\): Totals 9 passed, 0 failed, 0 skipped (14474ms, exit 0); VHD detached and deleted.
- [x] **TASK-029: Per-user .resora file association unregister** — test(resora): record known unregister gap for file association
- [x] **TASK-019: Phase 7 file association registry entry** — 2026-12-29: Settings 'Remove association' run by UI Automation (agy, user-approved); both RESORA HKCU keys re-queried as absent. agy's before/after export showed no other association change (one Explorer BagMRU reorder).
- [x] **TASK-023: Single-instance guard** — Cause: test race in missingFileIsForwardedButIgnored (fixed wait, then a blocking join), reproduced on the MSVC build; fixed in b751633; 100/100 repeat runs exit 0. That the old MinGW exit-1 was the same race is inference.
- [x] **TASK-024: Finalizer lock tests on real file locks (branch Claude/determined-hawking-05f05b)** — tst_finalizerlocks ported; 7/7 passed
- [x] **TASK-025: Linked rename-window tests (branch Claude/pensive-boyd-be9e59)** — Two sharing-lock tests ported to tst_exportlowdisk; 32/32 passed. The old rename-window test was not ported: main now reports that edit as a source problem and already tests it.
- [x] **TASK-026: Relink 'Choose Replacement' UI tests (branch Claude/practical-boyd-5b870c)** — Two relink button tests ported to tst_resoraui; 20/20 passed
- [x] **TASK-028: Second-launch .resora handoff fix (branch backup/second-launch-fix-847df79)** — Old fix is superseded: main acknowledges before reacting. Its test was added to tst_singleinstance; 14/14 passed, five ctest runs.
- [x] **TASK-032: Unmerged memory notes on old docs branches** — Old docs branches reviewed against main: content already covered or out of date. User chose to delete them.
- [x] **TASK-033: Leftover changes on inspiring-herschel and kind-meninsky** — Leftovers reviewed: code superseded on main; the per-step timeout decision was added to DECISIONS.md; runbook dropped by user choice.
- [x] **TASK-030: Visual duplicate verification engine** — 147 engine tests OK. Tested on generated images only.
- [x] **TASK-031: Match verdicts and difference view on screen** — On-screen check on 40 wallpaper images (32 copies plus 8 altered): verdicts and Differences from Duplicate Finder and Compare. Found a verdict that depended on file order, fixed it (bcfaaca) and rechecked. Camera photos not tried.
- [x] **TASK-034: Tiny images no longer read as 0.00 MP** — A 10x10 image showed 0.00010 MP in the running app; the TXT analytics summary was not checked on screen.
- [x] **TASK-035: Subfolder toggle and caption stay consistent** — In the running app, turning the toggle off marked the result stale and opening a saved .resora switched it back on.
- [x] **TASK-036: Subfolder toggle enabled once a folder is selected** — In the running app the toggle was enabled straight after a folder import; the Open in Analytics path was not re-checked on screen.
- [x] **TASK-037: Relink table action buttons no longer clipped** — Both buttons were fully visible on each row in the running app; they were not clicked.
- [x] **TASK-038: Export and Open messages wrap long paths** — A long export success message wrapped in full in the running app; long Open error messages were not checked on screen.
- [x] **TASK-039: A grown dialog is kept on screen** — The Open dialog with two missing images stayed above the taskbar at 1920x1080; other display scaling was not checked.

## Needs Verification

- None.

## Partial

Partial means some work and evidence exist, but the task is not complete. Do not restart these from scratch; finish the listed remaining step.


## Remaining Tasks

None.

## Task Dependencies

- TASK-017 depends on TASK-015: UI calls the import engine

## Branch Breakdown

- **lias-stage5-6-and-phase7** (local, fe18362): Merged into main by PR #14.
- **main** (local, 0b342d8): Local main is an ancestor of the lias branch. origin/main (90a0193, PR #12) is not in lias; it was not classified.
- **origin/main** (remote, 9a34de3): Has 4 commits not in lias (PR #12 and #13 merges and memory notes); the file difference is CURRENT_STATE.md and implement.md only.
- **Claude/* and resora-phase7-docs (about 20 branches)** (local, various): Most are ancestors of the lias branch (subsumed, no unique work). Each subsumed branch is redundant. The remaining ones are listed in tasks 24-29.
- **Claude/determined-hawking-05f05b** (local, 6e76920): 2 commits not in lias: finalizer lock tests (code, not run).
- **Claude/pensive-boyd-be9e59** (local, 77fb0db): 2 commits not in lias: Linked rename-window tests (code, not run).
- **Claude/practical-boyd-5b870c** (local, 1003c5e): 2 commits not in lias: relink UI tests (code, not run).
- **Claude/realvolume-export-tests / real-volume-export-tests** (local, 02ab411 / 05006c6): 5 and 2 commits not in lias: real-volume test on VHD; memory records a 2026-12-25 run.
- **backup/second-launch-fix-847df79** (local, baeb84a): 2 commits not in lias: second-launch handoff fix (code, not run).
- **fileassoc-manual-verification** (local, 2edc1d8): 2 commits not in lias: file association unregister gap test (manual check pending).
- **Claude/confident-bose-b119e4, heuristic-bose-da274e, infallible-mendel-d21e7d, kind-meninsky-1de22c, optimistic-murdock-ad3b79, priceless-einstein-c6de06, upbeat-curie-df13ea, docs/sync-merged-state** (local, various): Docs-only commits not in lias (memory/status notes). No code changes.
- **Claude/inspiring-herschel-83c8e5** (local, 8a8c6fa): 4f13a88 (restore single-instance) has no equivalent commit here; it conflicts with existing code and was not merged.
- **Claude/suspicious-wing-9acc0f** (local, af2cf91): Some commits are already applied here; the rest have no patch-equivalent and were not re-reviewed.
- **Claude/confident-davinci-f651e7** (local, 30a9838): Its one commit is already applied here (patch-equivalent).

## Review History

- `rev-20270101-180000`: 39/39 completed
- `rev-20261231-234500`: 33/33 completed
- `rev-20261231-230000`: 31/33 completed
- `rev-20261231-220000`: 30/33 completed
- `rev-20261231-213000`: 27/33 completed
- `rev-20261231-203500`: 31/31 completed
- `rev-20261230-234208`: 30/31 completed
- `rev-20261230-192648`: 29/29 completed
- `rev-20261230-000556`: 28/29 completed
- `rev-20261229-220941`: 28/29 completed
- `rev-20261229-203056`: 26/29 completed
- `rev-20261229-201107`: 26/29 completed
- `rev-20261228-223111`: 28/29 completed
- `rev-20261228-201826`: 26/29 completed
- `rev-20261227-192000`: 23/29 completed
- `rev-20261227-185000`: 21/29 completed
- `rev-20261227-175850`: 14/29 completed
- `rev-20261227-162209`: 8/29 completed
- `rev-20261227-161655`: 8/23 completed
- `rev-20261227-autonoma-3`: 27/29 completed

## Limitations

- TASK-031: tried on AI-made wallpapers, not camera photos; the order fix is in bcfaaca.
- Visually-the-same can miss very small changes; very small or plain crops and mirrored crops can be missed.
- Not a full review: the other 29 tasks and other branches are carried from earlier reviews.
- TASK-018 real-hardware cases remain untested (user decision).
- Unmerged branches were not rebuilt or retested in this review.
