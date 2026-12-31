# Milestones (status as last recorded; `docs/MILESTONE.md` was removed in `476ba09`, so evidence now lives in `implement.md`, `commit.txt` and git history)

| Milestone | Status | Automated evidence [R] | Manual check |
|---|---|---|---|
| Engine foundations (protocol, scan, classification, reports) | Implemented (git history) | 69 tests at GUI polish run | n/a [?] |
| GUI v1 → Darkroom identity, RESORA branding, import, header/rail | Implemented (git history) | — | [?] |
| GUI polish: Saved Locations, SVG assets, frameless dialogs, Enter-key fix | **FINISHED** | 69 py tests, ctest 6/6 (2026-11-05 run) | User verified 2026-11-06 (scenarios not itemised) |
| 1 Advanced Image Properties | Implemented; no separate MILESTONE.md section [V] | tests/test_properties.py, tst_properties | [?] |
| 2 Resolution Analytics | NOT FINISHED | 100 py tests, ctest 8/8 | Not done |
| 3 Image Comparison | NOT FINISHED | 100 py, ctest 9/9 | Not done |
| 4 Duplicate Finder | NOT FINISHED | 128 py, ctest 10/10 | Not done |
| UI Refinement (layout/spacing) | NOT FINISHED | ctest 10/10; real renders inspected via grab_screens (sample data) | Awaiting review |
| Analytics Dashboard (Dashboard + Detailed) | NOT FINISHED | ctest 11/11; renders inspected | Awaiting review |
| Comparison Insights redesign (uncommitted) | **[?] unknown / in progress**; not in MILESTONE.md | tst_insights.cpp exists; no recorded run | Not done |
| Independent feature organization (ToolRail, 2026-11-07) | NOT FINISHED | ctest 12/12, py tests pass | Not done |
| Fix: Duplicates page layout (2026-11-07) | NOT FINISHED | ctest 12/12; hosted-page renders inspected at 1180x800 and 960x640 (sample data) | Awaiting user review |

