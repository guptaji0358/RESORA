# Decisions (accepted / rejected / deferred)

Format: decision — reason — source. Dates are those of the evidence; original discussion dates are mostly [?].

## Accepted
- GUI (C++/Qt) + separate Python engine over QProcess/NDJSON — keeps image logic out of C++, enables later packaging swap. [V CLAUDE.md, ARCHITECTURE.md]
- Header-only metadata reads (no pixel decode) for analysis. [V]
- Per-image problems are data (`status != "ok"`), not job failures; absent metadata = null, never 0. [V ROADMAP]
- Protocol stays v1; new commands additive. [V]
- Roadmap order: Properties → Analytics → Comparison → Duplicates, one milestone per change, each waits for review. [V][U]
- Comparison has **no `compare` backend command** (deviation from roadmap sketch): reuse `properties`, compute deltas in Qt-Core. Previews decoded by Qt only, capped 4096 px, read-only. [V MILESTONE]
- Dashboard charts as custom QPainter widgets. [V MILESTONE]
- Duplicates: detect and compare only; SQLite fingerprint cache keyed by path/size/mtime. [V]
- Brand name RESORA; repo, packages and exe file name keep the old name (`ImageResolutionAnalyzer.exe`) on purpose. [V CLAUDE.md]
- `main.py` is a legacy prototype: do not extend/modify; `image_analyzer.py` must not return. [U][V]
- Milestone records only after real evidence; unverified work stays NOT FINISHED. [V] (Originally in `docs/MILESTONE.md`, which was removed in `476ba09`; the record now lives in `MILESTONES.md` and `implement.md`.)

## Rejected
- Splash screen; Qt Charts; Matplotlib; Windows/Fluent stock look; light theme. (reasons in DESIGN_MEMORY.md)
- MSYS2 `g++` for the GUI build (ABI mismatch with Qt MinGW). [V]

## Deferred
- Nuitka/compiled engine packaging — "separate task later". [V]
- Delete/move in Duplicate Finder — would require explicit confirmation design; not approved. [V]
- Trademark/domain clearance for RESORA — not claimed. [V GUI.md]

## Unknown [?]
Reasons behind some earlier choices (e.g. why phase rail structure) were presumably discussed in conversations not available here.

## 2026-11-07 Independent feature organization [U approved]
- [U] Option 2 chosen: Analyzer/Properties, Analytics, Compare, Duplicates are independent first-class tools, equal in navigation (ToolRail, Ctrl+1..4), each with its own workspace and source; no feature is a tab/step/promo of another. Cross-feature hand-offs allowed via `ToolRequest`/`MainWindow::route`.
- [U] "Approve" answered my open questions; I applied my recommendations: independent sources with a "Use Analyzer import" convenience; Properties inline as an Analyzer step. Supersedes the old 4-phase rail (Source/Scan/Readout/Analytics) and the Compare Back button.

## 2026-11-07 C++ directory reorganization [U approved]
- [U] `scripts/gui/` split into `include/` (headers), `src/` (matching .cpp), `main/` (entry point). Subfolders kept. User answered "approve" without choosing the open questions; I applied my recommendations: qualified includes (`"widgets/x.h"`), headers-less split parts (`duplicatefinder_results.cpp`, `comparisonworkspace_ui.cpp`) stay in `src/widgets/`, `grab_screens.cpp` stays in `scripts/tests/`.
- [V] AUTOMOC needs headers listed as target sources (`RESORA_HEADERS` glob in `scripts/gui/CMakeLists.txt`); without it Q_OBJECT classes fail to link.

## 2026-11-08 `.resora` container in C++/Qt Core [U]
- [U] Phase 1 of the `.resora` dashboard export (see root `implement.md`): the open C++ vs Python question is resolved in favour of C++ with Qt Core. Reasons: dashboard state, thumbnails and QSaveFile atomicity are GUI-side (no IPC); Qt Core covers streaming, atomic replace and SHA-256; byte hashing is not image analysis; separate Qt-Core-only library `resora_format` keeps it independent of dashboard UI.
- [V] Format choices (mine, within the brief): little-endian, SHA-256 everywhere, 64-byte header, 128-byte fixed directory entries, 96-byte trailer, flat ids `[a-z0-9][a-z0-9_-]{0,62}`, uncompressed in v1 (zlib code reserved). Spec was `docs/RESORA_FORMAT.md`, removed in `476ba09` (recover via git history).
- [V] Whole-file hash = SHA-256 over `[0, N-40)` (excludes its own field and end magic; non-circular, no zero-fill). The JSON schemas in `docs/schemas/resora/` were removed in `476ba09` too; recover via git history if needed.

