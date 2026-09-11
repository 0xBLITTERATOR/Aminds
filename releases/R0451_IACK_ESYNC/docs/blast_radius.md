# R0451 — Gate 0: the blast radius, MEASURED

**Date:** 2026-09-10. **Scope:** the release document's questions 2 and 3.
Sources and the dependency analysis are in `research_gate0.md` (cited
here as F-IAn). **Model:** Opus 5 subagent (see `research_gate0.md`,
header). Every number below is MEASURED ON THE HOST (Debian arm64, this
session) unless labelled; raw outputs are under `evidence/`.

## Verdict in five lines

1. **One suite changes, no golden changes.** Of the 167 commands `verify`
   runs, 166 are byte-for-byte unaffected in outcome; only
   `test_machine_boundary_poll` (R0353's suite) fails — **9 checks**, every
   one an exact assertion of X-C7's 22 CCK or of the entry's five bus
   cycles. Sign and size are the expected ones (+4..+6 CCK per probed
   entry; +1 bus cycle).
2. **No golden file needs regenerating** — none of the 66 records an
   interrupt entry; every golden-consuming suite and every frozen guest
   takes **zero** acknowledge cycles. Francesco's regeneration approval is
   therefore **not needed** by this change as measured.
3. Only **five** `verify` suites take a bus-attached interrupt entry at all
   (27 entries in total); four of them assert ordering, not entry time,
   and pass unchanged.
4. *[2026-09-11 (Gate 2 attempts 2 C-2 / 3 M-1): this item mixes the no-patch
   runs' means with the "+ lf" runs' hand frame; §5's head note gives the
   figures re-measured on `main` at `633cf84e`.]* **Kickstart 1.3 (the one interrupt-heavy workload available):** 1,064
   entries in 20 s of Amiga time; acknowledge lengths spread over all five
   E phases (5:251 6:224 7:173 8:193 9:223 CCK); an uncontended entry
   grows from 22.08 to 27.22 CCK on average; the hand screen appears at the
   same frame (394) and is **pixel-identical** (frame hash) with and
   without the change. Share of machine time: < 0.01 %.
5. **No measurable run-time (wall-clock) effect.** The blast radius is the
   same at both acknowledge placements measured.

---

## 1. The scratch implementation (never on the branch)

`evidence/scratch_iack.diff` (base = `b2ba6bfd`, trees extracted with
`git archive` into `scratchpad/r0451_work/`):

- `am_memory_iack_cycle(memory, level)` — new, in `am_memory.c`/`.h`: ONE
  timed word read at `0x00FFFFF0 | level<<1` (A23–A4 high, A3–A1 = level;
  UM p. 5-10, p. 3-4), class **`AM_BUS_ACCESS_ESYNC`**, **no storage
  transfer and no window resolution** (F-IA7); a no-op when no bus is
  attached (the bench posture, like every accessor).
- `am_cpu_request_autovector_interrupt` — performs the acknowledge
  **before** `am_cpu_raise_exception` (placement **P0**: the acknowledge
  starts at the boundary). On failure it returns with cpu and memory
  untouched and no mask update, so ADR-0012's implementation invariant
  (mask update immediately after the entry's AM_OK) is not disturbed.
- **Nothing else changes.** X-C7's cell stays `{44, 5, 3}`, published
  CONVENTION; the bus's ESYNC branch, the cost function and
  `am_bus_instruction_boundary` are untouched. The IACK is one granted
  word cycle, so D4's accounting charges `20 + dur` (+ any chip-bus slot
  wait) — the manual's `40 + L` (F-IA3).
- Two scratch-only switches, compiled out of the measured `verify` build:
  `AM_R0451_COUNT` (counts acknowledges and histograms their durations,
  reported on stderr at exit) and `am_r0451_iack_place` (placement
  **P1** = after the vector read — a sensitivity probe, not a candidate).

Build: the `verify` configuration (`-DCMAKE_BUILD_TYPE=Debug`, same
compiler, fresh build directories for base and scratch). `verify` stops at
its first failing command, so every one of its 167 commands was run
individually by `evidence/tools/gen_runner.py`'s generated runner (same
commands, same working directory), recording each exit code.

