# R0490 — Gate 2 blind review of the chipset temporal analysis

Independent reviewers (Opus, read-only, adversarial), one fresh reviewer
per attempt, revision N at attempt N; every finding re-verified by the
session at the source before being applied.

## Attempt 1 — verdict FAIL (on revision 1; 68 citations and figures checked; the instrument rebuilt and both windows reproduced bit-identical)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the WAR table was read backwards in three places: `cpu->blt min=19` is the CPU reading a word the BLITTER then overwrites, not the CPU overwriting a blitter source; the true "another writer overwrote what the blitter read" rows are `blt->cpu` 1,491 / 120,931 | `run_chipdep.c` `war[reader][writer]`; the captures | §2.2 (ii) rewritten, the WAR table headed reader → writer, flush item (2) re-cited, the inversion recorded |
| B-2 | "never on the demo" false: 4-plane WAR blt→cpu 1,626 a frame | `chipdep_demo_4plane.txt` | corrected |
| B-3 | "inputs fixed at BLTSIZE" false: `blt_build_sequence` reads `blt_con0` at every word, `blt_area_word` the masks and width; F-D4 rested on it | `am_chipset.c:6690–6733`, `:6829` ff.; ADR-0036 D2 | inputs stated live; mid-blit register writes MEASURED (0.00 a frame, both-ends-busy proxy); F-D4 conditioned on it; flush item 5 is the guard |
| B-4 | three register-write breakdowns read from the wrong column or miscounted | the captures' per-offset lists | §2.3 recomputed by column with a script; categories named |
| B-5 | §3.11's crossing rates contradicted §2.3 | the captures | 619 / 84 / 18 / 33 / 66, CDANG-blocked MOVEs excluded |
| B-6 | audio register writes "13–20" against measured 0–9.3 | the captures | corrected |
| B-7 | F-D3's BZERO claim tagged [M] without measurement | `run_chipdep.c` (rev 1 recorded no `blt_zero`) | the instrument now classifies DMACONR reads by `blt_busy`/`blt_zero` at the step's end: heavy 48 / 848 / 118 — measured, with its granularity stated |

### Conditions, all applied