## 2026-11-08 Bundled export design [V]
- Exporter lives in `resora_format`, UI-independent. Source identity (SHA-256+size+mtime) taken in a validation pass; write goes to a temp sibling, is re-verified with the Reader, then swapped in. Compression stays unimplemented (code 0). Writer got an additive progress/cancel callback (justified by the cancel requirement; no format change). Destination equal to a source image is rejected. 2026-11-08 [U review]: the two-rename swap was rejected as not crash-safe; finalization is now `destinationfinalizer.*` (`MoveFileExW` for new, `ReplaceFileW` with backup for existing, retry on sharing violations, `rename(2)` elsewhere); the previous destination is never deleted before success. Same day, after a second review: failure handling must not assume ReplaceFileW keeps original names (1177 moves the replaced file to the backup name); the finalizer observes file state, restores only via non-overwriting move, and on any uncertainty preserves every file (`NeedsAttention`, `keepTemp`) instead of deleting.

## 2026-11-08 Linked export final source rehash [U][V]
- User review: hashing sources once misses a same-size edit with restored mtime. Decision: `exportLinked` rehashes every source right before finalizing and compares size + SHA-256 with validation values; mismatch -> `Changed`, destination preserved; cancellable; progress stays monotonic, 1000 only after finalize. Bundled unchanged.

## 2026-11-08 Linked export path policy [V]
- Linked references: absolute path first, then `relative_path` against an explicit base (`folder` image root or `document` folder, only when chosen); never assume the .resora folder is the image folder; relative path only when inside the base (no `..`); identity (size + SHA-256) always decides; duplicate file names flagged, never used as ids. Header flags stay 0 (mode lives in the manifest). Details: git history of `docs/RESORA_FORMAT.md` (removed in `476ba09`).


## 2026-11-08 `.resora` Phase 4 decisions [V]
- Relink is the sole candidate for that image (no fallback), identity always required; every open revalidates all links. Bundled cache = `<cacheRoot>/doc-<uuid>` with `.resora-cache` marker; `closeDocument` deletes only marked folders. Opening blocked (no document returned) if any link fails. Stale-cache sweep deferred to Phase 7.

## 2026-11-08 `.resora` Phase 5 decisions [V]
- Adapter lives in `imgan_core` (Qt Core only); `resora_format` stays dashboard-free. Dashboard image associations = the 4 extreme images (the dashboard keeps no other image list). Charts derived from `DashboardModel`, stored, and must equal the rebuilt ones on open. Non-analytics result keys preserved verbatim in `config.result_context`. Unknown fields -> warnings, unsupported values -> failure. State replaced transactionally via `dashboard::Session`.
- [V] 2026-11-08 Phase 5 review: runtime image paths are a separate representation (`runtimePaths`, `AnalyticsPanel::showRestored`) from the persisted analytics JSON; unresolved images fail restore, no silent fallback to stale paths.

## 2026-11-09 Phase 6 decisions [V]
- Dialogs use test seams (overwrite confirmer); closing while a job runs cancels and closes only after the worker finishes; passed relinks are retained across retries; old session is released only after the new one is shown.

## 2026-11-10 Remove from Dashboard [U request, V implemented]
- Accepted: explicit per-open omission of linked images (not a global bypass); removal = dashboard association only, never deletes the image; removal persisted on re-export via optional `layout.omitted_roles`. Interim status "Replacement chosen" added beside the four requested statuses. No undo-removal action (not requested).

## 2026-11-10 Re-export uses runtime paths [V]
- Restored dashboards export from validated runtime paths (`State::runtimePaths`), never persisted analytics paths; missing runtime path = error. Equality of `State` stays logical. `layout.omitted_roles` stays optional, `schema_version` 1; older-reader compatibility unverified -> Phase 7.

## 2026-11-10 Phase 7 decisions [V, implemented; awaiting user approval]
- Compatibility: container major must be 1, any minor of 1 reads, header flags carried not interpreted (a "required" feature needs a major bump), `schema_version` must equal 1 exactly with specific newer/older/invalid errors, unknown layout/config keys warn. No migrations (no older format exists) - inventing one rejected. Supersedes "older-reader compatibility unverified" for omitted_roles: documented as intended rejection.
- Stale-cache sweep implemented (supersedes "deferred to Phase 7"): only `doc-<32 hex>` real dirs with a valid JSON marker, only generated-shape image files, dead owner pid and >=1 h old (7 days for legacy markers); never recursive, never follows links. Extraction extensions limited to a fixed image list, else `.img`.

