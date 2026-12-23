# Phase 7 manual test checklist: network (SMB) and removable USB drives

Purpose: verify on real hardware what the automated tests can only simulate. Automated coverage today is
`tst_resoraimport::driveLettersLocalRemoteAndSubst` (SUBST only; no real SMB share or USB drive was used).

Rules for this checklist:
- Run it yourself. Claude does not touch the hardware or run these steps.
- Fill the **Result** field for every step: `PASS`, `FAIL`, or `SKIP` plus a short note.
- For a FAIL, write what you saw (message text, dialog, file state) and attach a screenshot if possible.
- Never use an original image you care about for testing. Work on a copy. RESORA must never modify analyzed images.
- Record results here as manual verification. Do not treat them as automated test results.

## Background (what the code does, for the tester)

- A drive letter is judged remote by `isRemoteDriveLetter` (`scripts/gui/src/resora/linkresolve.cpp`): it reads
  the DOS device table (`QueryDosDeviceW`) and falls back to `GetDriveTypeW` only for unknown devices.
- `isLocalAbsolutePath` rejects UNC paths and any path on a remote drive letter. It is used when **validating
  Linked records** (image paths and document folder), not to decide whether the `.resora` file itself can be
  opened.
- Expected consequence (from code reading, to be confirmed on hardware): a Bundled `.resora` on a network drive
  should open, while Linked image paths on that drive should be reported as not local (refused), not read.
- Limitation stated in code: a local folder that is a symlink or junction to a network location is NOT detected.

## Test environment

| Item | Value (fill in) |
|---|---|
| Tester | |
| Date | |
| RESORA build (commit or `run.bat` output) | |
| Windows version | |
| Network share host (name and type, e.g. NAS, PC) | |
| Share path (`\\host\share`) | |
| Mapped drive letter used | |
| USB drive (make, capacity, file system: FAT32/exFAT/NTFS) | |
| Test folder with sample images (copy of originals) | |

Prepare once:
1. Copy 10 to 20 sample images (JPG and PNG, varied sizes) into a folder on the local disk, e.g. `C:\RESORA-test\images`.
2. Scan that folder in RESORA and export a Bundled `.resora` named `local-baseline.resora`. Keep it for comparison.

---

## A. Network (SMB) mapped drive

### A1. Map the network share

