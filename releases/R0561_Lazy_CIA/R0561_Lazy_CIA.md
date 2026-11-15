# R0561 - Spooky Town in real time: the lazy CIA (R-SPEED-SPOOKY; R-BUS-LAZY, the second half)

**Status: Gate 0 (research) done. Gate 2 PASS (attempt 3, Opus, 2026-11-15), awaiting ratification. Draft ADR-0022 Amendment A1, revision 4. NOT RATIFIED. Gate 2 attempt 1 (blind, Opus, against R0559's real Gate 3 code) returned BLOCKED (`docs/gate2_review_1.md`; answered in `docs/gate2_response_1.md`), so did attempt 2 (`docs/gate2_review_2.md`; answered in `docs/gate2_response_2.md`, revision 3), and attempt 3 PASSED with eight non-blocking findings (`docs/gate2_review_3.md`; answered in `docs/gate2_response_3.md`, revision 4).** No `src/`, `reference/` or test change. Gate 1 (the specification) follows his ratification.

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), ledger row R0561 (opened 2026-11-15 by his *"Parallelo Si"*, beside R0559, R0560 (which ended at Gate 0 by his *"R0560: Q1 c; Q3 a; Q4 a"*, 2026-11-15, and is not integrated) and R0562; integration serialized after R0559; one board visit with stacked images). Branch `r0561-gate0`, cut from `main` `ea11ce18`.

**Model.** Gate 0 ran on Sonnet 5.5 (the Gate Model Policy default). **Escalation verdict: genuinely new mechanism in the bus process (a second deferred state, with an observation set of its own: readable counters, a readable one-shot START, PB6/PB7 outputs, the barrier hash): Gate 2 blind on `gate-architecture-review` (Opus), Gate 3 on `gate-new-mechanism-implementation` (Opus)**, decided once, here (`docs/research/r0561_lazy_cia/gate0_findings.md` section 10).

## Machine configuration baseline (Manifest section 10.2)

Amiga 500, OCS chipset, Motorola MC68000, 512 KB Chip RAM + 512 KB slow RAM as the shipped configuration has them, Kickstart 1.3 (rev 34.005, read in place from `/home/francesco/Amiga_ROM/`), the diskettes read in place from `/home/francesco/Amiga_Floppy/`. Board: Raspberry Pi 4, the shipped image with the substrate on (cores 1-3 released, Denise on core 1, the flip on core 2). Frozen Reference `8aa205e5` with its six corrections, last tag `frozen-reference-r0557`. The acceptance set: *State of the Art*, *Capricorn One*, *Workbench 1.3*; *Spooky Town* (`spooky_town_fixed.adf`) is the goal title.

## What opens it

