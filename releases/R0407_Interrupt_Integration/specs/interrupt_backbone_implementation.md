# R0407 — Interrupt Backbone Implementation Specification (binding)

Authority (§11.1): ADR-0023 rev 2 + condition pass, and the frozen
design (`../docs/interrupt_backbone_design.md`). This spec binds them
to code sites. Where it names a decision, do not re-decide it.

## S-1 Chipset (ADR-0023 D1/D3/D5/D6)

- `am_chipset_t` gains: `uint16_t intena, intreq;`
  `uint8_t irq_prev_a, irq_prev_b;` — scalars only (no pointer;
  memcmp determinism). `ipl` stays; its header contract is rewritten
  to the derived-Paula meaning (design §2), replacing R0353's "NO
  SOURCE WRITES IT YET" block.
- New entry points (word semantics behind the chipset boundary,
  §14.2): `am_chipset_custom_read(const am_chipset_t *, uint8_t reg,
  uint16_t *out)` and `am_chipset_custom_write(am_chipset_t *,
  uint8_t reg, uint16_t value)` where reg identifies one of the four
  claimed registers (an enum; memory decodes addresses to it).
  Write: F-II2 SET/CLR — `if (v & 0x8000) r |= v & MASK; else r &=
  ~v;`, MASK $7FFF (intena) / $3FFF (intreq, I-3); then derive.
  Read: stored value, bit 15 = 0 (CC-8).
- Derivation (D3, inference labelled): `pending = intreq & intena &
  0x3FFF`; INTEN (intena bit 14) clear → `ipl = 0`; else highest
  level per the F-II5 map (bit→level table: 0,1,2→1; 3→2; 4,5,6→3;
  7,8,9,10→4; 11,12→5; 13→6). Recompute inside the tick after edge
  sampling, and at the end of every custom write. Infallible on the
  real-work path.
- Tick (D5, I-4 EDGE): after the existing CIA streams — for each
  line, if `cia_x.irq_line && !irq_prev_x` set the bit (CIA-A → bit
  3, CIA-B → bit 13); update `irq_prev_x = cia_x.irq_line`; then
  derive if anything changed.
- `am_chipset_init`/`am_chipset_reset` zero all new fields (memset
  covers init; reset explicit).

## S-2 Memory routing (ADR-0023 D2)

- The three-clause resolution invariant, written at the resolution
  site with ADR-0023 cited: (1) word accessors resolve word-level
  for $DFF000 first; (2) byte accessors resolve byte-level for
  $DFF000 (lane rule: even byte = high, odd = low, of the register's
  16-bit read; byte WRITES ignored per CC-7); (3) byte-level CIA
  windows (R0406, unchanged); then storage.
- The four addresses (masked to the 24-bit space, $DFF000 window):
  $DFF01C R INTENAR, $DFF01E R INTREQR, $DFF09A W INTENA, $DFF09C W
  INTREQ. Direction mismatches (read of write-only, write of
  read-only) → placeholder. All other window addresses → placeholder
  (H-M2). Bench posture: NULL chipset → placeholder. Region
  class/timing untouched (DEVICE, ARBITRATED).
- Memory decodes and calls S-1's entry points; it selects no chip
  internals and applies no protocol.

## S-3 Bus + machine (ADR-0023 D4/D6)

- `am_bus_t` gains `uint8_t external_ipl;` beside `prev_ipl`,
  documented as the expansion connector's raw drive (F-II7,
  rkm_0305). `am_bus_init` AND `am_bus_reset` zero it (D4's
  machine-reset decision).
- `am_machine_step`'s boundary poll: after the existing
  `am_chipset_ipl` read, compose `level = chipset_level |
  machine->bus.external_ipl` (CC-9). The level-7 edge rule and
  `prev_ipl` update operate on the composed value — mechanics
  otherwise unchanged.
- The `reset_line` consumption clause: replace the two `am_cia_reset`
  calls with ONE `am_chipset_reset(&machine->chipset)` (D6 — §14.2;
  external reset resets the whole chipset), keep the OVL
  re-derivation after it. `external_ipl` is NOT touched by this
  clause.

## S-4 Existing tests

- `tests/machine/test_machine_boundary_poll.c`: migrate the 15
  `m.chipset.ipl = N` sites to `m.bus.external_ipl = N`; reword the
  one field-read assertion (line ~880) to the accessor-plus-
  composition; give the reset check a real assertion (set
  `external_ipl`, `am_machine_reset`, assert the field is 0 — NF-9).
- The **five** `machine_state_equal` helpers (`test_machine_cia.c`,
  `test_timing_master_clock.c`, `test_machine_timed_bus.c`,
  `test_machine_boundary_poll.c`, `test_machine_skeleton.c`): bus
  sections are field-by-field — add `external_ipl` to each;
  `machine_wiring_is_sound` untouched (no new pointer).
- Nothing else in `verify` may change.

## S-5 New suite

`tests/machine/test_machine_interrupts.c` per design §7's eight
groups — ordering/reachability assertions, never exact CCK totals
resting on H-M4/H-M7 (D7's rider). Group 5 asserts I-4's observable
in BOTH orders (clear-INTREQ-first loses; ICR-first works via the
fresh edge). Group 6 asserts D6 (RESET clears INTENA/INTREQ, CIAs at
node0153 state, overlay asserted). Group 7 asserts CC-9 (Paula 2 |
connector 5 = 7; held 7 masks Paula — the disclosed consequences).

## S-6 Build + acceptance

CMakeLists: `test_machine_interrupts` into `verify` per the existing
pattern. Acceptance: `cmake --build build --target verify` fully
green; zero diffs outside the files this spec names; the standalone
CIA core check unchanged (88/88); frozen files untouched.
