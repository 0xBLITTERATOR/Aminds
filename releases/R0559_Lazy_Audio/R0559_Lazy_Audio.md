# R0559 - Spooky Town in real time: the lazy audio countdown (R-SPEED-SPOOKY; R-BUS-LAZY, audio first)

**STATUS (2026-11-16): R0559 FROZEN (Gates 0-5 complete); merged to `main` at the freeze (`c25edc81`); shipped image `kernel8-r0559-shipped.img` (sha256 `a0c8f9dcfecd45efef2f8897e772a7d813248c640c07b82bf42b71e52cb23907`).** ADR-0041 Amendment A1 RATIFIED 2026-11-15 (*"R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"*) after three blind Gate 2 attempts on Opus (BLOCKED, BLOCKED, PASS). Gate 3 on Opus done, with two reworks after the board visit of 2026-11-15 (P1, then F1: `docs/gate3_implementation_notes.md` sections 14 and 15). The freeze record is `docs/gate5_freeze.md`; his words at the freeze: *"a: congela senza avvio (Recommended)"* (his choice among the options of the question put to him on 2026-11-16; `docs/gate5_freeze.md` has it whole). *(Before: this line said "Nothing ratified. No `src/`, `reference/` or test change. Gate 1 (the specification) follows his ratification", true only until the ratification and Gate 3 of 2026-11-15; Gate 0 (research) was done 2026-11-15 and revised through three blind Gate 2 attempts. Fixed, not worked around.)*

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), ledger row R0559. It follows R0558 (frozen 2026-11-15, merged `41b9694b`).

**Model.** Gate 0 ran on Sonnet 5.5 (the Gate Model Policy default). **Escalation verdict: genuinely new mechanism in the bus process (state deferred between observations): Gate 2 blind on `gate-architecture-review` (Opus), Gate 3 on `gate-new-mechanism-implementation` (Opus)**, decided once, here (`docs/research/r0559_lazy_audio/gate0_findings.md` section 10).

## Machine configuration baseline (Manifest section 10.2)

Amiga 500, OCS chipset, Motorola MC68000, 512 KB Chip RAM + 512 KB slow RAM as the shipped configuration has them, Kickstart 1.3 (rev 34.005, read in place from `/home/francesco/Amiga_ROM/`), the diskettes read in place from `/home/francesco/Amiga_Floppy/`. Board: Raspberry Pi 4, the shipped image with the substrate on (cores 1-3 released, Denise on core 1, the flip on core 2). Frozen Reference `8aa205e5` with its six corrections, last tag `frozen-reference-r0557`. The acceptance set: *State of the Art*, *Capricorn One*, *Workbench 1.3*; *Spooky Town* (`spooky_town_fixed.adf`) is the goal title.

## What opens it

His words, verbatim, 2026-11-14: *"R0558: Q1 b, Q2 audio"* (re-open R-BUS-LAZY with **the audio countdown first** and the CIA second), and on R0558's freeze: *"R0558 congela, R0559 apri"*. His goal, verbatim, 2026-11-09: *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*, read by rule L as restated 2026-11-14 (*"R0558: L1 c0, L2 5, A3 a"*): on the shipped image of *Spooky Town*, from power-on to the demo's end, every 5 s window reads `lead_min_us >= -5000`, `ratio=100`, `throttled=0`, and his ear hears no slow-down and no crackles.

R0558's board map (S1, `releases/R0558_Spooky_Core0/tests/target/sitting_2026-11-15/reading_row1.md`): core 0 (the bus process) never waits (`W_P` = 0 in every window); its own work is **100,088 cycles a line at t = 40 (103.8 % of B = 96,450)** and about 97,400 in the credits (t = 300-350), against 78-93 k elsewhere. The deficit is core 0's own work: at most 3.8 % of a line.

## Objective

Make the audio countdown cost nothing on the colour clocks on which no audio channel can do anything but count: **evaluate the period counter at its observation points, exact there**, in the bus process on core 0, with every output of the machine byte-identical to today's.

## Scope

1. **An amendment to ADR-0041** (A1, draft: `docs/adr_0041_a1_draft.md`): the deferred quantity (one field, `aud_percnt`), the state (a debt and a horizon), the tick, the payment, **the closed set of observation points** with a four-level structural check that holds the set closed and names what it cannot see, what is byte-identical and what changes.
2. **The code** (Gates 3): `include/aminds/am_chipset.h`, `src/machine/am_chipset.c`, `src/machine/am_machine.c` (the hash and `am_chipset_state_equal`), the HAL's `sizeof(am_machine_t)` figures, the suites that read the counter, `tests/check_audio_lazy_structure.sh`, `tests/check_hash_coverage.sh`'s table, the research tool `run_guest_hash.c`. Tests first (the differential harness and the mutants), then the code.
3. **The proofs, all mandatory (his Q6 of 2026-11-07):** the Oracle at epsilon = 0 on the titles, the whole-machine hash at every line (`--barrier-groups`), the per-cycle bus trace; **plus** (proposed, domande Q1) a differential harness against the Reference.
4. **One board sitting**, *Spooky Town* on the shipped F image read by rule L, and optionally one S1 boot (domande Q2).

## Exclusions

- **The lazy CIA** (R0545 C1, an ADR-0022 amendment of its own; his Q2 puts it second): not in this release.
- The Frozen Reference (no fidelity defect), Denise, the governor, the presentation, the R0556 +4.5 %, the t = 120 burst (R-SPEED-SPOOKY after this release).
- Any arc, request, interrupt, sample or slot claim of the audio engine: **none changes**. No arc of ADR-0029 is amended; its D1 (the field `aud_percnt`) and ADR-0041 D4's *identical state* are annotated in place, as the draft's Amends bullet says.

## Constraints

