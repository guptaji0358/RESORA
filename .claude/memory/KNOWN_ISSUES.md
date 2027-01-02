# Known issues, limitations, past problems

## Open / limitations [R from the removed docs/MILESTONE.md, 2026-12-23 note: evidence history only]
- Duplicate Finder: group list elides long summaries (no horizontal scrollbar); empty folder lists have no placeholder text. At 960x640 the Duplicates page scrolls vertically.
- Past layout bug (fixed 2026-11-07): metric cards in two separate HBoxes (misaligned, no row gap) and fixed 360 px setup column + scroll area without min width clipped member rows at 960x640. Rule: related cells share one QGridLayout; a column's min width must honour widgets whose minimumSizeHint is their full text (ToggleSwitch).
- Properties/Settings dialogs repeat the title in title bar and eyebrow (left as is).
- Not inspected: display scaling other than 125%, multi-monitor, high-contrast, keyboard traversal after layout changes, real-app hover/pressed/focus, live scans, very large real collections, 360 px real width.
- Dashboard hover/click/keyboard tested by code only. Duplicate false-match rate on real photos at threshold 90 unmeasured.
- Properties table vs real EXIF/ICC/DPI files unverified.
- Source-state caveat: an automated run's log doesn't record exact source state.
- Env: `py -3` is broken on this machine (stale 3.15t registration); use `python`. MSYS2 `g++` on PATH is the wrong ABI. [V]
- Memory-system: no token savings measured.

## 2026-12-25 Linked export rename window [V automated]
- A source edited after the final SHA-256 rehash and before the rename was published unnoticed (confirmed by `tst_linkedexport::sourceEditedBetweenFinalRehashAndRenameIsNotPublished` failing with `r.error == Ok`).
- Now detected, not prevented: after the rename succeeds, every source is re-hashed; a change returns `SourceProblem` and the destination is kept, not trusted. The window itself still exists; a source edited during the rename can still be published.
- Automated: `tst_linkedexport` 13/13, full ctest 22/22 (direct Ninja build, Qt bins on PATH). Manual: none. Not verified: how the dashboard UI presents a published-but-`SourceProblem` file.

## Past problems (fixed) [R]
- Stray Enter activated implicit default buttons / closed dialogs (autoDefault ChamferButton, QLineEdit ignoring Enter). Fixed: autoDefault off, keyboard-focus-only activation, neutral focus anchor.
- ChamferButton measured with a different font than painted → squeezed labels. Fixed.
- Layout defects listed under "UI Refinement" in the removed docs/MILESTONE.md (fixed).
- Dashboard axis labels 0/0/1 and blank gap above Detailed page (fixed, found by rendering).
- Dialogs once opened off-screen / unusable controls → frameless + `placeOnScreen`.

## Confirmed defects now
None confirmed (per docs). Insights redesign unassessed [?].

- `.resora` import (Phase 4): no stale cache sweep (crash leaves `doc-*` folders). (Large single-image extraction cancel is now per 1 MiB chunk; fixed.)

## 2026-11-10 Phase 7 known limits [V]
- `.resora` reliability verified on Windows 11 / local NTFS only; network shares, removable drives, FAT, cloud-synced folders, antivirus interference, full disk and power loss are untested. Finalization never deletes the only valid copy but is not power-fail atomic. A stale cache folder may stay up to ~1 h (7 days for pre-Phase-7 markers) or while its pid is reused.

## 2026-11-12 Test environment [V]
- Qt test binaries exit 0xc0000135 under plain ctest unless the Qt kit's `bin` is on PATH (since 2026-12-30: `E:\Tools\Frameworks\Qt\6.12.1\msvc2022_64\bin`). Run ctest with those on PATH (run.bat is not used).

## 2026-11-12 Low-disk limits [V]
- The free-space check is a snapshot: concurrent source growth is detected (Bundled budget capped at the estimate -> `SourceProblem`; Linked final rehash), not prevented. The 16 MiB reserve is a margin, not a guarantee. Real ENOSPC: superseded 2026-12-23 — the Writer now maps OS codes 112 (ERROR_DISK_FULL) and 39 (ERROR_HANDLE_DISK_FULL) to `OutOfSpace` -> `InsufficientStorage`. Caveat: Qt hides the native code, so it is read via `GetLastError()` right after the failed call (best effort, `storageerror.cpp`). Partly verified 2026-12-24 by the user on a 16 MiB test VHD (Bundled and Linked return `InsufficientStorage`; 112 inferred, observed on a raw fill); one unexplained Linked success on re-export is not reproduced. A full disk on a real user volume, network/removable drives and power loss remain untested.