## 2026-11-12 Layout schema version 2 for omitted_roles [V]
- Decision: layout `schema_version` is 2 only when `layout.omitted_roles` is present; version 1 files are unchanged. Reader accepts 1 and 2; `omitted_roles` in version 1 is refused. No migration (additive, no rewrite). Evidence: pre-change Phase 5/6 reader (a467857^) restores v1 and rejects v2 with "unsupported schema_version" (real probe). Charts/analytics/config stay at 1.

## 2026-11-12 Linked-path security + cache deletion policy [V][U-requested policy]
- Decision: Linked paths must be local absolute; UNC/device/drive-relative rejected from the string before any filesystem access (recorded path, relink, hint_path, imageRoot). Document's own folder is the only permitted non-local base. Relink = same rules, no fallback to old path. SHA-256 identity unchanged. No format change. Network support, if wanted, must be a separate explicit user option.
- Decision: cache folders removed only via `removeOwnedCacheDir` (name + non-link + valid marker + only RESORA-named regular files, non-recursive, marker deleted last); otherwise preserved. Failed cleanup is reported (`Session::pendingCleanup`) and retryable.
- Why: audit found automatic SMB access and a weakly-checked recursive delete. How to apply: new path-taking code must call `isLocalAbsolutePath`; never `removeRecursively` on cache folders.

## 2026-11-12 Mapped drives and cache race (audit) [V][U-requested policy]
- Decision: reject remote drive letters via local DOS-device table (no remote I/O); document that local symlinks/junctions to network locations are not detected (OneDrive reparse points rule out blanket rejection). Cache deletion holds a no-share-delete, reparse-aware handle (`DirLock`) from validation to rmdir; guarantee and residual local-attacker window were documented in `docs/RESORA_FORMAT.md` (removed in `476ba09`). Rejected: ACL/ownership hardening and handle-based NtDeleteFile (fragile, no benefit vs same-user attacker). Pending cleanup UI deferred; startup sweep accepted as fallback.

## LIAS local automation/knowledge system (2026-11-12)
- [U] User approved building LIAS in `.claude/lias/` (+ `.claude/settings.json` hook, `.claude/skills/lias`). Stage 3 core implemented and unit-tested (29 tests); separate from `.claude/memory/`. Not yet verified in a live Claude session; no credit-savings claims. See `.claude/lias/docs/README.md`.
- [V] LIAS Stage 4 headless live tests (2026-11-12): skill auto-discovery, hook retrieval, store, unknown-fact all worked; cost benefit unproven (n=1). Desktop-app behaviour not tested.

