# ADR-0066 Amendment (next free letter, fixed at Gate 1 after R0559's merge) - the record digests are computed while a line is attached (DRAFT, revision 1, NOT RATIFIED)

- **Status:** DRAFT by R0562 Gate 0 (Sonnet 5.5), 2026-11-16. Gate 2 not run. **Amends / annotates (by name):** ADR-0066 D6 (the record's digest "at close"), ADR-0067 D4 (Paula's list's digest), ADR-0068 D1 (retention only while a line is attached; its text is *cited*, not changed).
- **Release:** R0562 *Core 0's HAL and driver side* (*SIMD Paths*).
- **Model and escalation:** proven pattern (an existing flag, a removal): Gate 2 on Sonnet, Gate 3 on Sonnet.

## Context

At each line's close the bus calls `bus_rec_close` (`am_bus.c:1353`), which calls `am_den_record_close` (a byte-wise FNV-1a of the record: 10 + 6 a entry + 12 a word-bearing entry bytes) and `am_pa_record_close` (4 + 14 a tap). The compiled loops are an `eor` and a 64-bit `mul` a byte on a serial chain (`docs/research/r0562_core0_hal/evidence/objdump_record_digest.txt`). The values are read in **three** places only [read, grep of `src/` and `include/`]: `bus_den_closed_push` (`am_bus.c:1234-1235`), reached from `bus_den_hand_over` only `if (bus->den_retain)` (`:1329`); `line_barrier`'s `LH(rec->digest)`, `LH(rec->paula_digest)` (`am_machine.c:1248-1249`); and `machine->reset_digests` (`:1450`), both fed from `den_closed`. `den_retain` is 1 only while a line is attached (`am_line_attach`, `am_machine.c:1064`; cleared at `:1084`). **The shipped image attaches no line**; it computes about 340-660 bytes of digest a line for no reader (estimated 1.4-3.9 k cycles a line, 1.4-4.1 % of B).

## Decision (proposed)

1. `bus_rec_close(bus, rec)` computes the two digests **only if `bus->den_retain`**; otherwise it sets `rec->closed = 1` and nothing else. Both callers (`am_bus.c:1362`, `:1472`) hold the bus. `am_den_record_close` and `am_pa_record_close` stay as they are (callable by tests and by the exporter).
2. **A line attached at the close gets its digests**, byte for byte as today. A record that closes before an attach is never pushed to `den_closed` (the hand-over reads `den_retain` at that time), so no digest is ever read unset: the proof is the three readers above, and a **structure rule** in `verify` that no other file reads `->digest` or `->pa_digest` (its mutant: a reader added).
3. **Nothing the machine computes changes**: not a register, a row, a sample, an interrupt or a barrier hash. Epsilon = 0 and scanline determinism (Manifest 4.4) hold by the argument that a write-only value was not written.

## Proofs owed (Gate 3, tests first)

- **The differential:** each of the four titles (*State of the Art*, *Capricorn One*, *Workbench 1.3*, *Spooky Town* where a host run exists) run for N fields **with no line** and **with a line attached**: the end-state hash, the manifest, the rows and the audio are equal.
- The Oracle at epsilon = 0 and the whole-machine hash at every line with a line attached (his R0545 Q6 of 2026-11-07): equal to today's.
- Mutants: the skip applied with a line attached (the barrier hash differs); the digest read in a no-line path.
- The tests that read a digest after a no-line run (R0519, R0520, R0527 and the others the grep lists) are amended in R0562's own `tests/` or attach a line.

## What does not change

The Reference; `src/machine` but `am_bus.c`'s `bus_rec_close` and its two call sites; the record's layout (`sizeof(am_den_record_t)` = 6,680, so `sizeof(am_machine_t)` and R0559/R0561's asserts do not move); Denise's replay; the hash image's behaviour.

## Alternatives

(a) Make the digest a lazy value computed at its first reader: more code, no reader to justify it. (b) Make the FNV faster (a word at a time): changes the digest's value, hence every golden hash and the Oracle's tooling; refused. (c) Do nothing.

## Question for Francesco

`docs/domande_ratifica.md` Q1 and Q3.
