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

`docs/chipset_temporal_analysis.md`, revision 19 (frozen), with the five captures in
`docs/chipdep_*.txt` (revision 17's instrument, unchanged since; `tools/README.md` names
every revision's additions, from the ambiguity handling of revision 2 to
the joint table and the BLTSIZE counters of revision 17). **Citation pass (DTP-3):**
every line number in the current revision was re-read at HEAD on
2026-09-23 before it went to review — `am_chipset.c:1070`, `:3297`,
`:4794`, `:5188`, `:6690–6732`, `:6775–6796` (`:6782–6789`), `:6829`,
`:6178–6181`, `:6267`, `:6720–6728`, `:6276`, `:6343`, `:6782–6795`, `:6872–6873`, `:6925`, `:6934–6938`, `:6946–6956`, `:7016`, `:7025`, `:7061–7107` (`:7061–7086`, `:7072–7075`,
`:7081–7084`, `:7100–7106`), `:7141–7146`, `:7184`, `:7193`, `:7210–7232`, `:7249–7254`, `:7227`, `:7252–7254`, `:7259–7260`, `:7299`, `:7316–7345`,
`:7339–7349`, `:7395–7422`, `:865–883` (`:861–862`, `:867`, `:877–878`), the reset's blitter block inside `:346–1005`; `:5135–5138`; `am_machine.c:163`,
`:283`, `:504`; `am_memory.c:886–903`; `am_timing.h:58`; ADR-0036
D2/D3/D5/D6/D7/D8, C-BL6, C-BL12; ADR-0023 D3 `:145–162`; ADR-0024;
ADR-0034 D3; ADR-0061 A1; ADR-0015 D4; R0396 (the bus trace); R0446 (ADR-0054); R0481 (the audio fast path); R0485 §3 (Fact 3.1), §6, 7.6–7.16, E1, E3;
`host_profile_after_r0484.md` rows; R0486 P1–P5, S1 `:124–131`, B1
`:317–323`; R0487 §5 `:242`/`:259`, §7.1; R0483's row; R0484
`gate0_profile.md` §2/§3b; R0488's 2236–2247;
`ANNEX_Latency_Budget_Platform_Output.md:61`; the DTP state file `:128–131`; R0487 §5.3 `:280–283`.
Revisions 3–9 also checked the Copper decode against the two Workbench
Copper lists read statically from chip RAM (COP1LC `$00420`, COP2LC
`$100C8`, frame 3500) and the demo's bitplane fetch count against its own
DIW/DDF registers at frame 9300.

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
corrected. Attempt 9 on revision 9: FAIL (6 B / 3 C — a reset and a
BLTSIZE restart must MATERIALISE the pending run before dropping it, since
no reset path touches chip RAM; the BZERO flush rate is a bound ≤ 147 not
99; the disk's WAR row on the boot; the audio flush set lacked its chip-RAM
item and reset; §1's instrument revision; the blind spot is two steps a
blit). Revision 10: all applied. Attempt 10 on revision 10: FAIL (5 B /
2 C / 3 M — "up to the reset clock" one word too many, the destination
pipeline being one word deep; the ≤ 147 built on a ± 99 figure; the Copper
measure's sampling; AUDxIR missing from the audio set; R0487 §5.3's
hand-off estimate unswept; the three-way constraint distinction absent).
Revision 11: all applied. Attempt 11 on revision 11: FAIL (2 B / 3 C /
5 M — the BZERO rate's lower end was the point estimate; the AUDxLEN rate
against its own basis; the D-pipeline claim unmeasured and line mode not
separated; the three-way distinction announced, not applied). Revision 12:
the instrument measures `blt_d_pending` at busy step ends and line-mode
steps; the verdicts tagged by kind; the rest applied. Attempt 12 on
revision 12: FAIL (4 B / 4 C / 3 M — the captures' revision; the ± 99
argument's transition not the right one; the restart rule one word behind
on the pointers `blt_start` never resets; the intro's byte caveat on the
wrong quantity). Revision 13: the instrument measures the transition-step
reads, the losers, the joint line∩latched count and the byte direction;
the restart rule "materialise to the restart clock, suppress the latched
write"; the tags completed; the disk's set enumerated. Attempt 13 on revision 13:
FAIL (3 B / 5 C / 2 M — the superseded ≤ 99 bound surviving in three
places; serial's flush set missing SERPER and reset; the track state's
rows one revision behind; the D-only blit's unlatched case unexplained;
`blt_start`'s reset list incomplete). Revision 14: all applied. Attempt 14
on revision 14: FAIL (3 B / 1 C / 1 M — the boot's unlatched steps are
mostly the padded-cycle kind, not fills; the transition reads' intervals
by column; COP2LC = `$00276` at frame 520). Revision 15: the instrument
splits both, the text follows. Attempt 15 on revision 15: FAIL (1 B / 3 C
/ 2 M — the captures' caption said revision 13; the idle column's
one-sided interval and the "39 reads" rested on unprinted facts; F-D3's
denominator; the release document's stacked "it adds" clauses). Revision
16: the instrument prints the transition reads by flag; the text follows.
Attempt 16 on revision 16: FAIL (1 B / 2 C / 3 M — an area blit's D set
is strided, not contiguous, on every heavy blit; the idle column's
one-sidedness needed the joint table; the "39" are blit starts, the hidden
case being BZERO set and cleared inside a BLTSIZE step, 67,067 on heavy).
Revision 17: the instrument prints all three; the text follows. Attempt 17
on revision 17: FAIL (2 B / 1 C — the 39 "both flags" reads are blit ENDS
with BZERO cleared in the same step, as the joint table's idle column
shows, not starts; the captures' caption one revision stale; flush item 2
without item 1's materialisation bound). Revision 18: applied. **Attempt
18 on revision 18: PASS WITH CONDITIONS** (C-1 flush item 2's destination
half is a write-after-write pair the instrument does not record — the
parenthetical scoped to the source half and the gap added to §5; C-2 the
39's direction argued by excluding the two alternatives; M-1 4-plane's 0
of 11,467 strided blits quoted; M-2 "the window's placeholder"). Applied
as revision 19.

## Gate 5 — FROZEN 2026-09-23

Research release, no `src/` change (verified: `git diff 7c2b7987..HEAD --
src/machine` is empty; the `src/hal/rpi4` changes in the range are
R0488's), no ADR touched, no board step. What it establishes is in
`docs/chipset_temporal_analysis.md` §5; what it hands to E, F, G and H is
at its end. Eighteen blind attempts; the instrument grew from one that
counted accesses to one that prints every figure the text uses, which is
the method lesson recorded as DTP-6 in the track state file.

## Status

**FROZEN 2026-09-23.** Next: Research Release E (the HAL / execution
boundary).
