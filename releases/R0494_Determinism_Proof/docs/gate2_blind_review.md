# R0494 — Gate 2 blind review of the determinism and synchronisation proof

Independent reviewers (Opus, read-only, adversarial), one fresh reviewer
per attempt, revision N at attempt N; every finding re-verified by the
session at the source before being applied; every repair grepped for in
the analysis, the release document and the state file before the next
attempt (DTP-9). The brief tells the reviewer R0454 is FROZEN and MERGED
and asks it to CONSTRUCT counterexamples against the invariants.

## Attempt 1 — verdict FAIL (on revision 1; 6 blocking, 10 conditions, 8 minor)

### Blocking, all confirmed and applied in revision 2

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | I1 put "the run's own earlier D writes" in the snapshot taken at BLTSIZE — they do not exist yet; item 7 (self-overlap) is a worker obligation: line mode fetches C through `blt_pt[2]` and writes D through `blt_pt[3]`, the same word every pixel | `am_chipset.c:7211–7212`, `:7025`; R0490 `:690–694` | I1 restated: the worker resolves self-overlap against its own output in run order |
| B-2 | I2 stated over chip-RAM words; `blt_zero` clears at the LATCH (`:6925`), two or three slots before the write — a DMACONR read in that window sees 0 on the serial model; the restart state (`blt_b_hold`, `blt_fill_carry`, the pointers) uncovered | `am_chipset.c:6925`, `:7280–7281`; R0490 item 5 | I2 restated as "materialise the run" with item 5's state enumeration |
| B-3 | "40–200 ns each way" — R0487 gives tens to a hundred each way, 40–200 a round trip | R0487 `:281–283` | corrected |
| B-4 | "48.0 a frame" attached to the two-transitions case; R0490's figures are 67,067 BLTSIZE steps, 48.0 reads in any-flag-changed steps, 39 reads in both-flags steps | R0490 `:600–614` | the three figures placed |
| B-5 | "latching one slot before its D write" — two or three under the padded cycles; source-less blits latch nothing | `am_chipset.c:7193`, `:7249–7250`, `:7280–7281`; R0490 item 5 | corrected |
| B-6 | "fourteen §13 cases" — §13 has sixteen; the cost rows misnamed | the brief | sixteen in fourteen rows; the four cost rows named as §3.3 names them |

### Conditions, all applied

C-1 the R0493 paraphrase de-quoted; item 2's three halves. C-2 `:242`
labelled a mean-derived bound; the ≈ 41-clock poll spacing beside it.
C-3 one enumeration over all eight items in §0, §4 and the state row;
item 6 quantified. C-4 the sound clause added. C-5 the clean's move
recorded as an amendment to ADR-0052 A1.1 for I, not a property. C-6 the
reference-semantics substitution made conditional where the chain is
made. C-7 worst-case branch paths moved to the cost cases with R0493's
bound. C-8 the busy-guest points converted by R0491's reciprocal. C-9
the copy-vs-stores comparative dropped. C-10 Sec. 10 dispositioned in §4;
`am_fb_rpi4.c:566` cited; the lists mirrored.

### Minor, all applied

M-1 IDLE slots. M-2 F-D1 for ≥ 36,756. M-3 item 3 flushes at every read
until BZERO 0. M-4 an exception's stack writes are item 2 events. M-5
256 of 312 lines. M-6 `:861–867`. M-7 §3.3, "EARLIER". M-8 F-D7's
assignment to H declined explicitly in §4.

Revision 2 committed for attempt 2.

## Attempt 2 — verdict FAIL (on revision 2; 7 blocking, 6 conditions, 5 minor; attempt-1 repairs confirmed)

