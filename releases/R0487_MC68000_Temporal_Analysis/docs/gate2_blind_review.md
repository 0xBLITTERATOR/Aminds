# R0487 — Gate 2 blind review of the artifact

Independent reviewers (Opus, read-only, adversarial), a fresh one per
attempt; every finding re-verified by the session at the source before being
applied.

## Attempt 1 — verdict FAIL (on revision 1; 74 citations checked; §7.1 re-run and the r+w figures reproduced, then refuted by the trace)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | R0371's corpus called "hardware-derived"; R0371's own erratum: it is MAME-microcode-derived | `R0371…md:111–113` | corrected wherever it appears |
| B-2 | the per-form side-effect split asserted as fact and classified **historical**; ADR-0019 (withdrawn) and R0371 hold the cause undecided — microcode or MAME — and call adopting either fabricated knowledge | `0019:25–29` | reclassed: the frame's visibility historical, *which* effects stand a convention over a MAME-derived corpus |
| B-3 | the bus-cycle count summed the documented `r + w`, which ADR-0015 D5(iii) makes an **upper bound** on the performed cycles; the reviewer re-counted from the bus trace: +10.9 / +3.1 / +7.0 % over-count | `0015:297`, ADR-0014 D5 class P, ADR-0035 X-P16/X-P6 | the instrument rebuilt on `AM_BUS_TRACE_CYCLE` records; every figure re-measured (1/6.11, 1/4.07, 1/47.6 CCK); the likely cause (one tail placement cycle where ADR-0035 D4 says two) handed on |
| B-4 | "514 samples, 5.14 s" — the preserved flat file sums to 5.56 s / 556 samples; `_init` had been dropped silently | `tools/ks_screen_gprof_flat.txt` | the full total stated; `_init` a row |
| B-5 | R-PERF3's disassembly is of t = 315–500 s, not of the 9250–10250 window | `PLATFORM_INPUT_MILESTONE_STATE.md:206` | the new instrument counts register reads directly: 14.4 % of grants in the heaviest phase are custom-register reads (VHPOSR 5.6 %, DMACONR 8.8 %) — "mostly polls" withdrawn |
| B-6 | the release document cited a review file that did not yet exist | `docs/` | this file |

### Measurement findings, all applied

M-1 `last_instruction_timing` is stale across STOP steps (the count survived
only because STOP publishes 4(0/0)) — moot with the trace. M-2 `cpu.stopped`
sampled before the step counted the waking entry as a STOP step — the
definition is now "one CCK, stopped before and after". M-3 §7.3 was not
reproducible from a 60-line excerpt — the complete `gprof -l` output is
preserved and both attribution levels are given (STOP loop 15.6 % line-level,
19.1 % function-level). M-4 the README's source list named ten files as nine
— spelled out.

### Conditions, all applied

C-1 "tightest in the machine except the register file" — R0485 §3's own
same-clock stage edges are as tight; restated. C-2 TAS: eight rows, and
**DS-2** (plain read then plain write, trigger arrived) disclosed. C-3 §9 Q14
contradicted the hand-off to E — restated. C-4 the Amdahl bound labelled host,
the proxy caveat added, the overlap between the 10.5 % group and the STOP
loop stated. C-5 the microsecond figures computed from the measured 4.07 and
6.11 CCK at `AM_TIMING_CCK_HZ_PAL`, cited as a documentation constant.
C-6 the brief's seven stages, all named. C-7 H-7 (the IPL sample point, a
hypothesis) cited and the class qualified. C-8 the Amdahl ceiling, DS-2 and
H-7 added to the classification table. C-9 the copper writes registers, not
chip RAM — corrected. C-10 the hand-off cost's fraction restated (a tenth to a
third), still [E] for Release E. C-11 the source list matched to the body;
"benchmark 1" defined and sourced.