## 2026-12-23 note [V]
- `.resora` import: the 2026-11-08 "no stale cache sweep" item above is resolved by the Phase 7 startup sweep (`sweepStaleCache`, 2026-11-10 entry). Treat the line as superseded.
- Comparison Insights redesign: still unverified in memory (no recorded run, no milestone record).

## 2026-11-12 Linked-path / cache limits [V]
- [superseded 2026-11-12 audit] Mapped drive letters ARE now rejected (QueryDosDeviceW + GetDriveTypeW fallback, SUBST followed); cache deletion holds a Windows `DirLock` (no share-delete, reparse-aware). Remaining: local symlink/junction to a network location is undetected before open (OneDrive reparse points make blanket rejection unusable); window between lock release and final rmdir (removes a link only); non-Windows has no lock. UNC paths in old Linked files open as UnsafePath (relink to local). No UI shows `pendingCleanup()`; UI never calls `retryCleanup()`; the pending list dies with the `Session` object on replace/reset, so the startup sweep (owner dead + >1 h) is the accepted fallback. Real SMB/mapped-share and symlink-privilege cases untested (tests use SUBST/DefineDosDevice and junctions).
- [superseded 2026-11-12 cleanup ownership] The pending-cleanup list no longer dies with the Session: it lives in the shared `CacheCleanupManager` and is retried at replacement, reset, Open dialog close and shutdown. Remaining: the list is in-memory (a folder still pending at exit is recovered by the startup sweep only, when its owner pid is dead and it is older than 1 h); a folder refused for another live process stays pending until exit; retries run on the GUI thread (small, bounded); no UI shows pending folders.

## 2026-12-23 verification pass findings [V]
- Header shows "FAILED" status in every grab_screens render (sample state). Cause not investigated. Needs a check in a live run.
- Duplicates at 1180x800: the left-column note under FIND DUPLICATES is clipped at the bottom (the column scrolls). Layout only.
- Analytics Dashboard and Resolution Analytics were rendered only in the empty state. Populated views are not verified by eye.
- Comparison Insights redesign: now recorded as committed with tst_insights 10/10 (supersedes the "unverified" note above).