| Step | Action | Expected result | Result |
|---|---|---|---|
| A1.1 | In File Explorer, open "This PC" and choose Map network drive. Map `\\host\share` to a free letter (e.g. `Z:`). Tick "Reconnect at sign-in" only if you want it. | Drive `Z:` appears under "Network locations" and its contents list. | |
| A1.2 | Open `Z:\` in File Explorer and confirm the sample images copied there are visible. | Files are listed with correct sizes. | |
| A1.3 | Run in PowerShell: `(Get-PSDrive Z).DisplayRoot` | Prints the UNC path `\\host\share`. | |

### A2. Scan a network folder (baseline for the rest)

| Step | Action | Expected result | Result |
|---|---|---|---|
| A2.1 | Copy the sample images folder to `Z:\RESORA-test\images`. | Copy completes without errors. | |
| A2.2 | In RESORA, choose folder `Z:\RESORA-test\images` and run a scan. | Scan completes; the image count matches the local copy and each resolution class matches `local-baseline` results. | |
| A2.3 | Compare the CSV/TXT report produced from `Z:` with the one from the local copy. | Same image names, dimensions and classes. The only expected difference is the source path. | |

### A3. Export a Bundled .resora to the network drive and reopen it

| Step | Action | Expected result | Result |
|---|---|---|---|
| A3.1 | Export a Bundled `.resora` from the local scan to `Z:\RESORA-test\bundled-net.resora`. | Export completes with a success message; file exists on `Z:`. | |
| A3.2 | Close RESORA. Reopen it and open `Z:\RESORA-test\bundled-net.resora` through the Open dialog. | Document opens; dashboard values equal `local-baseline`. | |
| A3.3 | Open the same file by double-clicking it in File Explorer (if the `.resora` file association is registered). | Opens in RESORA, or the association is reported as not registered. Record which. | |
| A3.4 | Open a Bundled image from the document (view or preview an image). | Image displays. Original files on `Z:` are unchanged (compare file size and modified time before/after). | |

### A4. Open and export a Linked .resora from the network drive

| Step | Action | Expected result | Result |
|---|---|---|---|
| A4.1 | Export a Linked `.resora` to `Z:\RESORA-test\linked-net.resora` from the scan of `Z:\RESORA-test\images`. | Export completes (or is refused with a clear message; record which). | |
| A4.2 | Open `linked-net.resora` from `Z:`. | The document opens. Link validation runs. | |
| A4.3 | Inspect the link status panel for the images. | Images on the mapped drive are reported as NOT LOCAL / refused (not read, not "OK"). Record the exact wording shown. | |
| A4.4 | Check that no image was read from `Z:` during validation (e.g. disconnect the share after A4.2 and reopen; the result should not hang the UI). | UI stays responsive; the status is reported without freezing. | |

### A5. Disconnected or dead share

| Step | Action | Expected result | Result |
|---|---|---|---|
| A5.1 | Disconnect the network (unplug the cable or disable Wi-Fi) while `Z:` is still mapped. Open `Z:\RESORA-test\bundled-net.resora`. | Open fails with a clear error; RESORA does not freeze. | |
| A5.2 | Reconnect, then open the same file again. | Opens normally (no stale state). | |

---

## B. Removable USB drive

### B1. Prepare the USB drive

| Step | Action | Expected result | Result |
|---|---|---|---|
| B1.1 | Plug in the USB drive. Note the letter (e.g. `E:`) and file system. | Drive appears in File Explorer under "Devices and drives". | |
| B1.2 | Run `Get-Volume` in PowerShell and note `DriveType` for the USB letter. | `DriveType` = Removable (or Fixed for some USB disks). Record it. | |
| B1.3 | Copy the sample images to `E:\RESORA-test\images`. | Copy completes. | |

### B2. Scan from the USB drive

| Step | Action | Expected result | Result |
|---|---|---|---|
| B2.1 | In RESORA, scan `E:\RESORA-test\images`. | Scan completes; results match `local-baseline`. | |
| B2.2 | Confirm RESORA does not write anything to the USB drive during the scan other than the report you choose. | No cache folder or stray file is created on `E:` (check with `Get-ChildItem E:\ -Force`). | |

### B3. USB export and reopen

| Step | Action | Expected result | Result |
|---|---|---|---|
| B3.1 | Export a Bundled `.resora` to `E:\RESORA-test\bundled-usb.resora`. | Export completes; file exists on the USB drive with a plausible size. | |
| B3.2 | Verify the export: safely eject the USB drive (Eject in File Explorer), plug it back in, and reopen `bundled-usb.resora`. | Document opens with values equal to `local-baseline`. | |
| B3.3 | Compare file hash: `Get-FileHash E:\RESORA-test\bundled-usb.resora` before eject and after reconnect. | Hashes match. | |
| B3.4 | Export a Linked `.resora` to the USB drive and open it. | Images on a removable drive are handled consistently with the code's local rule. Record whether they are read or reported as not local. | |

### B4. Unplug during export (must not corrupt the target or the originals)

Run this step on a **copy** of the sample images only.

| Step | Action | Expected result | Result |
|---|---|---|---|
| B4.1 | Make the export bigger so it takes a few seconds (use at least 200 MB of test images). Start a Bundled export to `E:\RESORA-test\cut-export.resora`. | Export progress is shown. | |
| B4.2 | While progress is between 20% and 80%, physically unplug the USB drive. | RESORA shows an error or cancels; it does not hang indefinitely. Record the message and time to report. | |
| B4.3 | Plug the USB drive back in. Check for leftover files: `Get-ChildItem E:\RESORA-test -Force`. | Either no `cut-export.resora` exists, or a partial file is clearly not reported as valid. Record any temp or backup files left behind. | |
| B4.4 | Try opening `cut-export.resora` if it exists. | Open fails with a clear error; RESORA does not crash. | |
| B4.5 | Re-run the export to the same USB drive after reconnecting. | Export succeeds; the final file opens and matches `local-baseline`. | |
| B4.6 | Confirm the source images on the USB drive are unchanged (compare the hash list before and after). | No source image changed. | |

### B5. Unplug while the document is open

| Step | Action | Expected result | Result |
|---|---|---|---|
| B5.1 | Open `bundled-usb.resora` from `E:` and display a few images. Then unplug the USB drive. | RESORA keeps the already-loaded Bundled document usable, or shows a clear message. It does not crash. | |
| B5.2 | Try to show an image that was not yet loaded while the drive is unplugged. | Error is shown for that item; the rest of the document still works. | |

---

## C. Read-only share

### C1. Make the share read-only

| Step | Action | Expected result | Result |
|---|---|---|---|
| C1.1 | On the share host, set the share (or the folder `RESORA-test-ro`) to read-only for your user. Map it as `Y:`. | `Y:` opens and lists files. | |
| C1.2 | In PowerShell, confirm: `New-Item Y:\test.txt` fails with access denied. | Write fails as expected. | |

### C2. Scan and open from a read-only share

| Step | Action | Expected result | Result |
|---|---|---|---|
| C2.1 | Scan `Y:\RESORA-test\images` in RESORA. | Scan works; no write attempt is made to `Y:`. | |
| C2.2 | Open an existing Bundled `.resora` from `Y:`. | Opens normally. | |

### C3. Export to a read-only share

| Step | Action | Expected result | Result |
|---|---|---|---|
| C3.1 | Export a Bundled `.resora` to `Y:\RESORA-test\out.resora`. | Export fails with a clear "access denied / read-only" message. No partial file is left on `Y:`. | |
| C3.2 | Check the folder: `Get-ChildItem Y:\RESORA-test -Force`. | No `out.resora` and no temp file remain. | |
| C3.3 | Export to a local folder instead, then confirm the original read-only folder was not changed. | Local export succeeds. Read-only share is unchanged. | |

### C4. Reconnect to writable mode

| Step | Action | Expected result | Result |
|---|---|---|---|
| C4.1 | Make the share writable again and repeat C3.1. | Export succeeds and the file opens. | |

---

## D. Sign-off

| Area | Overall (PASS / FAIL / PARTIAL) | Notes |
|---|---|---|
| A. Network mapped drive | | |
| B. USB removable drive | | |
| C. Read-only share | | |

- Bugs found during the run (list with step IDs): 
- Items not tested and why:
- Tester signature and date:

Do not record these results as automated test results. Automated tests are listed separately in the project memory.
