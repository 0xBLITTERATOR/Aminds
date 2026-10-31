# R0546 *Flip Core*, Gate 4: the SD card failed, the sitting restarts on a new firmware (2026-10-17)

**Model in force:** Sonnet 5.5 (`claude-sonnet-5-5`), Q10's Gate 4 default; no escalation observed. The board was not touched. No ROM, ADF or firmware byte appears here.

## 1. Francesco's words (as received)

- "Ok ho avuto un problema, la microsd del RPI4 si è corrotta ed ho dovuto formattarla."
- "io ho start4.elf del 6 ottobre"

All earlier sittings (R0534's probe, R0540 to R0546's (a) and the first (b) boots) ran on `start4.elf` dated 2026-06-18, no `armstub*.bin`, the repository's `config.txt`. The card is now new and the firmware is a different file.

## 2. Why three things are owed

1. **The probe: R-PROBE-FWREV fires.** The row's retained trigger is "a changed `start4.elf` date, `config.txt` or a new NO MATCH on re-probe" (`COMPONENTS_ON_CORES_MILESTONE_STATE.md`, row R-PROBE-FWREV; first fired 2026-10-09 and matched at `raspberrypi/tools` `fc0e73c1`, `releases/R0534_Substrate_Probe/docs/stub_revision_search.md`). Previous sittings held it quiet by Francesco's statement that the firmware was unchanged; now he says the opposite. The instrument is R0534's probe image (`kernel8.img` 615,372 bytes, sha256 `e08a98500468d5b3ff29bbcf2bce59b610f566c4fa605508511f3dfd77f09314`; the stop rule of its sheet, `specs/substrate_probe.md` section 7: `*** R0374 PASS` or 30 s of silence). The reading is made on the PC with `tests/host/check_log_grammar.sh` and `compare_stub_dump.py` plus the `docs/sources/stub_revision_search.py` route against `fc0e73c1` (the tool's own `PIN` refuses that file; the search script is how the 2026-10-09 record compared it). The 2026-10-09 digests are in `releases/R0534_Substrate_Probe/tests/target/01-probe.log`. A probe that hangs stops the sitting: the cores release may depend on the firmware's stub.
2. **The recalibration: sitting (a) on the new firmware (ADR-0084 D9, D10).** Sitting (a)'s results (mode O2, five buffers, J = 1,907 us) and the A-1 numbers proposed from them were measured on the old firmware. D10 lets an invalid sitting be repeated once; D9 governs the calibration image and its photographs. A changed `start4.elf` is a changed instrument, so sitting (a) is repeated once as an extra sitting; VA1 of D10 also requires "the firmware is the one his word names". D12.4 row 2 (a sitting that does not run as written is repeated, not judged) is why none of it is judged.
3. **The F control: the hang finding.** `docs/gate4_finding_b1_hang.md`: F stopped at t = 75 s on *State of the Art* and on *Capricorn One*; the machine (picture, music, status lines) stopped together, with no `FATAL` and no `WARNING`. The investigation found no software path and named H_guard (1 ms against M's 12 ms) and core 2's firmware traffic as the leading candidates. A damaged firmware file on the failed card is a further candidate the investigation could not exclude. The fresh card is the cheapest discriminating control: F (`build-r0546-f-sota`) again, to `t = 260`. It is a diagnostic control, not a repeat of sitting (b). If it freezes, the D1, D2, D3 diagnostic kernels follow as in `run_sheet_diag.md`; if it reaches 260, the sitting stops there.

## 3. The image identities

| image | directory | bytes | kernel8.img sha256 | commit |
|---|---|---|---|---|
| probe `r0534-probe` | `/home/francesco/projects/Aminds/build-r0534-probe-rpi4` | 615372 | `e08a98500468d5b3ff29bbcf2bce59b610f566c4fa605508511f3dfd77f09314` | R0534 `5fc74ce9` (checked by sha256 today) |
| calibration `r0546-bench-c` (rebuilt) | `/home/francesco/projects/r0546-gate3-wt/build-r0546-restart/build-r0546-cal` | 636892 | `87f1d3c43de095cb718801bbf0d32cc54969533e26c0515c6a46f49dac9bfb52` | `66d4240f` |
| F `r0546-bench-f`, *State of the Art* | `build-r0546-f-sota` | 933076 | `3ad0408d9f6ad5f8139b0d0f84bc13aa137133b14afc28904fe6c04b14b650eb` | `14cceab0` |
| D1 | `build-r0546-diag-d1` | 933052 | `19737315bb3a8d3668c79ccc89523f224d6873d69ce56e42f066305a5cf35e1a` | `eb88800e` |
| D2 | `build-r0546-diag-d2` | 933052 | `0201d76bf15fa7881f1d8deebeccf36099b820f0fb5a3cf33ba7408670bf12ab` | `eb88800e` |
| D3 | `build-r0546-diag-d3` | 933076 | `d45a7db8b81e827dcf8951cffedc6bcc7bf7a065e49b451491408e7b585dc81c` | `eb88800e` |

**Identity of the calibration rebuild.** `66d4240f` was cloned clean (`git clone` of the worktree, detached checkout, status empty) into the scratchpad, outside every work tree. Its own `build_flip_images.sh` (the version at `66d4240f`, which built the sat image) ran with out-dir `build-r0546-restart`, same toolchain (`arm-gnu-toolchain-15.2.rel1`). All its checks passed ("ALL CHECKS PASS"), and its table printed, and `sha256sum` confirmed, `r0546-bench-c` `kernel8.img` 636,892 bytes, sha256 `87f1d3c43de095cb718801bbf0d32cc54969533e26c0515c6a46f49dac9bfb52`: **byte-identical** to the image Francesco sat on 2026-10-15. The ELF is 777,144 bytes, sha256 `cea279650231860927fdd6036693e4f8591d0f4f2d5056ee45d9c9a73cebd152`. The same run also rebuilt the measurement image `r0546-bench-m` (933,068 bytes, `bd164895709fc0640c58ab34b86d228f0688fea4a2d69c3ffb28ec7ac0635923`, equal to the one sat on 2026-10-15); it is not part of this sitting. `build-r0546-cal` (without `-restart`) is part B's rebuild (D-B3, sha256 `8b1a25e2b54b67aa…`) and is **not** used; it was not overwritten.

`config.txt`: the sheet tells him to copy `src/hal/rpi4/config.txt` from `main`; it is byte-identical to the worktree's copy (checked with `diff`).

## 4. What is suspended

**The A-1 numbers** (the values proposed after sitting (a) boot 1 and shown in the (b) run sheet's veto box) **are suspended until the new calibration is read.** The sitting (a) readings, the boot 2 repeat/drop rates and the finale's figure were all taken on the old firmware; nothing is lost, but nothing of it carries to the new firmware without the new reading. Sitting (b) does not run before the new calibration is read, the A-1 numbers re-proposed (if the firmware changed them), and Francesco has had his veto.

## 5. The firmware record (names and fields only)

Francesco is asked to copy `start4.elf` and `fixup4.dat` to `/home/francesco/aminds-target-images/fw-2026-10-06/` on the PC. The session will record their sha256 and the firmware's build-id field here; no firmware byte goes into evidence. At the time of writing the directory does not exist yet.

## 6. Unsettled

- Which firmware revision "start4.elf del 6 ottobre" is: the file's date is not a revision; the build-id read settles it.
- Whether the new firmware's stub matches `fc0e73c1` again: only the probe says.
- Whether `fixup4.dat` and `start4.elf` come from the same package: the run sheet asks; his answer is the record.