## 2026-11-12 Application-level cache cleanup ownership [V][U-requested]
- Decision: failed cache-folder removals are owned by one shared `dashboard::CacheCleanupManager` (now at `scripts/gui/{include,src}/backend/workflow/cachecleanupmanager.*`; MainWindow member, shared with every Session and the Open dialog's worker session), not by each `Session`. Retry is a single synchronous pass at dashboard replacement, reset points, Open dialog close and shutdown; there is no timer and no UI.
- Rules: every retry goes through `resora::closeDocument` (full ownership check, pid rule); refused or locked folders stay pending untouched; duplicates ignored by cleaned path. The list is in-memory; the startup sweep remains the cross-run fallback.
- Why: the per-Session list was destroyed with the Session on replacement and on worker-thread failure, so the sweep was the only recovery. How to apply: new code that drops a Session must do so through MainWindow's owner (or pass the shared pointer); never add a global cleanup list.

- [U] 2026-11-22: `include/widgets|backend` and `src/widgets|backend` split into category subfolders (widgets: charts, controls, dialogs, panels, chrome, analytics, comparison, insights, duplicates; backend: process, dashboard, features, workflow). Includes are now `"widgets/<cat>/x.h"`, `"backend/<cat>/x.h"`. Supersedes the flat layout above. Build + 21 ctest pass (automated); no manual GUI check.
- [V] 2026-12-23 memory audit: the `docs/` folder no longer exists (removed in `476ba09`); cited `docs/` paths above are historical. Source-path mentions in older entries (e.g. the flat `scripts/gui/include/...` layout) are superseded by the 2026-11-22 subfolder split.
## 2026-12-23 Phase 7 open items: file association and pending cache surface [V]
- Decision: the app writes no file-type registration (no ProgID, no icon association) in code. A future association must be a per-user HKCU opt-in with an unregister step, and needs explicit user approval; not implemented. Why: registry changes are system-visible and not part of the container format. How to apply: do not add registration to the app or to run.bat without approval.
- Decision: pending cache folders get no UI surface; retry stays silent (lifecycle retry + startup sweep). Why: the folders are internal cache the user did not choose. Reaffirms the 2026-11-12 "UI deferred" decision.
- Source note: `docs/RESORA_FORMAT.md` was removed in `476ba09`; decisions live in `implement.md`. Pointers to that file in older memory entries are historical.
- [U 2026-12-23] User approved the per-user HKCU file association approach as the design. Not implemented; no registry write made. Each implementation or registry change still needs explicit instruction.

## 2026-12-24 Phase 7 open decisions [U]
- Accepted (user decision 2026-12-24): the in-memory pending cache list is lost at process exit; the startup sweep (owner pid dead and folder older than 1 h) is the accepted fallback. Not a blocker for Phase 7.
- Approved (user decision 2026-12-24): the per-user HKCU `.resora` file association design on branch `Claude/nice-robinson-dcb759` (commits 6686921, a60d631, 0bdf8bc). Approval covers the design only. Not pushed, not merged, no real registry write made. Each push, merge or registry write still needs its own explicit instruction.
## 2026-12-23 File association implementation (per approved design) [V][U]
- Decision: implemented as `fileassoc` (seam `AssocRegistry`, HKCU\Software\Classes only, owned keys only, foreign `.resora` owner refused, unregister reversible) with an explicit Settings opt-in plus confirm. Why: approved design; the seam makes it testable without the real registry. How to apply: any new registry write goes through the seam; do not add HKLM or automatic registration.
- Note: the older 2026-12-23 entry "not implemented" is superseded by this entry.

## 2026-12-24 Export image scope = dashboard associations [V memory; decided by the agent on the user's request]
- Decision: Bundled and Linked export include only the images the dashboard references (the 4 extreme images, see the 2026-11 adapter decision above), not every scanned image. In the relink fixture, green.png was not one of them (same size as the others), so "2 image(s)" is correct behaviour, not a bug.
- Wording (2026-12-24, decided by the agent on the user's instruction "wording open for you to decide" [U]): the export dialog shows a muted scope line ("Only the N image(s) this dashboard shows are exported, not every scanned image."); the Bundled card says "copies of the dashboard's N image(s)"; the success status says "other scanned images are not in the file". The scan summary (ResultsPanel) has no export text, so it is unchanged. Implemented in `scripts/gui/src/widgets/dialogs/exportdialog.cpp`; build and ctest passed (automated only, no manual GUI check).
## 2026-12-25 Linked export rename window: detect after publish [U chosen, V implemented]
- [U] Chosen from three options (hold source handles / detect after publish / document as accepted). Implemented: post-rename re-hash of every source in `exportLinked`; a change returns `SourceProblem` and keeps the destination.
- Why: a check before the rename cannot close the window; holding source handles would block users from editing images during an export (rejected for now); deleting the published file was rejected because the previous destination cannot be restored safely.
- Trade-off: a file reported as failed is still on disk. Callers must treat `SourceProblem` from Linked export as untrusted output. How the dashboard UI shows this is not yet verified.

## 2026-12-29 Toolchain: MSVC instead of MinGW [U]
- Reason: `D:\Library\Qt6` (MinGW kit and tools) was deleted; only an MSVC Qt 6.12.0 kit is available, on removable drive E:. Builds need E: plugged in.

## 2026-12-30 TASK-018 overwrite gap: record only [U]
- The kill-during-overwrite gap (KNOWN_ISSUES) is accepted as a known limit: no change to the replace method, no recovery journal, no automatic cleanup beside user destinations. Rejected for now: `MoveFileExW(REPLACE_EXISTING)` (loses file metadata), app-data export journal.

## 2026-12-30 Qt kit moved to 6.12.1 MSVC [U]
- `E:\sdktest\Qt6` no longer exists; the user approved switching to `E:\Tools\Frameworks\Qt\6.12.1\msvc2022_64`.

## 2026-12-30 Visual duplicate verification [U]
- User chose all four match types (pixel-identical, visually the same, rotated/mirrored, cropped/edited), checked during the scan, with a difference view in both Compare and Duplicate Finder.
- Implementation choice (mine): verdicts are against the group's first image; comparison logic stays in the engine; limits mean <= 6 and worst of 32x32 tiles <= 24 (0..255) at <= 1024 px, calibrated on synthetic images only.
- 2026-12-30 [U] Approved adding OpenCV + NumPy dependencies for cropped/edited matching.

## 2026-12-27 Single-instance sender keeps per-step timeouts [V, carried over 2026-12-31]
- Decision: each socket step in `forwardOpenRequest` / `forwardActivateRequest` (connect, then each wait for the reply) gets its own timeout, not one shared deadline, so the sender can take longer than one timeout. Why: a shared deadline made the sender report `Failed` under load, which starts a second window. Recorded on the old branch `Claude/inspiring-herschel-83c8e5` (`8a8c6fa`); still how `instanceclient.cpp` behaves.
