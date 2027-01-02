# Current state (update after each meaningful change)

**Read first:** the newest entry is the 2026-12-23 section near the bottom. Entries dated 2026-11-06 through 2026-11-22 are history; their "uncommitted" and "docs/..." mentions are superseded by the 2026-12-23 audit (`docs/` removed in `476ba09`).

Last updated: 2026-11-06 (memory system creation). Evidence: `git status`/`git log` snapshot at session start + docs read.

## Git [V]
- Branch `main`, last commit `04c9e02 refactor(gui): UI refinement of layouts, spacing and buttons`.
- Nothing from later work is committed. Nothing was committed or pushed by the memory task.

## Uncommitted work present in the working tree [V]
1. **Analytics Dashboard** (Dashboard + Detailed View, QPainter charts) — documented in `docs/MILESTONE.md` (NOT FINISHED, awaiting user review) and in `commit.txt` last block.
2. **Image Comparison "Insights" redesign (appears in progress)** [V files, ?scope]: new `insightmetrics`, `insightsview`, `insightcanvas`, `metadatacompare`, `dimensiondiagram`, `aspectindicator`, `filesizebars`, `resolutionchart`, `collapsiblesection`, `tst_insights.cpp`; modified `comparison.*`, `comparisontable.*`. Header comment says: Quick Verdict + visual comparisons (resolution, file size, dimensions, aspect, metadata) + collapsible written explanations, presentation only, numbers from `Comparison::metrics`.
   - **Not recorded** in `docs/MILESTONE.md` or `commit.txt`; its verification status, tests run and approval are **[?] unknown**. Do not treat as finished.
3. `AgentsMemory/` and CLAUDE.md memory section (this task).
4. Modified `docs/MILESTONE.md`, `commit.txt` (milestone paperwork).

## Milestone status snapshot (details: MILESTONES.md)
Roadmap 1–4 implemented; Milestones 2, 3, 4, UI Refinement, Analytics Dashboard all "NOT FINISHED — awaiting manual verification" per `docs/MILESTONE.md`. Only the "GUI polish / Saved Locations" milestone is FINISHED.

## Latest recorded automated evidence [R from docs/MILESTONE.md]
Dashboard milestone (2026-11-06): `run.bat /nolaunch` — engine selfcheck, Python tests (128 at Milestone 4), ctest 11/11 passed. Not re-run for the Insights work as far as docs show [?].

## Session log
- 2026-11-06: user requested AgentsMemory; created. User confirmed the Comparison Insights status is correctly recorded as unknown/unfinished (their reply "yes correct"). User then made automatic memory updates mandatory; WORKFLOW.md and CLAUDE.md updated. No app code changed; no manual or automated app testing involved.

## Next actions (suggested, awaiting user direction) [I]
- User reviews/approves the Dashboard milestone; user manually verifies unverified milestones.
- Clarify with the user the status of the Insights work (finish, document in MILESTONE.md/commit.txt).
- Do not start another milestone before approval [U].

## 2026-11-07 update
Independent-feature organization implemented (ToolRail, hosted Duplicates/Properties pages, Analytics own source, hand-offs). `run.bat /nolaunch`: ctest 12/12. NOT manually/visually verified; nothing committed. Details: docs/MILESTONE.md, docs/GUI.md. Note: git was clean at session start, so earlier "uncommitted work" notes above are stale (those commits exist).

## 2026-11-07 C++ layout [V]
- GUI now `scripts/gui/include` + `scripts/gui/src` + `scripts/gui/main` (see docs/GUI.md, DECISIONS.md). `run.bat /nolaunch` exit 0, ctest 12/12 passed (automated). Not visually/manually verified; not committed. `commit.txt` not updated for this.

- [V] 2026-11-07 [U] Left ToolRail removed; tool navigation moved into the title bar (ToolNav inside AppHeader). Built + ctest OK; NOT visually inspected.

- [V] 2026-11-07 Duplicates page layout fix (user-reported mixed-up layout): QGridLayout for the 8 metric cards, flexible setup column (min 320/max 360, stretch 1:2), member pane min width 340, group list elided. `run.bat /nolaunch` ctest 12/12; Claude inspected hosted-page renders (grab_screens, sample data) at 1180x800 and 960x640. User has not verified; nothing committed. See docs/MILESTONE.md.

- [V] 2026-11-07 Stage 1 committed as c1ef529 (previous Duplicates grid fix; not pushed; AnimeWatchURL.json left untracked, unrelated). Stage 2 [U]: Duplicates page redesigned (header; scrolling Sources/Options sections with the Find action pinned below; results grouped as Exact / Visually similar / Scan; member buttons under text). UNCOMMITTED per user. `run.bat /nolaunch` OK, ctest 12/12; Claude inspected grab_screens renders at 1180x800 and 960x640; user has not verified. At 960x640 the page still scrolls vertically (safety net).

- [V] 2026-11-08 Duplicates results refactored to group hierarchy [U request] (`duplicatefinder_results.cpp`: `fillGroups`, `groupHeader`, `memberRow`; QListWidget/splitter removed; `selectGroup` removed). `run.bat /nolaunch` OK, ctest 12/12; Claude inspected `grab_screens <dir> dup` renders (1 group, many, similar, empty). User has not verified; NOT committed/pushed; `commit.txt` not updated. Previous Stage 2 redesign still uncommitted too.

## 2026-11-08 `.resora` Phase 1 [V]
- Phase 1 (File Format Foundation) implemented, uncommitted: `resora_format` library (`scripts/gui/include|src/resora/`), `tst_resorafile`, docs/RESORA_FORMAT.md; tracker in implement.md = 0/7 completed, Phase 1 IN PROGRESS (awaiting user review), 2-7 NOT STARTED. Review round 1 done: whole-file hash documented+tested, writer pre-commit size/layout checks, JSON Schemas in docs/schemas/resora/; run.bat /nolaunch OK, ctest 13/13. Awaiting user approval. NOTE: `run.bat` reads only ONE switch, so `/nolaunch /nocommit` still auto-commits (happened once; undone with reset --mixed). Use `/nocommit` alone when commits are forbidden (it launches the app). Not integrated into the app/dashboard (by design). Phases 2-7 not started; each needs its own prompt.

## 2026-11-08 `.resora` Phase 2 [V]
- Phase 1 formally approved by the user [U] (COMPLETED). Phase 2 Bundled Export implemented, uncommitted: `resora::exportBundled` (`scripts/gui/include|src/resora/bundledexport.*`), additive Writer progress/cancel callback, `tst_bundledexport` 15/15; full ctest 14/14 suites (184 tests) passed after review fixes (progress `permille`/`Stage::Done`, source-change/locked-destination/cancel tests). Not `run.bat`; no manual verification. Tracker 1 completed / 1 in progress / 5 not started (14.29%). Do not use `run.bat` without `/nocommit` working (auto-commit incident). API and mapping: docs/RESORA_FORMAT.md.
- Later 2026-11-08: user review required crash-safe destination replacement; done via `destinationfinalizer.*` (ReplaceFileW + backup, MoveFileExW for new, retry on locks). `tst_bundledexport` now 21/21, full ctest 14/14 (190 tests). Phase 2 stays IN PROGRESS awaiting user review; Phase 3 not started; nothing committed/pushed.
- Second review pass 2026-11-08: ReplaceFileW 1175/1176/1177 handled explicitly (state-observing finalizer, `NeedsAttention` + `keepTemp`, never deletes uncertain files); `tst_bundledexport` 27/27, full ctest 14/14 (196 tests). Documented vs assumed behaviour in docs/RESORA_FORMAT.md. Phase 2 still IN PROGRESS; no Phase 3; nothing committed.

## 2026-11-08 `.resora` Phase 3 [V]
- Phase 2 approved [U] (COMPLETED). Phase 3 Linked Data Export implemented, uncommitted: `resora::exportLinked` (`linkedexport.*`), shared `exportcommon.*` (Bundled refactored onto it, behaviour unchanged). `tst_linkedexport` 12/12, full ctest 15/15; review fix [V]: final rehash of every source (size + SHA-256 vs validation) before finalizing, cancellable, tested with same-size edit + restored mtime. No `run.bat`, no manual verification. Tracker 2 completed / 1 in progress / 4 not started (28.57%). Path policy and schema: docs/RESORA_FORMAT.md. Awaiting user approval; Phase 4 not started.


## 2026-11-08 `.resora` Phase 4 [V]
- Phase 4 Import/Opening engine implemented, uncommitted: `resora::openResora/relinkAndOpen/closeDocument/readThumbnail` (`resoraimport.h`, 4 .cpp files in `resora_format`), Final correction: extraction cancel is per 1 MiB chunk (`Reader::copyResource` optional chunk callback, default no-op); new test `cancelDuringSingleLargeImageStopsBetweenChunks`; `tst_resoraimport` passed (new case added; CTest hides per-case totals), full ctest 16/16 [V, ctest direct]. Phase 4 stays IN PROGRESS pending review. Linked: abs path then relative (folder vs document base, `imageRoot` override), size+SHA-256 mandatory, all failures collected, `LinksBlocked` returns no document, relink revalidates all. Bundled: extract to marked `doc-<uuid>` cache folder, verified, cleaned on fail/cancel. Awaiting user review; Phase 5 not started. No `run.bat`, no manual verification.

## 2026-11-08 `.resora` Phase 5 [V]
- Phase 4 approved [U]. Phase 5 dashboard integration implemented, uncommitted: `dashboard::{plan,exportBundled,exportLinked,restore,Session}` (`backend/dashboard/dashboardstate.h`), `AnalyticsPanel::result()`; `tst_dashboardstate` 12/12, full ctest 17/17 (direct cmake/ninja, no run.bat). No UI wiring (Phase 6). Awaiting review; Phase 6 not started. implement.md still lists Phase 3 IN PROGRESS (user did not say it was approved).

