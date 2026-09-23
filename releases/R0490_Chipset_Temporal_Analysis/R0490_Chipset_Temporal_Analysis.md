# R0490 — DTP Research Release D: chipset temporal analysis

**OPENED 2026-09-23** under the Deterministic Temporal Parallelism research
track (`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md` §4, letter D; Roadmap
§6 knowledge recorded as a Manifest §28 release, reconciliation in that
file's §1). Research only: no `src/` change, nothing implemented, no ADR
touched. Owner: the DTP track.

## Objective (brief §7, §17 D)

Agnus, the DMA grid, the Copper, the sprites, the blitter, Paula (audio,
disk, serial), the CIAs, the interrupts and the register paths: for each,
the brief's subsystem matrix — owner, inputs, outputs, observation point,
slack, dependency density, deferrability, parallelizability, synchronisation
requirement, worst-case risk, class A–E — on **measured** evidence where the
inventory (R0485) left it derived.

## Gate 0

The inventory names every participant's observation points and slacks
[D]; what it could not say is *how far apart the participants actually are*
on real software, per frame, in colour clocks — which is what decides
deferrability and the flush sets. That needs an instrument that sees every
chip-RAM access with its owner and clock, and every register-path event.
Built here without a `src/` change (the storage accessors renamed at
compile time; the bus trace for the CPU): `tools/run_chipdep.c`. Sources
consulted at the line: ADR-0036 D5/D7/D8 (the slot stream, the three
denials, BBUSY/BZERO/BLIT), R0485 §3 (the stage order), R0486 P1–P5, R0487
§3 (the CPU's granted cycles and stolen clocks). No new architecture; the
Gate Model Policy's common case (model in force: Fable, recorded).

## Gate 1–3 — the analysis

`docs/chipset_temporal_analysis.md`, revision 1, with the five captures in
`docs/chipdep_*.txt`.

## Gate 2 — blind review

`docs/gate2_blind_review.md` — to be run on revision 1 and iterated as A–C
were (six, seven and eight attempts).

## Status

Revision 1 written 2026-09-23; blind review pending.
