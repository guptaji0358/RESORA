# RESORA — Project Progress Checklist

- Scope: Checked-out branch lias-stage5-6-and-phase7 and the documented roadmap in .claude/memory
- Reviewed: 2026-12-27T16:22:09+05:30
- Review ID: rev-20261227-162209
- Dashboard: `progress.html` (same folder)

## Summary

| Metric | Value |
|---|---|
| Total tasks | 29 |
| Completed | 8 |
| Remaining | 5 |
| Needs verification | 16 |
| Verified completion | 27.6% |
| Calculation method | equal |

## Completed
- [x] **TASK-001: Engine scan, classification and CSV/TXT reports** — python -m unittest discover -s scripts/tests: 128 OK
- [x] **TASK-003: Saved Locations with path suggestions** — ctest 24/24 passed; user verified 2026-11-06.
- [x] **TASK-005: Resolution Analytics engine command** — Engine unittest OK.
- [x] **TASK-008: Comparison Insights redesign** — tst_insights 10/10 in ctest; renders at three widths.
- [x] **TASK-012: .resora Phase 1: file format foundation** — ctest passed; user approved.
- [x] **TASK-013: .resora Phase 2: bundled export** — ctest passed; user approved 2026-11-08.
- [x] **TASK-014: .resora Phase 3: linked export** — ctest passed; user approved 2026-11-08.
- [x] **TASK-016: .resora Phase 5: dashboard integration** — ctest passed; user approved 2026-11-09.

## Remaining Tasks
### .resora
- [ ] **TASK-018: .resora Phase 7: reliability and compatibility** — Phase 7 still in progress; network shares, removable drives and power loss untested.
- [ ] **TASK-019: Phase 7 file association registry entry** — Registry write not performed; manual check pending.
- [ ] **TASK-020: Linked export: source edit during rename window** — Known defect, not fixed.
- [ ] **TASK-021: .resora import: stale cache sweep** — Known gap, not implemented.
- [ ] **TASK-029: Per-user .resora file association unregister** — Unregister path has no test; manual association check still pending.

## Needs Verification
- [ ] **Needs verification: TASK-002: Import: folder, single, multiple images, drag-drop** — Run the app manually: Ctrl+O multi-select and drag-and-drop onto the window.
- [ ] **Needs verification: TASK-004: Advanced Image Properties** — Check the Properties table against real EXIF/ICC/DPI files (KNOWN_ISSUES).
- [ ] **Needs verification: TASK-006: Analytics Dashboard and Detailed View** — Inspect populated Dashboard and Detailed views with real analytics data.
- [ ] **Needs verification: TASK-007: Image Comparison (two images, synced zoom/pan)** — Test with real images; exercise zoom and pan by hand.
- [ ] **Needs verification: TASK-009: Duplicate Finder detection (SHA-256 exact, dHash similar)** — Measure the false-match rate on real photos at threshold 90.
- [ ] **Needs verification: TASK-010: Duplicate Finder page layout and group hierarchy** — User review of the page at 1180x800 and 960x640.
- [ ] **Needs verification: TASK-011: UI refinement (layout and spacing)** — Explain and check the 'FAILED' badge in sample renders; user review.
- [ ] **Needs verification: TASK-015: .resora Phase 4: import engine** — Manually open and import a .resora file in the app.
- [ ] **Needs verification: TASK-017: .resora Phase 6: export and import UI** — Visually check the export and import UI in the running app.
- [ ] **Needs verification: TASK-022: Real-volume export tests** — Run with RESORA_REALVOL_DIR set to a nearly full volume.
- [ ] **Needs verification: TASK-023: Single-instance guard** — Test single-instance behaviour on the current branch.
- [ ] **Needs verification: TASK-024: Finalizer lock tests on real file locks (branch Claude/determined-hawking-05f05b)** — Run tst_finalizerlocks on that branch and record the result.
- [ ] **Needs verification: TASK-025: Linked rename-window tests (branch Claude/pensive-boyd-be9e59)** — Run tst_linkedexport and tst_exportlowdisk on that branch.
- [ ] **Needs verification: TASK-026: Relink 'Choose Replacement' UI tests (branch Claude/practical-boyd-5b870c)** — Run tst_resoraui repeatedly on that branch to confirm the flake is gone.
- [ ] **Needs verification: TASK-027: Real-volume export test on a test VHD (branch Claude/realvolume-export-tests)** — Re-run with RESORA_REALVOL_DIR on a test VHD and record the output.
- [ ] **Needs verification: TASK-028: Second-launch .resora handoff fix (branch backup/second-launch-fix-847df79)** — Run tst_singleinstance on that branch and do a manual second-launch test.

## Task Dependencies
- TASK-017 depends on TASK-015 — UI calls the import engine.

## Branch Breakdown
- `lias-stage5-6-and-phase7` (local, fc60fee): Checked-out branch. Holds all the reviewed work: tasks 1-23 plus the code tasks.
- `main` (local, 0b342d8): Local main is an ancestor of the lias branch. origin/main (90a0193, PR #12) is not in lias; it was not classified.
- `origin/main` (remote, 90a0193): Has one commit not in lias (PR #12). Not classified beyond that.
- `Claude/* and resora-phase7-docs (about 20 branches)` (local, various): Most are ancestors of the lias branch (subsumed, no unique work). Each subsumed branch is redundant. The remaining ones are listed in tasks 24-29.
- `Claude/determined-hawking-05f05b` (local, 6e76920): 2 commits not in lias: finalizer lock tests (code, not run).
- `Claude/pensive-boyd-be9e59` (local, 77fb0db): 2 commits not in lias: Linked rename-window tests (code, not run).
- `Claude/practical-boyd-5b870c` (local, 1003c5e): 2 commits not in lias: relink UI tests (code, not run).
- `Claude/realvolume-export-tests / real-volume-export-tests` (local, 02ab411 / 05006c6): 5 and 2 commits not in lias: real-volume test on VHD; memory records a 2026-12-25 run.
- `backup/second-launch-fix-847df79` (local, baeb84a): 2 commits not in lias: second-launch handoff fix (code, not run).
- `fileassoc-manual-verification` (local, 2edc1d8): 2 commits not in lias: file association unregister gap test (manual check pending).
- `Claude/confident-bose-b119e4, heuristic-bose-da274e, infallible-mendel-d21e7d, kind-meninsky-1de22c, optimistic-murdock-ad3b79, priceless-einstein-c6de06, upbeat-curie-df13ea, docs/sync-merged-state` (local, various): Docs-only commits not in lias (memory/status notes). No code changes.