## 2026-11-08 Phase 5 final-review corrections [V]
- A: restored dashboard now uses runtime paths: `AnalyticsPanel::showRestored` + `dashboard::runtimePaths`; persisted analytics JSON unchanged; `restore()` rejects unresolved files; no fallback to stale paths. `tst_dashboardstate` 15 passed, full ctest 17/17 (direct cmake/ninja). B: commit f8d169b is unreachable (reflog: made, then `reset --mixed HEAD~1`); HEAD is 85c2626; Phase 5 files are uncommitted/untracked; nothing changed in history. C: tracker now Phase 1-4 COMPLETED (Phase 3 user-approved), Phase 5 IN PROGRESS, 6-7 NOT STARTED (4/7). No run.bat, no manual/GUI verification, nothing committed. Phase 6 not started.

## 2026-11-09 `.resora` Phase 6 [V]
- Phase 5 approved [U]. Phase 6 UI implemented, uncommitted: export/open dialogs, relink panel, jobs (worker waits on destroy), MainWindow shortcuts; `tst_resoraui` 14 passed, ctest 18/18. Relinks that passed persist across retries. Not visually verified; Phase 7 not started.

## 2026-11-09 Phase 6 final-integration verification [V]
- Added `tst_mainwindow` (7 tests: Ctrl+Shift+E/O wiring via QShortcut::activated, repeat/nested activation guarded, success swap A->B with old cache released only after B active, failed/cancelled/relink-failure keep A). MainWindow got a `dashboardDialogOpen_` re-entrancy guard and `dashboardSession()` accessor; open dialog is destroyed before the session is adopted. Lifecycle reviewed: no rewrite needed. Phase 6 stays IN PROGRESS; not visually verified; nothing committed; Phase 7 not started.

## 2026-11-10 Phase 6 correction: relink table + Remove from Dashboard [V]
- Implemented, uncommitted: table-based `RelinkPanel` + `RelinkModel`, `OpenOptions::omitImages` (per-call, Linked only), `State/Restored::removedRoles`, optional `layout.omitted_roles`. Default Phase 4 blocking unchanged. Details in implement.md. Automated: ctest 19/19; manual/visual none. Phase 6 still IN PROGRESS. Risk: restored dashboards export from the persisted (original) analytics paths (pre-existing Phase 5 design), so re-exporting a relinked/Bundled-opened dashboard needs those paths to exist.

## 2026-11-10 Phase 6 final review: re-export + omitted_roles [V]
- Found export used persisted analytics paths; fixed: `State::restored/runtimePaths` (filled by `restore`, exposed by `AnalyticsPanel`, passed in `MainWindow::exportDashboard`); `plan()` uses only runtime paths for restored dashboards, no stale fallback. Bundled re-export after deleting the source dir now works while the session is active. `omitted_roles` reader tightened (null/duplicates rejected), schema entry added. New tests in `tst_dashboardstate` (23 passed); full ctest 19/19 (direct cmake/ninja, no run.bat). No manual/visual verification. Backward compatibility of `omitted_roles` NOT verified (Phase 7 item). Phase 6 IN PROGRESS; nothing committed; Phase 7 not started. Supersedes the "Risk" note in the 2026-11-10 relink entry.

## 2026-11-10 Phase 7 (compatibility/reliability) implemented, uncommitted [V]
- Phase 6 approved [U]; Phase 7 IN PROGRESS. Added: `schemaVersionProblem` policy (reader + restore), hashed duplicate-id checks, JSON cache marker with pid + `sweepStaleCache` run from `main()`, safe extraction extensions/stems, docs in `docs/RESORA_FORMAT.md` (Phase 7 section), evidence in `implement.md`. New `tst_resorareliability` (9), `tst_resorafile` 27, `tst_dashboardstate` 24; full ctest 20/20 (direct cmake/ninja). No format change, no migrations. No manual/visual verification; Windows/local NTFS only; no disk-full/network/power-loss tests. Nothing committed.

## 2026-11-12 Phase 7 continuation [V]
- Added `unicodeAndLongPathRoundTrip` (tst_resorareliability now 10). Full ctest 20/20 (direct cmake/ninja, Qt DLLs on PATH; without PATH ctest reports 0xc0000135 for Qt test binaries). No product code change, run.bat not run, nothing committed, no manual verification.
- Phase 7 IN PROGRESS pending review. Open decisions: file association; real low-disk test. (omitted_roles schema policy resolved 2026-11-12: layout version 2 when omitted_roles present; reader accepts 1 and 2; older Phase 5 readers reject 2.) Details: docs/RESORA_FORMAT.md "Open Phase 7 items".

## 2026-11-12 omitted_roles compatibility [V]
- Layout schema 2 introduced for files with omitted_roles; fixtures `scripts/gui/tests/dashboard/fixtures/`; real pre-change reader probe checked. tst_dashboardstate 27 passed/1 skipped; full ctest 20/20 (direct cmake/ninja, Qt on PATH). No file association change, no run.bat, no commit. Phase 7 IN PROGRESS. Details: implement.md "omitted_roles compatibility".

## 2026-11-12 Phase 7 low-disk reliability [V]
- Export had no up-front free-space check; added (`InsufficientStorage`, container + 16 MiB reserve) for Bundled and Linked, plus Writer byte-limit seam (`OutOfSpace`). Deterministic tests: `tst_exportlowdisk` 16/16; full ctest 21/21 (direct build). Details: implement.md "low-disk reliability". Real full disk not tested; ENOSPC on real disk surfaces as WriteFailed. Phase 7 IN PROGRESS, nothing committed.

## 2026-11-12 Phase 7 low-disk audit corrections [V]
- Finalizer now checks FlushFileBuffers (clean `Failed`, nothing moved); `setByteLimit` and the `*With` export functions moved out of public headers (`exportinternal.h`, `detail::WriterLimit`). Focused ctest 7/7; full suite and run.bat not run. Open: source-growth vs estimate, real ENOSPC classification, test gaps. Phase 7 IN PROGRESS, nothing committed.
- 2026-11-12 audit follow-up: Bundled caps Writer budget at the preflight estimate (grown source -> `SourceProblem`, not a space error; reserve is a margin, not a guarantee); `FinalizeOps::flush` internal seam with 3 tests; `tst_exportlowdisk` per-test temp dirs, 22 cases (growth, uncertain keeps temp+backup). Focused 6/6, full ctest 21/21 (direct build, Qt on PATH). run.bat not run, nothing committed, no manual verification. Phase 7 IN PROGRESS.

## 2026-11-12 Phase 7 final low-disk audit corrections [V]
- **Git correction (supersedes every "nothing committed" / "uncommitted" statement in the 2026-11-10..12 Phase 7 entries above, which are history):** Phase 7 implementation is commit `954c4fb`; the low-disk audit follow-up (source-growth budget cap, `FinalizeOps::flush` seam, 22-case `tst_exportlowdisk`, docs/memory) is commit `de8bedb` (11 files; the audit snapshot saw it as ten modified unstaged files, it was committed afterwards). Neither was made by this task; nothing pushed [V: git log].
- This task (uncommitted, only `scripts/gui/tests/tst_exportlowdisk.cpp` changed in code): the two Bundled growth tests now prove the byte budget stops the write before the post-write hook/verification (mutation-checked: with the cap disabled both fail); progress recorders (no `Done`, permille < 1000) added to every full-export failure test that lacked one; new export-level test `bundledExportFlushFailureKeepsDestinationAndRemovesTemp` via the existing `seams.finalize` seam (no production change). `tst_exportlowdisk` 25 passed (23 cases + init/cleanup), full ctest 21/21 (direct cmake/ninja, Qt on PATH). run.bat not run; no manual/visual verification. Phase 7 IN PROGRESS; file association not started.


## 2026-11-12 Phase 7 linked-path security + cache safety [V]
- Implemented, uncommitted (git: HEAD 6c032d2 already contains the earlier low-disk test work; this task touched only 9 source/test files + docs/memory). See DECISIONS.md and implement.md. tst_resoraimport 21, tst_resorareliability 16, tst_dashboardstate 28(+1 skip); full ctest 21/21 (direct build). run.bat not run; no manual verification. Phase 7 IN PROGRESS; file association not started.

## 2026-11-12 Phase 7 security audit follow-up [V] (uncommitted; Phase 7 still IN PROGRESS)
- Added mapped-drive rejection (`isRemoteDriveLetter`, QueryDosDeviceW first, GetDriveTypeW fallback) and `DirLock` (Windows) inside `removeOwnedCacheDir`. Tests added: `tst_resoraimport::driveLettersLocalRemoteAndSubst` (SUBST via DefineDosDevice, no network), `tst_resorareliability::dirLockBlocksRenameAndSwapButNotChildDeletion`, `dirLockRefusesJunction`. Claude automated: full ctest 21/21 passed. Manual/real-SMB: not done.
- Gap recorded, not fixed (accepted): `Session` pending list is lost when the object is destroyed (MainWindow replace/reset); startup sweep is the fallback.

## 2026-11-12 Phase 7 application-level cache cleanup ownership [V]
- Implemented, uncommitted: `dashboard::CacheCleanupManager` (`scripts/gui/include|src/backend/cachecleanupmanager.*`) shared by MainWindow, every `Session` and the Open dialog's import job; retries at dashboard replacement, reset points, Open dialog close and `~MainWindow`. Pending folders survive session destruction; every retry re-applies the close ownership check.
- Automated: full ctest 21/21 (direct cmake/ninja, Qt on PATH); `tst_dashboardstate` 28 + 1 skipped (4 new cleanup cases). `run.bat` not run; no manual/GUI verification. Phase 7 IN PROGRESS; file association not started. Details: implement.md "Phase 7 - Application-level cache cleanup ownership".

