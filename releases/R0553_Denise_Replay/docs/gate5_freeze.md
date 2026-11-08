# R0553 Gate 5 — the freeze (2026-11-08)

**Why it freezes.** Gate 4 read PASS (`gate4_sitting_reading.md`):
- the K reading was recorded before and after;
- the shipped image was read with his statement ("SI" to the acceptance titles as usual and the tearing gone; "NO" to stutter, flashes or lag);
- the board Oracle PASSed on *Capricorn One*, *Workbench 1.3* and *Spooky Town*.

The machine changes only in `src/machine/am_denise.c`, by ADR-0042 Amendment A1 (D1-A1) and A1.3, both ratified or covered. The Frozen Reference is untouched.

**Merged to `main`** with `--no-ff` from `r0553-gate3`, as R0549 and R0551 were at their freezes. The shipped Kickstart image changes, because its Denise changes.

**The shipped image.** It is built from the merge commit, from a clean clone, configured with only the ROM and `-DAMINDS_IMAGE_NAME=r0553-shipped`, so it takes the default diskette `Wb13_1.adf`. It is placed as `/home/francesco/aminds-target-images/kernel8-r0553-shipped.img`, with sizes and sha256 in `SHA256SUMS`. The visit's kernels and R0551's shipped image are removed (all rebuildable). R0554's `config` files stay until R0554's freeze.

**Register:**
- **R-SPEED-SPOOKY:** stays OPEN; owner R0555 (his *"Volgio che Spooky Town hirasse la 100% sempre"*). K after: `T_P > B` in 19 of 70 valid windows (it was 43 of 71); `ratio < 100` in 22 of 72 windows (it was 44).
- **New, R-COLL-BOARD (G4-1):** the collision walk's host gain (−36.5 % of the replay on *Capricorn One*'s heavy phase) did not appear on the board (−4.5 % of `D_1` at t = 185-200). Owner: R0555's Gate 0, which measures Denise's split on the board.
- **R-CORES-INSTR, R-CORES-NOLTO:** their triggers stand; R0555's Gate 0 reads them.
