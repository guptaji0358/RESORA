# RESORA — Project Progress

- **Review ID:** `rev-20261227-192000`
- **Reviewed At:** `2026-12-27T19:20:00+05:30`
- **Scope:** Checked-out branch lias-stage5-6-and-phase7 and the documented roadmap in .claude/memory
- **Verified Completion:** **93.1%** (27/29 completed)
- **Needs Verification:** 1 (3.4%)
- **Remaining:** 1 (3.4%)

## Category Breakdown

| Category | Total | Completed | Needs Verification | Remaining | Verified % |
| --- | ---: | ---: | ---: | ---: | ---: |
| Engine | 1 | 1 | 0 | 0 | 100.0% |
| GUI | 2 | 2 | 0 | 0 | 100.0% |
| Properties | 1 | 1 | 0 | 0 | 100.0% |
| Analytics | 2 | 2 | 0 | 0 | 100.0% |
| Comparison | 2 | 2 | 0 | 0 | 100.0% |
| Duplicates | 2 | 2 | 0 | 0 | 100.0% |
| UI | 1 | 1 | 0 | 0 | 100.0% |
| .resora | 16 | 14 | 1 | 1 | 87.5% |
| App | 2 | 2 | 0 | 0 | 100.0% |

## Completed (27)

- [x] **TASK-001** (Engine, `lias-stage5-6-and-phase7`) — Engine scan, classification and CSV/TXT reports
  - python -m unittest discover -s scripts/tests: 128 OK
- [x] **TASK-002** (GUI, `lias-stage5-6-and-phase7`) — Import: folder, single, multiple images, drag-drop
  - Ctrl+O single, multi-select, folder import, and Windows OLE FileDrop drag-and-drop (folder & multiple files) all verified visually in running app.
- [x] **TASK-003** (GUI, `lias-stage5-6-and-phase7`) — Saved Locations with path suggestions
  - ctest 24/24 passed; user verified 2026-11-06.
- [x] **TASK-004** (Properties, `lias-stage5-6-and-phase7`) — Advanced Image Properties
  - tst_properties.exe 8/8 passed (exit 0); engine properties/scan matched 4 synthetic EXIF/ICC/DPI/Orientation/RGBA/Grayscale images 100%.
- [x] **TASK-005** (Analytics, `lias-stage5-6-and-phase7`) — Resolution Analytics engine command
  - Engine unittest OK.
- [x] **TASK-006** (Analytics, `lias-stage5-6-and-phase7`) — Analytics Dashboard and Detailed View
  - Populated Dashboard and Detailed views inspected with real 6-image scan data (live_d1_analytics_dashboard.png, live_e3_detailed_view.png).
- [x] **TASK-007** (Comparison, `lias-stage5-6-and-phase7`) — Image Comparison (two images, synced zoom/pan)
  - Two-image comparison, synced zoom/pan, and Insights verified in running app (live_d2_compare_fit.png, live_d3_compare_actual_zoom.png, live_d4_compare_panned.png).
- [x] **TASK-008** (Comparison, `lias-stage5-6-and-phase7`) — Comparison Insights redesign
  - tst_insights 10/10 in ctest; renders at three widths.
- [x] **TASK-009** (Duplicates, `lias-stage5-6-and-phase7`) — Duplicate Finder detection (SHA-256 exact, dHash similar)
  - tst_duplicates.exe 8/8 passed (exit 0); engine duplicates --threshold 90 on 17 images: 2/2 exact recall, 3/3 similar recall, 0/12 (0%) false-match rate.
- [x] **TASK-010** (Duplicates, `lias-stage5-6-and-phase7`) — Duplicate Finder page layout and group hierarchy
  - Duplicate Finder layout at 1180x800/960x640 and live grouped results verified visually (live_c5_duplicates_exact.png).
- [x] **TASK-011** (UI, `lias-stage5-6-and-phase7`) — UI refinement (layout and spacing)
  - tst_widgets (21/21) & tst_dialogs (19/19) passed. 'FAILED' badge in sample renders explained: grab_screens.cpp:172-177 calls setFailed() on hidden aProgress_, persisting AppHeader chip via mainwindow.cpp:318-319.
- [x] **TASK-012** (.resora, `lias-stage5-6-and-phase7`) — .resora Phase 1: file format foundation
  - ctest passed; user approved.
- [x] **TASK-013** (.resora, `lias-stage5-6-and-phase7`) — .resora Phase 2: bundled export
  - ctest passed; user approved 2026-11-08.
- [x] **TASK-014** (.resora, `lias-stage5-6-and-phase7`) — .resora Phase 3: linked export
  - ctest passed; user approved 2026-11-08.
- [x] **TASK-015** (.resora, `lias-stage5-6-and-phase7`) — .resora Phase 4: import engine
  - tst_resoraimport.exe/tst_resoraui.exe exited 0, and live .resora open + OPEN restore verified visually in running app.