## 2026-12-23 memory refresh (project-memory skill) [V git]
- HEAD is `0ef01ce` (test(resora): tighten low-disk export tests). Recent commits after the 2026-11-22 entry: `bb5c35d` GUI widgets/backend regrouped into category folders (157 files), `ef8d84f` assets grouped into actions/files/status, `476ba09` **docs/ folder removed**, `0ef01ce` low-disk test tightening. Commit hashes in the 2026-11-12 entries are still valid history.
- Untracked: `.claude/skills/*` (12 skill folders). Not committed by this refresh.
- Source paths changed by `bb5c35d`: `scripts/gui/include|src/resora/`, `.../backend/` and similar now sit in category subfolders; older path mentions in this file and DECISIONS.md may be stale. Verify with source before relying on them.
- No product code changed by this refresh; no tests run; no manual verification.

- 2026-11-22: `scripts/gui/tests/` regrouped into subfolders (backend/, ui/, features/, dashboard/ incl. fixtures, resora/, tools/); `tests/CMakeLists.txt` uses `imgan_add_test(<dir> <name>)` / `resora_add_test`; target and ctest names unchanged. Automated: run.bat build + ctest 21/21 passed. Not committed. Note: run.bat reads only the first switch, so `/nolaunch /nocommit` still auto-commits.

## 2026-12-23 file-type icon and registry (icon-design-and-registry skill) [V/U]
- App icon already present and applied: `setWindowIcon` in main.cpp, mainwindow.cpp, aboutdialog.cpp; `resora.rc` wired in scripts/gui/CMakeLists.txt (Windows). Not changed.
- Added document icon `scripts/Assets/app/resora-file.ico` (7 sizes, 16-256; badge text at >=48 px), generated by `generate_file_icon.py` (reuses mark cells from `generate_icon.py`). Preview checked by viewing the PNG render.
- Added `scripts/Assets/app/register_file_types.ps1` (HKCU, ProgID `RESORA.resoraFile.1`, DefaultIcon, `"exe" "%1"`, SHChangeNotify; `-Unregister` switch). Parse-checked only; NOT executed (changes registry).
- `.resora` opens from the command line: main.cpp passes a `.resora` argument to `MainWindow::openDashboardPath`, which pre-fills the Open dialog (user still confirms). Single-instance forwarding does not exist and was not added.
- Not done: `.reg` files (paths machine-specific; the .ps1 replaces them); installer (.iss/.wxs/.nsi: none in repo).
- Verification: `run.bat /nolaunch /nocommit` reached stage 5/9 (engine selfcheck + 128 Python tests OK), then exit 50: Qt 6.12 not installed at C:\Qt\6.12.0\mingw_64. C++ changes NOT compiled; not launched; no manual GUI check.

## 2026-12-23 run.bat switch parsing fixed [V code / U task]
- `run.bat` read only `%~1`, so `/nolaunch /nocommit` still auto-committed. Now a `for %%A in (%*)` loop sets NOLAUNCH, DOCOMMIT and DOPUSH from every argument; `/push` still goes straight to `:gitpush`. Unknown switches are ignored, as before.
- Verified only by a dry copy of the parsing block (temp folder, echo of decided flags): `/nolaunch /nocommit` gives LAUNCH=skipped, COMMIT=no. The real `run.bat` was NOT run (it builds, auto-commits and can launch). Not committed.
- Old 2026-11 notes saying `/nolaunch /nocommit` still commits are superseded by this entry.

## 2026-12-23 Qt path moved; C++ verified (supersedes the exit-50 entry above) [V]
- Qt moved to `D:\Library\Qt6`: kit `6.12.1\mingw_64`, tools `Tools` (compiler `mingw1510_64`, GCC 15.1). `run.bat` defaults, CLAUDE.md and WORKFLOW/KNOWN_ISSUES ctest PATH notes updated. The old `out/build` CMake cache (old compiler and Qt path) was deleted and reconfigured.
- Automated: CMake configure OK; `cmake --build out/build` exit 0 (includes the .resora open-from-argv change); `ctest` 21/21 passed (58 s).
- Not run: `run.bat` itself (it would auto-commit and launch; `/nolaunch` cannot be combined with `/nocommit`). Not manually/visually verified: app launch, the new icon in Explorer, the `.resora` double-click path.
- Not done: registry script not executed (needs user approval; changes HKCU).
## 2026-12-23 Phase 7 disk-full classification [V]
- Windows disk-full OS errors (112 ERROR_DISK_FULL, 39 ERROR_HANDLE_DISK_FULL) on Writer write/flush now map to `Error::OutOfSpace`, so Bundled/Linked return `InsufficientStorage` instead of `WriteFailed`. Other OS codes stay `WriteFailed`. New `resora/storageerror.{h,cpp}` (`isDiskFullError`, `failureCodeFromLastError`); test seam `ExportSeams::writeFaultCode` / `detail::WriterLimit::setFault`. Format unchanged.
- Automated: `tst_exportlowdisk` 30/30 (5 new cases); full ctest 21/21 (direct cmake/ninja, Qt on PATH). No real full disk was created; no run.bat; no manual verification. Caveat: native code read via GetLastError after Qt's failed call is best effort, unverified on a real disk.
- Phase 7 still IN PROGRESS; not marked complete. Nothing committed or pushed by this session.

## 2026-12-23 Phase 7 open-item decisions [V]
- File association: decided "not in code"; any future association is a per-user HKCU opt-in needing user approval (not done). Pending cache folders: no UI (decision reaffirmed). No product code changed. Build: direct cmake/ninja configure+build exit 0; ctest 21/21 passed. `run.bat` and `register_file_types.ps1` not run (script not present in this worktree). `docs/RESORA_FORMAT.md` no longer exists (folder removed in `476ba09`), so the decisions went to `implement.md` and DECISIONS.md. Phase 7 IN PROGRESS, awaiting user review; nothing committed.

## 2026-12-23 Single-instance forwarding [V]
- Implemented, uncommitted: a second launch with a `.resora` argument forwards the path to the running instance (`scripts/gui/{include,src}/singleinstance/`: `openrequest` codec, `instanceserver` QLocalServer + Windows named mutex for ownership, `instanceclient` bounded forward). `main.cpp` forwards first; if no instance answers, startup is unchanged. Qt Network module added to CMake.
- Automated: `tst_singleinstance` (6 cases: codec round-trip/rejects, mutex ownership, real pipe forward, missing file ignored); direct cmake/ninja build OK; ctest 22/22 passed. No run.bat.
- NOT verified: real double-click / file association, a full `main()` second-launch end to end, foreground activation behaviour of the raised window on Windows, visual check. Item not marked complete (user decides).


## 2026-12-23 docs refresh [V]
- `.claude/CLAUDE.md` Docs section and the other `docs/...` links now point to existing files (`.claude/memory/*`, `scripts/engine/protocol.py`, `scripts/engine/cli.py`); the removed `docs/` folder is referenced only as history (`git show 476ba09^:docs/<file>`).
- `README.md` run command corrected to `python main.py` (the file is `main.py`, not `image_analyzer.py`). README still describes the legacy Tkinter prototype.
- Documentation only: no code, no tests run, no commit made.

## 2026-12-23 independent launch and visual check (verification only, no code changed) [V automated / partial manual]
- Automated [V]: `run.bat /nocommit` ran all 9 stages: engine selfcheck + 128 Python tests OK, CMake OK, Qt build OK, ctest 21/21 passed (40 s), app launched (run.log ends "Launched"; no FAILED/ERROR lines). Nothing committed.
- Manual [V, seen on screen]: Analyzer Source step; Analytics empty state ("Collection analytics", Import, "No analytics yet"); Compare empty state ("Image comparison", A/B "No image selected", Replace/Collection buttons); Duplicates header and Sources/Options panels; Settings dialog opened (Saved Locations heading). Dark theme and wordmark render consistently across tabs.
- Limitation [V]: a grey, empty rectangle (roughly 1035x513 px, centred) appeared over the window after the second launch and covered the middle of every page, so results panes and dialog contents were not readable. Its owner was not identified. Maximizing the window did not remove it.
- Icon [V static]: exe description "RESORA - Image Resolution Analyzer", version 0.1.0; shell icon extraction returns a 40x40 icon. Not visually checked in Explorer or taskbar (the taskbar was visible but the RESORA icon was not zoomed).
- Single-instance [V, on pre-rebase commit 8349ac1 only]: no single-instance code there. A second launch started a second process which exited within about 4 s; no activation of the first window was observed.
- Not seen: .resora Phase 6 dialogs, Comparison Insights panels, Analytics dashboard charts, Duplicates results, Compare with images loaded. Layout rating per capability: not rated (not reached).
- Milestones awaiting review: Not Tested in this pass.

## 2026-12-24 Phase 7 decisions [U]
- User decided all three open items: (1) Linked rename-window gap recorded in KNOWN_ISSUES.md; (2) in-memory pending cache list loss accepted (startup sweep is the fallback), see DECISIONS.md; (3) per-user HKCU file association approved as design, branch `Claude/nice-robinson-dcb759` still unpushed and unmerged, no registry write.
- Still open, needs real hardware or a manual run: full disk on a real user volume, SMB/removable drive tests, power cut, antivirus locks. Nothing run in this task; no code changed; nothing committed.
## 2026-12-23 Phase 7 file association implemented (uncommitted) [V]
- Per-user `.resora` association (approved design, HKCU only): `fileassoc/{assocregistry,fileassociation}` + `widgets/panels/fileassociationpanel`, opt-in buttons in Settings with a confirm dialog; `resora.rc` embeds `resora-file.ico` as RC id 2 (DefaultIcon ",-2"). Nothing registers automatically; no HKLM path exists in the seam.
- Automated: `tst_fileassociation` 14/14 (fake registry, never the real registry); full ctest 23/23 (direct cmake/ninja, Qt on PATH); engine `unittest` 128 OK. A Settings regression found by ctest (auto-default button) was fixed.
- NOT done: the real registry was not written; no real double-click / Explorer icon check; no run.bat; no manual verification. `scripts/Assets/app/register_file_types.ps1` still exists (duplicate HKCU writer, unexecuted) and should be retired or kept as a documented alternative: awaiting user decision.
- Phase 7 still IN PROGRESS. Open for the user: pending-cache lost on Session destruction (accepted gap, now superseded by CacheCleanupManager per implement.md) and source-growth limit. Hardware tests (real full disk, SMB/USB, power loss, antivirus lock) NOT performed.
- 2026-12-23 (later): user chose to remove `scripts/Assets/app/register_file_types.ps1`; deleted. The in-app opt-in in Settings is the only registration path. The earlier "awaiting user decision" line above is superseded.

