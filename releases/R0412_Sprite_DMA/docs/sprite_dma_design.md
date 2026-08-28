# Sprite DMA — Design Document (R0412, Gate 1)

**Status:** design for ADR-0028 **revision 3** (rev 1 FAILED Gate 2
on F-1/F-2/F-3 — the report is archived beside this file). Ground
truth: F-SP1…F-SP14.

## 1. State (per channel, ×8; every reset line explicit)

| field | type | reset | note |
|---|---|---|---|
| `spr_pt` | uint32 | 0 | bits 18:1, masked after every advance (F-SP7) |
| `spr_pos` | uint16 | 0 | SV7-0 in 15-8, SH8-1 in 7-0 (F-SP3) |
| `spr_ctl` | uint16 | 0 | EV7-0 in 15-8, ATT b7, SV8 b2, EV8 b1, SH0 b0 |
| `spr_data`, `spr_datb` | uint16 | 0 | holding registers (Denise consumes later) |
| `spr_armed` | uint8 | 0 | set by DATA write, cleared by CTL write (F-SP9) |
| `spr_state` | uint8 | FETCH_CONTROL (**pinned = 0**, CC-19) | FETCH_CONTROL / WAIT_VSTART / ACTIVE |

Derived, never stored: VSTART = (CTL b2)<<8 \| POS>>8; VSTOP =
(CTL b1)<<8 \| CTL>>8; HSTART = (POS&$FF)<<1 \| CTL b0 (stored for
Denise; unused by this engine).

## 2. Register decode delta (48 rows in the ONE table)

