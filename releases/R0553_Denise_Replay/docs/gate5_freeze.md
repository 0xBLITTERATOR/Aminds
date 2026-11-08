# R0553 Gate 5 — the freeze (2026-11-08)

**Why it freezes.** Gate 4 read PASS (`gate4_sitting_reading.md`):
- the K reading was recorded before and after;
- the shipped image was read with his statement ("SI" to the acceptance titles as usual and the tearing gone; "NO" to stutter, flashes or lag);
- the board Oracle PASSed on *Capricorn One*, *Workbench 1.3* and *Spooky Town*.

The machine changes only in `src/machine/am_denise.c`, by ADR-0042 Amendment A1 (D1-A1) and A1.3, both ratified or covered. The Frozen Reference is untouched.

**Merged to `main`** with `--no-ff` from `r0553-gate3`, as R0549 and R0551 were at their freezes. The shipped Kickstart image changes, because its Denise changes.

**The shipped image.** It is built from the merge commit, from a clean clone, configured with only the ROM and `-DAMINDS_IMAGE_NAME=r0553-shipped`, so it takes the default diskette `Wb13_1.adf`. It is built from the freeze commit on `main`, `85c60f68` (configure: `R0546 flip: ON, cut: ON, cal: OFF`, `R0542 cores: ON`; `tools/check_rpi4_boot_image.sh` 41 PASS, 0 FAIL). It is placed as `/home/francesco/aminds-target-images/kernel8-r0553-shipped.img`: **937,692 bytes, sha256 `7eed07827d12aedcf43d02937936d9044842789a1d351ab4880791f8b2056ca7`**, recorded in `SHA256SUMS`. The visit's kernels and R0551's shipped image are removed (all rebuildable). R0554's `config` files stay until R0554's freeze.

**Register:**
- **R-SPEED-SPOOKY:** stays OPEN; owner R0555 (his *"Volgio che Spooky Town hirasse la 100% sempre"*). K after: `T_P > B` in 19 of 70 valid windows (it was 43 of 71); `ratio < 100` in 22 of 72 windows (it was 44).
- **New, R-COLL-BOARD (G4-1):** the collision walk's host gain (−36.5 % of the replay on *Capricorn One*'s heavy phase) did not appear on the board (−4.5 % of `D_1` at t = 185-200). Owner: R0555's Gate 0, which measures Denise's split on the board.
- **R-CORES-INSTR, R-CORES-NOLTO:** their triggers stand; R0555's Gate 0 reads them.
