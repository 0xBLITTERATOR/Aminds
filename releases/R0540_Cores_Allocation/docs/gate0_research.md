# R0540 Components on Cores - Gate 0 research record (2026-10-10)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy rules 10, 11 and 13). **Escalation decision, stated once (rule 10) and with its reason (rule 14): Gates 2 and 3 escalate to Opus; Gates 0, 1, 4 and 5 stay on Sonnet; Fable (`gate-deep-investigation`) only for a named Gate 3/4 finding** (section 13). Research only: no `src/`, `include/`, `tests/`, `tools/`, `CMakeLists.txt` change; no ADR text; `reference/` untouched; nothing committed; nothing run on the board; no firmware, ROM or ADF byte anywhere. What was run, in a scratch directory outside the repository: a host compile of three headers for `sizeof`, a cross-compile of `am_denise.c` with `-fstack-usage` (section 7.2), two `pdfminer` extractions of DDI 0487 pages (section 1), and one small table search (section 4.4, committed as `docs/sources/class_table_search.py` with its output). No fallback was observed.

**Grades.** **[read]** the cited source, repository line or board capture carries the claim. **[computed]** arithmetic or a scratch run on [read] values, reproducible from the record. **[inferred]** derived from [read] facts by a stated step. **[hypothesis]** rests on something not observed. **[proposal]** a design choice offered to Francesco, not a finding.

---

## 0. Answers in one line each

| # | question (the state file's Gate 0 to-do) | answer | grade |
|---|---|---|---|
| 1 | The allocation | **Denise's replay on core 1 first; everything else stays on core 0; cores 2 and 3 stay in the idle loop.** Denise is 35.7-43.7 % of the board's line (R0537) and the only movable piece that is large: on *Capricorn One* t=195 s moving Denise takes the serial line `S` = 125,938 cycles to a predicted 81,308 (`G` 1.549); presentation is the next piece (about 4.1 k), Paula's output and the HAL halves together about 0.8 k. The barrier is not the constraint: each extra worker costs 80-120 cycles (R0536). Next placements are chosen by the first release's write-side reading, not decided now. | [read] sizes; [computed] prediction; [proposal] |
| 2 | The tripwire's control and reading | The control is **the same image's serial class**: fields alternate by a balanced table between **S** (Denise's replay inline on core 0, as today) and **P** (on core 1). A balanced period-16 table exists (224 of them; R0536's mod-8 property cannot hold for two classes, section 4.4). T is **busy cycles per line**, and the mixed table keeps the machine below real time (S share >= 34 %), so no pacing hides it. Reading proposed: **the 5-second window mean of class P's busy `T` for each window `t` = 185, 190, 195, 200 of *Capricorn One*, on two boots, each <= 96,450 with `throttled` = 0**; median, p95 and worst field of `T`, the write side and the busy `x_d` recorded; a p95 above the bar goes to Francesco as a flag, not a stop. Prediction declared beforehand: 76-81 k. | [read]; [computed]; [proposal] |
| 3 | E-LPROF | **Delete it whole in the Denise-on-core release** (four macro invocations in `src/machine/am_bus.c`, `include/aminds/am_line_profile.h`, `smp_lprof.*`, the option, the amended rules of ADR-0076/0077 restored), not keep it. Its `D` stamp measures a function that no longer runs on core 0 in class P; its question is answered by direct measurement. | [read]; [proposal] |
| 4 | R-GNG-REFSTALE | The stale reading is `ratio` 95 from **`r0496-bench`** (2026-09-24), which **predates the Reference's own machine** (R0506, `8aa205e5`, 2026-10-01). A Reference board image is **commit `40be259d` (machine tree identical to `8aa205e5`) plus the two patches of `reference/corrections/`**, built in a scratch worktree. **`r0472-ref` is not the Reference** (it is after R0517). Limits stated: that HAL prints `ratio` only (no `pmu:`), and where the Reference reads >= 100 the governor caps it, so its capacity there is a floor, not a number. | [read]; [computed] |
| 5 | R-SMP-ASYNC, -STACKSIZE, R-PROBE-L2CTL, R-SMP-MAPCOUPLE | **ASYNC** does not fire in R0541 if the worker is woken by the monitor and no interrupt is unmasked; it stays the trigger of the first release that unmasks one. **STACKSIZE derived:** the replay's worst static chain is about 304 bytes (`am_denise_replay` 96 + `den_replay_range` 176 + `den_apply_entry`/`am_denise_reset` 16 + 16 + leaf `memcpy`/`memset` 0), so 16 KiB holds about 54x; the release prints the stack's high-water mark. **L2CTL**: `ACTLR_EL2` = 0, so `L2ECTLR_EL1`/`L2ACTLR_EL1` are **not readable from EL1**; they are configuration, not counters, and no decision depends on them; narrow to trigger-only. **MAPCOUPLE**: no `mmu.c` edit is needed; the weight extends to the shared machine memory. | [read]; [computed]; [inferred] |
| 6 | G-GIC | **Not built in this milestone unless a placement needs an interrupt; none of the first placements does.** Denise's worker is woken by the monitor (R0536's mechanism). R0510-B's "timer interrupt **or the cores**" is the second alternative: a presentation core polling the 54 MHz counter flips without a GIC. Trigger retained. | [read]; [inferred] |
| 7 | R-IC-PORTCORE's new ADR | **Not needed by this allocation**: the input port, the disk unit and the HAL halves stay on core 0. The ADR (an observation change: which push is seen at which boundary) is owed by the release that places them, and I recommend no such release unless a measurement asks. | [proposal] |
| 8 | R-SMP-PREFETCH (optional) | On this firmware `CPUECTLR_EL1` = `0x40`: the **L2 instruction-fetch prefetch distance is 0 (reset 3) and the L2 load prefetch distance is 16 requests (reset 22)**. Restoring them is an EL2 write whose trap behaviour is unobserved (R-PROBE-TRAP's residue), so a one-image comparison needs a write-back probe first. Offered; recommended **not scheduled unless the tripwire reading lands near the bar or Francesco wants it**. | [read]; [proposal] |
| 9 | The board-benchmark protocol | Three sittings, all Francesco's: **(a) R0540: Reference against the shipped image**, six boots, order `R F F R R F`, three titles, with the R0539 validity rules; **(b) R0541: a hash-image sitting** (the board's hash stream equals the host's with Denise on core 1, the refusal of ADR-0078 D2 lifted) **and (c) R0541: the tripwire sitting** (K image, *Capricorn One* to `t`=205 s twice, *State of the Art* once). Pass rules declared beforehand (section 11). | [proposal] |
| 10 | What R0540 delivers | **ADR-0079 (the allocation and the cores schedule's contract), the Reference baseline (a recipe, a rule script, Francesco's sitting), and the register dispositions. No `src/` change.** Denise on core 1 is **R0541**; the next placement is chosen by R0541's reading. | [proposal] |
| 11 | ADRs | **ADR-0079** now. **ADR-0080** at R0541's Gate 1 (the mechanism: queue, row ring, collisions, the control, the tripwire's reading). A third only if the HAL halves or presentation are placed. | [proposal] |
| 12 | Model | Gates 2-3 on Opus (section 13): ADR-0079 decides the first cross-core ownership of machine state and the first C code on a secondary, which rule 13 calls genuinely new architecture. | rule 13 |
| 13 | Questions | Q1-Q11 (section 15). | |

---

## 1. Method, and the two families of the protocol (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`)

The sources are the project's own ratified records, its committed captures, the committed DDI 0487 / Cortex-A72 TRM excerpts of R0533-R0539, and two new DDI 0487 M.d extractions (below). **No second Arm document was consulted**; the A72 TRM PDF is not on this host (only its committed excerpts), the RPi firmware stub was not re-read (ADR-0073's pin and R0535's `verify_stub_fc0e73c_r0535.sh` stand). The ADR-0073 source list was not widened. WinUAE and vAmiga were not used.

**New excerpts (docs/sources/, checked by `verify_quotes.sh`):**
- `ddi0487_md_d14_1_pmu_event_numbers.txt` - D14.1, the common-event numbers 0x0009-0x0023 (printed D14-7994). The extractor flattens the table into three columns; the pairing 0x0015 `L1D_CACHE_WB`, 0x0016 `L2D_CACHE`, 0x0017 `L2D_CACHE_REFILL`, 0x0018 `L2D_CACHE_WB`, 0x0019 `BUS_ACCESS` is by order (19 numbers, 19 mnemonics, 19 descriptions) and is graded [inferred]; it agrees with the numbers the project already uses.
- `ddi0487_md_d24_5_4_pmceid0_el0.txt` - D24.5.4: "ID[n] corresponds to Common event n." and "The Common event is implemented."
- `stack_usage_denise.sh` and its recorded output `stack_usage_denise.out` (not a quotation: a derivation, reproducible by one command, writing nothing under the repository).

