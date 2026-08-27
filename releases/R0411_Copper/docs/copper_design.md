# The Copper — Design Document (R0411, Gate 1)

**Status:** design for ADR-0027 (Proposed). Gate 2 before freeze;
the meta-corrective governs. Ground truth: F-CP1…F-CP9 + the
register summaries read before deciding (nodes 0028/002A/002B).

## 1. State (chipset scalars, every reset line explicit)

| field | type | reset | note |
|---|---|---|---|
| `cop_pc` | uint32 | 0 | bits 18:1, masked after every advance |
| `cop1lc`, `cop2lc` | uint32 | 0 | composing pairs (H → 18:16, L → 15:1) |
| `copcon` | uint16 | 0 | stored mask $0002 (CDANG = bit 1) |
| `cop_ir1`, `cop_ir2` | uint16 | 0 | the internal IR (COPINS's referent — observable state, not a register) |
| `cop_state` | uint8 | FETCH1 | CC-17: all-zero/FETCH1 — the source admits hardware's startup is undetermined |

## 2. Register decode delta ($DFF000 word clause)

| addr | reg | class | note |
|---|---|---|---|
| $02E | COPCON | direct-register | mask $0002 |
| $080/$082 | COP1LCH/L | direct-register (composing) | BPLxPT's exact shape |
| $084/$086 | COP2LCH/L | direct-register (composing) | idem |
| $088/$08A | COPJMP1/2 | **STROBE (new class)** | write (any value) → `cop_pc := copNlc`, `cop_state := FETCH1`; reads → placeholder |
| $08C | COPINS | **NOT claimed** | a dummy address the Copper GENERATES (node002A); CPU writes → placeholder |

## 3. The Copper stage (in `am_chipset_tick`, after the bitplane engine)

Gate: `(dmacon & (DMAEN|COPEN)) == (DMAEN|COPEN)` — one mask test
idle. Slot eligibility for a fetch/wakeup claim: **odd hpos, grid
class FREE, not bitplane-claimed this CCK** (the tick's own ordering
makes `bpl_claimed` current — the single-spelling pattern; display
DMA outranks the Copper, F-AG1). The CPU is untouched by
construction (even-only, R0356) — no bus change.

Per claimed slot, one cycle:
- **FETCH1**: `cop_ir1 = storage_read16(cop_pc)`; `cop_pc += 2`
  masked; → FETCH2.
- **FETCH2**: `cop_ir2 = storage_read16(cop_pc)`; `cop_pc += 2`
  masked; then decode:
  - IR1 bit 0 = 0 → **MOVE**: offset = IR1 & $01FE. CDANG gate
    (SRC-2 = node0052): < $40 → **CC-18 halt** (state := HALTED);
    $40-$7E and !CDANG → CC-18 halt; else dispatch to the chipset's
    own register classes (SET/CLR, direct-register, strobe;
    unclaimed offsets vanish). → FETCH1 (unless halted/strobed —
    a self-strobe reloads PC and continues at FETCH1, F-CP6's
    programmed jump).
  - IR1 bit 0 = 1, IR2 bit 0 = 0 → **WAIT**: state := WAITING.
  - IR1 bit 0 = 1, IR2 bit 0 = 1 → **SKIP**: evaluate the
    comparison ONCE, now; if satisfied `cop_pc += 4` masked;
    → FETCH1.
- **WAITING** (off the bus — no claims): each CCK, free:
  `mask = ((cop_ir2 >> 8 & 0x7F) << 8) | (cop_ir2 & 0xFE)`;
  `beam = ((vpos & 0xFF) << 8) | (hpos & 0xFE)`;
  `target = (cop_ir1 & 0xFF00) | (cop_ir1 & 0xFE)`;
  satisfied iff `(beam & mask) >= (target & mask)`. On satisfy:
  state := WAKEUP.
- **WAKEUP**: one claimed slot (the third cycle — F-CP1's "one
  extra memory cycle to wake up"), no storage access; → FETCH1.
- **HALTED** (CC-18): claims nothing; leaves only via a PC reload
  (strobe or VB).
BFD (IR2 bit 15): no effect — blitter-finished vacuously true
(I-7's BBUSY = 0); the blitter release owns it (deferral list).
NULL storage view: no fetch (bench posture — the Copper freezes in
FETCH states).

## 4. The VB reload

At the frame wrap the tick already observes: `cop_pc := cop1lc`
masked, `cop_state := FETCH1` — unconditional (node002A:
"automatically used at the beginning of each vertical blank time").
Recovers WAITING (the stop idiom, F-CP7) and HALTED (CC-18) alike.

## 5. Timing, derived and asserted

Unimpeded on FREE odd slots: MOVE/SKIP = FETCH1 at hpos H, FETCH2
at H+2 → 4 CCK per instruction (F-CP1's printed "four memory cycle
times"); WAIT = 2 fetch slots + 1 wakeup = 6 CCK (F-CP1's "six").
Impeded (bitplane theft of odd cells, fixed-channel positions): the
Copper stalls per slot availability — asserted via a DDF window
overlapping a Copper fetch run.

## 6. Acceptance suites (Gate 3 shape)

New `tests/machine/test_copper.c`, nine groups:
1. Registers: composing pairs, COPCON mask, strobes reload PC (and
   reads of $088/$08A/$08C hit the placeholder), COPINS unclaimed.
2. MOVE end-to-end: a list in chip RAM MOVEs a value into a
   direct-register (e.g. BPL1MOD) — observed via the register;
   timing 4 CCK on free slots.
3. The CDANG gate: MOVE to <$40 halts (CC-18, recovered by VB);
   $40-$7E halts without CDANG, dispatches with it (to an unclaimed
   offset — vanishes, Copper continues); ≥$80 always.
4. WAIT: the masked ≥ comparison — exact-position wait, horizontal-
   masked wait ($FF00 idiom), the V8 blind spot (a WAIT for VP < 256
   satisfied by a line ≥ 256 — asserted as the encoding's own
   behaviour), H0 never compared; off-the-bus while waiting (no
   claims — slot occupancy asserted).
5. SKIP: both directions; the skip is exactly one instruction.
6. Programmed jump: MOVE to COP2LC + MOVE to COPJMP2 (F-CP6's own
   idiom) — the list jumps.
7. The stop idiom: WAIT VP=$FF,HP=$FE never satisfies (HP > $E2
   impossible); the VB reload restarts the list each frame.
8. **The crown — the full documented chain**: list → WAIT line N →
   MOVE SET|COPER into INTREQ → level-3 autovector entry at $06C
   (INTEN+COPER enabled); plus the misprint note (bit 4 is COPER).
9. Determinism (two machines, one frame with an active list) and
   priority (a Copper fetch run under an overlapping DDF window
   stalls per the bitplane's odd-cell claims).

## 7. Accuracy classification (§17.6)

| mechanism | class | note |
|---|---|---|
| Instruction cycles | cycle-accurate in machine time | F-CP1's printed figures (4/6 CCK), realized as slot claims |
| The comparison | cycle-accurate | per-CCK, the encoding's own blind spots (V8, H0) structural |
| CC-17 (reset), CC-18 (blocked MOVE), SRC-2 (destination ranges) | conventions/residuals | rows at ratification, owner + trigger |
| BFD, blitter-register effects, ECS width, interlace | not this release | named, triggers assigned |
