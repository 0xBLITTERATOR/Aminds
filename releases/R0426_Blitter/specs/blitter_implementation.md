# R0426 — Blitter: technical specification (Gate 3)

**Status:** Gate 3 specification, written before implementation
(Manifest §4.1, §5.1). **Authority:** Manifest → `R0426_Blitter.md` →
**ADR-0036 (RATIFIED 2026-09-02)** → the acceptance tests → the code
(§11.1). *This document takes NO decisions.* Every section restates the
ADR decision it implements, by D-number, and adds only the code-level
rendering of it — names, order of statements, and the places where the
ADR's own text needed a reading to compile at all (each of those is
marked **[READING]** and is repeated in
`docs/gate3_implementation_notes.md` as an open item for Gate 4).

**Model in force:** the subagent's own frontmatter
(`.claude/agents/gate-new-mechanism-implementation.md`, `model: opus`) —
the Gate Model Policy's rule-13 escalation, decided once at Gate 0. No
model pin exists in `/home/francesco/projects/Aminds/.claude/settings.json`
(a `permissions` block only); `~/.claude/settings.json` carries
`"model": "opus"`. **No `effortLevel` key exists in either file**, so the
effort actually applied cannot be observed from here and is recorded as
unobserved rather than assumed (§7.2). No fallback observed.

---

## S-0 — Scope of the change, by file

Exactly ADR-0036 D11's bounds. Nothing else in `src/` changes.

| file | change |
|---|---|
| `include/aminds/am_chipset.h` | the D1 scalars; the 20 decode selects; `AM_CHIPSET_INT_BLIT`, `AM_CHIPSET_DMACON_BLTEN`, `AM_CHIPSET_DMACON_BLTPRI`; `AM_CHIPSET_BLT_STEP_*`; `am_chipset_blitter_claims`, `am_chipset_note_cpu_denied`; the no-`spr_claimed` comment reworded (D6) |
| `src/machine/am_chipset.c` | the D2 decode rows and write cases; `blt_tick` (D3–D7) called LAST in `am_chipset_tick`; the head clear of `dma_slot_taken` and one set each in `dsk_tick`, `aud_service` (aud_tick's transfer point — see S-7.2) and `spr_tick`; the in-tick `if (changed) derive_ipl` block moved to the tail after `blt_tick`, fed `&changed` (D8); DMACONR's composition (D8); the WAIT condition in `cop_tick` and the SKIP condition plus the retiring BFD note in `cop_execute` (D8); the reset lines; the disk "only call" comment; the stale sprite slot-map prose |
| `src/machine/am_bus.c` | (i) the third predicate test in `cpu_slot_is_eligible`, (ii) the `am_chipset_note_cpu_denied` call in the `steal_wait++` branch. Nothing else |
| `src/hal/rpi4/main.c`, `src/hal/rpi4/mmu.h` | the `sizeof(am_machine_t)` figure, which the D1 scalars change. **Not in D11's list**; a `_Static_assert` that must move or the cross build fails. Recorded as a deviation in the notes |
| `tests/check_bus_discipline.sh` | check (4)'s PASS message only; its logic is unchanged |
| `docs/adr/0023, 0025, 0027, 0028, 0031` | short dated annotations in place, never rewrites |
| `CMakeLists.txt`, `tests/machine/test_blitter.c`, `tests/check_blitter_structure.sh` | the new acceptance suite and the D11.7 structural check |

---

## S-1 — State (implements D1)

Twenty-eight scalar fields in `am_chipset_t`, every one reset to 0 on
its own line in `am_chipset_reset` (the block-comment rule the bitplane,
Copper, sprite and audio blocks all state: reset may not `memset`, and
one omission is a non-deterministic machine after a RESET instruction).
No pointer, no allocation; the existing cross-instance `memcmp`
determinism suites therefore cover all of them for nothing.

```
uint16_t blt_con0, blt_con1;          /* BLTCON0/1 as written; con1's SIGN mutates in LINE (D4) */
uint16_t blt_afwm, blt_alwm;          /* first/last word masks */
uint32_t blt_pt[4];                   /* A,B,C,D — masked AM_CHIPSET_BPL_PT_MASK after every write/advance */
uint16_t blt_mod[4];                  /* A,B,C,D modulos as written */
uint16_t blt_adat, blt_bdat, blt_cdat;/* the three DATA registers, as written or as fetched */
uint16_t blt_a_hold, blt_b_hold;      /* the PRESENTED A and B (shifter outputs) */
uint16_t blt_a_old, blt_b_old;        /* the previous word, the shifter's second input */
uint16_t blt_d_hold;                  /* the one-word destination pipeline */
uint32_t blt_d_addr;
uint8_t  blt_d_pending;
uint8_t  blt_fill_carry;
uint16_t blt_width, blt_height;       /* decoded at the BLTSIZE write */
uint16_t blt_word, blt_row;           /* AREA: word/row; LINE: blt_row = pixel index k */
uint8_t  blt_seq[5];                  /* this word's slot sequence; 5 = N<=4 plus the flush */
uint8_t  blt_seq_len, blt_seq_pos;
uint8_t  blt_line_dot_done;           /* ONEDOT */
uint8_t  blt_busy, blt_zero;          /* BBUSY, BZERO */
uint8_t  blt_claimed;                 /* THIS colour clock's request scalar */
uint8_t  blt_step_kind;               /* AM_CHIPSET_BLT_STEP_*, written every tick */
uint8_t  blt_cpu_denied, blt_deny_count;   /* the BLS* monitor (D7) */
uint8_t  dma_slot_taken;              /* NOT a blitter scalar — owner am_chipset_tick (D6) */
```

Index order of `blt_pt` and `blt_mod` is **A, B, C, D = 0,1,2,3**, which
is NOT the register map's order ($048 C, $04C B, $050 A, $054 D — F-BL1);
the decode rows do the crossing, once, and D2's table states it.

`AM_CHIPSET_BLT_STEP_NONE/A/B/C/D/IDLE` = 0..5. `NONE` is "this colour
clock the blitter executed nothing" (no blit, paused, denied, or
released); `IDLE` is "an obtained slot on which the template has no
transfer" — the two are different facts and D11.2 needs both.