## 2. `verify`, command by command

| | base (`b2ba6bfd`) | scratch (P0) |
|---|---|---|
| commands run | 167 | 167 |
| exit 0 | **167** | **166** |
| failing | — | `test_machine_boundary_poll` (9 of its 135 checks) |
| structural scripts (`check_bus_discipline.sh`, `check_no_dynamic_allocation.sh`, `check_blitter_structure.sh`, `check_denise_structure.sh`, two derivation checks, `check_rpi4_driver_syntax.sh`) and `verify_repository.sh` | pass | **pass** *[qualified 2026-09-11, Gate 2 attempt 1 C-5 / attempt 2 M-1: `check_bus_discipline.sh` passes because its check (3) cannot see `am_memory_iack_cycle` — a blind spot, not compliance; ADR-0024 A1.2.2 extends it]* |

(`evidence/verify/verify_base_summary.txt`, `verify_scratch_summary.txt`,
`test_machine_boundary_poll_scratch.log`.)

**The nine failing checks — each measured (`evidence/verify/boundary_poll_probe.txt`,
an instrumented copy of the suite that prints the boundary CCK and the
step's length at every failing site) and each explained:**

| # | check (test, line) | boundary cck (mod 5) base → scratch | base | scratch P0 | scratch P1 | expected? |
|---|---|---|---|---|---|---|
| 1 | taken entry "charged EXACTLY 22 CCK" (`test_a_taken_interrupt_is_the_whole_step`, :471) | 28 (3) → 28 (3) | 22 | **28** | 28 | yes: IACK 7 CCK (phase 3), anchor at 35 is odd → 1 slot-parity CCK before the chip-RAM vector read (H-3), + 20 → 28 |
| 2 | "FIVE granted word bus cycles" (same test, :495) | — | 5 | **6** | 6 | yes: +1, the IACK |
| 3 | "those five cycles cost 10 CCK of real bus time … remainder 22 − 10 = 12" (same test, :500) | 28 (3) → 28 (3) | 10 | **18** | 18 | yes: IACK 7 + 1 slot-parity CCK + the five 2-CCK cycles; the nominal remainder becomes 22 − 12 = 10 |
| 4 | "the entry's five granted word cycles are its whole real bus traffic" (`test_the_entry_s_real_accesses_are_the_recorded_difference`, :551) | — | 5 | **6** | 6 | yes: the IACK is real traffic |
| 5 | stopped-CPU exit "22 CCK PLUS one parity-denial CCK" (`test_stop_exits_only_through_a_taken_interrupt`, :689) | 23 (3) → 23 (3) | 23 | **27** | 29 | yes: the ESYNC IACK needs no slot, so the base's parity denial disappears; IACK 7, anchor 30 even, + 20 → 27 |
| 6 | level-7 entry "charged X-C7's 22 CCK" (`test_level_7_is_edge_triggered_and_does_not_retrigger`, :740) | 20 (0) → 20 (0) | 22 | **26** | 26 | yes: IACK 5, anchor 25 odd → +1, + 20 |
| 7 | "dropping the level and re-raising it DOES retrigger" (same test, :765) | 48 (3) → 52 (2) | 22 | **28** | 30 | yes: IACK 8, anchor 60 even, + 20 (the boundary moved because the earlier entry grew) |
| 8 | "level 6 above a zero mask is taken" (`test_levels_one_to_six_are_level_sensitive`, :786) | 28 (3) → 28 (3) | 22 | **28** | 28 | yes, as #1 |
| 9 | "a HELD level 6 retriggers" (same test, :796) | 58 (3) → 64 (4) | 22 | **26** | 28 | yes: IACK 6, anchor 70 even, + 20 |

Every entry-length check moved by **+4..+6 CCK** (P0), inside the
predicted +3..+8 (E part +3..+7, plus at most one slot-parity CCK). Checks
7 and 9 conjoin the length with a PC test; the PC half passes (the
retrigger still happens). The other 126 checks of the suite pass, among
them X-C7's own publication (44(5/3), CONVENTION), X-P16's write count
and the 4(r+w) ≤ n invariant.

**Correction, 2026-09-11 (Gate 2 attempt 1, C-1a): the inventory was
taken from the failing set, which is the Family A corollary (b) defect.**
Swept from the suite itself instead (every CHECK over `X_C7_*`, `ENTRY_*`
or the X-C7 kind; `grep -n` on the file), the assertions that encode the
entry shape A1 changes are **eleven**, not nine. The two extra ones pass
on the scratch only because they compare constants:
- **:503**, `X_C7_TOTAL_CCK - ENTRY_GRANTED_CCK == ENTRY_REMAINDER_CCK`
  (22 − 10 = 12; under A1 it is six cycles, 12 CCK, remainder 10);
- **:556**, `r == ENTRY_REAL_READS + 3u`, narrated "the
  interrupt-acknowledge cycle this model does not perform at all". That is
  false under A1. Once `ENTRY_REAL_READS` becomes 3 (as :551's revision
  needs), the check must become `+ 2u`.

With X-C7 published EXACT (ADR-0024 A1.2.3, revision 2), three kind checks
join the set: :464 and :694 in this suite, and one in R0326's
`test_cpu_timing_exposure.c`
(`test_the_interrupt_primitive_publishes_convention_x_c7`, :756, check at
:782).

**Re-measured on `main` at `246fe66c`** with the EXACT scratch
(`evidence/scratch_iack_rev2.diff`, which also rejects a level outside
1..7). Of 170 `verify` commands, the base passes 170. The scratch fails
exactly two (`evidence/verify/rev2_*`):
- `test_machine_boundary_poll`: 11 checks (the CHECK statements at :464,
  :471, :495, :500, :551, :689, :694, :740, :765, :786, :796);
- `test_cpu_timing_exposure`: 1 check (:782).

**The true casualty set is 14 assertions**, plus the constants at :96–115:
- 13 in R0353's suite (the 11 failing, plus :503 and :556);
- 1 in R0326's.

No golden moves.

**Disposition:** these are **assertions of a frozen release's suite
(R0353), not goldens** *[2026-09-11, Gate 2 attempt 2 M-6: more exactly,
of the LIVE regression suite R0353 contributed — R0353's frozen record
(its folder, its `tests/README.md`, its freeze commit) is not touched;
ADR-0024 A1.2.6 states the governing reading of Manifest §36.2. A1.2.6
also names three premise checks (:444, :677, :702) re-narrated with their
conditions unchanged — `evidence/verify/rev3_suite_entry_sweep.txt`; the
name sweep's raw output is `evidence/verify/rev2_name_sweep_*.txt`]*. They are exact-CCK statements of the convention
this release overturns, so their revision is the release's named
casualty — the ADR-0024 precedent ("Named casualties:
`test_memory_map.c:561-565` … pinned deliberately"). Gate 3 re-derives
them from the model's rule (`20 + dur(cck mod 5) + slot wait`, per
boundary), not from observed output.

## 3. Which suites are exposed at all

The instrumented build (`AM_R0451_COUNT`) ran every `verify` suite and
reported every acknowledge it performed (`evidence/verify/iack_exposure_per_suite.txt`):

| suite | bus-attached entries | IACK lengths (CCK: count) | outcome |
|---|---|---|---|
| `test_machine_boundary_poll` | 11 | 5:1 6:1 7:6 8:1 9:2 | **9 checks fail** (§2) |
| `test_machine_interrupts` (R0407) | 11 | 5:3 6:1 7:1 8:6 | pass — written ordering-only, by design (ADR-0024 Context) |
| `test_agnus_skeleton` | 1 | 6:1 | pass — asserts PC = handler |
| `test_copper` (group 8, list → autovector) | 1 | 6:1 | pass — asserts PC = handler |
| `test_interlace_timing` (COPER handler swaps lists) | 1 | 5:1 | pass — asserts list behaviour, not entry time |
| the other 154 suite binaries | **0** | — | pass |

`test_cpu_interrupt`, `test_cpu_timing_exposure` and the other CPU-level
suites run at the bench posture (no bus): the acknowledge is a no-op
there, as every accessor is, and they cannot move. `test_esync_access`
takes no interrupt entry. **Placement P1** (`evidence/verify/iack_exposure_placement1.txt`):
the same five suites, the same single failure, the same nine checks — the
blast radius does not depend on the placement Gate 1 chooses.

## 4. Goldens and frozen guests

**The 66 golden files, by family, and why none moves:**

| family | files | consumer | acknowledges during the run | result (scratch) |
|---|---|---|---|---|
| `audio_state_*` | 15 | `test_audio_quiescence` | 0 | identical |
| `audio_output_sineramp` | 1 | `test_audio_output` | 0 | identical |
| `serial_state_*` | 18 | `test_serial_quiescence` | 0 | identical |
| `denise_state_*` | 24 | `test_denise_quiescence` | 0 | identical |
| `denise_trace_{rulez,busy,busyreal}` | 3 | `test_denise_trace` (2,000,000 steps × 3 guests) | 0 | identical |
| `rulez68k` / `busy68k` / `busyreal68k` | 3 | `am68k_timed_check` (outside `verify`; `rulez68k.golden` is also the TARGET golden) | 0 | identical line timestamps (below) |
| `golden_smoke.txt` / `golden_suite.txt` | 2 | `execution68k` (outside `verify`; m68k cross toolchain present, run) | 0 | "both guests matched their golden output" (`evidence/guests/execution68k_{base,cnt}.log`) |

None of these records an interrupt entry: the state goldens' scenarios
present levels but never take them, and the three frozen guests run with
the reset SR ($2700, mask 7) and never write INTENA — measured, not
inferred: the instrumented build reports zero acknowledges for each.

**The frozen guests, Release builds (`evidence/guests/`):**

| guest | steps | CCK to STOP | line timestamps vs golden | acknowledges |
|---|---|---|---|---|
| `rulez68k` | 26,916,013 | 134,782,603 | identical, base and scratch | 0 |
| `busy68k` | 26,885,971 | 134,784,170 | identical, base and scratch | 0 |
| `busyreal68k` | 26,885,971 | 134,784,170 | identical, base and scratch | 0 |

(Steps and CCK identical between base and scratch for all three.)

So the answer to question 3 is: **no golden must be regenerated**; the
change is confined to one suite's exact assertions. (Had Gate 1 chosen to
change something else — e.g. make the X-C7 cell's kind EXACT — the one
extra site would be `test_cpu_timing_exposure`'s publication check, again
a suite, not a golden.)

## 5. Kickstart 1.3 — the interrupt-heavy measurement

*[Re-measured 2026-09-11 (Gate 2 attempt 2, C-2): the figures below were
taken at `b2ba6bfd` with R0449's then-uncommitted LINE patch ("lf"), before
R0450 (the ratified LINE fix) and R0452 (the disk sense lines in the model)
merged. Re-run on `main` at `633cf84e` with no patch
(`evidence/kickstart/ks_iack_rev2.c`, which drops the instrument's own
sense-line emulation because the model now derives the lines, and accepts
the Interrupt cell at kind EXACT; outputs `evidence/kickstart/rev2_main_633cf84e_*`),
1000 frames each:*

| | base | scratch rev 2 P0 (EXACT) | scratch rev 2 P1 |
|---|---|---|---|
| entries (L1/L2/L3) | 1064 (157/16/891) | 1066 (159/16/891) | 1066 (159/16/891) |
| uncontended (16–31 CCK) | 730, mean 22.04 (22:702 23:27 24:1) | 717, mean 27.63 (25:1 26:255 27:10 28:318 29:7 30:126) | 718 |
| IACK lengths (CCK: n) | — | 5:174 6:200 7:283 8:179 9:230 (mean 7.09) | — |
| starved entries (≈ 35,000–37,000 CCK) | 2 | 4 | 2 |
| first bitplane-DMA switch-off | frame 321 | frame 326 | frame 321 |
| display enabled (the hand) | frame 394 | frame 394 | frame 395 |
| frame hash at 400 / 700 / 1000 | `8cb947e0…` | `8cb947e0…` | `8cb947e0…` |
| wall, 1000 frames (single run) | 2.557 s | 2.540 s | 2.557 s |

*The "+ lf" outputs below are line-identical to these runs. Two figures
below come from different runs and so differ: the uncontended mean (22.08
→ 27.22) and the IACK histogram (5:251 … 9:223, mean 6.92) were taken from
the no-LINE-fix runs, and the wall times below are five-run means. On the
current base the uncontended mean is 22.04 → 27.63 at P0 (27.64 at P1:
19,842 / 718) and the IACK histogram is 5:174 6:200 7:283 8:179 9:230. ADR-0024 A1.4 cites these.
(Wording corrected 2026-09-11, Gate 2 attempt 3 M-1.)]*

The only real interrupt-driven workload on hand: the Kickstart 1.3 ROM,
read from its path OUTSIDE the tree (sha256 `ee05862d…`, never copied),
run for **1000 PAL frames (20 s of Amiga time)** by
`evidence/kickstart/ks_iack.c` — the R0449 research instrument's shape
(`research/Historical_Boot_Readiness/tools/ks_gated.c`, ADR-0055 rev 2's
gated sense lines emulated identically), which additionally identifies
every interrupt entry airtightly (published X-C7 cell, PC = the level's
autovector, the pushed SR and PC equal to the pre-step ones) and hashes
every displayed frame. Logs are evidence of model + ROM, never a hardware
source (milestone rule 2). Runs: base and scratch on `main`, and base and
scratch with R0449's committed LINE-mode scratch correction applied
(`releases/R0449_Kickstart_Cold_Start/tests/host/gate0_hand/patched_model.diff`,
"lf"), which is what lets the ROM draw the hand.

| | base | scratch P0 | base + lf | scratch P0 + lf | scratch P1 + lf |
|---|---|---|---|---|---|
| interrupt entries (L1 / L2 / L3) | 1062 (157/14/891) | 1064 (159/14/891) | 1064 (157/16/891) | 1066 (159/16/891) | 1066 (159/16/891) |
| IACK length histogram (CCK: n) | — | **5:251 6:224 7:173 8:193 9:223** (instrumented run, identical trajectory) | — | — | — |
| uncontended entries (16–31 CCK) | 427, mean **22.08** (22:396 23:30 24:1) | 429, mean **27.22** (25:2 26:230 27:10 28:113 29:5 30:69) | 730 | 717 | 718 |
| contended entries (64–127 CCK; P1 also 3 at 128–255) | 625 | 622 | 320 | 332 | 327 |
| CPU starved for ≈ 35,000–37,000 CCK inside the entry (a long blit) | 2 | 4 | 2 | 4 | 2 |
| bitplane DMA first switched off (sampled at frame end) | frame 321 | **frame 326** | 321 | **326** | 321 |
| display enabled (the hand; sampled at frame end) | — (no LINE fix) | — | **frame 394** | **frame 394** | frame 395 |
| frame hash at frames 400 / 700 / 1000 | `469de21a…` | `469de21a…` | `8cb947e0…` | **`8cb947e0…`** | `8cb947e0…` |
| wall, 1000 frames, Release (5 alternating runs, lf) | — | — | 2.548–2.629 s (mean 2.574) | 2.522–2.618 s (mean 2.549) | — |

Read-out:

- **Per entry.** The acknowledge spreads over all five E phases (as CC-11
  predicts for a program that is not E-locked): mean IACK 6.92 CCK, i.e.
  **+4.92 CCK** of E wait over the nominal 2. Uncontended entries become
  25..30 CCK (**+5.14 CCK mean**) and fall mostly on EVEN totals (26, 28,
  30), because an anchor on an odd CCK costs the next chip-RAM cycle one
  slot-parity CCK — the same composition every CIA access has had since
  R0408.
- **Under DMA contention the cost is partly hidden:** the longest
  non-starved entry shortens (base 124/101 CCK → scratch 96 CCK), because
  the blitter and bitplane DMA progress during the E wait instead of
  during the stack pushes. Over all 1060 non-starved entries the net is
  **+0.8 CCK per entry**; the starved entries (2 vs 4) are trajectory
  coincidences with long nasty-mode blits, not a per-entry cost.
- **Machine-time share:** even at the uncontended +5.1 CCK, 1064 entries
  in 70.8 M CCK is **0.008 %** — the R0449 F-KS6 estimate ("well under
  0.1 %") holds, MEASURED.
- **The boot's result does not change; its intermediate timeline does.**
  The hand appears at the same frame and is pixel-identical at frames
  400/700/1000; one intermediate ROM event (the first bitplane-DMA
  switch-off) moves by **5 frames** (321 → 326). (The instrument samples
  DMACON once per frame, so these are frame numbers, not write instants.)
  P1 moves the display-enable by a whole frame
  (394 → 395) while restoring 321. HYPOTHESIS (not investigated, model +
  ROM evidence only): an ordering race in the ROM between VBlank-counted
  waits and blitter/interrupt completion — which is exactly the class of
  timing the E-synchronized acknowledge exists to get right, and a reason
  to fix the placement convention deliberately at Gate 1.
- **Wall time:** no measurable effect (the scratch was faster in 4 of 5
  alternating runs — noise). The frozen guests take no interrupts, so
  their path is literally unchanged (busyreal 4.887–4.951 s base vs
  4.898–4.927 s scratch, three alternating runs each).

## 6. Target-visible effect

None found at the resolution this release can measure on the host: the
target golden (`rulez68k.golden`) is unchanged (the guest takes no
interrupts), and the Kickstart hand screen R0449's target session will
capture is pixel-identical. **Gates 3–5 can be host-only**; if R0451
freezes before R0449's target session, that session exercises it for
free.

## 7. Everything else that goes stale — the repository sweep

Pattern `X-C7|X_C7|x_c7|44\(5/3\)|X-P16|X_P16|H-6\b|\bIACK\b|interrupt[- ]acknowledge`
over all tracked files outside `releases/` (inside `releases/`, only
frozen folders R0325, R0352, R0353, R0354, R0367, R0408, R0425, R0436 hit
— never edited, §11.2 *[corrected 2026-09-11, Gate 2 attempt 1 B-1: the
rule is Manifest §36.2; §11.2 is the authority order]*). Live sites Gate 3 must touch or annotate:

| file (hits) | what goes stale |
|---|---|
| `src/machine/am_cpu.c` (13) | the X-C7 block (:1419–1443: "no duration formula … without Appendix B's figures", "H-6 stays OPEN", "real counts are (2/3)"); :1721 (vectors 24–31 excluded "until H-6"); :2036 (the publication comment) |
| `src/machine/am_machine.c` (2) | :323 clause-(ii) comment (the published value and what is charged) |
| `include/aminds/am_cpu.h` (11) | `last_instruction_timing` contract (:19284–19290, "H-6 … stays OPEN"), :19661–19664, :19705–19732 |
| `include/aminds/am_machine.h` (4) | :252–253, :313–315 |
| `include/aminds/am_bus.h` (1) | :252 (H-6 in the event-accurate list) and the ESYNC class doc (a CPU-space ESYNC cycle joins the CIA windows) |
| `include/aminds/am_memory.h` | the new entry point's contract (none today) |
| `tests/machine/test_machine_boundary_poll.c` (38) | the nine checks of §2 and their narration *[2026-09-11: thirteen assertions and the constants at :96–115, per §2's correction]* |
| `tests/machine/test_cpu_timing_exposure.c` (10) | narration of X-C7/H-6 (the check itself passes) *[2026-09-11: with X-C7 EXACT, the check at :782 is a casualty, per §2's correction]* |
| `src/machine/am_memory.c` file header (:11-37) *[added 2026-09-11, Gate 2 attempt 1 C-6]* | "the six public accessors … the CPU's TIMED bus-cycle path" (a seventh timed entry joins) and the CIA rows as ESYNC's only members |
| `src/machine/am_machine.c` (:317-319) *[added 2026-09-11, C-6]* | "its frame pushes and vector read already ran as timed bus cycles through the six accessors" |
| the "six accessors are the CPU's bus path" premise and the `--wrap` harnesses *[added 2026-09-11, Gate 2 attempt 3 C-3]* | 98 hits, each dispositioned in `evidence/verify/rev4_six_accessor_sweep.txt`: 9 stale sites (ADR-0015 D3 :208-209; `am_memory.h:41`, `:331-332`, `:458`; `am_memory.c:11`, `:935`; `am_machine.c:319`) go on Gate 3's list (ADR-0024 A1 Amends item 10); 70 harness lines (`memfault`, `vecmem`, `test_cpu_timing_access_count`, their CMake link lines) are a coupling residual (A1.7) — nothing moves today |
| `tests/check_bus_discipline.sh` *[added 2026-09-11, C-5]* | check (3)'s pattern learns `am_memory_iack_cycle`; a sibling of check (1) confines its calls to `am_cpu.c` |
| `tests/machine/test_esync_access.c` (2) | :47–49 ("ADR-0024 D5 keeps X-C7's printed 44(5/3)") |
| `tests/machine/test_cpu_interrupt.c` (1), `test_machine_timed_bus.c` (1), `test_cpu_timing_miscellaneous.c` (1) | narration only (the last is CHK's own 44(5/3), a coincidence of value — not affected) |
| `CMakeLists.txt` (4) | R0353 suite comment and echo label |
| ADRs 0012 (1), 0013 (5), 0014 (3), 0015 (8), 0022 (3), 0023 (1), 0024 (16), 0035 (8) | annotations per the amendment (0024 D5 re-decided; 0015 D10 X-C7 re-based; 0013 D3's H-6 clause; 0035's X-P16 "PARTIAL" status) |
| `HISTORICAL_BOOT_MILESTONE_STATE.md` (5), `docs/roadmap_v1_4_covering_note.md` (6), `research/Historical_Boot_Readiness/findings.md` (6) | the H-6 row and its mentions |
| closed state files (`MACHINE_TIMING…` 15, `CUSTOM_CHIPSET…` 6, `CORRECTNESS_CAMPAIGN…` 6, `CPU_MILESTONE…` 1), `PROMPT_CAMPAIGN_LEDGER.md` (2) | closed history — not edited; the live register carries the discharge |

**One observation outside this release's scope, recorded so it is not
lost:** ADR-0035 D4/D5 says exception entry "supplies the handler-prefetch
pair" and that X-P16 "reaches (4/3)"; the model as shipped performs **2
reads + 3 writes** inside the entry step (measured: five granted word
cycles, the frozen suite's own assertion, which passes on `main`). With
the acknowledge the entry becomes **3 reads + 3 writes** against the
documented (5/3): the IACK half of X-P16 is discharged; the prefetch-pair
half is not where ADR-0035's text puts it. Gate 1 should state X-P16's
residual from the measurement, not from ADR-0035's sentence.

## 8. Answers to the release document's questions 2 and 3

**Question 2.** *[Superseded 2026-09-11 by §2's correction and ADR-0024
A1.2.6: 14 assertions in two live suites (13 in R0353's, 1 in R0326's with
X-C7 EXACT), plus 3 premise re-narrations; and §5's Kickstart figures are
re-measured on `main` at `633cf84e` — see the note at the head of §5.]*
Measured: one suite (`test_machine_boundary_poll`, 9
checks) changes; no golden; no frozen guest (zero entries); four other
exposed suites pass because they assert ordering. Every probed entry is
longer by +4..+6 CCK (range +3..+8 including one slot-parity CCK; the
release document's "6..19 clocks" is corrected in F-IA3), always the
expected sign; the Kickstart boot's uncontended entries grow by +5.14 CCK
on average and the machine-time share is 0.008 %.

**Question 3.** No golden must be regenerated. The change is confined to
exact assertions in one frozen release's suite *[2026-09-11: the live
suites R0353 and R0326 contributed — ADR-0024 A1.2.6]*, which the amendment names
as its casualties; no regeneration approval from Francesco is required by
this measurement.

## 9. Reproduction and cleanup

Everything ran in `scratchpad/r0451_work/` (tmpfs); the base and scratch
trees, all build directories and the decrypted PRM were deleted after the
measurements (tmpfs was at 90 % with two other releases building). To
reproduce: extract `b2ba6bfd` twice, apply `evidence/scratch_iack.diff`
to the second, configure both `-DCMAKE_BUILD_TYPE=Debug` (add
`-DCMAKE_C_FLAGS=-DAM_R0451_COUNT=1` for the exposure counts), run the
runner `gen_runner.py` generates from the `verify` target, and build
`evidence/kickstart/ks_iack.c` against each library with the ROM path as
its first argument.