C-1 the instrument counts accesses, not obtained slots (IDLE slots,
`:7259`) — stated as a limit. C-2 the sub-frame density recomputed by one
method (RAW + WAR ≤ frame, all pairs): heavy 16,523, 4-plane 1,671, KS
boot ≈ 400, ≈ 0.1 inside a line. C-3 the pointer-match ambiguity now
counted per pair, excluded from the tables, the blitter's pointers matched
only while busy (heavy 3,000 bpl/blt; KS screen 1,000 bpl/cop at vpos 12 —
the Copper's, decoded); revision 1's Workbench Copper counts were wrong by
one instruction a frame because of it. C-4 self-overlap (item 7) and the
BLTEN/DMAEN gate (item 6) added to the flush set; self-RAW measured. C-5
the bitplane "of which" corrected (three self-time symbols). C-6 one class
per participant: blitter's per-slot work B, audio B; C/D marked [H]. C-7
F-D7 re-tagged [H]: no join-latency figure exists in the repository; H
measures it.

### Minors, all applied

M-1 1,015 not ~1,100. M-2 R0488's window 2236–2247, the intro window
stated as its extension. M-3 the tool's path given in full. M-4 D7's
mechanism at `:7395–7412`, the comment at `:7316–7345`. M-5 50,809 DMA
accesses (audio and Copper included). M-6 CPU byte accesses counted and
excluded from the tables. M-7 CDANG-blocked MOVEs reported separately and
excluded from the crossings. M-8 `cpu->bpl` 1,170 in the table. M-9 26.8 %
quoted as a lower bound. M-10 a citation pass recorded in the release
document.

## Attempt 2 — verdict FAIL (on revision 2; ≈ 180 citations and figures checked; three windows re-run bit-identical; three probes built from the instrument)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | §2.1's CPU column was revision 1's (before the byte exclusion) | the rev-2 captures vs `git show b1003494` | recomputed from the rev-3 captures |
| B-2 | §2.3's KS screen Copper cell was revision 1's and did not sum to its total | the capture by column | the Copper decode itself was wrong (one word out of phase — the private phase flag started on whatever word the window opened at); revision 3 decodes by `cop_state` at the fetch and was checked against the two lists read statically from chip RAM: 54 MOVEs, 6 WAITs, none below $080 |
| B-3 | the 4-plane cell and its crossing figure (84 counted the CDANG-blocked MOVEs it said it excluded; BPLPT 4.3 not 8) | the capture | 14 MOVEs (BPLPT 8, BPLCON/DDF/DIW/modulo 6), crossings 82; no Copper MOVE below $080 exists in any window under the corrected decode |
| B-4 | F-D4's premise unmeasured for the Copper; the reviewer's probe found 70 Copper MOVEs to blitter registers while busy on KS boot | `run_chipdep.c` (rev 2 counted CPU writes only) | the instrument now counts Copper MOVEs to $040–$074 while `blt_busy`: **0.00 in every window** — the 70 were artefacts of revision 2's out-of-phase decode (the Workbench lists, read statically, contain no blitter MOVE); F-D4 scoped to both writers |
| B-5 | the ambiguity exclusion hid a 3-clock read→write at `$09458` | `note_read` returning before stamping | ambiguities resolved at the step's end by pointer movement (2,824 of 3,000 on heavy, 1,000 of 1,000 on KS screen); the residue (176 / 29 / 3 / 0 / 0) is line mode's own C-read of a dot the D-write rewrites three clocks later — the blitter's read-modify-write, not a cross-participant event; stated in §1 |
| B-6 | a fact attributed to the review record it does not carry (`$09458`) | `gate2_blind_review.md` | the attribution removed; the address named from the session's own analysis |

### Conditions and minors, all applied

C-1 the unsourced 24,364 removed. C-2 the WAR table's KS boot rows completed
(`cpu→dsk` 179, `bpl→cpu`, `cop→cpu`). C-3 a BLTSIZE write while busy is a
RESTART (`blt_start` `:6776–6798`), stated as such in flush item 5. C-4
INTREQ 3 on KS boot. C-5 the ambiguity shares restated from the counts.
M-1 the DMA total's parts. M-2 R0487 §5 `:242`/`:259`. M-3 serial 0.9
alone. M-4 JOY0DAT/POTGOR. M-5 the BLTCON0/1 CPU reads (< 0.05) named.
M-6 `:7395–7422`. M-7 the DMACONR step-end bound (≤ 99 of 1,015). M-8
"hpos 6" dropped (not recorded).

## Attempt 3 — verdict FAIL (on revision 3; ≈ 350 citations and figures checked; all five windows re-run bit-identical; three probes built)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the static Copper-list cross-check miscounted list 1 (it holds 20 MOVEs + 2 WAITs, of which `MOVE $1FE` and the final WAIT never execute after the COPJMP2 strobe → 19 + 1 executed) | the lists read from chip RAM | the reconciliation written out: 19 + 35 = 54, 1 + 5 = 6 |
| B-2 | self-RAW heavy "18,974" was revision 2's (18,977 at HEAD) | the captures | corrected (18,977; the ≤ frame / > frame split re-read after the bucket change) |
| B-3 | §0's "4–51 MOVEs" was revision 2's | rev-3 capture 54 | 0–54 everywhere (the intro has 0) |
| B-4 | the residue's explanation (line mode's C read) was contradicted by the data: 176 / 29 were ordinary A/B fetches against stale pointers of planes above BPU; dropping them hid the reader stamp | the reviewer's classification probe, then the rev-4 run | the BPU rule added (the residue falls to 0 / 0 / 0 / 0 / 3); an unresolved read STAMPS the word (row `amb → blt`: 3 events, min 3, each followed by the blitter's D write of the same word — line mode's RMW or the beam race from the other side; stated both ways) |
| B-5 | "revision 2's instrument" in §1 for captures that were revision 3's | HEAD reproduces them; rev 2 does not | provenance corrected (revision 4's now) |

### Conditions and minors, all applied

