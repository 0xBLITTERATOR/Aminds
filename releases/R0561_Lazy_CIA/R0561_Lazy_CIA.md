# R0561 - Spooky Town in real time: the lazy CIA (R-SPEED-SPOOKY; R-BUS-LAZY, the second half)

**Status: Gate 0 (research) done, 2026-11-16. Draft ADR-0022 Amendment A1 written (revision 1). NOT RATIFIED. Gate 2 has not run: by instruction it runs after R0559's Gate 3 code is in, so that it reviews against real code.** No `src/`, `reference/` or test change. Gate 1 (the specification) follows his ratification.

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), ledger row R0561 (opened 2026-11-16 by his *"Parallelo Si"*, beside R0559 and R0560; integration serialized after R0559; one board visit with stacked images). Branch `r0561-gate0`, cut from `main` `ea11ce18`.

**Model.** Gate 0 ran on Sonnet 5.5 (the Gate Model Policy default). **Escalation verdict: genuinely new mechanism in the bus process (a second deferred state, with an observation set of its own: readable counters, a readable one-shot START, PB6/PB7 outputs, the barrier hash): Gate 2 blind on `gate-architecture-review` (Opus), Gate 3 on `gate-new-mechanism-implementation` (Opus)**, decided once, here (`docs/research/r0561_lazy_cia/gate0_findings.md` section 10).

## Machine configuration baseline (Manifest section 10.2)

Amiga 500, OCS chipset, Motorola MC68000, 512 KB Chip RAM + 512 KB slow RAM as the shipped configuration has them, Kickstart 1.3 (rev 34.005, read in place from `/home/francesco/Amiga_ROM/`), the diskettes read in place from `/home/francesco/Amiga_Floppy/`. Board: Raspberry Pi 4, the shipped image with the substrate on (cores 1-3 released, Denise on core 1, the flip on core 2). Frozen Reference `8aa205e5` with its six corrections, last tag `frozen-reference-r0557`. The acceptance set: *State of the Art*, *Capricorn One*, *Workbench 1.3*; *Spooky Town* (`spooky_town_fixed.adf`) is the goal title.

## What opens it