## Attempt 2 — verdict FAIL (on revision 2; 81 citations checked; all three windows re-run and every §7.1/§5.2 figure reproduced; both gprof partitions reproduced; the r+w gap re-derived per opcode)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "benchmark 1's margin needs −13 %" — that is RTF-3's 1.15 %; benchmark 1 is 1.0×, its remaining margin 0–5 % after R0484; the sentence "no CPU-internal parallelism can reach the benchmark" did not follow from the arithmetic | R0485 6.2 (`:299–301`), the state file's benchmark row, DTP §6 | the two criteria separated in the preamble; §6 and C5 restated: the ceiling is above benchmark 1's margin and below RTF-3's, and §§1–5 are what exclude a CPU lever, not the ceiling |
| B-2 | 27 % of clocks attributed to the blitter; `steal_wait` counts ANY Agnus claimant (bitplane, copper, blitter) and "PER-THIEF ATTRIBUTION IS DEFERRED" | `am_bus.h:366` | "Agnus's claimants together" everywhere; odd-slot grid clocks no longer reported as contention (`am_bus.c:583–586`) |
| B-3 | the documented-vs-granted gap handed on as a new question; it is DS-1's level-2 residual (X-P1/8/9/11/15/16, Francesco's scope decision; MOVEM's part is DS-3, a non-prefetch residual — attempt 3 corrected this row), confirmed per opcode by the reviewer | `CORRECTNESS_CAMPAIGN_STATE.md:409`, ADR-0014 D5 class P | §7.1's note cites the residual; nothing opened |

### Conditions, all applied

C-1 the hand-off fraction recomputed from its inputs (2–17 %). C-2 D5(iii)
quoted with its exception. C-3 ADR-0019 quoted verbatim. C-4 ADR-0013 D5's
reopen trigger ("if a prefetch queue is ever modelled") disclosed and its
substance checked against level 1. C-5 the D3 annotation named correctly.
C-6 the source list matched to the body. C-7 the step's line anchors given
per statement. C-8 parity clocks are the grid, not contention — the tables
and prose restated on `steal_wait` alone. C-9 "the demo" scoped to the two
measured phases. C-10 Findings C and E stated for §4 and §6. C-11 the sprite
helpers classified.

## Attempt 3 — verdict FAIL (on revision 3; 98 citations checked; all windows and both gprof partitions reproduced)

### Blocking, confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the attempt-2 repair listed DS-1's residual as X-P1/8/9/11/**12**/15/16 and named MOVEM as a prefetch effect; DS-1's list has no X-P12, and DS-3 says X-P12 is "NOT prefetch" — the MOVEM transfer loop's own word | `CORRECTNESS_CAMPAIGN_STATE.md:409, 411`; ADR-0035 `:31–35` | DS-1's list restored; DS-3 named separately |

### Minors and conditions, all applied

M-1 "27 % of CPU-eligible slots" → 27 % of all clocks (over half of the even
slots). M-2 `steal_wait` counts only while an access is pending — stated as a
lower bound. C-1 the release document's source list matched to the artifact.
C-2 the DTP state file removed from the artifact's list (uncited). C-3 the
ceiling stated in one unit (cost reduction 10.5 %). C-4 "the blitter running
~continuously" replaced by what the figure is (a cost share) with its class.

## Attempt 4 — verdict FAIL (on revision 4; 115 citations checked; all windows and both gprof partitions reproduced)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "the register state at a fault is visible in the Group 0 frame" — the frame carries SSW, access address, IR, PC, SR; the manual is silent on the register file (R0371 F-4); ADR-0011 covers the pushed PC only. What makes the intermediate state observable is the handler reading the register file at exception entry | R0371 `research_side_effect_commit_order.md:92–95, 108–112`; ADR-0011 `:105–112`; ADR-0013 D5 `:296–298` | all four sentences and the classification row rewritten on the correct mechanism and source |
| B-2 | DS-1's list glossed as "taken branches, jumps, RTS/RTE and DBcc" — X-P15 is the reset read gap and X-P16 interrupt entry; RTS/RTE and DBcc carry no DS-1 number | ADR-0035 `:123–127, :136–139, :141–148, :158–163` | each member named with its instruction |

### Minor and conditions, all applied

M-1 the line-level "instruction execution" row is 1.4 % once `settle_debt`
and `am_cpu_set_a7` are placed under its own definition — corrected, with
the adjacent rows. C-1 the two-attribution explanation now covers the
STOP-loop row (`enter_one_cck` inlined into `am_bus_elapse`). C-2 ADR-0011,
`am_timing.h` and `host_profile_after_r0484.md` added to both source lists.
C-3 DTP-3/DTP-4's source (the track's state file, §8) restored.

## Attempt 5 — verdict FAIL (on revision 5; 128 citations checked; all windows reproduced)

### Blocking, confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the line-level "instruction execution" 1.4 % had taken `resolve_cycle` and `path_word_read` samples that sit inlined inside `am_memory_storage_read16` — the DMA engines' accessor (41.4 M engine calls vs 3.0 M CPU cycles); attributed by inlining site the row is 1.1 % at both levels | `ks_screen_gprof_lines.txt`, `am_memory.c`, every caller of `am_memory_storage_read16` | the row, its neighbours and every "1.1–1.4 %" restated to 1.1 % |

