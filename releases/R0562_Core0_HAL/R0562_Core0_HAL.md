# R0562 - Spooky Town in real time: what core 0 does outside the colour-clock loop (R-SPEED-SPOOKY)

**STATUS (2026-11-16): R0562 A FROZEN (Gates 0-5 complete for the instrument and proposal A); merged to `main` at the freeze (`c25edc81`); shipped image `kernel8-r0559-shipped.img` (sha256 `a0c8f9dcfecd45efef2f8897e772a7d813248c640c07b82bf42b71e52cb23907`).** ADR-0066 Amendment A2 (proposal A: the record digests only while a line is attached) RATIFIED 2026-11-15 (*"R0562 A: ratifico"*), Gate 2 on Sonnet PASS at attempt 2, Gate 3 on Sonnet done. ADR-0085 Amendment A4 (the core-0 probe, HAL-only, research option off by default) RATIFIED 2026-11-15 (*"R0562 A4: ratifico e R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"*), Gate 2 on Sonnet PASS at attempt 2 after attempt 1 BLOCKED. **Proposal B (the clean on core 2) is PARKED** by his *"Q2 b"* (2026-11-15) as R-CLEAN-CORE2: the probe read the clean at 2,083 cycles a line, B's Gate 2 attempt 1 stands BLOCKED (10 findings) and its draft `docs/adr_0084_a_clean_core2_draft.md` stays at revision 1, NOT RATIFIED. **Proposal C is HELD** as R-PRES-CORE3 (not proposed). The freeze record is `docs/gate5_freeze.md`; his words at the freeze: *"a: congela senza avvio (Recommended)"* (his choice among the options of the question put to him on 2026-11-16; `docs/gate5_freeze.md` has it whole). *(Before: "Gate 0 (research) done, 2026-11-15. Two ADR amendment drafts written (revision 1). NOTHING RATIFIED. Gate 2 has not run. No `src/`, `reference/`, `include/` or test change on this branch.", true only until 2026-11-15's ratifications and Gate 3. Fixed, not worked around.)*

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), ledger row R0562, opened 2026-11-15 by his *"ok parrallellizza al massimo"* (as recorded in the ledger commit `47b79262`). Branch `r0562-gate0`, cut from `main` `47b79262`. Findings: `docs/research/r0562_core0_hal/gate0_findings.md`; evidence beside it.

## Machine configuration baseline (Manifest section 10.2)

Amiga 500, OCS chipset, Motorola MC68000, 512 KB Chip RAM + 512 KB slow RAM as the shipped configuration has them, Kickstart 1.3 (rev 34.005, read in place from `/home/francesco/Amiga_ROM/`, never copied), the diskettes read in place from `/home/francesco/Amiga_Floppy/`. Board: Raspberry Pi 4, the shipped image (`kernel8-r0557-shipped.img`: the cores schedule, Denise on core 1, the flip on core 2, `AMINDS_FLIP_CUT` on), 1080p50 (`config.txt`). No ROM or ADF byte is in this release's evidence.

## What opens it

His goal, verbatim, 2026-11-09: *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*, read by rule L as restated 2026-11-14 (*"R0558: L1 c0, L2 5, A3 a"*): every 5 s window `lead_min_us >= -5000`, `ratio=100`, `throttled=0`, and his ear. R0558's S1 map: core 0 never waits; its own work is **100,088 cycles a line at t = 40 (103.8 % of B = 96,450)**, about 101 % in the credits. The bus loop itself is the target of R0559 (the lazy audio countdown), R0560 (`bpl_tick`) and R0561 (the lazy CIA). **This release's question is everything else core 0 does each line.**

## Objective

Say what core 0 does outside the colour-clock loop, what each part costs on the board, and which parts can leave core 0 or stop being done, within Manifest v2.2 section 17 and the ratified ADRs, **proposing only** (section 6.3).

## Result (Gate 0)