### Blocking, all confirmed and applied in revision 3

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | a mid-run re-snapshot of "registers + source words + slot count" loses the run's carried per-word state — `blt_a_old` is re-derived every word (`:6802`, `:6858`); a USEA blit with ASH ≠ 0 re-snapshotted at word k shifts every later word wrongly | `am_chipset.c:6802`, `:6848–6858`, `:6870–6877`, `:6951–6952` | I1 and I2 carry the state list |
| B-2 | item 5 treated as always a restart; `blt_start` has one call site (BLTSIZE, `:2377`) — any other register write while busy continues the blit and the latched word IS written | `:2377`, `:6786`, `:7254`, `:867` | item 5 split: restart vs continuation, with the continuation rule (no suppression) |
| B-3 | "pointers stand, `blt_b_hold` and `blt_fill_carry` resume" at a reset — `am_chipset_reset` zeroes them all | `:842–868`; R0490 `:686–688` | item 8 scoped: only the landed D words survive |
| B-4 | "none inside a frame on heavy" — 54 a frame fall inside a frame (`:243`); the criterion is "inside a pending run" (36,756 ≈ 96 mean blits) | R0490 `:243`, `:246` | restated at both sites; KS boot's buckets stated, placement unresolved |
| B-5 | "≤ 192 A words" — 192 is the heavy mean; the maximum is 64 × 1,024 words | R0490 `:610`; `:6777–6781` | mean and maximum stated; the design's answer named |
| B-6 | the §13 sort stated three ways ("fourteen named cases", "four cost cases", "two excluded … three cost … two clauses") | the document | one sort, §0's, echoed |
| B-7 | "line mode's every pixel" — only while the dot stays in the word; none on a vertical-major line | `:7072–7084`, `:7103–7106` | corrected in §0 and the RAW row |

### Conditions, all applied