## 2026-12-24 status update (later) [V/U]
- Single-instance: a plain second launch now hands off to the running window (`6c2cf00`); the receiver closes the sender before reacting and brings its window forward (`1549243`). Real app: one process after handoff; a `.resora` handoff opens the dialog in the first window; foreground confirmed by PowerShell. Automated: `tst_singleinstance` passes; full CTest 23/23. Not verified: Explorer double-click launch.
- Grey rectangle: a backup session could not reproduce it after `1549243`; cause unknown. Commit `af14445` records that. Open.
- Comparison Insights: six of nine manual cases pass in the real app (`935f217`; record in `.claude/memory/manual-tests/comparison-insights-verification.md`). Cases 7-9 not run. User sign-off outstanding.
- File association: stale `HKCU\...\Explorer\FileExts\.resora` (OpenWithList and OpenWithProgids, including a `Cursor.exe` entry) removed after user approval. Backup: session scratchpad `fileassoc_resora_backup.reg`. No HKLM change. Windows Shell open test NOT re-run; "Access denied" cause still undiagnosed. Manual-test doc on branch `fileassoc-manual-verification` (`2edc1d8`, local only, not merged).
- Not started: Phase 6 visual verification, milestones 1-8 individual verification, final integration and audit. Phase 7 hardware items are BLOCKED.

## 2026-12-24 Phase 7 integration audit (read-only on source; automated only) [V]
Branch `lias-stage5-6-and-phase7` (HEAD 0fef597), working tree clean at audit start. No commit, no push, no source edits.
- Ancestry: `954c4fb` (Phase 7 low-disk reliability) IS an ancestor of HEAD (`git merge-base --is-ancestor` exit 0). `de8bedb` (low-disk audit follow-up) IS an ancestor of HEAD (exit 0).
- Automated, direct cmake/ninja build (`out/build`, Qt 6.12.1 MinGW + Tools on PATH; `run.bat` not used): build "no work to do" (exit 0). ctest 23/23 passed, 0 failed (incl. tst_singleinstance, tst_fileassociation, tst_insights, tst_resorareliability, tst_exportlowdisk). Engine `python -m unittest discover -s scripts/tests` (out\.venv): 128 tests, OK.
- MILESTONES.md "Uncommitted" rows (lines 22-30) checked against git log:
  - Duplicates structure (2026-11-07): STALE. Commits `c1ef529`, `ef41b4d` (2026-11-07) are in history.
  - Duplicates grouped hierarchy (2026-11-08): STALE in part. `ef41b4d` subject says "grouped results"; no separate commit found, so exact attribution is [?].
  - `.resora` Phase 1 format (2026-11-08): STALE. Format headers/readers/writers are tracked in HEAD; the exact Phase 1 commit was not identified [?].
  - Phase 2 bundled export and Phase 3 linked export: STALE. Commits `a56b245`, `c6982a9`, `04b78ee` (2026-11-08/09).
  - Phase 4 import engine: STALE. Commit `85c2626` (2026-11-08).
  - Phase 5 dashboard integration: [?] no commit subject found; code is tracked, attribution not established.
  - Phase 6 export/import UI: STALE. Commits `a467857`, `c2b4898` (2026-11-10).
  - Phase 7 row: STALE on "Uncommitted". Implementation `954c4fb` and follow-up `de8bedb` are ancestors of HEAD. Phase 7 stays IN PROGRESS.
- Manual verification: NONE in this audit. Hardware tests (real full disk, SMB/USB, power loss, antivirus lock) remain BLOCKED and out of scope.
- MILESTONES.md row text was not changed by this audit; the evidence above is the record.

## 2026-12-24 Phase 6 relink fixture run [V manual + automated]
- Fixture: `scratchpad\relink-fixture` (red/green/blue 64x64 PNGs, generated test files); Linked file `scratchpad\relink-test.resora`. Scan 3/3, Linked export, and the relink panel (missing `blue.png` listed; CHECK AND OPEN disabled; CLOSE works) were exercised. Findings are in KNOWN_ISSUES.md (2026-12-24 Phase 6 entry): Linked count 2 vs 3 analyzed (undecided), table clipped, subfolder label contradiction, first-run segfault cause unknown.
- Automated: rerun `run.bat /nocommit` ctest 23/23; the first run was 22/23 (`tst_singleinstance` segfault, exit 53). Engine unittest not run in this session.
- Phase 6 remains NOT visually verified: Replacement and Remove from Dashboard were not used; the export dialog was only seen via the Linked export path.
- Nothing in the repo was edited, committed or pushed by this entry.

## 2026-12-24 export scope wording [V]
- Export dialog now states that only the dashboard's images are exported (scope line, Bundled card, success status). Code `d1db776`, memory `63d1bc1`, both local commits, not pushed. Scan summary unchanged (no export text there).
- Automated: `run.bat /nolaunch /nocommit` build OK, engine 128 OK, ctest 23/23. Not inspected in the running app; the wording is not yet seen on screen.
- Progress review updated: `tmp/project-progress-review.html`.

## 2026-12-24 full-disk test on 16 MiB VHD (partial) [V user-reported, not reproduced by Claude]
- Run by the user on a 16 MiB test VHD (R: only, 2026-12-23/24). Bundled and Linked return `InsufficientStorage` on a full volume. The native 112 is inferred for the export and was observed on a raw fill.
- One Linked success (a re-export over an existing target) is unexplained and not reproduced.
- Still open: a full disk on a real user volume is not tested. Phase 7 stays IN PROGRESS. Claude did not run these tests in this session; no code changed.

## 2026-12-24 real full-volume run (elevated script, new 16 MiB VHD) [V]
- Created and mounted a fresh 16 MiB NTFS VHD via diskpart (Hyper-V not installed), filled it with a raw write: Windows returned 'There is not enough space on the disk' (real ENOSPC, free 0 bytes).
- tst_exportlowdisk run with TEMP/TMP on that full volume: 2 passed, 28 failed. All 28 failed at setup (QTemporaryDir could not create its folder), so they say nothing about export behaviour. Not a valid export result.
- Cleanup verified: VHD detached and deleted, Z: gone. Nothing committed.
- Open: a real export on a full volume still needs a test that starts with some space and runs out mid-export; the current harness needs free space for its own temp folder.

## 2026-12-24 real-volume export test (no seams) [V]
- New `tst_exportrealvolume` (scripts/gui/tests/resora/): calls exportBundled/exportLinked with no seams; skips unless RESORA_REALVOL_DIR is set and the volume has under 16 MiB free. Sources stay on the system drive; only the target is on the constrained volume.
- Run on a fresh 16 MiB VHD left at 2 MiB free (elevated scratchpad script): PASS bundledRefusedOnRealShortVolume, PASS linkedRefusedOnRealShortVolume. Real preflight returned InsufficientStorage, previous destination kept, no temp left. Cleanup verified.
- Not covered: mid-write ENOSPC on a real volume (preflight refuses first); success on a real volume; the earlier 'Linked success on re-export' remains unexplained. Full ctest not re-run; nothing committed.
## 2026-12-25 Linked export rename window (committed `9ca96cd`, `8326ccd`; merged to main as PR #12 `90a0193`) [V automated, reported by session]
- Gap test added (`tst_linkedexport`, 13 cases) and fixed by post-rename source re-check (detect after publish, see KNOWN_ISSUES and DECISIONS 2026-12-25). Full ctest 22/22 passed (direct Ninja build with Qt bins on PATH, no run.bat). Manual/visual: none.
- Changed files (uncommitted): `scripts/gui/src/resora/linkedexport.cpp`, `scripts/gui/tests/resora/tst_linkedexport.cpp`, memory files above. No commit, no push.

## 2026-12-27 Phase 7 closed-item audit (TASK-018) [V]
- Every Phase 7 scope item checked against existing tests; no product code changed. Closed (automated): version policy, corruption matrix, 20000-resource fixture, injected low-disk and disk-full classification, cancel at each stage, long/Unicode paths, cache sweep and cleanup ownership, linked path security (local logic). Open, needs hardware or OS fault injection: real full disk, network share, removable drive, power loss, antivirus lock; bounded-memory measurement not done.
- Automated: build exit 0; ctest 21/22 on the full run. `tst_resoraui` failed once with no output (66 s), then passed alone (18/18) and under `ctest -R` twice; cause unknown. Details: implement.md "Closed-item audit (2026-12-27, TASK-018)". Phase 7 stays IN PROGRESS. Nothing committed beyond the memory note.
- Changed files (now committed): `scripts/gui/src/resora/linkedexport.cpp`, `scripts/gui/tests/resora/tst_linkedexport.cpp`, memory files above. Commits `9ca96cd`, `8326ccd` (pushed to origin with the branch); merged to main as PR #12 `90a0193`. The re-run ctest was not done by the reviewer.

