# R0554 Gate 4 — the reading (2026-11-08)

**His reading of the three variants** (A4.1), his words: *"Sì, provate, C migliore"*, *"Tutto ok"*.

**At the one sitting of R0553 and R0554**, the card held R0554's `config.txt`. The run sheet is R0553's `tests/target/run_sheet_r0553_r0554_it.md`; his words are in R0553's `tests/target/sitting_2026-11-08/statement_words_verbatim.txt`:
- firmware of 6 October: "SI";
- sharp as with C: "SI";
- stutter, flashes, lag: "NO";
- the three acceptance titles as usual, the tearing gone: "SI".

## R-PROBE-FWREV (his R3 (a)), row 1

**Capture:** `tests/target/sitting_2026-11-08/r0554_p_probe.log`, image `r0554-probe-p`, `substrate-probe=on`.
- Its 42 `[SUBSTRATE]` lines, the 15 digests and the words d8-fc included, are **identical, line for line**, to R0534's capture (`releases/R0534_Substrate_Probe/tests/target/01-probe.log`). The comparison strips CR and NUL.
- **The stub and the firmware state the probe sees did not change with R0554's `config.txt`.**
- R-PROBE-FWREV is read and does not trigger. Its trigger is retained.

## R-PA-1080-LOG (A4.5 item 6), from R0553's F captures (rows 4-7) at 1080p50

Every F boot shows:
- `[R0550] presented area: 672 x 512`, the granted request, with no `640 x 512` fallback (R-PA-REGRANT stays dormant);
- `[R0546] flip core: anchored period_us=19999`;
- no `WARNING`, `throttled=0x00000000`;
- `fmis`, `late`, `early`, `mix`, `fancbad` and `fstall` all 0.

**Flip counters per posted field, at 1080p50 against R0551's 720p50 captures of 2026-11-05/06** (same titles, same five buffers):

| title | `fdrop` / `fl` (720p → 1080p) | `frep` / `fl` (720p → 1080p) |
|---|---|---|
| *State of the Art* | 2.86 % → 2.94 % | 5.02 % → 4.74 % |
| *Capricorn One* | 1.91 % → 2.11 % | 8.74 % → 9.74 % |
| *Workbench 1.3* | 0.30 % → 0.34 % | 2.13 % → 2.22 % |

The figures are of the same order. The captures ran to different end times, so these are ratios, not counts. **R-PA-1080-LOG closes:** the boot at 1080p50 reads as A4.5 item 6 requires.
