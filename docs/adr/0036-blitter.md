# ADR-0036 — Blitter: the OCS block-image transfer engine

- **Status:** **Proposed** — Gate 1 draft, 2026-09-02, awaiting the
  blind Opus Gate 2 review and Francesco's ratification (Manifest §4.1,
  §6.3). Model: drafted on the session's model (Opus 4.8); the Gate
  Model Policy escalates R0426 to Opus for Gates 2 and 3 by Gate 0's own
  dependency analysis (research record, "Dependency analysis").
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
  `steal_wait` (its definition already reads "any Agnus DMA claimant" —
  the blitter is one more; no record-format change, Consequences).
  ADR-0015's pull-model arbiter is NOT amended: the bus gains one
  predicate test and one inline notification call (D6, D7), nothing
  about how or when the CPU asks for a slot.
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
   available for Blitter, Copper and 68000 *", footnote "* These
   operations only take slots if the associated operation is being
   performed"). Its bus behaviour is therefore a *function of every
   other engine's* behaviour in the same CCK.
2. **It is a priority participant with a yield rule.** Display > Copper
   > blitter > 68000 (F-BL10, node012B: "The lowest priorities are
   assigned to the blitter and the 68000, in that order"), and BLTPRI = 0 makes the
   blitter release one CPU-eligible slot after the 68000 has been
   "unsatisfied for three consecutive memory cycles" (node012B, the
   BLS* pin of node023B). No engine so far has had a decision to make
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
the arbiter, and every convention with an owner and a reopening
trigger. It does not model ECS (BLTSIZV/BLTSIZH, BLTCON0L, DOFF, 5-bit
pointers — F-BL12, Roadmap §12).

## Decisions

### D1 — State: the blitter is `am_chipset_t` scalars, reset 0, nothing else

Following ADR-0028 D1's shape (per-engine scalars in the chipset struct,
no dynamic allocation, byte-wise deterministic), the blitter adds:

| scalar | width | what it is |
|---|---|---|
| `blt_con0`, `blt_con1` | u16 | BLTCON0/BLTCON1 as written; **the SIGN bit of `blt_con1` MUTATES during a LINE blit** (D4) — the program loads its initial value (node0129) and the hardware keeps it, and the register is write-only, so the mutation has no register-read observable. ASH and BSH do not mutate: the moving pixel bit and the rotating texture live in `blt_val` (D4) |
| `blt_afwm`, `blt_alwm` | u16 | first/last word masks |
| `blt_pt[4]` | u32 | pointers, index 0..3 = A,B,C,D; composed from H (bits 18-16) and L (bits 15-1) writes and masked with `AM_CHIPSET_BPL_PT_MASK` ($07FFFE) after every write and every advance — BPLxPT's exact composing shape (node0020: 18-bit, "the least significant bit is ignored"; F-BL5). `blt_pt[0]`'s low word doubles as the LINE accumulator (D4) |
| `blt_mod[4]` | u16 | modulos as written, used as signed 16-bit with bit 0 ignored (F-BL5) |
| `blt_val[3]` | u16 | the PRESENTED source values, index 0..2 = A, B, C — what enters the minterm. Written by a program's BLTxDAT load (A and B SHIFTED AT LOAD, D3 step 0 — node012D: "Shifts are done on immediate data as soon as it is loaded"; node011F: loading a data register "'draws' the data through the machine and shifts it") and by a DMA fetch (masked and shifted, D3 steps 1-3). ONE register per channel: Figure 6-13 draws "A new" as one register fed by both sources (F-BL13), so a DMA fetch overwrites a program's value (C-BL17). In LINE mode `blt_val[0]` carries the moving pixel bit and `blt_val[1]` the rotating texture (D4) |
| `blt_a_old`, `blt_b_old` | u16 | the previous word of A and of B, the shifter's second input (Figure 6-13 "A old"/"B old"; node011F: "For the first word of the blit, zeros are shifted in" → both 0 at blit start; NOT reset per row — node011F's "on all other rows the blitter will shift in the bits that it shifted out of the previous row") |
| `blt_d_hold`, `blt_d_addr`, `blt_d_pending` | u16, u32, u8 | the one-word destination pipeline (D5) |
| `blt_fill_carry` | u8 | the fill carry across a row's words (D3) |
| `blt_width`, `blt_height` | u16 | decoded at the BLTSIZE write: w = bits 5-0 (0 → 64), h = bits 15-6 (0 → 1024) (F-BL4) |
| `blt_word`, `blt_row` | u16 | position in the blit (AREA: 0 ≤ word < width, 0 ≤ row < height; LINE: `blt_row` = pixel index k, 0 ≤ k < height) |
| `blt_seq[5]`, `blt_seq_len`, `blt_seq_pos` | u8 | the current word's slot sequence (D5), built once per word from the USE bits |
| `blt_line_dot_done` | u8 | ONEDOT: a pixel has been written on the current scan line (D4) |
| `blt_busy`, `blt_zero` | u8 | BBUSY, BZERO (D8) |
| `blt_claimed` | u8 | THIS colour clock's request scalar, `bpl_claimed`/`cop_claimed`'s single-spelling pattern (D6) |
| `blt_step_kind` | u8 | the step performed this CCK — `AM_CHIPSET_BLT_STEP_NONE/A/B/C/D/IDLE` — an observability scalar for Gate 4 (Table 6-2's sequences are asserted from it, D11), written every tick |
| `blt_cpu_denied`, `blt_deny_count` | u8 | the BLS* monitor (D7) |
| `dma_slot_taken` | u8 | NOT a blitter scalar: "a fixed-slot engine used this colour clock's slot" — written by `dsk_tick`, `aud_tick`, `spr_tick` when they actually transfer, cleared at the head of `am_chipset_tick` (D6) |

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
| $058 | BLTSIZE | decode w/h into `blt_width`/`blt_height`; `blt_word` := `blt_row` := 0; `blt_a_old` := `blt_b_old` := 0; `blt_d_pending` := 0; `blt_line_dot_done` := 0; `blt_busy` := 1; `blt_zero` := 1; `blt_deny_count` := 0; the first slot sequence is built (D5). BBUSY is set AT THE WRITE — A500 = Fat Agnus 8370/8371 (node0005), and node0123's Fat Agnus statement (F-BL9) is the one that applies. The first step executes at the first `blt_tick` after the write (C-BL18) |
| $060, $062, $064, $066 | BLTCMOD, BLTBMOD, BLTAMOD, BLTDMOD | `blt_mod[2,1,0,3]` |
| $070, $072, $074 | BLTCDAT, BLTBDAT, BLTADAT | `blt_val[2]` := value; `blt_val[1]` := rot(value, BSH); `blt_val[0]` := rot(value, ASH) — the load-time shift of D3 step 0, with the shift count in force AT THE WRITE (node011F's warning: set the count first) |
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

0. **Immediate data is shifted when loaded, not when used** (F-BL6:
   node012D, node011F). A program's write of BLTADAT/BLTBDAT stores
   rot(value, count) in `blt_val[0]`/`blt_val[1]`, where rot is the
   32-bit shifter of step 2 with BOTH halves holding the written word —
   a rotation right by ASH/BSH (ascending) or left (descending; DESC is
   BLTCON1 bit 1 only while LINE = 0 — with LINE = 1 that bit is SING
   and the rotation is always rightward, which is what D4 needs). The
   loaded value is then the channel's constant for every word of a
   USEx = 0 blit (node011B: "the constant value stored in the data
   register of that channel will be used for each blitter cycle").
   Loads do not touch `blt_a_old`/`blt_b_old` (C-BL13). Why a rotation
   and not a zero-filled shift: see D4 — the line texture must keep all
   sixteen bits through the load or rotatebits.asm cannot work.
1. **A input.** With USEA: a_new := the word fetched at `blt_pt[0]`; if
   w = 0: a_new &= `blt_afwm`; if w = W−1: a_new &= `blt_alwm` (both when
   W = 1; w counts words IN FETCH ORDER, so in descending mode the
   first-word mask lands on the row's rightmost word — node0120) —
   masks BEFORE the shifter (F-BL6, Figure 6-13). Without USEA: a :=
   `blt_val[0]` with the same two masks applied at the same word
   positions (the masks are per-word, so they cannot be applied at
   load time; C-BL13's second half), and step 2's shift is skipped —
   it happened at the load.
2. **A shift** (USEA only). ascending: a := low16(((blt_a_old << 16) |
   a_new) >> ASH); descending (DESC = 1): a := low16((((a_new << 16) |
   blt_a_old) << ASH) >> 16). Then `blt_a_old` := a_new (the masked
   word) and `blt_val[0]` := a. With ASH = 0 both forms reduce to a_new.
3. **B input and shift.** With USEB: b_new := fetch at `blt_pt[1]`; no
   masks; the same two shift forms with BSH and `blt_b_old`; then
   `blt_b_old` := b_new and `blt_val[1]` := b. Without USEB: b :=
   `blt_val[1]` as loaded.
4. **C input.** With USEC: c := fetch at `blt_pt[2]`, `blt_val[2]` := c;
   without: c := `blt_val[2]`.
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
  1. Pixel A value: a := `blt_val[0]` & `blt_afwm` & `blt_alwm` — the
     loaded, load-shifted A value (D3 step 0: BLTADAT = $8000 written
     after START is set, as both listings do, gives $8000 >> START, the
     pixel's bit) with both masks applied as a one-word row (the setup
     requires both at $FFFF, so they are in the path). "The A bit is
     automatically moved across the word by the hardware" (node001A):
     the bit moves in `blt_val[0]` at each horizontal step (step 6).
  2. Texture: t := bit 0 of `blt_val[1]`, the load-rotated B value
     (D3 step 0), which rotates LEFT by one bit after every pixel (step
     6). Unfolded: pixel k reads bit ((BSH − k) mod 16) of the word the
     program wrote — C-BL5, sourced by rotatebits.asm (node02E0): with
     BSH = 15, row k receives raster pixel k = bit 15−k, the listing's
     stated purpose ("setting the specified bit of each word in the
     array according to the corresponding bit in the raster row"); and
     with BSH = 0 pixel 0 reads bit 0, node0128's "zero means the last
     significant bit". The B word presented to the minterm is t
     replicated over all 16 bits (C-BL5's other half — see Alternatives
     for why a rotation of the whole word cannot be it).
  3. c := (USEC ? fetch at `blt_pt[2]` : `blt_val[2]`).
  4. d := LF(a, B-word, c), bitwise (D3 step 5); zero detect (D3
     step 7).
  5. Write: if USED and not (ONEDOT and `blt_line_dot_done`): d is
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
       the pixel bit: rightward `blt_val[0]` := `blt_val[0]` >> 1,
       and if that leaves 0 (the bit left the word) `blt_val[0]` :=
       $8000 and 2 is added to `blt_pt[2]` and `blt_pt[3]`; leftward
       `blt_val[0]` := low16(`blt_val[0]` << 1), and if 0 then $0001
       and 2 is subtracted (word wrap). A vertical step adds ±BLTCMOD
       to `blt_pt[2]` and ±BLTDMOD to `blt_pt[3]` (sign-extended, bit
       0 cleared; the sign from AUL/SUL) and clears
       `blt_line_dot_done`. All pointers masked to
       `AM_CHIPSET_BPL_PT_MASK`.
     - `blt_val[1]` := rol16(`blt_val[1]`, 1) — the texture advances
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
("D0 - D1 - D2"). Every one of Table 6-2's fifteen non-empty rows is
generated by this template (re-verified row by row while drafting;
F-BL8 did the same reading). Row 0 (no channels) is two idle slots per
word — the formula's 4 ticks; the table's own row-0 rendering is
F-BL8's recorded outlier.

**The flush** (C-BL11): when the last word's cycle ends with
`blt_d_pending` = 1, ONE more slot follows, the D write. Table 6-2 is
inconsistent here — rows F, 7, 5 and 3 write in the first slot after
the last cycle, rows 9, B and D show one idle slot first. The
immediate form is chosen because it is what the manual's own formula
`t = n × H × W / 7.16` (node012A) prices — no extra slot — and it is
the ABCD row's form; the three disagreeing rows are B-iv outliers,
recorded, trigger: hardware bus-trace evidence of a D-only tail.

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
does not obtain delays the blit by one CCK and executes nothing.** The
record is amended in place with a note pointing here (it is not
frozen).

**The BLTEN/DMAEN gate** (C-BL12): `blt_tick` executes steps only while
DMACON has both DMAEN and BLTEN set (the same AND-of-two gate BPLEN,
COPEN, SPREN and DSKEN already use); otherwise the blit is PAUSED — no
claim, no step, BBUSY unchanged — and resumes where it stopped when
both are set again. A BLTSIZE write with the gate closed sets BBUSY
and waits. The corpus defines BLTEN only as "Blitter DMA enable"
(Table 7-6); pausing is the rendering under which enabling and
disabling are inverses, which is the least state.

**Start instant** (C-BL18): the first step executes in the first
`blt_tick` after the BLTSIZE write's colour clock, i.e. the blit can
take the very next CCK's slot. **End instant**: the CCK in which the
last step executes (the flush D, the last pixel's D slot, or the last
idle of a blit with no pending destination) is the CCK in which
`blt_busy` := 0 and INTREQ's BLIT bit is set (D8).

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
channel's "only call" comment are reworded at Gate 3.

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

`dma_slot_taken` is written by `dsk_tick`, `aud_tick` and `spr_tick`
at the point where each actually performs its transfer (a fetch, or the
disk's write), and cleared at the head of `am_chipset_tick` before any
engine runs. It adds no observable to those engines (C-15 holds:
without a blit nothing reads it).

**The request scalar** `blt_claimed` is cleared at the head of
`blt_tick` and set to 1 in exactly one place — when the blitter takes
the slot (D5's "obtained") — the single-spelling discipline of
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
sprites, as it always was (a sprite slot is odd, never CPU-eligible).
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
CPU-eligible slots.

Mechanism, two halves and one arrow between them:

- **Bus → chipset (the monitor's input):** in the `steal_wait++`
  branch the bus calls a new inline setter,
  `am_chipset_note_cpu_denied(chipset)`, which sets `blt_cpu_denied` :=
  1. Nothing else in the bus changes: the CPU still asks the same way,
  the loop still calls `enter_one_cck` per denial. An odd-slot wait
  (`waits++`) is the grid, not a refusal, and is not reported.
- **Chipset (the monitor):** at every CPU-eligible CCK, before the
  claim decision, `blt_tick` runs: if `blt_cpu_denied`: `blt_deny_count`
  := `blt_deny_count` + 1, else `blt_deny_count` := 0; then
  `blt_cpu_denied` := 0. If BLTPRI = 0 and `blt_deny_count` ≥ 3: the
  blitter DOES NOT CLAIM this slot (the released cycle), executes no
  step, and `blt_deny_count` := 0. Otherwise it proceeds to D6's open
  test and claim. With no blit running the tick clears both scalars.

Result under continuous contention with BLTPRI = 0: the blitter holds
three consecutive CPU-eligible slots the CPU asked for, then yields the
fourth — the 68000 obtains one access per four even CCKs, every odd
slot still going to the blitter. With BLTPRI = 1 it never yields
(node002F). The denial is counted whoever caused it (Copper or
bitplanes included): "the 68000 is unsatisfied" is a statement about
the CPU, and the release is the blitter's response to it. Convention
C-BL2 is thereby refined from the record's form to: the count is over
consecutive CPU-eligible slots at which a pending CPU access was
refused; a CPU that has no pending access resets it. Trigger: a
hardware trace of CPU throughput against a nasty-off blit.

### D8 — Status and interrupts: BBUSY, BZERO, BLIT, the Copper's BFD

- **DMACONR** (offset $002) composes `dmacon | (blt_busy << 14) |
  (blt_zero << 13)`. Interpretation I-7 (ADR-0025 D3: both bits 0
  "while no blitter exists") retires; the write-path mask
  `AM_CHIPSET_DMACON_MASK` is unchanged — bits 14/13 are still not
  storage, they are the blitter's scalars read at composition time.
- **BBUSY** = `blt_busy`: set at the BLTSIZE write (D2), cleared in the
  end-instant CCK (D5). The manual's double-`btst` wait idiom
  (node0123: "The first 'test' of the blitter done bit may not return
  the correct result, but the second will") is Gate 4's probe of the
  set instant (D11).
- **BZERO** = `blt_zero`: set to 1 at the BLTSIZE write, cleared by
  the first non-zero destination word (D3 step 7). The manual says the
  bit "is only valid after the blitter has completed" (node0126); the
  model's in-progress value is the running result, a deterministic
  rendering of a read the source calls invalid.
- **INTREQ bit 6 BLIT** ("Blitter finished", level 3 — node0036,
  F-BL9): set in the end-instant CCK through the existing latch
  (`chipset->intreq |= AM_CHIPSET_INT_BLIT`, R0407's pattern — the
  disk's DSKBLK and the UART's TBE do exactly this); cleared only by a
  program's INTREQ write. `derive_ipl` already presents level 3.
  `AM_CHIPSET_INT_BLIT` ($0040) is added to the header's INT set.
- **Copper WAIT and BFD** (IR2 bit 15; node005A: "not part of the beam
  counter comparison mask"): while `cop_state` = WAITING the condition
  becomes `cop_condition_met(...) && (BFD || !blt_busy)`; ADR-0027's
  "no effect this release" note retires. **SKIP ignores BFD** (C-BL7,
  node0059 lists the bit but gives no SKIP semantics; trigger: a source
  defining SKIP-with-BFD). The blitter-finished test reads `blt_busy`
  as of the current CCK — `cop_tick` runs before `blt_tick`, so a blit
  that ends in CCK c releases a waiting Copper in c+1 (a one-CCK
  ordering consequence, recorded, not tuned).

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
| C-BL1 | **every blit step, idle included, holds one obtained slot** (D5; reversed from the record's draft) | hardware trace showing the CPU inside a blit's idle slots with BLTPRI = 1 |
| C-BL2 | nasty-off = three consecutive refused CPU-eligible slots, then one released even slot (D7) | CPU-throughput trace against a nasty-off blit |
| C-BL3 | LINE = 4 slots per pixel, `[C][-][-][D]`, no flush (D5) | bus trace of a line blit |
| C-BL4 | Bresenham at 2× scale; SIGN recomputed from BLTAPTL; tie (acc = 0) steps the minor axis; program's initial SIGN honoured for pixel 0 only (D4) | hardware pixel dump of a zero-term line, or of an inconsistent-SIGN program |
| C-BL5 | texture bit for pixel k = bit 0 of the load-rotated B value rotated left k times = written-word bit (BSH − k) mod 16, replicated across the B word (D4) | a program whose line LF reads B outside the pixel position, with a hardware dump |
| C-BL6 | writes during a blit land immediately; BLTSIZE restarts (D2) | any source defining the "undefined" case |
| C-BL7 | SKIP ignores BFD (D8) | a source defining SKIP-with-BFD |
| C-BL8 | reset: all blitter state 0 (D1) | a source stating a non-zero reset value |
| C-BL9 | subsumed by D5's template (USE = 0 channels cost the template's idle slots, never fetch) | as C-BL11 |
| C-BL10 | CPU reads of write-only blitter registers → window placeholder (D2) | the placeholder's own owner (display milestone) |
| C-BL11 | immediate flush: the pending D is written in the first slot after the last word's cycle (D5) | hardware trace of a blit tail (rows 9/B/D's "- D" form would confirm the outliers instead) |
| C-BL12 | BLTEN/DMAEN cleared mid-blit PAUSES the blit; BBUSY stays set (D5) | a source or trace showing abort or completion instead |
| C-BL13 | immediate A/B data is shifted at LOAD as a ROTATION (both shifter halves = the written word) by the count then in force — the sourced half (node012D, node011F); the conventional halves: rotation rather than zero fill, loads leave the old-word registers alone, and the per-word masks apply to the loaded A value at use time (D3 steps 0-1) | a hardware result for immediate A ≠ single-bit with a non-zero ASH (rotation vs zero fill), or for a load between words of a running blit |
| C-BL14 | no A or B memory access in LINE mode, whatever USEA/USEB (D4) | bus trace of a line blit |
| C-BL15 | fill: IFE wins when both IFE and EFE are set; the mechanism runs in ascending mode too (D3) | a source defining either |
| C-BL16 | LINE: w field not consulted, h = pixel count (D4) | a program relying on w ≠ 2 in LINE mode |
| C-BL17 | disabled-channel pointers never move; a DMA fetch overwrites the channel's presented value `blt_val[x]` (D3, D1) | a source stating otherwise |
| C-BL18 | first step in the first tick after the BLTSIZE write's CCK (D5) | a hardware trace of the start instant |

The live register (`CUSTOM_CHIPSET_MILESTONE_STATE.md`) carries each
row with these owners and triggers at Gate 5, per the project's
residual rule.

### D11 — Gate 3 constraints and Gate 4 obligations

Gate 3 (Opus, `gate-new-mechanism-implementation`) implements exactly
D1–D8 with these Smallest-Correct-Change bounds: `am_bus.c` changes are
(i) the third predicate test in `cpu_slot_is_eligible` and (ii) the
setter call in the `steal_wait++` branch — nothing else; `bpl_tick`
and `cop_tick` are untouched except the WAIT condition in D8;
`dsk_tick`/`aud_tick`/`spr_tick` gain only the `dma_slot_taken` write;
the R0425 prefetch path is untouched (its fetches are ARBITRATED cycles
and are refused by the new predicate like any other).

Gate 4 acceptance, in the project's white-box style (tests read the
chipset struct's scalars and step the machine by colour clocks):

1. **The three listings as programs**, assembled by hand into memory
   and run on the machine: clearmem.asm (chained blits, pointer
   continuation across BLTSIZE writes — node0020's "last data address
   plus increment and modulo"), simpleline.asm in at least one octant
   per SUD/AUL/SUL combination (eight lines; endpoints exact, one
   pixel per major step, Bresenham geometry), rotatebits.asm (the
   16-word transposition: word k bit d1 = raster bit 15−k, for two
   values of d1 — the texture direction is only right if both pass).
2. **Table 6-2**: for each of the 16 USE combinations a 3-word × 2-row
   blit, the `blt_step_kind` sequence asserted CCK by CCK against the
   template and the flush; the tick formula's total against `t = n × H
   × W / 7.16` for one large blit (within the flush's one slot).
3. **Fill**: node0122's four worked words reproduced bit-exactly in
   DESC mode; one multi-word row showing the carry chain.
4. **Status**: BBUSY set in the BLTSIZE write's CCK (the double-`btst`
   idiom passes), cleared in the end-instant CCK; BZERO on a zero and a
   non-zero result; BLIT in INTREQ at the end instant and the level-3
   IPL presented; a Copper WAIT with BFD = 0 released one CCK after the
   blit ends, with BFD = 1 not held.
5. **Contention**: a CPU loop with the bus trace on, against (a)
   BLTPRI = 1 — every even slot of the blit's span in `steal_wait`,
   the CPU access lands after the blit; (b) BLTPRI = 0 — the
   one-in-four pattern of D7; (c) an odd slot taken by a sprite fetch
   (`dma_slot_taken`) — the blit delayed one CCK, the sprite fetch
   untouched; (d) display DMA on — bitplane slots skipped by the
   blitter, the total blit time lengthened by exactly the claimed
   count.
6. **C-15 invariance**: the full existing suite green with no blit ever
   started — every pre-R0426 bus trace and timing test unchanged
   byte-for-byte (the request-scalar decision must be invisible
   without a blit).
7. **Structural**: `blt_tick` is the last engine call in
   `am_chipset_tick` (a grep-level check, like `check_bus_discipline.sh`'s
   others); `blt_claimed` is assigned in exactly two places (clear,
   set); reset of every D1 scalar to 0.

## Alternatives considered and rejected

- **Idle slots leave the bus open (the record's C-BL1).** Rejected on
  node002F and node012B (D5). It would also make a blit's duration
  depend on the CPU's instruction mix in a way no source describes.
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
- **Zero-filled shift of immediate data at load** (the shifter with a
  zero old half, as for a blit's first DMA word). Rejected because it
  destroys rotatebits.asm: BLTBDAT loaded with BSH = 15 would keep one
  bit of the raster word, and rows 1-15 of the transposition would be
  empty. The load must keep all sixteen bits, which the two-halves
  rotation does; the same rule is then used for A for uniformity, and
  that half is C-BL13's trigger.
- **Shifting immediate data at USE time** (this ADR's first draft).
  Contradicts two primary statements (node012D, node011F) the Gate 0
  record already quotes; withdrawn before Gate 2.
- **The `[- D]` flush form (rows 9/B/D).** Rejected in favour of the
  formula's price and row F; recorded as outliers, C-BL11's trigger.
- **A per-engine "slot in use" flag instead of one `dma_slot_taken`
  scalar.** Three flags read by one consumer versus one scalar written
  by three producers — the scalar is fewer states, and the producers
  already run before the consumer by the existing order.
- **Counting the CPU's denials inside the chipset by inspecting the
  CPU.** The chipset has no view of a pending CPU access; only the bus
  knows one was refused. The setter is the one arrow that carries that
  fact, in the direction the pull model already flows (bus asks
  chipset; here the bus tells it one bit).
- **Making BLTDDAT ($000) readable (joining CC-27).** node001C forbids
  it: "cannot be read by the micro".
- **Deriving a blitter reset value from Kickstart's initialisation.**
  Software initialisation is not a hardware reset value (§6.4).

## Consequences

- `am_chipset_t` grows by the D1 scalars; `am_chipset_tick` gains
  `blt_tick` last and a head clear of `dma_slot_taken`; three engines
  gain one write each; `am_bus.c` gains one predicate test and one
  setter call; the custom decode gains 22 WRITE registers and one INT
  bit. No new files outside the release folder are required beyond
  the header/source pair already carrying every engine.
- **`steal_wait`'s meaning widens in practice, not in definition**: it
  now also counts blitter denials. Existing traces are unaffected
  (C-15); new traces of blitting programs will show it. Per-thief
  attribution stays deferred (D9).
- **I-7 retires; ADR-0025 D3's DMACONR composition changes** from
  `dmacon | 0` to `dmacon | BBUSY<<14 | BZERO<<13`. ADR-0025 is
  annotated in place.
- **ADR-0027's BFD note retires**; ADR-0027 annotated in place.
- **ADR-0028 D4/C-15 discharged** (D6); ADR-0028 annotated in place;
  the no-`spr_claimed` header comment reworded.
- **ADR-0031 D9: two licensed writers** in one translation unit;
  ADR-0031 annotated; check (4)'s PASS text and the disk comment
  reworded — the check's logic is unchanged.
- Programs that poll DMACONR for BBUSY, wait on the Copper with BFD =
  0, or take the BLIT interrupt now see the blitter's real progress;
  Kickstart 1.3's own use of the blitter (graphics.library) becomes
  possible to run when the Historical Boot milestone reaches it.
- The Gate 0 record's C-BL1 is annotated (not rewritten) with the
  reversal and its two supporting statements.

## Future implications

- Every timing convention (C-BL1, 2, 3, 11, 14, 18) has the same
  trigger: a hardware or Visual-derived bus trace of a blit. When that
  oracle exists, one release re-derives all six together.
- The display milestone's placeholder owner decides C-BL10 (register
  read-back) for the whole window; the blitter registers follow it.
- A future per-thief `steal_wait` attribution (bitplane / Copper /
  blitter) is a record-size decision (ADR-0026's "no reserve left"),
  to be made when a consumer needs it, not before.
- ECS (BLTSIZV/BLTSIZH, BLTCON0L, DOFF, 5-bit pointers) is a Roadmap
  revision away; D2 leaves those offsets on the placeholder so the
  extension is additive.