C-1 the late-resolution rule's bias stated (an engine that does not
advance its pointer loses; line mode's C pointer `:7066–7107`; 483 / 28
decided that way). C-2 KS boot 53 MOVEs (53.1). C-3 the beam race's rate
from raw counts: 14 events in 1,000 frames (3 / 2 / 9 by bucket); the
instrument prints raw counts for the sub-line buckets. C-4 0–54. C-5 R0486
B1 quoted with both halves (the deferral alone a same-core loss). M-1
11,588 is this release's own count. M-2 `blt_start` `:6775–6796`, the set
at `:6788`. M-3 R0485 E3. M-4 the bit interval [C]. M-5 the frame bucket
is now 70,824. M-6 BPL1MOD/BPL2MOD. M-7 C-BL12 / D5 for the gate. M-8 the
BLTCON0/1 CPU reads reconciled with the readable set. M-9 the step-end
bound stated against the 48 and the 118.

## Attempt 4 — verdict FAIL (on revision 4; ≈ 330 citations and figures checked; all five windows re-run bit-identical; the lists decoded independently; counters added to the instrument by the reviewer)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the 483 late resolutions on 4-plane went to the BLITTER, not the bitplane | a `resolved_to` counter (now in the instrument) | corrected; the instrument prints the destinations |
| B-2 | "each followed 3 clocks later" against 5, 3, 3 | the instrument's new sub-line event log | the three events named with their distances and the bitplane's later reads (35, 8, 11) |
| B-3 | 1,442 survived from revision 3 | the rev-4 capture | 1,440 |
| B-4 | "WAITs 1–9 a frame" invented | the captures (1/3/1/6/6) | 1–6 |
| B-5 | "wait three times" against six | the static decode | six, one + five |
| B-6 | "polled once" on KS boot against ≈ 24 reads a blit | 1.1 blits, 26 busy reads a frame | corrected |

### Conditions and minors, all applied

C-1 exact category totals printed by the instrument and used (4-plane 68.7,
COLOR 7.1, crossings 82.7; audio 9.0 / 8.9 / 8.3). C-2 an unresolved read
now takes part in RAW too (row `blt → amb`). C-3 the 17 sub-line events
stated as one frame's burst (29,210 clocks), the average marked as
understating it. C-4 flush item (1)'s smallest margin is the 8-clock RAW;
the three `amb` reads are the blitter's own C fetches, shown by the
bitplane's later reads. C-5 serial and the CIAs given their matrix fields
and an evidence-bounded class. C-6 the release document's R0487 §5 and
`:7395–7422`. M-1 896. M-2 16,518. M-3 11,592. M-4 the BPU rule's two
edges noted in the README's limits (BPU = 7 admits six planes; the DDF and
vertical windows are not tested). M-5 R0484 §3b. M-6 11–12 points with the
sums. M-7 the BLTPRI measure samples busy steps. M-8 about one in two
blits. M-9 `:6690–6732`, `:7259–7260`. M-10 the demo's location in the
README.

## Attempt 5 — verdict FAIL (on revision 5; ≈ 300 citations and figures checked; all five windows re-run bit-identical; the lists decoded; four probe builds)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | §3.6's audio writes still summed from rounded cells (9.2/9.3/7.8) | the exact-totals line (8.97/8.92/8.28) | 9.0 / 8.9 / 8.3 |
| B-2 | "≈ 24 reads a blit" on a rounded 1.1 | raw BLTSIZE 1,144 and 26,334 busy reads (the instrument now prints both) | ≈ 23 |
| B-3 | the 5-clock unresolved event was an area-mode D write, not a line dot | the sub-line log now names the write's kind: `$0C5B8` `blt_d_addr`, LINE clear; the two others `blt_pt[3]` LINE | restated; the bitplane's later reads (once per line at most) show all three reads were the blitter's |
| B-4 | §3.11's 82 against §2.3's 83 | 82.72 | 83 |
| B-5 | "16,518.2 exact" was the WAR row's total, not the sub-frame sum | raw bucket counts (53,608 + 16,464,536) | 16,518.1 from the raw counts |

### Conditions and minors, all applied

C-1 every participant given the eleven matrix fields (sprites, disk,
interrupts, register paths; the synchronisation field on Agnus, bitplane,
Copper, audio). C-2 a Copper fetch is decoded only when the step's end left
it the Copper's (the 42 cop/blt reads on 4-plane were the blitter's;
the totals were unchanged, now by construction). C-3 flush item (6)'s
rate bounded by DMACON writes while busy (89 / 895 / 0). C-4 "always
requesting" replaced by the measured lower bound. C-5 the release
document's citation-pass provenance. M-1 `:6690–6732` in the release
document. M-2 the `amb → blt` row's units. M-3 12.8 lines.