- [x] **TASK-016** (.resora, `lias-stage5-6-and-phase7`) — .resora Phase 5: dashboard integration
  - ctest passed; user approved 2026-11-09.
- [x] **TASK-017** (.resora, `lias-stage5-6-and-phase7`) — .resora Phase 6: export and import UI
  - Export and Open UI visually verified in running app with real Bundled .resora export.
- [x] **TASK-020** (.resora, `lias-stage5-6-and-phase7`) — Linked export: source edit during rename window
  - Fixed in 00d2257 (refuse linked publish when a source changes before the swap; regression test in tst_linkedexport). Full ctest 24/24 on the combined branch, 2026-12-27. Real-volume rename timing not tested.
- [x] **TASK-021** (.resora, `lias-stage5-6-and-phase7`) — .resora import: stale cache sweep
  - Automated: tst_resorareliability (sweep cases incl. dead-owner removal, active/recent kept, no link following, open session untouched) passed 4/4 suites in ctest on 2026-12-27; startup sweep called from main.cpp:49. Manual crash-leftover check not done.
- [x] **TASK-022** (.resora, `lias-stage5-6-and-phase7`) — Real-volume export tests
  - Fixed requireMode() QSKIP helper, rebuilt, and ran all 4 RESORA_REALVOL_MODE modes on an elevated 128 MiB NTFS VHD (exit 0 across all modes).
- [x] **TASK-023** (App, `lias-stage5-6-and-phase7`) — Single-instance guard
  - Fixed in d6e88e1: use-after-free in InstanceServer::onReadyRead (socket touched after emit). tst_singleinstance 40/40 passed on the combined branch, 2026-12-27; full ctest 24/24. The earlier flake did not reproduce in these runs.
- [x] **TASK-024** (.resora, `lias-stage5-6-and-phase7`) — Finalizer lock tests on real file locks (branch Claude/determined-hawking-05f05b)
  - Branch Claude/determined-hawking-05f05b (6e76920) in isolated worktree: ctest -R tst_finalizerlocks 1/1 passed (3.22s); tst_finalizerlocks.exe 7/7 passed (exit 0).
- [x] **TASK-025** (.resora, `lias-stage5-6-and-phase7`) — Linked rename-window tests (branch Claude/pensive-boyd-be9e59)
  - Branch Claude/pensive-boyd-be9e59 (77fb0db) in isolated worktree: ctest 2/2 passed (40.02s); tst_linkedexport.exe 13/13 passed; tst_exportlowdisk.exe 32/32 passed (exit 0).
- [x] **TASK-026** (.resora, `lias-stage5-6-and-phase7`) — Relink 'Choose Replacement' UI tests (branch Claude/practical-boyd-5b870c)
  - Branch Claude/practical-boyd-5b870c (1003c5e) in isolated worktree: tst_resoraui.exe passed 5/5 consecutive runs (exit 0, 3m19s total, no flake).
- [x] **TASK-027** (.resora, `lias-stage5-6-and-phase7`) — Real-volume export test on a test VHD (branch Claude/realvolume-export-tests)
  - Re-ran from elevated PowerShell on 128 MiB NTFS VHD: 9/9 passed, 0 failed.
- [x] **TASK-028** (App, `lias-stage5-6-and-phase7`) — Second-launch .resora handoff fix (branch backup/second-launch-fix-847df79)
  - Live second-launch and third-launch .resora handoff verified on backup/second-launch-fix-847df79.
- [x] **TASK-029** (.resora, `lias-stage5-6-and-phase7`) — Per-user .resora file association unregister
  - Fixed in a60d631: unregister removes .resora only when its default still points to our ProgID, and never removes other keys. tst_fileassociation (incl. unregisterRemovesOnlyOwnedKeys, unregisterKeepsForeignExtensionButRemovesOwnProgId) passed 2026-12-27. Real-registry check not done.

## Needs Verification (1)

- [ ] **TASK-019** (.resora, `lias-stage5-6-and-phase7`) — Phase 7 file association registry entry
  - Per-user HKCU code, quoting/opt-in tests (0c4e366) and unregister-only-own-values fix (865145c) are on lias-stage5-6-and-phase7; full ctest 24/24. The real HKCU registration and Explorer check still needs you to run it; not done here.

## Remaining (1)

- [ ] **TASK-018** (.resora, `lias-stage5-6-and-phase7`) — .resora Phase 7: reliability and compatibility
  - Phase 7 in progress. Reliability audit closed in PR #13 (Claude/epic-hermann-f7f088, docs only; CI not checked). Network shares, removable drives, real full disk and power loss need hardware not available here. One unexplained tst_resoraui failure noted in that PR.

## Limitations

- Remaining 1 task(s) (see Remaining). progress.html not regenerated.
