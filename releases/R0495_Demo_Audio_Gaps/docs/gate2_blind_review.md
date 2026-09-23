# R0495 — blind Gate 2 of ADR-0036 Amendment A2

Every finding is verified at source by the session before it is applied
(DTP-3/4/5/6); the errata are marked *[E-n]* in the ratified A2 text.

## Attempt 1 — A2 as drafted (2026-09-23, blind Opus 5, `gate-architecture-review`) — FAIL

Verdict: FAIL on the amendment's supporting text and its Gate 0 record; the
core finding (A2.1, the unit) endorsed. The ratification arrived while the
review ran; the reviewer converted its conditions to errata on the
ratified text, R0495's record and R0496's Gate 3 annotations — the
disposition A2's status line had promised. Model: Opus 5, no fallback.

| # | finding | verified by the session | applied |
|---|---|---|---|
| B-1 | `include/blitter.h:49` cited for `BLIT_NASTY_CPU_STEAL_CYCLE_COUNT 3`; at `975a167c` that line is a declaration, the macro is `include/custom.h:49` | fetched both files at the tag; the session's own earlier grep had read the macro out of a loop over `custom.h` and misattributed it | E-1: both citations corrected |
| B-2 | "its next available memory slot" read as "not its next even slot" against its own paragraph | node012B re-read: "do not match perfectly with the allocation of even cycles … its next available memory slot" | E-2: withdrawn as a ground in A2.1 and the record §4 |
| B-3 | "V1: 1,967 CCK against 1,655" counts the 243 CCK handler the miss caused; the loop's last body instruction begins at +1,661, the store would land ≈ +1,690 — a 0–40 CCK deficit inside the model's event-accuracy class | `istream_v1_7581.txt`: `$45E6` at 537087046 (+1,661), handler `$4C10`–`$4C3A` 243 CCK over 9 instructions, `$45EA` at +1,967 | E-B3: A2.3's V1 paragraph rewritten — V1 not rejected on the number; the grounds are the source's "one cycle" and Francesco's A500 |
| B-4 | A2.3 amends ADR-0015 D4 unnamed; never weighs "the 68000 uses only the even-numbered memory access cycles" / Figure 6-10; "smallest reading" circular; V1 mis-described; WinUAE enlisted where the primary speaks | ADR-0015 `:228–230` read; node012B's sentence and Figure 6-10 in the fetched text; V1's definition in the record §5 | E-B4: A2.3 rewritten with F-6 quoted, convention **C-BL22** (D10 row, owner, trigger), ADR-0015 D4 amendment note, V1 restated, WinUAE confined to A2.1; the ratification's scope stated in A2.4 |
| B-5 | four behaviours left to Gate 3: release below the pause gate; count holds at a closed slot; open test before release; the NULL-storage posture | R0496 spec §4 and `blt_tick` read | E-B5: clauses (i)–(iii) lifted into D7-A2.2, (iv) decided there |
| C-1 | 270 bus cycles → 273; "8 CCK every one" → 7.0–12.0, mean 8.4; 2,255 is the window, not a product | Python pass over `istream_3805.txt`: n = 112, cost 2,288, cyc 273 | E-C1 in A2.1 and the record §3 |
| C-2 | "4 CCK … 5 on average as the phase moves" → a constant 5 (3 unsatisfied + the access's 2), parity-independent; V2 measured 1,454/275 | `istream_v2_7581.txt` window 1,454, cyc 275 | E-C2 in A2.3, R0496 spec §1/§4 |
| C-3 | the variants "restated in the release document" were not; the V1/V2 experiment not reproducible from the repository | R0495 document read | E-C3: `evidence/variant_v1.patch`, `variant_v2.patch` against `a2e57586` |
| C-4 | C-BL2 rows in `CUSTOM_CHIPSET_MILESTONE_STATE.md:633`, `HISTORICAL_BOOT_MILESTONE_STATE.md:234`, D10; H-3 in `CORRECTNESS_CAMPAIGN_STATE.md:348` still state the old rule | grep for both spellings | E-C4: replacement text carried in A2.2 and appended to all four rows |
| C-5 | no corpus-wide sweep; Figure 6-10 not transcribed | — | E-C5: all 745 nodes mirrored to `/home/francesco/ahrm_adcd21/` (outside the repo), swept; record §4a with per-node dispositions; Figure 6-10 weighed in A2.3 |
| C-6 | three shipped comments state the removed bound (`am_bus.c` ~308, `am_chipset.h` ~2987, ~3110–3121) | read; also `blt_tick`'s block items 3–4 | E-C6: all replaced, plus the block comment |
| C-7 | "one flag clear" undercounts the uncontended-path cost: the odd-slot predicate read and the `waits++` setter call | `am_bus.c` read | E-C7 in A2.5 and R0496 spec §6 |
| M-1 | baseline `I` lines missing from `tick_traces.md` | `wtrace_3804.txt` | added |
| M-2 | the blitter's own side unmeasured | `bltprobe` re-run on the merged code | R0496 `docs/gate4_blit_spans_3804_3805.md`: the copy ends at vpos 280–281 (was 220–222), 20 lines before the next BLTSIZE |
| M-3 | "the count the code needs on any 68000" is the model's own | — | record §4 |
| M-4 | "Not shipped: the fix is the next release" stale in A2 and R0495's document | — | corrected |

**Not applied:** nothing. One reviewer statement corrected in passing: V2's
bus-cycle count over the 7581 window is 275 (the session's pass), the
review wrote 278; the rate is 5.3 either way.

Errata committed 2026-09-23; a confirming attempt 2 follows.