## Attempt 6 — verdict FAIL (on revision 6; ≈ 330 citations and figures checked; all five windows re-run bit-identical; four probe builds)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | §1 still described the ungated Copper decode | `run_chipdep.c` | the gated rule stated, with the ungated control's identical counts |
| B-2 | "prints every sub-line event" against a cap of 64 with 87 events | the log | cap raised to 4,096, the total printed; 87 logged |
| B-3 | "17 events inside a line" omitted the 70 WAR `cpu → blt` at 19–26 clocks | the raw bucket counts | 87 stated, the 70 characterised (a run-early bound, spread across the window) |
| B-4 | §3.11's density omitted audio and sprite DMA words through the write path | `aud_deliver` `:5188`, `spr_deliver` `:4794`; §2.1 | totals 1,172 / 378 / 512 / 145 / 176 with the split |
| B-5 | INTREQ "1–3" against 1.5 / 7.2 / 1.5 | the captures | corrected |
| B-6 | the audio flush set "under ten events" against ≈ 16 on 4-plane | §2.3's cells | 9.5 / 16 / 10 / 0 |
| B-7 | "99 larger than 118" | arithmetic | "larger than the 48, of the order of the 118" |

### Conditions and minors, all applied

C-1 the third attribution failure mode (one wrong match) named, with two
corroborations (Copper reads = 2 × instructions; KS screen's 20,480 = 2 ×
40 × 256). C-2 line mode's C pointer also steps at BLTCMOD (`:7100–7106`).
C-3 "saturated" tagged [I] with the 88 % figure and the IDLE-slot caveat.
M-1 ANNEX `:61` dispositioned in F-D7. M-2 F-D2 aligned with §1. M-3 the
omission rule's one exception stated. M-4 `cpu → spr` 8 events. M-5 the
blitter's 600 decomposed.

## Attempt 7 — verdict FAIL (on revision 7; ≈ 340 citations and figures checked; all five windows re-run bit-identical; four probe builds)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | ADR-0023 D3's second derivation point is the INTENA/INTREQ write tail, not the drive's DSKSYN path (a caller of it) | `0023:157–160`; `am_chipset.c:3297` | §3.10 and §3.7 corrected |
| B-2 | KS boot's 4 `cop`-candidate reads went to the bitplane, not the blitter | the capture's own resolution line | corrected |
| B-3 | the intro's audio flush count ≈ 10 against 8.6 by the stated set | the capture | 8.6 |

### Conditions and minors, all applied