His words, verbatim, 2026-11-15: *"Parallelo Si"*, after the session proposed R0560, R0561 and an idle-skip research in parallel (R0560 has since ended at Gate 0, above), integration serialized after R0559, one board visit with stacked images. R0561 is the second half of R-BUS-LAZY (R0545's C1, R-A); his order at R0558 was *"R0558: Q1 b, Q2 audio, Q3 a, Q4 a, Q5 sì, Q6 sì, Q7 sì"* (in full; audio first, the CIA second). His goal, verbatim: *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*, read by rule L as restated 2026-11-14 (*"R0558: L1 c0, L2 5, A3 a"*): every 5 s window `lead_min_us >= -5000`, `ratio=100`, `throttled=0`, and his ear.

R0558's board map (S1): core 0 never waits; its own work is **100,088 cycles a line at t = 40 (103.8 % of B = 96,450)** and about 97,400 in the credits. **His Q3 b at R0559 stands.** His answer, as received, was *"R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"*; option b of that question, as written in R0559's `domande_ratifica.md` (the session's text, chosen by his letter), reads *"Ti porto i numeri della seduta e decidi tu cosa viene dopo (CIA, governatore, altro)."* Whether the CIA comes next at all is therefore **his decision, on the numbers of R0559's sitting**. This release is being prepared in parallel by his *"Parallelo Si"* and **may wait** if R0559 alone (or with R0562 A) suffices; `docs/domande_ratifica.md` Q1 puts exactly that decision to him.

## Objective

Make the CIAs cost nothing on the E clocks on which no timer can do anything but count: **apply the pair's E ticks at their observation points, exact there**, in the bus process on core 0, with every output of the machine byte-identical to today's.

## Scope

1. **An amendment to ADR-0022** (A1, draft: `docs/adr_0022_a1_draft.md`), written in the order of ADR-0041 A1.5 (cited, not restated): the deferred quantity, the state (a debt and a horizon of E ticks, in the chipset, `am_cia_t` unchanged), the tick, the payment, **the closed set of observation points** (eight), a four-level structural check designed against R0559's three reviews, the proofs, what is byte-identical.
2. **The code** (Gate 3): `include/aminds/am_chipset.h`, `include/aminds/am_cia.h`, `src/machine/am_chipset.c`, `src/machine/am_cia.c` (two new pure functions), `src/machine/am_memory.c` (two call sites), `src/machine/am_machine.c` (the hash and `am_chipset_state_equal`), the HAL's `sizeof(am_machine_t)` figures, the suites that read a CIA's fields directly, `tests/check_cia_lazy_structure.sh`, `tests/check_hash_coverage.sh`'s clause. Tests first (the differential harness and the mutants), then the code.
3. **The proofs, all mandatory (his Q6 of 2026-11-07):** the Oracle at epsilon = 0 on the titles, the whole-machine hash at every line (`--barrier-groups`, both CIAs included), the per-cycle bus trace; **plus** the differential harness against the Reference (the discipline of his R0559 Q1 a).
4. **The board**: one visit with stacked images (R0559; R0559 + R0562 A with R0562's core-0 probe; R0559 + R0562 A + R0561 only if he decides), each read by rule L on *Spooky Town* with R0558's S1 instrument by his choice (domande Q3). By his rule the acceptance titles' board rows are skipped when the PC output is identical (*"quando sul PC le immagini sono identiche saltiamo il test sulla board"*, then *"a"*), and his *"Oracolo no"* for R0559 is carried.

## Exclusions

- **The audio countdown** (R0559), **`bpl_tick`**, the TOD (one call a line), the INTREQ latch (every clock), the governor, Denise, the presentation, the Reference (no fidelity defect).
- Any arc, effect or timing of the 8520 model: **none changes**. `am_cia_e_tick` is the unchanged reference code and the only code that executes an underflow.
- The CNT-edge input to Timer A and the SDR output direction (ADR-0022 D5's deferrals): untouched; R-LC-TIMER-OUT names the one future change that would invalidate the design.

## Constraints

- No Fabricated Knowledge: every hardware claim is cited to the AHRM or marked unknown (findings section 3); the amendment claims the equivalence of the model, not of the silicon.
- Scanline determinism (Manifest 4.4) and epsilon = 0.
- Smallest correct change: one deferred state (the E tick), two new pure functions in `am_cia.c`, the 8520 model untouched.
- Board validation by Francesco alone.

## Expected behaviour

On the PC: every output byte-identical (manifest, rows, audio, barrier stream with groups, bus trace, end state) on the four titles, on R0559's code plus R0561 against R0559's code as the unchanged machine. R0561 is integrated only stacked on R0559; the form without R0559 is dropped, and the prototype's runs alone are Gate 0 evidence only. Core 0's host time: **not distinguishable from zero for the design alone, and 0.7-2.9 points cheaper on top of R0559's prototype on a loaded host** (findings 5.4); the board's saving is an estimate (findings section 8). **The PC output of every title is expected to be identical, and the release says so before it measures.** On the board: an estimate (findings section 8) that is **smaller than R0559's** and that, by instruction count, does not close the gap at t = 40 alone.

## Completion criteria

1. ADR-0022 A1 ratified by Francesco after a blind Gate 2 on Opus (revision history kept out of the ratified text).
2. The tests of the draft's D8 written first and passing on the unmodified machine; then the code; **all mutants caught**, including the structural check's.
3. `tests/verify_repository.sh` green; the HAL's size assertions at the measured figure.
4. The Oracle at epsilon = 0, the per-line hash, the bus trace, the end-state digests: identical to the unchanged machine's on the four titles, serial and the cores schedule (both delay seeds), **on R0559's code plus R0561, against R0559's code as the unchanged machine** (no form without R0559 is built), taken on the tree R0561 actually lands on (R0559, or R0559 + R0562 A if A lands first), with `sizeof(am_machine_t)` re-measured there.
5. The board visit read and recorded (domande Q1 decides whether R0561 is on it).
6. The ledger and R-BUS-LAZY, R-SPEED-SPOOKY updated at the freeze.

## Documents

- `docs/research/r0561_lazy_cia/gate0_findings.md` - the research record (the CIAs today, the AHRM basis, the observation points, the design, the host measurements alone and on R0559's prototype, the proofs, the mutants, the dependencies, the escalation verdict).
- `docs/research/r0561_lazy_cia/evidence/` - the prototype diffs, the A/B tables, the harness and its results, the mutants, the board-flag disassembly.
- `releases/R0561_Lazy_CIA/docs/adr_0022_a1_draft.md` - the amendment, draft revision 4.
- `releases/R0561_Lazy_CIA/docs/gate2_review_1.md` and `gate2_response_1.md` - Gate 2 attempt 1 (BLOCKED) and the answer to each of its findings.
- `releases/R0561_Lazy_CIA/docs/gate2_review_2.md` and `gate2_response_2.md` - Gate 2 attempt 2 (BLOCKED) and the answer to each of its findings.
- `releases/R0561_Lazy_CIA/docs/gate2_review_3.md` and `gate2_response_3.md` - Gate 2 attempt 3 (PASS, eight non-blocking findings) and the answer to each.
- `releases/R0561_Lazy_CIA/docs/domande_ratifica.md` - the questions for Francesco, in Italian.

## What Gate 0 found (one paragraph)

The CIAs' E tick (every fifth colour clock, two non-inlined calls, about 44 instructions on the board's compiler) is a pure function of elapsed E ticks except on the ticks where an *enabled* source underflows, and 99.6 % of the E ticks are of that kind on every title (*Spooky Town*, *Capricorn One*, *State of the Art*, *Workbench 1.3*). Deferring it as a debt and a horizon of E ticks (two `uint32_t` at the end of `am_chipset_t`; `am_cia_t` and every effect of an underflow untouched; `am_cia_e_tick` stays the only code that executes one) is **exact at every observation point** on the prototype: a machine-level differential harness against the Reference (every register read and write through the timed memory path, every colour clock, serial, FLAG and reset events, a diskette in the drive) agrees on **400 seeds x 400,000 colour clocks, with 73 % of the observations made while the stored CIAs differed from the exact ones, alone and stacked on R0559's real code, with invariants 1-5 (invariant 5 restated, each counted) at 0 violations**; the Oracle at epsilon = 0, the barrier stream with groups (both CIAs, every line), the per-cycle bus trace and the end-state digests are identical to the unchanged machine's on four titles, alone and stacked on R0559's prototype. **Eighteen mutants: all caught except two proved equivalent; two are seen by the harness alone (no title), one by the per-line hash alone.** **The gain is small and the evidence for it is weak:** alone the prototype reads +2 % on the host (every range spanning zero but one; -1.2 % in a second A/B, where R0545's P1 reads -3.1 %) on a loaded host, 0.7-2.9 points on top of R0559's prototype; on the board, by instruction count, **about 1 % of core 0, 0.5-1.6 k cycles a line against a deficit of 3.6 k at t = 40**: R0561 alone does not close it. The form is call-counted (no clock stored or read: ADR-0022 D4's statelessness), not R0545's P1. It shares places with R0559 (its `_Static_assert` on the struct's last bytes, restated for four fields; its three-range `am_chipset_state_equal` whose second range contains both CIAs and whose last range ends at `aud_lazy_debt` and stays there; its structural check's pinned counts; the size and sha256 pins, found by grep). **If R0559 alone suffices (his Q3 b), none of it is merged.**

## Questions for Francesco (in Italian; the text is `docs/domande_ratifica.md`)

- **Q1.** Quanto avanzo con R0561, dato che R0559 potrebbe bastare? a) fino al Gate 3 in parallelo ma **senza unire a `main` e senza mettere l'immagine sulla board** finché non vedi i numeri di R0559 (e di R0562 A); b) mi fermo dopo la ratifica dell'emendamento (Gate 2 incluso); c) mi fermo adesso: l'emendamento resta bozza. **Consiglio a).**
- **Q2.** Il percorso degli accessi della CPU ai CIA (ADR-0022 D3): a) due funzioni nuove del chipset che pagano e poi chiamano il CIA, la memoria chiama quelle; b) la memoria chiama due funzioni pubbliche `pay`/`arm` attorno alle chiamate attuali. **Consiglio a)** (il pagamento resta `static`, in punti contati).
- **Q3.** La seduta sulla board (una visita, immagini impilate: R0559; R0559 + R0562 A con la sonda di R0562; R0559 + R0562 A + R0561 solo se decidi tu): per la tua regola e il tuo "Oracolo no" niente righe dei tre titoli né Oracolo sulla board. a) F e S1 su tutte e tre (sei avvii); b) F su tutte, S1 solo sulla prima e sull'ultima (quattro avvii); c) solo F, mi fermo alla prima immagine che passa la regola L. **Consiglio b).**
- **Q4.** Ratificando R0561 modifichi due frasi del tuo ADR-0041 A1 (D2: *"at the end of the struct, after its last member"*; D5 O5: *"compares every byte of the chipset except those of `aud_percnt_stored`, `aud_lazy_debt` and `aud_lazy_left` (and `den_rec`, as today) by `memcmp` over the ranges between them"*): a) sì; b) no. **Consiglio a)**, se Q1 va avanti.

## Next

His answers and, if Q1 and Q4 go on, his ratification of the amendment; then Gate 1 and Gate 3 on Opus, tests first, bound to the tree R0561 actually lands on (R0559, or R0559 + R0562 A if A lands first; `sizeof(am_machine_t)` re-measured there). Not before.

## Folders (Manifest section 30.2)

`specs/`, `tests/host/`, `tests/target/`, `src/` are empty at Gate 0 (kept with `.gitkeep`); the release's new tests go in its own `tests/` (CLAUDE.md, 2026-09-22).