## 2026-12-25 Real-volume tests run (elevated VHD, 256 MiB fixed NTFS) [V automated, run by Claude]
- Harness: elevated PowerShell (scratchpad `realvol-run.ps1`, approved via UAC by the user). Created and removed the VHD in one run.
- Test change (uncommitted): `tst_exportrealvolume` gained `RESORA_REALVOL_MODE` (short | roomy | midwrite) and three cases. Short mode (the earlier refusal tests) still uses the real preflight on a 1 MiB volume.
- Roomy (200 MiB free): `bundledSucceedsOnRealVolume` and `linkedSucceedsOnRealVolume` PASS; each leaves only the target file, no temp.
- Mid-write (64 MiB free, 24 MiB source): `bundledMidWriteOutOfSpace` PASS. The export passed preflight, reached the Writing stage, the test filled the rest of the real volume (64 MiB), the next write returned `InsufficientStorage` at 320 permille, the previous destination (7 bytes) was kept and no temp was left.
- Short regression (1 MiB free): both refusal tests PASS.
- A first attempt used an external filler that raced the export; the export finished first (test design error, not a product result). Replaced by the in-test fill at the first partial write step.
- Still open: the real user volume (needs the user's own disk and consent), the unexplained Linked success on re-export (not reproduced here), and a successful export on a volume that is nearly full but not roomy.

## 2026-12-25 Re-export over existing target sweep (elevated VHD) [V automated, run by Claude]
- New `reExportSpaceSweep` (RESORA_REALVOL_MODE=sweep): both targets written first, then Linked and Bundled re-exported over them at free-space levels 0 to 24 MiB (ballast). Result: Linked refused (InsufficientStorage) at 0.5, 1, 4, 8, 12, 15 and 16 MiB free, succeeded at 17 MiB and above; Bundled refused up to 17 MiB, succeeded at 24 MiB. No success below the 16 MiB reserve in any run.
- So the earlier unexplained Linked re-export success did NOT reproduce. The preflight does not count the old target's bytes (`linkedexport.cpp` free-space check uses only container + reserve). The original success is still unexplained; possible causes were free space changing between runs, not verified.
- Harness: elevated run approved by the user via UAC; VHD created and removed in the same run. Test changes uncommitted.

## 2026-12-27 Verification run + `requireMode()` fix [V]
- **Code fix (`lias-stage5-6-and-phase7`, uncommitted):** Fixed `requireMode()` in `scripts/gui/tests/resora/tst_exportrealvolume.cpp` from `void` (where `QSKIP` only returned from the helper) to `bool`, moving `QSKIP` to each test slot; rebuilt `tst_exportrealvolume.exe`.
- **Elevated 128 MiB NTFS VHD (`Z:`, UAC-approved, VHD detached/deleted):**
  - `lias-stage5-6-and-phase7` (`tst_exportrealvolume.exe`): `roomy` 4 pass/4 skip, `sweep` 3 pass/5 skip, `midwrite` 3 pass/5 skip, `short` 4 pass/4 skip (all exit 0).
  - `Claude/realvolume-export-tests` (`02ab411`, built in temp worktree): `9 passed, 0 failed, 0 skipped` (exit 0).
- **Live GUI verification (`lias-stage5-6-and-phase7`, `ImageResolutionAnalyzer.exe` + `grab_screens.exe`):**
  - Verified live: `Ctrl+O` single/multi/folder import (`TASK-002` partial; OS Explorer drag-and-drop not automated), populated Analytics Dashboard & Detailed View (`TASK-006`), Image Comparison with Sync zoom/pan & Insights (`TASK-007`), Duplicate Finder `1180x800`/`960x640` & live grouped results (`TASK-010`), `.resora` Export/Open dialogs + live Bundled export (`TASK-017`; `TASK-015` `tst_resoraimport.exe` exit 0 & pre-filled Open dialog verified, final `OPEN` click not captured).
- **Second-launch handoff (`backup/second-launch-fix-847df79`, `baeb84a`, temp worktree):** `tst_mainwindow` & `tst_singleinstance` passed; live 2-process & 3-process `.resora` handoff verified (Instance 2 exited 0 in 233ms, Instance 3 exited 0 in 270ms while modal open; Instance 1 opened `OPEN DASHBOARD` pre-filled).
- **ProgCheck updated (`rev-20261227-192000`):** 23/29 completed (79.3%), 0 needs_verification, 6 remaining.
- **Follow-up live verification (`TASK-002` & `TASK-015`):**
  - `TASK-002` OLE `FileDrop` drag-and-drop onto `SourcePicker` verified live for both a folder (`SOURCE / FOLDER`) and 2 image files (`SOURCE / MULTIPLE IMAGES`).
  - `TASK-015` `.resora` live restore verified: clicked `OPEN` on `live_export.resora` in `OPEN DASHBOARD`, confirmed restored Analytics view (`6 TOTAL IMAGES`, `213.94 KB`) reading extracted files from `AppData\Local\RESORA\cache\...`.

## 2026-12-27 Progress update for TASK-018..023, TASK-029 [static]
- Re-checked against code and memory (no tests run). TASK-021 stale cache sweep is implemented (`cachesweep.cpp`, `sweepStaleCache` from `main()`); moved to Needs Verification. TASK-019 file association code exists; registry write still not verified. TASK-020 and TASK-029 remain known defects. TASK-023 has conflicting evidence (2026-12-24 pass vs 2026-12-27 flaky) and stays Remaining. TASK-018 Phase 7 still in progress.
- Progress: 23 completed, 1 needs verification, 5 remaining of 29. Files updated: `docs/progress/progress.json`, `docs/progress/progress.md`. `progress.html` and `progress-history.json` not regenerated.

## 2026-12-27 /autonoma run: remaining tasks [V]
- ctest (Qt bin/MinGW on PATH): tst_resorareliability, tst_resoraimport, tst_fileassociation, tst_singleinstance all passed.
- TASK-021 and TASK-029 completed on automated evidence. TASK-029: unregister fix already in a60d631; the expected-failure test from fc1ab4e is gone.
- TASK-023 still flaky: tst_singleinstance 1/30 runs failed on unresponsiveReceiverFallsBackWithinTimeout (wall-clock bound). Earlier segfault in senderIsAcknowledgedEvenWhileReceiverIsBusy: test fixed by joining the client thread before asserting (uncommitted).
- Remaining: TASK-018 (hardware tests), TASK-019 (real registry write needs user permission), TASK-020 (accepted known defect, needs user go-ahead), TASK-023 (flaky).

## 2026-12-27 Session fixes integrated [V]
- Cherry-picked 00d2257 (TASK-020 linked publish source-change refusal), 0c4e366 and 865145c (TASK-019 tests and unregister fix), d6e88e1 (TASK-023 use-after-free fix) onto lias-stage5-6-and-phase7 via verify/integration-2026-12-27, then fast-forwarded the lias branch. Full ctest 24/24; tst_singleinstance 40/40 passed.
- Not merged: 4f13a88 (restore single-instance, conflicts with existing code) and the TASK-023 branch's older base. TASK-019's real HKCU registration check still needs the user. TASK-018 Phase 7 hardware items remain; PR #13 is docs only.

## 2026-12-28 TASK-023 single-instance handshake fix (uncommitted) [V automated]
- Cause of the sender-side `Failed` [V]: a standalone Qt repro (scratchpad, no test harness) failed 4 of 1500 handshakes at `waitForBytesWritten` after the server had already read the request. The client treated a server-side disconnect as the success signal, so it raced the pipe close.
- Fix [V]: the server writes `kAcknowledgement` ("ok\n", `openrequest.h`) after reading the request and before disconnecting; the client returns `Forwarded` only after reading that line. Repro with the acknowledgement: 0 of 4000 failures.
- Regression test `serverWithoutAcknowledgementIsNotForwarded` was red before the fix (Forwarded) and is green after. Full ctest 24/24 passed. `tst_singleinstance` 40 runs and 80 runs: 1 segfault in 80 (not fixed).
- NOT fixed (as of early 2026-12-28): the intermittent segfault (earlier backtrace: a worker thread crashing at thread exit inside Qt locale teardown). A std::thread client was used in the test; a QThread change did not remove it. Root cause open. Nothing committed, no manual verification.

## 2026-12-28 TASK-023 single-instance segfault fix & TASK-019 audit (uncommitted) [V automated]
- Root cause of intermittent `0xC0000005` segfault [V]: reproduced under `gdb` debug heap (`HEAP: Free Heap block ... modified ... after it was freed` inside `QWindowsPipeReader::consumePendingAndEmit`). `InstanceServer::onReadyRead` (`instanceserver.cpp`) called `socket->disconnectFromServer()` (scheduling `socket->deleteLater()`) and then synchronously emitted `activateRequested()` / `openRequested(path)` while `QWindowsPipeReader::consumePendingAndEmit` was still on the stack. When a slot ran a nested event loop (e.g. `QTest::qWait(3000)` in `senderIsAcknowledgedEvenWhileReceiverIsBusy`), `socket->deleteLater()` destroyed the socket/pipe reader mid-call, causing use-after-free on return.
- Fix [V]: `instanceserver.cpp` defers `activateRequested()` / `openRequested(path)` via `QTimer::singleShot(0, this, ...)` so `onReadyRead()` returns before any slot's nested event loop runs. `tst_singleinstance.cpp` replaces `std::thread` with `ScopedClientThread` (`QThread::create` + RAII `wait()`).
- Verified [V]: `gdb` debug-heap run 13/13 passed, 0 heap errors; 220/220 consecutive runs of `tst_singleinstance.exe` exited 0; full `ctest` 24/24 passed.
- TASK-019 real HKCU & ShellExecute verification + fix [V]: initial `ShellExecute` (`Start-Process <.resora>`) failed with `Access is denied` and `AssocQueryString(ASSOCSTR_EXECUTABLE)` returned `0x80070005` because `QCoreApplication::applicationFilePath()` passed forward slashes (`D:/...`) into `shell\open\command`. Fixed `fileassociation.cpp` with `QDir::toNativeSeparators(exePath)` and added `registerNormalizesForwardSlashes` (`tst_fileassociation` 18/18 passed). Rebuilt and verified end-to-end: Settings opt-in writes `HKCU\Software\Classes\.resora` and `RESORA.resoraFile.1` with native backslashes (`AssocQueryString` `0x00000000`), cold & warm `ShellExecute` on `.resora` launches `ImageResolutionAnalyzer.exe` (`OPEN DASHBOARD`, single-instance count=1), and Settings `Remove association` cleanly removes RESORA's HKCU keys (`reg query` exit 1).

## 2026-12-29 TASK-023 close-out and TASK-019 status [V]
- Committed `c6e9fd7` (`fix(singleinstance): defer socket deletion and activation out of socket callbacks`): `instanceserver.cpp` only. It has two hunks: the socket `deleteLater()` moved into `QTimer::singleShot(0)` (this session), and the activation/open emit deferred (the 2026-12-28 entry above). Nothing pushed.
- Page-heap copy `tst_singleinstance_pageheap.exe` (IFEO `GlobalFlag` 0x02000000, `PageHeapFlags` 3): before the fix 0/100 passed (100 access violations at `QLocalSocket::qt_metacall` via `QWindowsPipeReader::consumePendingAndEmit`, found with gdb); after the fix 100/100 passed. The IFEO entry was removed afterwards (elevated; verified REMOVED).
- Plain runs of the fixed build: 300 runs, 299 exit 0, 1 exit 1. Separate hunt: 41 runs to the next non-zero exit, which produced empty captured output (no assertion text). Cause not identified; no RESORA or test process was running. OPEN.
- Conflict: the 2026-12-28 TASK-019 entry above says the HKCU association was verified end to end and then removed. At 2026-12-29 `HKCU\Software\Classes\.resora` and `RESORA.resoraFile.1` are absent. The `fileassociation.cpp` / `tst_fileassociation.cpp` separator fix is still uncommitted. TASK-019 still needs the user's own Settings opt-in and double-click check on their machine.
- TASK-018 (Phase 7 hardware: real full disk on a user volume, SMB/USB, power loss, antivirus lock): not run; needs hardware.

## 2026-12-29 flaky tst_singleinstance re-check [V automated]
- 80 plain runs of out/build/tests/tst_singleinstance.exe (Qt on PATH): 0 failures. The earlier 1-in-300 exit-1 (empty output) did not reproduce. No code changed; cause still open; a 300+ run stress pass is needed to catch it again.
- 2026-12-29 stress pass: 300 further plain runs of tst_singleinstance.exe, 300 exit 0, 0 failures. Combined with the 80-run check: 380 clean runs, no reproduction of the earlier 1-in-300 failure. Cause still open; no code changed.

## 2026-12-29 TASK-019 association check (partial) [V]
- Settings > Associate .resora files clicked in the running app (confirm dialog accepted). HKCU\Software\Classes\.resora -> RESORA.resoraFile.1; shell command = "<repo>\out\build\ImageResolutionAnalyzer.exe" "%1" (native backslashes).
- Opening C:\Users\lenovo\OneDrive\Desktop\Dashboard.resora via the shell (Start-Process) showed no RESORA Open dialog and started no second process; the single RESORA process (PID 6648) was unchanged. Not a true File Explorer double-click. Open cause not identified.
- Stale commit 720e794 (made by run.bat /nocommit despite the flag) undone with reset --mixed; not pushed.
- CORRECTION 2026-12-29: the HKCU keys seen earlier were in the session sandbox private registry view; the real user HKCU has no .resora key (checked via the user terminal). TASK-019 stays open. The sandboxed RESORA process (PID 6648) was stopped. Launching the app from the user terminal was blocked by the auto-mode classifier; the user must run the Settings opt-in themselves or allow the launch.
- 2026-12-29 TASK-019 registration [V user terminal + U report]: the user registered .resora in the running app. Real HKCU\Software\Classes\.resora now -> RESORA.resoraFile.1 (checked from the user terminal). User reports that a .resora file opens. Build folder got Qt DLLs via windeployqt (out\build, git-ignored).

## 2026-12-29 TASK-018 Phase 7: lock, interrupted-export and job-race work [V automated] (uncommitted)
- Run with /autonoma and two sub-agents. New `tests/resora/tst_resorainterrupt.cpp` (real Windows handle locks, child-process kill during export/open, cache sweep after kill): 51 passed, 20 further runs clean after the fixes.
- Fixed: (1) the pre-swap flush open had no retry, so a brief scanner-like lock failed the export (`destinationfinalizer.cpp`); (2) a temp file that could not be removed was left without being named (both exporters); (3) `JobBase::launch` race where an old worker could clear the new job's `workerBusy_` (`resorajobs.cpp`, found by code reading, no test reproduces it).
- Full ctest 25/25 (direct cmake/ninja). `run.bat` not run; no manual/GUI check.
- `tst_resoraui` failure from PR #13: not reproduced in 600 runs (120 serial, 240 x4, 240 x12); cause unknown.
- Phase 7 still IN PROGRESS: real power loss, real antivirus, SMB/USB and a full user volume need hardware/user.

## 2026-12-29 Qt moved again; MSVC trial build [V automated]
- `D:\Library\Qt6` was deleted (Qt 6.12.1 MinGW, MinGW 15.1, CMake, Ninja). Only replacement found: `E:\sdktest\Qt6\6.12.0\msvc2022_64` (E: is removable); see `.claude/rules/qt-path.md`. `run.bat`, CLAUDE.md and WORKFLOW.md still point to the old D: MinGW paths, so `run.bat` cannot build.
- Trial: MSVC (vcvars64 from Visual Studio 2026) + VS's CMake/Ninja, separate `out/build-msvc`, no project files changed: build OK, ctest 25/25. App not launched; `run.bat` not used.
- Open, user decision: switch the project to MSVC, or reinstall a MinGW kit.

## 2026-12-29 Project switched to MSVC [U decision / V automated]
- User chose MSVC (supersedes the "open, user decision" line above). `run.bat` now defaults to `E:\sdktest\Qt6\6.12.0\msvc2022_64`, finds Visual Studio with `vswhere` (`VS_DIR` override) and calls `vcvars64.bat`; `QT_TOOLS` is gone. CLAUDE.md, WORKFLOW.md, KNOWN_ISSUES.md updated.
- Verified: old `out/build` removed, `run.bat /nolaunch /nocommit` exit 0, engine 128 OK, ctest 25/25 (Debug, MSVC 19.52). `windeployqt` run once by hand so the exe starts without Qt on PATH (not part of run.bat). App not launched; double-click association not rechecked. Uncommitted.

## 2026-12-29 TASK-019 "Remove association" verified [V]
- Run by Gemini `agy` (user-approved) via UI Automation on the real HKCU: Settings > Remove association > Remove; no error box; status text changed to not associated. Claude re-queried afterwards: `.resora` and `RESORA.resoraFile.1` absent. agy's before/after export of `HKCU\Software\Classes` differed only in those keys plus an Explorer BagMRU `MRUListEx` reorder (Claude did not re-diff). Closes TASK-019's remaining item. Association is currently NOT registered. Exports in `out/tmp/agy/` (git-ignored).
- The earlier "Could not remove the RESORA file type" appeared only inside agy's sandbox.

## 2026-12-29 TASK-018 loopback SMB testing and fixes [V automated] (uncommitted)
- Sub-agent harness over `\\localhost\C$`: 101 checks, 95 passed, 6 real failures before the fixes (not re-run after them). Bundled export/open/overwrite/cancel/kill/lock worked.
- Fixed: (1) linked export of UNC sources succeeded but could not be opened; now refused at export unless the document-relative path covers it; (2) destination reached by another spelling (UNC alias) could overwrite a source image; now refused by content; (3) free-space pre-check was skipped on UNC; (4) locked destination over SMB lost the "previous file was kept" text (no test).
- Verified: separate MSVC Debug build (scratchpad); ctest 24/25, the one failure (`tst_properties`) was missing IMGAN_PYTHON/IMGAN_BACKEND_DIR and passed 8/8 with them. `tst_linkedexport` 16/16 with 2 new cases. `run.bat` not run; no GUI check.
- Still untested: real network drop or NAS, SMB credentials, USB removal, power loss, real antivirus, full volume, mapped drives. Killed exports leave `*.tmp` beside the destination; nothing sweeps them. One unexplained 300 s stall of `tst_linkedexport::largeCollection` with TEMP on UNC (passed on rerun). TASK-018 stays Partial.

## 2026-12-29 TASK-023 exit-1 cause found and fixed [V automated] (uncommitted)
- Cause [V, sub-agent]: test race in `tst_singleinstance::missingFileIsForwardedButIgnored` (fixed 500 ms `qWait`, then `client.wait()` blocked the server thread); a slow client timed out. Reproduced on MSVC under load and forced with an 800 ms delay. Not a product defect. Link to the old MinGW exit-1 is inference.
- Fix: the test waits for the client thread while the event loop runs. ctest 24/25 (only `tst_properties`, missing backend env in the scratch build); 100/100 repeat runs of `tst_singleinstance` exit 0.
- Tip: run a test exe directly with `-o <file>,txt` (or `QT_FORCE_STDERR_LOGGING=1`), else failures print nothing. Other fixed timeouts in this test can still fail under extreme load.

- 2026-12-29: the TASK-018 fixes and the TASK-023 test fix marked "(uncommitted)" above are committed on this branch; not pushed.

## 2026-12-30 TASK-018: localhost share drops, Defender soak, message fixes [V automated] (uncommitted)
- Run with /autonoma and two test sub-agents; harnesses and logs in `out/tmp/agents/2026-12-29/` (git-ignored, >1.5 GB, safe to delete).
- Loopback SMB after `3c163b5`: 227/227 checks, incl. forced mapped-drive disconnect mid-export/mid-open (107). Not a real network/NAS drop (no timeouts or reconnects). Earlier 300 s stall not reproduced. `tst_linkedexport::largeCollection` cannot run with TEMP on UNC (UNC sources are now refused by design).
- Defender soak (Defender only): 4000 exports + 2000 opens, 0 failures, mismatches or leftovers.
- Fixed [U approved]: unreachable temp/source/resource no longer reported as missing/changed/truncated; leftover temp files (incl. the writer's `.tmp.XXXXXX`) named in failure messages; old-version backup removal retried and reported as a warning on success (shown in the export dialog). Nothing new is deleted.
- Verified after the fixes: build OK, ctest 25/25 (MSVC Debug, `out/build`); disconnect harness rebuilt and re-run 107/107. The read-error message has no unit test (seen in the disconnect harness). Dialog warning line not visually verified. `run.bat` not run.
- Open: kill-during-overwrite gap (KNOWN_ISSUES); real power loss, third-party antivirus, real NAS/network drop, USB removal, full volume. TASK-018 stays Partial.

## 2026-12-30 TASK-018: leftover temp report, virtual-disk removal tests [V] (uncommitted)
- /autonoma with two sub-agents; user chose to keep the hardware tests open [U]. Checklist: `manual-tests/phase7-hardware-checklist.md` (not run).
- The next export to the same destination now names leftover `.tmp` files (never deletes them). Two message fixes: double period after a write error; unreachable-folder note says the temp name may have extra letters.
- Sub-agent run on 256 MiB VHDs (NTFS and exFAT, `tst_exportrealvolume`, new `detach` mode): old modes pass; force-detach during export/open: 14/14 per file system, previous export unchanged, no false success/crash/hang; temp files up to about 50 MB stay on the media. Not a real USB pull or power cut. Not re-run after the two message fixes.
- Verified on the merged code: MSVC Debug build in `out/build-qt6121`, ctest 25/25 (real-volume cases skip without a VHD), engine 128 OK. `run.bat` not run; no GUI check.
- **Qt moved:** `E:\sdktest\Qt6` no longer exists; `E:\Tools\Frameworks\Qt\6.12.1\msvc2022_64` works. `run.bat`, CLAUDE.md and `.claude/rules/qt-path.md` still point to the missing kit (user decision open).

## 2026-12-30 Qt path updated [U]
- `run.bat`, CLAUDE.md, WORKFLOW.md, KNOWN_ISSUES.md and `rules/qt-path.md` now point to `E:\Tools\Frameworks\Qt\6.12.1\msvc2022_64` (supersedes the "user decision open" line above).

## 2026-12-30 TASK-018 closed, hardware cases waived [U]
- The user chose not to run the real-hardware cases (cannot provide the hardware as a solo developer); they are out of scope and remain UNTESTED. Checklist kept in .claude/memory/manual-tests/phase7-hardware-checklist.md. TASK-018 / Phase 7 marked COMPLETED on the automated and simulation tests; not manually verified. The app needs none of that hardware. Supersedes earlier 'Phase 7 IN PROGRESS' and 'TASK-018 stays Partial' lines.

## 2026-12-30 /hacker-bug-fix pass [V]
- Skill copied from PrismView to `.claude/skills/hacker-bug-fix/` (untracked). Report only, no product code changed. Findings: KNOWN_ISSUES.md (2026-12-30 engine bug hunt).
- Baseline: engine 128 OK, ctest 25/25 (existing `out/build`, not rebuilt). No GUI launch. C++ not deeply reviewed.
- Later 2026-12-30 [U]: fix all four, with regression tests, no commit/push. Done: engine 133 OK (the 5 new tests fail on the old code), ctest 25/25 (existing `out/build`). No GUI launch, no manual check.

## 2026-12-30 /hacker-bug-fix loop, pass 2 [V] (uncommitted)
- Fixed: duplicate results over 4 MiB failed as `protocol_error` (limit now 128 MiB, parser no longer rescans); low-threshold grouping was silent and slow (direct comparison + progress); infinite DPI made invalid JSON; thumbnail/preview workers tested `QPointer` off the GUI thread (code reading, not reproduced).
- Verified: engine 135 OK, MSVC build of `out/build`, ctest 25/25. App not launched; no manual check; `run.bat` not used.
- Not yet reviewed: `mainwindow.cpp`, `.resora` reader/export code (only tests run), locations UI, dashboard serialize/restore.

## 2026-12-30 /hacker-bug-fix loop, pass 3 [V] (uncommitted)
- Reviewed `.resora` reader/parser/extractor, dashboard serialize/restore, `mainwindow.cpp`: no defect found in the first two.
- Fixed: Compare "From collection" and relink folder search followed junctions (new `backend/workflow/folderwalk.h`; test failed 4 vs 2 before); "Open in Analytics" showed the current import beside an older scan's numbers, and Compare ignored a changed subfolder toggle (both from code reading, no test).
- Verified: MSVC build, ctest 25/25. App not launched.
- Not yet reviewed: other widgets (source picker, properties, duplicates setup, saved locations, settings), export/finalizer internals.

## 2026-12-30 /hacker-bug-fix loop, pass 4 and stop [V] (uncommitted)
- Fixed: Compare kept "Cancelled." as an image's metadata when it was reselected while its job was cancelling (test added, failed before). Import, properties dialog, report selector and saved-locations code showed no other defect.
- Verified: MSVC build, ctest 25/25. App not launched in any of the loop's passes; no manual check.
- Loop stopped. Not reviewed in depth: settings dialog, export/finalizer internals (tests only).
- Open observation, not changed: single-file import accepts fewer extensions than folder scans (`importselection.cpp` vs Pillow's list).

## 2026-12-30 Visual duplicate verification [V] (committed: 95c026b engine, 437bd7e GUI; not pushed)
- Similar groups are now checked pixel by pixel (`duplicates/verify.py`): pixel_identical / visually_same / similar_only; rotated and mirrored copies are candidates; new engine command `difference`; GUI `DifferenceView` (Differences button on similar rows and in Compare).
- Verified (automated): engine 143 tests, MSVC build, ctest 25/25. Renders inspected: Duplicates similar list and the difference view (real backend run, synthetic images). App not launched; no manual check; not tried on real photos.
- Cropped/edited matching added after the user approved the download (opencv-python-headless 5.1.0.95, numpy 2.6.0 in `out/.venv`; both in `requirements.txt`). Verified: engine 147 tests, ctest 25/25, crop+edit difference render. Synthetic timing: 202 images 1600x1200 took ~49 s total.

## 2026-12-31 TASK-031 evaluation [V]
- Test set: copy of 32 wallpaper PNGs (AI-made, not camera photos) + 8 altered copies with known origin. Threshold 90.
- Engine CLI: all 8 altered copies grouped with the right origin; no false matches or misses on visual review (sub-agent); 31-34 s for 40 files.
- On screen (Claude, computer use, `run.bat /nocommit`): 2 exact + 8 similar groups; all 8 similar verdict labels read and matching the engine; Differences opened from Duplicates (Itachi pair, crop pair) and from Compare (crop pair); crop dialogs looked correct in both orders.
- Not opened on screen: Differences for the mirrored, rotated, resized, JPEG, brightness and painted-box pairs. Not tried: camera photos.
- Bug confirmed on screen (KNOWN_ISSUES 2026-12-31), not fixed. `docs/progress` not updated: TASK-031 still shows needs_verification there.
- `run.bat /nocommit /nolaunch`: build OK, ctest 25/25.

## 2026-12-31 verdict order bug fixed, TASK-031 completed [V, bcfaaca]
- User approved the fix. `features.align_both` aligns both directions; used by `difference` and the crop stage. Rule: whole picture on both sides in either direction = the pixel verdict stands; otherwise cropped/edited.
- 148 engine tests pass (new one in `test_cropped.py`, align stubbed). On screen: Itachi pair reads "Looks similar only" in the list, the Duplicates dialog and the Compare dialog. `docs/progress` marks TASK-031 completed. Supersedes the "not fixed" line above.
- Still open: pixel-check rows never consult alignment (a same-shape crop found by dHash could read "similar only" in the list and "cropped" in Differences; not observed); wording issues in KNOWN_ISSUES; camera photos untried.

## 2026-12-31 branch audit [V]
- PR #14 merged lias into main. User chose: merge only the two cleanly merging docs branches (confident-bose checklist, upbeat-curie Insights record); everything else unmerged is partial in `docs/progress` (TASK-024, 025, 026, 028, 032, 033). No branch deleted.

## 2026-12-31 branch tests ported (TASK-024, 025, 026) [V, 7e372f9]
- On `port-branch-tests` (PR #15 was merged first): new `tst_finalizerlocks`, two sharing-lock tests in `tst_exportlowdisk`, two relink button tests in `tst_resoraui`. `run.bat /nocommit /nolaunch`: ctest 26/26; new functions ran, none skipped.
- Not ported: the old `editBetweenFinalRehashAndRenameRecordsVerifiedHash` (expects success; `main` now reports a source problem and tests that). Tracker 30/33.

## 2026-12-31 TASK-028 closed as superseded [V, 7e610d5]
- The fix on `backup/second-launch-fix-847df79` is not needed: `InstanceServer` acknowledges before reacting. Its test (`forwardCompletesWhileHandlerBlocks`) was ported; 14/14, five ctest runs. No live two-window check repeated. Tracker 31/33.

## 2026-12-31 TASK-032 and 033 closed [U chose, V reviewed]
- Reviewed against `main` and deleted by user choice (tip commits, in case one is needed): `Claude/heuristic-bose-da274e` c9d25ac, `Claude/infallible-mendel-d21e7d` af14445, `Claude/optimistic-murdock-ad3b79` 78607d6, `Claude/priceless-einstein-c6de06` 3c7d319, `docs/sync-merged-state` 6bdf6e8, `Claude/inspiring-herschel-83c8e5` 8a8c6fa (also on origin), `Claude/kind-meninsky-1de22c` 30f99fe. The unrun real-volume runbook was not carried over. Tracker 33/33.

## 2027-01-01 three December UI findings fixed [V automated] (uncommitted)
- Details in KNOWN_ISSUES.md (2027-01-01). ctest 26/26, engine 149 OK. Not manually verified.

## 2027-01-01 on-screen check of the three UI fixes (partial) [V on screen, stopped early]
- `.\run.bat /nocommit` from a terminal: 149 engine tests, ctest 26/26, launched. Launching it from a background task left no running app.
- Subfolder toggle: after Refresh Analytics the toggle could be switched off and a red stale warning appeared (only its upper part was visible). Restored `.resora` toggle state not checked.
- Megapixels under 0.01 and the relink table: NOT checked on screen (stopped when other windows took the screen).
- New bug found, see KNOWN_ISSUES. Nothing committed or pushed.
- Computer use: background clicks do not reach RESORA's controls; a granted-app screenshot paints ungranted windows (here Task Manager, behind RESORA) as a grey rectangle. This is probably the 2026-12-23 "grey rectangle" [I].

## 2027-01-01 (later) three UI fixes checked on screen [V, supersedes the partial entry above]
- MP: Analytics "Megapixel span" shows lowest 0.00010 MP for a 10x10 image. TXT analytics summary not checked.
- Subfolder toggle: turning it off marks the result stale; opening a Linked `.resora` of a recursive folder switched it back on.
- Relink table (2 missing images): stacked buttons fully visible, one role per line. Buttons were not clicked.
- Test data: generated PNGs in the session scratchpad. Screen 1920x1080, maximized. Two new layout issues in KNOWN_ISSUES. Nothing committed or pushed.

## 2027-01-01 three problems from the on-screen check fixed [V automated] (uncommitted)
- Toggle: `aSource_` selectionChanged now enables `aRecursive_` for folder sources.
- Export/Open message text: new `widgets/controls/wraptext.{h,cpp}` (read-only QTextEdit, wraps anywhere, height follows text) replaces the QLabel status.
- Dialog off screen: `FramelessDialog::resizeEvent` moves a grown dialog back inside the screen (also covers the export dialog).
- One new test each (red before, green after). `run.bat /nolaunch /nocommit`: engine 149 OK, ctest 26/26. Export dialog rendered offscreen and inspected. NOT checked in the running app; not committed or pushed.

## 2027-01-01 PR #19 merged; the three newest fixes checked on screen [V]
- Supersedes "uncommitted / not checked" above: fixes committed (42e07ff, a9afeef, 27a721b), pushed, PR #19 merged.
- `.\run.bat /nocommit`, 1920x1080 maximized, generated test images: toggle enabled right after a folder import in Analytics; the Linked export success message wrapped in full with a long path; the Open dialog with 2 missing images stayed above the taskbar (Close and Check and open visible).
- Not checked on screen: "Open in Analytics" path for the toggle, long error messages in the Open dialog, other display scaling.

## 2027-01-01 bugsmith detection-only audit [V]
- Partial coverage; no source changed. `run.bat /nolaunch /nocommit`: 149 Python tests, ctest 26/26. Open: BS-1 notice_ invisible outside Analyzer source page; BS-2 60 s stall timeout during discovery (not reproduced); BS-3..6 low engine issues. Report: out/bugsmith/report.md (git-ignored). Nothing seen on screen.
- 2027-01-01 later: BS-1..BS-6 fixed on user request, uncommitted (aNotice_ on Analytics page; discovery heartbeat; flag/text/heartbeat in protocol.py). run.bat /nolaunch /nocommit: 155 Python tests, ctest 26/26. Not launched or seen on screen.

## 2027-01-01 bugsmith second pass, detection-only [V]
- Code reading only, nothing reproduced, no source changed. Open: BS-7 refresh overwrites an opened .resora; BS-8 second .resora ignored while Open dialog is up; BS-9 matchByName same-name collision; BS-10 folder search on GUI thread. Report: out/bugsmith/report-2.md (git-ignored). Coverage partial.
- 2027-01-01 later: BS-7..BS-10 fixed and committed on user request (not pushed) (late refresh discarded; second .resora fills/queues the Open dialog; same-name match by recorded folders; MatchJob runs folder search off the GUI thread with Stop). run.bat /nolaunch /nocommit: 155 Python tests, ctest 26/26; the BS-7 test was seen failing without its fix. Not launched or seen on screen.

## 2027-01-01 bugsmith third pass [V automated] (uncommitted)
- Fixed BS-11 (Duplicates "Use imported collection" stayed disabled if the collection changed during a scan; test seen failing without the fix) and BS-12 (Duplicates "Folder" button opened Documents for paths with spaces; both argument forms tried with explorer.exe, button itself not clicked). run.bat: 155 Python tests, ctest 26/26. Report: out/bugsmith/report-3.md.
- Trap: from Git Bash, `./run.bat /nolaunch /nocommit` has its switches rewritten into paths, so it commits and launches. Run it from PowerShell. It happened once here; undone with `reset --mixed HEAD~1`, app closed.

## 2027-01-01 bugsmith fourth pass [V automated] (committed, not pushed)
- Fixed BS-13: single/multi-file import rejected 44 extensions a folder scan analyses (e.g. qoi, sgi, apng, jpx, psd). GUI list in `importselection.cpp` now matches the engine; new `scripts/tests/test_import_extensions.py` (failed before the fix) guards drift. Supersedes the 2026-12-30 "open observation, not changed".
- run.bat /nolaunch /nocommit: 156 Python tests, ctest 26/26. App not launched; previews of the added formats not checked. Report: out/bugsmith/report-4.md.
- Exporters, writer, finalizer, remaining dialogs/panels, charts and insight widgets read: no other defect confirmed. Unconfirmed observations are in the report.

## 2027-01-01 bugsmith pass: EXIF-rotated preview size [V]
- Fixed (uncommitted): `previewloader.cpp` reported the stored size for EXIF 90/270 images, so the Compare pane drew them stretched. New `tst_comparison::previewLoaderReportsRotatedSize` failed before the fix, passes after; ctest 26/26, engine 156 OK (direct Ninja build). Not launched or seen on screen. Coverage partial.
- Test note: `QImageWriter::setTransformation` rotates JPEG pixels instead of writing the EXIF tag; splice the APP1 block in by hand.

## 2027-01-01 bugsmith fifth pass [V automated] (uncommitted)
- Fixed BS-14 (Low): in the Open dialog, if a relink retry failed for a non-link reason, pressing Open again sent no replacements, so correct files turned into "Wrong Image". `OpenResoraDialog::startOpen` now sends the panel's choices and removals. New `tst_resoraui::reopenAfterFailedRetryKeepsChosenReplacements` (suite failed before the fix).
- run.bat /nolaunch /nocommit: 156 Python tests, ctest 26/26. App not launched. Report: out/bugsmith/report-5.md. Coverage partial.

## 2027-01-02 four sub-agent pass on the known limits [V automated] (committed, not pushed)
- Compare "From collection" lists folders on a worker with Cancel (`CollectionListJob`).
- Visual duplicates: mirrored crops found; list and Differences share `duplicates/pairverdict.py`; three wording issues fixed; alignment scale outside 0.1x-10x rejected (a false match between unrelated pictures).
- Open dialog names interrupted-export files when the chosen `.resora` is missing. Overwrite window unchanged (recorded decision).
- Combined tree: `run.bat /nolaunch /nocommit` exit 0, 162 engine tests, ctest 26/26.
- On screen (tester, build of d77f81d, BEFORE these changes): only BS-8 passed; BS-3..6 checked by command line; the other UI items NOT checked (full-screen control approval timed out). None of today's changes seen on screen.
- Not pushed. Agent build folders `out/build-a1..a3` remain.

## 2027-01-02 linked source hold and single-instance timeout [V automated] (uncommitted)
- Linked export holds each source (share-read only) from the final rehash to return, so it cannot be edited or deleted during the rename. A source already open for writing cannot be held; the post-publish re-check still applies.
- Single-instance client per-step timeout 1500 -> 5000 ms. Not proven to fix the 1-in-200 `Failed` flake (it was not reproduced either way).
- Build + 162 engine tests + ctest 26/26 passed. `tst_singleinstance` then: 181 direct runs passed; under `ctest --repeat until-fail` one run hung >120 s after about 100 passes, no output, cause unknown.
- Running that test exe by hand needs `QT_PLUGIN_PATH`, else it blocks on a Qt error dialog.
- Unchanged by earlier decision: overwrite kill window, leftover temp files, "visually the same" thresholds.

## 2027-01-02 screen check (Claude, build with the uncommitted fixes; not user verification)
- Seen working: Analytics "Include subfolders" enabled after folder import; populated Analytics with "0.0041 MP"; Duplicates exact group and a mirrored-crop group on generated images.
- Found, not fixed: Analytics "Based on:" line wraps in a narrow column and cuts the folder path (1440-wide capture).
- Not checked on screen: export dialog, Open dialog, Compare, populated Dashboard interaction, real photos.
- The Windows folder chooser refuses computer-use typing; import via the app's folder path field instead.

## 2027-01-02 Analytics "Based on:" clipping fixed (uncommitted)
- The line has its own full-width row above the buttons and wraps at path separators (`analyticspanel.cpp`). run.bat /nolaunch /nocommit: 162 engine tests, ctest 26/26.
- Verified by offscreen `grab_screens` render at 960x640 (full path visible); not re-checked in the running app.
