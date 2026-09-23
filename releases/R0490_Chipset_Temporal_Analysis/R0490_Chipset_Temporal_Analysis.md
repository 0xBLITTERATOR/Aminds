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
§5 `:242`/`:259` and §7.1 (the CPU's granted cycles and stolen clocks). No new architecture; the
Gate Model Policy's common case (model in force: Fable, recorded).

## Gate 1–3 — the analysis

`docs/chipset_temporal_analysis.md`, revision 9, with the five captures in
`docs/chipdep_*.txt` (revision 9's instrument — it also prints the raw sub-$080 Copper offsets). **Citation pass (DTP-3):**
every line number in the current revision was re-read at HEAD on 2026-09-23 before it
went to review — `am_chipset.c:1070`, `:6690–6732`, `:6829`, `:7025`,
`:7141–7146`, `:7259–7260`, `:7316–7345`, `:7339–7349`, `:7395–7422`;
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
buckets, every figure swept against the rev-4 captures. Attempt 4 on
revision 4: FAIL (6 B / 6 C / 10 M — the 483 resolutions went to the
blitter not the bitplane, "each 3 clocks" against 5/3/3, one revision-3
figure, an invented WAIT range, "polled once" against ≈ 24 a blit; the
category totals summed from rounded cells; the 17 sub-line events all in
one frame; serial and CIA classified without their matrix fields).
Revision 5: the instrument prints exact category totals, the destination
of every resolution and every sub-line event with its clock; the text
takes its figures from those lines; serial and CIA given their fields.
Attempt 5 on revision 5: FAIL (5 B / 5 C / 3 M — audio writes still summed
from rounded cells, "≈ 24" on a rounded blit count, the 5-clock event an
area-mode write not a dot, §3.11's 82, "16,518.2 exact" the wrong quantity;
the matrix fields missing on four participants; 42 blitter reads pushed
through the Copper decoder). Revision 6: raw counts on every bucket, the
sub-line write's kind logged, BLTSIZE and DMACON-while-busy counted, the
Copper decoded only when the read is the Copper's; every participant given
all eleven fields. Attempt 6 on revision 6: FAIL (7 B / 3 C / 5 M — §1
still described the ungated Copper decode; the sub-line log was capped at
64 with 87 events in the boot window, and §3.5 counted 17 of them; §3.11's
density omitted the two DMA writers; INTREQ 1–3 against 1.5/7.2/1.5; the
audio flush set's count; 99 "larger than" 118). Revision 7: the log
uncapped in practice (4,096) with a printed total; the text counts all 87;
the register-path density with audio and sprite DMA words (1,172 on
heavy); the third attribution failure mode named with two corroborations.
Attempt 7 on revision 7: FAIL (3 B / 3 C / 4 M — ADR-0023 D3's second
derivation point misnamed, a resolution destination wrong for KS boot,
the intro's audio flush count; "bound" overstated; the README's invocation
mislabelled; seven stray files at the repository root). Revision 8: all
applied, the stray files removed. Attempt 8 on revision 8: FAIL (5 B / 3 C
/ 6 M — chipset reset missing from the flush set; the audio flush count on
Workbench; the 27 sub-$080 MOVEs' targets; the 483's losers; DTP-4
misattributed; the BZERO flush rate stated as the reference machine's, not
a deferred one's). Revision 9: eight flush items; the rates and cells
corrected. Attempt 9 pending.

## Status

Revision 9 written 2026-09-23; blind review attempt 9 pending.