---

## S-2 — Register decode (implements D2)

Twenty new `CLASS_WRITE` rows, selects 131..150, in the table's own
explicit-row idiom (C-14: one spelling of the register map).

| offset | select | write effect |
|---|---|---|
| $040 | BLTCON0 | `blt_con0 = value` |
| $042 | BLTCON1 | `blt_con1 = value` |
| $044/$046 | BLTAFWM/BLTALWM | `blt_afwm` / `blt_alwm` |
| $048/$04A | BLTCPTH/L | `blt_pt[2]` high 3 / low 15, composed and masked |
| $04C/$04E | BLTBPTH/L | `blt_pt[1]` |
| $050/$052 | BLTAPTH/L | `blt_pt[0]` |
| $054/$056 | BLTDPTH/L | `blt_pt[3]` |
| $058 | BLTSIZE | S-2.1 |
| $060/$062/$064/$066 | BLTCMOD/BMOD/AMOD/DMOD | `blt_mod[2]`/`[1]`/`[0]`/`[3]` |
| $070 | BLTCDAT | `blt_cdat = value` (C has no shifter) |
| $072 | BLTBDAT | `blt_bdat = value`; `blt_b_hold = rot(value, BSH)` |
| $074 | BLTADAT | `blt_adat = value`; `blt_a_hold = rot(value, ASH)` |

Pointer composition is BPLxPT's exact shape, reused not re-spelled:
`PTH` supplies bits 18:16 (`(value & 7) << 16`), `PTL` bits 15:1
(`value & 0xFFFE`), and the whole is masked with
`AM_CHIPSET_BPL_PT_MASK` ($0007FFFE) after **every** write.