C-1 "bound" withdrawn: the two corroborations reconcile the Copper and the
bitplane (the demo's 12,144 = 2 × 22 × 276 added); the blitter has no
independent derivation, said plainly. C-2 the README names argv[3] as the
end frame and gives the five commands verbatim. C-3 the seven stray files
a review left at the repository root removed. M-1 the README's decode
wording. M-2 the 27 sub-$080 MOVEs on the boot: origin not established.
M-3 99.08 × 6 = 594.5. M-4 the 70 WAR events' eleven addresses.

## Attempt 8 — verdict FAIL (on revision 8; ≈ 360 citations and figures checked; all five windows re-run bit-identical; six probe builds; the frame-9300 registers and the Copper lists read independently)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | chipset reset missing from the flush set (clears `blt_busy`/`blt_zero` mid-blit) | `am_chipset.c:865–883` | item (8): the pending run discarded (R0486 P4) |
| B-2 | the audio flush count "0 on Workbench" against INTREQR/INTENAR reads 2.0 / 4.6 | the captures | corrected |
| B-3 | the 27 sub-$080 Copper MOVEs said to target $000/$020/$022; all target $000 ($020/$022 were CPU DSKPT writes) | the instrument now prints the raw sub-$080 offsets: `$000=27` | corrected |
| B-4 | "the stale loser is a `bpl_pt`" for all 483; 42 lost to `cop_pc` | the reviewer's probe, consistent with §1's own later sentence | 441 + 42 |
| B-5 | DTP-4 cited for the window choice, which it does not carry | the state file `:129` | the choice given its own reason; DTP-4 cited for what it says |

### Conditions and minors, all applied

C-1 flush item (3) restated at the rate a deferred blitter pays — the
first DMACONR read of each blit, ≈ 99 a frame on heavy — with the reference
machine's 48 kept as what the software does. C-2 the mid-blit-write
measure's blind spot (the blit's last step, ≈ 99 a frame) bounded. C-3
line mode's D set is a bounding box, not a range. M-1 `:7061–7086`. M-2
"R0485 §3 Fact 3.1". M-3 INTENA 8.6 / 30. M-4 "one of the smallest"
(serial's has three). M-5 the two WAR rows split. M-6 "of which".

## Attempt 9 — verdict FAIL (on revision 9; ≈ 370 citations and figures checked; all five windows re-run bit-identical; four probe builds)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | flush item (8) said a reset DISCARDS the pending run; no reset path touches chip RAM, so the obtained slots' D words survive on the reference machine and must be materialised first; P4's second clause is the condition that fails | `am_chipset_reset` `:865–883`, `am_machine.c:163`/`:504`, `am_memory.c:886–903`, R0486 P4 `:114–115` | materialise to the reset clock, then drop |
| B-2 | item (5)'s BLTSIZE clause said "not a flush", contradicting item (5) and repeating B-1's error | `blt_start` `:6775–6796` | a flush to the restart clock, then an abort |
| B-3 | item (3)'s "one flush a blit" not derivable: every read that finds BZERO still 1 needs another flush | `:6925`, `:7016`; §2.4's 48 | ≤ 147 a frame on heavy (48 + ≤ 99), an upper bound |
| B-4 | "another writer overwriting what the blitter read" omitted the disk row on the boot (88 a frame, min 30,289) | the capture | added in §2.2 (ii) and §3.5 |
| B-5 | the audio flush set lacked the chip-RAM input item (measured 0) and reset; "smallest" compared against serial, which reads no chip RAM | R0486 S1, R0485 7.10 | six items; the comparison restated |
| B-6 | §1 said "revision 7's instrument" | the captures' sub-$080 line | revision 9's |

### Conditions, all applied

C-1 the mid-blit-write blind spot is two steps a blit (start and end), ≈ 198
a frame. C-2 the intro's byte-dominated CPU traffic stated where the
"no RAW" claim is made. C-3 the release document's citation-pass list
rewritten for the current revision.

## Attempt 10 — verdict FAIL (on revision 10; ≈ 350 citations and figures checked; all five windows re-run bit-identical; probes on the D pipeline's occupancy)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "materialised up to the reset/restart clock" is one word too many: the destination pipeline is one word deep (`blt_d_hold`/`blt_d_addr`/`blt_d_pending` at `:6934–6938`, the write in a later D slot `:7252–7254`), and both `blt_start` `:6786` and `am_chipset_reset` `:861–862`/`:867` drop the latched word before it reaches RAM (ADR-0036 D2 "a fresh pipeline"); on heavy every busy step ends with a word latched | the lines | items 5 and 8: up to the last COMPLETED D slot, the latched word dropped |
| B-2 | "≤ 147" built on the 48, which §2.4 bounds at ± 99 both ways | §2.4 | "of the order of 150", one in seven to one in four of the reads, the exact count not made |
| B-3 | "the Copper measure tests `blt_busy` at the MOVE" — it samples the step's end like the CPU measure | `run_chipdep.c` | corrected; the gap is empty because the Copper writes no blitter register |
| B-4 | the audio flush set lacked the AUDxIR instant (`aud_ir` `:5135–5138`) | R0485 7.10 item 4 | seventh item |
| B-5 | "the one estimate that names a hand-off": R0487 §5.3 `:280–283` gives 40–200 ns [E] | R0487 | both estimates cited; an [E] does not lift the [H] |

### Conditions and minors, all applied

C-1 the reset item's "[M]" withdrawn (not counted). C-2 the brief's
three-way distinction stated at §3's head and applied to §3.11. M-1
`:7227`, `:7299` in the citation list. M-2 DTP-3 at `:130`. M-3 [C]
declared.

## Attempt 11 — verdict FAIL (on revision 11; ≈ 110 citations and ≈ 135 figures checked; all five windows re-run bit-identical; four probe builds)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | item (3)'s "one in seven to one in four" took the discarded point estimate as a floor | §2.4's ± 99 | "at most ≈ 250 a frame, up to one in four"; the point estimate named as such |
| B-2 | the AUDxLEN block-end rate "a few times a second" against its own basis (1.4 writes a frame ≈ 70 a second) | the heavy capture's per-offset line | corrected, with the block length it implies |

### Conditions and minors, all applied

C-1 the D-pipeline occupancy measured by the instrument (heavy 100 %,
4-plane 80.5 %, KS boot 61.9 %). C-2 line mode's direct dot write (`:7025`,
never through `blt_area_word` `:7210–7232`) separated from area mode's
one-word pipeline in items 5 and 8; the boundary "last completed D slot"
covers both. C-3 the three-way paragraph scoped (the systematic
classification is Release E's) and the verdicts tagged by kind. M-1 the
Copper measure's gap (ending step only). M-2 R0487 names Release E. M-3
ADR-0015 D4, R0396, R0446, R0481 in the citation list. M-4 [C] as R0485
defines it, with the code line. M-5 the track state file's §4 row D and
§7 ledger carry R0490.

## Attempt 12 — verdict FAIL (on revision 12; ≈ 100 citations and ≈ 165 figures checked; all five windows re-run bit-identical; six probe builds)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | §1 said "revision 9's instrument" for revision 12's captures | the captures' new lines | revision 13's, the release document listing each revision's additions |
| B-2 | the ± 99 argument named the blit-END transition; the one that moves a read between the BZERO columns is the step where BZERO CLEARS | the classification's mechanics | the instrument counts DMACONR reads in a step that changed `blt_busy` or `blt_zero`: 48.0 a frame on heavy; item (3) restated on it (≤ 195, up to one in five) |
| B-3 | "up to the last completed D slot" left the restarted blit's pointers one word behind: `blt_area_word` advances the pointers in the call that latches the word, and `blt_start` never resets `blt_pt` | `:6946–6956`, `:6775–6796` | item (5): materialise to the restart clock, suppress the latched word's write; item (8) restated consistently (the reset zeroes the pointers too) |
| B-4 | "the intro's CPU traffic is mostly bytes" — its reads are words (18,193 a frame); its WRITES are mostly bytes (268 against 7) | the instrument now splits bytes by direction | corrected |

### Conditions and minors, all applied

C-1 the kind tags completed on §3.5, §3.6 and the four "Parallelizability:
none" verdicts. C-2 every resolution's winner/loser printed. C-3 the
line ∩ latched count printed (0 of 1,097). C-4 the disk's flush set
enumerated (≥ 9) before the comparison. M-1 audio fetches 0 on Workbench.
M-2 DTP-3 at `:131`. M-3 the Copper's duplicate mention.

## Attempt 13 — verdict FAIL (on revision 13; ≈ 115 citations and ≈ 200 figures checked; all five windows re-run bit-identical; two probes)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the superseded "≤ 99 blit-end" bound survived at three sites against item (3)'s measured 48.0 | `run_chipdep.c`'s transition predicate | all three restated on the measured transition-step count |
| B-2 | serial's flush set of three omitted SERPER writes (the bit interval is reloaded from SERPER at every bit boundary, `:6267`, `:6276`, `:6343`) and reset | the call sites | five items; the comparison with audio restated |
| B-3 | the track state's R0490 rows one revision behind | the state file | updated (and at every revision from now) |

### Conditions and minors, all applied

C-1 §5's "does not establish": the fill and `blt_line_pixel` are folded,
`blt_minterm` is isolated. C-2 the D-only blit (`datapath_at_d`, `:7184`,
`:7193`, `:7249–7254`) computes in the D slot that writes — nothing
latched — which with line mode explains 80.5 % / 61.9 %. C-3 `blt_start`'s
reset list completed; `blt_b_hold` and `blt_fill_carry` named among the
surviving state. C-4 "two or more" (one boot read matched three; 29 loser
cells against 28). C-5 §3.2's parallelizability tag. M-1 item (1)'s
boundary: to the reader's clock, not beyond. M-2 §5's [M] carries the
blind spot.

## Attempt 14 — verdict FAIL (on revision 14; ≈ 95 citations and ≈ 215 figures checked; all five windows re-run bit-identical; three probes and a six-frame static Copper dump)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the boot's unlatched busy steps are 80 % a third kind — a sourced blit whose D slot is not the cycle's last (`blt_build_sequence` pads to 2 + USEB + (USEC ∧ USED), `:6720–6728`) — not the fills the text named | the instrument now splits them: 320,095 / 77,867 / 1,097 | the three kinds stated with their counts |
| B-2 | the transition-step reads were applied as a symmetric ± to all three columns; they land 0 / 5,178 / 42,795 | the instrument now prints the column | intervals 48–96 / 843–891 / 76–118; F-D3 restated |
| B-3 | "the same lists as KS screen" false at frame 520 (COP2LC `$00276`, zero-filled: the 27 sub-$080 MOVEs) | the static read at 520 and 560 | stated |

### Condition and minor, applied

C-1 the predicate detects the misplaceable reads it can see (a flag that
changes and changes back is not counted). M-1 the sprites separated from
the three Class B participants in §0.

## Attempt 15 — verdict FAIL (on revision 15; ≈ 90 citations and ≈ 240 figures checked; all five windows re-run bit-identical; five probes)

### Blocking, confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | §2's caption said "revision 13's instrument" for revision 15's captures | the captures | revision 16's, the caption re-stamped and the README cited |

### Conditions and minors, all applied

C-1 the idle column's one-sided interval rests on the transition reads'
flag kind, which the instrument now prints (42,756 / 5,178 / 39). C-2 the
"39 reads" now printed. C-3 F-D3's denominator as the interval 896–939.
M-1 the release document's stacked "it adds" clauses replaced by a
pointer to the README's per-revision list. M-2 the intro's reads "mostly
words" (244 bytes a frame).

## Attempt 16 — verdict FAIL (on revision 16; 113 citations checked; all five windows re-run bit-identical; six probes)

### Blocking, confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | F-D2's "an area blit's D range is contiguous": every heavy blit has BLTDMOD ≠ 0 with width and height above 1 — a strided rectangle | `:6946–6956`; the instrument now counts strided BLTSIZEs: 99,084 of 99,084 | restated: a row-strided span or its bounding box |

### Conditions and minors, all applied

C-1 the joint column × flag table printed; the idle column's
one-sidedness derived from it. C-2 the "39" are blit starts; the hidden
case — BZERO set and cleared inside the BLTSIZE step — counted: 67,067 on
heavy. M-1 649. M-2 96.2 + 99.1. M-3 "no fold".

## Attempt 17 — verdict FAIL (on revision 17; 115 citations and ≈ 250 figures checked; all five windows re-run bit-identical; six probes)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "the 39 both-flags reads are blit starts": the joint table bins all 39 IDLE (`blt_busy` 0 at the step's end), so they are blit ENDS in which BZERO cleared and the blit finished in one step — two transitions | the joint table; `blt_busy`'s three writers | restated from the printed table |
| B-2 | the captures' caption said revision 16's instrument | the captures' revision-17 lines | revision 17's, unchanged at 18 |

### Condition, applied

C-1 flush item (2) carries item (1)'s bound: materialised to the writer's
clock and not beyond.

## Attempt 18 — verdict PASS WITH CONDITIONS (on revision 18; 109 citations checked; all five windows re-run bit-identical; the ungated decode and the static lists reproduced)

### Conditions, applied as revision 19

C-1 flush item (2)'s destination half is a write-after-write pair the
instrument does not record: the measured parenthetical scoped to the source
half, the gap added to §5. C-2 the 39's direction argued by excluding the
two alternatives (a blit starting and finishing in one step — impossible at
≈ 28.7 busy steps a blit — and a reset inside the step, not exercised).

### Minors, applied

M-1 4-plane's 0 of 11,467 strided blits quoted beside heavy's 99,084 and
the boot's 66. M-2 "the window's placeholder, $0000" (ADR-0036 D2,
C-BL10).

**Gate 2 closed at revision 19; R0490 FROZEN 2026-09-23.**
