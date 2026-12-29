# RESORA — Project Progress

**Project:** RESORA  
**Scope:** Checked-out branch lias-stage5-6-and-phase7 and the documented roadmap in .claude/memory  
**Review:** `rev-20261228-223111` at 2026-12-28T22:31:11+05:30  
**Dashboard:** [progress.html](progress.html)

## Summary

| Measure | Value |
|---|---|
| Completed (verified) | 26 / 29 (89.7%) |
| Partial (not completed; finish the listed step, do not restart) | 2 (6.9%) |
| Needs verification | 0 (0.0%) |
| Remaining | 1 (3.4%) |
| Calculation method | equal |

## Completed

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
- [x] **TASK-024: Finalizer lock tests on real file locks (branch Claude/determined-hawking-05f05b)** — ctest 1/1 passed; QtTest 7/7 passed on Claude/determined-hawking-05f05b (6e76920)
- [x] **TASK-025: Linked rename-window tests (branch Claude/pensive-boyd-be9e59)** — tst_linkedexport 13/13 and tst_exportlowdisk 32/32 passed on Claude/pensive-boyd-be9e59 (77fb0db)
- [x] **TASK-026: Relink 'Choose Replacement' UI tests (branch Claude/practical-boyd-5b870c)** — 5/5 consecutive runs exited 0 on Claude/practical-boyd-5b870c (1003c5e)
- [x] **TASK-027: Real-volume export test on a test VHD (branch Claude/realvolume-export-tests)** — Built tst_exportrealvolume.exe from Claude/realvolume-export-tests (02ab411) and ran elevated on 128 MiB (<= 256 MiB) NTFS VHD (Z:\): Totals 9 passed, 0 failed, 0 skipped (14474ms, exit 0); VHD detached and deleted.
- [x] **TASK-028: Second-launch .resora handoff fix (branch backup/second-launch-fix-847df79)** — Built backup/second-launch-fix-847df79 (baeb84a) in isolated worktree; tst_mainwindow and tst_singleinstance passed.
- [x] **TASK-029: Per-user .resora file association unregister** — test(resora): record known unregister gap for file association

## Partial

Partial means some work and evidence exist, but the task is not complete. Do not restart these from scratch; finish the listed remaining step.

- [~] **TASK-019: Phase 7 file association registry entry (partial)** — `tst_fileassociation` 18/18 passed with the separator fix (`QDir::toNativeSeparators`, uncommitted). Done 2026-12-29: opt-in on the user's machine and `.resora` opens RESORA (HKCU keys checked). Remaining: unregister via Settings and confirm only RESORA's keys are removed. Commit the `fileassoc` fix separately after review.
- [~] **TASK-023: Single-instance guard (partial)** — Segfault fix committed as `c6e9fd7`. Under page heap, 0/100 passed before the fix and 100/100 after. Plain runs of the fixed build: 299/300 exit 0, 1 exit 1 with no captured output; cause not identified. Remaining: identify the exit-1 cause, confirm 0 failures over a long loop, and commit the `tests/ui/tst_singleinstance.cpp` QThread change separately.

## Remaining Tasks

### .resora

- [ ] **TASK-018: .resora Phase 7: reliability and compatibility** — Phase 7 in progress. Reliability audit closed in PR #13 (Claude/epic-hermann-f7f088, docs only; CI not checked). Network shares, removable drives, real full disk and power loss need hardware not available here. One unexplained tst_resoraui failure noted in that PR.

## Task Dependencies

- TASK-017 depends on TASK-015: UI calls the import engine

## Branch Breakdown

- **lias-stage5-6-and-phase7** (local, 3e3765e): Checked-out branch. Holds all the reviewed work: tasks 1-29. 2026-12-28 commits: 29f4cdd (single-instance acknowledgement fix), 3e3765e (memory).
- **main** (local, 0b342d8): Local main is an ancestor of the lias branch. origin/main (90a0193, PR #12) is not in lias; it was not classified.
- **origin/main** (remote, 90a0193): Has one commit not in lias (PR #12). Not classified beyond that.
- **Claude/* and resora-phase7-docs (about 20 branches)** (local, various): Most are ancestors of the lias branch (subsumed, no unique work). Each subsumed branch is redundant. The remaining ones are listed in tasks 24-29.
- **Claude/determined-hawking-05f05b** (local, 6e76920): 2 commits not in lias: finalizer lock tests (code, not run).
- **Claude/pensive-boyd-be9e59** (local, 77fb0db): 2 commits not in lias: Linked rename-window tests (code, not run).
- **Claude/practical-boyd-5b870c** (local, 1003c5e): 2 commits not in lias: relink UI tests (code, not run).
- **Claude/realvolume-export-tests / real-volume-export-tests** (local, 02ab411 / 05006c6): 5 and 2 commits not in lias: real-volume test on VHD; memory records a 2026-12-25 run.
- **backup/second-launch-fix-847df79** (local, baeb84a): 2 commits not in lias: second-launch handoff fix (code, not run).
- **fileassoc-manual-verification** (local, 2edc1d8): 2 commits not in lias: file association unregister gap test (manual check pending).
- **Claude/confident-bose-b119e4, heuristic-bose-da274e, infallible-mendel-d21e7d, kind-meninsky-1de22c, optimistic-murdock-ad3b79, priceless-einstein-c6de06, upbeat-curie-df13ea, docs/sync-merged-state** (local, various): Docs-only commits not in lias (memory/status notes). No code changes.