`rot(v, n)` is D3 step 0's load-time rotation: both halves of the 32-bit
shifter hold the written word, rotated RIGHT by the count in force at
the write, LEFT when BLTCON1's DESC (bit 1) is set at that moment and
LINE (bit 0) is clear. With LINE = 1 that bit is SING and the rotation is
always rightward (D3 step 0's own sentence), which is what D4 needs.

$05A/$05C/$05E (ECS) and $000 (BLTDDAT) are **unchanged**: no rows are
added, so they keep the window's accept-and-discard placeholder. Reads of
every write-only blitter register stay the placeholder (C-BL10): no READ
rows are added either.

### S-2.1 — the BLTSIZE write

```
w = value & 0x3F;          if (w == 0) w = 64;      /* F-BL4 */
h = (value >> 6) & 0x3FF;  if (h == 0) h = 1024;
blt_width = w; blt_height = h;
blt_word = 0; blt_row = 0;
blt_a_old = 0; blt_b_old = 0;                        /* node011F: zeros shifted in */
blt_d_pending = 0; blt_line_dot_done = 0;
blt_busy = 1; blt_zero = 1; blt_deny_count = 0;
build the first slot sequence (S-4), blt_seq_pos = 0;
```

BBUSY is set AT THE WRITE (Fat Agnus, node0123). A BLTSIZE write while
BBUSY = 1 runs the identical path — the restart of C-BL6. Writes to any
other blitter register while BBUSY = 1 land immediately in the named
scalar (C-BL6) because the write cases are unconditional.

---

## S-3 — The AREA datapath (implements D3)

One C function, `blt_area_word`, evaluated ONCE per word of the blit, at
the instant S-4.3 fixes. Field extraction, spelled once:

```
ASH  = (blt_con0 >> 12) & 15        BSH  = (blt_con1 >> 12) & 15
USEA = blt_con0 & 0x0800   USEB = 0x0400   USEC = 0x0200   USED = 0x0100
LF   = blt_con0 & 0x00FF
EFE  = blt_con1 & 0x0010   IFE = 0x0008   FCI = 0x0004   DESC = 0x0002   LINE = 0x0001
```
(F-BL2; FCI is bit 2 by node001A's register map, over node0122's prose.)

Steps, in D3's own order:

1. **A input.** `a_src = blt_adat` (freshly fetched at the word's A slot
   when USEA, the constant otherwise — D3's finding: A is re-derived per
   word whether or not USEA). `if (w == 0) a_src &= blt_afwm;`
   `if (w == W-1) a_src &= blt_alwm;` — both when W = 1; masks BEFORE the
   shifter (Figure 6-13). `blt_adat` itself is not modified.
2. **A shift.** ascending `a = (uint16)(((blt_a_old << 16) | a_src) >> ASH)`;
   descending `a = (uint16)((((a_src << 16) | blt_a_old) << ASH) >> 16)`.
   Then `blt_a_old = a_src` (the MASKED word — Figure 6-13's mask-OR
   output feeds "A old") and `blt_a_hold = a`.
3. **B.** With USEB: `blt_bdat` was fetched at the word's B slot; the same
   two forms with BSH and `blt_b_old`; then `blt_b_old = blt_bdat`,
   `blt_b_hold = b`. Without USEB: `b = blt_b_hold` as the load left it.
4. **C.** `c = blt_cdat` either way (fetched at the C slot when USEC).
5. **Minterm.** `d` = OR over set LF bits of the eight products, bit 7 =
   ABC … bit 0 = ~A~B~C, bitwise over 16 bits.
6. **Fill** when EFE or IFE: at `w == 0` of every row `blt_fill_carry = FCI ? 1 : 0`;
   then for `i = 0..15`: `in = (d >> i) & 1; out = IFE ? (in | carry) : (in ^ carry);
   carry ^= in;` and `d` bit i becomes `out`. IFE wins when both are set
   (C-BL15). The mechanism runs whatever DESC is (C-BL15's other half).
7. **Zero detect.** `if (d != 0) blt_zero = 0;` — on the FILL OUTPUT, on
   every word, whether or not USED (node0126).
8. **Destination.** `if (USED) { blt_d_hold = d; blt_d_addr = blt_pt[3];
   blt_d_pending = 1; }` — the WRITE happens in a later slot (S-4).
9. **Pointer advance**, for each channel whose USE bit is set:
   `delta = DESC ? -2 : +2`, plus at `w == W-1` `DESC ? -mod : +mod`,
   where `mod = (int16)(blt_mod[ch] & 0xFFFE)` sign-extended (bit 0
   ignored, F-BL5); then masked with `AM_CHIPSET_BPL_PT_MASK`. A disabled
   channel's pointer does not move (C-BL17). D's pointer advances HERE,
   in step 9, so node0020's "last data address plus increment and modulo"
   holds whatever the flush timing.

Counters (step 10) are S-4's, because they are the cycle engine's.

---

## S-4 — The cycle engine (implements D5)

### S-4.1 the per-word template

`N = 2 + (USEB ? 1 : 0) + ((USEC && USED) ? 1 : 0)`, and the sequence is
`[A if USEA][B if USEB][C if USEC][D if USED]` padded with `IDLE` to
length N. Maximum 4; `blt_seq[5]` holds one more for the flush.

### S-4.2 what each slot does

| entry | action |
|---|---|
| A | `am_memory_storage_read16(storage, blt_pt[0], &blt_adat)` |
| B | … `blt_pt[1] → blt_bdat` |
| C | … `blt_pt[2] → blt_cdat` |
| D | if `blt_d_pending`: `am_memory_storage_write16(storage, blt_d_addr, blt_d_hold)`, `blt_d_pending = 0` |
| IDLE | nothing |

Every one of them, IDLE included, requires and holds ONE obtained slot
(C-BL1, reversed from the Gate 0 draft). `blt_step_kind` records which.

### S-4.3 **[READING]** when the datapath runs inside the word's cycle

D5's C3 paragraph fixes the *behaviour* — the D-slot writes the previous
word's result when any source is enabled, and this word's result when
none is — but its two sentences cannot both be read literally: "the
datapath runs in the word's last fetch slot" puts step 8 BEFORE the
D-slot for USE codes where D follows the last fetch (F, 9, B, D, 3, 5, 7,
1), while "steps 1-8 … are evaluated AFTER word w's D-slot has written
the pending value from word w−1" puts it after. The behaviour clause is
the one that reproduces Table 6-2's row F (`A0 B0 C0 -` then `A1 B1 C1
D0`), so it governs, and the rendering with the least invented state is:

> **The word's datapath (S-3 steps 1-9) is evaluated at the END of the
> word's cycle — after the LAST slot of the sequence has performed its
> own action — except when NO source channel is enabled (USEA = USEB =
> USEC = 0), in which case it is evaluated in the D-slot BEFORE that
> slot's write**, which is what makes row 1's `D0 - D1 - D2` the model's
> answer as D5 states.

No new state is needed for either case: "last slot of the sequence" is
`blt_seq_pos == blt_seq_len - 1`, and "no source" is a test on `blt_con0`.

### S-4.4 counters, flush and the end instant

After the last slot of a word's cycle:

```
blt_word++;
if (blt_word == blt_width) { blt_word = 0; blt_row++; }
if (blt_row == blt_height) {
    if (blt_d_pending) { blt_seq = [D]; blt_seq_len = 1; blt_seq_pos = 0; }  /* the flush */
    else               { finish now; }
} else { build the next word's sequence; blt_seq_pos = 0; }
```

`blt_row == blt_height` (never reset until the next BLTSIZE) is the
terminal marker, so the flush needs no extra scalar: a completed slot
with `blt_row >= blt_height` is the flush's own end and finishes the
blit. The template holds N slots for EVERY word, the last included
(C-BL19); the flush is ONE slot, immediately (C-BL11).

**Finish** = in the CCK of that last executed step: `blt_busy = 0`,
`intreq |= AM_CHIPSET_INT_BLIT`, `*changed = 1` — and the tail
`derive_ipl` presents level 3 in the SAME CCK (D8, and S-7.1's move is
what makes it so).

### S-4.5 LINE mode

Four slots per pixel: `[C-fetch if USEC else IDLE] [IDLE] [IDLE]
[D if USED else IDLE]` (C-BL3). No flush. A and B never touch memory
whatever USEA/USEB say (C-BL14). The pixel's whole evaluation (S-5) runs
at the FOURTH slot, so the pixel's own write is in its own cycle. After
the fourth slot `blt_row++` (the pixel index k); at `blt_row ==
blt_height` the blit finishes in that same CCK.

### S-4.6 the gate and the start instant

`blt_tick` executes steps only while DMACON has DMAEN **and** BLTEN;
otherwise the blit is PAUSED — no claim, no step, BBUSY unchanged
(C-BL12). The first step executes in the first `blt_tick` after the
BLTSIZE write lands: the NEXT colour clock for a CPU write, the SAME
colour clock for a Copper MOVE, because `cop_execute` dispatches the
MOVE inside `cop_tick`, which S-7.1 places before `blt_tick` (C-BL18).
This is a consequence of the tick order, not a coded special case.

---

## S-5 — The LINE datapath (implements D4)

Field names change (F-BL3): `START = (blt_con0 >> 12) & 15`,
`TEXTURE = (blt_con1 >> 12) & 15` (consumed only at the BLTBDAT load),
`SIGN = blt_con1 & 0x0040`, `SUD = 0x0010`, `SUL = 0x0008`,
`AUL = 0x0004`, `SING = 0x0002` (ONEDOT), `LINE = 0x0001`.

Per pixel k, at the pixel's fourth slot, in this order:

1. `a = blt_a_hold & blt_afwm & blt_alwm` — the load-shifted A value
   (`ror16($8000, START) = $8000 >> START`, the pixel's bit; START = x1 & 15
   and pixel n is bit 15 − n).
2. `t = blt_b_hold & 1`; the B word presented to the minterm is
   `t ? 0xFFFF : 0x0000` (C-BL5: the single texture bit replicated).
3. `c = blt_cdat` (fetched at slot 1 when USEC).
4. `d = LF(a, B, c)`; `if (d != 0) blt_zero = 0`.
5. `if (USED && !(SING && blt_line_dot_done))`:
   `am_memory_storage_write16(storage, blt_pt[3], d)`, `blt_line_dot_done = 1`.
   ONEDOT suppresses the WRITE, not the slot and not the pixel.
6. Advance, after the pixel, so pixel 0 is (x1,y1) exactly:
   - `if (!SIGN) { minor step; acc += BLTAMOD; } else { acc += BLTBMOD; }`
   - major step always;
   - `SIGN := ((int16)(blt_pt[0] & 0xFFFF)) < 0`, written back into
     `blt_con1` bit 6 (the register is write-only, so the mutation has no
     register-read observable);
   - a HORIZONTAL step (major if SUD, minor if not) moves the pixel bit:
     rightward `blt_a_hold >>= 1`, and if that leaves 0 then
     `blt_a_hold = 0x8000` and +2 to `blt_pt[2]` and `blt_pt[3]`;
     leftward `blt_a_hold = (blt_a_hold << 1) & 0xFFFF`, and if 0 then
     `0x0001` and −2. A VERTICAL step adds ±`blt_mod[2]` to `blt_pt[2]`
     and ±`blt_mod[3]` to `blt_pt[3]` (sign-extended, bit 0 cleared) and
     clears `blt_line_dot_done`. All pointers masked.
   - `blt_b_hold = rol16(blt_b_hold, 1)` — ONEDOT-suppressed pixels
     included.

Octant decoding (F-BL3): SUD = 1 iff the major axis is horizontal; AUL =
1 iff the major step is negative; SUL = 1 iff the minor step is negative.
So: major direction = SUD ? (AUL ? left : right) : (AUL ? up : down);
minor direction = SUD ? (SUL ? up : down) : (SUL ? left : right).

`acc` is `blt_pt[0]`'s low 16 bits; the addition is performed on the
whole masked pointer (`blt_pt[0] = (blt_pt[0] + sext(mod)) & PT_MASK`),
which is mod-2^16 exact on the low word and, for the documented setup,
loses nothing to the mask (D1's own note, hung on C-BL4). Tie rule:
SIGN = 0 for acc = 0, so a zero error term takes the minor step.

The `w` field is not consulted in LINE mode (C-BL16); the pixel count is
`blt_height`.

---

## S-6 — Slot model, nasty and the bus (implements D6, D7)

### S-6.1 `blt_tick`, in order

```
blt_claimed = 0; blt_step_kind = NONE;                 /* every CCK */
if (!blt_busy) { blt_cpu_denied = 0; blt_deny_count = 0; return; }

eligible = AM_SLOT_CPU_ELIGIBLE(timing->hpos);
if (eligible) {                                        /* D7, C4: eligible CCKs ONLY */
    if (blt_cpu_denied) { if (blt_deny_count < 3) blt_deny_count++; }
    else                  blt_deny_count = 0;
    blt_cpu_denied = 0;
    if (!(dmacon & BLTPRI) && blt_deny_count >= 3) { blt_deny_count = 0; release = 1; }
}
if ((dmacon & (DMAEN|BLTEN)) != (DMAEN|BLTEN)) return;  /* PAUSED, C-BL12 */
if (release) return;                                    /* the released cycle, D7 */

if (slot_class(hpos) == REFRESH) return;                /* rule 1 */
if (dma_slot_taken) return;                             /* rule 2 */
if (bpl_claimed || cop_claimed) return;                 /* rule 3 */
if (storage == NULL) return;                            /* the bench posture */

blt_claimed = 1;
execute exactly one step (S-4 / S-5);
```

**[READING]** three points the ADR does not spell and the code must:

- **the count saturates at 3.** D7 defines the monitor but not an upper
  bound, and with BLTPRI = 1 an unbounded `uint8_t` wraps at 255, which
  would make the yield instant after a mid-blit BLTPRI clear depend on an
  arbitrary wrap phase (§7.2 — a constant nobody could trace). Saturating
  at the threshold makes "clear BLTPRI during a long denial" yield at the
  next eligible CCK, which is the only reading with no invented number.
- **the monitor runs while the gate is shut.** D5's pause is written
  about *steps*; D7's monitor is written about *CPU-eligible CCKs*.
  Running the monitor regardless keeps the flag from surviving a pause as
  stale state, and claims nothing either way.
- **a NULL storage view claims nothing and steps nothing** — `bpl_tick`'s
  and `cop_tick`'s own bench posture, applied again. The blit stalls and
  BBUSY holds.

### S-6.2 `dma_slot_taken`

Cleared at the head of `am_chipset_tick`; set at the point each
fixed-slot engine actually transfers. The producers' slot ranges are
disjoint on the R0395 grid (disk $07–$0B, audio $0D–$13, sprites
$15–$33), so at most one can set it per colour clock (D6's B7a
invariant).

**[READING] / deviation.** D11.7 names `dsk_tick`, `aud_tick` and
`spr_tick`. Audio's transfer point is `aud_service`, the function
`aud_tick` calls to perform the slot transfer; the set goes THERE rather
than in `aud_tick`, because the alternative is to change `aud_service`'s
signature to return a fact the caller only needs for a grep. Sprites have
two fetch sites in two branches, and a single assignment covers both
exactly: placed after the WAIT_VSTART block, where every remaining path
fetches if and only if `can_fetch`. So the writer set is FOUR
assignments — `am_chipset_tick` (clear), `dsk_tick`, `aud_service`,
`spr_tick` — and the structural check names those four functions.

### S-6.3 the bus (D6, D7)

`cpu_slot_is_eligible` gains, AFTER the Copper's test:
`return !am_chipset_blitter_claims(bus->chipset);` — the priority order
display → Copper → blitter → 68000 expressed by test order, one inline
scalar read on the hottest path.

The `steal_wait++` branch gains one call,
`am_chipset_note_cpu_denied(bus->chipset)`, which sets
`blt_cpu_denied = 1`. That is the release's one inversion of ADR-0015's
arrow (D7 argues it as one). The `waits++` branch is untouched: an
odd-slot wait is the grid, not a refusal.

### S-6.4 engine order (D6, and it is a CONSTRAINT)

`blt_tick` runs LAST in `am_chipset_tick`, after `spr_tick`, so every
claim and every `dma_slot_taken` write of this CCK precedes the open-slot
test. `tests/check_blitter_structure.sh` asserts it (D11.7).

---

## S-7 — Status, interrupts and the derivation point (implements D8)

### S-7.1 the derive block moves

The in-tick `if (changed) derive_ipl(chipset);` moves from inside the
CIA-edge block to the TAIL of `am_chipset_tick`, after `blt_tick`, and
`blt_tick` takes `&changed`. Still exactly one in-tick call, still after
the CIA streams and the edge sampling (ADR-0023 D3 unamended, annotated
in place). Behaviourally invisible: `chipset->ipl` is written only by
`derive_ipl` and read only by `am_chipset_ipl`, whose only non-test
caller is outside the tick. The three "BEFORE THE DERIVE BLOCK IS A
CONSTRAINT" rationales stay true — those engines still run before it.

### S-7.2 DMACONR

`am_chipset_custom_read`'s DMACONR case composes
`dmacon | (blt_busy << 14) | (blt_zero << 13)` at READ time.
`AM_CHIPSET_DMACON_MASK` ($07FF) is untouched: bits 14/13 are not
storage. With no blit both are 0, so the observable is byte-identical to
R0425's (C-15).

### S-7.3 BBUSY / BZERO / BLIT

BBUSY set at the BLTSIZE write, cleared in the end-instant CCK. BZERO set
to 1 at the write, cleared by the first non-zero destination word.
INTREQ bit 6 (`AM_CHIPSET_INT_BLIT` $0040, level 3 by
`k_intreq_bit_level`) latched in the end-instant CCK and presented in it.

### S-7.4 the Copper's BFD

`cop_tick`'s WAIT re-test becomes
`cop_condition_met(...) && (BFD || !blt_busy)`; `cop_execute`'s SKIP uses
the SAME expression (C-BL7, one rule). `BFD = cop_ir2 & 0x8000`. The
"no effect this release" note retires. `cop_tick` runs before `blt_tick`,
so a blit that ends in CCK c releases a waiting Copper in c+1.

---

## S-8 — Acceptance tests (Manifest §5.1, §5.5; ADR-0036 D11's seven obligations)

Host-side, white-box, in the project's `[PASS]`/`[FAIL]` style:
`tests/machine/test_blitter.c` (nine groups) and
`tests/check_blitter_structure.sh` (D11.7). Registered in `CMakeLists.txt`
as an executable, an `add_test`, and a `verify` COMMAND + DEPENDS entry,
following `test_disk_dma`'s registration exactly.

| D11 obligation | group | what it asserts |
|---|---|---|
| — | 1 | the 20 decode rows in both directions, the pointer composition and mask, the load-time rotation, the BLTSIZE decode (0 → 64 / 1024) |
| 2 | 2 | all 16 USE codes: the `blt_step_kind` sequence CCK by CCK for a 3-word × 2-row blit against the template, the full last word (C-BL19) and the flush (C-BL11); the `t = n·H·W/7.16` total exceeded by exactly one slot |
| — | 3 | AREA correctness: the minterm spot checks, DESC, the masks, Figure 6-4's two equivalent forms producing identical rows, immediate data on both channels, C-BL17's frozen pointers |
| 3 | 4 | fill: node0122's four worked words bit-exactly, and a multi-word carry chain |
| 4 | 5 | status: BBUSY at the write's own CCK and the double-`btst` idiom; BZERO both ways; BLIT + level 3 in the end-instant CCK; BFD on WAIT and on SKIP; both start instants |
| 5 | 6 | contention: BLTPRI = 1, BLTPRI = 0's one-in-four, a sprite-taken odd slot, display DMA |
| 1 | 7 | the three listings as programs (S-8.1) |
| 6 | 8 | C-15 invariance: a machine that never blits, ticked a whole frame with every engine live, byte-identical bus trace and chipset state to the pre-R0426 expectation, plus reset-to-zero of every D1 scalar |
| 7 | — | `tests/check_blitter_structure.sh`: engine order, the derive block's position, `blt_claimed`'s two assignment sites, `dma_slot_taken`'s four, and the reset lines |

### S-8.1 the three listings

D11.1 wants them run "as programs". The CPU decodes every instruction
the three listings use (`btst` static/memory, `ror.l`, `ror.w`, `swap`,
`exg`, `mulu.w`, `ext.l`, `moveq`, `asr.l`, `lsl.w`, `subq.w`, `neg.w`,
`bpl`/`bmi`/`bne`/`beq`, `tst`, `lea`, `bsr`/`rts`, `move.l` to a custom
register pair), so no substitution under the task's fallback clause is
needed and none is taken. The listings are assembled from the corpus text
verbatim, byte for byte, and the resulting words are embedded as literal
arrays in the test with the source in comments — the assembler is a
development aid, never a test dependency, because `verify` must run on a
clean checkout with no m68k toolchain (the `am68k_vectors` precedent).

`clearmem.asm` is run twice: once with the corpus footnote's `d1`
correction and once AS PRINTED, asserting what the model then does —
BLTSIZE = $0000, a 1024 × 64-word blit from the current D pointer
(attempt-2 C2) — with node0020's pointer-continuation property asserted
in both.

### S-8.2 Bare-Metal Target Validation — what this release will eventually need

Recorded, NOT performed (Francesco's alone, Manifest §5.5 and CLAUDE.md's
one named exception). R0426 is host-side only and its release document
says so. If a target step is ever opened for it, what it would have to
show is: (a) `am_machine_t`'s new size still outside link.ld's 16 KiB
stack (the `_Static_assert` pair, which the cross build evaluates and
`tools/check_rpi4_driver_syntax.sh` now evaluates on the host inside
`verify`); (b) a blit running under the RPi4 HAL producing the same chip
RAM as the host suite, on the same reset posture; (c) that the added
per-CCK cost of `blt_tick` and the third arbiter predicate does not move
the frame budget the timing milestone measured. None of that is done here.
