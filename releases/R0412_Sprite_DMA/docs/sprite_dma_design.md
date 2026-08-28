# Sprite DMA — Design Document (R0412, Gate 1)

**Status:** design for ADR-0028. Ground truth: F-SP1…F-SP13.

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

## 3. The slot map (I-9)

Sprite n owns odd positions $19+4n*2 and $1B+4n*2 — i.e. the pair
($19,$1B) for sprite 0 up to ($35,$37) for sprite 7. One accessor
answers "does sprite n own CCK c" from the arithmetic; no table.
First slot of the pair = the FIRST word of whatever the state wants
(POS or DATA), second = the SECOND (CTL or DATB).

## 4. The engine (`spr_tick`, after `cop_tick`)

Gate `(dmacon & (DMAEN|SPREN)) == (DMAEN|SPREN)`; per channel, at
its own slot, **stall if `bpl_claimed`** (CC-20: no fetch, no
advance, no transition); otherwise:
- FETCH_CONTROL: slot A → fetch word → POS-write; slot B → fetch →
  CTL-write (disarm); `spr_pt += 2` masked each; after B →
  WAIT_VSTART.
- WAIT_VSTART: claims nothing. Transition test each CCK, free:
  `vpos == VSTART` → ACTIVE. (If VSTOP == VSTART, the ACTIVE line
  below immediately takes the control branch — F-SP4's zero-height
  case.)
- ACTIVE: at its slots each line — if `vpos == VSTOP`: slot A →
  POS-write, slot B → CTL-write (the reuse/termination fetch,
  F-SP4) then WAIT_VSTART; else slot A → DATA-write (arm), slot B
  → DATB-write.
- Frame wrap (the tick's existing wrap point, after the Copper's
  reload): all eight `spr_state := FETCH_CONTROL`. Pointers
  untouched (software's VB duty, F-SP7).
- NULL storage: no fetch, no advance (bench posture).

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
7. SRC-1's derivation asserted (the row's closure): lores
   DDFSTRT=$30 BPU=1 → sprite 7's $37 stolen (stall), sprites 0-6
   untouched; BPU=2 → $33 adds sprite 6; BPU=4 → both pairs of
   6 and 7; hires DDFSTRT=$30 BPU=1 → $33+$37 (6 and 7's second
   slots). DDFSTRT=$18: the whole region contested, audio/disk/
   refresh untouched (the clamp corollary).
8. Determinism: two machines, one frame, active sprites + display;
   memcmp equality. Priority composition: sprite fetch + Copper +
   CPU on one line — no mutual denial outside the derived cells.

## 7. Accuracy classification (§17.6)

| mechanism | class | note |
|---|---|---|
| Slot timing | cycle-accurate in machine time | fixed odd pairs, F-SP1/F-SP8 |
| State machine | behaviorally sourced (node00C8 verbatim) | fetch-order and writes exact |
| I-9 slot order | interpretation | node0089-corroborated; row |
| CC-19 reset, CC-20 stall | conventions | rows at freeze |
| Serial output, colors, priority, collision, blitter-in-open-slots | not this release | F-SP11, owners/triggers named |