## 2026-12-24 Linked rename-window gap [V code review, untested]
- Linked export has a gap between the final rehash and the rename: a source changed in that window can be published unnoticed. Bundled is protected by its exact write budget; Linked is not. Not yet fixed; not tested on real disks. Recorded per user decision 2026-12-24. [superseded 2026-12-25] Fixed by post-publish source re-check (commit `9ca96cd`, merged to main as PR #12, `90a0193`); a change now returns `SourceProblem` and keeps the destination. Not tested on real disks.

## 2026-12-24 Phase 6 manual relink-fixture findings [V manual, full control, screenshots]
- Linked export count mismatch: the scan reports 3 images analyzed, the Linked export reports "2 image(s) linked" and the file contains only red.png and blue.png (green.png, same size as the others, is absent). The dialog does not explain this. Intended or a bug: undecided, needs the user's decision.
- Relink table layout: the table is wider than the dialog, so the Status and Actions columns need horizontal scrolling. Layout only.
- Analytics label contradiction: the subfolder caption says "subfolders included" while the "Include subfolders" toggle is off.
- Averages: "Average megapixels" shows 0.00 MP for 64x64 images (rounding). Display only.
- Unexplained segfault: the first `run.bat /nocommit` run had `tst_singleinstance` segfault (22/23) and the launcher stopped with exit 53. A rerun passed 23/23. Cause unknown.
- Not tested: Replacement (Choose Replacement) and Remove from Dashboard, so the resolve path is unverified. Ctrl+Shift+E from the Analytics page after export was not re-tested.
- Resolved decision (2026-12-24): the 2 vs 3 count is intended; export includes only dashboard-referenced images (DECISIONS.md, 2026-12-24 export image scope). Resolved 2026-12-24: the export dialog now states the scope (see DECISIONS.md wording entry); not yet checked visually in the running app.

## 2026-12-29 Export interruption limits (tst_resorainterrupt) [V automated]
- A killed export leaves `<target>.<hex>.tmp*` files; nothing cleans them. A kill between the two steps of a replace (simulated by rename) can leave no destination, with old and new both surviving as `.tmp` files to rename by hand.
- A killed open can leave a cache folder with no/empty/truncated marker that the sweep keeps forever (matches the marker rule).
- With the temp file held under a no-delete share, the message still says the destination is in use.
- Process kill is not power loss; durability is untested.

## 2026-12-30 Killing the process during an overwrite can leave no file at the destination [V]
- `ReplaceFileW` with a backup name (`destinationfinalizer.cpp`) is two renames. A kill between them leaves no `<name>.resora`; the old export and the new one both survive as `<name>.resora.<hex8>.tmp` (indistinguishable by name; rename the right one back by hand).
- Measured: sub-agent 5 of 1600 random kills; own re-run 0 of 800 bundled, 3 of 900 linked. Local disk, Debug build. No data lost.
- Killed exports also leave `<name>.resora.<hex8>.tmp.<6 letters>` (partial, from QSaveFile). Nothing sweeps these.

## 2026-12-30 Leftover temp files are reported, not removed [V]
- Amends "Nothing sweeps these" above: still nothing deletes them, but the next export to the same destination names them. Cancelled exports do not show the note; a temp file of another export still running would be listed too.

## 2026-12-30 Engine bug hunt (/hacker-bug-fix, report only) [V reproduced on scratch fixtures, NOT fixed]
- High: recursive discovery follows Windows junctions (`imaging/discovery.py`; `is_dir(follow_symlinks=False)` is true for a junction). One self-junction: 1 real image reported as 64; two: still running after 30 s. Affects scan, analytics, duplicates. Code reading: discovery emits no progress, so the GUI's 60 s stall timeout would end it (GUI not run).
- Medium: `duplicates/perceptual.py` decodes pixels with Pillow's pixel limit off. A 48 KB 20000x20000 PNG peaked at 1166 MB.
- Low-Medium: a filename with an unpaired surrogate fails the whole scan when CSV or TXT is requested (`internal` UnicodeEncodeError) and the duplicates job when a cache is used (`invalid_input`).
- Low: the engine writes a report over a scanned image if given its path (GUI asks only the generic "Replace it?").

## 2026-12-30 Engine bug hunt: all four fixed [V automated] (uncommitted; supersedes "NOT fixed" above)
- Junctions are followed, but each directory is listed once, real folders first, and a junction to an ancestor of the root is ignored.
- Duplicates does not decode above 178,956,970 pixels (after JPEG draft); the file is skipped as `too_large` (exact matching still applies).
- CSV/TXT write unpaired surrogates as `\udcXX`; the fingerprint cache keys such paths as bytes.
- `scan` refuses (`invalid_input`) a report path that is one of the scanned files. An image outside the scanned set is not protected.
- Still open: discovery emits no progress, so a very slow folder listing could hit the GUI's 60 s stall timeout (code reading, not run).

## 2026-12-30 Large collections (hunt pass 2) [V]
- 15,000 duplicate files gave a 4.7 MB result line (limit was 4 MiB): fixed. Grouping 20,000 random fingerprints at threshold 75 still takes about 60 s (now with progress). The Duplicates page renders at most 100 groups x 100 rows and queues one thumbnail job per row (not measured in the GUI).

## 2026-12-30 Folder walks on the GUI thread (hunt pass 3) [V code reading]
- Compare "From collection" and relink "search folder" list the tree on the UI thread with no cancel; a very large or slow folder freezes the window until done.

## 2026-12-30 Visual verification limits [V]
- "Visually the same" can miss very small changes (small text on a 3000x2000 synthetic image passed). Limits not measured on real photos.
- Crop/edit matching (ORB): mirrored crops are not found; very small or low-detail crops may be missed (large collections use an approximate index); tested on synthetic images only. Scan ~0.25 s per image on synthetic 1600x1200 files. Two groups related only by a crop are not merged. Brightness/colour edits are not matched on purpose.

## 2026-12-31 `difference` verdict depends on file order [V, FIXED 2026-12-31 in bcfaaca]
`commands/difference.py` keeps `similar_only` when alignment of (first, second) is `same_frame`; reversed order can align as not same_frame and return `edited`. Seen on a real pair (two Itachi wallpapers): the Duplicate Finder row says edited (crop stage, `croppedgroups.py`), while Differences calls (anchor, member) and returns `similar_only`. Reproduced by CLI in both orders; Confirmed on screen: Duplicates row "Same picture, edited", its Differences dialog "Looks similar only (pixels differ), 5.50% marked". Related: a painted-box edit found by the dHash stage is labelled "similar only", while the crop stage would call it edited.
Minor wording issues seen on screen (same date): group header "≥ 100.0% match"; rotated copy is "Pixel-identical" with "98.4% match"; crop dialog says "0.00% of the picture marked" while about half is tinted blue.

## 2027-01-01 recheck of the 2026-12-24 UI findings [V code reading only, app not run, nothing fixed]
- 0.00 MP: still present. `megapixelsText` (analyticsmodel.cpp) formats with 2 decimals, so anything under 0.005 MP reads "0.00 MP".
- Relink table width: probably still present. relinkpanel.cpp / openresoradialog.cpp have no later commit; dialog minimum 640 px, three columns ResizeToContents. Width not measured.
- "subfolders included" with toggle off: partly fixed (`c3886a8`, "Open in Analytics" now restores the scanned toggle). The caption describes the analyzed result; flipping the Analytics toggle afterwards does not mark it stale (no `aRecursive_` toggled handler), and a restored `.resora` does not set the toggle (code reading).

## 2027-01-01 the three UI findings fixed [V automated] (uncommitted; supersedes the recheck above)
- MP under 0.01 keeps two significant digits (GUI and TXT report); engine analytics rounds megapixels to 6 places. CSV, Properties and Compare still use two decimals (not part of the finding).
- Analytics: toggling "Include subfolders" marks the result stale; opening a folder `.resora` sets the toggle to match.
- Relink table: action buttons stacked, one role per line, dialog minimum width 760 px (was clipped by 128-252 px at 640).
- Automated: build OK, ctest 26/26, engine 149 OK; relink dialog rendered and inspected. App not launched; no manual check; `run.bat` not used.
- Test note: offscreen ctest has no fonts without `QT_QPA_FONTDIR` (set for `tst_resoraui` only).

## 2027-01-01 Analytics "Include subfolders" greyed out after "Open in Analytics" [V on screen + code, not fixed]
- Analyzer scan of a folder, then "Open in Analytics": the toggle is shown but disabled until "Refresh Analytics" runs.
- `mainwindow.cpp` enables `aRecursive_` only in `setRunning()`; the `aSource_` selectionChanged handler does not (the Analyzer's `recursive_` handler does). Whether "Use Analyzer import" and opening a `.resora` are affected too was not checked.
- Update 2027-01-01 [V]: the same greyed-out toggle also happens after importing a folder directly on the Analytics page (until Refresh Analytics).

## 2027-01-01 two layout issues seen on screen [V, not fixed]
- Export dialog: the success message is clipped at the right edge and bottom (long destination path).
- Open dialog with the relink table (2 rows): 826 px tall, opened at y=299 on a 1080p screen, so Close and "Check and open" sit below the taskbar. The dialog can presumably be dragged up (not tried). The stacked buttons may have made it taller [I].
- FIXED 2027-01-01 (automated tests only, not yet seen in the running app): the greyed-out toggle, the clipped export message and the Open dialog below the taskbar.

## 2027-01-02 updates [V automated unless noted]
- Supersedes the notes that mirrored crops are not found and the three 2026-12-31 wording issues: fixed (not seen on screen). Compare "From collection" no longer walks on the GUI thread.
- "Visually the same" measured limit (generated images): edits under about 0.03-0.12% of the picture (mid-contrast 24-28 px at 1000x750, 80 px at 3000x2000) can pass. Threshold unchanged: tighter would add false "similar only".
- Mirrored-crop search made a 150-image scan about 20% slower (83.7 s to 100.6 s, measured before the scale fix).
- `tst_singleinstance` flake reproduced 1 in 200 under load: `forward` returned `Failed` in `missingFileIsForwardedButIgnored` and `senderIsAcknowledgedEvenWhileReceiverIsBusy`. Fixed client timeouts suspected [I]; a busy machine might then open a second window [I]. Not fixed.