### Minors and condition, all applied

M-1 X-P15 is discharged (ADR-0035 D3) and outside every window — no part of
the gap; the members that produce it named. M-2 "the handler" disambiguated:
the guest's exception handler. M-3 the demo's 10.5 % group and the Kickstart
screen's STOP loop are two workloads — the "inside this figure" sentence
withdrawn. C-1 R0371's provenance correction cited to its section and lines.

## Attempt 6 — verdict FAIL (on revision 6; 86 citations checked; all windows reproduced; two new probes run)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | DBcc named inside ADR-0035 D4's taken-control-flow bullet; D4 gives DBcc its own bullet, **X-P10**, "NOT a generic target flush" | `0035:136–139, 158–163` | corrected; X-P10 named among the gap's members |
| B-2 | Finding E's "no CPU-side lever can reach RTF-3's margin" unscoped: on the Kickstart screen the CPU side is 16.7–20.2 % and the STOP-step machinery alone 13.5 % | §7.3's own files | Finding E and C5 restated per workload; RTF-3 recorded as closed at R0444 |

### Minors and conditions, all applied

M-1 the two gprof call counts labelled whole-run. M-2 the access class added
to the instrument and measured: the demo's grants 100 % ARBITRATED, the
Kickstart screen's 53.5 % UNCONDITIONED (ROM) — the bus-cycle description
and the tables carry it. M-3 D3(d) quoted verbatim. M-4 RTF-3's closure and
its busy-guest reading recorded. M-5 "two instruments" → one instrument and
two captures. C-1 the D3 annotation dropped from the source list. C-2 the
Amdahl row declared outside the three-way classification. C-3 the four-plane
window's provenance cited to R0486 §4.

## Attempt 7 — verdict FAIL (on revision 7; 93 citations checked; all windows reproduced including the access class; a region probe confirmed the ROM attribution)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "an UNCONDITIONED access — ROM, slow RAM" — the ratified slow RAM at $C00000 is ARBITRATED ("behind Agnus even though the custom chips cannot use it"); ROM is the only UNCONDITIONED storage window | `am_memory.c:131, :138` | corrected, with the line anchors for each class branch |
| B-2 | the gprof call counts labelled "WHOLE-RUN": `am_machine_step` 135,222,400 = 2 × the window's 67,611,200 steps, `am_bus_cpu_cycle` 2,975,224 = 2 × 1,487,612 — `moncontrol(0)` stops arc recording as well as sampling | `ks_screen_gprof_flat.txt`, `run_cpucnt` | labelled as the window's counts; the mistaken claim withdrawn by name |
| B-3 | "the window contains no clocks (its length is charged, not run)" — the grant loop's clocks are RUN, one `enter_one_cck` each, 55.6 % of the heaviest phase | `am_bus.c:480–485, 504–519, 592–594`; §7.1 | restated: the internal time is charged, the window's clocks are run |
| B-4 | the release document still carried X-P15 as a gap member and no X-P10 | ADR-0035 D3, D4 | the release document's paragraph rewritten |

### Minors and conditions, all applied

M-1 both measurement tables' delimiter rows had one cell too few — every
table's delimiter now matches its header. M-2 the class branches cited at
their own lines (`:493–499`, `:504–505`, `:611`). M-3 the STOP claim
restated as a host-cost claim with the IPL sampling sourced to ADR-0013 D2.
M-4 ADR-0024, R0486 §4 and `CUSTOM_CHIPSET_MILESTONE_STATE.md` added to the
sources. C-1 the two CPU-side shares labelled with their group definitions.
C-2 the 13.5 % printed in §7.3 (13.5 % at both levels). C-3 "exact ordering"
given its own paragraph (5.0).

## Attempt 8 — verdict PASS WITH CONDITIONS (on revision 8; 188 citations checked; all windows and both gprof partitions reproduced; all fifteen tables well-formed)

B-1 the benchmark margin was carried as the host projection (0–5 %, [E])
when the board had just read **98** in the artifact's own window
(`PLATFORM_INPUT_MILESTONE_STATE.md:215`, committed one minute before
revision 8) — restated as 2 % [M, board] in the preamble, §6 and C5.
M-1 "matching" replaced: 2 × 1,487,612 vs 1,487,608, four per pass,
unexplained and said so. M-2 the memory-accessor rows' by-inlining-site
split stated beside the attribution rule. M-3 the four-plane phase reads
100 on the board — the sentence no longer calls it "below real time".
M-4 "13.5 % of host time". C-1 the release document's source list matched to
the artifact's.

**Revision 9 is frozen.**