**Family A (completeness): every name was searched across the repository, not by directory presumption.**

| searched name | where | disposition |
|---|---|---|
| `den_defer`, `am_bus_den_defer`, `den_wait`, `den_pending`, `bus_den_process`, `bus_den_hand_over` | `src/`, `include/`, `tests/`, `releases/R05[1-3]*` | **read**: the host schedule replays at hand-over (`am_bus.c:1274`); the deferred schedule queues and replays in `am_bus_den_wait` on the same core; it refuses a logged machine (`am_bus.c:1308`, R-PRES-DEFER); its callers are host tests (R-BAR-RING2). Consequence: the board's machine (logged since R0528) cannot use it as it stands (section 3.3) |
| `AM_LPROF_*`, `E-LPROF`, `R-LPROF-*`, `AMINDS_LINE_PROFILE` | `src/machine/am_bus.c`, `include/aminds/`, `src/hal/rpi4/`, `tests/`, ADR-0076/0077, state files | **read**: four invocations (`DEN_BEGIN/END` in `bus_den_process`, `PAULA_BEGIN/END` in `bus_pa_through`), one header; the presentation and drain spans are HAL wrappers (ADR-0076 D3.3), not E-LPROF macros (section 5) |
| `ACTLR_EL2`, `L2ECTLR`, `L2ACTLR`, `CPUECTLR`, `l2ctlr=`, `actlr=` | `releases/R053[3-6]*/docs/sources`, R0534's capture, ADR-0073/0077/0078 | **read** (section 7.3, 10) |
| `pmceid0`, `PMCEID`, `AM_PMU_EV_*` | `src/hal/rpi4/`, every committed capture | **read**: the board prints `pmceid0=0x7FFF0F3F` (R0460 captures, e.g. `releases/R0460_Image_Layout_Policy/tests/target/01-boot1_c0-rpo.log:61`); the project's `l1d` field is event 0x03 `L1D_CACHE_REFILL`, **not** 0x04 (`am_pmu_rpi4.h:42`) |
| `max_step_cck`, lines closed by a step | R0536 G0 2.2, ADR-0072, R0537's four captures | **read**: 45,210 CCK (*State of the Art*), 180, 182; about 199 lines [inferred]; ADR-0072's frozen test closes 585 lines |
| `throttled`, `ratio`, `pmu:`, `late` in the Reference-era HAL | `git grep` at `40be259d` | **read**: `ratio`, `throttled`, `max_step_cck` present; **no `pmu:` field** (section 6) |
| the Reference's board readings | `DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md:47`, `PLATFORM_INPUT_MILESTONE_STATE.md:273`, R0510's reading, R0538 R7, `NEXT_BENCH_SITTING.md:792` | **read**: 95 (`r0496-bench`, 2026-09-24, *Capricorn One*'s heavy phase, pre-R0506); 99-102 (R0510-A, 2026-10-02, *State of the Art*, Reference machine, capture not committed); `r0472-ref` = after R0517 |
| the register rows whose trigger is "its Gate 0" | `COMPONENTS_ON_CORES_MILESTONE_STATE.md` | **read**, dispositions in section 14 (23 rows) |
| `daifclr`, `daifset` | `src/hal/rpi4` | 0 hits at R0539's sweep; unchanged (no interrupt is unmasked on any core) |

**Not read in full, with the reason (A-ii).** The A72 TRM beyond the committed excerpts (PDF not on the host; nothing new is claimed from it; the PMU-event implementation claim rests on the board's own `pmceid0` and the architecture's definition); the GIC-400 manual and GICv2 specification (G-GIC is not built here, section 8); the BCM2711 peripherals document (no peripheral is touched); DDI 0487 beyond the two new cuts; `reference/`'s sources (not read: the Reference is identified by tree equality and hashes, section 6).

**Family B (source weighting): where two statements could be set against each other.**

| claim | candidates | which governs, and why |
|---|---|---|
| what "the Frozen Reference's board line" is | (a) `ratio` 95 (R0499-OQ1; R0538 R7 used it as context); (b) the `r0472-ref` image of `NEXT_BENCH_SITTING.md:792`; (c) R0510-A's 99-102; (d) a build of `40be259d` with the corrections | **(d) governs what is owed** (the tree named by `reference/README.md`, equal by `git diff` to the commit the Reference names). (a) is a reading of an older machine (the 68000's slot rule changed at R0506, `8aa205e5`'s own message), (b) is after R0517's line loop (+2.3 % solo, ADR-0066's row), (c) is the right machine on another title and is capped by the governor. Each is context, none is the baseline |
| whether a full queue is a wait or a failure | (a) ADR-0072 Alternatives 3: a terminal full log "is the shape *Components on Cores* must choose in place of E-PRES-FULL"; (b) ADR-0066 D2: "the record queue's depth must cover a maximal step's line ends, or records without entries must be compact"; (c) Manifest 17.3: "No cross-core wait inside a line." | the three are **about different objects and do not decide this question**: (a) is about the presentation log, (b) a sizing constraint that no depth can meet for a legal program (a maximal blit closes at least 577 records), (c) forbids a wait *inside* a line. Whether a wait at a **line boundary** (the start of the next record) is a barrier-class wait is a reading of 17.3 that is Francesco's: Q3 |
| whether `ratio` or `cpl` can show a speedup | (a) the Roadmap's "speedup measured in board units"; (b) ADR-0078 D6.3: "a paced window hides a cost in the governor's wait" | **(b) governs the reading**: a machine faster than real time is held at 100 by the governor, so neither `ratio` nor cycles per field can exceed the bar; T must be read where the machine is behind real time (the mixed-class control, section 4.3) or with the wait excluded |
| which `T` the tripwire reads | (a) R0538's modelled lockstep `T` (`B + X + C + Stall`, window means); (b) ADR-0077 D4 "a line `T`"; (c) a measured core-0 cycles per line | (b) names the bar and defers the statistic to the release's Gate 1; (a) is the model; **(c) is what a running machine can show**; the record proposes the reading and Q4 puts it to Francesco, who settles it in advance of that Gate 1 |

---

## 2. What the measurements say (the inputs, with provenance)

All [read] from committed records unless marked.

| quantity | value | source |
|---|---|---|
| Denise's replay share of the board's line (OFF pooled) | 43.63 / 43.70 % (*State of the Art* boots 1, 2), 35.66 % (*Capricorn One*), 40.38 % (*Workbench 1.3*) | `releases/R0537_Line_Profile/docs/gate4_board_sitting.md:128` |
| `D` per line, line | about 50.4 k of 115.6 k, 37.2 k of 104.5 k, 43.3 k of 107.5 k cycles | same, section 6 |
| `P` / `R` / `H` per line (Paula's output, presentation, host drain) | 423 / 4,126 / 495 (*State of the Art* boot 1); 479 / 3,943 / 650 (*Capricorn One*); 479 / 4,348 / 4,449 (*Workbench 1.3*) | same, `:125` |
| the heaviest phase | *Capricorn One*, `t` = 195 s: `S` 125,938.1, `B̄` 75,521.4, `X̄` 303.8, `C` 234.1, `x_d` max 2,874.5, stall 372.2, **`T` 76,431.5, `G` 1.6477**, bar 1.3057, slack 20,018.5 cycles (26.19 % of `T`) | `releases/R0538_Go_No_Go/docs/gate4_computation_output.txt` R4, R8 |
| the allocation table on that window | g1 (Denise alone) 76,059 / `uT` 81,308 (`G` 1.549); g2 (+ Paula's output) `uT` 80,835 (1.558); g3 (+ presentation) 76,775 (1.640); g4 (+ HAL halves) 76,432 (1.648) | `releases/R0538_Go_No_Go/docs/gate0_research.md` 4.3; ADR-0077 D2 |
| the barrier | round trip 464-517 cycles; `x_d` p50 12-15 ticks (222-278 ns), p99 50-60, max 101-156 (1.9-2.9 us); **each extra worker adds about 80-120 cycles**; `cpl_1 - OFF` 731.4 / 733.0, `cpl_3 - OFF` 856.2 / 912.7; the record read per round 13.75 lines (about 880 B); `ms` = 0, `chk` = 0 over 2,097,152 rounds | `releases/R0536_Barrier_Instrument/docs/gate4_board_sitting.md` sections 4-5 |
| the shipped image | *State of the Art* `ratio` about 76-79, *Capricorn One* heavy phase 75, *Workbench 1.3* 89; tier 1 against the pre-flip image | `releases/R0539_SMP_Flip/docs/gate4_board_sitting.md`; R0538 R2 |
| a step's lines | `max_step_cck` 45,210 (*State of the Art*), 180 (*Capricorn One*), 182 (*Workbench 1.3*): **about 199 lines in one step on the first title, about one on the others** [inferred, 45,210 / 227]; ADR-0072's frozen test closes 585 | R0537 captures; ADR-0072 D5 |
| sizes (host `gcc`, LP64) | `am_den_record_t` 6,680 B; `am_den_row_t` 3,680 B (57.5 cache lines); `am_denise_t` 15,744 B (of which the 2-row ring 7,360 B) | `stack_usage_denise.out` [computed] |
| the model's own margin on g1 | 96,450 - 81,308 = **15,142 cycles a line (18.6 % of the predicted `T`)** for every cost the model does not hold | ADR-0077 D2, arithmetic [computed] |

**Reading.** The Roadmap's order of expectation (Denise 27-33 % on the host, 1.4-1.5x) was low; the board measured 36-44 %. The lockstep model leaves 15-20 k cycles a line for what it does not hold (the write side, a cold or busy beside core, the clock under two busy cores, the L2 under store traffic): that is what the tripwire turns into a measurement.

---

## 3. The allocation (to-do 1) [proposal on [read] sizes]

### 3.1 The candidates and the marginal gain

| component | board cost a line | gain if it leaves core 0 | cost of moving it | verdict |
|---|---|---|---|---|
| **Denise's replay** | 37-50 k (36-44 %) | about 44.6 k on the heaviest phase (`S` 125,938 -> `uT` 81,308) | a cross-core record (880 B read a line), a row return (3,680 B written a line), a collision word at the barrier, the stall `max(0, e + x - C)` | **move first** |
| presentation (`on_line`, `on_frame`) | about 3.9-4.3 k | about 4.1 k (g2 -> g3: 80,835 -> 76,775) | the row would not cross twice if it sits **beside Denise**; the log and frame-buffer writes are ADR-0072's (R-PRES-CORES) | second, chosen by R0541's write-side reading |
| Paula's output | about 0.4-0.5 k | about 0.5 k (g1 -> g2: 81,308 -> 80,835) | her cursor is read by the bus today (`bus_pa_through`, R-PA6) | not worth a core for 0.4 % of a line |
| the HAL halves' host-facing steps | 0.5-0.65 k (4.4 k on *Workbench 1.3*: a drain cadence, not a model cost) | about 0.3 k (g3 -> g4) | input port, disk unit, the log's drain: R-IC-PORTCORE, R-IC-DISKCORE | **not placed** (Q8) |
| the bus process (68000, Copper, Blitter, DMA, drive, CIAs) | 59-75 k | none (Manifest v2.1: serial by nature) | - | stays |

### 3.2 Why Denise first and alone

1. **The size.** Moving Denise alone takes `G` to 1.549 against the bar 1.306 on the heaviest phase (ADR-0077 D2); every other piece adds at most 0.1.
2. **The barrier does not limit the number of workers.** An extra worker costs 80-120 cycles a line pair (R0536); the limit is the stall and the coupling, not the signalling.
3. **A worker that does not wait for the bus.** Denise's replay of line N needs only record N (ADR-0066 D2: "The replay of line N runs after record N has closed"), so it runs beside the bus on line N+1; the dependency is the schedule's single pipelined one (Manifest 17.3).
4. **Smallest correct step (Manifest 6.5).** One placement, one queue, one return path, one control. Moving presentation with Denise is a better design if the row return proves expensive (the row never leaves core 1), but it needs ADR-0072's log, the audio sink and the frame buffer on core 1 at once (R-PRES-CORES, R-PRES-FULL); the first release's own write-side measurement decides whether that is worth a second release.

**Proposal:** R0541 places Denise's replay on core 1 (`g1`); presentation, Paula's output, the HAL halves and the bus process stay on core 0; cores 2 and 3 stay in R0535's idle loop. Allocation is "an implementation decision per release (Manifest 13.5), decided from the Reference's profiles and the barrier cost" (Roadmap v2.1 `:310`): R0537's board profile and R0536's barrier are those profiles.

### 3.3 What the first placement forces (the contract ADR-0079 fixes; the mechanism is ADR-0080's, at R0541's Gate 1)

These are findings that the placement cannot avoid; none is decided here beyond naming it.

| # | what | evidence | disposition |
|---|---|---|---|
| F1 | **C code runs on a secondary for the first time.** ADR-0074 D8.1 ("No C, no `bl` ... from entry to the idle loop") was kept by ADR-0075 D8 for the shadow worker, with "Q1 (2026-10-10): C on a secondary waits for *Components on Cores*". The Denise worker is `am_denise_replay` (C, `src/machine/`), and ADR-0074 D8.2 forbids secondaries to call `am_pmu_rpi4_*`, which the write side needs for the worker's own PMU | ADR-0074 D8, annotation; ADR-0075 D8 | ADR-0079 amends D8.1-D8.2 for **this one worker** and names its rule set (entry shim in assembly, one C call, the neutral include set, no `uart0_*`) |
| F2 | **The board's machine is logged, and the deferred schedule refuses a logged machine** (`am_bus_den_defer`, R-PRES-DEFER). The cores schedule needs the deferred shape (records queued, replayed elsewhere) **with** the log | `src/machine/am_bus.c:1308`; ADR-0072 Register | ADR-0080 amends ADR-0072 D3 (R-PRES-DEFER: trigger fired by this Gate 0) |
| F3 | **The queue's depth.** The bus cannot wait inside a line; a step can close about 199 lines (*State of the Art*), 585 in a frozen test, 577 or more in a legal maximal blit (ADR-0066 D2). At 6,680 B a record, 256 deep is 1.7 MB; the row ring of "queue depth plus one" (ADR-0066 D3) is 0.95 MB of 3,680-B rows; only the used part of each record is touched (about 13.75 lines, R0536) but the rows are written whole | sizes [computed]; R0536 | **Q3**: bounded depth with a wait at a line boundary when full (my recommendation; output unchanged, timing only), a terminal capacity failure (ADR-0072's expectation for the log), or compact records (R-DN4's branch, a new record format) |
| F4 | **The Oracle on the board.** *Components on Cores*' acceptance: "the Oracle passes on host and board". The hash image refuses the substrate (ADR-0078 D2.1) and ADR-0078 D2.3 gives its lifting to this milestone "with a hash-image sitting of Francesco's that `board_compare.sh` passes" | ADR-0078 D2 | R0541 lifts it; its sitting is (b) of section 11 |
| F5 | **Slot reuse is gated on two consumers**: Denise (core 1) and Paula (core 0, `bus_pa_through`) read the same record; `bus_den_open` already refuses to reuse a slot Paula has not finished | `bus_den_open` in `src/machine/am_bus.c`; C-0067-CORES | decided by ADR-0080 (the bus frees a slot when both cursors have passed it; Denise's cursor is a published word) |
| F6 | **The collision accumulators and the row ring have a cross-core reader** (the merge at the barrier; `am_bus_deliver_rows`): ADR-0066 D3/D4 already say who owns each word (Denise: slots and write index; bus: read index); on cores each needs release/acquire | ADR-0066 D3 | ADR-0080 lists the words and their ordering under ADR-0075 D3's rules (observed `chk` = 0, 2,097,152 rounds) |
| F7 | **Writer, reader and line for every shared cell** (R-BAR-SPACING's trigger "any release that packs per-core cells tighter than 128 bytes"; false sharing between the record the bus writes and the state Denise writes) | ADR-0075 D5; sizes above | the cores schedule keeps ADR-0075's 128-byte spacing for every new cell; `am_denise_t` is 15,744 B and Denise's private image shares no line with a bus-written word **[rev 2 mark (R0540 Gate 1, revision 2): the last clause is false at HEAD: `ring_r`, written by the bus, sits beside `ring_w` in `am_denise_t`, `am_denise.h:111-117`; see the annotation at the end of this file and ADR-0079 D2.3]** |
| F8 | **No interrupt on any core.** The worker waits with the monitor (`LDAXR` + `WFE`), as R0536's did; its wake needs no GIC | ADR-0075 D4; section 7.1 | R-SMP-ASYNC's trigger does not fire |
| F9 | **A mixed-class image needs the schedule to switch at a field boundary** (P -> S waits for the worker to finish the pending records; S -> P is free) | section 4 | a new, small machine entry (an "undefer"), owned by ADR-0080 |

---

## 4. The tripwire: the in-image control and how it will be read (to-do 2)

### 4.1 What the text requires [read]

ADR-0077 D4, exactly: on the first release of *Components on Cores* that puts Denise's replay on a core, "measured **in board units**, in an image with an **in-image control** (the same image's serial or barrier-off line, as R0536's classes provide ...), on the heaviest phase of the acceptance set (*Capricorn One*, `t` = 185-200 s on the `t=` clock); the phase must show a line **`T <= 96,450` cycles**, with **`throttled` = 0** on every status line of the window ...; **the write side and a busy beside core's `x_d` are recorded, and so is the distribution of `T` over fields on that phase (median, p95, worst field)**; **if the bar is not met, the milestone returns to Francesco.**" Two points are left to that release's Gate 1: which statistic of `T` is "a line `T`", and "the milestone" read as *Components on Cores*. The trigger is that release's Gate 4. The bar is absolute cycles (64.0 us at 1.507 GHz) and "does not replace" the Roadmap's speedup against the Reference.

### 4.2 Findings that shape the design

1. **`T` must be busy cycles.** If P is faster than real time the governor holds the machine at 100 and any cycles-per-field figure saturates at the bar: ADR-0078 D6.3 ("a paced window hides a cost in the governor's wait"). A passing P image would read exactly 96,450 and say nothing about the margin. [read; inferred]
2. **A mixed-class image removes that problem and is the control.** Classes S and P alternate by field. If the S share is `s`, the window's mean cost is `s * T_S + (1 - s) * T_P`; with the predicted `T_P` = 81,308 and `T_S` = 125,938 the machine stays behind real time (every field late, no governor wait) when `s >= (96,450 - 81,308) / (125,938 - 81,308)` = **0.339**; with `T_P` = 76,059, 0.409; **a 50 % share holds under both** [computed]. R0538's own valid-window predicate is "`late == fields`, `throttled` = 0" (ADR-0077 D1.1): the sitting rule keeps it, and a window where the P class would have been paced is detectable (late < fields) and void.
3. **The control is the barrier-off line of R0536's classes in the form this change gives it.** In R0536 an OFF class "runs the hook, sends no message"; with Denise on a core, the OFF equivalent is Denise's replay inline on core 0: class S. Same image, same layout (R0460's 6.3 % layout lottery cancels), same boot, same card, same thermal state, same titles and the same field content (the machine is deterministic and both schedules compute identical output, ADR-0066 D2). The shipped image F (R0539) is the cross-image context, not the control.
4. **The mixed design is conservative for a stop test.** Every S -> P transition leaves the worker cold (its private image was last written by core 0), so P is measured with more transitions than a sustained P run would have: a pass is a pass with a handicap, a fail may be a handicap's (the reading then goes to Francesco, which is what the tripwire does anyway).
5. **Three of the four "recorded" quantities have an instrument already; the write side does not.** `x_d` busy: the worker stamps `CNTPCT_EL0` on entry (R0536's `x_d` and `w_t`, ticks of 54 MHz). The distribution of `T` over fields: a per-field cycle histogram per class (R0536's D7.4 takes one bracketed cycle read per field; a window prints the means, so a histogram is new: 128-cycle bins would need 2,048 bins to span 262 k; 1,024-cycle bins over [0, 262,144) are 256 bins and resolve the p95 to 1 % of the bar). **The write side**: the board has never read an event for it. `pmceid0=0x7FFF0F3F` on this core (bits 16-30 set, so common events 0x10-0x1E are implemented and counted) includes **0x15 `L1D_CACHE_WB`, 0x16 `L2D_CACHE`, 0x17 `L2D_CACHE_REFILL`, 0x18 `L2D_CACHE_WB`, 0x19 `BUS_ACCESS`** [read: capture and DDI 0487 D24.5.4; pairing of names to numbers [inferred], D14.1]. The PMU counters are per-core system registers, so core 1 must program its own and publish deltas in a late line; the current HAL programs core 0's six counters only (`am_pmu_rpi4.c:40-45`). [read; inferred]
6. **A prediction is written beforehand** (R0536's practice): see 4.5.

### 4.3 The reading rule [proposal; Q4]

- **Valid window**: R0538's predicate, `late == fields`, `throttled` = 0, status line in use, plus the counted-field rule of R0536 (a print voids its field and the 31 after).
- **The stop test**: on each of two cold boots of *Capricorn One* to `t` = 205 s, the windows labelled `t` = 185, 190, 195, 200 (four per boot, all valid), the **window mean of class P's `T`** (core-0 cycles per line over P's counted fields) must be **<= 96,450**. That is the statistic R0538 judged (0 of 122 windows above it) and the one `ratio` follows; **if any of the eight is above, or any window is invalid in a way that leaves fewer than three per boot, the milestone returns to Francesco**.
- **Recorded, not judged**: per class and window the median, p95 and worst field of `T`; the S-class mean beside it (the in-image control: `T_S` must reproduce R0537's `S` = 125.7-125.9 k within the 6.3 % lottery's own 4.8 k; a larger gap is a finding about the image, not about Denise); the write side (core 1's `L1D_CACHE_WB`, `L2D_CACHE`, `L2D_CACHE_REFILL`, `BUS_ACCESS` a line, and core 0's row-consumption cycles a line); the busy `x_d` (p50, p99, max) against R0536's sleeping 12-15 / 50-60 / 101-156 ticks; the stall.
- **A flag that is not a stop**: a P-class p95 above 96,450 while the mean is below. The mean is what the governor's lead absorbs; a p95 above the bar says some fields lose time. It is reported to Francesco with the numbers; I do not make it a stop because ADR-0077 D4 states the bar for "a line" and Francesco's decision, not mine, turns a distribution into a stop (Q4 asks).
- **What a pass does and does not say**: it says the composition holds on the heaviest phase within the model's margin; it does not replace the Roadmap's speedup against the Reference (section 6, Q7) and is not a proof for the other titles (the same sitting records *State of the Art*, the heaviest Denise share, for the write side and `x_d`).

### 4.4 The class table [computed, scratch, not committed]

R0536's period-32 table has two properties: each class falls once on each residue modulo 8, and every ordered pair of consecutive classes occurs equally often (so carry-over cancels). **For two classes the pair of properties cannot both hold in the anti-periodic form** (second half the complement of the first) up to period 40, and the residue-modulo-8 property alone has **zero** solutions at period 16 when combined with balanced pairs. Restated for two classes (balanced pairs, each class equally often on each residue modulo 4), **period 16 has 224 solutions**, e.g. `SSSSSPSPPSPSPPPP` (runs of up to five fields, 100 ms); period 20 has none. The table is Gate 1's (R0536's exhaustive search, rerun), and runs of five S fields bound how long the worker sits cold. [computed: `docs/sources/class_table_search.py`, output in `class_table_search.out`, 3 s]

### 4.5 The prediction, declared beforehand [computed from [read]]

On *Capricorn One* `t` = 185-200 s with Denise on core 1 and everything else on core 0: **`T_P` = 81,308 cycles a line (g1's `uT`, `G` 1.549)**, 76,059 if presentation and Paula's output cost nothing on core 0; plus the unmodelled terms: the return latency about +150 (ADR-0077 Context 7), and **the row return, which the model does not hold**: 3,680 B a line is 57.5 cache lines; pulled at the measured one-way 223-251 cycles with several lines in flight the order is **1-3 k cycles** [inferred; not measured; presentation's window copy reads a subset]. Margin to the bar: **15,142 cycles (18.6 %)**; the model's beside-core break-even on g4 is x1.85 of the beside work (R0538 R8). A reading above 90 k would be the first sign of a cost the model did not hold; above 96,450 is the stop.

---

## 5. E-LPROF (to-do 3) [read; proposal]

**Facts.** E-LPROF is "the named exception of D2: four macro invocations in `src/machine/am_bus.c`, one header, a structural expiry (LP1-LP6)" (register row). The four are `AM_LPROF_DEN_BEGIN/END` around `bus_den_process`'s replay (`am_bus.c:1221-1227`) and `AM_LPROF_PAULA_BEGIN/END` around `am_paula_process` in `bus_pa_through` (`am_bus.c:1619-1622`). The presentation and drain spans are HAL wrappers (ADR-0076 D3.3). ADR-0077 D5: "E-LPROF passes to *Components on Cores*' Gate 0", "retired when Denise's replay leaves the bus core; not deleted".

**What retirement means here.** In P-class fields `bus_den_process` does not run on core 0, so the `DEN` stamp pair measures nothing on that class and an opaque call pair (R-LPROF-OPAQUE) stays on the path of S fields only; the `e` histogram is defined from `D_{N-1}` and `B_N` on one core. The tripwire replaces the *question* the profile answered (does the composition hold) by a direct measurement; the profile's *composed* `G` (R-GNG-COMPOSED) is superseded by it.

**Options** [proposal; Q5]:

| | what | cost | note |
|---|---|---|---|
| **(a) delete whole in R0541** (recommended) | the four invocations, `include/aminds/am_line_profile.h`, `smp_lprof.*`, the option and its structural rules; ADR-0076 Amends 6-7 and ADR-0077 row 11's amended rules (`check_smp_barrier.sh` B1, B7, B11, B12; `check_component_observation.sh` R16 (a)) restored | a code release's worth of removals, each with its identity check (OFF images unchanged by hash) | the K-LP captures and tool stay committed history; the R0538 recomputation stays reproducible from them |
| (b) delete the `DEN` pair, keep `PAULA` | smaller removal | keeps a core-0-only profile of the pieces that stay | Paula's output is 0.4 % of the line; no decision needs it |
| (c) keep all to the milestone's closure | nothing | the opaque calls keep perturbing S-class fields in the control | the control would then be a profiled S, not the shipped S |

**Rows**: R-LPROF-WARM, -OPAQUE, -PRINT, -INLINE close with the instrument (their owner is E-LPROF's retirement, ADR-0077 Register); **R-LPROF-COLD and R-LPROF-BESIDE are answered by the tripwire's measurement, not by the profile**; R-LPROF-HMODEL and -AUDIO stay as triggers (no decision needs the machine-facing steps apart; the HAL halves are not placed).

---

## 6. R-GNG-REFSTALE: the Reference in board units (to-do 4)

### 6.1 What the stale figure is [read]

The Frozen Reference's board line in the record is `ratio` 95: "the demo's heavy phase reads `ratio` 95 on `r0496-bench` where it read 98 on `r0484-bench`" (`PLATFORM_INPUT_MILESTONE_STATE.md:273`; `DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md:47`), *Capricorn One*'s heavy phase, 2026-09-24. **That image predates the machine the Reference names**: `8aa205e5` is R0506 (2026-10-01), "the 68000 takes the first open memory slot of either parity". R0538 R7 used 95 as context (`T_ref` = 101,526 cycles, `T_ref / T_H` = 1.328) and called it stale. A second reading exists: R0510-A's sitting (2026-10-02, Reference machine, 50 Hz): **`ratio` 99-102 throughout** *State of the Art* (`releases/R0510_Present_At_Vblank/docs/board_sitting_2026-10-02/reading.md`), which says the Reference sits at the governor's cap there, so its capacity is not shown. The capture is not committed.

### 6.2 What a Reference board image is [read; computed]

- `reference/README.md`: named commit `8aa205e5`, "the machine tree (`src/machine`) and its headers (`include/aminds`) ... plus the corrections", two patches in `reference/corrections/` (R0530 level latch, R0531 last sector), `check_reference_frozen.sh` fails `verify` if a byte differs.
- **`git diff 8aa205e5 40be259d -- src/machine include/aminds` is empty** [computed, `git diff --stat`]: `40be259d` (R0516's freeze, 2026-10-02) has the Reference's machine tree and the HAL of its day (R0510-A's 50 Hz config, the withdrawn R0510-B off by default). The next commit that touches the machine is R0517's `9e39f9f7`.
- **`r0472-ref` is not the Reference**: it is `e9217bda`, after R0517 (`git log 8aa205e5..e9217bda -- src/machine include/aminds` lists `9e39f9f7`), so it carries the line loop and hash (+2.3 % solo, ADR-0066's row). `NEXT_BENCH_SITTING.md:792` names it "macchina prima di R0518", which is true and is not the Reference.
- The Reference-era HAL prints `ratio`, `throttled`, `max_step_cck`; **it has no `pmu:` field** (`git grep -c 'pmu:' 40be259d -- src/hal/rpi4` is empty) [read]. So the Reference's board unit is `ratio`, an integer percent: a point is about 1.0-1.3 % of a line.

### 6.3 The recipe [proposal; Gate 3's, in the release's own `tests/target/`]

1. A scratch worktree (`.claude/worktrees/` or `/tmp`, never in the project tree) at `40be259d`.
2. Apply `reference/corrections/R0530_level_latch.patch` then `R0531_last_sector.patch` strictly (`git apply --check`, then `git apply`) to `src/machine` and `include/aminds`, as `reference/README.md`'s procedure does.
3. **Prove the machine tree equals `reference/`**: `diff -r` of the worktree's `src/machine` and `include/aminds` against `reference/src/machine` and `reference/include/aminds` is empty (and `MANIFEST.sha256` hashes hold). This is the identity claim; nothing else is.
4. Build the Kickstart bench configuration with the recipe `NEXT_BENCH_SITTING.md` already carries (the ROM stays in a git-ignored build directory, as every sitting image does).
5. The patches touch only `am_chipset.c/h` and `am_drive.c`. R0530 closed a hang of the *Workbench 1.3* boot (R-WB1), so the unpatched `8aa205e5` would not reach the desktop; R0531 corrected the last sector of a saturated write. Both are applied for all three titles because the named Reference includes them.

### 6.4 What the number can and cannot be [stated]

Where the Reference reads below 100 the speedup is `ratio_new / ratio_Ref` (or `T_Ref / T_new` through `T = 100 x 96,450 / ratio`). **Where it reads >= 100 the governor caps it and the speedup is a floor, not a measurement.** R0538's `T_H` for *Capricorn One* t=195 s is 76.4 k; if the Reference reads 95 there, `T_Ref` = 101.5 k and the predicted speedup of g1 is 101.5 / 81.3 = **1.25**; of g4, 1.33 [computed]. On *State of the Art* the Reference sat near 100 (6.1), so a speedup there would be a lower bound. **This is a limit of the Roadmap's acceptance as worded** ("measured in board units against the Frozen Reference baseline"), put to Francesco in Q7: either accept "a floor where capped", or add an unpaced harness to **both** arms (a HAL change in a scratch worktree for the Reference arm and a build option on HEAD's; it changes both images, which is why I do not recommend it as the baseline).

---

## 7. R-SMP-ASYNC, R-SMP-STACKSIZE, R-PROBE-L2CTL, R-SMP-MAPCOUPLE (to-do 5)

### 7.1 R-SMP-ASYNC [read; inferred]

Its trigger is "the first release that unmasks an interrupt on any core (its Gate 0)". **R0541 does not unmask one**: the worker waits with the monitor (ADR-0075 D4: "a monitor wake-up in the shadow"), woken by core 0's store to its control line (R0536: `lag` = 0, `to` = 0, `dead` = 0 over every window; `wk` constant at 3/2/1); DAIF stays all 1 on every core. The A/B tables read at R0539 (class B at EL1: maskable, class C at EL2: never taken) stand with `SCR_EL3` bits [hypothesis: S3]. **What stays invisible**: an asynchronous abort on core 1 (PSTATE.A masked) would be pending and silent; a Denise worker that stores wrongly shows as a hang (`dead`) or a hash mismatch. R0541's detection is the board hash image (a mismatch is the symptom) and the canary/stack proof; **no new claim about SError is made**. The row's trigger is unchanged and does not fire.

### 7.2 R-SMP-STACKSIZE: derived [computed]

ADR-0074 D7.1 chose 16 KiB "so *Components on Cores* starts from a size proven for a machine-running core (R-SMP-STACKSIZE: chosen, not derived)". For the one function the worker runs, the number can be derived. `stack_usage_denise.sh` (board flags, `-fstack-usage`, no LTO) gives GCC's static frames for `am_denise.c`: `den_replay_range` 176, `am_denise_continue` 112 (test-only), `am_denise_replay` 96, `am_denise_process_reset_only` 32, `den_apply_entry` 16, `am_denise_reset` 16; the object's remaining calls are `am_denise_reset`, `memcpy`, `memset`, and the two leaves (`src/hal/rpi4/freestanding.c`) have frame 0. **The worst chain is 96 + 176 + 16 + 16 = 304 bytes** (+ the worker's own frames, which are the shim's and one C loop); with LTO frames merge, never grow beyond their sum. **16 KiB is 54x that.** `SMP_STACK_SIZE` = 16,384 (`smp_layout.h:17`) stays; the row for Denise's replay is **decided**. The release prints the stack's high-water mark (the pattern `SMP_STK_PATTERN` exists) so the figure is observed, not only derived; the margin is also the policy for any later function a core is given (re-derive per worker).

### 7.3 R-PROBE-L2CTL [read; inferred]

The probe (core 0 at EL2) read `actlr=0x0000000000000000` (`ACTLR_EL2`), `cpuectlr=0x40`, `l2ctlr=0x03002422`. **`ACTLR_EL2` bits 6 and 5 are "L2ACTLR access control" and "L2ECTLR access control": 0 = "The register is not accessible from Non-secure EL1"** (A72 TRM 4.3.33). The project's code runs at EL1 after the drop, so **`L2ECTLR_EL1` and `L2ACTLR_EL1` cannot be read from it**: an attempt would trap to EL2 where there is no handler. They are **configuration** (L2 latency and chicken bits, the L2 asynchronous-error flags), not counters. The question the row was opened for, "the L2 under store traffic", is answered by the PMU events of 4.2 item 5 (`L2D_CACHE`, `L2D_CACHE_REFILL`, `L2D_CACHE_WB`, `BUS_ACCESS`), which the tripwire records. **No allocation decision in this record depends on a value of either register** [inferred], so the row is proposed to become **trigger-only**: a finding that needs the L2's configuration (an unexplained L2 effect in the tripwire's reading) reads them at EL2 in the probe image (R-PROBE-FRAGMENT, kept OFF), one boot-time capture. Q9.

### 7.4 R-SMP-MAPCOUPLE [read; inferred]

The release, the join and the fault test depend on `mmu.c`'s map (ADR-0074 D4.5): `0xC0` a Normal Write-Back Inner Shareable block, `g_level1[64]` invalid, `VA_BITS` 39, cacheable walks. **The Denise worker needs no `mmu.c` edit**: it runs on the same tables (the join), and the machine's `.bss` (records, rows, `am_denise_t`) is already Normal Write-Back Inner Shareable, coherent through the SCU (A72: "the L1 data cache and L2 cache are always coherent", `a72_trm_r0p3_cpuectlr_smpen.txt`). The weight of the row grows: the cores schedule's correctness argument (ADR-0075 D5.1's coherence) now covers **machine memory the bus and Denise share**, so any later `mmu.c` edit re-checks it. The trigger (the first later `mmu.c` edit) is unchanged. R-SMP-FLIP's note that the shipped images already depend on the map stands.

---

## 8. G-GIC: whether and when (to-do 6) [read; inferred; proposal]

**What the GIC is wanted for in the record.** Only R0510-B's vblank-aligned flip: "an asynchronous flip needs a timer interrupt (GIC source ruling, or the legacy routing to verify in the datasheet) **or the cores**" (the R0510 row). R0539's Q9 deferred the GIC; Francesco's closure message sends it to this milestone ("Il GIC resta fuori e va a Components on Cores"). No placement in section 3 needs an interrupt: Denise's worker is monitor-woken; presentation on a core (if ever) can poll `CNTPCT_EL0`, which the barrier worker already reads at EL1 (ADR-0075 D8.2: no system register but `mrs ... cntpct_el0`; `x_d` observed in ticks) to flip at the right time without an interrupt [inferred: the polling presentation core is the "or the cores" alternative]. **Cost of building it**: new architecture (a new ADR, unmasking interrupts in every shipped image, reopening R-SMP-ASYNC), a source ruling already granted (ADR-0073 S2) but never exercised beyond identity reads. **Proposal [Q8]: not built in this milestone unless a placement asks for an interrupt; G-GIC stays OPEN as a trigger-only row** (trigger: a release whose design needs an interrupt on any core, the same as R-SMP-ASYNC's), and R0510-B stays Francesco's, waiting for presentation on another core, as he decided on 2026-10-02.

---

## 9. R-IC-PORTCORE's new ADR (to-do 7) [proposal]

The row says the input port across cores "needs a new ADR that changes an observation (which push is seen at which boundary)". That is so **if the port is placed on a core**. With the allocation above it is not: the keyboard, mouse and joystick events are gathered by the host-facing halves in core 0's loop and fed to the machine-facing steps at the barrier, all on core 0. **No ADR is owed by R0540 or R0541.** The row, with R-IC-DISKCORE, R-IC-DISKSTOP, R-PRES-INSTR-CORES, R-PRES-CORES, R-PRES-FULL, R-PRES-DEFER (for presentation), R-IP1, C-IP2 and C-PRES-MIX, stays with the release that places the HAL halves or presentation; that release's Gate 0 writes the ADR. **What that ADR would have to say** (so the shape is on record): the port's push queue is single-writer (the acquiring core), the machine-side consumer reads a **snapshot at the barrier** (count and epoch), so a push made while the recovery runs is seen at the *next* boundary (ADR-0068 A1's T11 (a) reopens the queue mid-barrier today; its V1/V2 variants are what a snapshot does), a `down` bit set during the recovery's BREAK scan is yielded at the next recovery, and `refused` becomes an atomic counter the status line reads. Whether to place the halves at all is Q8: they are 0.5-0.65 k a line (0.4-0.6 %), 4.4 k on *Workbench 1.3* only because of its drain cadence.

---

## 10. R-SMP-PREFETCH, the optional comparison (to-do 8) [read; proposal]

**State.** `CPUECTLR_EL1` = `0x40` on all four cores as found (R0534, R0535): SMPEN set, **all other fields zero**. A72 TRM Table 4-79 (`a72_trm_r0p3_cpuectlr_smpen.txt`): "[36:35] L2 instruction fetch prefetch distance ... 0b00 0 requests, disables instruction prefetch ... 0b11 3 requests. This is the reset value."; "[33:32] L2 load data prefetch distance ... 0b00 16 requests ... 0b11 22 requests. This is the reset value." So **as found, instruction prefetch at the L2 is off and the load prefetch distance is 16, not 22**; bit 38 (table-walk descriptor prefetch disable) is 0 (enabled, the reset value). Whether the firmware or its stub wrote that is not established.
**What the comparison would be.** One image whose boot code sets bits [36:35] = 0b11 and [33:32] = 0b11 (an EL2 write at EL2 on each core, before the MMU), against the same image without it. Access: `CPUECTLR_EL1` at EL2 is "RWay": **write access only if `ACTLR_EL3.CPUECTLR` is 1** (excerpt), and the project has read it at EL2 (`cpuectlr=0x40`) but never written it: **whether the EL2 write traps to EL3 is unobserved** (R-PROBE-TRAP's residue, SMP Substrate register). A trapped write hangs before the UART exists. **A safe order is two steps**: (i) a probe image writes back the value it read (`0x40`) and prints "write ok" (no behaviour change; observes the trap); (ii) the comparison, with an in-image control by field class if a per-field switch can be made at run time (a prefetch-distance write at EL1 is not permitted: `ACTLR_EL2.CPUECTLR` = 0 in the probe's capture, so it is a boot-time, cross-image setting and the layout lottery applies).
**Why it matters more after the tripwire.** Denise's worker will stream records (880 B a line) and write rows (3,680 B a line) through the L2; a load-prefetch distance of 16 against 22 is a plausible lever for the write side. **Recommendation [Q9]: offered, not scheduled.** Schedule it only if the tripwire reading lands within the model's margin of the bar (T above about 90 k) or p95 is the problem, or if Francesco wants it; its cost is one probe sitting and one comparison sitting. R0533 Q7's "misurare prima" is honoured by the tripwire's PMU events, which measure before anything is changed.

---

## 11. The board-benchmark protocol (to-do 9) [proposal; every sitting is Francesco's alone]

Rules common to every sitting (R0539's, carried): fresh named build directories; image names of equal length; cold boots, hands off; the session builds the images and writes the run sheet (`NEXT_BENCH_SITTING.md`) at Gate 3 and **stops at the sitting**; the verdict is computed by a committed script with `--selftest` and mutants and re-run by a second reader; **V-rules**: captures complete to their stop times and pass the grammar checker; `throttled=0x00000000` in every counted window; `start4.elf` and no `armstub*.bin` as before (stated by Francesco); a capture with a lost byte is repeated, never repaired; a hang, `FATAL` or `WARNING` is a stop with a finding, not a repeat; **long captures only when needed** (R-UART-RX-DAMAGE, Francesco's Q6 rule): every stop time below is at most 205 s.

**(a) R0540's sitting - the Reference baseline** (Gate 4).
- Images: **R** = the Reference board image of 6.3; **F** = the shipped Kickstart image at HEAD (`AMINDS_SMP` on, R0539); equal-length names (`r0540-bench-r`, `r0540-bench-f`).
- Titles and stops: *State of the Art* to `t` = 180 s, *Capricorn One* to 205 s, *Workbench 1.3* to 200 s (R0537's stops). **Six cold boots in the order `R F F R R F`** (R, F on *State of the Art*; F, R on *Capricorn One*; R, F on *Workbench 1.3*): each title sees both arms, and a drift linear in time cancels between neighbours (R0539's ABBA argument; within a title the order is not balanced). About 20 minutes of captures, about 40 with changeovers [estimate].
- Data: `ratio` per 5 s window (the only unit the R image prints), `late`, `throttled`, `temp_mC`, `max_step_cck`; windows aligned by `t`.
- Reading: **per title and per window, `ratio_R`, `ratio_F`, and `T = 100 x 96,450 / ratio`** where below 100; where `ratio_R` >= 100 the window is reported **"R capped: floor"** and carries no speedup. Nothing is judged: **no pass bar** (Q7). The numbers replace R0538 R7's context line.

**(b) R0541's correctness sitting - the hash image with Denise on core 1.** The hash image (`AMINDS_BOARD_HASH`, ADR-0070) with the substrate on (the refusal lifted by R0541), *State of the Art*, two cold boots to 3,000 fields (the spec's stop that avoids R-UART-RX-DAMAGE), `tools/board_compare.sh` against the host run: **equal over every compared field, ε = 0, and the two boots equal at every barrier** (R0522 compared 17,702 fields; R0539's note that no ON hash capture exists). An image option that perturbs the worker's timing deterministically (a delay drawn from a fixed LFSR before each replay) is proposed for one extra pair of boots, to show the stream does not depend on the schedule; its design is ADR-0080's.

**(c) R0541's tripwire sitting.** The K image (Kickstart bench + substrate + the Denise worker + the class control + the instrument of 4.2); *Capricorn One* to `t` = 205 s, **two cold boots**; *State of the Art* to 180 s, one boot (the heaviest Denise share, for the write side and `x_d`). The reading rule of 4.3, **declared before any capture exists**, with the prediction of 4.5 written down.

**Not in these sittings**: *Workbench 1.3* for the tripwire (its line is 104 k with a 4.4 k drain cadence; not the heaviest phase); any audio or video judgement (that is *State of the Art*'s milestone); R-SMP-PREFETCH (section 10).

---

## 12. What R0540 delivers, and what later releases deliver (Manifest 6.5) [proposal; Q1]

| release | what | state of `src/` |
|---|---|---|
| **R0540** (this) | **ADR-0079** (allocation: Denise on core 1, the rest on core 0; the contract a cores schedule must meet; E-LPROF's retirement rule; G-GIC and R-IC-PORTCORE non-builds with triggers; the benchmark protocol); the **Reference baseline**: a recipe in `tests/target/`, a rule script with a self-test, and Francesco's sitting (a); the register dispositions; R-GNG-REFSTALE and R-SMP-STACKSIZE closed | **no change** |
| **R0541** | **Denise's replay on core 1**: ADR-0080 (the mechanism: queue and its depth, row ring, collision words, slot reuse on two cursors, the S/P control, the instrument, the tripwire's reading); the cores schedule in `src/machine` (new-machine code only) and its host proof (a pthread worker under adversarial delays, the Oracle at ε = 0, two runs identical at every barrier, mutants); the C worker on core 1; E-LPROF deleted; the hash-image refusal lifted; two sittings, (b) and (c). **The tripwire guards its Gate 4.** | machine and HAL change |
| R0542 (conditional) | the next placement, chosen by R0541's write-side reading: presentation beside Denise (g3) if the row return is costly; else nothing | by data |
| later | the milestone's speedup sitting against the Reference (the denominators of R0540), the closure audit | - |
| optional | the R-SMP-PREFETCH comparison (section 10) | boot code |

**Why R0540 is not Denise-on-core.** (1) *Architecture before implementation* (Manifest 4.1): ADR-0079 and ADR-0080 are the architecture; five findings of section 3.3 are decisions that precede code. (2) The tripwire is a **stop**: the denominators (the Reference) and the reading rule should be fixed before the release it guards, not after. (3) The Reference baseline needs **no code**, is the only measurement the milestone's acceptance cannot do without, and is zero-risk to the shipped image. **Alternative** (Q1 (b)): ADR only, the baseline's six boots folded into R0541's sittings.

---

## 13. Model, dependency analysis (rule 10 and rule 13)

**Dependency analysis.** R0540 as scoped touches: ADR text (ADR-0079 and annotations to ADR-0074 D7-D8, ADR-0075 D8, ADR-0076 D2.6, ADR-0077 D4-D5, ADR-0078 D2.3); the release's own `tests/target/` (a build recipe for a scratch worktree) and `tests/host/` (a rule script and its self-test); the state file and register. **No `src/`, `include/`, `tools/`, `CMakeLists.txt` or `reference/` change.** It builds no new mechanism.

**Is it "genuinely new architecture" (rule 13)?** **Yes, as to what ADR-0079 decides.** The allocation puts the first process on another core with a cross-core consumer of the machine's records and the first C code on a secondary (F1), with shared writable machine memory (F6), which no earlier release did: R0535 released cores into assembly idle loops; R0536's worker read the record and wrote only its own cells. The decisions are architecture in Manifest 6.3's sense and the ones where a subtle ordering or ownership flaw survives to the board. Rule 13 gives Gates 2 and 3 together to Opus; **Gate 2 (the blind architecture review of ADR-0079) is where the escalation earns its cost; Gate 3 of R0540 is tooling** (a recipe, a script) and would be the same on Sonnet, but rule 13 does not split the pair and R0539 recorded that reading. **Decision: Gates 2-3 on Opus** (`gate-architecture-review`, then `gate-new-mechanism-implementation` for Gate 3), Gates 0, 1, 4, 5 on Sonnet; Fable only for a named finding (below). R0541's Gate 0 makes its own decision; I expect the same.

**The case against, on the record.** (a) R0538 and R0539 ran Gates 1-5 on Sonnet with one blind Gate 2 on Sonnet at Francesco's choice (his Q4 at R0538, "sì"); (b) R0540 has no code of its own; (c) the heavy review work is R0541's. Answer: those were releases whose mechanism was a reuse or a measurement; this one decides the architecture the next release builds. If Francesco prefers Sonnet for Gates 1-5 with one blind Gate 2 on Sonnet, as at R0538 and R0539, he says so (Q11) and the deviation is recorded; the ADR's blind reader should then still be told to attack sections 3.3 F1-F9.

**What would send a finding to Fable (`gate-deep-investigation`, that finding only):** the Reference image's tree fails the `diff -r` identity of 6.3; a Reference boot that does not reach the title for a reason other than a HAL difference; any reading of a source (the A72 TRM excerpts, DDI 0487) that the blind reviewer contests. **For the Gate 2 blind reader**, the brief should name: F1 (the C worker's rule set against ADR-0074 D8.2), F3 (the queue's wait or failure), F6/F7 (every shared cell's writer, reader, ordering, line), the tripwire's reading (4.3) and the claim that the mixed-class table keeps the machine below real time (4.2 item 2).

---

## 14. Register dispositions (proposed; the register is Francesco's to ratify through ADR-0079)

Rows whose trigger is "its Gate 0" or "that milestone's Gate 0", plus the rows the to-do names (23):

| row | disposition at R0540 |
|---|---|
| **R-GNG-TRIPWIRE** | carried; this record proposes the control and the reading (Q4); settled at R0541's Gate 1 with his answer in hand; trigger R0541's Gate 4 |
| **R-GNG-REFSTALE** | closes at R0540's Gate 4 (the sitting of 11 (a)); the recipe and limits are 6 |
| **E-LPROF**, R-LPROF-WARM/-OPAQUE/-PRINT/-INLINE | retired with R0541's deletion (Q5 (a)); until then unchanged |
| R-LPROF-COLD, R-LPROF-BESIDE, R-BAR-WRITESIDE | answered by R0541's tripwire (the instrument of 4.2 item 5); owner R0541; trigger its Gate 4 |
| R-LPROF-HMODEL, -AUDIO | trigger-only (the HAL halves are not placed) |
| R-GNG-ALLOWANCE, R-GNG-COMPOSED | replaced by the tripwire's measurement at R0541's Gate 4 |
| **R-SMP-STACKSIZE** | **closes (decided)**: derived 304 B against 16 KiB (7.2); the release prints the high-water mark |
| **R-SMP-ASYNC** | trigger unchanged (the first release that unmasks an interrupt); does not fire in R0541 (7.1) |
| **R-PROBE-L2CTL** | proposed **trigger-only** (7.3), Q9 |
| **R-SMP-MAPCOUPLE** | stays OPEN; weight extended to the machine's shared memory (7.4) |
| R-SMP-PREFETCH | offered, not scheduled (section 10) |
| **G-GIC** | stays OPEN, trigger-only (section 8), Q8 |
| **R-IC-PORTCORE**, R-IC-DISKCORE, R-IC-DISKSTOP | owned by the release that places the HAL halves; no ADR now (section 9), Q8 |
| R-BAR-SPACING | stays; **the cores schedule's new cells keep 128 B** (F7) |
| R-BAR-RING2 | **fires at R0541** (it replaces `den_rec[2]` and calls the deferred schedule); the worker's record search is replaced, not extended |
| R-DN4, C-0067-CORES | decided for Denise (queue, two-consumer slot reuse) by ADR-0080, Q3 for the full-queue rule; Paula's output on a core stays open |
| R-SK7-CORES | R0541's Gate 1 states how rows reach the sink after the wrap on the logged machine (the host's logged form already has that shape, ADR-0066 D3 amendment by ADR-0072); stays open until then |
| R-PA6 | unchanged (Paula stays on core 0) |
| R-PRES-DEFER | **trigger fired by this Gate 0** (F2); resolved by ADR-0080 for the Denise queue |
| R-PRES-FULL, R-PRES-CORES, R-PRES-INSTR-CORES, R-IP1, C-IP2, C-PRES-MIX | stay (presentation not placed). **E-PRES-FULL "expires at *Components on Cores*"**: read as "by the milestone's closure", not at its Gate 0; Francesco confirms (Q10) |
| R-DN6 | its first board measurement is the tripwire (R0541) |
| R-DEBUG-DENISE-MEMCMP | fires if R0541's tests touch `test_denise_unit`; fix there |
| E-PROF, R-ENGPROF-STALE | stay OFF; an image combining `AMINDS_ENGINE_PROFILE` with the worker is refused at configure (R0541 rule); retirement is Francesco's |
| R-IC-OBS-X (i)(v), (i)(viii) | restated for the worker's reads and the row ring's writer by ADR-0080 |
| R-FLIP-L1D | **not read here** (no `pmu:` data was taken); the R0541 and R0540 sittings read `l1d` and record it; the project's `l1d` is event 0x03, `L1D_CACHE_REFILL` (`am_pmu_rpi4.h:42`) - a fact the earlier row did not state; no mechanism is claimed |
| R-SMP-LOADADDR, R-PROBE-FWREV | unchanged (trigger-only; the sitting states the firmware) |

---

## 15. Questions for Francesco

(The same questions, short and in Italian, are in `docs/q_domande.md`. They are also at the end of the Release Document.)

**Q1 - What R0540 is.** (a) ADR-0079 + the Reference baseline sitting, no `src/` change; Denise on core 1 is R0541; (b) ADR-0079 only, the baseline folded into R0541's sittings; (c) ADR-0079 and Denise on core 1 in one release. **Recommendation: (a).**
**Q2 - The allocation.** Denise's replay on core 1 first; presentation, Paula's output, the HAL halves and the bus process on core 0; cores 2-3 idle; the next placement chosen by R0541's write-side reading (presentation beside Denise if the rows are costly). **Recommendation: yes.**
**Q3 - The cores schedule's contract.** No interrupt on any core (monitor wake); the hash-image refusal lifted in R0541 with a hash sitting; a bounded record queue sized from the measured peak (256 deep) with, when full, **(i) a wait at the line boundary, (ii) a terminal capacity failure, (iii) compact records**; the C worker's rule set for ADR-0074 D8. **Recommendation: (i).** It reads Manifest 17.3's "no cross-core wait inside a line" as not forbidding a wait at a line's start (a barrier, which the board batches per step); ADR-0072 expected (ii) for the presentation log.
**Q4 - The tripwire's control and reading.** One image, classes S (serial) and P alternating by a balanced period-16 table; T read as busy cycles; the stop test is the window mean of P over the four windows 185-200 on two *Capricorn One* boots; median, p95, worst field, the write side and the busy `x_d` recorded; a p95 above the bar is a flag, not a stop. **Recommendation: yes.** This settles ADR-0077 D4's two open points in advance of R0541's Gate 1.
**Q5 - E-LPROF.** (a) delete whole in R0541; (b) delete the `DEN` pair, keep `PAULA`; (c) keep to the closure. **Recommendation: (a).**
**Q6 - The Reference baseline.** Image = `40be259d` + the two patches, proved equal to `reference/` by `diff -r`; six boots `R F F R R F`; three titles; `ratio` only; no pass bar. **Recommendation: yes.**
**Q7 - The Roadmap's speedup.** Where the Reference reads at or above 100 the governor caps it, so "speedup in board units" is a floor there. (a) accept "a floor where capped", reported, no numeric bar; (b) additionally state a minimum for the milestone, "no phase slower than the Reference where it is below 100"; (c) build an unpaced harness for both arms. **Recommendation: (a) now; (b) is yours to add when you see the numbers.**
**Q8 - What this milestone does not build.** The GIC (G-GIC) and the placement of the HAL halves (so no R-IC-PORTCORE ADR now); both stay as triggered rows; R0510-B waits for presentation on a core, which can poll the counter. **Recommendation: yes.**
**Q9 - Prefetch and the L2 registers.** R-SMP-PREFETCH: offered, scheduled only if the tripwire lands near the bar or you ask; R-PROBE-L2CTL: trigger-only (the registers are unreadable from EL1 and no decision needs them). **Recommendation: yes to both.**
**Q10 - The register dispositions of section 14**, including that E-PRES-FULL's "expires at *Components on Cores*" means by the milestone's closure. **Recommendation: yes.**
**Q11 - The model.** Gates 2-3 on Opus (Gate 2 blind), Gates 0, 1, 4, 5 on Sonnet; or Sonnet for Gates 1-5 with one blind Gate 2 on Sonnet as at R0538-R0539. **Recommendation: Opus for Gates 2-3** (section 13).

---

## 16. What could not be verified

- **No build and no board run**: every board-unit claim is from committed captures; the Reference image of 6.3 has not been built, so "it boots *Workbench 1.3*" and "its status line has `ratio` and `throttled`" are [read from the source at `40be259d`], not observed.
- **`PMCEID0_EL0` implemented means "implemented and counted"**; that `L1D_CACHE_WB`, `L2D_CACHE*` and `BUS_ACCESS` count what the write side needs on the A72's per-core PMU (which cache and which bus) is not established; the A72 TRM's event table is not on this host. R0541's Gate 3 states what each event counts when it reads them.
- **The event-name pairing of D14.1 is by order** (the extractor flattens columns); it agrees with the project's numbers (0x08, 0x10, 0x12) but is [inferred].
- **The row-return estimate (1-3 k cycles) is an order of magnitude** from the measured one-way latency and an assumed number of lines in flight; it is not a measurement and the tripwire exists to replace it.
- **The static stack figure is without LTO and for `am_denise.c` alone**; the worker's shim and loop frames are not written; the high-water mark of the release is the observation.
- **The class-table counts (224 at period 16)** come from `docs/sources/class_table_search.py`, which searches only the two forms named there; Gate 1 reruns R0536's own exhaustive search for the table it will use.
- **`ACTLR_EL3` is unobservable from EL2**; whether the EL2 write to `CPUECTLR_EL1` traps is therefore unknown (R-PROBE-TRAP's residue).
- **R0510-A's capture** (`ratio` 99-102) is not in the tree; only the reading is.
- **The wall time of the sittings** is an estimate from R0537's stop times.

---

## Annotation at Gate 1 revision 2 (2026-10-11), after Gate 2 attempt 1 (`docs/gate2_review_attempt1.md`)

This record is **not rewritten**: what it said stays, and what Gate 2 attempt 1 found against it is recorded here (ADR-0079 revision 2 carries the corrections; model Sonnet, by Gate 0's recorded decision).

1. **F7 (B1).** "Denise's private image shares no line with a bus-written word" has no evidence in this record and is false: `include/aminds/am_denise.h:111-117` declares `ring_w`, `ring_r` (the bus's read index, "written only by the release function, which only am_bus.c calls"), `rows_produced`, `rows_dropped` and `ring_overflow` contiguously. ADR-0066 A1 Alternatives 11 (`0066:393`) left `ring_r`'s placement to this milestone. It is now a **requirement on ADR-0080** (ADR-0079 D2.3).
2. **Protocol A-i / B-ii / B-iv (C13), the Family-B row on the full-queue rule.** The row did not weigh **ADR-0063 D1**, which defines the barrier as the step boundary (so a line start inside a multi-line step is not a barrier and the wait is a second synchronisation point), nor **ADR-0072 Q4**, ratified: "on cores it would be a wait, which §17.3 forbids", said of the inline drain at the in-clock hpos-0 push, a line start too; D2.5's wait differs only by position (before the clock's chipset tick, not after). The reading is reopened explicitly (ADR-0079 Context 3, D2.5, Amends row 7).
3. **The measured peak (C11).** Section 2's "about 199 lines in one step" is [inferred] from board window maxima that stop at `t` = 180 s. **The measured value is 229** on *State of the Art* (host, full length): ADR-0072 Context 6 and D5 (`0072:17`, `:37`) and ADR-0066 A1's R-0068-FIFO (`0066:414`, "measured 229 of 4,095"). This record listed ADR-0072 as searched and did not carry it. 229 governs.
4. **"A sizing constraint that no depth can meet for a legal program" (C13).** True, and supported by ADR-0066 A1's R-0068-FIFO: "No hardware bound exists: with `BLTPRI` set a blit denies the 68000 every slot for its span" (`0066:320`), at least 577 and at most 1,155 line ends in one step (`0066:98`). **[rev 3: BL-1, G2-2: the clause "at most 1,155" is wrong and is withdrawn; this line is annotated, not rewritten.]** `0066:98` says "at least 577–1,155 line ends in one step, more under display and other DMA": 1,155 is a floor (four slots a word), not a ceiling, and R-0068-FIFO says "No hardware bound exists" (`0066:320`). Read correctly: no finite depth meets every legal program, so the full-queue wait is reachable by a legal program in principle at any depth.
5. **N1.** `am_bus.c:1308` (F2 and the search table) is the opening brace of `am_bus_den_defer`; the logged-machine refusal is at **`:1310`**.
6. **[rev 3: C-C, G2-2] The Family-B row's last sentence** (above, section 1: "Whether a wait at a **line boundary** ... is a barrier-class wait is a reading of 17.3 that is Francesco's: Q3") and the Release Document's Q3 ("which is a barrier") **called the wait a barrier-class wait; it is not**: ADR-0063 D1 defines the barrier as the step boundary, so the wait is a second synchronisation point. Q3 (i) was answered on the barrier premise; ADR-0079 revision 3 asks him again (A-Q2).