1. The total is **not small**: about 15-23 k cycles a line (15-24 % of B) [estimated; 5.0-5.3 k of it measured on three titles by R0537, 9.3 k on *Workbench 1.3*], against a deficit of 3.6 k.
2. Two items that no capture separates are the largest: **the picture's cache clean** (6.0-8.3 k, computed from a floor) and **the record digests** that the shipped image computes and nothing reads (1.4-3.9 k, estimated).
3. **A**: compute the record digests only while a line is attached (`am_bus.c`; no core moves). **B**: do the clean on core 2 (HAL only; amends his ADR-0084 D4.7 and F6). **C** (not now): the presentation worker on core 3. Paula's output, the governor, the input and disk halves: not worth moving.
4. Escalation: A and the instrument on Sonnet; **B and C need Gate 2 blind on Opus and Gate 3 on Opus**.

## Scope (proposed; his decision, `docs/domande_ratifica.md`)

1. **An instrument** (research option, off by default, on the flip-core image): `CNTPCT` brackets around the clean, the sink, the drain, the digests and `am_bus_present`; one boot of *Spooky Town* (his), riding the stacked visit of R0559-R0561.
2. **A** - an ADR-0066 Amendment (draft `docs/adr_0066_a2_digest_draft.md`) and `am_bus.c`; the proofs: a differential with the line detached against attached on the four titles (end state hash, rows, audio), the Oracle at epsilon = 0, the whole-machine hash at every line with a line attached (his Q6 of 2026-11-07), the existing tests amended where they read a digest after a no-line run.
3. **B** - an ADR-0084 Amendment (draft `docs/adr_0084_a_clean_core2_draft.md`) and the HAL files; the proofs: the explorer with the clean's ordering modelled, host thread tests, `check_smp_flip.sh` amended (F6, F9), the host Oracle with cores, one board sitting by him.
4. **C** is not in scope now; it is held as R-PRES-CORE3 with the trigger of section 8.

## Exclusions

The colour-clock loop and what the other three releases touch: **the audio countdown** (R0559), **`bpl_tick`** (R0560), **the CIAs** (R0561); **Denise** (core 1); **the step glue in `am_machine.c`/`am_bus.c`** (1.7-4.3 k, estimated, the largest unmeasured item after the clean; it is sized by the instrument and is a follow-on after R0559's and R0561's code is merged, since all three edit `am_machine.c`); **Paula's output** (ADR-0080 D8); **the audio cadence** (R-SPOOKY-CATH-AUDIO is open); the Frozen Reference (no fidelity defect).

## Constraints

- Scanline determinism (Manifest 4.4) and epsilon = 0: nothing in `src/machine` changes what the machine computes; `reference/` and `include/` are untouched (A touches one machine file, three lines).
- No Fabricated Knowledge: the clean's cost is a computed floor, the digests' cycles a byte an assumption; both are marked and the instrument reads them.
- Smallest correct change; C is not built until A, B and the other releases are read.
- Board validation by Francesco alone; the images are built by the session, the sitting is his.

## Expected behaviour

On the PC: every output of the machine byte-identical to today's on the four titles (manifest, rows, audio, barriers with a line attached, bus trace). On the board: core 0 cheaper by the figures above; if the stacked releases do not pass rule L the numbers go to him (his R0559 Q3 b).

## Tests (Gate 3, written first, in this release's own `tests/`)

To be specified at Gate 1: A's differential harness and mutants (a digest computed with no line; a digest skipped with a line), the structure rule that no reader of `rec->digest` exists outside `den_retain`; B's explorer extension and its mutants (the publication before the clean; the post before the clean), the F6/F9 scan; the instrument's grammar rows.

## Register

Carries R-SPEED-SPOOKY (SIMD Paths). Proposes two rows: **R-STEP-GLUE** (the per-step driver glue, 1.7-4.3 k estimated, owner: the instrument's reading) and **R-PRES-CORE3** (the presentation worker, trigger: A, B and R0559-R0561 stacked fail rule L). Closes nothing.

## Next

His answers to `docs/domande_ratifica.md`; then Gate 1 (specification) for what he chooses; Gate 2 for B on Opus after the instrument's reading if he asks for it first. Nothing is merged to `main` before he says so.