$120-$13E: SPRxPTH/PTL — composing pairs (BPLxPT's exact shape).
$140+8x/$142+8x/$144+8x/$146+8x: SPRxPOS / SPRxCTL / SPRxDATA /
SPRxDATB — direct-register stores with side effects **in the write
path itself**: CTL write → `spr_armed := 0`; DATA write →
`spr_armed := 1` (one dispatch for CPU, Copper, and the channel's
own writes — ADR D3). All W-only: reads → window placeholder.

## 3. The slot map (I-9 — F-1's repair, ONE spelling)

**Sprite n owns `slot A = $19 + 4*n` and `slot B = $1B + 4*n`,
n = 0..7** — ($19,$1B), ($1D,$1F), ($21,$23), ($25,$27), ($29,$2B),
($2D,$2F), ($31,$33), ($35,$37): exactly the sixteen odd positions
of `AM_SLOT_CLASS_SPRITE`. One accessor answers "does sprite n own
CCK c" from this arithmetic; no table. Slot A carries the line's
FIRST word (POS or DATA), slot B the SECOND (CTL or DATB). The
suite asserts all sixteen positions against `am_chipset_slot_class`
(group 2) so formula and frozen grid can never disagree silently.

## 4. The engine (`spr_tick`, after `bpl_tick` — a stated ordering constraint; `cop_tick`'s relative position free, even vs odd)

Gate `(dmacon & (DMAEN|SPREN)) == (DMAEN|SPREN)` — **evaluated at
each slot; shut gate = channel frozen entirely (no fetch, no
advance, no positional sequencing — C-17; distinct from denial,
which sequences).** **BEAM-DRIVEN (CC-20 rev 2):** comparisons are beam comparisons evaluated at the
channel's OWN slots; transitions bind to slot POSITIONS passing,
never to fetch success; a denied slot (`bpl_claimed`, F-BP12) or a
NULL storage view fetches nothing and advances no pointer, but the
positional sequencing proceeds. Per state, as (line, slot, action):

- **FETCH_CONTROL** — slot A: fetch → POS-write; slot B: fetch →
  CTL-write (disarm); `spr_pt += 2` masked per successful fetch;
  slot B's position passing → WAIT_VSTART.
- **WAIT_VSTART** — slot A only: `vpos == VSTART`? No → open slot.
  Yes → ACTIVE, and ACTIVE's slot-A action runs THIS line. VSTART
  below the beam never matches again this field (node00BD).
- **ACTIVE** — slot A: `vpos == VSTOP` first. True (includes
  zero-height VSTOP==VSTART, on the line the WAIT matched): slot
  A → POS-write, slot B → CTL-write, → WAIT_VSTART. False: slot
  A → DATA-write (arm), slot B → DATB-write.
- **Frame wrap — CC-21, two clauses (C-16):** (1) all channels →
  FETCH_CONTROL at the **vpos 0→1 boundary**; (2) no engine fetch
  on line 0 regardless of state — a channel still ACTIVE at the
  wrap (VSTOP ≥ 312, or VSTOP < VSTART) does not fetch on line 0;
  both clauses stated because they are NOT equivalent. Demonstrated
  against node02D2: its Copper list (no WAIT before the pointer
  MOVEs) rewrites all 16 pointer halves on line 0, the 18th MOVE
  completing at hpos $46 exactly; every channel's first control fetch is at
  its line-1 slots, from fresh pointers. Rejected rival (0,0):
  five of eight channels fetch stale pointers in that same listing,
  and the null sprite (VSTART=VSTOP=0) would match at line 0 and
  stream data all field — under CC-21 + slot-A evaluation it is
  safe twice over. Disclosed edge: VSTART equal to the
  control-fetch line cannot match (row).

**Worked check (the manual's spaceship):** control at line 1; WAIT
matches at line 109 slot A; data lines 109-113 (five pairs = the
structure's five); at line 114 the terminator pair → POS/CTL;
VSTART 0 ends the field. 2 + 10 + 2 = 14 fetches = the structure's
14 words.

## 5. Timing, derived and asserted

A channel uses at most 2 CCK per line, always the same two odd
positions (F-SP1/F-SP8's "only two DMA cycles per line"); a full
single-use sprite of height h costs 2 (control) + 2h (data) + 2
(terminator-as-control) fetches. Sprites never delay the CPU, the
Copper, or E-cycles — asserted (odd slots).

## 6. Acceptance suites (Gate 3 shape) — new `tests/machine/test_sprite_dma.c`

1. Registers: 48 selects decode; composing pointers; W-only reads →
   placeholder; CTL-write disarms / DATA-write arms from ALL three
   writers (CPU direct, Copper MOVE, DMA fetch).
2. Control fetch end-to-end: pointer → POS/CTL loaded from chip RAM
   at the channel's own two slots (slot positions asserted exactly:
   sprite 0 at $19/$1B … sprite 7 at $35/$37).
3. The manual's own spaceship (F-SP10): structure `$6D60,$7200` +
   5 descriptor pairs + `$0000,$0000` — VSTART=109, VSTOP=114
   asserted via fetch activity per line; DATA/DATB receive the
   pairs low-then-high; armed at first DATA write; terminator pair
   lands in POS/CTL and the channel never matches again (VSTART 0 <
   beam — F-SP4).
4. Reuse: the manual's two-usage list (node00C4's `$8080,$8D00`
   second structure): both usages fetched in one frame, ≥1 blank
   line between; zero-height edge (VSTOP == VSTART) fetches
   control pairs line after line, no data.
5. SPREN gating: off → no fetch (reset silence has its observable);
   DMAEN master gate; enable mid-frame picks up at the state
   machine's current state; manual mode with SPREN off: CPU writes
   DATB/DATA and armed flips — no DMA involved.
6. Frame wrap: state → FETCH_CONTROL for all channels; stale
   pointer re-reads (faithful); Copper-rewrites-pointers idiom
   (node02D2's list): Copper MOVEs to SPRxPT at VB, next frame
   fetches from the new address — the cross-engine test.
7. SRC-1's derivation asserted from **the FULL steal table (C-10,
   re-derived from the frozen patterns; the rev-1 "$18 = whole
   region" claim was wrong and is corrected here):**

   *(both non-first columns are CUMULATIVE deltas — each row adds
   to the rows above it within its mode/DDFSTRT block; "7 fully" at
   BPU 3 leaves BPU 2's "6 slot B" standing — N-7)*

   | mode/DDFSTRT | BPU | odd cells stolen (+) | sprites hit (+) |
   |---|---|---|---|
   | lores $30 | 1 | $37 | 7 (slot B) — node0089's sentence, every depth |
   | lores $30 | 2 | +$33 | +6 (slot B) |
   | lores $30 | 3 | +$35 | 7 fully |
   | lores $30 | 4 | +$31 | 6 fully; 5/6 planes add even cells only |
   | lores $18 | 1 | $1F,$27,$2F,$37 | 1,3,5,7 (slot B each) |
   | lores $18 | 2 | +$1B,$23,$2B,$33 | ALL EIGHT lose slot B |
   | lores $18 | 3 | +$1D,$25,$2D,$35 | 1,3,5,7 fully |
   | lores $18 | 4 | +$19,$21,$29,$31 | the whole region |
   | hires $30 | 1 | $33,$37 | 6,7 (slot B each) |
   | hires $30 | ≥2 | +$31,$35 | 6,7 fully |
   | hires $18 | 1 | every 4k+$1B | ALL EIGHT lose slot B |
   | hires $18 | ≥2 | every odd cell | the whole region |

   Plus, BOTH theft grades asserted (C-18): a FULLY-denied channel
   (lores $18 BPU 4) leaves ACTIVE at its VSTOP line with POS/CTL
   unchanged and stays quiet; **the flagship HALF-denied channel
   (lores $30 BPU 1, $37 only) also leaves ACTIVE at VSTOP — and
   the suite asserts the one-word SHEAR explicitly** (8 of 14
   words read — N-1's precision, not "half"; DATB stale, the
   loaded control pair shifted; bounded by CC-21). **The whole
   table presupposes the vertical gate open (`bpl_vertical_open`)
   — theft exists only inside the vertical display window (N-1);
   the disclosed corner: a window opened from line 0-1 can deny
   the line-1 CONTROL fetch, CTL stays reset-0 and the channel
   streams stale words to the frame wrap, bounded by CC-21
   clause (1) — asserted as its own suite row.** Audio/disk/refresh untouchable at any DDF
   program (the clamp corollary).
8. Restart and null sprite: the node02D2 configuration end-to-end —
   Copper rewrites 16 pointer halves on line 0, all eight channels
   control-fetch fresh pointers at line 1 (CC-21's demonstration);
   the null sprite (one zero longword) loads at line 1 and never
   matches (VSTART 0 below every evaluation point) — the field
   stays quiet.
9. Determinism: two machines, one frame, active sprites + display;
   memcmp equality. Priority composition: sprite fetch + Copper +
   CPU on one line — no mutual denial outside the derived cells.
   **Casualty sweep shown (C-7):** test_agnus_skeleton's three
   SPREN-bearing DMACON sites — state churn expected, not a hang;
   handled and reported at Gate 3.

## 7. Accuracy classification (§17.6)

| mechanism | class | note |
|---|---|---|
| Slot timing | cycle-accurate in machine time | fixed odd pairs, F-SP1/F-SP8 |
| State machine | behaviorally sourced (node00C8 verbatim) | fetch-order and writes exact |
| I-9 slot order | interpretation | node0089-corroborated; INHERITS SRC-1's residual (C-11); row |
| CC-19 reset, CC-20 rev 2 (beam-driven; denial = no fetch/no advance), CC-21 (vpos 0→1 restart + edge) | conventions | rows at freeze |
| SRC-3 (CTL bit 3: ch.4 "6-3 zero" vs App A "6-4 X", no bit-3 row) | recorded, not modelled | raw word stored; trigger: a bit-3 consumer |
| Serial output, colors, priority, collision, blitter-in-open-slots | not this release | F-SP11, owners/triggers named |
