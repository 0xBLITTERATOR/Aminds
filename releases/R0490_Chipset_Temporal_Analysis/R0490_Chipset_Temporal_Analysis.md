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

`docs/chipset_temporal_analysis.md`, revision 4, with the five captures in
`docs/chipdep_*.txt` (revision 4's instrument). **Citation pass (DTP-3):**
every line number in revision 2 was re-read at HEAD on 2026-09-23 before it
went to review — `am_chipset.c:1070`, `:6690–6733`, `:6829`, `:7025`,
`:7141–7146`, `:7259`, `:7316–7345`, `:7339–7349`, `:7395–7412`;
`am_timing.h:58`; ADR-0036 D2/D3/D5/D6/D7/D8; R0485 §3/§6/§7;
`host_profile_after_r0484.md` rows; R0486 §2 and B1; R0487 §5 `:242`/`:259`
(the table row and the lower-bound sentence); `blt_start` `:6775–6796`,
the set at `:6788`; `:7066–7107` (line mode's C pointer); `:7227`, `:7299` (the per-word/per-pixel sequence rebuild);
`:7395–7422`. Revision 3 also checked the Copper decode against the two
Workbench Copper lists read statically from chip RAM (COP1LC `$00420`,
COP2LC `$100C8`, frame 3500).

## Gate 2 — blind review

`docs/gate2_blind_review.md` — attempt 1 on revision 1: FAIL (7 B / 7 C /
10 M — the WAR table read backwards, "inputs fixed at BLTSIZE" against the
source, an inference tagged [M], register breakdowns read from the wrong
column, the pointer-match attribution's ambiguity unmeasured). All applied
in revision 2 of the instrument and the text. Attempt 2 on revision 2:
FAIL (6 B / 5 C / 8 M — the CPU column and two register cells still
revision 1's, the Copper decode one word out of phase on Workbench, an
attribution to the review record it does not carry, the ambiguity
exclusion's blind spot). Revision 3: the Copper decoded by its own fetch
state (checked against the lists read statically), ambiguities resolved at
the step's end by pointer movement, every cell recomputed. Attempt 3 on
revision 3: FAIL (5 B / 5 C / 9 M — the static-list cross-check
miscounted, two revision-2 figures surviving, the residue's explanation
contradicted by the data, the captures' provenance mis-stated). Revision
4: the BPU rule in the attribution (a plane above BPU cannot fetch), the
unresolved reads stamped rather than dropped (3 in 1,000 frames remain,
KS boot only), the frame bucket at 70,824, raw counts on the sub-line
buckets, every figure swept against the rev-4 captures. Attempt 4 pending.

## Status

Revision 4 written 2026-09-23; blind review attempt 4 pending.
