# ADR-0036 — Blitter: the OCS block-image transfer engine

- **Status:** **RATIFIED by Francesco, 2026-09-02**; **Amendment A1 (R0450) RATIFIED by Francesco 2026-09-10 ("ratifico"), together with the evidence-class ruling (A1.5) — D4's LINE start bit and D pointer re-decided on Kickstart 1.3 evidence; see the end of this document** **Amendment A2 (R0495) RATIFIED by Francesco 2026-09-23 ("Ok ratifico ADR-0036, confermo che su Amiga 500 i buchi non ci sono e si sente tutto alla perfezione") — D7's nasty-off release rule re-decided at node012B's own unit (three colour clocks, a released cycle the 68000 can use), the demo's clean playback on his A500 admitted as the secondary evidence class; shipped by the fix release R0496; see the end of this document.** **Amendment A3 (R0549) RATIFIED by Francesco 2026-11-01 ("R0549: D1 a, D2 sì, D3 a, D4 sì, D5 sì, D6 sì"; after the blind Gate 2, "R0549: B2 i; B3 sì; B4 ristretta; C5 sì") — C-BL1 re-decided: a blit step that moves no word executes in an open slot and claims nothing, at either BLTPRI (D5-A3.1); C-BL24 (LINE fourth slot) and C-BL25 (BLTPRI = 0 release on a no-move entry) added; the Frozen Reference corrected by base plus patch (R0549); see the end of this document.** **Amendment A4 (R0556) RATIFIED by Francesco 2026-11-08 ("R0556: R1 a, R2 a, R3 a, R4 a, R5 a, R6 a»") — C-BL21 re-decided: in LINE mode pixel 0 is written at BLTDPT, and after every pixel step D takes C's value (`blt_pt[3] := blt_pt[2]`), so later pixels land at C's address; BLTDMOD still not consulted; the Frozen Reference corrected by base plus patch (R0556, one patch for the release); see the end of this document.** ("ok procedi con
  il Gate3", after the attempt-2 PASS WITH CONDITIONS below was carried
  to him with its conditions applied). Gate 3 implementation follows on
  Opus within D11's bounds. **Gate 3/4 annotations (2026-09-03, rule
  14, in place — this ADR is ratified and is not rewritten):** one
  internal contradiction found at Gate 3 (F-1, C-BL18's Copper clause;
  corrected below in D5 and D10, D6 governs), six renderings of ADR
  silences (R-1–R-6, recorded at the decision each fills), three
  bounded departures from D11's file bounds (D-1–D-3, recorded in D11).
  Full account: `releases/R0426_Blitter/docs/gate3_implementation_notes.md`.
  History: Gate 1 draft 2026-09-02; **Gate 2
  attempt 1 (blind Opus, `releases/R0426_Blitter/docs/gate2_review_attempt1.md`)
  returned FAIL with bounded remediation — nine blockers B1–B9, ten
  conditions c1–c10, the architectural thesis endorsed — all applied in
  this revision (each change is marked "*Gate 2 attempt 1: Bn/cn*" where
  it lands)**; **Gate 2 attempt 2 (blind Opus,
  `releases/R0426_Blitter/docs/gate2_review_attempt2.md`): PASS WITH
  CONDITIONS — zero blockers, all nineteen attempt-1 items verified
  closed, seven conditions C1–C7, applied in this revision (marked
  "*Gate 2 attempt 2: Cn*").** Ratified as above (Manifest §4.1, §6.3). Model: drafted and revised on the
  session's model; the Gate Model Policy escalates R0426 to Opus for
  Gates 2 and 3 by Gate 0's own dependency analysis (research record,
  "Dependency analysis"). Release document:
  `releases/R0426_Blitter/R0426_Blitter.md` (written after Gate 1 —
  attempt 1's B5 found it missing; recorded there).
- **Date:** 2026-09-02.
- **Release:** R0426 (Blitter). Gate 0 record:
  `releases/R0426_Blitter/docs/research_gate0.md` (commit 93e0fc2) —
  every F-BLn and C-BLn cited below is defined there.
- **Amends:** ADR-0025 (interpretation I-7 — BBUSY/BZERO were rendered
  0 "while no blitter exists"; they become live status, D8); ADR-0027
  (the Copper WAIT's BFD bit "has no effect this release" — it gains its
  real semantics, D8); ADR-0028 Decision 4 / condition C-15 (the
  request-scalar decision it deferred to "the blitter release" is taken
  here, D6, under the invariant C-15 set: nothing observable changes
  while no blit is running); ADR-0031 Decision 9 (a second licensed
  storage writer, in the same translation unit, D5); ADR-0026's
  `steal_wait` field under ADR-0027's widened definition ("any Agnus DMA
  claimant", ADR-0027 Amends; `am_bus.c`) — the blitter is one more
  claimant; no record-format change (Consequences; *c6*).
  **ADR-0023 D3 is NOT amended but its first derivation point MOVES
  within its own statement** (*B1*): D3 places the in-tick `derive_ipl`
  "after the CIA streams and Decision 5's edge sampling"; this ADR moves
  that single block from its current position (before the fetch
  engines) to the TAIL of `am_chipset_tick`, after `blt_tick` (D8). It
  is still after the CIA streams and the edge sampling, still exactly
  one in-tick call, and every "BEFORE THE DERIVE BLOCK IS A CONSTRAINT"
  rationale (ADR-0029 D7, ADR-0031 D7, ADR-0032 D6) is preserved
  verbatim — those engines still run before the block, and nothing
  between the old and the new position reads `chipset->ipl`. ADR-0023
  is annotated in place with the new position. ADR-0015's pull-model
  arbiter is NOT amended in how or when the CPU asks for a slot: the bus
  gains one predicate test (D6) and one inline notification call (D7)
  *[Amendment A2 (R0495/R0496), RATIFIED 2026-09-23: superseded in part — ADR-0015 **Decision 4** IS amended (an odd slot the blitter released is CPU-eligible, C-BL22; the note is at `0015-timed-bus-path.md` D4), and the bus now carries TWO notification call sites in the one denial loop and a second predicate disjunct; the arrow's argument (B7b) is otherwise unchanged.]*;
  the notification is the first bus → chipset write outside the tick,
  an inversion of ADR-0015's arrow argued as such in D7 and Alternatives
  (*B7b*).
- **Ground truth:** AHRM chapter 6 (nodes 011A–012F), Appendix A's
  register nodes (001A–0020, 0028, 002F, 0031, 0036), chapter 2's WAIT
  nodes (0055, 0059, 005A), Figure 6-9 (node02D4) and Figure 6-13
  (node02DD) opened as images; the three executable listings
  (clearmem.asm node02DE, simpleline.asm node02DF, rotatebits.asm
  node02E0; the chapter's own setup pages node011B, node0129, node012D). RKRM chapter 27 consulted, no hardware fact. Emu68 not
  consulted (Gate 0 rule; secondary cross-check at Gates 3/4 only).

## Context

The blitter is the last Agnus DMA engine, and it is unlike the five
already modelled in four ways that make it new architecture rather than
another fixed-slot channel:

1. **It has no slot of its own.** Bitplanes, Copper, sprites, disk and
   audio each own positions on R0395's frozen grid. The blitter takes
   any open slot — odd or even, in any class the fixed engines leave
   unused this colour clock (F-BL11: node012B "If a device does not
   request one of its allocated time slots, the slot is open for other
   uses"; Figure 6-9's legend, node02D4 read as an image, "Slots
   available for Blitter, Copper and 68000" carrying a footnote marker
   whose footnote reads "These operations only take slots if the
   associated operation is being performed" — the marker glyph is
   rendered differently by different readers of the bitmap and is not
   reproduced here, *C7*). Its bus behaviour is therefore a *function of every
   other engine's* behaviour in the same CCK.
2. **It is a priority participant with a yield rule.** Display > Copper
   > blitter > 68000 (F-BL10, node012B: "The lowest priorities are
   assigned to the blitter and the 68000, in that order"), and BLTPRI = 0 makes the
   blitter release one CPU-eligible slot after the 68000 has been
   "unsatisfied for three consecutive memory cycles" (node012B, the
   BLS* pin of node023B). *[Amendment A2 (R0495/R0496), RATIFIED 2026-09-23: superseded — the count is over COLOUR CLOCKS and the release is the next OPEN slot at either parity, which the 68000 takes (C-BL22); see the end of this document.]* No engine so far has had a decision to make
   about the CPU.
3. **It writes memory at a program-chosen address stream** — the second
   storage-writing participant after the disk channel (ADR-0031 D9),
   and the first whose write timing a program can observe with ordinary
   loads, since BBUSY, BZERO, the BLIT interrupt and the Copper's WAIT
   all expose the blit's progress (F-BL9).
4. **Its per-word cycle count varies with the channel mix** (Table 6-2,
   F-BL8): from two slots (one source, or D alone) to four (all four
   channels), with a one-word write pipeline and a terminal flush.

The Gate 0 record established the register map, both datapaths (AREA
and LINE), the cycle table, the status bits and the arbitration facts
from the corpus, and left ten conventions where the corpus is silent.
This ADR fixes the model: its state, its per-CCK engine, its place in
the arbiter, and every convention (nineteen after Gate 1 and Gate 2
attempt 1) with an owner and a reopening trigger. It does not model ECS (BLTSIZV/BLTSIZH, BLTCON0L, DOFF, 5-bit
pointers — F-BL12, Roadmap §12).

## Decisions

### D1 — State: the blitter is `am_chipset_t` scalars, reset 0, nothing else

Following ADR-0028 D1's shape (per-engine scalars in the chipset struct,
no dynamic allocation, byte-wise deterministic), the blitter adds:

| scalar | width | what it is |
|---|---|---|
| `blt_con0`, `blt_con1` | u16 | BLTCON0/BLTCON1 as written; **the SIGN bit of `blt_con1` MUTATES during a LINE blit** (D4) — the program loads its initial value (node0129) and the hardware keeps it, and the register is write-only, so the mutation has no register-read observable. ASH and BSH do not mutate: the moving pixel bit and the rotating texture live in `blt_a_hold`/`blt_b_hold` (D4) |
| `blt_afwm`, `blt_alwm` | u16 | first/last word masks |
| `blt_pt[4]` | u32 | pointers, index 0..3 = A,B,C,D; composed from H (bits 18-16) and L (bits 15-1) writes and masked with `AM_CHIPSET_BPL_PT_MASK` ($07FFFE) after every write and every advance — BPLxPT's exact composing shape. Sources (*c2*): the width is node0020's 18-bit pointer and node011B's "On machines with 512 KB of Chip memory, the most significant 13 bits are ignored" (32 − 13 = 19 address bits, exactly the mask — the sentence behind D5's chip-RAM-only claim); the low bit is node011B's "Because the blitter works only on words, the least significant bit of the address is ignored" and node012D's "The least significant bit of all pointers and modulos is ignored" (F-BL5). `blt_pt[0]`'s low word doubles as the LINE accumulator (D4); the mask does not corrupt it for the documented setup (*C7*): node0129's 4dy − 2dx is even by construction, so bit 0 carries nothing, and its int16 sign is bit 15, untouched by a mask that clears bits 31-19 and 0; a program loading an odd BLTAPTL loses its bit 0 to the mask, which is the pointer register's own documented behaviour *[Amendment A1 (R0450), RATIFIED 2026-09-10: the ROM's 1× accumulator is odd whenever dx is odd and this mask drops bit 0 — decision-neutral (odd + even increments never reaches 0); A1.2.]* |
| `blt_mod[4]` | u16 | modulos as written, used as signed 16-bit with bit 0 ignored (F-BL5) |
| `blt_adat`, `blt_bdat`, `blt_cdat` | u16 | the three DATA registers, AS WRITTEN — by a program's BLTxDAT write or by the channel's DMA fetch: ONE register per channel fed by both sources, Figure 6-13's "A new"/"B new" (F-BL13), so a fetch overwrites a program's value (C-BL17). They are the pipeline's INPUT, never shifted in place (*B2*) |
| `blt_a_hold`, `blt_b_hold` | u16 | the PRESENTED A and B values — the barrel shifters' outputs, what enters the minterm (Figure 6-13's shifter outputs). Written (a) by a program's BLTADAT/BLTBDAT write, shifted at the load by the count then in force (D2, D3 step 0 — node012D: "Shifts are done on immediate data as soon as it is loaded"; node011F: loading a data register "'draws' the data through the machine and shifts it"), and (b) by the AREA pipeline per word (D3 steps 1–3). C has no shifter: `blt_cdat` is presented directly. In LINE mode `blt_a_hold` carries the moving pixel bit and `blt_b_hold` the rotating texture (D4) *[Amendment A1 (R0450), RATIFIED 2026-09-10: a third writer of `blt_a_hold` — BLTSIZE with LINE = 1 sets rot16(`blt_adat`, START) (C-BL20); see the end of this document.]* |
| `blt_a_old`, `blt_b_old` | u16 | the previous word of A and of B, the shifter's second input (Figure 6-13 "A old"/"B old"; node011F: "For the first word of the blit, zeros are shifted in" → both 0 at blit start; NOT reset per row — node011F's "on all other rows the blitter will shift in the bits that it shifted out of the previous row") |
| `blt_d_hold`, `blt_d_addr`, `blt_d_pending` | u16, u32, u8 | the one-word destination pipeline (D5) |
| `blt_fill_carry` | u8 | the fill carry across a row's words (D3) |
| `blt_width`, `blt_height` | u16 | decoded at the BLTSIZE write: w = bits 5-0 (0 → 64), h = bits 15-6 (0 → 1024) (F-BL4) |
| `blt_word`, `blt_row` | u16 | position in the blit (AREA: 0 ≤ word < width, 0 ≤ row < height; LINE: `blt_row` = pixel index k, 0 ≤ k < height) |
| `blt_seq[5]`, `blt_seq_len`, `blt_seq_pos` | u8 | the current word's slot sequence (D5), built once per word from the USE bits; five entries because the last word of a blit carries the template's N ≤ 4 steps plus the flush D (D5) |
| `blt_line_dot_done` | u8 | ONEDOT: a pixel has been written on the current scan line (D4) |
| `blt_busy`, `blt_zero` | u8 | BBUSY, BZERO (D8) |
| `blt_claimed` | u8 | THIS colour clock's request scalar, `bpl_claimed`/`cop_claimed`'s single-spelling pattern (D6) *[Amendment A3 (R0549), RATIFIED 2026-11-01: set where the claim is decided — 1 only if a word moves in the step (D5-A3.1) or C-BL24's LINE fourth slot; a step that moves no word executes and leaves it 0.]* |
| `blt_step_kind` | u8 | the step performed this CCK — `AM_CHIPSET_BLT_STEP_NONE/A/B/C/D/IDLE` — an observability scalar for Gate 4 (Table 6-2's sequences are asserted from it, D11), written every tick. *Gate 3 rendering R-2 (2026-09-03): it records the TRANSFER, not the template entry — a D-slot with nothing pending (word 0 of any sourced blit) and a LINE D-slot whose write ONEDOT suppressed hold the slot (C-BL1) but record IDLE, which is what Table 6-2 draws ("-") and what makes the asserted sequences literally comparable to node0127* *[Amendment A3 (R0549), RATIFIED 2026-11-01: superseded in part — such a slot no longer holds the slot: a step that moves no word claims nothing (D5-A3.1), except the LINE fourth slot (C-BL24); and the scalar is no longer observation-only: it DECIDES the claim (A3.2, "The role of `blt_step_kind` changes").]* |
| `blt_cpu_denied`, `blt_deny_count` | u8 | the BLS* monitor (D7) |
| `blt_released` | u8 | *[Amendment A2 (R0495/R0496), RATIFIED 2026-09-23: the released colour clock — 1 in exactly the CCK the blitter yields (D7-A2.2); cleared at the head of every `blt_tick` like `blt_claimed`; reset 0; the bus's only reader is `am_chipset_blitter_released` (C-BL22).]* |
| `dma_slot_taken` | u8 | NOT a blitter scalar: "a fixed-slot engine used this colour clock's slot". **Owner: `am_chipset_tick` itself** — a per-colour-clock scalar that the tick clears at its head and that exactly one producer may set per CCK: `dsk_tick`, `aud_tick` or `spr_tick`, when it actually transfers. Single-writer per CCK holds by an invariant stated in D6 and checked structurally at Gate 4 (*B7a*) |

Reset: every scalar 0 (C-BL8; node0029's "cleared by power-on reset"
is written for COPCON and there is no blitter-specific reset statement
in the corpus — recorded convention, owner this ADR, trigger a source
stating a non-zero blitter reset value). BBUSY = BZERO = 0 at reset
agrees with I-7's own rendering before this release, so the DMACONR
observable is continuous across R0426 for a machine that never blits.

### D2 — Register decode: $040–$074 become live WRITE registers; nothing else in the window changes

| offset | register | effect of a write |
|---|---|---|
| $040 | BLTCON0 | `blt_con0` := value |
| $042 | BLTCON1 | `blt_con1` := value |
| $044 / $046 | BLTAFWM / BLTALWM | masks |
| $048/$04A, $04C/$04E, $050/$052, $054/$056 | BLTCPTH/L, BLTBPTH/L, BLTAPTH/L, BLTDPTH/L | pointer halves, composed and masked as D1 says — the map's order is C, B, A, D (F-BL1) |
| $058 | BLTSIZE | decode w/h into `blt_width`/`blt_height`; `blt_word` := `blt_row` := 0; `blt_a_old` := `blt_b_old` := 0; `blt_d_pending` := 0; `blt_line_dot_done` := 0; `blt_busy` := 1; `blt_zero` := 1; `blt_deny_count` := 0; the first slot sequence is built (D5). BBUSY is set AT THE WRITE — A500 = Fat Agnus 8370/8371 (node0005), and node0123's Fat Agnus statement (F-BL9) is the one that applies. The first step executes in the first `blt_tick` that follows the write — the NEXT colour clock for a CPU write; for a Copper MOVE the blit is LIVE in the same colour clock and steps at the next open slot (C-BL18 as corrected at Gate 3, D5 "Start instant") *[Amendment A1 (R0450), RATIFIED 2026-09-10: with LINE = 1 it also sets `blt_a_hold` := rot16(`blt_adat`, START) (C-BL20).]* |
| $060, $062, $064, $066 | BLTCMOD, BLTBMOD, BLTAMOD, BLTDMOD | `blt_mod[2,1,0,3]` |
| $070, $072, $074 | BLTCDAT, BLTBDAT, BLTADAT | `blt_cdat` := value; `blt_bdat` := value AND `blt_b_hold` := rot(value, BSH); `blt_adat` := value AND `blt_a_hold` := rot(value, ASH) — the load-time shift of D3 step 0, with the count in force AT THE WRITE (node011F's warning: set the count first) and the direction in force at the write (right; left when BLTCON1's DESC bit is set at that moment — C-BL13, *c10*) *[Amendment A1 (R0450), RATIFIED 2026-09-10: in LINE mode the A value a pixel uses is re-derived at BLTSIZE from START (C-BL20); the load-time rotation still happens and is superseded.]* |
| $05A, $05C, $05E | ECS BLTCON0L, BLTSIZV, BLTSIZH | UNCHANGED — the window's placeholder (accepted, discarded): on OCS Agnus these offsets are unassigned (F-BL12). A program writing them is out of Roadmap §12's scope by definition |
| $000 | BLTDDAT | UNCHANGED, on both paths: a CPU write is accepted and discarded (node0060: "Blitter destination early read (dummy address)"; node001C: "a dummy address"); a CPU read stays the window placeholder — CC-27 is NOT joined, node001C's "cannot be read by the micro" (Gate 0 record, "In-repo inherited items") |

Reads of every write-only blitter register stay the window placeholder
(C-BL10). Writes while BBUSY = 1 LAND IMMEDIATELY in the named scalar
and take effect at the next step that reads it (C-BL6 — node0124:
"When a blit is in progress, none of the blitter registers should be
written"; node005D: "unpredictable results"; a deterministic rendering
is required and this is the one with no hidden state). A
BLTSIZE write while BBUSY = 1 restarts the blit with the new size and a
fresh pipeline — the same path as a fresh start (also C-BL6). The
Copper reaches all of these only through CDANG (node0052, already
modelled in `cop_move_allowed`); this ADR changes nothing there.

### D3 — The AREA datapath, per word (row r, word w; W = `blt_width`, H = `blt_height`)

Field names: BLTCON0 15-12 ASH, 11 USEA, 10 USEB, 9 USEC, 8 USED, 7-0
LF; BLTCON1 15-12 BSH, 4 EFE, 3 IFE, 2 FCI, 1 DESC, 0 LINE (F-BL2 —
FCI is bit 2 by node001A's register map, over node0122's prose "bit
3").

0. **Immediate data is shifted when loaded** (F-BL6: node012D "Shifts
   are done on immediate data as soon as it is loaded"; node011F "The
   act of loading one of the data registers 'draws' the data through
   the machine and shifts it", and its warning "Be sure to load the
   blitter immediate data registers only after setting the shift count
   in BLTCON0/BLTCON1 … if the last person left BSHIFT to be "4", and I
   load BDATA with "1" and then change BSHIFT to "2", the resulting
   BDATA that is used is "1<<4", not "1<<2""). A program's write of
   BLTADAT/BLTBDAT stores the value in `blt_adat`/`blt_bdat` AND stores
   rot(value, count) in `blt_a_hold`/`blt_b_hold`, where rot is step 2's
   32-bit shifter with BOTH halves holding the written word — a rotation
   right by ASH/BSH (left when DESC is set at the write; DESC is BLTCON1
   bit 1 only while LINE = 0 — with LINE = 1 that bit is SING and the
   rotation is always rightward, which is what D4 needs). The corpus
   fixes WHEN the shift happens, not its arithmetic: the warning's own
   number "1<<4" ($0010) matches neither a rotation ($1000) nor a
   zero-filled right shift ($0000) of $0001, so the form is conventional
   (C-BL13); the rotation is chosen because it is the only form under
   which the LINE texture keeps all sixteen bits (D4, rotatebits.asm).
   Loads do not touch `blt_a_old`/`blt_b_old` (C-BL13). **What a
   USEx = 0 blit then presents differs per channel, and the difference
   is the corpus's own (*Gate 2 attempt 1: B2, c3*):**
   - **A is re-derived per word from `blt_adat` by steps 1–2 whether or
     not USEA is set** — node011F "About disabling": "Disabling a channel
     simply turns off the memory fetches for that channel; all other
     operations are still performed, only from a constant value stored
     in the channel's data register", written for the A row mask of
     Figure 6-4, whose "alternative but more subtle way" (A preloaded
     $FFFF, "an A shift of five, a first word mask of all ones, and a
     last word mask with the rightmost nine bits set to zero", i.e.
     ASH 5 / AFWM $FFFF / ALWM $FE00) is stated equivalent to ASH 0 /
     AFWM $07FF / ALWM $FFF0 for a two-word row. **Verified under this
     rule**, ascending, with `blt_a_old` = 0 at blit start: word 0 =
     low16(($0000 ≪ 16 | $FFFF & $FFFF) ≫ 5) = $07FF; word 1 =
     low16(($FFFF ≪ 16 | $FFFF & $FE00) ≫ 5) = low16($FFFFFE00 ≫ 5) =
     $FFF0; the next row's word 0 = low16(($FE00 ≪ 16 | $FFFF) ≫ 5) =
     low16($FE00FFFF ≫ 5) = $07FF — identical to the first form's
     $07FF / $FFF0 on every row, 11 + 12 = 23 pixels from pixel 5, as the
     text requires. No other reading reproduces it: a load-time rotation
     presented unchanged gives word 0 = $FFFF (the Gate 1 draft, withdrawn
     at attempt 1), a load-time zero-filled shift gives word 1 = $07FF &
     $FE00 = $0600, and a per-word shift without the old-word chain gives
     word 1 = $07F0. So the per-word masks on a disabled A channel are a
     FINDING, not a convention (the record's F-BL6 is annotated), and A's
     load-time hold is superseded at the blit's first word; it is
     observable only in LINE mode (D4).
  *[Amendment A1 (R0450), RATIFIED 2026-09-10: after A1, A's load-time value is observable in NEITHER mode except through a load during a running blit (C-BL13 with C-BL6); in LINE mode it is superseded at BLTSIZE (C-BL20).]*
   - **B is presented as loaded**: with USEB = 0 the minterm sees
     `blt_b_hold` as the load left it, for every word — the warning's
     example ("the resulting BDATA that is used is "1<<4"", the count at
     the LOAD, not the count at use). A per-word re-derivation of B, as
     for A, would present the count in force at use and contradict the
     example.
   - **Family B record.** Two general statements conflict for a disabled
     channel with a non-zero shift — "all other operations are still
     performed" (per-word) against "the resulting BDATA that is used is
     the one shifted at load" — and each has exactly one worked example,
     on a different channel (Figure 6-4's alternative on A; the warning
     on B). The model follows each example on its own channel. The
     cross-application (A per the warning; B per "all other operations")
     is the conventional part of C-BL13, with a hardware trigger. The
     loaded value is the channel's constant for every word of a USEx = 0
     blit either way (node011B: "the constant value stored in the data
     register of that channel will be used for each blitter cycle").
1. **A input, every word.** a_src := `blt_adat` — freshly fetched at
   `blt_pt[0]` if USEA, the constant otherwise. Masks: if w = 0: a_src
   &= `blt_afwm`; if w = W−1: a_src &= `blt_alwm` (both when W = 1; w
   counts words IN FETCH ORDER, so in descending mode the first-word
   mask lands on the row's rightmost word — node0120) — masks BEFORE the
   shifter (F-BL6, Figure 6-13; node011F: "These masks are "anded" with
   the source data, before any shifts are applied"). `blt_adat` itself is
   not modified by the masks.
2. **A shift, every word.** ascending: a := low16(((blt_a_old << 16) |
   a_src) >> ASH); descending (DESC = 1): a := low16((((a_src << 16) |
   blt_a_old) << ASH) >> 16). Then `blt_a_old` := a_src (the masked
   word) and `blt_a_hold` := a. With ASH = 0 both forms reduce to a_src.
3. **B input and shift.** With USEB: `blt_bdat` := fetch at `blt_pt[1]`;
   no masks; the same two shift forms with BSH and `blt_b_old`; then
   `blt_b_old` := `blt_bdat` and `blt_b_hold` := b. Without USEB: b :=
   `blt_b_hold` as the load left it (step 0).
4. **C input.** With USEC: `blt_cdat` := fetch at `blt_pt[2]`; c :=
   `blt_cdat` either way.
5. **Minterm.** d := OR over every LF bit i that is set of minterm i,
   where bit 7 = ABC, 6 = AB~C, 5 = A~BC, 4 = A~B~C, 3 = ~ABC, 2 =
   ~AB~C, 1 = ~A~BC, 0 = ~A~B~C, evaluated bitwise over the 16 bits
   (F-BL2's Table 6-1). Checks: $CA = AB + ~AC (node011F's cookie-cut,
   rotatebits.asm's $0BCA); $FA = A + C (simpleline.asm's $0BFA); $4A
   = AB~C + ~AC (node001A's line XOR form).
6. **Fill** (IFE or EFE set): at w = 0 of every row `blt_fill_carry`
   := FCI (node0122: "the starting fill state beginning at the
   rightmost edge of each line"); then for bit i = 0 … 15 of d, in
   that order: in := d[i]; out := IFE ? (in | carry) : (in ^ carry);
   carry ^= in; d[i] := out. **Verified bit-exactly against all four
   worked words of node0122** (IFE/EFE × FCI = 0/1 on 00100100
   00011000 → 00111100 00011000, 00011100 00001000, 11100111 11111111,
   11100011 11110111) — this is the mechanism the manual's own examples
   define. When both IFE and EFE are set the inclusive rule applies
   (C-BL15 — the corpus defines neither the combination nor a
   priority; the inclusive form is the exclusive form OR-ed with the
   carry, so it is the superset). The mechanism runs whatever DESC is:
   in ascending mode the carry chains from a word to the word to its
   RIGHT, which is why node012D says fill "only works correctly in
   descending mode" — the model reproduces that, it does not paper
   over it (C-BL15's other half).
7. **Zero detect.** if d ≠ 0: `blt_zero` := 0 — on the fill output, on
   every word, whether or not USED (node0126: "zero bits for all
   destination bits, even if those destination bits are not written
   due to the D DMA channel being disabled").
8. **Destination.** if USED: `blt_d_hold` := d, `blt_d_addr` :=
   `blt_pt[3]`, `blt_d_pending` := 1, and `blt_pt[3]` advances now
   (step 9) so that "after the blitter is finished, it will contain the
   last data address (plus increment and modulo)" (node0020) holds
   whatever the flush timing; the WRITE happens in a later slot (D5).
9. **Pointer advance**, for each channel that transferred this word:
   ±2 (DESC subtracts — F-BL6), and at w = W−1 additionally ± its
   modulo (sign-extended 16-bit, bit 0 cleared — F-BL5), masked to
   `AM_CHIPSET_BPL_PT_MASK`. A disabled channel's pointer does not
   move (C-BL17: "no memory cycles will be executed for that channel",
   node011B; a pointer that is never used has no reason to change).
10. **Counters.** w := w+1; at w = W: w := 0, r := r+1; at r = H the
    blit is complete except for the pending destination word (D5).

### D4 — The LINE datapath, per pixel k (LINE = 1)

Field names change (F-BL3, node001A's LINE DRAW columns): BLTCON0
15-12 START (the x position within the word, 0 = bit 15), 11-8 USE bits
(the manual requires 1011), 7-0 LF; BLTCON1 15-12 TEXTURE (the texture
start bit), 6 SIGN, 5 reserved (OVFLAG, must be 0), 4 SUD, 3 SUL, 2
AUL, 1 SING (ONEDOT), 0 LINE. Setup per node0129 (dx = major delta, dy
= minor delta): BLTAPTL = 4dy − 2dx, SIGN = 1 iff that is negative;
BLTAMOD = 4(dy − dx); BLTBMOD = 4dy; BLTADAT = $8000; BLTAFWM = BLTALWM
= $FFFF; BLTCPT = BLTDPT = the word holding (x1, y1); BLTCMOD = BLTDMOD
= the bitplane's byte width; BLTSIZE h = dx + 1, w = 2. The model
reads those registers back as the following machine — the classic
Bresenham with error term 2dy − dx at twice the scale (C-BL4), which is
  *[Amendment A1 (R0450), RATIFIED 2026-09-10: C-BL4 rewritten — the model is scale-free for any consistent setup triple; node0020/node001F pair a 1× accumulator with 2× modulos, node0128/0129 give a consistent 2×, the ROM a consistent 1× (A1.2).]*
what the three coefficients are:

- **Octant decoding** (F-BL3, derived on all eight rows of Table 6-3
  against Figure 6-8): SUD = 1 iff the major axis is horizontal; AUL = 1
  iff the major step is negative (left, or up); SUL = 1 iff the minor
  step is negative. rotatebits.asm's $F049 (SUD 0, SUL 1, AUL 0) is a
  vertical line stepping down, whose minor (leftward) step never fires
  because dy = 0 — the listing's 16-word transposition, D11's oracle.
- **Number of pixels** = `blt_height` (h = dx + 1). The w field is not
  consulted (C-BL16: the manual requires 2 and defines nothing else).
- **Per pixel k** (k = 0 … h−1), in this order:
  1. Pixel A value: a := `blt_a_hold` & `blt_afwm` & `blt_alwm` — the
     loaded, load-shifted A value (D3 step 0: BLTADAT = $8000 written
  *[Amendment A1 (R0450), RATIFIED 2026-09-10: step 1 amended: `blt_a_hold` is set at BLTSIZE to rot16(BLTADAT, START as of BLTSIZE) — C-BL20; the "stale count's rotation" rendering below is superseded.]*
     after START is set, as both listings do — simpleline.asm writes
     BLTCON0 then BLTADAT, rotatebits.asm writes BLTCON0, BLTCON1 then
     BLTADAT — gives ror16($8000, START) = $8000 >> START, the pixel's
     bit) with both masks applied as a one-word row (the setup requires
     both at $FFFF, so they are in the path). START's meaning is derived
     from simpleline.asm, not printed anywhere (node001A says only
     "Starting point of line (0 thru 15 hex)"): the listing's `ror.l
     #4,d0` ("move upper four bits into hi word") followed by `swap d0`
     ("get the four bits of x1") and `or.w #$BFA,d0` puts x1's low four
     bits in bits 15-12 of the BLTCON0 word — given the premise, true of
     the listing's own register use, that d0's high word is zero when x1
     is rotated (there is no explicit `and.w #$000f` in node02DF; *C1*
     corrected the Gate 1 wording, which had invented one). So START =
     x1 & 15, and START must select pixel x1 of the word, whose bit is
     15 − (x1 & 15) — hence "0 = bit 15" (*B3*). "The A bit is automatically moved across
     the word by the hardware" (node001A): the bit moves in
     `blt_a_hold` at each horizontal step (step 6). A program that writes
     BLTADAT before BLTCON0 gets the stale count's rotation — the
     warning's "unpredictable results", rendered deterministically.
  2. Texture: t := bit 0 of `blt_b_hold`, the load-rotated B value
     (D3 step 0), which rotates LEFT by one bit after every pixel (step
     6). Unfolded: pixel k reads bit ((BSH − k) mod 16) of the word the
     program wrote — C-BL5, sourced by rotatebits.asm (node02E0), which
     writes BLTCON1 = $F049 (BSH 15) once and then BLTBDAT before every
     BLTSIZE: with BSH = 15, row k receives raster pixel k = bit 15−k,
     the listing's stated purpose ("setting the specified bit of each
     word in the array according to the corresponding bit in the raster
     row"); and with BSH = 0 pixel 0 reads bit 0, node0128's "zero means
     the last significant bit". The B word presented to the minterm is t
     replicated over all 16 bits (C-BL5's other half — see Alternatives
     for why a rotation of the whole word cannot be it).
  3. With USEC: `blt_cdat` := fetch at `blt_pt[2]`; c := `blt_cdat`.
  4. d := LF(a, B-word, c), bitwise (D3 step 5); zero detect (D3
     step 7).
  5. Write: if USED *[R0504, ratified by Francesco 2026-09-29 in the release document: **if USEC** — USED has no effect on the LINE write, and with USEC clear nothing is drawn; convention C-BL23]* and not (ONEDOT and `blt_line_dot_done`): d is
     written at `blt_pt[3]` in the pixel's D slot (D5); on a write
     `blt_line_dot_done` := 1. ONEDOT suppresses the WRITE, not the
     slot and not the pixel (node001A's SING: "Single bit per horizontal
     line for use with subsequent area fill" — one written pixel per
     scan line).
  6. Advance (after the pixel, so pixel 0 is (x1, y1) exactly):
     - if SIGN = 0: take the MINOR step and acc := acc + BLTAMOD;
     - if SIGN = 1: acc := acc + BLTBMOD (no minor step);
     - take the MAJOR step always;
     - SIGN := (acc as int16) < 0, where acc is `blt_pt[0]`'s low 16
       bits — BLTAPTL "is used as an accumulator register" (node0020),
       so the program's initial SIGN is simply the sign of the value
       it loaded (node0129), and a program loading an inconsistent
       SIGN is followed for the first pixel only (C-BL4's residual
       — trigger: a program relying on that).
     - A horizontal step (major if SUD = 1, minor if SUD = 0) moves
       the pixel bit: rightward `blt_a_hold` := `blt_a_hold` >> 1,
       and if that leaves 0 (the bit left the word) `blt_a_hold` :=
       $8000 and 2 is added to `blt_pt[2]` and `blt_pt[3]`; leftward
       `blt_a_hold` := low16(`blt_a_hold` << 1), and if 0 then $0001
       and 2 is subtracted (word wrap). A vertical step adds ±BLTCMOD
       to `blt_pt[2]` and ±BLTDMOD to `blt_pt[3]` (sign-extended, bit
  *[Amendment A1 (R0450), RATIFIED 2026-09-10: step 6 amended: a vertical step adds ±BLTCMOD to BOTH `blt_pt[2]` and `blt_pt[3]`; BLTDMOD is not consulted in LINE mode — C-BL21.]*
  *[Amendment A4 (R0556), RATIFIED 2026-11-08: step 6 amended again: at the end of every pixel step, after the write (or its suppression) and after C's advance, `blt_pt[3]` := `blt_pt[2]` — pixel 0 at BLTDPT, later pixels where D was left; the moves of `blt_pt[3]` above become dead stores, kept with a comment (R3 a) — C-BL21 re-decided; see A4.2.]*
       0 cleared; the sign from AUL/SUL) and clears
       `blt_line_dot_done`. All pointers masked to
       `AM_CHIPSET_BPL_PT_MASK`.
     - `blt_b_hold` := rol16(`blt_b_hold`, 1) — the texture advances
       one bit per pixel, ONEDOT-suppressed pixels included.
  Tie rule: SIGN = 0 for acc = 0 (node0129's "< 0" test), so a zero
  error term takes the minor step — recorded as C-BL4's tie
  convention, trigger: a hardware-derived pixel dump of a line with a
  zero initial term.
- **A and B never access memory in LINE mode**, whatever USEA/USEB say
  (C-BL14): the setup loads BLTAPT with a slope number and BLTADAT with
  $8000, and a real fetch at that address would replace $8000 before
  the first pixel — the listings work on hardware, so no such fetch
  reaches the register. Whether Agnus performs a dummy A read cycle is
  not decidable from the corpus and is bus-invisible under C-BL1 (every
  slot of the pixel's cycle is held either way).
- BZERO, BBUSY and the BLIT interrupt behave as in AREA mode (D8).
  There is no flush in LINE mode: each pixel's write is in its own
  cycle (D5), so the blit completes at the last pixel's D slot.

### D5 — The cycle engine: one step per obtained slot, Table 6-2's template, every step holds the bus

**The template** (F-BL8, node012A's tick rule — 4 ticks per word, +2
with B, +2 with C and D both; one slot = 2 ticks = 1 CCK). For each
word of an AREA blit, with U the set of enabled channels, the slot
sequence is, in order:

    [A-fetch if A∈U] [B-fetch if B∈U] [C-fetch if C∈U] [D-slot if D∈U]
    [IDLE × (N − count so far)],   N = 2 + [B∈U] + [C∈U ∧ D∈U]

The **D-slot writes the newest destination word whose inputs were
complete before this word's cycle began**: with any source enabled that
is the PREVIOUS word (`blt_d_pending` from word w−1; at word 0 the
D-slot is idle — "A0 B0 C0 -", node0127: "the first two sets of sources
are fetched before the first destination is written"); with no source
enabled (row 1, D alone) it is THIS word, whose result needs no fetch
("D0 - D1 - D2"). **Ordering inside a word's cycle** (*C3*): the D-slot
comes after the word's fetch slots in the template, and there is one
`blt_d_hold`; so D3's steps 1–8 for word w — which end by loading
`blt_d_hold` with word w's result (step 8) — are evaluated AFTER word
w's D-slot has written the pending value from word w−1, never before.
Concretely, `blt_d_pending` is consumed by the D-slot and set by step 8
in that order. *Gate 3 rendering R-1 (2026-09-03): this paragraph's
earlier parenthetical "the datapath runs in the word's last fetch slot"
contradicted its own "evaluated AFTER word w's D-slot" and is withdrawn;
the behaviour clause governs (it is what reproduces node0127's rows F
and 1). The datapath runs at the END of the word's cycle, after the last
slot's own action — except when no source channel is enabled and USED is
set, when it runs in the D-slot before that slot's write. No new state.* **What Table 6-2
as printed agrees with, row by row** (*Gate 2 attempt 1: B4a* — the Gate 1 draft overclaimed "every
row"; regenerated here for the table's three-word blit and compared to
node0127 slot by slot): six rows match the template and the flush
exactly (F, E, A, 7, 5, 3); three rows print the flush one slot later
than the template ("- D": 9, B, D — the flush outliers below); six rows
print the LAST word without its trailing idle slot(s) (C, 8, 6, 4, 2,
1 — row 4 prints 7 slots where the template gives 9, row 1 prints 5
where it gives 6); row 0 (no channels) prints four dashes for three
words where the template gives two idle slots per word (F-BL8's
recorded outlier). Every row's slots-per-word count agrees with
node012A's rule (F-BL8, corrected: row C is 3, not 2). **The model
holds the template's N slots for EVERY word, the last included** —
node012A's rule is a per-word cost with no last-word exception, and the
table's own caveats call it an illustration; the six truncated tails
are recorded as convention C-BL19 with the same trigger as the flush
outliers. The truncation is observable: D5's end instant is "the last
idle of a blit with no pending destination", so BBUSY's clear and the
BLIT latch land up to two CCK later under the model than under the
printed rows for those six USE codes — a named, bounded deviation, not
a hidden one.

**The flush** (C-BL11): when the last word's cycle ends with
`blt_d_pending` = 1, ONE more slot follows, the D write. Table 6-2 is
inconsistent here — rows F, 7, 5 and 3 write in the first slot after
the last cycle, rows 9, B and D show one idle slot first. The manual's
formula `t = n × H × W / 7.16` (node012A) prices exactly N·W·H slots
and no flush at all — row F itself prints 13 slots against the
formula's 12 — so no flush form is "what the formula prices" (*B4b*:
the Gate 1 draft said so, and that was false). The immediate form is
chosen because it is the SMALLEST departure from the formula (one slot)
and is what rows F, 7, 5 and 3 — the ABCD row among them — draw; the
three disagreeing rows are B-iv outliers, recorded, trigger: hardware
bus-trace evidence of a D-only tail.

**LINE mode**: per pixel exactly four slots (node012A: 8 ticks per
pixel) — `[C-fetch or IDLE] [IDLE] [IDLE] [D-write or IDLE]` (C-BL3;
the read-early/write-late shape of the area pipeline, the pixel's own
write in its own cycle so that consecutive pixels in one word see each
other — see Alternatives). No flush.

**Every step holds a slot — C-BL1 REVERSED from the Gate 0 record's
draft form.** The record's C-BL1 said idle cycles do not claim; this
ADR decides the opposite, on two primary statements the record itself
quotes: BLTPRI is "preventing micro from stealing any bus cycles while
blitter DMA is running" (node002F), and with nasty on the blitter will
"keep the bus for every available Chip memory cycle. This could
potentially be every cycle" (node012B). Idle slots are Table 6-2's
own entries ("-"), part of the blit's cycle, and a blit that gave them
away would let the micro steal cycles while blitter DMA is running —
the thing node002F says BLTPRI prevents. So: **every step of a blit —
fetch, write or idle — requires ONE open slot, obtained through D6's
claim; exactly one step executes per obtained slot; a slot the blitter
does not obtain delays the blit by one CCK and executes nothing.** *[Amendment A3 (R0549), RATIFIED 2026-11-01: superseded — a step that moves no word (a template IDLE entry, or a D entry with nothing pending such as word 0's D) still requires one open slot and executes in it, but does NOT claim it (D5-A3.1); P1 and P4 are read as in A3.2 (D1 (a), B3).]* The
record is amended in place with a note pointing here (it is not
frozen).

*Gate 3 renderings (2026-09-03): R-5 — with a NULL storage view (the
bench posture `bpl_tick` and `cop_tick` already take) the blit claims
nothing and steps nothing; BBUSY holds. R-6 — LINE mode rebuilds its
four-slot sequence per pixel rather than reusing it, so a mid-blit
BLTCON0 write lands per C-BL6; identical behaviour otherwise.*

**The BLTEN/DMAEN gate** (C-BL12): `blt_tick` executes steps only while
DMACON has both DMAEN and BLTEN set (the same AND-of-two gate BPLEN,
COPEN, SPREN and DSKEN already use); otherwise the blit is PAUSED — no
claim, no step, BBUSY unchanged — and resumes where it stopped when
both are set again. A BLTSIZE write with the gate closed sets BBUSY
and waits. The corpus defines BLTEN only as "Blitter DMA enable"
(Table 7-6); pausing is the rendering under which enabling and
disabling are inverses, which is the least state.

**Start instant** (C-BL18, split by writer — *Gate 2 attempt 1: B6*):
the first step executes in the first `blt_tick` that runs after the
BLTSIZE write lands. **For a CPU write** that is the NEXT colour clock:
the timed access asks the bus, the CCK is ticked (and its `blt_tick`
has run), the grant happens and the store lands after it, so the blit
can take the very next CCK's slot. **For a Copper MOVE** it is the SAME
colour clock: `cop_execute` dispatches the MOVE through the custom
write path inside `cop_tick`, which D6 places before `blt_tick` in the
same tick, so a Copper-started blit takes its first step in the write's
own CCK — the same "a Copper MOVE at N is seen at N" ordering contract
ADR-0026, ADR-0027 and ADR-0028 each state for their registers. The
one-CCK asymmetry is the tick order, recorded here, not tuned.
*Gate 3 finding F-1 (2026-09-03, rule 14): the sentence "takes its first
step in the write's own CCK" is UNREACHABLE and is withdrawn. `cop_tick`
sets `cop_claimed` = 1 before it dispatches the MOVE through
`cop_execute`, so the MOVE's own colour clock is always Copper-claimed,
and D6 rule 3 forbids the blitter a Copper-claimed slot. D6 governs (the
reading that invents nothing; the alternative is a priority inversion
against node012B). Corrected contract: on the Copper path the blit is
LIVE in the MOVE's own CCK — `blt_busy` = 1, `blt_tick` sees it, the
monitor runs, DMACONR reads BBUSY — and its first STEP is the next open
slot; on the CPU path `blt_tick` does not see the blit until the next
CCK. The observable difference between the two writers is therefore
whether the write's own CCK counts as a blit CCK, not the first step's
instant. Asserted by test_blitter's Copper start-instant case, whose
message names this finding.* **End
instant**: the CCK in which the last step executes (the flush D, the
last pixel's D slot, or the last idle of a blit with no pending
destination) is the CCK in which `blt_busy` := 0 and INTREQ's BLIT bit
is latched and PRESENTED (D8).

**Memory access**: fetches are `am_memory_storage_read16`, the write is
`am_memory_storage_write16`, on pointers already masked to
`AM_CHIPSET_BPL_PT_MASK` — overlay-blind and chip-RAM-only by
construction (a 19-bit pointer cannot reach the $C00000 slow-RAM
window: the arithmetic behind the ratified configuration's "invisible
to the custom chips"). This is
the second `am_memory_storage_write16` caller in `src/machine/`, in the
same translation unit ADR-0031 D9 licensed; that decision's "one
licensed writer" becomes "two licensed writers, both in am_chipset.c".
`tests/check_bus_discipline.sh` check (4) sweeps by TRANSLATION UNIT
and therefore still holds unchanged; only its PASS message and the disk
channel's "only call" comment are reworded at Gate 3 (both listed in
D11's bounds, *c9*). Keeping the blitter inside `am_chipset.c` is
therefore load-bearing, not merely economical: check (4) exempts that
translation unit BY NAME, and a future split into an `am_blitter.c`
would trip the guard — recorded so that a later refactor discovers the
coupling here and not in a failing check.

### D6 — The slot model: open slots, the request scalar, the third bus predicate, engine order

**An open slot** at colour clock c is one where ALL of the following
hold, evaluated inside `blt_tick` for THIS CCK:

1. `am_chipset_slot_class(c)` ≠ `AM_SLOT_CLASS_REFRESH` — refresh
   slots are never open (Figure 6-9; ADR-0030's grid);
2. `dma_slot_taken` = 0 — the disk, audio or sprite engine that owns
   this CCK's class did not transfer in it (F-BL11's footnote: a class
   slot is available whenever "the associated operation" is not being
   performed; $35/$37 and every FREE slot are open by the same test);
3. `bpl_claimed` = 0 and `cop_claimed` = 0 — display and Copper
   outrank the blitter (F-BL10), and both scalars already describe
   this CCK by the time `blt_tick` runs.

`dma_slot_taken` is owned by `am_chipset_tick` (§15.6: one owner —
the tick clears it at its head before any engine runs and defines its
lifetime as one colour clock) and set by `dsk_tick`, `aud_tick` and
`spr_tick` at the point where each actually performs its transfer (a
fetch, or the disk's write). **Invariant that makes three producers one
writer** (*B7a*): the producers' slot ranges are DISJOINT on the R0395
grid — disk $07–$0B, audio $0D–$13, sprites $15–$33
(`am_chipset_slot_class`) — so in any colour clock at most one of them
can transfer and set it. A future engine that also writes it (a
re-anchored grid, a Denise-side claimant) must extend this invariant
explicitly; Gate 4 asserts the writer set structurally (D11.7) so the
extension cannot happen silently (§16.3). It adds no observable to those
engines (C-15 holds: without a blit nothing reads it).

**CC-24 becomes observable here** (*B8*): the model's REFRESH class is
three positions, $01/$03/$05, while node0042 states "There are four
refresh time slots" and Figure 6-9 draws four cells, the fourth at
CCK −1 under the figure's own "adjusted chart" footnote — the register's
convention CC-24 (R0414), fourth slot unplaced. Until now it cost
nothing, because no participant could take an odd slot outside its own
class. The blitter can, so under rule 1 the model offers a blit ONE
MORE open odd slot per scan line than the hardware would, wherever that
fourth refresh cycle actually sits — and, since A2 (R0496), a slot the
nasty-off RELEASE can land on too, so CC-24 perturbs the 68000's throughput
under a nasty-off blit by up to one colour clock per line. This is a §7.3-1 fidelity
consequence of an inherited convention, carried here with CC-24's own
owner (the milestone release flow) and trigger (modelling the Agnus
strobe registers, or a source placing the slot); D11.2's timing
assertions are bounded by it (they assert the model's grid, not the
hardware's line length).

**Cost** (§7.3-5, *c8*): `cpu_slot_is_eligible` — the file's own
"hottest path in the machine", where `AM_SLOT_CPU_ELIGIBLE` was made a
macro rather than a call — gains one inline scalar read (`blt_claimed`),
evaluated only when the two existing predicates already passed;
`blt_tick` runs every colour clock and, with no blit running, is one
branch on `blt_busy` plus the two-scalar clear of D7. Both are
constant-time and allocation-free; neither changes the arbiter's
asymptotics.

**The request scalar** `blt_claimed` is cleared at the head of
`blt_tick` and set to 1 in exactly one place — when the blitter takes
the slot (D5's "obtained") *[Amendment A3 (R0549), RATIFIED 2026-11-01: superseded in part — still one place, but "obtained" is no longer "claimed": a no-move step obtains its open slot and leaves the scalar 0 (D5-A3.1).]* — the single-spelling discipline of
`bpl_claimed` and `cop_claimed` (ADR-0026 D3, ADR-0027 D4). A new
inline predicate `am_chipset_blitter_claims(chipset)` reads it, and
`cpu_slot_is_eligible` in `am_bus.c` tests it AFTER the Copper's test:
the test order is the priority order display → Copper → blitter →
68000 (F-BL10), and a CPU denied by the blitter counts in
`steal_wait` exactly as one denied by bitplanes or Copper does — the
field's definition ("CCK spent denied by an Agnus DMA claimant") was
written for this (Consequences).

**Engine order is a CONSTRAINT** (ADR-0028 D2's own framing):
`blt_tick` runs LAST in `am_chipset_tick`, after `spr_tick`, so that
every claim and every `dma_slot_taken` write of this CCK precedes the
open-slot test. Moving it earlier is a defect, and Gate 4 asserts the
order structurally (D11).

**ADR-0028 D4 / C-15 is discharged as follows:** the sprite engine still
gets no request scalar of its own; its slot use reaches the arbiter
only through `dma_slot_taken` → blitter → `blt_claimed`, i.e. only
when a blit is competing. The CPU's own eligibility is unchanged by
sprites, as it always was (a sprite slot is odd, never CPU-eligible)
*[Amendment A2 (R0495/R0496), RATIFIED 2026-09-23: an odd slot CAN be CPU-eligible — the one the blitter released (C-BL22) — and a sprite that transfers closes that clock to the release, so sprite activity now defers the 68000's granted slot by a clock without ever denying it by a claim (R0496 test case 3).]*.
The `am_chipset.h` comment that records "no `spr_claimed`" is amended
at Gate 3 to say so.

### D7 — Blitter nasty: BLTPRI and the three-denials rule

Source (F-BL10, node012B): with BLTPRI = 0 "the DMA manager will
monitor the 68000 cycle requests. If the 68000 is unsatisfied for three
consecutive memory cycles, the blitter will release the bus for one
cycle"; with BLTPRI = 1 the blitter keeps every available cycle. The
monitored quantity is a *pending CPU request that was refused*, and the
only place in this model where that fact exists is the bus's denial
loop (`am_bus_cpu_cycle`, the `steal_wait++` branch: a pending
ARBITRATED access at a CPU-eligible slot, refused by a claimant). The
CPU-eligible slots are the even CCKs (H-3; `AM_SLOT_CPU_ELIGIBLE`), so
"three consecutive memory cycles" means three consecutive
CPU-eligible slots. *[Amendment A2 (R0495/R0496), RATIFIED 2026-09-23: superseded — the count is over COLOUR CLOCKS and the release is the next OPEN slot at either parity, which the 68000 takes (C-BL22); see the end of this document.]*

Mechanism, two halves and one arrow between them:

- **Bus → chipset (the monitor's input):** in the `steal_wait++`
  branch the bus calls a new inline setter,
  `am_chipset_note_cpu_denied(chipset)`, which sets `blt_cpu_denied` :=
  1. Nothing else in the bus changes: the CPU still asks the same way,
  the loop still calls `enter_one_cck` per denial. An odd-slot wait
  (`waits++`) is the grid, not a refusal, and is not reported *[Amendment A2 (R0495/R0496), RATIFIED 2026-09-23: superseded — the `waits++` branch reports too; the count is over COLOUR CLOCKS and the release is the next OPEN slot at either parity, which the 68000 takes (C-BL22); see the end of this document.]*. **This is
  an inversion of ADR-0015's arrow, and is argued as one** (*B7b*): the
  pull model flows chipset → bus (the bus reads recorded facts through
  const inline predicates); this setter is the first bus → chipset write
  outside `am_chipset_tick`. It is taken because the fact it carries — a
  pending CPU access was refused at a CPU-eligible slot *[Amendment A2 (R0495/R0496), RATIFIED 2026-09-23: an unsatisfied colour clock at EITHER parity]* — exists nowhere
  in the chipset and cannot be reconstructed from anything the chipset
  records (§14.2: arbitration is the bus's responsibility, and only the
  arbiter sees the refusal). It is bounded to one bit, one call site
  *[Amendment A2 (R0495/R0496), RATIFIED 2026-09-23: TWO call sites in the one denial loop — the `waits++` branch reports too; the bound and the argument otherwise stand]*,
  one scalar the chipset alone consumes and clears (§16.3: the coupling
  is explicit, named, and grep-visible); the bus never reaches blitter
  internals.
- **Chipset (the monitor):** at every CPU-eligible CCK *[Amendment A2 (R0495/R0496), RATIFIED 2026-09-23: at EVERY colour clock; the whole bullet is superseded as marked at its end]*, before the
  claim decision, `blt_tick` runs: if `blt_cpu_denied`: `blt_deny_count`
  := `blt_deny_count` + 1, else `blt_deny_count` := 0; then
  `blt_cpu_denied` := 0. **Timing of the flag** (*C4*): the bus sets it
  in the refused CCK N AFTER N's `blt_tick` has run (the refusal is
  observed on the already-ticked CCK, then `enter_one_cck` advances), so
  it is consumed at the next CPU-eligible CCK, N+2; `blt_tick` therefore
  reads and clears it ONLY at CPU-eligible CCKs — an odd-CCK clear would
  lose every denial and D7's three-then-yield result with it. Gate 4
  asserts the one-in-four pattern, which fails under an odd-CCK clear.
  *[Amendment A2 (R0495/R0496), RATIFIED 2026-09-23: superseded — the monitor runs, reads and clears at EVERY colour clock (the flag set in N is consumed at N+1; three colour clocks are node012B's own unit), and the released slot is the next OPEN one at either parity; the Gate 4 pattern is one-in-five (C-BL22); see the end of this document.]*
  *Gate 3 renderings (2026-09-03): R-3 — `blt_deny_count` SATURATES at
  the threshold 3 (this decision named no bound; an unbounded u8 would
  wrap and make the yield after a mid-blit BLTPRI clear depend on the
  wrap phase, §7.2); R-4 — the monitor runs at every CPU-eligible CCK
  *[Amendment A2 (R0495/R0496), RATIFIED 2026-09-23: R-4's first clause amended — the monitor runs at EVERY colour clock; its second clause, above the gate, stands, and the RELEASE runs below the gate (A2.2 clause i).]*
  while a blit exists, including while the BLTEN/DMAEN gate is shut
  (D5's pause is about steps), so the denial flag cannot survive a pause
  as stale state; it claims nothing either way.* If BLTPRI = 0 and `blt_deny_count` ≥ 3: the
  blitter DOES NOT CLAIM this slot (the released cycle), executes no
  step, and `blt_deny_count` := 0. Otherwise it proceeds to D6's open
  test and claim. With no blit running the tick clears both scalars.

Result under continuous contention with BLTPRI = 0: the blitter holds
three consecutive CPU-eligible slots the CPU asked for, then yields the
fourth — the 68000 obtains one access per four even CCKs, every odd
slot still going to the blitter *[Amendment A2 (R0495/R0496), RATIFIED 2026-09-23: superseded — the count is over COLOUR CLOCKS and the release is the next OPEN slot at either parity, which the 68000 takes — one access per FIVE colour clocks (C-BL22); see the end of this document.]*. With BLTPRI = 1 it never yields
(node002F). *[Amendment A3 (R0549), RATIFIED 2026-11-01: it never yields a slot it USES; slots in which no word moves stay open to the 68000 at either BLTPRI (D5-A3.1); at BLTPRI = 0 a release can fall on a no-move entry (C-BL25).]* The denial is counted whoever caused it (Copper or
bitplanes included): "the 68000 is unsatisfied" is a statement about
the CPU, and the release is the blitter's response to it. Convention
C-BL2 is thereby refined from the record's form to: the count is over
consecutive CPU-eligible slots at which a pending CPU access was
refused; a CPU that has no pending access resets it. Trigger: a
hardware trace of CPU throughput against a nasty-off blit. *[ADR-0036 A2, R0496, 2026-09-23: rewritten — three consecutive COLOUR CLOCKS unsatisfied, then one released OPEN slot at either parity, which the 68000 takes; the even-slot rendering was twice node012B's unit; second trigger: an original program whose timing fails under the rule and passes under a neighbour.]*

### D8 — Status and interrupts: BBUSY, BZERO, BLIT, the Copper's BFD

- **DMACONR** (offset $002) composes `dmacon | (blt_busy << 14) |
  (blt_zero << 13)`. Interpretation I-7 (ADR-0025 D3: both bits 0
  "while no blitter exists") retires; the write-path mask
  `AM_CHIPSET_DMACON_MASK` is unchanged — bits 14/13 are still not
  storage, they are the blitter's scalars read at composition time.
- **BBUSY** = `blt_busy`: set at the BLTSIZE write (D2), cleared in the
  end-instant CCK (D5). The manual's double-`btst` wait idiom
  (node0123: "The first 'test' of the blitter done bit may not return
  the correct result, but the second will") is offered for the OLDER
  Agnus ("not all machines will use these newer chips"); on Fat Agnus
  BBUSY is already set at the first `btst`, so the idiom discriminates
  nothing and is a COMPATIBILITY check at Gate 4, not a probe — the
  probe of the set instant is a white-box read of `blt_busy` in the
  write's own colour clock (D11.4; *c5*).
- **BZERO** = `blt_zero`: set to 1 at the BLTSIZE write, cleared by
  the first non-zero destination word (D3 step 7). The manual says the
  bit "is only valid after the blitter has completed" (node0126); the
  model's in-progress value is the running result, a deterministic
  rendering of a read the source calls invalid.
- **INTREQ bit 6 BLIT** ("Blitter finished", level 3 — node0036,
  F-BL9): latched in the end-instant CCK (`chipset->intreq |=
  AM_CHIPSET_INT_BLIT`) and PRESENTED in the same CCK. **Derivation
  point** (*Gate 2 attempt 1: B1* — the Gate 1 draft claimed the disk's
  DSKBLK pattern, but that pattern works because `dsk_tick` runs BEFORE
  the tick's single `if (changed) derive_ipl` block, and D6 places
  `blt_tick` LAST, after it; as drafted the level would have moved only
  at the next unrelated derivation, up to a frame later): the in-tick
  derivation block MOVES to the tail of `am_chipset_tick`, after
  `blt_tick`, and `blt_tick` takes `&changed` like `aud_tick`,
  `dsk_tick` and `ser_tick` do. ADR-0023 D3 is not amended — the block
  is still the one in-tick derivation point, still after the CIA
  streams and the edge sampling (Amends header); the move is
  behaviourally identical for every existing source because nothing
  between the old position and the tail reads `chipset->ipl`
  (`am_chipset_ipl` is its only reader, and the fetch engines and
  `spr_tick` do not call it), and the "BEFORE THE DERIVE BLOCK IS A
  CONSTRAINT" rationales of the audio, disk and UART engines remain
  true. Rejected: a third derivation point inside `blt_tick` (would
  amend ADR-0023 D3's "exactly one in-tick call"); a defined delay
  (would make D11.4 unprovable) — see Alternatives. Cleared only by a
  program's INTREQ write. `derive_ipl` already presents level 3.
  `AM_CHIPSET_INT_BLIT` ($0040), `AM_CHIPSET_DMACON_BLTEN` ($0040) and
  `AM_CHIPSET_DMACON_BLTPRI` ($0400) are added to the header (*c7*;
  the stored-mask claim holds: `AM_CHIPSET_DMACON_MASK` = $07FF covers
  bits 6 and 10).
- **Copper WAIT and SKIP with BFD** (IR2 bit 15; node005A: "not part
  of the beam counter comparison mask"): while `cop_state` = WAITING the
  WAIT condition becomes `cop_condition_met(...) && (BFD ||
  !blt_busy)`, and SKIP's skip condition is the SAME expression —
  **BFD applies to both, uniformly** (*c1*: the Gate 1 draft had SKIP
  ignore it, saying node0059 "gives no SKIP semantics"; node0059 in fact
  names bit 15 "The blitter-finished-disable bit" and cross-references
  "Using the Copper with the Blitter", node005D's definition — the
  reading with one rule and no special case). ADR-0027's "no effect this
  release" note (in `cop_execute`) retires. C-BL7 becomes: the uniform
  reading, trigger a source or trace distinguishing SKIP's BFD from
  WAIT's. The blitter-finished test reads `blt_busy` as of the current
  CCK — `cop_tick` runs before `blt_tick`, so a blit that ends in CCK c
  releases a waiting Copper in c+1 (a one-CCK ordering consequence,
  recorded, not tuned).

### D9 — What this ADR does NOT decide

Per-thief attribution in the bus trace (deferred at R0410, unchanged:
`steal_wait` counts the blitter too, with no new field); any ECS
behaviour (F-BL12); the graphics.library's ownership semantics (RKRM
chapter 27 — software, out of the hardware model); DiagROM's blitter
tests as evidence (Francesco's on-device track); a hardware bus-trace
oracle for Table 6-2 (the Visual/hardware track; every timing
convention below names it as its trigger).

### D10 — Conventions register (each with owner R0426/this ADR unless stated; trigger = what reopens it)

| id | convention as decided | trigger |
|---|---|---|
| ~~C-BL1~~ | ~~**every blit step, idle included, holds one obtained slot** (D5; reversed from the record's draft)~~ *[Amendment A3 (R0549), RATIFIED 2026-11-01: struck; C-BL1 rewritten below (A3.3).]* | ~~hardware trace showing the CPU inside a blit's idle slots with BLTPRI = 1~~ |
| C-BL2 | nasty-off = three consecutive refused CPU-eligible slots, then one released even slot (D7) *[ADR-0036 A2, R0496, 2026-09-23: rewritten — three consecutive COLOUR CLOCKS unsatisfied, then one released OPEN slot at either parity, which the 68000 takes; the even-slot rendering was twice node012B's unit.]* | CPU-throughput trace against a nasty-off blit; an original program whose timing fails under the rule and passes under a neighbour (A2) |
| C-BL22 *(A2, R0496)* | the 68000 is admitted to an ODD slot in exactly one case — the blitter released it this colour clock (`blt_released`); a deviation from node012B's "the 68000 uses only the even-numbered memory access cycles" / Figure 6-10 (F-6) and an amendment of ADR-0015 D4, taken on the rule's purpose, the manual's inconsistent parity labels (F-13) and Francesco's A500 (A2.3, A2.4). Owner: Custom Chipset | a hardware trace of the 68000's throughput against a nasty-off blit that resolves the released cycle's parity; or an original program whose timing discriminates V1 from this rule beyond the model's event-accuracy class |
| C-BL23 *(R0504, 2026-09-29)* | in LINE mode the D write is enabled by USEC, not USED; with USEC clear nothing is drawn (D4 step 5 as amended; corpus silent — WinUAE `975a167c` blitter.cpp:729, vAmiga `7ae95310` SlowBlitter.cpp:1449, *State of the Art*'s `$xA4A`) | a hardware capture of a LINE blit with exactly one of USEC/USED set |
| C-BL1 *(rewritten, A3, R0549)* | a blit step that moves a word holds one obtained slot (an A, B or C fetch, a D write with a word pending, the flush D, the LINE C, and the LINE fourth slot under C-BL24); a step that moves no word (a template IDLE entry, or a D entry with nothing pending, such as word 0's D of a sourced blit, Table 6-2's "-") needs an open slot, executes in it, and claims nothing, at either BLTPRI (D5-A3.1). Owner: R0549 / Amendment A3 | a hardware bus trace showing the 68000 refused a no-move step's slot during a blit, at either BLTPRI; or a primary statement that such slots occupy the bus |
| C-BL24 *(A3, R0549)* | in LINE mode a pixel's fourth slot claims whether or not a word moves in it — SING-suppressed, USED = 0, or USEC = 0 (C-BL23) (D5-A3.2; Francesco D3 (a)). Owner: R0549 / Amendment A3 | a hardware trace or a primary statement on the bus cycle of a line pixel's write slot when no write happens |
| C-BL25 *(A3, R0549)* | at BLTPRI = 0 A2's release is decided before the step; when the count reaches 3 at a no-move entry, that slot is the released cycle and the entry does not execute there, so the blit loses the colour clock (D5-A3.4; Francesco "B2 i"). Alternative not chosen: the idle step runs and the 68000's request counts as satisfied. Owner: R0549 / Amendment A3 | a hardware trace of a nasty-off blit with idle entries against a contending 68000, or a primary statement ordering the release against the blitter's sequencer |
| C-BL3 | LINE = 4 slots per pixel, `[C][-][-][D]`, no flush (D5) | bus trace of a line blit |
| C-BL4 | Bresenham at 2× scale; SIGN recomputed from BLTAPTL; tie (acc = 0) steps the minor axis; program's initial SIGN honoured for pixel 0 only (D4) | hardware pixel dump of a zero-term line, or of an inconsistent-SIGN program *[Amendment A1 (R0450), RATIFIED 2026-09-10: rewritten: scale-free for any consistent triple; the tie rule places two pixels of Kickstart 1.3's hand (#27, #33) — A1.2.]* |
| C-BL5 | texture bit for pixel k = bit 0 of the load-rotated B value rotated left k times = written-word bit (BSH − k) mod 16, replicated across the B word (D4) | a program whose line LF reads B outside the pixel position, with a hardware dump *[Amendment A1 (R0450), RATIFIED 2026-09-10: unchanged — B's load-time rotation stays C-BL5's source in LINE mode (A1.2).]* |
| C-BL6 | writes during a blit land immediately; BLTSIZE restarts (D2) | any source defining the "undefined" case |
| C-BL7 | BFD gates SKIP exactly as it gates WAIT — one rule (D8) | a source or trace distinguishing SKIP's BFD from WAIT's |
| C-BL8 | reset: all blitter state 0 (D1) | a source stating a non-zero reset value |
| C-BL9 | subsumed by D5's template (USE = 0 channels cost the template's idle slots, never fetch) | as C-BL11 |
| C-BL10 | CPU reads of write-only blitter registers → window placeholder (D2) | the placeholder's own owner (display milestone) |
| C-BL11 | immediate flush: the pending D is written in the first slot after the last word's cycle — one slot more than the formula, the smallest departure (D5) | hardware trace of a blit tail (rows 9/B/D's "- D" form would confirm the outliers instead) |
| C-BL12 | BLTEN/DMAEN cleared mid-blit PAUSES the blit; BBUSY stays set (D5) | a source or trace showing abort or completion instead |
| C-BL13 | immediate data: the sourced parts are WHEN (at the load, by the count then in force — node012D, node011F), that a disabled A is re-derived per word with masks and old-word chain (node011F "About disabling", Figure 6-4's alternative), and that a disabled B presents the load-time value (node011F's warning example); the conventional parts: the load's form is a ROTATION (both shifter halves = the written word) rather than a zero fill, its direction follows DESC as of the write (*c10*), loads leave the old-word registers alone, and the two channel rules are not cross-applied (D3 step 0) | a hardware result for an immediate-B AREA blit with a non-zero BSH (rotation vs zero fill), for an immediate A or B whose count changes between the load and BLTSIZE, or for a load between words of a running blit *[Amendment A1 (R0450), RATIFIED 2026-09-10: narrowed by channel and consequence; the row's replacement text and trigger are drafted in A1.2 (LINE-mode A decided by C-BL20; AREA A moot; B live in both modes; a load during a running blit jointly with C-BL6).]* |
| C-BL14 | no A or B memory access in LINE mode, whatever USEA/USEB (D4) | bus trace of a line blit |
| C-BL15 | fill: IFE wins when both IFE and EFE are set; the mechanism runs in ascending mode too (D3) | a source defining either |
| C-BL16 | LINE: w field not consulted, h = pixel count (D4) | a program relying on w ≠ 2 in LINE mode |
| C-BL17 | disabled-channel pointers never move; a DMA fetch overwrites the channel's data register `blt_xdat` (D3, D1) | a source stating otherwise |
| C-BL18 | first step in the first OPEN slot after the BLTSIZE write lands: for a CPU write the blit exists from the next CCK; for a Copper MOVE it is live in the write's own CCK but that CCK is Copper-claimed, so its first step is the next open slot (D5, as corrected by Gate 3 finding F-1 — the "same CCK first step" wording was unreachable) | a hardware trace of the start instant on either path |
| C-BL19 | the last word of an AREA blit holds the template's full N slots — Table 6-2's six truncated tails (rows C, 8, 6, 4, 2, 1) are outliers (D5) | as C-BL11: a hardware trace of a blit tail |

The live register (`CUSTOM_CHIPSET_MILESTONE_STATE.md`; since that milestone closed, the active state file — C-BL22's row lives in `PLATFORM_INPUT_MILESTONE_STATE.md`) carries each
row with these owners and triggers at Gate 5, per the project's
residual rule.

### D11 — Gate 3 constraints and Gate 4 obligations

Gate 3 (Opus, `gate-new-mechanism-implementation`) implements exactly
D1–D8 with these Smallest-Correct-Change bounds, exhaustive (*c9*):

- `am_bus.c`: (i) the third predicate test in `cpu_slot_is_eligible`
  and (ii) the setter call in the `steal_wait++` branch — nothing else;
- `am_chipset.c`: the D1 scalars and their reset; the D2 decode rows;
  `blt_tick` (D3–D7) called LAST in `am_chipset_tick`; the head clear of
  `dma_slot_taken`; one `dma_slot_taken` write each in `dsk_tick`,
  `aud_tick`, `spr_tick`; the in-tick `if (changed) derive_ipl` block
  moved to the tail after `blt_tick`, its comment updated to name the
  move and this ADR, `blt_tick` fed with `&changed` (D8); the WAIT
  condition in `cop_tick` and the SKIP condition plus the retiring BFD
  note in `cop_execute` (D8); DMACONR's composition (D8); the disk
  channel's "only call" storage-write comment reworded (D5). `bpl_tick`
  is untouched;
- `am_chipset.h`: the scalars, `am_chipset_blitter_claims`,
  `am_chipset_note_cpu_denied`, `AM_CHIPSET_INT_BLIT`,
  `AM_CHIPSET_DMACON_BLTEN`, `AM_CHIPSET_DMACON_BLTPRI`, the
  `AM_CHIPSET_BLT_STEP_*` values, the no-`spr_claimed` comment reworded
  (D6);
- one stale comment in `am_chipset.c`'s sprite slot-map block, whose
  prose still reads "$19 + 4n … sprite 7 at ($35,$37)" (R0413's
  pre-re-anchor spelling) while the constants beneath it say
  `AM_CHIPSET_SPR_SLOT_FIRST` $15 / `LAST` $33 and "$35/$37 are FREE"
  (R0414): the prose is corrected to $15 + 4n / ($31,$33) — comment
  only, no behaviour; included because D6 rule 2 relies on $35/$37
  being open and a Gate 3 implementer reading the prose first would be
  misled (*C5*, §7.2);
- `tests/check_bus_discipline.sh`: check (4)'s PASS message only — its
  logic is unchanged (D5);
- ADR annotations in place: ADR-0023 (derivation point position),
  ADR-0025 (I-7), ADR-0027 (BFD; `steal_wait` definition unchanged),
  ADR-0028 (D4/C-15), ADR-0031 (D9);
- the R0425 prefetch path is untouched (its fetches are ARBITRATED
  cycles and are refused by the new predicate like any other); nothing
  else in `src/` changes.

*Gate 3 departures from these bounds (2026-09-03, rule 14, each
reasoned in the implementation notes): D-1 — `src/hal/rpi4/main.c` and
`mmu.h` carry the `_Static_assert(sizeof(am_machine_t))` figure, which
D1's eighty bytes of scalars move from 1,311,416 to 1,311,496; the
assertion exists precisely to force a struct growth to be noticed
(Francesco's erratum ae304cc of the same day), so moving it is the
remedy working, not a bounds breach. D-2 — the audio `dma_slot_taken`
write sits in `aud_service`, the function `aud_tick` calls to perform the
transfer ("at the point where each actually performs its transfer");
`check_blitter_structure.sh` names the four writer functions explicitly.
D-3 — `spr_tick` needs one assignment, placed after its WAIT_VSTART block
where every remaining path performs exactly one fetch iff `can_fetch`.*

Gate 4 acceptance, in the project's white-box style (tests read the
chipset struct's scalars and step the machine by colour clocks):

1. **The three listings as programs**, assembled by hand into memory
   and run on the machine: **clearmem.asm with the corpus's own
   correction** (*B9*: node02DE's footnote, verbatim — "Roy Schneider says (in
   March 2019): I found a bug in the Blitter based memory clear function
   [...] This must be 'd1'. Othwerwise you overwrite memory." [sic] — the
   `dorest` block writes `move.w d0,BLTSIZE(a1)` where `d1` holds the
   chunk's size; the test runs the corrected `d1` form, and a second
   case runs the listing AS PRINTED and asserts what the model then
   does (*C2* corrected the arithmetic): the write follows `sub.l d1,d0`,
   which together with the first block's `sub.l d1,d0` has removed bits
   15-0 of the count from `d0`, so `d0`'s low word is ZERO and BLTSIZE =
   0 issues a 1024 × 64-word blit (128 K words) from the current D
   pointer — the footnote's "overwrite memory", by a full 128 KB block
   rather than by the intended chunk — while the pointer-continuation
   property the oracle exists for, node0020's "last data address plus
   increment and modulo", holds in both cases), simpleline.asm in at
   least one octant per SUD/AUL/SUL combination (eight lines; endpoints
   exact, one pixel per major step, Bresenham geometry), rotatebits.asm
   (the 16-word transposition: **word k bit (15 − d1) = raster bit
   15−k**, i.e. pixel d1 of each array word — START = d1 and pixel n is
   bit 15−n (D4 step 1; *B3*) — for two values of d1; the texture
   direction is only right if both pass).
2. **Table 6-2**: for each of the 16 USE combinations a 3-word × 2-row
   blit, the `blt_step_kind` sequence asserted CCK by CCK against the
   template, the full last word (C-BL19) and the flush (C-BL11) — the
   model's sequence, which matches node0127 as printed for rows F, E, A,
   7, 5, 3 and departs from it by the recorded conventions elsewhere;
   the tick formula's total against `t = n × H × W / 7.16` for one
   large blit (exceeding it by exactly the flush's one slot). All timing
   assertions are on the model's grid, whose REFRESH class is three
   slots (CC-24, D6): they do not claim the hardware's line length.
3. **Fill**: node0122's four worked words reproduced bit-exactly in
   DESC mode; one multi-word row showing the carry chain.
4. **Status**: BBUSY read as 1 from the chipset struct in the BLTSIZE
   write's own CCK (the probe) and the double-`btst` idiom passing (the
   compatibility check, *c5*), cleared in the end-instant CCK; BZERO on
   a zero and a non-zero result; BLIT in INTREQ at the end instant AND
   `am_chipset_ipl` presenting level 3 in that same CCK (the B1 check —
   with nothing else changing INTREQ in the frame); a Copper WAIT with
   BFD = 0 released one CCK after the blit ends, with BFD = 1 not held;
   a Copper SKIP with BFD = 0 not skipping while a blit runs, and
   skipping with BFD = 1 (C-BL7). Start instant on both paths (C-BL18,
   as corrected by F-1): a CPU-written BLTSIZE's first step in the next
   CCK; a Copper-MOVE BLTSIZE live (BBUSY, `cop_claimed`) in the same CCK
   and stepping at the next open slot.
5. **Contention**: a CPU loop with the bus trace on, against (a)
   BLTPRI = 1 — every even slot of the blit's span in `steal_wait`, *[Amendment A3 (R0549), RATIFIED 2026-11-01: every slot in which a word moves; the slots that move none are the 68000's (D5-A3.1; R0549's T-IDLE1, T-CONT).]*
   the CPU access lands after the blit; (b) BLTPRI = 0 — the
   one-in-four pattern of D7 *[A2: the one-in-five pattern of D7 as amended]*; (c) an odd slot taken by a sprite fetch
   (`dma_slot_taken`) — the blit delayed one CCK, the sprite fetch
   untouched; (d) display DMA on — bitplane slots skipped by the
   blitter, the total blit time lengthened by exactly the claimed
   count.
6. **C-15 invariance**: the full existing suite green with no blit ever
   started — every pre-R0426 bus trace and timing test unchanged
   byte-for-byte (the request-scalar decision must be invisible
   without a blit).
7. **Structural**: `blt_tick` is the last engine call in
   `am_chipset_tick` and the `if (changed) derive_ipl` block follows it
   (a grep-level check, like `check_bus_discipline.sh`'s others);
   `blt_claimed` is assigned in exactly two places (clear, set);
   **`dma_slot_taken` is assigned in exactly four places — the head
   clear and one set in each of `dsk_tick`, `aud_tick`, `spr_tick` —
   and in no other function** (the B7a writer-set check); reset of every
   D1 scalar to 0.

## Alternatives considered and rejected

- **Idle slots leave the bus open (the record's C-BL1).** Rejected on
  node002F and node012B (D5). It would also make a blit's duration
  depend on the CPU's instruction mix in a way no source describes. *[Amendment A3 (R0549), RATIFIED 2026-11-01: ADOPTED in the form of D5-A3.1 on the hardware observation O1 and the readings of A3.2; the duration ground does not apply at BLTPRI = 1, and at BLTPRI = 0 the dependence is node012B's own release rule (D5-A3.3, C-BL25).]*
- **Pipelined LINE writes (D of pixel k in pixel k+1's cycle, mirroring
  the area pipeline).** Two consecutive pixels in one word would then
  read C before the previous pixel's write, losing the earlier pixel —
  every x-major line would be wrong unless a forwarding path is
  invented. The hardware draws correct lines; the pixel's own write in
  its own cycle is the model that needs nothing invented, and the two
  are bus-indistinguishable under C-BL1 except for the absent flush.
- **The whole rotated B word as the minterm's B input in LINE mode.**
  A rotation by a START-independent amount cannot place texture bit
  (15−k) at the pixel position (15−START) for every START, yet
  rotatebits.asm transposes correctly for any bit number d1; so either
  the rotation depends on START (undocumented) or the B value seen at
  the pixel is not the rotated word. Replicating the single texture bit
  is the smallest rule that reproduces the listing for all 16 values of
  d1; the residual (B at non-pixel positions) is C-BL5's trigger.
- **One uniform rule for immediate data on both channels.** Four were
  *[Amendment A1 (R0450), RATIFIED 2026-09-10: its (c) relies on node011F's worked example as a result — it is a result for the B channel only (A1.4).]*
  weighed (*B2*): (a) load-time rotation presented unchanged in AREA
  mode — the Gate 1 draft — makes Figure 6-4's own alternative wrong
  (word 0 = $FFFF instead of $07FF); (b) load-time zero-filled shift —
  fails the same example at word 1 ($0600 instead of $FFF0) and
  destroys rotatebits.asm (BLTBDAT with BSH = 15 keeps one bit, rows
  1-15 of the transposition empty); (c) per-word re-derivation for both
  channels — contradicts node011F's warning example for B ("1<<4", the
  count at load) and node012D; (d) use-time shifting with no load-time
  effect — this ADR's first draft, contradicting the same two
  statements. Each uniform rule contradicts one of the manual's two
  worked examples; the per-channel model of D3 step 0 contradicts
  neither, and its residual — the cross-application — is C-BL13's
  trigger.
- **A third `derive_ipl` call inside `blt_tick`** (*B1*). Would present
  BLIT in the end-instant CCK too, but as a second in-tick derivation
  point it amends ADR-0023 D3's "exactly one in-tick call", and it is
  the pattern D3 rejected for the audio and disk engines, which were
  instead ordered before the block. Moving the block is the same
  discipline applied once more.
- **A defined, bounded BLIT delay** (*B1*). Present the level at the
  next existing derivation; the bound would be a frame (the next VERTB)
  and the level would depend on unrelated activity — unprovable for
  D11.4 and a hidden ordering dependency (§16.3).
- **The `[- D]` flush form (rows 9/B/D).** Rejected in favour of the
  formula's price and row F; recorded as outliers, C-BL11's trigger.
- **A per-engine "slot in use" flag instead of one `dma_slot_taken`
  scalar.** Three flags read by one consumer versus one scalar written
  by three producers — the scalar is fewer states, and the producers
  already run before the consumer by the existing order.
- **Counting the CPU's denials inside the chipset by inspecting the
  CPU.** The chipset has no view of a pending CPU access; only the bus
  knows one was refused. The setter is the one arrow that carries that
  fact — AGAINST the pull model's direction, which is why D7 argues it
  as an inversion of ADR-0015's arrow, bounded to one bit and one call
  site *[Amendment A2 (R0495/R0496), RATIFIED 2026-09-23: TWO call sites in the one denial loop; the bound and the argument otherwise stand]*, rather than as a continuation (*B7b*).
- **The `[A][B][C][D]` template truncated at the last word, as six rows
  of Table 6-2 print it** (*B4a*). Rejected: node012A's cost rule has no
  last-word exception, the table calls itself an illustration, and a
  last-word rule that depends on the USE code (six codes truncate, nine
  do not) is more state than the uniform template. Recorded as C-BL19.
- **Making BLTDDAT ($000) readable (joining CC-27).** node001C forbids
  it: "cannot be read by the micro".
- **Deriving a blitter reset value from Kickstart's initialisation.**
  Software initialisation is not a hardware reset value (§6.4).

## Consequences

- `am_chipset_t` grows by the D1 scalars; `am_chipset_tick` gains
  `blt_tick` last, a head clear of `dma_slot_taken`, and its in-tick
  IPL derivation block moves to the tail (D8); three engines gain one
  write each; `am_bus.c` gains one predicate test and one setter call *[Amendment A2 (R0495/R0496), RATIFIED 2026-09-23: two setter calls in the one denial loop, and the predicate test gains the `blt_released` disjunct (C-BL22).]*;
  the custom decode gains **20** WRITE registers (13 at $040–$058, 4 at
  $060–$066, 3 at $070–$074 — *c4*); the header gains one INT bit and
  two DMACON bit macros (BLTEN, BLTPRI — *c7*). No new files outside
  the release folder are required beyond the header/source pair already
  carrying every engine; keeping the blitter in `am_chipset.c` is tied
  to check (4)'s by-name exemption (D5).
- **Liveness.** With BLTPRI = 1 a blit denies the CPU every
  CPU-eligible slot for its whole span *[Amendment A3 (R0549), RATIFIED 2026-11-01: every slot in which a word moves; a D-only clear leaves one slot in two to the 68000, an A+B+C+D blit only word 0's D (D5-A3.1).]* — a 1024 × 64 four-channel blit
  is ≈ 262,000 CCK, some fifteen frames — during which an ARBITRATED CPU
  access spins in `am_bus_cpu_cycle`'s denial loop. That is the
  hardware's behaviour (node002F: "preventing micro from stealing any
  bus cycles while blitter DMA is running") and the bounded-denial
  guarantee was already retired at R0411; the blitter enlarges the
  unbounded span by three orders of magnitude, and the diagnostic
  step-budget residual is the only relief. One consequence worth
  naming: the custom register window itself is ARBITRATED, so a program
  polling DMACONR for BBUSY during a BLTPRI = 1 blit is starved until
  the blit ends — faithful, and exactly why node0123's polling loop
  works at all.
- **`steal_wait`'s meaning widens in practice, not in definition**: it
  now also counts blitter denials. Existing traces are unaffected
  (C-15); new traces of blitting programs will show it. Per-thief
  attribution stays deferred (D9).
- **I-7 retires; ADR-0025 D3's DMACONR composition changes** from
  `dmacon | 0` to `dmacon | BBUSY<<14 | BZERO<<13`. ADR-0025 is
  annotated in place.
- **ADR-0027's BFD note retires** (WAIT and SKIP); ADR-0027 annotated
  in place.
- **ADR-0023 D3's first derivation point moves to the tail of the
  tick**, still one call, still after the CIA streams; ADR-0023
  annotated in place; the block's comment and the three "BEFORE THE
  DERIVE BLOCK" comments (audio, disk, UART) stay true and are not
  edited.
- **ADR-0028 D4/C-15 discharged** (D6); ADR-0028 annotated in place;
  the no-`spr_claimed` header comment reworded.
- **ADR-0031 D9: two licensed writers** in one translation unit;
  ADR-0031 annotated; check (4)'s PASS text and the disk comment
  reworded — the check's logic is unchanged.
- Programs that poll DMACONR for BBUSY, wait on the Copper with BFD =
  0, or take the BLIT interrupt now see the blitter's real progress;
  Kickstart 1.3's own use of the blitter (graphics.library) becomes
  *[Amendment A1 (R0450), RATIFIED 2026-09-10: false as ratified: Kickstart 1.3's line program did not draw correctly until A1 (R0449's Gate 0 is the evidence).]*
  possible to run when the Historical Boot milestone reaches it.
- The Gate 0 record's C-BL1 is annotated (not rewritten) with the
  reversal and its two supporting statements.

## Future implications

- Every timing convention (C-BL1, 2, 3, 11, 14, 18, 19; since A2 also C-BL22, and C-BL2 with its second trigger, an original program) has the same
  trigger: a hardware or Visual-derived bus trace of a blit. When that
  oracle exists, one release re-derives all eight together, and CC-24's
  fourth refresh slot with them if the trace places it.
- The display milestone's placeholder owner decides C-BL10 (register
  read-back) for the whole window; the blitter registers follow it.
- A future per-thief `steal_wait` attribution (bitplane / Copper /
  blitter) is a record-size decision (ADR-0026's "no reserve left"),
  to be made when a consumer needs it, not before.
- ECS (BLTSIZV/BLTSIZH, BLTCON0L, DOFF, 5-bit pointers) is a Roadmap
  revision away; D2 leaves those offsets on the placeholder so the
  extension is additive.


---

## Amendment A1 (R0450) — the LINE datapath's start bit and D pointer, re-decided on the evidence of Kickstart 1.3's own line program

**Status:** **RATIFIED by Francesco 2026-09-10 ("ratifico"), with the evidence-class ruling of A1.5 granted and recorded in `docs/guides/GATE0_RESEARCH_PROTOCOL.md` (Family B). SHIPPED by R0450 (merged 2026-09-10).** The Gate 2 history (three blind Opus attempts) is in `releases/R0450_Blitter_Line_Fidelity/docs/adr_history.md`.

### A1.1 — Why

R0449's Gate 0 ran Kickstart 1.3 rev 34.5 on the host model
(`releases/R0449_Kickstart_Cold_Start/docs/gate0_hand_investigation.md`).
The ROM draws its "insert Workbench" hand with three AREA blits,
**fourteen line pairs — 28 LINE blits, one per bitplane, 14 of them
visible** — and blitter-assisted floods. The fourteen visible
(plane-1, LF `$EA`) lines specify Σ(dx + 1) = **351** pixels (derived from `baseline_blit_programs_and_pixel_diffs.log`, programs #5,
9, 13, 15, 17, … 35, with dx = (BLTBMOD − BLTAMOD)/2 and dy = BLTBMOD/2 at
the ROM's scale); the model drew a fraction of them, the outline stayed
open, the floods leaked over the whole 320 × 200 bitmap, the drawing never
finished, and strap never installed the palette nor re-enabled bitplane
DMA — the all-white screen. Two causes, each predicted and demonstrated,
and a scratch correction that makes the ROM finish the hand and enable
the display at frame ≈ 394 (R0449's `tests/host/ks13_gated_lineFix_fr700_hand.png`):

1. **The start bit.** The ROM's line routine writes, per line pair,
   BLTBMOD, BLTAMOD, BLTAFWM/ALWM, **BLTADAT = `$8000` (at `$56FA`)**,
   BLTCMOD, then — inside the per-plane loop (`$5740` onward) — BLTCON0 :
   BLTCON1 as one long (START in BLTCON0 15-12, at `$5766`), BLTAPTL,
   BLTCPT and BLTDPT from ONE register (`$576E/$5772`), BLTBDAT,
   BLTSIZE (`$577A`) (offsets and instruction decodes recorded in the
   investigation; decoded by hand against the PRM and re-verified by the
   Gate 2 reviewer). Under D4 step 1 as ratified, the A value is the
   load-time rotation of D3 step 0 — the count in force AT THE ADAT
   WRITE — so each visible line started at the PREVIOUS blit's START
   (blit #9: x = 176 for ASH 0 instead of 183; #15: 195 for 3; #25: 134
   for 6 — predicted and observed exactly). **And BLTADAT is written ONCE
   per pair, before the plane loop**: each second-plane blit
   started with no fresh load, from the first plane's FINAL bit position
   (the bit moves in `blt_a_hold` as the line is drawn, D4 step 6).
2. **The D pointer's vertical step.** The ROM never writes BLTDMOD (0 in
   all 28 programs; BLTCMOD = 40). D4 step 6 adds ±BLTDMOD to `blt_pt[3]`
   on a vertical step, so every pixel of a line with vertical steps was
   written into the START row's word while C was read from the right
   rows (blit #9: 23 vertical pixels collapsed into one word; #5: no
   pixel changed).

### A1.2 — The decisions (D4 amended in place)

- **D4 step 1 (LINE only) — C-BL20:** at BLTSIZE with LINE = 1,
  `blt_start` sets `blt_a_hold := blt_rot16(blt_adat, START)` — START =
  BLTCON0 15-12 as in force at BLTSIZE, through `blt_rot16`, the rotation's
  one spelling (`am_chipset.c` ~:5970-5992; it rotates right because
  LINE = 1 at that moment). The load-time rotation at the BLTADAT
  write still happens (C-BL13) and is superseded at the start of a LINE
  blit, exactly as ratified D3 step 0 already has A's load-time value
  superseded at use in AREA mode (re-derived per word, Figure 6-4) — **the
  amendment extends that ratified A-channel rule to LINE mode**.
  **Which programs CAN change:** every LINE blit that is not immediately
  preceded, after its final BLTCON0 write, by its own BLTADAT load — the
  ROM's order (ADAT before BLTCON0) and the ROM's continuation (no ADAT
  before the second plane) both; they DO change iff the value differs —
  four of Kickstart's visible lines are in the class yet get the same bit
  under both rules, because their stale ASH equals their START (#5, #17,
  #21, #33 — recomputed from the log) — and, for the stale value to be a
  rightward rotation at all, the load happens with LINE or DESC = 0 in
  BLTCON1 (the load's direction follows DESC as of the write). Programs in
  the manual's order
  (BLTCON0 and BLTCON1 — with LINE or DESC = 0, so the load rotates
  rightward — then BLTADAT, then BLTSIZE; simpleline.asm, rotatebits.asm)
  get the same value under both rules, and rotatebits' lines also never
  move the bit (dy = 0 on its minor axis) — D11's two oracles are
  unchanged, **verified by execution** at Gate 2 (the reviewer built
  `test_blitter` against the original and a patched copy: identical
  output, all checks passing).
- **D4 step 6 (LINE only) — C-BL21:** a vertical step adds ±BLTCMOD to
  BOTH `blt_pt[2]` and `blt_pt[3]`; **BLTDMOD is not consulted in LINE
  mode**; the horizontal word steps already move both pointers by 2.
  *[Amendment A4 (R0556): C-BL21 re-decided; see A4.2.]*
- **C-BL13 narrowed by channel and consequence, not by mode**:
  C-BL13 keeps governing every immediate-data LOAD in both modes — WHEN
  (at the load, by the count then in force), the rotation form, the
  direction as of the write (DESC), the old-word registers untouched. In
  LINE mode the A value a pixel uses is re-derived at BLTSIZE (C-BL20),
  as in AREA mode it is re-derived per word; **B's load-time rotation
  stays in force in LINE mode and remains C-BL5's source** (D4 step 2 —
  "the load-rotated B value" — is unchanged); a BLTADAT or BLTBDAT load
  DURING a running blit overwrites the moving bit / the texture through
  the mode-blind write path — decided **jointly**: C-BL13 decides the
  value that lands (the rotation at the load, by the count then in
  force), C-BL6 decides when it takes effect. **C-BL13's row, as it will
  read (drafted here):** *immediate data: sourced — shifted at the
  load by the count then in force (node012D, node011F); disabled A
  re-derived per word with masks and old-word chain in AREA mode
  (node011F, Figure 6-4); disabled B presents the load-time value
  (node011F's worked result "1<<4"); in LINE mode the A value is
  re-derived at BLTSIZE from START (C-BL20, on the evidence class of A1.5).
  Conventional: the load's form is a ROTATION, its direction follows DESC
  as of the write, loads leave the old-word registers alone, the two
  channel rules are not cross-applied. **Trigger:** a hardware result for
  an immediate-B blit (AREA or LINE) with a non-zero BSH (rotation vs zero
  fill), or whose BSH changes between the load and BLTSIZE (B is live in
  both modes); an immediate A whose count changes between the load and
  BLTSIZE — MOOT in AREA (A is re-derived per word) and decided by C-BL20
  in LINE; a load between words of a running blit (jointly with C-BL6).*
  The investigation's "C-BL13's trigger has fired" is answered: for
  LINE-mode A by C-BL20, on A1.5's standing; for B the trigger stays live.
- **C-BL4 rewritten**: the setup scales, cited: node0020 loads the
  accumulator as "(2Y-X)"; **node001F** loads BLTAMOD/BLTBMOD as
  "(4Y-4X) and (4Y)" — Appendix A thus pairs a 1× accumulator with 2×
  modulos, not a consistent Bresenham at any scale; node0128/node0129
  give a consistent 2× setup (4dy − 2dx, 4(dy − dx), 4dy); the ROM uses a
  consistent 1× triple (2dy − dx, 2(dy − dx), 2dy — derived from its
  BLTBMOD/BLTAMOD/BLTSIZE writes; the BLTAPTL write itself lies outside
  the decoded window, so its value is INFERRED from the logged pointer).
  The model follows the SIGN of the accumulator and adds the programmed
  modulos, so **any consistent triple draws the same line**. The tie
  rule (acc = 0 → minor step) is unchanged and **is now consequential
  for the boot screen:** line #27 (a zero-term line — C-BL4's own trigger
  case, APTL = 0) and line #33 (one zero term mid-line) each place one
  pixel by it, (122, 95) and (110, 109); the other twelve visible lines
  are tie-free. Recorded in C-BL4's register row.
- **D1's C7 note**: at the ROM's 1× scale the accumulator is ODD
  whenever dx is odd (7 of the 14 visible lines: #13, 17, 21, 25, 29, 31,
  35), and D1's pointer mask (`$07FFFE`) drops bit 0 — Kickstart is the
  program D1's note foresaw ("a program loading an odd BLTAPTL loses its
  bit 0"). **Decision-neutral:** an odd accumulator plus even increments
  is never zero, so `e ≥ 0 ⇔ e − 1 ≥ 0` for every step; the note says so.
- **Register rows:** C-BL20 — the LINE start bit is rot16(BLTADAT,
  START) as of BLTSIZE; trigger: a hardware trace or pixel dump of a
  LINE blit whose ASH changes between the ADAT load and BLTSIZE, **or of
  a continuation blit (no ADAT load since a previous LINE blit that moved
  the bit — the ROM's second-plane pattern, decided jointly with D1's
  "ASH and BSH do not mutate")**, with a result other than START's bit;
  owner: R0450 / the milestone release flow. **Interplay with C-BL17:**
  `blt_adat` is also the register an A-channel DMA fetch overwrites, so a
  LINE blit issued after a USEA AREA blit, with no fresh BLTADAT load,
  starts from the last fetched word rotated by START — a case C-BL20
  and C-BL17 decide together and no program in the evidence exercises. C-BL21 — the D pointer
  steps by BLTCMOD in LINE mode; trigger: a hardware pixel dump of a LINE
  blit with BLTDMOD ≠ BLTCMOD, or with BLTCPT ≠ BLTDPT at setup (which
  also decides against the alternatives below); a pointer write during a
  running LINE blit is C-BL6's; owner: R0450 / the milestone
  release flow. Kickstart writes BLTCPT and BLTDPT from one register, so
  it cannot tell the renderings apart — which is why the trigger names a
  program that can. *[Amendment A4 (R0556): C-BL21 re-decided; see A4.2. The trigger is restated in A4.3.]*

### A1.3 — Alternatives considered (§7.5)

Each names the program that would tell it apart from the chosen rule.

- **Start bit — re-derived per pixel from BLTADAT with a moving count.**
  Rejected: it needs START to mutate or a new position scalar (new state),
  contradicting D1's "ASH and BSH do not mutate"; distinguishable only by
  a BLTCON0 or BLTADAT write in the middle of a running LINE blit —
  C-BL6's territory — and indistinguishable for every program the model
  has seen.
- **Start bit — re-rotated at the BLTCON0 write.** Rejected: it couples
  BLTCON0's write path to BLTADAT and to BLTCON1's state at that moment,
  and reintroduces exactly the write-order dependence the amendment
  removes; a program writing BLTCON0, then BLTADAT, then BLTCON0 again
  with another START would tell them apart.
- **Start bit — keep D4 as ratified** (the stale rotation). Rejected: the
  ROM that ships in the machine draws with its order; the evidence (E)
  says the hardware does not behave that way.
- **D pointer — D := C's address at every pixel.** Not chosen:
  indistinguishable while BLTCPT = BLTDPT at setup (node0129 requires
  it; the ROM does it); the smallest change is the modulo; BLTCPT ≠ BLTDPT
  at setup tells them apart.
- **D pointer — pixel 0 at BLTDPT, later pixels at C's address.**
  Consistent with every C = D program, the ROM's included. Named so the
  list is complete and C-BL21's trigger is known to be live; the Gate 2
  reviewer notes that non-admitted literature (emulator and demoscene
  sources, not authorized under §4.3.1 or milestone rule 2) describes a
  behaviour of this shape — **named, not used as evidence**; the
  BLTCPT ≠ BLTDPT probe distinguishes it too. *[Amendment A4 (R0556): this alternative is the one adopted — C-BL21 re-decided; see A4.2.]*
- **A new ADR instead of an amendment.** Rejected: the change re-decides
  D4's own two steps and D10's rows; ADR-0036 owns them (the ADR-0053 /
  ADR-0054 precedent of in-place amendment).

### A1.4 — The immediate-data reconciliation, restated (§6.4, Family B)

What the corpus carries, node by node:
- **node011F** (Shifts and Masks) carries the WARNING — *"Be sure to load
  the blitter immediate data registers only after setting the shift
  count in BLTCON0/BLTCON1, as loading the data registers first will lead
  to unpredictable results"* — a worked RESULT for the B channel — *"if
  the last person left BSHIFT to be '4', and I load BDATA with '1' and
  then change BSHIFT to '2', the resulting BDATA that is used is '1<<4',
  not '1<<2'"* — and the mechanism sentence — *"The act of loading one of
  the data registers 'draws' the data through the machine and shifts
  it."*
- **node012D** (Blitter Key Points) carries the general key point
  *"Shifts are done on immediate data as soon as it is loaded"* **and no
  worked example**; it links three listings — node02DE clearmem.asm
  (which loads no immediate data), node02DF simpleline.asm and node02E0
  rotatebits.asm, which load immediate A — and rotatebits immediate B —
  only AFTER setting the count, so they do not discriminate. 
- **node0128** names START "the A shift value" — so node011F's advice
  covers LINE-mode A, and the corpus's only word on a program that loads
  LINE-mode A before START is "unpredictable results". node0128 also
  says *"Many of the blitter registers serve other purposes in
  line-drawing mode"*, and **node012C** says of Figure 6-13, the block
  diagram in which the immediate-data shifting lives, *"It does not cover
  the line-drawing hardware."* The corpus itself declines to carry the
  AREA datapath's statements into LINE mode — for the start bit and for
  the D modulo alike (the D pointer's node-by-node weighing — node011B,
  node001F, node0129, node0020 — is in the Gate 0 record, F-BLK2).
- **node001E** (BLTxDAT, LINE DRAW): *"BLTADAT is used as an index
  register and must be preloaded with 8000"*; node001D (BLTSIZE): writing
  it *"should be done last, after all pointers and control registers have
  been initialized"* — both about what a program must do, neither about
  when the shift is taken.

The reconciliation: **no sentence is contradicted.** The load-time shift
still happens at the load (node012D, node011F's mechanism); in LINE mode
its result is superseded at BLTSIZE by START's rotation, as ratified D3
step 0 already has A's load-time value superseded at use in AREA mode.
node011F's B result stands untouched (C-BL5, C-BL13 for B). What changes
is D4's *rendering of an undefined case* — the ratified text called the
ROM's order "the warning's 'unpredictable results', rendered
deterministically" and chose the stale rotation; the amendment chooses
START's bit, on evidence the ratified text did not have.

### A1.5 — E: the evidence class, and the ruling this amendment needs from Francesco

The hardware behaviour is INFERRED from two things: (1) the ROM's
register program — a determinate input, read from the image at the
offsets named and decoded by hand, re-verified independently at Gate 2;
(2) **the outcome of that program on the A500 it shipped in — the
"insert Workbench" hand screen, drawn with a closed outline and contained
fills.** (2) is in none of the §4.3.1 primary sources; the RKRMs, which
might describe `Draw()`, are not available locally, so their silence is
unverified. It is therefore an *additional information source* in
§4.3.1's sense ("may be considered only when their reliability is
evaluated"), not "the same standing every C-BL row has".

**The class, named:** *the universally observed behaviour of original
Commodore system software on the original machine it shipped with.*
**Reliability evaluation (§4.3.1):**
- The input is exact and verifiable (the image's sha256 is recorded; the
  program is decoded at stated offsets).
- The observation is used ONLY for what is observed on original hardware:
  **a closed outline and contained fills** (every A500 with Kickstart
  1.3 and no bootable disk shows the hand). Only original-hardware
  observation counts; emulator captures are non-admitted and would be
  circular. What it rejects: renderings that OPEN the outline — both
  ratified ones do (under the stale start bit the visible lines start
  translated by the previous blit's START; under D-by-DMOD vertical
  lines collapse into one word), and the single-correction runs (START
  only, D only), each ending on the white screen, are committed at
  Gate 3/4 as model + ROM evidence so this is shown, not argued.
- It establishes **no pixel position at all** — not only the two tie
  pixels (#27, #33, C-BL4) but every pixel; nothing here claims a
  pixel-exact reference image of the hand.
- Its failure mode is a wrong decode of the program (mitigated: two
  independent decodes) or a model defect elsewhere producing the same
  symptom (mitigated: each correction is predicted pixel-exactly from the
  register values before it is applied).

**The ruling — GRANTED by Francesco 2026-09-10 ("ratifico"):** the admission of this class as a secondary
evidence source for conventions with hardware triggers — never as a
primary source, never overriding a primary-source statement, always with
its reliability evaluated per use (the Emu68 precedent's shape). If
granted, it is recorded ONCE as a standing rule in
`HISTORICAL_BOOT_MILESTONE_STATE.md` and serves every later Historical
Boot release that meets the same question. **Its durable home:**
the milestone state file becomes closed history when Historical Boot
closes, and Historical Validation will meet the same question, so the
ruling's text would live in `docs/guides/GATE0_RESEARCH_PROTOCOL.md`
(Family B — the protocol "outlives every milestone") with the state
file pointing at it; where it lives is Francesco's choice too.

**What refusal means, stated exactly.** The ratified renderings of
these two programs are themselves unsourced conventions over the same
undefined case — D4 step 1's own words call the ROM's order "the
warning's 'unpredictable results', rendered deterministically", and no
node states that D steps by BLTDMOD in LINE mode. Refusing the class
therefore does NOT return the model to sourced ground — but the two sides
are not symmetric either, and the asymmetry is this: **the ratified
renderings apply AREA-mode or general corpus statements literally** (the
load-time shift of node012D and node011F's mechanism; the per-channel
modulo of node011B and node001F), over a case the corpus leaves undefined
and while the corpus itself declines to carry the AREA picture into LINE
mode (node012C, node0128 — A1.4, F-BLK2); **the amended renderings'
reason, absent the class, is only that the ROM completes its display on
the model** — which is Manifest §4.3's rejected question ("How do we make
this application work?"). With the class admitted, the amendment answers
§4.3's correct question ("What behavior of the original machine allowed
this application to work?"): the original machine draws a closed outline
from this program. So refusal leaves the ratified conventions in force and
R0450 stops; granting lets the amended ones stand on an admitted source.
The consequence of refusal: renderings under which the
reference Kickstart cannot complete its boot display stay in force
(measured: the white screen), and the milestone's first objective waits
for hardware evidence (a pixel dump of a LINE blit on an original
machine). The choice is Francesco's; this paragraph is the explanation
he receives, not a recommendation of which way to rule.

### A1.6 — Gate 3 bounds and Gate 4 obligations

**Gate 3 code:** `blt_start` (LINE: `blt_a_hold := blt_rot16(blt_adat,
START)`) and `blt_line_pixel` (LINE vertical step: D by `blt_mod[2]`) in
`src/machine/am_chipset.c`; no struct change, `sizeof` unchanged.
**Gate 3 comments and annotations made stale — the sweep's list:**
**the complete list is the sweep record
`releases/R0450_Blitter_Line_Fidelity/docs/gate3_stale_comment_sweep.md`
(its command and a disposition for every hit)**; in summary:
`include/aminds/am_chipset.h` ~:2310-2319 (`blt_a_hold`'s writer list);
`am_chipset.c` ~:2264-2272 (the BLTxPT write-path comment — the ROM's odd
1× accumulator and the decision-neutral statement), ~:5964-5977
(`blt_rot16`'s header — it gains a second caller at BLTSIZE);
`tests/machine/test_blitter.c` ~:489-492 (the rationale "exactly what D4
needs");
the header comments of `blt_start` (`am_chipset.c` ~:6106-6129) and
`blt_line_pixel` (~:6312-6338, "TWICE THE SCALE"); the BLTADAT write-path
comment (~:2329-2360); `tests/machine/test_blitter.c` ~:2007's message
("vertical major step through BLTCMOD/BLTDMOD"); the state-file rows for
C-BL4, C-BL5 and C-BL13; and ADR-0036's own passages, each annotated in
place with a dated pointer here — **written in the ratification commit,
not at Gate 3**: D1 `blt_a_hold` row (a third writer —
BLTSIZE in LINE mode), D1 `blt_pt[0]` row's C7 note, D2 row $058
(BLTSIZE's effects), D2 row $070–$074 (the LINE supersession), D3 step 0
("observable only in LINE mode" — after the amendment A's load-time
value is observable in neither mode except through C-BL6's running-blit
load), D4 preamble ("twice the scale"), D4 step 1, D4 step 6, D10's C-BL4,
C-BL5 and C-BL13 rows, the Alternatives' "one uniform rule for immediate
data" (its (c) relies on node011F's example as a result — it is a
result for B only), and the Consequences' Kickstart sentence (it was
false as ratified; R0449 is the evidence). `CMakeLists.txt`: the new
test's target, its `add_test` and its `verify` dependency.

**Gate 3/4 test — `tests/machine/test_blitter_line_kickstart.c`, in
`verify`** (it drives registers directly and embeds no ROM code —
milestone rule 1):
- **The programs:** the 28 LINE programs of the hand, by number — pairs
  #5/6, #9/10, #13/14, #15/16, … #35/36 — taken from a **per-program
  write stream** committed as evidence at Gate 3 (values as written, in
  the ROM's order, including BLTSIZE and the ABSENT BLTADAT write before
  each second-plane blit; the current log is a snapshot at BLTSIZE and
  lacks both). Gate 3 regenerates it with the investigation's instrument
  extended to log writes, and commits it **holding only offsets (`pc`),
  registers and the values written — no instruction-word (`op`) field**
  (milestone rule 1).
- **The oracle, computed in the test independently of the model:** per
  program, (x1, y1) from BLTCPT and START; the octant from SUD/SUL/AUL;
  dx = h − 1, cross-checked against (BLTBMOD − BLTAMOD)/2, and dy =
  BLTBMOD/2; pixel k at major offset k and minor offset
  **j_k = ⌊(2·k·dy + dx) / (2·dx)⌋**, ties resolved toward the minor step
  — **C-BL4's convention, and #27 and #33 are marked as asserting it,
  not a hardware fact.**
- **Discriminating plane-2 programs:** the fourteen LF `$2A` programs
  (C·¬A, texture `$FFFF`) clear bits; as recorded they wrote zeros into a
  zeroed plane and could not fail. The test pre-sets plane 2
  **entirely** (then an extra clear on any pixel is visible too — 306
  mismatches against 276 under the ratified rule) and runs each pair in the ROM's order with no BLTADAT
  write before the second blit — the continuation case.
- **Probes:** C-BL20 (ASH changed between the ADAT load and BLTSIZE); the
  continuation probe (two LINE blits, one ADAT load); C-BL21 with
  BLTDMOD ≠ BLTCMOD **and** with BLTCPT ≠ BLTDPT (so the chosen rendering
  is asserted, not only the rejected one excluded); the D11 listing
  oracles unchanged.
- **White-box assertion backing the structural clause:** read
  `blt_a_hold` after the BLTSIZE write and BEFORE the first step (an AREA
  blit's first word overwrites it, D3 step 2): an AREA BLTSIZE
  leaves it as the load left it; a LINE BLTSIZE sets
  `rot16(blt_adat, START)`.
- **Structural clauses** in `check_blitter_structure.sh`'s style
  (comment-stripped source, a `sed` range on the function, `grep -c`):
  `blt_mod[3]` read in `blt_line_pixel` 0 times; `blt_a_hold` assigned
  in `blt_start` exactly once.
- Every existing suite, golden and frozen guest bit-identical (the frozen
  guests draw no lines — verified by the run, not assumed).
- **Gate 3/4 evidence of the rejection:** the readiness instrument
  with DSKCHANGE* low on three scratch libraries — START correction only,
  D correction only, neither — each committed with its log and final
  frame, each expected to end on the white screen (the attempt-2
  reviewer measured all three so, frame 520); a different outcome goes
  back to Gate 2.
- **Gate 4 end to end:** the readiness instrument (unmodified, with
  R0449's ADR-0055 lines or the gated emulation) on the amended library:
  the display enabled by the ROM (`dmacon` with BPLEN, strap's palette
  written) and the drawing complete and contained; the frame committed.
  **"Complete hand" means exactly that** — no hardware reference image
  of the hand exists in the corpus, and two of its pixels rest on C-BL4.

## Amendment A2 (R0495) — the nasty-off release rule re-decided at the source's own unit: three colour clocks, and a released cycle the 68000 can use

**Status: RATIFIED by Francesco 2026-09-23** ("Ok ratifico ADR-0036, confermo che su Amiga 500 i buchi non ci sono e si sente tutto alla perfezione") — with the secondary evidence class of A2.4 admitted by his own confirmation: on his Amiga 500 the demo plays with no gaps. The ratification arrived while the blind Gate 2 was running; its verdict is recorded in the release's `docs/gate2_blind_review.md` and any finding is applied as a Gate 3 annotation of the fix release (rule 14). Drafted
by R0495 (`releases/R0495_Demo_Audio_Gaps/`, an investigation release under
§28.3) from the host reproduction of the audio gaps Francesco heard on the
board on 2026-09-23 (R-AUD1). Blind Gate 2 history: the release's
`docs/gate2_blind_review.md`, to be moved to `docs/adr_history.md` at the fix
release's Gate 5. Shipped by **R0496**, opened on the ratification.
**Errata applied 2026-09-23** from the blind Gate 2's verdict (FAIL on the
supporting text, the core finding endorsed; attempt 1 in R0495's
`docs/gate2_blind_review.md`): the corrections below are marked *[E-n]*;
the decision Francesco ratified is unchanged, its grounds are restated
honestly.

### A2.1 — Why

D7 renders node012B's nasty-off rule — "If the 68000 is unsatisfied for
three consecutive memory cycles, the blitter will release the bus for one
cycle" — as **three consecutive CPU-eligible (even) slots**, so the 68000
obtains one access per four even slots, **8 CCK per bus cycle** against a
busy blit. The same node defines the unit two paragraphs earlier: *"there
are 227.5 "color clocks", or memory access cycles. A memory cycle is
approximately 280 ns in duration."* Three consecutive memory cycles are
three colour clocks. D7 did not weigh that sentence: it inherited H-3's
parity rule and re-scaled the count to it, doubling the denial the source
states. Its own C-BL2 row named a hardware throughput trace as the only
reopening trigger; the trigger that actually fired is different and is
recorded in full in `releases/R0495_Demo_Audio_Gaps/docs/gate0_research.md`:

1. **The source's definition** (above; a second statement of the unit is
   node002A's "(memory cycles are 280 ns.)" — corpus sweep, R0495 record
   §4a), plus the rule's stated purpose — the blitter "will release the bus
   for one cycle", a cycle *for the 68000*, which a released cycle the
   68000 may not use would defeat. *[E-2: the draft also cited the node's
   "the 68000 must wait until its next available memory slot" as saying
   "not its next even slot"; read in its paragraph — "instructions [that]
   do not match perfectly with the allocation of even cycles" — the
   possessive presupposes the even allocation. Withdrawn as a ground.]*
2. **An original program that depends on the literal rate.** The demo's
   replayer starts a CIA-B one-shot (latch 330 ≈ 1,655 CCK), retriggers up
   to four Paula channels (DMACON CLR, LC/LEN/PER) and stores a mask the
   timer's handler then SETs. Its loop runs inside a 62 × 255-word A→D blit
   with BLTPRI = 0. Under D7 the loop takes **2,255 CCK** for two channels
   (the trace window, CCK 269654130 → 269656385; 112 instructions, 273 CPU
   bus cycles, 8 CCK per bus cycle for the bus-bound majority and 8.4 on
   average — the model's own count, prefetch included; the counts are
   through the instruction that FOLLOWS the closing write, which is where
   the stream ends: inside the window itself they are 111 instructions,
   269 bus cycles and 2,256 CCK *[E-C1, E-M1]*) —
   the handler fires mid-loop, the loop's later CLR silences the channels
   the handler enabled, and the music stops for 80–320 ms every few row
   ticks: **77 holds ≥ 20 ms in frames 3500–5000, 42 in 7400–9300**, the two
   windows Francesco named. At the literal unit the loop fits the timer.
3. **The cross-check** (WinUAE 5.0.0, commit `975a167c`, hypothesis-grade):
   counts the CPU's wait in colour clocks at any parity
   (`custom.cpp dma_cycle`: "CPU gets one cycle if it has been waiting at
   least 4 cycles (all DMA cycles count …)"), threshold
   `BLIT_NASTY_CPU_STEAL_CYCLE_COUNT 3` (`include/custom.h:49` *[E-1: the
   draft wrote `include/blitter.h:49`, which is a declaration]*), and lets
   the CPU take the released cycle whatever its parity. It is cited for
   A2.1 (the unit), where it agrees with the source; it is NOT a ground
   for A2.3, where the source is not silent (Family B) *[E-B4]*.

### A2.2 — The decisions (D7 annotated at each superseded sentence and C-BL2 rewritten in D10; ADR-0015 D4 amended by D7-A2.3; F-6 deviated from by convention C-BL22). *Labels: "D7-A2.n" are the decision bullets below; "A2.n" are this amendment's sections.*

- **D7-A2.1 — The unit.** The monitor counts **colour clocks** during which
  a pending ARBITRATED CPU access is unsatisfied — even or odd. The bus
  reports the CPU's wait to the chipset in **both** branches of its denial
  loop (`steal_wait++` and `waits++`); "an odd-slot wait is the grid, not a
  refusal" stays true of the *instrument* (`waits` and `steal_wait` keep
  their meanings and their fields) and stops being a reason to hide the
  wait from the monitor, because the source's count is over memory cycles,
  not over the 68000's eligible ones. The count still saturates at 3 (R-3)
  and still resets when the CPU is satisfied or has no pending access.
- **D7-A2.2 — The released cycle.** With BLTPRI = 0 and the count ≥ 3, the
  blitter releases **the next open slot** (D6's own test: not REFRESH, not
  taken by disk/audio/sprite, not claimed by bitplanes or the Copper) — at
  **either parity** — and records the release in a new one-colour-clock
  scalar the bus reads (`blt_released`, cleared at the head of every
  `blt_tick` like `blt_claimed`). It executes no step in that clock and
  clears the count. Three clauses the decision carries *[E-B5: the draft
  left them to Gate 3, which rendered them in R0496's spec]*: **(i)** the
  COUNT runs above the BLTEN/DMAEN gate (R-4, unchanged) but the RELEASE
  decision runs below it — a paused blitter holds nothing and releases
  nothing, so the 68000 never receives an odd slot from a blit that is not
  claiming; **(ii)** D6's open test runs BEFORE the release decision, and a
  count of 3 at a slot that is not open HOLDS (saturated) until the next
  open slot — the 68000 could not have used a closed slot either;
  **(iii)** with a NULL storage view (R-5, the bench posture) the monitor
  and the release still run — the release is a fact about the bus, not a
  step — while the step does not; nothing moves, the 68000 is admitted to
  a released slot exactly as with storage.
- **D7-A2.3 — The 68000 takes it.** The bus's eligibility predicate admits
  an ODD slot **only when `blt_released` is set for it**; every other odd
  slot stays the grid's — the 68000's request phase, H-3's subject, is not
  touched. **This clause deviates from a primary statement and amends a
  ratified decision, and says so** *[E-B4]*: node012B — the node A2 quotes
  — also says *"The 68000 uses only the even-numbered memory access
  cycles"* and draws, in Figure 6-10, the "normal 68000 cycle" as an odd
  internal-operation half and an even memory-access half (F-6, transcribed
  at `am_chipset.h` near `AM_SLOT_CPU_ELIGIBLE`); and **ADR-0015 Decision 4**
  states "a slot is CPU-eligible iff `hpos` is even", which this clause
  amends (an amendment note is placed there). The deviation is recorded
  as **convention C-BL22** (owner: Custom Chipset; trigger: a hardware
  trace of the 68000's throughput against a nasty-off blit that resolves
  the released cycle's parity; or an original program whose timing
  discriminates V1 from this rule beyond the model's event-accuracy
  class). Its grounds, weighed: (a) the rule's purpose — "release the bus
  for one cycle" is a cycle for the 68000, and under the literal count the
  cycle after three unsatisfied ones is the parity opposite the request's
  half the time; (b) F-6 is a description of the *normal* cycle, and the
  manual's own parity labels are figure conventions, not a physical
  phase — node002A and node0048 put the Copper on ODD and the fixed
  channels on EVEN, node012B/Figure 6-9 the reverse (ADR-0015 D4's own
  F-13 records the inconsistency; that dissent was adjudicated at R0411
  in favour of Figure 6-9's structure, `CUSTOM_CHIPSET_MILESTONE_STATE.md`
  "the outlier LOST", so (b) does not discount Figure 6-10 — it only
  shows the labels are not a physical phase; the deviation rests on (a)
  and (c)); (c) Francesco's A500 (A2.4: the demo
  plays with no gaps — gross outcome) against a rule whose margin is
  outside the model's accuracy class: V1's heaviest traced tick misses
  its timer by 0–40 CCK, inside ADR-0013's class, where the A500 cannot
  adjudicate it; this rule clears the same tick by ≈ 200 CCK, 12 % (A2.3,
  R0495 record §5). The reading under which D7 as ratified is
  defensible — "68000 cycle requests" are requests the 68000 makes only at
  its even cycles, so three unsatisfied ones are three even cycles — is
  weighed and not adopted: it reads the unit the node defines two
  paragraphs earlier out of the sentence. Result under continuous
  contention: **one access per 5 colour clocks at either request phase**
  *[E-C2: the draft said "4 … per 5 on average as its phase moves"; the
  access itself is ADR-0015 D4's two colour clocks, so three unsatisfied
  plus two is five, and the count does not depend on parity — the V2 trace
  measured 1,454 CCK over 275 bus cycles up to the store's first clock, 5.3]*.
- **C-BL2 (rewritten):** nasty-off = three consecutive colour clocks with a
  pending CPU access unsatisfied, then one released open slot at either
  parity, which the 68000 takes. Trigger: a hardware trace of CPU
  throughput against a nasty-off blit (unchanged), or an original program
  whose timing fails under this rule and passes under a neighbour.
  **Register text, for the live rows this falsifies** *[E-C4]* — the C-BL2
  rows of `CUSTOM_CHIPSET_MILESTONE_STATE.md` and
  `HISTORICAL_BOOT_MILESTONE_STATE.md` and D10's own row get appended:
  *"[ADR-0036 A2, R0496, 2026-09-23: rewritten — three consecutive COLOUR
  CLOCKS unsatisfied, then one released OPEN slot at either parity, which
  the 68000 takes; the even-slot rendering was twice node012B's unit.]"*;
  the **H-3** row of `CORRECTNESS_CAMPAIGN_STATE.md` gets appended:
  *"[ADR-0036 A2 / C-BL22, R0496: one exception — an odd slot the blitter
  RELEASED (`blt_released`) is granted to the 68000; every other odd slot
  is still the grid's.]"*
- **What does not change:** BLTPRI = 1 keeps every cycle (node002F;
  node0170: BLTPRI = 1 is "full (instead of partial) priority over the
  680x0"); D6's open-slot test and engine order; the bus → chipset arrow
  (D7's argued inversion) — a second caller of the same setter in the same
  loop; `AM_SLOT_CPU_ELIGIBLE` and the H-3 instrument's fields.

### A2.3 — Alternatives considered (§7.5)

- **Keep D7 (three CPU-eligible slots, 8 CCK).** Rejected: contradicts the
  node's own unit; the demo's replayer cannot meet its timer.
- **V1 — three colour clocks, but release only at the next CPU-eligible
  (even) slot.** The smaller change: no eligibility-predicate change, no
  bus-visible scalar, ADR-0015 D4 untouched, and its released cycle is by
  construction usable. It gives one access per 6 CCK and clears the first
  window; in the second, a tick that retriggers all four channels drops one
  160 ms hold (frame 7581). **The margin is small** *[E-B3: the draft wrote
  "1,967 CCK against a 1,655 CCK timer"; the 1,967 includes the 243 CCK
  handler that ran BECAUSE the timer had fired — the loop's last body
  instruction begins at CRA + 1,661 and the mask store would land at
  ≈ +1,690 without it, against a timer seen at 1,655–1,690: a deficit of
  0–40 CCK, inside ADR-0013's event-accuracy class for a contended bus]*.
  V1 is therefore NOT rejected on that number. It is not adopted because
  (a) the source releases the bus "for one cycle" — the next one — and V1
  makes that cycle the next even one on the model's authority, not the
  source's; and (b) **robustness against the model's own accuracy class,
  not a discrimination the secondary class performs by itself**: under V1
  the replayer's heaviest traced tick lands INSIDE ADR-0013's
  event-accuracy class against its timer (a deficit of 0–40 CCK), where
  neither the model nor Francesco's A500 can adjudicate whether the
  hardware would miss, while this rule clears the same tick by ≈ 200 CCK,
  12 % — outside that class (R0495 record §5). Reopened by C-BL22's
  trigger.
- **WinUAE's full float — the 68000 takes any free slot at any time.**
  Goes beyond this defect: it changes the uncontended machine's phase,
  H-3's measured subject, on a cross-check's authority alone. Left as the
  neighbour C-BL22's trigger names; not adopted.
- **Keep D7's parity reading of the count but admit the unit** — i.e. the
  reading under which D7 was defensible (D7-A2.3 above): not adopted, for
  the reason given there.

### A2.4 — Evidence classes, and what Francesco is asked

Primary: node012B (unit, wait target, rule) — Family B: the explicit
definition outranks a rendering that re-scaled it. Secondary: the demo's
dependence on the literal rate is *original software's behaviour*, admitted
2026-09-10 as gross-outcome evidence — **but no real-hardware capture of this
demo is in the record.** The amendment stands on the source and the
cross-check; Francesco's recollection of the demo's music on his A500, or a
real-hardware capture he trusts, would add the secondary class to it.
**Admitted at ratification (2026-09-23): Francesco confirms that on his
Amiga 500 the demo has no gaps and plays perfectly** — gross outcome, the
class's own bound; it corroborates the literal rate and decides nothing
about the parity of the released cycle on its own.
Ratification asked of Francesco: **A2 as written (D7-A2.1–A2.3, C-BL2)** —
**granted.** *[E-B4: what that ratification covers, stated in full because
the draft's ask did not: the unit (A2.1); the release at either parity
(A2.2); the 68000's admission to a released odd slot, which deviates from
F-6 as a named convention (C-BL22) and amends ADR-0015 D4 (A2.3). The
ground he supplied — his A500 plays the demo clean — is what discriminates
V1 from A2.3 at gross outcome.]*

### A2.5 — Gate 3 bounds and Gate 4 obligations for the fix release

- Files: `src/machine/am_bus.c` (one added call in the `waits++` branch; the
  eligibility predicate's parity test gains `|| blt_released`), `include/aminds/am_bus.h` (the ARBITRATED class's comment, E-M1),
  `src/machine/am_chipset.c` (`blt_tick`'s monitor), `include/aminds/am_chipset.h`
  (`blt_released`; the D7 comment), and nothing else in `src/`.
- `tests/machine/test_blitter.c:1454–1495`: the BLTPRI = 0 assertions are
  amended **where they live** (spent = 3 colour clocks from an even-slot
  request at $40: refused $40, $41, $42, granted $43 — the trace record's
  `steal_wait`/`waits` split to be re-derived, not assumed). New cases in
  the fix release's own `tests/`: the odd-slot grant happens only in a
  released clock; a released clock that is REFRESH or taken is not granted
  and the count holds; the count resets on a satisfied access; BLTPRI = 1
  unchanged; a request landing on an odd slot (grid wait counts: E+1, E+2,
  E+3 → granted E+4).
- Gate 4: `run_audiotap` on the demo's two windows: **0 holds ≥ 20 ms in
  3500–5000 and in 7400–9300** (the host result of the V2 variant, to be
  reproduced on the merged code); the R-PO ladder: the uncontended path
  gains THREE costs *[E-C7]* — one flag clear per colour clock in
  `blt_tick`, one inline chipset read in the eligibility predicate's
  odd-slot early return on every odd iteration of the denial loop, and one
  setter call per mis-phase clock in the `waits++` branch — all inside the
  machine's hottest path; measured on the stage, not asserted. Board:
  Francesco hears the demo. The blitter's own side *[E-M2]*: a nasty-off
  blit now yields one slot in five instead of one in eight, so the demo's
  62 × 255 copy takes longer per frame — the host re-runs the blit-span
  probe on the merged code and R0496 records the spans.

---

*[R0506 (RATIFIED by Francesco 2026-09-30, recorded in
`releases/R0506_CPU_Slot_Parity/R0506_CPU_Slot_Parity.md`): **C-BL22 is now
a special case.** ADR-0015 D4 clause (3) grants the 68000 the first OPEN slot
of either parity; a slot the blitter released under the nasty-off rule is
open, so the 68000 takes it by the general clause, and `blt_released` is no
longer consulted by the bus's eligibility predicate (the setter and the
counter remain the blitter's own bookkeeping of D10). The R0496 cases that
counted "grid waits" from an odd-slot request (E+1, E+2, E+3 → granted E+4)
were re-derived in that release's own `tests/` — the request is granted at
E when E is open; see `releases/R0506_CPU_Slot_Parity/docs/fallout_rederivation.md`.]*

## Amendment A3 (R0549) — a blit step that moves no word advances the blit and leaves the bus open

*Text as ratified (revision 3); the release's copy is `releases/R0549_Blitter_Idle_Correction/docs/adr_0036_a3.md`. Section numbers A3.n below refer to this amendment.*

**Status: RATIFIED by Francesco 2026-11-01, revision 3.** His decisions, verbatim and in order:
- "R0549: D1 a, D2 sì, D3 a, D4 sì, D5 sì, D6 sì" (`domande_ratifica.md`, Risposte);
- after the blind Gate 2 (`gate2_blind_review_1.md`, PASS WITH CONDITIONS C1-C11): "R0549: B2 i; B3 sì; B4 ristretta; C5 sì" (`domande_ratifica.md`, Risposte al Gate 2).

What they decide:
- **D1 (a)**, confirmed by **B3** to cover node012B too: the rule applies under BLTPRI = 1, on the reading in A3.2.
- **D2**, narrowed by **B4**: the 6LQZejQ3t54 observation is admitted for **O1 (no comb) as the deciding observation**; O2 (the music ends with the dancer) and O3 (30 s) are supporting only.
- **D3 (a):** C-BL24 kept.
- **D4:** R0549, then R0548, then the closure audit.
- **D5:** the side effects on *Capricorn One* and *Workbench 1.3* accepted.
- **B2 (i):** the release-on-idle interaction at BLTPRI = 0 kept as measured, as convention C-BL25.
- **C5:** the §2.3.1 reading of A3.7 confirmed.

**Applied to `docs/adr/0036-blitter.md` as "Amendment A3"** on 2026-11-01, with the superseded sentences annotated in place, never rewritten, as A1 and A2 were. **Revision history:**
- revision 1, Gate 0;
- revision 2, the D1-D6 choices;
- revision 3, the blind review's conditions C1-C11 and the B2-C5 answers. The changes from revision 2 are listed at the end.

**Release:** R0549, a Reference-correcting release (Manifest §28.5, §31.4; `reference/README.md` "The procedure"; ADR-0023 Amendment A1). **Gate 0 record:** `releases/R0549_Blitter_Idle_Correction/docs/gate0_research.md`. **Register row closed on shipment:** R-BL-IDLE, its rule-1 half only.

### A3.1 — Why

**What C-BL1 decided, and on what grounds.** C-BL1 (D5, D10) decides that "every blit step, idle included, holds one obtained slot". It rests on two primary statements:
- **P1, node002F:** "preventing micro from stealing any bus cycles while blitter DMA is running".
- **P4, node012B:** "If DMAF_BLITHOG is a 1, the blitter will keep the bus for every available Chip memory cycle. This could potentially be every cycle".

The **rejected alternative**, "Idle slots leave the bus open", was rejected on the same two sentences and on a second ground: it "would also make a blit's duration depend on the CPU's instruction mix in a way no source describes".

**What fired, and what did not.**
- **C-BL1's own trigger** is a "hardware trace showing the CPU inside a blit's idle slots with BLTPRI = 1". It has **not** fired: no bus trace exists.
- **R-BL-IDLE's trigger** was set at R0507's Gate 0: "an observation on original hardware of the opening hands scene". It fired on 2026-11-01 (gate0_research §5).
- The reopening therefore rests on R-BL-IDLE's trigger and on Francesco's rulings D1 (with B3) and D2 (with B4), not on C-BL1's own trigger.

**The deciding observation (O1).** An Amiga 500, filmed by a camera while loading *State of the Art* from floppy, with no expansion named (video `6LQZejQ3t54`), shows **no comb of hand outlines** in the opening hands scene.
- Under C-BL1 the Reference drops 29 animation steps in that scene and draws the comb.
- With slots that move no word open to the 68000 (R0507's rule 1), the hands scene runs in lockstep and there is no comb (R0507).

**Supporting only (B4, narrowed by Francesco).** In the same video **the music ends as the dancer leaves** (O2), and the two text screens are **30 s** apart (O3).
- Under C-BL1 the music ends 3.15 s ahead of the end page, and the screens are 33.1 s apart.
- Under rule 1 the gap is 2 fields (R0547), and the screens are 31.0 s apart.
- **O2 is a judgement by eye and ear of a 3 s coincidence.** The same observer recorded a counter-instance: at the R0506 board sitting he wrote "Ok schermata gialla e fine musica con video" about the Reference, where R0547 later measured the 3.15 s gap. That is why it carries no weight of its own.

**Where rule 1 acts in the demo (N1, corrected).** The demo's blits run with BLTPRI = 1 (R0507). Under rule 1 alone (C-BL19 unchanged):
- the **D-only clears** free one slot in two;
- the **line blits** free two slots in four;
- an **A→D fill** (USE 9) frees only word 0's D.

Revision 2 called the fills "the critical case". That was wrong: the effect comes from the clears and the line blits. The premise stands that a rule limited to BLTPRI = 0 changes nothing in this demo.

**The limits, carried from Gate 0 §5.**
- Amiberry in cycle-exact mode carries rule 1 in its code and still shows the comb (R0507; WinUAE drops the steps for another reason).
- "No other measured mechanism removes both the comb and the gap" is weaker than "none exists".

### A3.2 — The decisions

**D5-A3.1 — A step that moves no word claims nothing (C1).**
- **The rule.** A blit step in which no word moves still requires an open slot, as every step does (D6's open test, unchanged). In that slot it executes, so the blit advances by one entry, but it **does not claim** the slot: `blt_claimed` stays 0, and the slot remains open to the next claimant in D6's order, which is the 68000.
- **Which steps move no word.** A template IDLE entry, and an AREA D entry that finds nothing pending. The second case is **word 0's D of a sourced blit**, which Table 6-2 draws as "-" (node0127, row F's fourth entry "A0 B0 C0 -"). Revision 2 said "A, B, C and D entries claim exactly as before"; that contradicted the code for word 0's D, and the code's form is the measured one (R0547, R0507).
- **Steps that move a word claim exactly as before.** These are an A, B or C fetch, a D write with a pending word, the flush D (C-BL11) and LINE mode's C fetch. The claim follows `blt_step_kind`, which records the transfer, not the template entry.
- **BLTPRI.** The rule applies whatever BLTPRI is (D1 (a), Francesco 2026-11-01).
- **Under BLTPRI = 1 (D7).** The blitter never yields a slot it **uses**.
- **Under BLTPRI = 0 (A2's release rule).** The three-colour-clock count is unchanged. It counts refusals, and a no-move slot the 68000 takes satisfies its request, so it is not a refusal. The interaction with the release is convention C-BL25 (D5-A3.4).

**D5-A3.2 — In LINE mode a pixel's fourth slot claims (C-BL24, N5 widened).**
- In LINE mode the fourth entry of a pixel (`[C or IDLE] [IDLE] [IDLE] [D or IDLE]`, C-BL3) **claims its slot whether or not a write happens**: when SING suppresses the dot, when USED = 0 makes the entry IDLE, and when USEC = 0 means nothing is drawn (C-BL23). The condition reads the template position, not the transfer.
- This is R0507's convention: the write cycle happens, the dot does not. **No source supports or contradicts it** (gate0_research §6: WinUAE's comment makes no LINE exception).
- **New convention C-BL24** (D3 (a), Francesco 2026-11-01). The alternative, not chosen, was to drop the exception, so that a fourth slot moving no word would claim nothing.

**D5-A3.3 — Duration (C2, restated).**
- **At BLTPRI = 1 a blit's duration does not depend on the 68000.** A no-move step waits for an open slot and executes there; the 68000 may then use the same slot. Only the claim is withdrawn. Tests T-DUR and T-CONT pin this.
- **At BLTPRI = 0 it does, through A2's release** (D5-A3.4, C-BL25). This was already so under A2, which made the 68000's three refused colour clocks cost the blit one; A3 adds that the release can fall on a no-move entry. T-REL pins this.
- **The rejected alternative's second ground** ("a blit's duration depend[ing] on the CPU's instruction mix in a way no source describes") **does not apply at BLTPRI = 1**. At BLTPRI = 0 the dependence is node012B's own rule (P5: the blitter "will release the bus for one cycle"), a dependence a source does describe. It is annotated as such.

**D5-A3.4 — At BLTPRI = 0, the release can fall on a no-move entry (C-BL25, B2 (i)).**
- **The order.** A2's release decision is taken in `blt_tick` **before** the step (A2 clause (ii)). When the count reaches 3, the next open slot is released and **no step executes**, whatever that step would have been, a no-move entry included.
- **The common case.** With the blitter's own moving entries as the refusers, the count often reaches 3 exactly at an IDLE entry. In B+C+D (`[B][C][D][-]`), refusals at B, C and D bring the count to 3 at the idle slot. The 68000 then receives the idle slot **through a release**, the idle entry does not execute there, and the blit loses that colour clock.
- **Measured** (blind review B2, 22×50 blits with a 68000 read loop, BLTPRI = 0):

  | blit | alone | with the 68000 | releases (on a no-move entry) |
  |---|---|---|---|
  | B+C+D | 4,458 CCK | 4,738 CCK | 273 (257) |
  | C+D | 3,344 CCK | 3,362 CCK | 15 (15) |
  | A→D | 2,231 CCK | 2,795 CCK | 557 (0) |

  Test T-REL measures 132 against 152 CCK on a 4×8 B+C+D blit.
- **The convention, chosen by Francesco 2026-11-01 ("B2 i").** The measured form is kept: A2's clause order unchanged. It is the form that produced D5's measured effects and the new `golden/`.
- **The alternative, not chosen (B2 (ii)).** Let the idle step execute when a release would fall on a no-move entry, counted as the 68000 satisfied, with the count reset. It gives 137 CCK on T-REL's blit, and mutant M6 is that form. It would have moved the goldens wherever BLTPRI = 0 blits with idle entries meet a contending 68000.
- **A tension, recorded.** A3.2 reads /BLS as the forced release of a cycle the blitter would use, while C-BL25 lets a release fall on a cycle the blitter would not use. C-BL25 follows A2's ratified clause order literally, and that clause was written when idle entries claimed. The tension is the convention's own; its trigger reopens it.
- **A2's evidence base is untouched.** The replayer's blit (R0495, A→D, USE 9) has no template idle entry: 0 of 557 releases fall on one.

**The reading of the primary sources (D1 (a), with B3; taken by Francesco 2026-11-01).**
- **P1, node002F.** A3 rests on reading "stealing" as taking a cycle **the blitter would use**. Three things support that reading:
  - the /BLS mechanism, an Agnus input "Blitter slowdown" (node023B, node023E);
  - the sense in which node0005 uses "steal", and node012B ("the blitter would steal every available Chip memory cycle") and node0048 ("the Copper steals memory cycles from either the blitter or the 680x0"), each meaning taking from a would-be user.

  It does not read "stealing" as using any cycle while a blit runs. Under this reading BLTPRI disables the micro's forced release of a **used** cycle, and a step that moves no word is not such a cycle.
- **P4, node012B (B3, Francesco "B3 sì").** "The blitter will keep the bus for every available Chip memory cycle" is read as keeping every cycle **in which the blitter has a memory cycle to execute**.
  - node011B is the corpus's own wording for a channel that moves nothing: "When disabled, no memory cycles will be executed for that channel". A template IDLE entry is a disabled channel's place in the sequence, and word 0's D has nothing to write. Neither executes a memory cycle, so neither is a "Chip memory cycle" the blitter keeps.
  - P4's "This could potentially be every cycle" stays reachable under A3. The USE codes without template idles (ABCD, A+D, A+C, A+B+D, A+B+C) still keep every available cycle except word 0's D.
  - Gate 0 §3 had classed P4 as an abstention ("It does not say whether the blitter asks for a cycle it has nothing to move in"); revision 3 carries that argument here.
- **These are readings, not facts** (gate0_research §4). Ratifying A3 is a ruling that the primary sources leave idle-slot ownership undefined, so that the secondary observation decides, on the 2026-09-10 terms. Francesco took it for P1 (D1 (a)) and confirmed it for P4 (B3).

**The role of `blt_step_kind` changes (N3).**
- ADR-0036 D1 made it "an OBSERVABILITY scalar and nothing else (§16.2): no branch in the engine reads it". It now **decides the claim** (§16.2 Component Isolation, §16.3 No Hidden Coupling).
- **The coupling.** The claim depends on `blt_step`'s transfer record and on the template position read *before* the call. Both are commented at the statement and pinned by T-ORDER and mutant M3.
- **The alternative, not taken.** `blt_step` could return "a word moved", keeping the scalar observational. It was not taken because the scalar already records exactly that, in the same translation unit, and it is the measured form; a second channel carrying the same fact would be a second source of truth.
- `include/aminds/am_chipset.h` carries the annotation in the machine tree (N2).

### A3.3 — D10, the conventions register

- **C-BL1**, rewritten (C1):
  - **Convention:** *a blit step that moves a word holds one obtained slot (an A, B or C fetch, a D write with a word pending, the flush D, the LINE C, and the LINE fourth slot under C-BL24); a step that moves no word (a template IDLE entry, or a D entry with nothing pending, such as word 0's D of a sourced blit, Table 6-2's "-") needs an open slot, executes in it, and claims nothing (D5-A3.1).*
  - **Owner:** R0549 / this amendment.
  - **Trigger:** a hardware bus trace showing the 68000 refused a no-move step's slot during a blit, at either BLTPRI; or a primary statement that such slots occupy the bus.
  - The old row is kept, struck through and annotated "A3, R0549".
- **C-BL24 (new):**
  - **Convention:** *in LINE mode a pixel's fourth slot claims whether or not a word moves in it: SING-suppressed, USED = 0, or USEC = 0 (C-BL23) (D5-A3.2).*
  - **Owner:** R0549 / this amendment.
  - **Trigger:** a hardware trace or a primary statement on the bus cycle of a line pixel's write slot when no write happens.
- **C-BL25 (new):**
  - **Convention:** *at BLTPRI = 0, A2's release is decided before the step; when the count reaches 3 at a no-move entry, that slot is the released cycle and the entry does not execute there, so the blit loses the colour clock (D5-A3.4; Francesco 2026-11-01, "B2 i").*
  - **Owner:** R0549 / this amendment.
  - **Trigger:** a hardware trace of a nasty-off blit with idle entries against a contending 68000, or a primary statement ordering the release against the blitter's sequencer.
  - **Alternative:** B2 (ii), the idle step runs and the 68000's request counts as satisfied.
- **C-BL19 is unchanged.** Rule 2 (fill's extra idle) is not adopted. The WinUAE comment that cites the 1985 errata stays outside the corpus.

### A3.4 — Alternatives considered (§7.5)

- **Keep C-BL1 (refuse A3).**
  - It holds P1's and P4's literal readings.
  - By the hardware observation (O1), it keeps a model that shows a comb the A500 does not show.
  - R-BL-IDLE would stay open with a fired trigger, recorded as declined.
- **Rule 1 only when BLTPRI = 0.**
  - It agrees with P1's literal reading.
  - It changes nothing in *State of the Art*, whose blits run nasty, so it does not answer the observation. Not tested.
- **Rule 1 and rule 2 together (R0507's full experiment).**
  - It ran the demo 4–5.6 s **early** against the board's frame 12,770 (R0507), and the gap would then be negative.
  - Rule 2 rests on an errata outside the corpus.
  - Rejected.
- **No LINE D exception.** Simpler. It is the form WinUAE's comment implies ("same in both block and line modes"). Its effect on the three titles is **not measured**. Not chosen (D3 (a)).
- **B2 (ii)** (D5-A3.4). Not chosen ("B2 i").

### A3.5 — Evidence classes

- **Primary.** AHRM nodes 002F, 0170, 012B, 0127, 012A, 023B, 023E, 0005, 011B and 0048, quoted in gate0_research §3 and §4. The idle-slot question is undefined there. P1 and P4 lean against A3 on their literal readings; A3.2 gives the readings Francesco accepted.
- **Secondary, original hardware (Francesco's admission of 2026-11-01, D2 narrowed by B4).**
  - **The deciding observation is O1** in 6LQZejQ3t54: no comb in the hands scene. It is a visible yes or no, the trigger's own observation.
  - **O2 (the music ends with the dancer) and O3 (30 s) are supporting only.** O2 has a recorded counter-instance by the same observer (A3.1, R0506). O3 is a timing figure.
  - The demo is not Commodore system software, so the 2026-09-10 class does not cover it by its letter. Francesco admitted it case by case.
- **A correction to the D2 question (C4).** The question cited A2's precedent as "confermando di persona sul tuo A500". Two records disagree on that:
  - A2's ratification reads "confermo che su Amiga 500 i buchi non ci sono e si sente tutto alla perfezione" (2026-09-23);
  - R0507 records "Non ho un A500 reale" (2026-10-01), and R0547 "non ho un A500 vero" (2026-10-31).

  The framing is corrected here: A2's admission rested on his confirmation, whose machine the record does not settle. It is not rewritten where it stands.
- **Dissent.** The ACA500+ video (`SMDau8msLrY`), read on 2026-10-01 as "the music ends a few moments before the end page". That is an O2-type reading, so B4's narrowing applies to it too. Its hands scene was never read. It is recorded and not resolved.
- **Hypothesis grade.** WinUAE `975a167c`, vAmiga `7ae95310`.
- **Inadmissible as hardware evidence.** The 89wq5EoXy-0 video (provenance unread) and Amiberry's captures.

### A3.6 — Amends (N4), Gate 3 bounds and Gate 4 obligations

**Amends**, each annotated in place "Amendment A3 (R0549)", never rewritten:

| place | what it said | how A3 supersedes it |
|---|---|---|
| ADR-0036 D1 table, `blt_step_kind` row (R-2) | slots "hold the slot (C-BL1) but record IDLE"; "an OBSERVABILITY scalar" | no-move slots claim nothing; the scalar decides the claim |
| ADR-0036 D1 table, `blt_claimed` row | set "when the blitter takes the slot" | set where the claim is decided |
| ADR-0036 D5 (the C-BL1 decision) | every step, idle included, holds one obtained slot | D5-A3.1 |
| ADR-0036 D6 | `blt_claimed` set "when the blitter takes the slot (D5's 'obtained')" | obtained is no longer claimed for a no-move step |
| ADR-0036 D7, "With BLTPRI = 1 it never yields" | never yields | never yields a slot it **uses** |
| ADR-0036 D10, C-BL1 row | the old convention | struck; C-BL1 rewritten, C-BL24 and C-BL25 added |
| ADR-0036 D11.5 (a) | "every even slot of the blit's span in `steal_wait`" | every slot in which a word moves |
| ADR-0036 Alternatives, "Idle slots leave the bus open" | rejected on P1/P4 and on duration | adopted by A3; the duration ground does not apply at BLTPRI = 1 (D5-A3.3) |
| ADR-0036 Consequences, "Liveness" | BLTPRI = 1 "denies the CPU every CPU-eligible slot for its whole span" | every slot in which a word moves |
| ADR-0063, line 56 | names C-BL1 as part of the bus process | the principle holds (both trees change identically); C-BL1 now reads as A3 |
| ADR-0064, D1 (line 34) | "C-BL1's idle claims" | C-BL1 as A3 rewrote it |
| `CUSTOM_CHIPSET_MILESTONE_STATE.md`, C-BL1 register row | the old convention | annotated: rewritten by A3 (R0549) |
| `HISTORICAL_BOOT_MILESTONE_STATE.md`, C-BL1 register row | the old convention | annotated: rewritten by A3 (R0549) |

**Register text for the live rows** (as A2's E-C4 gave it): *"C-BL1 (rewritten by ADR-0036 A3, R0549, 2026-11-01): a blit step that moves a word holds one obtained slot; a step that moves no word (a template IDLE entry, or a D entry with nothing pending) executes in an open slot and claims nothing, at either BLTPRI. Trigger: a hardware bus trace showing the 68000 refused such a slot during a blit, or a primary statement that it occupies the bus. See also C-BL24 (LINE fourth slot) and C-BL25 (BLTPRI = 0 release on a no-move entry)."*

**Gate 3 bounds:**
- `blt_tick` in `src/machine/am_chipset.c`.
- One new patch, `reference/corrections/R0549_blitter_idle.patch`, applying strictly after R0530 and R0531.
- **The patch's cut (N8).** The patch carries the named commit's context lines, with the hunk line numbers of the sequential application (base, then R0530, then R0531). README step 1 ("a unified diff against the named commit") is read as **"the base's context; hunk line numbers as for the sequential application"**. That is strict in both senses: `git apply` on the base alone applies it at offset −25, and `patch --fuzz=0` applied sequentially leaves no `.orig`. The reading is recorded here and in the README row; the README text itself is ADR-0023 A1's and is not edited. The next correction to `am_chipset.c` meets the same question and is pointed here.
- C-BL1's assertions re-derived where they live: `test_blitter`, `test_blitter_nasty_unit`, the R0496 cases; the bus-trace sequences against node0127 and the Denise golden traces run to confirm they do not move.
- `golden/` regenerated and compared.
- The machine-tree pins re-cut, each previous value recorded.

**Scope (N2).** `include/aminds/am_chipset.h` (machine tree) gained comment annotations: without them, "no branch in the engine reads it" would be a false comment (§7.2). The scope texts that excluded `include/` are amended to admit those comments.

**Disclosed drift (N2, N11), not corrected in this release's images.** These comments still state the old rule:
- **The Reference's header** (`reference/include/aminds/am_chipset.h:1254-1266`: "which a blit does NOT give away", "no branch in the engine reads it"). The three `.c` annotations were made in both trees. Annotating the header would add a second file to the patch and re-cut its pins.
- **The machine tree's `blt_claimed` field comment** (`am_chipset.h`: "set in exactly one place, where the blitter takes the slot"). It should read "where the claim is decided".
- **The code comment at the claim in both trees** ("D5-A3.3: its duration does not depend on the 68000"). It is now exact at BLTPRI = 1 only (D5-A3.3, C-BL25).

These are comments. They were found after the board kernels were built from `e02efdef`, and changing them now would change files the kernels and the preprocessing pins hold. They are disclosed here. **Gate 5** either corrects them with a byte-identity proof of the sat images (comments with an unchanged line count change no object code), or keeps them disclosed.

**Gate 4:**
- `verify` green.
- The Oracle at epsilon = 0 on the three titles against the corrected Reference.
- A board sitting by Francesco.

### A3.7 — The §2.3.1 reading (C5, confirmed by Francesco 2026-11-01: "C5 sì")

**Why this section exists.** Manifest §2.3.1 lets the Frozen Reference change "only to correct a behaviour shown wrong against the Authorized Technical Ground Truth", and Roadmap v2.1:278 says the same of the Reference's corrections. ADR-0023 A1.D5 stated how R0530 met the condition, and R0531's Gate 2 asked the same of A2. **The reading here:**
- The Authorized Technical Ground Truth (§4.3.1) includes validated observations.
- The primary text is ruled undefined on idle-slot ownership (D1 (a) with B3).
- The admitted observation O1 (D2 with B4) shows the Reference's comb wrong against an original Amiga 500.
- **This is a weaker basis than R0530's** (primary nodes 029F/02B1) or R0531's (arithmetic and node01AA), and a new reading of his Manifest. Francesco confirmed it ("C5 sì").

**v1.3's cycle-level checks for a Reference change (§28.5, §31.4).**
- The rule is evaluated once per colour clock, at a fixed point in `blt_tick`.
- It reads only bus-process state of the same clock.
- It adds no state. The field set and the barrier hash are unchanged.
- Both trees change identically, so the Oracle holds at epsilon = 0 on the three titles.
- Two `refexport` passes gave identical F lines (`gate3_implementation_notes.md`).

### Changes from revision 2 (the blind review's conditions)

- **C1 (B1):** D5-A3.1, the C-BL1 row and the title state the rule as "a word moves"; word 0's D is named.
- **C2 (B2):**
  - D5-A3.3 is restated: exact at BLTPRI = 1, dependent on the 68000 at BLTPRI = 0;
  - D5-A3.4 and C-BL25 are added, with B2 (i);
  - tests T-REL and T-CONT and mutant M6 are added.
- **C3 (B3):** P4 is answered in A3.2, citing node011B.
- **C4 (B4):** O2 is demoted to supporting, with its counter-instance shown; the A2 framing is corrected in A3.5.
- **C5:** A3.7 is added.
- **C6 (N4):** the Amends table and the register text are added.
- **C7:**
  - N1: where rule 1 acts in the demo;
  - N5: C-BL24 widened, owners named;
  - N6: what fired and what did not;
  - N11: D4 in the status, the field-comment drift disclosed.
- **C8 (N2):** the scope admits the header annotations; the Reference header's drift is disclosed.
- **C9 (N3, N7):** the role change of `blt_step_kind` is named; node011B, node012B's "steal" and node0048 are added to the readings and to Gate 0's dispositions.
- **C10 (N8, N9):** the patch's cut reading is recorded; the Gate-order deviation is recorded in the Release Document.
- **C11 (N10):** T-CONT is added; T-DUR says it does not reach A2's count.

## Amendment A4 (R0556) — LINE mode: pixel 0 at BLTDPT, then the D pointer takes C's value after every pixel (C-BL21 re-decided)

*Text as ratified; the release's copy is `releases/R0556_Spooky_Missing_Pictures/docs/adr_0036_a4.md`. Section numbers A4.n below refer to this amendment. Applied here at R0556's Gate 3 (2026-11-08), headings one level down, with the in-place annotations marked "Amendment A4 (R0556)" at the Status, D4 step 6, A1's D4 step 6, A1's C-BL21 residue and A1.3's alternative (A4.4 item 5). Line citations inside the text (`:NNNN`) are to this file and to the code as they stood when the amendment was ratified. The register row (A4.3) is rewritten at the freeze.*

**Status: RATIFIED by Francesco 2026-11-08, verbatim: *"R0556: R1 a, R2 a, R3 a, R4 a, R5 a, R6 a»"*** (R1 a and R2 a: the rule texts and their §2.3.1 readings as written; R3 a: the dead D stores kept with a comment; R4 a: one patch and one tag; R5 a: Gate 3 on Opus; R6 a: the sitting as proposed). *(Before: DRAFT, Gate 1 revision 2, 2026-11-08.)* It discharges the blind Gate 2's attempt 1 (PASS WITH CONDITIONS; `docs/gate2_blind_review_1.md`, cited **G2 Bn/Cn/Nn**). To be appended to `docs/adr/0036-blitter.md` at R0556's Gate 3, with the in-place annotations listed in A4.4.

- **Release:** R0556 *Spooky Town's missing pictures*, a Reference-correcting release: Manifest 28.5, 31.4; `reference/README.md`, "The procedure"; ADR-0023 Amendment A1.
- **Model:** Opus 5.5 (a rule 14 deviation); Gate 2 blind on Opus.
- **Evidence:** `docs/research/r0556_missing_pictures/gate0_findings.md` F1; his pictures are mapped in `docs/research/spooky_town/findings.md` F5.
- **His words, verbatim:** *"R0556: si, apri"*; on F1, ***"Accetto questa base per cambiare la regola C-BL21"***.
- **What exactly he accepted [G2 C14].** His words name the base, not a rule text. The rule text below (A4.2) is the session's statement of the rendering F1 tested. It is confirmed at ratification, as a line of its own.

### A4.1 — Why, and what the evidence is (and is not)

**What A1 decided** (R0450, ratified 2026-09-10): "**D4 step 6 (LINE only) — C-BL21:** a vertical step adds ±BLTCMOD to BOTH `blt_pt[2]` and `blt_pt[3]`; **BLTDMOD is not consulted in LINE mode**; the horizontal word steps already move both pointers by 2" (`0036-blitter.md:1140-1142`).

**What A1 named and did not use** (`:1233-1238`): "**D pointer — pixel 0 at BLTDPT, later pixels at C's address.** … Named so the list is complete and C-BL21's trigger is known to be live; … **named, not used as evidence**; the BLTCPT ≠ BLTDPT probe distinguishes it too."

**C-BL21's trigger** (`:1202-1209`): "a hardware pixel dump of a LINE blit with BLTDMOD ≠ BLTCMOD, **or with BLTCPT ≠ BLTDPT at setup** …; a pointer write during a running LINE blit is C-BL6's".

**The program** (F1, measured). *Spooky Town* draws four objects (a dancer, a crystal, a runner, a cathedral) as LINE outlines followed by area fills.
- The outlines use `ACD`, LF $4A, with SING (ONEDOT) on: the AHRM's fill-outline recipe.
- For every line the demo writes BLTDPT to one fixed scratch word per scene and BLTCPT to the line's start: 48,750 lines over three scenes, with 1 distinct BLTDPT against up to 8,818 distinct BLTCPT.
- Under A1 the outlines land around the scratch word and the fills fill nothing, which is what Aminds shows.

**The AHRM is prescriptive and silent on the divergent case:**
- node0020: "BLTCPT and BLTDPT (both H and L) must be preloaded with the starting address of the line";
- node0128: "The C and D pointer registers should be initialized to the word containing the first pixel of the line";
- node0129, the same.

**Hypothesis-grade cross-checks**, pinned:
- WinUAE `975a167c`: `blitter.cpp:727-733` (the write at `bltdpt`), `:804-847` (only C moves), `:933` and `:1680` (`bltdpt = bltcpt`, unconditional);
- vAmiga `7ae95310`: `SlowBlitter.cpp:1404`, `:1474` (`bltdpt = bltcpt` at REPEAT); `Blitter.cpp:435-441`.

**What the evidence is, stated exactly [G2 B1].** *Revision 1 called it "the class of R0450 (A1.5) and R0504". That was wrong, and he is told so at ratification.*
- **There is no original-machine observation.**
  - A1.5 admits only "the universally observed behaviour of original Commodore system software on the original machine", and "Only original-hardware observation counts; emulator captures are non-admitted and would be circular" (`0036-blitter.md:1301-1311`).
  - R0504 rested on *State of the Art* having been shown on A500s for three decades (`releases/R0504_Line_D_Write/R0504_Line_D_Write.md:28-31`).
  - R0556 has neither. Whether his YouTube references are real hardware is unknown (his "2.non lo so"), and the other reference, Amiberry, is an emulator.
- **The two emulators are one hypothesis, not two:** "their independence is not established; they are one hypothesis, not two" (R0530, `0023-interrupt-backbone.md:458`).
- **The program as a source (§4.3.1 reliability evaluation).**
  - *Spooky Town* is a 2020s OCS trackmo: its loading screen reads "one disk trackmo for Amiga 500, OCS 512+512".
  - The disk used is a modified copy ("una versione fixata", his words; `spooky_town_fixed.adf`) of unknown provenance, with no Pouet or Demozoo listing found (`bpu7_sources.md:207`).
  - What it contributes is **intent**: a scratch BLTDPT with a moving BLTCPT is meaningful only under a rendering in which later pixels follow C. It does not show what any hardware did.
  - Its authors may have developed on emulators. That is the circularity A1.5 names, and it is not excluded.
- **So the base is:** a program's evident intent (unknown provenance, a modified copy) plus one hypothesis in two emulators whose independence is not established, against an AHRM that is silent. This base is weaker than A1.5's and R0504's. **It is the base he accepted, and he reconfirmed it knowing the correct label: *"C-BL21:Confermo;  BPU = 7: Confermo"*** (2026-11-08).

### A4.2 — The decision (the rule text, to be confirmed by him)

**D4-A4.** In LINE mode, at the end of every pixel step, after the step's write (or its suppression) and after C's advance, **the D pointer takes the C pointer's value: `blt_pt[3] := blt_pt[2]`** [G2 C2].
- **(a) Every pixel** [C2 (a)]. The assignment is unconditional: it is made after pixels whose write ONEDOT suppressed (SING) and after pixels not written because USEC is clear (C-BL23), as in both cross-checks.
- **(b) Pixel 0** [C2 (c)]: d = LF(a, b, the C word read at BLTCPT), written at BLTDPT as loaded.
- **(c) Later pixels** are written at the value D took at the end of the previous pixel. That equals C's address at the start of the pixel's step as long as no pointer is written during the blit.
  - **A pointer write during a running LINE blit stays C-BL6's** (`0036-blitter.md:1206`) [C2 (b)].
  - A mid-blit BLTCPT write changes where C reads from that pixel on, but D keeps the old value until the end of the pixel.
  - A mid-blit BLTDPT write sets the address of the next write.
  - A BLTSIZE restart (C-BL6) starts the new blit from the pointers as they stand: D is C's last value unless BLTDPT is rewritten.
- **(d) The end value** [C2 (d)]: after the blit, BLTDPT holds C's final value (node0020's pointers "plus increment and modulo"). A following blit that does not reload BLTDPT sees it.
- **(e) Independent of the octant and of SING** [C2 (e)]: with LINE = 1, BLTCON1 bit 1 is SING, not DESC (`tests/machine/test_blitter.c:488-491`).
- C steps as A1 states: ±2 on a horizontal word step, ±BLTCMOD on a vertical step. **BLTDMOD is not consulted** (unchanged).
- **The D increments become dead stores** [G2 C9]. They are `am_chipset.c:7058`, `:7067` and `:7089` (Reference `:7160` and `:7175`). **Decision: they are kept, with a comment naming D4-A4**, in both trees: the smallest correct change (§6.5), and the patch then touches one function's end.

**C-BL21's open residue: whether pixel 0 is written** [G2 C3]. "Dropped" here means the write is suppressed while ONEDOT's state advances as if it had been written. Whether *Spooky Town* tells the two apart is **not shown**: revision 1's "its scratch word absorbs either" is withdrawn. It stays part of the trigger.

### A4.3 — Conventions

- **Where the row lives** [G2 C5]: C-BL21 is defined in A1's text (`0036-blitter.md:1202-1209`) and in the register (`HISTORICAL_BOOT_MILESTONE_STATE.md:247`), not in D10's table (which ends at C-BL25).
- A1's text is annotated in place: "*[Amendment A4 (R0556): C-BL21 re-decided; see A4.2.]*".
- The register row is rewritten at the freeze, as follows, closing N2's broken cell on `main`:

| row | text |
|---|---|
| C-BL21 *(rewritten, A4, R0556)* | LINE mode: after every pixel D := C (pixel 0 at BLTDPT; later pixels where D was left); C steps as A1; BLTDMOD not consulted; a pointer write during a running LINE blit is C-BL6's. Base: his decision of 2026-11-08 on intent plus one emulator hypothesis, no original-hardware observation (A4.1). Owner: R0556 / A4. **Trigger:** a hardware pixel dump of a LINE blit with BLTCPT ≠ BLTDPT at setup, which also decides whether pixel 0 is written, or with BLTDMOD ≠ BLTCMOD; or an original-hardware capture of *Spooky Town*'s LINE scenes |

### A4.4 — What changes, and the texts amended [G2 C5, C6]

1. **The Reference:** base plus patch (ADR-0023 A1). **One patch file for the whole of R0556**, `reference/corrections/R0556_spooky_pictures.patch`, carrying both amendments (README step 1: "Add one new patch file") [G2 C7 (a)]. The tag is `frozen-reference-r0556`. The sites are `reference/src/machine/am_chipset.c`: the end of `blt_line_pixel`, plus the comments at `:7175-7183`.
2. **The machine:** `src/machine/am_chipset.c`, the end of `blt_line_pixel`; the comments at `:7073-7083` and the horizontal-step comment are corrected.
3. **Tests and checks, amended where they live:**
   - `tests/machine/test_blitter_line_kickstart.c:830-860`, rewritten to assert D4-A4, as R0549 rewrote C-BL1's probe;
   - **new probes** [G2 C4]:
     - a steep line with C ≠ D (the existing shape);
     - a **shallow** line (SUD = 1) with C ≠ D;
     - a **SING** line with C ≠ D (*Spooky Town*'s mode);
     - a BLTDPT read-back after the blit (the end value);
   - `tests/check_blitter_structure.sh` (6): its rationale (`:59-63`, `:262-267`) is updated, and a clause is added: exactly one `blt_pt[3] = blt_pt[2]` in `blt_line_pixel`, after C's advance.
4. **Mutants:**

| mutant | killed by |
|---|---|
| D not reassigned (A1) | the steep, shallow and SING probes |
| D := C before the pixel's write (pixel 0 at C) | the steep probe |
| D reassigned only on vertical steps | the shallow probe |
| D reassigned only when the pixel was written | the SING probe |
| D := C omitted at the last pixel | the read-back probe |

5. **Ratified texts annotated:**
   - `0036-blitter.md` A1 (`:1140-1142`, `:1202-1209`, `:1233-1238`): re-decided;
   - D4 step 6 (`:385`): annotated.

### A4.5 — Acceptance (Gate 4) [G2 C7 (b), C8, C13]

**Host:**
- **README step 6:** the three titles regenerated with the **patched Reference**, their F lines compared with `golden/`, then the Oracle, machine against the patched Reference. F1 ran only the machine, which does not discharge this.
- **The workload that exercises the rule:** a host Oracle run on *Spooky Town*, frames and audio, machine against the patched Reference, as `findings.md` S1 did before.
- **Counters per title** (a Gate 3 instrument): the LINE blits with BLTCPT ≠ BLTDPT at BLTSIZE. Expected 0 on the three titles; F1's count on *Spooky Town*. *Revision 1's "or the F lines would have moved" is withdrawn: a divergent C and D can be invisible* [G2 C8].

**Board:** the sitting shared with ADR-0037 A2 (A2.5).

### A4.6 — Alternatives

- **A1 kept:** the pictures stay missing.
- **D := C before each pixel (pixel 0 at C):** both cross-checks write pixel 0 at BLTDPT.
- **Pixel 0 dropped:** not decided by this title; left to the trigger.
- **A new ADR instead of an amendment** [G2 N4]: not needed. One convention of ADR-0036 is re-decided in place, as A1 and A3 did.

### A4.7 — The §2.3.1 reading, and the cycle-level checks (the ratification line) [G2 B2, C1]

**§2.3.1** lets the Reference change "only to correct a behaviour shown wrong against the Authorized Technical Ground Truth (§4.3.1)". For C-BL21 the Ground Truth is silent: node0020, node0128 and node0129 prescribe C = D and say nothing about a divergence. So the current rendering is not shown wrong by it. The precedents' readings were:
- R0549 A3.7, "C5 sì";
- R0551 A1.7, photographs of a real A500.

This is **a third reading, weaker than both: a convention the Ground Truth leaves open is re-decided on a program's intent plus one emulator hypothesis, with no original-machine observation.** It is put to him as the ratification line, with A4.1's corrected label.

**Cycle-level checks (§28.5, §31.4):**
- **Timing is unchanged by construction.** No slot or claim decision reads `blt_pt[3]`: its only readers are the AREA destination address (`am_chipset.c:6913`) and the LINE write (`:7009`). Which slot each step takes, and when it claims (C-BL1, C-BL24, C-BL25), are untouched. F1 measured 77,058 blit starts, equal with and without.
- **Determinism:** one assignment at a fixed point of the pixel step. No new state, and the barrier hash's fields are unchanged (`am_machine.c:1318`).
