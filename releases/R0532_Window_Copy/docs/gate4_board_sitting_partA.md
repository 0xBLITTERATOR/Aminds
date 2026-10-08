# R0532 - Gate 4: the sitting's Part A (2026-10-08)

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`, the session's model). Performed by Francesco on the physical Raspberry Pi 4: *State of the Art* from power-on, 2 minutes each, `r0528-bench` (A1, control) then `r0532-bench` (A2). Run sheet: `NEXT_BENCH_SITTING.md` section 000000000.

## Provenance

- A1 `r0528-bench`: built at `d5420e39` (R0528 Gate 3), 891,420 bytes, sha256 `e67a2ebc...`; banner read in the capture.
- A2 `r0532-bench`: built at `e5b3c7bd` (R0532 Gate 3), 892,212 bytes, sha256 `46a81f09...`; banner read in the capture.
- `git diff --stat d5420e39 e5b3c7bd -- src include`: R0532's eleven files plus R0531's `src/machine/am_drive.c` (`span_inside_run`, the write-run predicate; *State of the Art* plays with `wt_commits=0`, so the predicate's changed clause is not reached, [inferred from the counters]).
- **Capture loss.** `logs/r0532_A2.log` (26,796 bytes) was overwritten at 13:56 by an empty picocom session (608 bytes). The session had parsed it at about 13:55; the parsed figures are kept verbatim in `logs/r0532_A2_recovered.txt` and in the table below. Lost: the `aw:`, `fifo_empty_drains`, `pres_inline`, `pres_peak` and `max_drain_gap_us` fields after t=10s.

## The reading

`ratio` at the same `t=` (A1 / A2), 33 common status lines:

| t (s) | 10 | 30 | 60 | 90 | 120 | 150 | 165 |
|---|---|---|---|---|---|---|---|
| A1 `r0528-bench` | 84 | 82 | 91 | 74 | 75 | 75 | 76 |
| A2 `r0532-bench` | 81 | 79 | 89 | 73 | 74 | 74 | 74 |

- **Mean A2 - A1: -1.76 points**; steady state (t >= 65 s): **-1.52 points**. A2 is lower at every t but t=5 (both 99).
- **Run-to-run spread of the control**: A1 against `logs/r0528_P2.log` (the same kernel, 2026-10-07): equal at every common t but one (t=145: 75 against 74). The spread is at most 1 point at one t and 0 elsewhere.
- `max_step_cck` and `late` equal at every t in both runs (the model's work is the same); `pres_inline=0` in A1 and in A2's surviving line; `throttled=0x0`; A2 ran warmer (37.0 against 31.1 degrees C at t=10).

## The verdict, by the rule written before the sitting (spec section 9)

The spec says: "A `ratio` below `r0528-bench`'s by one point or more ... **returns to Gate 3**", and that if the result is not above the control, "the next remedy is the unaligned 8-byte form (A1 Alternative 6) ... registered as **R-MEMCPY-UNALIGNED**". **A2 is 1.5 to 1.8 points below A1: R0532 returns to Gate 3.** R-PRES-COPY stays open. Part B (R0531) is unaffected and goes ahead.

## What the shipped images show (read from the two ELFs after the sitting)

1. **Denise's three row copies were byte loops in r0528 as well, and they still are.** The offsets inside `am_denise_t` are `den_line` 542, `den_code` 4,190 and `den_spr` 6,014. The ring rows start at 8,328, 3,672 bytes apart, with `colour` at +16, `code` at +1,840 and `spr` at +2,752 (from the compiler on this tree, AAPCS64). Destination minus source is 7,802, 5,978 and 5,066 for the three copies: **2 modulo 4 in every case**. In r0528 the inline 16-byte `ldp`/`stp` loops (A1 Context 5, spec 1.7) sit behind a test that both pointers are 16-aligned. That test can never pass, so the inline byte loop runs instead, at 5 instructions a byte (`am_denise_replay.isra.0`, r0528 `0xa65d0`, `0xa6634`, `0xa6658`). In r0532 the tiered `memcpy` takes its byte path, at 6 instructions a byte (`memcpy.isra.0+0x32c`). That is **3,648 bytes a line**. A1 Context 5 and spec 1.7 stated that the r0528 image copied these rows with 16-byte loops. That code exists, but it never runs.
2. **The log's copy took the 4-byte tier.** `g_pres_log` is at `0x17d000`, rows are 1,848 bytes apart and `colour` is at +20. `g_machine.lto_priv.0` is at `0x2740a8`, Denise sits at +1,324,496, and the Denise ring row's `colour` is at +8,344. With the window's +516, the destination is 0 modulo 8 and the source 4 modulo 8. That puts the copy in the 4-byte tier: 320 words, 5 instructions a word, where r0528 copied 1,816 bytes at 5 instructions a byte.
3. **Estimate per line [inferred, instruction count, not cycles]:** the log saves about 7,500 instructions and Denise adds about 3,600, a net saving of about 3,900. That predicts roughly +1 point, not -1.5.
4. **LTO regenerated code that R0532 did not touch.** 137 of the 1,123 68000 handlers differ between the two images, with no change in their source. For example, `handle_not_w_ai` now builds a stack frame on its fast path, and `am_cpu_raise_address_error` is no longer a tail call. Every hot function also moved. This is the phenomenon R0460 measured: same-source images 6.3 % apart, carried by branch mispredictions (`releases/R0460_Image_Layout_Policy/docs/gate4_sitting_result.md`, sections 3 and 5). **How the -1.5 points split between the copies and the image's layout state is UNDETERMINED.** `ratio` alone cannot separate them, and this sitting had no PMU reading.
5. **The largest cost in sight is Denise's own copies.** At about 18,000 instructions a line, about twice what the log copy cost, they are worth roughly 5 points [inferred] if made 16-aligned or word-wise. This has been true since R0526 and was masked by the claim in item 1.

## The picture

Francesco: "Tendenzialmente nessun nuovo artefatto, forse un aumento delle linee orizzontali in alcune parti della scena (tendenzialmente quelle con testo e ad esempio quella finale della ballerina su sfondo bianco)." T-PICT-W proves on the host that every row the sink reads carries the same content as HEAD, with every slot poisoned beforehand (0 differing flips on all three titles). So missing or stale content inside the window is excluded as a cause. A presentation-timing effect (tearing) that grows when the run is slower is the candidate [hypothesis, not read: the `aw:` fields after t=10s were lost with the capture]. It is to be watched again at the next sitting.

## What follows (Gate 3, return)

The next remedy goes to Francesco as ADR-0072 Amendment A2, since A1.D4 (the tiered form) is ratified. Its candidates are:
- (i) the pre-declared unaligned 8-byte form (R-MEMCPY-UNALIGNED), which needs its Arm ARM citations;
- (ii) 16-byte alignment of Denise's and the log's row buffers, which keeps A1.D4 and depends on no `SCTLR_EL1` bit;
- (iii) the PMU (`INST_RETIRED`, `BR_MIS_PRED`, R0460's instrument) on the bench status line, so that the next sitting can separate a copy's cost from the image's layout state.

## Addendum: Part B (R0531's repeat) exercised this release's `memcpy`

`r0531-bench` was built at `e5b3c7bd` and so carries the tiered `memcpy` and the window. Its write session (26 track writes through FatFs and `am_storage_writeback`, `wt_failures=0`) left the card's diskette consistent: walker `dirs=33 errors=0`, `gen` 26 equal to the host's, a second boot with no write and an unchanged hash (`releases/R0531_Lost_Sector/docs/gate4_board_sitting.md`). That covers the purpose of this release's spec section 9 Part 4 (the storage path through the new `memcpy` on the board). It does not change the Part A verdict.