C-1 the latch-to-write distance is the cycle length, 2–4. C-2 item 6
needs no re-snapshot. C-3 item 5's "0.00" carries R0490's blind-spot
caveat. C-4 the same-cycle rule is R0485 Fact 1.3 (the grant loop settles
before the CPU's transfer), not the thirteen-stage order. C-5 the ≤ 195
anchored at `:616`. C-6 the state row's duplicated clause deleted.

### Minor, all applied

M-1 one instrument is `tools/research/` work, the other a Gate 4 test.
M-2 the memory-visibility row states the excluded case as excluded. M-3
the Reads list completed. M-4 the rewind answered (item 8 ends the run).
M-5 1.6 ms at the converted 10.4 of 125.4.

Revision 3 committed for attempt 3.

## Attempt 3 — verdict FAIL (on revision 3; 4 blocking, 5 conditions, 6 minor; attempt-2 repairs confirmed)

### Blocking, all confirmed and applied in revision 4

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | item 7's rule cited at `:690–694` (the P4/reset passage); it is `:672–676` | R0490 | corrected in the analysis and the release document |
| B-2 | the carried-state list short by three: `blt_line_dot_done` (SING, `:7023–7027`, `:7107`); BLTCON1's SIGN, rewritten by the run every pixel (`:7116–7119`) — which also falsifies "the registers do not change during the run"; the in-flight `blt_seq[]`/`blt_seq_len` (rebuilt only at a word's or pixel's end, `:7299`, `:7227`) — so the continuation rule's "re-derive the count" was wrong for the current word | `am_chipset.c` | all three added to I1/I2; the premise qualified; the continuation rule restated |
| B-3 | "the carried state stands" at a BLTSIZE restart — `blt_start` zeroes `blt_word`, `blt_row`, `blt_a_old`, `blt_b_old`, `blt_d_pending`, `blt_line_dot_done`, `blt_seq_pos`; only the pointers, `blt_b_hold`, `blt_fill_carry`, `blt_a_hold` and the data registers stand | `:6775–6796`, `:6731`; R0490 `:630–634` | the split stated at all three sites |
| B-4 | "two platform properties / two clauses" against three (the sound clause added at attempt 1) | the document | three, in §0, §1 and §2.2 |

### Conditions, all applied

C-1 the state row's "items 2/5/6" → items 2 and 5, item 6 none. C-2 the
snapshot is per enabled source channel (up to 3 × 192 mean, 384 KB
maximum). C-3 `blt_adat` `:6838`, `blt_bdat` `:6868–6870`. C-4 a shallow
horizontal-major line's consecutive pixels, wherever no vertical step
and no word crossing intervenes. C-5 audio's candidate declined
explicitly with owner and reopening trigger.

### Minor, all applied

M-1 the latch-to-write distance is `index(D) + 1`. M-2 BLTCMOD = 0
self-overlaps every pixel. M-3 313 lines under LACE. M-4 the instrument's
description quoted from `:588`. M-5 3.6 KB derived [C]. M-6 `:978–984`.

Revision 4 committed for attempt 4.

## Attempt 4 — verdict FAIL (on revision 4; 2 blocking, 6 conditions, 7 minor; attempt-3 repairs confirmed; every carried-state line read at HEAD)

### Blocking, both confirmed and applied in revision 5

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the continuation rule's "the new register value taking effect at the next `blt_build_sequence`" — only USEx/LINE wait for the rebuild; `blt_area_word` and `blt_line_pixel` read the minterm, shifts, masks, width and modulos LIVE at the cycle's last slot (an LF change between A and D slots changes the current word and BZERO) | `am_chipset.c:6829–6837`, `:6848–6849`, `:6934`, `:6952`, `:7002–7010`, `:7263` | the clause scoped to USEx/LINE; the live registers named; the counterexample stated as reproduced |
| B-2 | I2's "`blt_zero` clears at the latch, two to four slots before the write" is false for line mode (`:7016`/`:7025`, same slot) and source-less blits (`:7250`/`:7252–7254`, same slot); the quantity is `index(D) + 1` | `am_chipset.c`; R0490 `:644–646`, `:658–660` | restated per shape; the state row mirrored |

### Conditions, all applied

C-1 the A72 coherency premise made conditional on Sec. 13's open
precondition (`:1217–1220`, the armstub / `CPUECTLR_EL1`). C-2 the restart
list gained the denial count, BBUSY/BZERO set, line-mode `blt_a_hold`
(R0490 `:623–626`); "exact list" dropped. C-3 fourteen rows for the
blitter, nine for the presentation worker. C-4 §0's snapshot cite split
between `:704–708` and `:556–557`. C-5 the state row's joins clause
restored to items 2/5/6/8. C-6 the eager snapshot's source-read cost on
Core 0 named as a design term.

### Minor, all applied

M-1 `:6795`. M-2 two pointers, one address. M-3 `:6716` for line mode.
M-4 382 cited to R0493 §2.1. M-5 the 0.05 threshold caveat. M-6 B8's
drain site moves with B4's. M-7 "the same word" qualified by BLTCPT =
BLTDPT.

Revision 5 committed for attempt 5.

## Attempt 5 — verdict FAIL (on revision 5; 4 blocking, 3 conditions, 4 minor; attempt-4 repairs confirmed; every `am_chipset.c` line re-read)

### Blocking, all confirmed and applied in revision 6

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | `blt_zero` missing from the carried state — set by `blt_start`, cleared sticky by the run; a re-snapshot without it ends a blit with BZERO 1 where the serial model gives 0 | `:6789`, `:6925`, `:7016` | added to I1, I2 and the worker's record; "two registers the run itself mutates" |
| B-2 | "only USEx/LINE wait for the rebuild" — they too are read live at every slot (`:7183–7184`, `:7193`, `:6934`, `:6946–6949`); only the slot SEQUENCE waits | `am_chipset.c` | the clause restated; the USEA counterexample stated as reproduced |
| B-3 | the worker's per-step record (D word, BZERO, pointers, two holds) was a strict subset of I2's state | the document | the record made I1/I2's enumeration |
| B-4 | "`index(D) + 1`, 2–4 slots" is false for the last word: a one-slot `[D]` flush writes it 1 slot after the latch | `:7289–7294`, `:7268–7273` | stated in §1 and I2 |

### Conditions, all applied

C-1 B3′'s throttle-wait drain moves with B4/B8 (one consumer). C-2
"immutable until the next flush that moves an input"; "write-once per
segment". C-3 the release document's list gained `:7016`, `:7002–7010`,
`:7097–7098`; the state row's I2 clause extended.

### Minor, all applied

M-1 R0490's "ends with nothing latched". M-2 `:6724–6726`. M-3 the width
is BLTSIZE-derived. M-4 line mode's pointers advance in `blt_line_pixel`.

Revision 6 committed for attempt 6.

## Attempt 6 — revision 6 — FAIL (2026-09-23, blind Opus)

| # | finding | verified at | applied in revision 7 |
|---|---|---|---|
| B-1 | §0's I2 summary still said BZERO "clears at the latch, slots before the write" — false for the last word (one slot), line mode and source-less blits (the same slot) | `:6920–6925`, `:7016`, `:7250`, `:7289–7294` | scoped per shape in §0 |
| B-2 | §2.2's construction had Core 1 "post the flip"; the post is Core 0's (B3's mailbox round-trip), Core 1 marks the half | R0491 `:205`, `:683–687` | restated |
| B-3 | the release document's Gate 0 list lacked `:7016`, `:7002–7010`, `:7097–7098`, `:7183–7184`, `:7268–7273`, `:7289–7294`, R0491 `:206`, `main.c:1144` although attempt 5's C-3 row said the list had gained three of them | the list, re-read | all added; the log row below corrected; DTP-9 named in the release document |
| C-1 | the §3 RAW row's "most pixels of a horizontal-major line" overstated what §0 qualifies (until a word crossing or a vertical step) | `:7068–7086`, `:7100–7106` | qualified |
| C-2 | §0's I2 summary named a subset of the carried state | I1's enumeration | "and the whole carried per-word state I1 enumerates" |
| C-3 | §3.3's worst case "the B form plus the hand-offs ≈ 1–2 points" conflated R0493's baseline (the B form) with the cost above it | R0493 `:90`, `:96–97`, `:157`, `:248` | flush tests ≈ 1–2 points plus hand-offs ≈ 0.04–0.2 %, the B form as baseline |
| C-4 | `blt_step_kind` — set per clock by `blt_step` — was not placed relative to the observation set | `:7208`, `:7218–7221`, `:7256`; no reader outside the chipset | placed outside it, with the reason |
| M-1 | the worker-hazard row's "excluded by I3" — I3 forbids writes; the exclusion's reason is the worker's role | §2.1 | re-reasoned |
| M-2 | "the width changes only at a restart" — also at reset | `:863` | added |
| M-3 | §1's BZERO clause lacked "whether or not USED" | `:6920–6925` (node0126) | added |

**Correction to the attempt-5 record above:** its C-3 row ("the release
document's list gained `:7016`, `:7002–7010`, `:7097–7098`") was written
before the edit was made, and the edit was never made; revision 7 makes it.

Revision 7 committed for attempt 7.

## Attempt 7 — revision 7 — FAIL (2026-09-23, blind Opus)

| # | finding | verified at | applied in revision 8 |
|---|---|---|---|
| B-1 | §1's `blt_step_kind` clause said `:7256` downgrades "a source-less step with no write"; that `else` is a D slot with nothing pending — word 0 of a SOURCED blit (`:7196–7207`); a source-less blit computes in its D slot and always writes | `b4145f57~1` `:7244–7257` | restated |
| C-1 | the artifact's header said revision 6 and omitted attempt 6; the state file's two rows said revision 6 | read | header → revision 8 with the history; state file rows updated |
| C-2 | `am_chipset.h:2861–2867` cited for the per-line byte arithmetic; the struct is `:2874–2880`, 912 is `:1365` | read — **at HEAD, not at the pinned tree: attempt 8 refuted this row.** At `4b296ab5` the struct IS `:2861–2867` and the lifetime is `:2852–2854`; the reviewer read HEAD (+16 after R0496) and the session applied the instruction without re-checking | recited wrongly in revision 8; restored in revision 9 |
| C-3 | ADR-0058 A2 `:437` cited for 312/313; the claim is `:430–435` | read | recited |
| C-4 | the release document's Gate 0 list mirrors all 203 line citations but not the SECTIONS used (R0491 §0/§4.2/§4.4, R0493 §2.2, R0485 §3, R0486 S1–S4) | — | added |
| M-1 | citations are against the pre-R0496 tree while the document said HEAD | `git show b4145f57~1` | the pinned commit stated in the Gate 0 paragraph, with the +1 shift and why R0496 changes nothing |
| M-2 | "B1 costs 6 points" without provenance | R0491 §2 `:296–300`, `:322` | R0467's after-capture named |
| M-3 | I2's BZERO lead clause "the cycle's last slot" contradicted by its own source-less exception | — | lead with the datapath instant |
| M-4 | §2.2 queued every published line, §4 only the 256 window lines | — | §2.2 scoped |
| M-5 | 10.4/125.4 × 20 ms = 1.66 → "≈ 1.7 ms" | arithmetic | corrected |
| M-6 | §4's item-1 cell lacked §0's 0.05-events-a-frame qualifier | R0490 `:237–238` | carried |

Revision 8 committed for attempt 8.

## Attempt 8 — revision 8 — FAIL (2026-09-23, blind Opus)

| # | finding | verified at `4b296ab5` | applied in revision 9 |
|---|---|---|---|
| B-1 | "the 64 µs lifetime at `am_chipset.h:2865–2867`" — those lines are `units`/`vpos`/the struct's close; C-DN8's lifetime is `:2852–2854` | `git show 4b296ab5:include/aminds/am_chipset.h` | recited |
| B-2 | "the struct at `am_chipset.h:2874–2880`" — the struct is `:2861–2867` (attempt 7's C-2 read HEAD; the release document's Gate 2 prose repeated it) | same | recited; the attempt-7 row annotated above; the release document's prose corrected |
| C-1 | the section mirror still lacked R0490 §3.5/§5, R0487 §5.3, exec Sec. 6/6.1 — revision 8 applied attempt 7's enumeration instead of sweeping | grep of the proof's section references | added |
| C-2 | the pinned-tree statement named only `am_chipset.c`; the header shifted +16 below `:2477` | `git diff 4b296ab5 HEAD --stat include/aminds/am_chipset.h` | stated |
| M-1 | §1's source-less clause holds only with USED (`:7185–7193`) | read | qualified |
| M-2 | "items 2, 5, 6 as in the hand-off column" (item 6 has none there) | — | "at the rates the hand-off column gives (item 6: none)" |
| M-3 | "H's reading, as G's" uncited | R0493 `:266–272` | cited |
| M-4 | the release document's attempt-6 prose omitted M-3 | — | added |

**Lesson, recorded for the track:** a reviewer's repair instruction is a
finding like any other — verified at the document's PINNED tree before it
is applied, never at HEAD. Revision 9 committed for attempt 9.

## Attempt 9 — revision 9 — FAIL (2026-09-24, blind Opus)

| # | finding | verified | applied in revision 10 |
|---|---|---|---|
| B-1 | the release document's pinned-tree paragraph said "at HEAD every `am_chipset.c` line above 883 is one higher"; measured, the reset block is +1, `:2377` +2, the blitter band +3, the gate comment +6 | re-measured by the session by text search at HEAD: `:877`→`:878`, `:2377`→`:2379`, `:6690`→`:6693`, `:7299`→`:7302`, `:7339`→`:7345` | the bands stated as measured on the day, with the rule that HEAD drifts and the pinned tree is the reference |
| C-1 | "≈ 0.1 µs board [E]" without a source | R0493 `:83` ("≈ 0.10–0.13 µs a word (board [E])") | cited |
| C-2 | R0490's quotation runs to `:589` | read | `:588–589` in the proof and the list |
| C-3 | the header's shift "sixteen below `:2477`" over-general (+3 / +15 / +16 by band) | measured | bands stated |
| M-1 | I2's line clause omitted `blt_pt[0]`'s Bresenham advance | `:7043–7053` | added |
| M-2 | R0493 `:89`/`:247` carry the 99 round trips | read | `:89–90`, `:247–248` |
| M-3 | the queue's natural bound is the 256 window lines, not the field | R0491 `:202` | restated |
| M-4 | "64-byte alignment" without a source for the A72's line size | — | the constant left to the SMP Bring-Up release |
| M-5 | attempt 8's M-4 discharged inside attempt 7's prose | read | moved to attempt 6's |

Revision 10 committed for attempt 10.

## Attempt 10 — revision 10 — PASS WITH CONDITIONS (2026-09-24, blind Opus)

The first non-FAIL in ten attempts. The reviewer holds the proof sound:
the three invariants checkable at named lines, the reference semantics
explicitly conditional on R0490's own untested argument, the adversarial
sort complete against the brief, and the two bounds it cannot give held
open. Conditions and minors, all applied in revision 11:

| # | finding | verified | applied |
|---|---|---|---|
| C-1 | the Gate 0 list lacked **R0491 `:202`**, which revision 10 itself introduced when it applied attempt 9's M-3; the citation-pass date said 2026-09-23 for a revision written 2026-09-24 | the citation read at source: `:202` is B1's row, carrying the 256 window lines | added; the date corrected. **DTP-9 for the third time, in a third form — a repair that ADDS a citation must add it to the mirror in the same edit** |
| M-1 | the attempt-7 narrative discharged 9 of 11 items | read | the two added |
| M-2 | §2.1's "two registers the run itself mutates" undercounts — the pointers and the data registers are mutated too | `:6946–6956`, `:7043–7053`, `:7212`, `:7238–7244` | restated; I1/I2 already carried them, so no claim moves |

**Release H is FROZEN on this attempt**, by the precedent of Releases E, F
and G: the session applies a PASS WITH CONDITIONS's conditions and freezes,
recording the verdict and the conditions here. The reviewer's own
recommendation was that the three changes "do not require a tenth full
re-review".