Roadmap (removed `docs/ROADMAP.md`): all four features implemented, 2–4 awaiting review. Next milestone: none approved [U: don't start before approval].

| Milestone | Status | Automated evidence [R] | Manual check |
|---|---|---|---|
| Redesign: Duplicates page structure (2026-11-07) | NOT FINISHED | ctest 12/12; renders inspected at 1180x800 and 960x640 | Uncommitted; awaiting user review |
| Redesign: Duplicates results as group hierarchy (2026-11-08) | NOT FINISHED | ctest 12/12; renders inspected (1 group, many groups, similar, empty) | Uncommitted; awaiting user review |
| `.resora` Phase 1: file format foundation (2026-11-08) | NOT FINISHED | ctest 13/13 (incl. tst_resorafile) | Uncommitted; awaiting user review; implement.md tracker 0/7 |
| `.resora` Phase 1 (update 2026-11-08) | COMPLETED (user approved) | — | superseded row above |
| `.resora` Phase 2: bundled export (2026-11-08) | COMPLETED (user-approved) | tst_bundledexport 27/27 (incl. ReplaceFileW 1175/1176/1177 handling via test seam), full ctest 14/14 (196 tests) | Uncommitted; awaiting user verification |
| `.resora` Phase 3: linked export (2026-11-08) | COMPLETED (user-approved 2026-11-08; earlier row text said in progress) | tst_linkedexport 12/12 (final source rehash), full ctest 15/15 | Uncommitted; awaiting user verification |
| `.resora` Phase 4: import/opening engine (2026-11-08) | NOT FINISHED | tst_resoraimport 16 passed; ctest 16/16 | Phase 4 approved by the user 2026-11-08 (implement.md COMPLETED); manual verification still not done |
| `.resora` Phase 5: dashboard integration (2026-11-08) | COMPLETED (user-approved 2026-11-09) | tst_dashboardstate 15 passed (after runtime-path correction); ctest 17/17 | Implemented, uncommitted; awaiting user review |
| `.resora` Phase 6: export/import UI (2026-11-09) | COMPLETED (user-approved 2026-11-10) | tst_resoraui 14 passed; ctest 18/18 | Uncommitted; not visually verified |
| `.resora` Phase 7: compatibility/reliability (2026-11-10) | COMPLETED (closed by user 2026-12-30; real-hardware cases waived, untested) | ctest 25/25; virtual-disk, loopback SMB and Defender tests | Not manually verified |

<!-- 2026-11-12 correction: the Phase 7 row above says "Uncommitted". Superseded: implementation = commit 954c4fb, low-disk audit follow-up = commit de8bedb; only the final test-strengthening (tst_exportlowdisk.cpp, 25 passed; ctest 21/21) is uncommitted. Still IN PROGRESS, not manually verified. -->

- 2026-11-12 `.resora` Phase 7 cache cleanup ownership: IN PROGRESS (awaiting review), uncommitted at the time (later state: see the commit correction above). Details: `implement.md`.

## 2026-12-23 independent verification pass (automated + rendered; NOT user verification)
Source checked: main checkout, branch lias-stage5-6-and-phase7 @ 8349ac1 (clean tree). Build: `out/build` reconfigured and rebuilt with Qt 6.12.1 MinGW + Tools\mingw1510_64. Tests run with both Qt and MinGW bin folders on PATH.
- Engine `python -m unittest discover -s scripts/tests` (out\.venv python): 128 tests, OK.
- GUI ctest: 21/21 passed.
- QTest PASS counts: tst_insights 10 (Totals 10, 0 failed); tst_analytics 11; tst_dashboard 10; tst_duplicates 8; tst_comparison 11; tst_dialogs 19; tst_mainwindow 7; tst_widgets 21; tst_resoraui 18.
- Renders (grab_screens, sample data): main/analytics/compare/duplicates at 1180x800 and 960x640; insights at 340/520/900 px (identical, different, same-aspect, extreme, invalid). Inspected by eye.

| Area | Rating | Status | Evidence / limits |
|---|---|---|---|
| Comparison Insights redesign | 7/10 | Working (automated + render) | Committed (bb5c35d and later), not uncommitted as earlier rows said. tst_insights 10/10. Renders show verdict, resolution/file-size bars, dimension diagram, aspect ruler, metadata table; invalid/zero-size inputs show explicit "unavailable" states. Limit: populated real-image data not used. |
| Image Comparison (GUI; no engine command) | 7/10 | Working (automated + render) | tst_comparison 11/11. A/B panels, swap, fit, sync zoom/pan toggles render at both sizes. Limit: placeholder images only, zoom/pan not exercised by hand. |
| Resolution Analytics (engine `analytics`) | 7/10 | Partially Working | test_analytics.py within the 128 engine tests. Analytics page renders only in the empty state; populated page not rendered (grab_screens needs an analytics.json that is not in the repo). |
| Analytics Dashboard (Dashboard + Detailed) | 6/10 | Partially Working | tst_dashboard 10/10, tst_dashboardstate in ctest. Renders show only the empty state; populated Dashboard/Detailed not inspected by eye. |
| Duplicate Finder page | 7/10 | Working (automated + render) | tst_duplicates 8/8. Results at 1180x800 and 960x640 show group hierarchy, stats, tabs. Limits: left column note clipped at bottom of 1180x800 (scrolls); "No preview" on sample paths expected. |
| UI Refinement (layout/spacing) | 7/10 | Working (automated + render) | Consistent spacing and typography across Analyzer readout, Compare, Duplicates, Analytics at both sizes. Open question: every render shows a header badge "FAILED" with no explanation; not investigated (likely sample state, unconfirmed). |

Observed, not bugs: the "UHD 4K" resolution class for 32x24 and 800x600 images in the Properties table comes from hard-coded sample data in scripts/gui/tests/tools/grab_screens.cpp, not from the engine.
Not done: real-image visual checks, populated analytics renders, 360 px width, display scaling, hover/keyboard behaviour. The user has NOT manually verified any of these areas in this pass.

<!-- 2026-12-23 manual pass: empty-state screens seen for Analyzer, Analytics, Compare, Duplicates; Settings dialog opened. A grey overlay hid page contents. Single-instance: not present on the pre-rebase branch 8349ac1; PR #10 (main 8610ff3) adds it, and it has not been re-tested after the rebase. .resora UI, Comparison Insights, and content of the review milestones: Not Tested. Automated ctest 21/21 passed. -->
- 2026-12-23: Phase 7 file association implemented (automated tests only; registry not written; manual check pending). Phase 7 remains IN PROGRESS. Details: implement.md "Phase 7 - File association implementation".

| Visual duplicate verification (2026-12-30) | NOT FINISHED (awaiting user check) | engine 147 tests, ctest 25/25 on 95c026b/437bd7e | Not done; real photos untried |