His words, verbatim, 2026-11-16: *"Parallelo Si"*, after the session proposed R0560, R0561 and an idle-skip research in parallel, integration serialized after R0559, one board visit with stacked images. R0561 is the second half of R-BUS-LAZY (R0545's C1, R-A); his order at R0558 was *"R0558: Q1 b, Q2 audio"* (audio first, the CIA second). His goal, verbatim: *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*, read by rule L as restated 2026-11-14 (*"R0558: L1 c0, L2 5, A3 a"*): every 5 s window `lead_min_us >= -5000`, `ratio=100`, `throttled=0`, and his ear.

R0558's board map (S1): core 0 never waits; its own work is **100,088 cycles a line at t = 40 (103.8 % of B = 96,450)** and about 97,400 in the credits. **His Q3 b at R0559 stands** (*"if rule L still fails, bring me the numbers"*): this release is being prepared in parallel by his *"Parallelo Si"* and **may wait** if R0559 alone (or with R0560) suffices; `docs/domande_ratifica.md` Q1 puts exactly that to him.

## Objective

Make the CIAs cost nothing on the E clocks on which no timer can do anything but count: **apply the pair's E ticks at their observation points, exact there**, in the bus process on core 0, with every output of the machine byte-identical to today's.

## Scope

1. **An amendment to ADR-0022** (A1, draft: `docs/adr_0022_a1_draft.md`), written in the order of ADR-0041 A1.5 (cited, not restated): the deferred quantity, the state (a debt and a horizon of E ticks, in the chipset, `am_cia_t` unchanged), the tick, the payment, **the closed set of observation points** (eight), a four-level structural check designed against R0559's three reviews, the proofs, what is byte-identical.
2. **The code** (Gate 3): `include/aminds/am_chipset.h`, `include/aminds/am_cia.h`, `src/machine/am_chipset.c`, `src/machine/am_cia.c` (two new pure functions), `src/machine/am_memory.c` (two call sites), `src/machine/am_machine.c` (the hash and `am_chipset_state_equal`), the HAL's `sizeof(am_machine_t)` figures, the suites that read a CIA's fields directly, `tests/check_cia_lazy_structure.sh`, `tests/check_hash_coverage.sh`'s clause. Tests first (the differential harness and the mutants), then the code.
3. **The proofs, all mandatory (his Q6 of 2026-11-07):** the Oracle at epsilon = 0 on the titles, the whole-machine hash at every line (`--barrier-groups`, both CIAs included), the per-cycle bus trace; **plus** the differential harness against the Reference (the discipline of his R0559 Q1 a).
4. **The board**: one visit with stacked images (R0559; R0559 + R0560; R0559 + R0560 + R0561), each read by rule L on *Spooky Town* with R0558's S1 instrument by his choice (domande Q3). By his rule the acceptance titles' board rows are skipped when the PC output is identical (*"quando sul PC le immagini sono identiche saltiamo il test sulla board"*, then *"a"*), and his *"Oracolo no"* for R0559 is carried.

## Exclusions

- **The audio countdown** (R0559), **`bpl_tick`** (R0560), the TOD (one call a line), the INTREQ latch (every clock), the governor, Denise, the presentation, the Reference (no fidelity defect).
- Any arc, effect or timing of the 8520 model: **none changes**. `am_cia_e_tick` is the unchanged reference code and the only code that executes an underflow.
- The CNT-edge input to Timer A and the SDR output direction (ADR-0022 D5's deferrals): untouched; R-LC-TIMER-OUT names the one future change that would invalidate the design.

## Constraints

- No Fabricated Knowledge: every hardware claim is cited to the AHRM or marked unknown (findings section 3); the amendment claims the equivalence of the model, not of the silicon.
- Scanline determinism (Manifest 4.4) and epsilon = 0.
- Smallest correct change: one deferred state (the E tick), two new pure functions in `am_cia.c`, the 8520 model untouched.
- Board validation by Francesco alone.

## Expected behaviour

On the PC: every output byte-identical (manifest, rows, audio, barrier stream with groups, bus trace, end state) on the four titles, alone and stacked on R0559; core 0 cheaper by the figures in findings section 5. **The PC output of every title is expected to be identical, and the release says so before it measures.** On the board: an estimate (findings section 8) that is **smaller than R0559's** and that, by instruction count, does not close the gap at t = 40 alone.

## Completion criteria

1. ADR-0022 A1 ratified by Francesco after a blind Gate 2 on Opus (revision history kept out of the ratified text).
2. The tests of the draft's D8 written first and passing on the unmodified machine; then the code; **all mutants caught**, including the structural check's.
3. `tests/verify_repository.sh` green; the HAL's size assertions at the measured figure.
4. The Oracle at epsilon = 0, the per-line hash, the bus trace, the end-state digests: identical to the unchanged machine's on the four titles, serial and the cores schedule (both delay seeds), **alone and stacked on R0559**.
5. The board visit read and recorded (domande Q1 decides whether R0561 is on it).
6. The ledger and R-BUS-LAZY, R-SPEED-SPOOKY updated at the freeze.

## Documents

- `docs/research/r0561_lazy_cia/gate0_findings.md` - the research record (the CIAs today, the AHRM basis, the observation points, the design, the host measurements alone and on R0559's prototype, the proofs, the mutants, the dependencies, the escalation verdict).
- `docs/research/r0561_lazy_cia/evidence/` - the prototype diffs, the A/B tables, the harness and its results, the mutants, the board-flag disassembly.
- `releases/R0561_Lazy_CIA/docs/adr_0022_a1_draft.md` - the amendment, draft revision 1.
- `releases/R0561_Lazy_CIA/docs/domande_ratifica.md` - the questions for Francesco, in Italian.

## What Gate 0 found (one paragraph)

@@FOUND@@

## Questions for Francesco (in Italian; the text is `docs/domande_ratifica.md`)

@@QUESTIONS@@

## Next

His answers; then Gate 2 (blind, Opus) **after R0559's Gate 3 code is in**; then Gate 1 and Gate 3 on Opus, tests first. Not before.

## Folders (Manifest section 30.2)

`specs/`, `tests/host/`, `tests/target/`, `src/` are empty at Gate 0 (kept with `.gitkeep`); the release's new tests go in its own `tests/` (CLAUDE.md, 2026-09-22).
