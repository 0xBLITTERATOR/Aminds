# R0553 Gate 4 — the reading of the sitting of 2026-11-08 (rows 1-7 of the one sitting R0553 + R0554)

**Read by** the session (Opus 5.5). The board work was Francesco's alone; the session read the captures.

**Run sheet:** `tests/target/run_sheet_r0553_r0554_it.md`. **Images:** from `22ca2498`, listed in `tests/target/r0553_images.txt`.

**The card:**
- `config.txt` = R0554's (1080p50, `scaling_kernel=8`);
- firmware of 6 October (his "SI").

**Captures** (`tests/target/sitting_2026-11-08/`, sha256 in `captures.sha256`):
- the two K boots (rows 2-3);
- the four F boots (rows 4-7).
- Row 1 (the probe) is R0554's.
- **Rows 8-10 (H, the board Oracle) were not run** (his "No").

**His words** (verbatim, `statement_words_verbatim.txt`):
- firmware: "SI";
- *Spooky Town*: "NO, ci sono crepittii e sdisturbi in corrispondeza di ratio diversa da 100.";
- the other three titles: as usual, "SI", and the tearing gone on each, "SI";
- sharp as with C: "SI";
- stutter, flashes, lag: "NO";
- rows 8-10: "No".

## Rows 2-3, the K images (A1.5 item 8)

**The reader** is R0552's `k_spooky_reading.py`, with R0542's validity rule, unchanged.
- The output is `rule_k_spooky.out` and `rule_k_capricorn.out`.
- The "before" for *Capricorn One* is R0542 (c)'s `c1-k-capricorn.log`, read by the same tool (`rule_k_capricorn_r0542c1.out`).
- Recorded, not judged.

***Spooky Town*, inside the demo (t = 15-365), on the basis R0552 §6 used:**

| | before (R0552 K1, 2026-11-07) | after (R0553) |
|---|---|---|
| valid windows | 71 | 70 |
| windows with `D_1 > B` (Denise over a line) | **30** | **0** |
| largest `D_1` | 110,004 (114.1 % of B, t = 80) | **91,979 (95.4 %, t = 145)** |
| windows with `T_P > B` | 43 | **19** |
| largest `T_P` | 112,970 (117.1 %) | 102,149 (105.9 %, t = 40) |

**What it says.**
- **The sprite stretches are gone.** At t = 65-95, `D_1` falls from 105-110 k to 41-48 k (−57 % to −61 %), close to the host's −61.6 %. The same holds at t = 120, 170-180 and 355-380.
- **Denise is never over a line any more.**
- **What remains late is core 0 waiting for Denise** (`W_P` / `T_P` 16-23 %), in 19 windows where `D_1` is 85-92 k: t = 35-40, 145-150, 190-195, 225-235 and 300-345.
  - In those windows `D_1` fell only 6-8 %. They are not sprite stretches, so A1 does not act there; only the collision walk does.
  - There `T_P ≈ D_1 + 9-10 k`: core 0's line is Denise's replay plus the hand-off.
  - So `T_P <= B` needs `D_1` below about 86-87 k there [inferred from the rows].

**R-SPEED-SPOOKY stays OPEN.** Its rule (A1.6) needs `T_P <= B` in every valid window, and 19 windows fail it.

***Capricorn One*,** the heavy phase t = 185-200 (4 valid windows; the "before" is R0542 (c) c1):
- mean `D_1` falls from 47,039 to 44,909 (**−4.5 %**);
- `T_P` goes from 79,818 to 79,320;
- at t = 205-215 `D_1` is equal, within 1 %;
- in the non-valid windows (the machine paced, not late) `D_1` falls 10-15 %.

**Finding G4-1: the host predicted −36.5 % of the replay time on *Capricorn One*'s heavy phase** (A1.3, `proto_table3.out`), mostly from the collision walk. **The board reads −4.5 % at t = 185-200.**
- Its cause is not known. Candidates:
  - the board compiler or flags (LTO, `-mgeneral-regs-only`) already making the 16-step loop cheap;
  - the host's "heavy" window not being the board's;
  - the collision share on the A72 being smaller than on the host.
- It changes no output: the Oracle is exact.
- **Owner:** the next Denise release's Gate 0, which must measure the collision cost on the board before counting on it.

## Rows 4-7, the shipped image (F)

**Every F capture is clean:**
- no `FATAL` or `WARNING`;
- `throttled=0x00000000` on every status line (76 lines on *Spooky Town*);
- `fmis`, `fskip`, `late`, `early`, `mix`, `fancbad` and `fstall` all 0 at the end;
- the flip anchored (`period_us=19999`).

On *State of the Art*, *Capricorn One* and *Workbench 1.3*:
- `ratio=100` in every window;
- his statement: as usual, the tearing gone.

***Spooky Town* (row 7), `ratio` per 5 s window up to t = 360:**

| | before (`spooky-town-f`, the shipped configuration on R0551's machine, built for the Spooky research; `spooky_f.log`, 2026-11-07) | after (R0553) |
|---|---|---|
| windows with `ratio < 100` | 44 of 72 | **22 of 72** |
| lowest `ratio` | 84 | **94** |

The low windows are t = 30-40, 140-150, 185-195, 225-235 and 300-345: the same windows where K reads `T_P > B`. **His statement matches the capture:** "crepittii e sdisturbi in corrispondeza di ratio diversa da 100". The governor's catch-up after a slow stretch (`ratio` 102-136) is the other half of what he hears.

## Rows 8-10, the board Oracle (A1.5 item 8)

His words: *"Ok ho completato da 8 a 10."*

The captures (2-4 MB each) are not committed; their sha256 is in `captures_h_not_committed.sha256`. They show no `FATAL` and no `WARNING`.

**The reader:** `tools/board_compare_exit.sh`, with `build-r0553-cmp`'s `refexport_new` and `oracle`, built from the images' commit `22ca2498` (its `--version` is the images' identity). The outputs are `r0553_h_<title>.cmp.out`.

| title | result |
|---|---|
| *Capricorn One* | **PASS over 15,355 fields**: 15,355 lines equal, 1 not compared (the cut tail at power-off) |
| *Workbench 1.3* | **PASS over 15,668 fields** |
| *Spooky Town* | **PASS over 31,964 fields**, the title R0553 is for |

So the board equals the host, field for field, on the amended Denise. With the host Oracle at epsilon = 0 against the Frozen Reference (Gate 3), the board is exact.

## Gate 4's outcome

**PASS.** A1.5 item 8 is met:
- the K reading before and after, recorded;
- the shipped image read, with his statement: the acceptance titles as usual, the tearing gone, no stutter, flashes or lag, as sharp as variant C;
- the board Oracle PASS on three titles.

**What stays open is not a regression.** *Spooky Town*'s remaining late windows have halved: 22 windows with `ratio < 100`, against 44 before. R-SPEED-SPOOKY stays open with R0555 as its owner, by his words *"Volgio che Spooky Town hirasse la 100% sempre"*. G4-1 goes to R0555's Gate 0.

## The decision this put to him (answered)

**What comes next for *Spooky Town*:** his answer, *"2. Volgio che Spooky Town hirasse la 100% sempre"*, opened R0555.
   - The remaining late windows are Denise's playfield and collision work, not sprites.
   - That is what his Q2 (a) reserved for after this reading: *SIMD Paths*' own objective, NEON in Denise's planar-to-pixel, where the R0553 Gate 0 measured 15-27 % of the replay.
   - It needs a Gate 0 on these windows, with the collision cost measured on the board (G4-1).
