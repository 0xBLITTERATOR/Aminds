# R0411 — Copper Implementation Specification (binding)

Authority (§11.1): ADR-0027 (Accepted subject to ratification,
rev 2 + condition pass) + the design rev 2
(`../docs/copper_design.md`). Where this names a decision, do not
re-decide it. The Gate 2 re-attempt report
(`../docs/gate2_review_attempt2.md`) is the conditions' record;
every condition is already applied to the two authority documents.

## S-1 Chipset state
Design §1's table verbatim: eight scalars in `am_chipset_t`
(`cop_pc` u32, `cop1lc`/`cop2lc` u32, `copcon` u16, `cop_ir1`/
`cop_ir2` u16, `cop_state` u8, `cop_claimed` u8), every reset line
explicit in `am_chipset_reset` (memset covers init because FETCH1
is PINNED = 0 — CC-17; state the pin at the enum). State enum:
FETCH1/FETCH2/WAITING/WAKEUP — no HALTED state exists (CC-18).
The NINE `machine_state_equal` implementations memcmp
`am_chipset_t` whole and need NO edit — verify this, don't assume
it (a struct-layout comment is the only permissible touch).

## S-2 The decode — ONE table, chipset-owned (ADR D4a, complete)
- `am_chipset_custom_decode(offset, *select, *dir)` — a PURE
  lookup (offset = address bits 8:1<<1, i.e. $000-$1FE), returning
  the select and its direction/class attribute (write-only
  dispatch, read-only beam, STROBE-on-any-access, none). It is the
  ONE spelling of the register map: `am_memory.c`'s
  `custom_reg_for_cycle` DELEGATES to it (address → offset → the
  table; the clock/beam attach stays memory's because the timing
  pointer is memory's). No chipset→memory edge.
- `am_chipset_custom_write_offset(chipset, offset, value)` —
  offset→dispatch for WRITES; the Copper's MOVE and memory's write
  path both call it (CDANG is checked by the CALLER for the Copper
  only — the CPU path is never CDANG-gated).
- `am_chipset_custom_strobe(chipset, select)` — non-const,
  called from memory's CONST read path on the CIA precedent
  (`am_memory.c` already documents CIA reads mutating chip state
  through a const view). A read of a strobe select returns the
  window placeholder $0000 AND strobes.
- New selects: COPCON, COP1LCH/L, COP2LCH/L (composing, BPLxPT's
  exact shape: H→18:16, L→15:1, bit 0 forced), COPJMP1, COPJMP2
  (STROBE class: any access → `cop_pc := copNlc` masked,
  `cop_state := FETCH1`). Strobe counts, determinate: word access
  = ONE strobe; byte access to $088 or $089 = ONE strobe (same
  select via the existing address mask); the CPU's longword at
  $088 = COPJMP1 then COPJMP2 (two word cycles, the machine's
  existing longword split — no new mechanism). COPINS ($08C) is
  NOT claimed: pure placeholder both directions (node002A — a
  dummy address the Copper generates on the RGA bus).

## S-3 The Copper stage (in `am_chipset_tick`, AFTER `bpl_tick`)
Design §3 verbatim: the dmacon gate `(DMAEN|COPEN)` both set; slot
eligibility = EVEN hpos && `!bpl_claimed` (the tick's ordering
makes it current — the ordering contract: a Copper MOVE to a fetch
register at CCK N is first seen by the engine at N+1; the INTREQ
MOVE reuses the existing derive tail, no third derivation point).
`cop_claimed` cleared at the stage's head every CCK, set only on a
claim. Fetches via `am_memory_storage_read16` on the threaded
`storage` view; NULL storage → no fetch, no claim (bench posture).
FETCH1/FETCH2 advance `cop_pc += 2` masked to bits 18:1. Decode at
FETCH2 (MOVE/WAIT/SKIP per IR1 bit 0, IR2 bit 0). MOVE: offset =
IR1 & $01FE; CDANG gate per SRC-2 (<$40 blocked; $40-$7E blocked
without CDANG; ≥$80 always) — a BLOCKED move is SUPPRESSED and the
Copper CONTINUES to FETCH1 (CC-18; the suppressed MOVE still
consumes its two slots — the gate blocks the destination, never
the cycle); a self-strobe reloads PC before the next fetch
(advance-then-commit). WAITING is OFF the bus (no claims), free
per-CCK evaluation with THE CORRECTED MASK
`0x8000 | (IR2 & 0x7F00) | (IR2 & 0xFE)` — VP7 always compared;
`beam = ((vpos & 0xFF) << 8) | (hpos & 0xFE)`;
`target = (IR1 & 0xFF00) | (IR1 & 0xFE)`;
satisfied iff `(beam & mask) >= (target & mask)`. WAKEUP claims
one slot, no storage access, → FETCH1. SKIP evaluates ONCE at
FETCH2 (same mask), `cop_pc += 4` masked if satisfied. BFD (IR2
bit 15): no effect this release (I-7, BBUSY=0 — the blitter
release owns it). VB reload at the frame wrap: `cop_pc := cop1lc`
masked, `cop_state := FETCH1`, unconditional.

## S-4 The arbiter and the trace
`am_chipset_copper_claims(chipset)` static-inline beside the
bitplane predicate; `cpu_slot_is_eligible` = even &&
`!am_chipset_bitplane_claims` && `!am_chipset_copper_claims`.
**The bounded-denial comment and its acceptance assertion in
`am_bus.c` are AMENDED, not preserved** (ADR Consequences: the
guarantee is RETIRED — a back-to-back MOVE run claims every even
slot; faithful non-termination is the adopted posture; §24.3 row).
`steal_wait` WIDENED in semantics only — it counts denials from
EITHER Agnus claimant; no format change (24-byte record stands;
per-thief attribution deferred, named in the ADR).

## S-5 Acceptance tests
New `tests/machine/test_copper.c` — design §6's NINE groups
verbatim, including: group 1's read-strobe centrepiece; group 3's
suppress-and-continue (the next instruction EXECUTES); group 4's
manual-listing vectors that DETECT the rev-1 mask defect (line
150; line 255; node005B end-to-end with the skip firing from
VP ≥ 254 — from the encoding, not the comment; the V8 blind spot;
the stop idiom vs the $FFE2 ceiling); group 8's full documented
chain (WAIT → MOVE INTREQ → level-3 autovector at $06C); group
9's TRUE priority assertions (total CPU starvation during a MOVE
run, progress at the WAIT; the BPU=4 hires lockout; >4-plane
lores theft). Register the executable in `CMakeLists.txt` under
`verify` per the existing pattern.

## S-6 Regression discipline
`cmake --build build --target verify` — every prior suite
UNCHANGED in PASS counts; `test_bitplane_dma.c` numerically
untouched (its `configure()` never writes COPEN — shown in the
ADR); `check_bus_discipline.sh` all three checks (the new Copper
fetch path uses `am_memory_storage_*` ONLY). Smallest Correct
Change (§6.5): no incidental refactoring beyond the DECLARED
memory-decode delegation (D4a) and the DECLARED `am_bus.c`
comment/assertion amendment.