- No Fabricated Knowledge: every hardware claim is cited to the AHRM or marked unknown (findings section 3); the counter's intermediate values are not claimed to be unobservable on real hardware, and nothing depends on that.
- Scanline determinism (Manifest 4.4) and epsilon = 0: the output is identical, and the whole-machine hash at every line is identical to the unchanged machine's.
- Smallest correct change: one deferred field; the existing loop, arcs and quiescence gate are kept as they are.
- Board validation by Francesco alone.

## Expected behaviour

On the PC (the host): every output byte-identical (manifest, rows, audio, barrier stream with groups, bus trace, end state) on the four titles; core 0 cheaper by the figures in findings section 5. **The PC output of every title is expected to be identical, and the release says so before it measures.** On the board: an estimate only (findings section 8), read at the sitting.

## Completion criteria

1. ADR-0041 A1 ratified by Francesco after a blind Gate 2 on Opus (revisions and the review history kept out of the ratified text, as at R0467).
2. The tests of the draft's D8 written first and passing on the unmodified machine; then the code; **all mutants caught**, including the structural check's.
3. `tests/verify_repository.sh` green; the HAL's size assertions at the measured figure.
4. The Oracle at epsilon = 0, the per-line hash, the bus trace, the end-state digests: identical to the unchanged machine's on the four titles, serial and the cores schedule.
5. The board sitting (domande Q2) read and recorded; the shipped image changes by the bus code only.
6. The ledger (`SIMD_PATHS_MILESTONE_STATE.md`) and R-BUS-LAZY, R-SPEED-SPOOKY updated at the freeze.

## Documents

- `docs/research/r0559_lazy_audio/gate0_findings.md` - the Gate 0 research record (the audio countdown today, the observation points, the AHRM basis, the host measurements on four titles, the proofs, the risks, the escalation verdict).
- `docs/research/r0559_lazy_audio/evidence/` - the prototypes' diffs, the A/B tables, the counters, the Oracle and hash results, the board-flag disassembly.
- `releases/R0559_Lazy_Audio/docs/adr_0041_a1_draft.md` - the amendment, draft revision 4 (Gate 2 PASS, attempt 3).
- `releases/R0559_Lazy_Audio/docs/domande_ratifica.md` - the questions for Francesco, in Italian.
- `releases/R0559_Lazy_Audio/docs/gate2_review_1.md`, `gate2_review_2.md`, `gate2_review_3.md` and `gate2_response_1.md`, `gate2_response_2.md`, `gate2_response_3.md` - the three blind Gate 2 reviews (BLOCKED, BLOCKED, PASS) and the responses mapping each finding to its change.

## What Gate 0 found (one paragraph)

The audio countdown is a pure function of elapsed colour clocks, read by nothing between its events: of the 112 instructions the board's compiler spends on `aud_tick` each colour clock with four channels playing, 99 % of the channel visits do `percnt--` and nothing else. *Spooky Town* keeps four channels in output states on 98 % of the colour clocks, so the audio code is about 16 % of core 0's instructions on the board's unpaced windows. Deferring the decrement (a debt of skipped clocks and a horizon, both counted in calls, no clock read) skips 92 % of that title's colour clocks. On the host, with every output byte-identical (digests, the per-cycle bus trace, the Oracle and the per-line hash on four titles, a differential harness against the Reference over 80 million colour clocks that now observes after every write), core 0 falls by **8.8 % on *Spooky Town*** (8.3 % in the forest, 6.4 % in the credits), 9.1 % on *Capricorn One*, 6.4 % on *State of the Art* and nothing on *Workbench 1.3*. On the board the figure is an **estimate: about 6.5-12.5 k cycles a line against a worst-window deficit of 3.6 k; 6.5 k is not a floor** (layout effects exceed the deficit; the build is `-flto`). The set of places that read the deferred counter is small and closed (seven, tabulated in the draft, held by a four-level structural check); **the barrier reads the exact counters through a non-mutating accessor** (Gate 2 C1). **Gate 2's blind review (attempt 1) found that revision 1's claim that the mutant M3 was equivalent in effect was false**: a Copper DMACON write on the last colour clock of a line-closing step reaches the barrier with no audio tick in between, and the per-line hash then differs; revision 2 withdraws the claim, names the engine-order coupling, observes after every write, and only M9 remains equivalent. The t = 120 burst is not covered.

## Questions for Francesco (in Italian, short; recommendation in bold; the text is `docs/domande_ratifica.md`)

- **Q1.** Il test differenziale contro il Reference: a) obbligatorio, b) no (costo detto: tra i mutanti provati solo M10 poggia sul solo test, e così ogni difetto dell'orizzonte in un caso che i titoli non guidano). **Consiglio a).**
- **Q2.** La seduta sulla board: a) due avvii (F con la regola L e S1 per i cicli del core 0), b) solo F, c) nessuna; **più, indipendente, una riga di Oracolo sulla board (H *Spooky Town* o H *Capricorn One*, circa 4 minuti, niente da guardare), sì o no**: offerta **senza consiglio**, la tua regola resta in piedi (testo nelle domande). **Consiglio sulle opzioni a/b/c: a).**
- **Q3.** Se dopo R0559 la regola L non passa: a) apro R0560 (CIA pigro) senza richiesta, b) ti porto i numeri e decidi tu, c) il CIA dentro R0559. **Consiglio b).**

## Next

His ratification of the amendment and his answers to the questions; then Gate 1 (the specification, from the draft), the differential harness and the mutants first, then Gate 3 on Opus. Gate 2 is done.

## Folders (Manifest section 30.2)

`specs/`, `tests/host/`, `tests/target/`, `src/` are empty at Gate 0 (kept with `.gitkeep`); the release's new tests go in its own `tests/` (CLAUDE.md, 2026-09-22).
