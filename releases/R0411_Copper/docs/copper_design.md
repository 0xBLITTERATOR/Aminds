# The Copper — Design Document (R0411, Gate 1)

**Status:** design for ADR-0027 revision 2 (rev 1 FAILED Gate 2 on
five blockers; this is the reviewer-recommended Gate 1 rework around
the EVEN-parity Copper). Ground truth: F-CP1…F-CP13.

## 1. State (chipset scalars, every reset line explicit)

| field | type | reset | note |
|---|---|---|---|
| `cop_pc` | uint32 | 0 | bits 18:1, masked after every advance |
| `cop1lc`, `cop2lc` | uint32 | 0 | composing pairs (H → 18:16, L → 15:1) |
| `copcon` | uint16 | 0 | stored mask $0002 (CDANG = bit 1) |
| `cop_ir1`, `cop_ir2` | uint16 | 0 | the internal IR (COPINS's referent — observable state, not a register) |
| `cop_state` | uint8 | FETCH1 (**pinned = 0**, so init's memset and reset's lines agree) | CC-17; COPCON reset-0 SOURCED (node0029) |
| `cop_claimed` | uint8 | 0 | THIS CCK's claim — the single-spelling pattern, the eighth scalar |

## 2. Register decode delta ($DFF000 word clause)

| addr | reg | class | note |
|---|---|---|---|
| $02E | COPCON | direct-register | mask $0002 |
| $080/$082 | COP1LCH/L | direct-register (composing) | BPLxPT's exact shape |
| $084/$086 | COP2LCH/L | direct-register (composing) | idem |
| $088/$08A | COPJMP1/2 | **STROBE (new class): fires on ANY ACCESS** (F-CP12 — the manual's own startup strobes with a READ; a third direction category in memory's decode, declared) | any access → `cop_pc := copNlc`, `cop_state := FETCH1`; a read returns the placeholder $0000 AND strobes |
| $08C | COPINS | **NOT claimed** | a dummy address the Copper GENERATES (node002A); CPU writes → placeholder |

## 3. The Copper stage (in `am_chipset_tick`, after the bitplane engine)

Gate: `(dmacon & (DMAEN|COPEN)) == (DMAEN|COPEN)` — one mask test
idle. Slot eligibility for a fetch/wakeup claim: **EVEN hpos, not
bitplane-claimed this CCK** (F-CP11 — the F-13 resolution applied
whole; display DMA outranks the Copper, F-AG1; the tick's ordering
makes `bpl_claimed` current). On a claim: set `cop_claimed` (cleared
each CCK at the stage's head). **The arbiter consults it**:
`cpu_slot_is_eligible` = even && !bpl_claimed && !cop_claimed —
Copper > CPU (F-CP8's "steals", now modelled); Copper denials land
in the WIDENED `steal_wait` (theft-vs-misphase discrimination
intact; per-thief attribution deferred, named).

Per claimed slot, one cycle:
- **FETCH1**: `cop_ir1 = storage_read16(cop_pc)`; `cop_pc += 2`
  masked; → FETCH2.
- **FETCH2**: `cop_ir2 = storage_read16(cop_pc)`; `cop_pc += 2`
  masked; then decode:
  - IR1 bit 0 = 0 → **MOVE**: offset = IR1 & $01FE, dispatched
    through **the chipset-owned offset→select table** (ADR D4a: ONE
    spelling; memory's router delegates to the same table). CDANG
    gate (SRC-2 = node0052's ranges): a BLOCKED offset (<$40, or
    $40-$7E without CDANG) → **the write is SUPPRESSED and the
    Copper CONTINUES** (CC-18 inverted at rev 2 — the sources gate
    the write, not the machine; rev 1's halt is the recorded
    rival); an allowed offset dispatches (SET/CLR,
    direct-register, strobe; unclaimed offsets vanish). → FETCH1
    (a self-strobe reloads PC first — the fetch comes from the NEW
    PC; the advance-then-commit ordering, stated). Timing: two even
    slots = 4 CCK unimpeded, everywhere outside bitplane theft.
  - IR1 bit 0 = 1, IR2 bit 0 = 0 → **WAIT**: state := WAITING.
  - IR1 bit 0 = 1, IR2 bit 0 = 1 → **SKIP**: evaluate the
    comparison ONCE, now; if satisfied `cop_pc += 4` masked;
    → FETCH1.
- **WAITING** (off the bus — no claims): each CCK, free:
  **`mask = 0x8000 | (cop_ir2 & 0x7F00) | (cop_ir2 & 0xFE)`** —
  VP7 ALWAYS compared (F-CP10; rev 1's formula fired the manual's
  own line-150 wait at line 22);
  `beam = ((vpos & 0xFF) << 8) | (hpos & 0xFE)`;
  `target = (cop_ir1 & 0xFF00) | (cop_ir1 & 0xFE)`;
  satisfied iff `(beam & mask) >= (target & mask)`. On satisfy:
  state := WAKEUP (the wake-up claims the first eligible slot
  at-or-after the satisfying edge; the composite changes only at
  even hpos, so per-CCK and per-slot evaluation coincide to within
  one CCK — stated).
- **WAKEUP**: one claimed slot (the third cycle — F-CP1's "one
  extra memory cycle to wake up"), no storage access; → FETCH1.
(No HALTED state exists at rev 2 — CC-18's suppression keeps the
Copper running; the state enum is FETCH1/FETCH2/WAITING/WAKEUP.)
BFD (IR2 bit 15): no effect — blitter-finished vacuously true
(I-7's BBUSY = 0); the blitter release owns it (deferral list).
NULL storage view: no fetch (bench posture — the Copper freezes in
FETCH states).

## 4. The VB reload

At the frame wrap the tick already observes: `cop_pc := cop1lc`
masked, `cop_state := FETCH1` — unconditional (node002A:
"automatically used at the beginning of each vertical blank time").
Recovers WAITING (the stop idiom, F-CP7); no HALTED state exists at rev 2.

## 5. Timing, derived and asserted

Unimpeded on even slots: MOVE/SKIP = FETCH1 at hpos H, FETCH2 at
H+2 → 4 CCK per instruction (F-CP1's printed "four memory cycle
times" — available EVERYWHERE outside bitplane theft, the even
class's own dividend); WAIT = 2 fetch slots + 1 wakeup = 6 CCK
UNDER ITS PRECONDITION (condition already satisfied at FETCH2).
Impeded (>4-plane LORES theft of even cells; **BPU≥3 HIRES steals
an even cell and BPU=4 hires locks the whole window** — the same
even-cell arithmetic): the Copper stalls per slot availability —
asserted via overlapping DDF windows in both modes.

## 6. Acceptance suites (Gate 3 shape)

New `tests/machine/test_copper.c`, nine groups:
1. Registers: composing pairs, COPCON mask (reset-0 sourced),
   **strobes fire on BOTH directions** — a WRITE strobes; a READ
   strobes AND returns the placeholder $0000 (the manual's own
   startup idiom, F-CP12, asserted as the group's centrepiece);
   COPINS unclaimed ($08C reads/writes → pure placeholder, no
   strobe).
2. MOVE end-to-end: a list in chip RAM MOVEs a value into a
   direct-register (e.g. BPL1MOD) — observed via the register;
   timing 4 CCK on free slots.
3. The CDANG gate: MOVE to <$40 is SUPPRESSED and the list
   CONTINUES (CC-18 rev 2 — the next instruction executes,
   asserted); $40-$7E suppressed without CDANG, dispatches with it
   (unclaimed → vanishes); ≥$80 always; the mid-screen list
   survives a stray blocked MOVE (the fidelity point of the
   inversion, asserted).
4. WAIT — **the manual's own vectors** (condition 11: assertions
   that DETECT the rev-1 mask defect): node0054's `$9601,$FF00`
   satisfies at **line 150** and at no earlier line; node004D's
   WAIT (0,255) at **line 255**; **node005B's two-loop program end
   to end** (the $0F wait held false until the VB across lines
   128-255 — "the minimum value in the comparison will be $80" —
   with the second loop's skip vector written FROM THE ENCODING,
   not the comment: `$FF01,$FE01` has VE0=0, so it fires from
   **VP ≥ 254**, not the comment's 255; the manual's comment
   recorded as loose, the model not bent to it — the re-attempt's
   NF-8);
   the V8 blind spot (a WAIT for VP<256 satisfied at vpos ≥ 256 via
   the 8-bit wrap — sourced); H0 never compared; off-the-bus while
   waiting (slot occupancy asserted); the 6-CCK figure asserted
   UNDER ITS PRECONDITION (condition already true at FETCH2) and
   the general wait separately.
5. SKIP: both directions; the skip is exactly one instruction.
6. Programmed jump: MOVE to COP2LC + MOVE to COPJMP2 (F-CP6's own
   idiom) — the list jumps.
7. The stop idiom: WAIT VP=$FF,HP=$FE never satisfies — under the
   CORRECTED mask (VP7 compared, target composite $FFFE > any beam
   composite ≤ $FFE2 — node004B's own "the largest number that will
   ever appear in the comparison is $FFE2"); the VB reload restarts
   the list each frame.
8. **The crown — the full documented chain**: list → WAIT line N →
   MOVE SET|COPER into INTREQ → level-3 autovector entry at $06C
   (INTEN+COPER enabled); plus the misprint note (bit 4 is COPER).
9. Determinism (two machines, one frame with an active list) and
   priority: a Copper fetch run under an overlapping >4-plane lores
   DDF window stalls per the bitplane's EVEN-cell claims; **BPU=4
   HIRES locks the Copper out of the whole DDF window** (planes 4/3
   on the even cells — node012B's joint lockout as the even
   reading's most convincing vector; the re-attempt's NF-12); **the
   CPU is TOTALLY STARVED behind a back-to-back MOVE run** (Copper >
   CPU, landing in the widened steal_wait) **and progresses only
   once the list reaches a WAIT** — asserted as the TRUTH (the
   bounded-denial guarantee is retired, ADR Consequences; the old
   comfort assertion is rewritten, not preserved). The Copper-after-
   `bpl_tick` ordering contract stated: a Copper MOVE to a fetch
   register at CCK N is first seen by the engine at N+1 (the write
   lands at IR2 time on the RGA bus); the INTREQ MOVE reuses the
   existing derive tail — no third derivation point.

## 7. Accuracy classification (§17.6)

| mechanism | class | note |
|---|---|---|
| Instruction cycles | cycle-accurate in machine time | F-CP1's printed figures (4/6 CCK) as slot claims in the EVEN class; the 4-CCK best case everywhere outside bitplane theft |
| The comparison | cycle-accurate | the corrected mask (VP7 forced), verified against the manual's own listings; V8/H0 blind spots sourced/structural |
| CC-17 (reset, FETCH1=0 pinned), CC-18 (blocked MOVE: suppress-and-continue, halt the rival), SRC-2 (three printed range statements, node0052 modelled) | conventions/residuals | rows at ratification, owner + trigger |
| BFD, blitter-register effects, ECS width, interlace | not this release | named, triggers assigned |
