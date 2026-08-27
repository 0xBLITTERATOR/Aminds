# Interrupt Backbone — Design Document (R0407, Gate 1, revision 2)

**Status:** design for ADR-0023 revision 2. Revision 1's Gate 2
returned FAIL (four blockers, eleven conditions — all applied; the
report is archived in this release's `docs/`). Ground truth: the
research record F-II1…F-II9 **plus RKM nodes 0301/0304/0305/030A/030C
fetched at Gate 2** (the record's "complete subtree" claim was false;
erratum in the release document).

## 1. What exists after this release

The documented chain of RKM node0303, end to end, in machine time:

```
CIA event → ICR (DATA & MASK) → /IRQ level              [R0406, exists]
  → falling edge observed per CCK → INTREQ bit 3/13     [D5, I-4 EDGE]
  → INTREQ & INTENA & INTEN → highest level (inference)  [D3]
  → poll reads (chipset level | bus.external_ipl)        [D4, CC-9 OR]
  → boundary poll → autovector $064-$07C entry           [R0353/ADR-0012, exists]
```

## 2. State

| field | where | type | meaning |
|---|---|---|---|
| `intena` | chipset | uint16_t | enable mask, bits 14-0, stored mask $7FFF |
| `intreq` | chipset | uint16_t | request latch, bits 13-0, stored mask $3FFF (I-3: INTEN "creates no interrupt request", F-II3; observable: write $C000 → INTREQR reads $0000) |
| `irq_prev_a`, `irq_prev_b` | chipset | uint8_t | previously observed /IRQ line levels — the edge detector's memory (I-4) |
| `ipl` | chipset | uint8_t | DERIVED Paula level — the header contract's sentence ("the level this chipset is presenting") is now accurate |
| `external_ipl` | **bus** | uint8_t | the expansion connector's raw IPL drive (F-II7, rkm_0305: "does not pass through the 4703") — beside `prev_ipl`, where the wires' history already lives |

Reset (init AND `reset_line` consumption — ADR-0023 D6, node0171):
the chipset fields zero via **one entry point, `am_chipset_reset`**
(the machine's reset_line clause is rewritten to call it instead of
reaching for `am_cia_reset` twice — §14.2); `am_chipset_reset`
zeroes the new fields explicitly. `external_ipl` resets with
**`am_bus_reset`** (machine power-on posture), NOT with the chipset
— and the migrated suite asserts exactly that, so the old "reset
zeroes the presented level" check does not go vacuous.

## 3. Register access ($DFF000 window)

- **Resolution order — the new invariant, all three clauses:** the
  timed path resolves (1) word-level for $DFF000 (word accessors),
  (2) byte-level for $DFF000 — the lane rule, needed because the
  byte accessors never pass through the word path — and (3)
  byte-level for the CIA windows; then storage. Direction
  mismatches: a read of a write-only address ($DFF09A/$DFF09C) or a
  write to a read-only one ($DFF01C/$DFF01E) falls to the
  placeholder — the four addresses respond in their documented
  direction only (ADR-0023 D2). This is a deliberate departure from R0406's
  one-byte-level-resolution invariant, forced by F-II2's SET/CLR
  protocol (a word write must reach Paula whole); ADR-0023 D2 is its
  authority and `am_memory.c`'s comment at the resolution site cites
  it.
- **Semantics live in the chipset** (§14.2): memory decodes the four
  addresses and calls `am_chipset_custom_read(chipset, reg, *out16)`
  / `am_chipset_custom_write(chipset, reg, value16)`; the protocol,
  masks and derivation are Paula's, behind the chipset boundary —
  R0406's decode-here/behave-there precedent.
- `$DFF09A` W INTENA, `$DFF09C` W INTREQ: F-II2 —
  `if (v & 0x8000) reg |= v & MASK; else reg &= ~v;` MASK $7FFF /
  $3FFF (I-3). Then derive.
- `$DFF01C` R INTENAR, `$DFF01E` R INTREQR: stored value, bit 15 = 0
  (CC-8).
- **Byte reads = the lane rule** (ADR-0022 D3's own model, not a new
  convention): even byte → D15-8 (high), odd byte → D7-0 (low);
  `move.b $DFF01D,D0` reads INTENAR's low byte.
- **Byte writes = ignored** (CC-7, restricted to the genuine
  silence: no cached node states custom-register byte-write
  behaviour).
- Other window addresses: placeholder, unchanged (H-M2). Bench
  posture: NULL chipset → placeholder. A 32-bit access is two word
  cycles (INTENA then INTREQ at $DFF09A) — faithful, per the
  existing per-cycle resolution.

## 4. The per-CCK sampling and derivation (chipset tick)

Order inside `am_chipset_tick`, after the existing CIA clock streams:
1. **Edge detection (I-4):** for each line — if now asserted and
   previously released, set the bit: CIA-A → INTREQ bit 3, CIA-B →
   bit 13. Update `irq_prev_*`. The CIA→bit wiring is chipset-level
   code (the chipset is the A500 board's stand-in; ADR-0022 D1's
   data-not-code rule governs the chip model, and the ADR now says
   so plainly).
2. On any change (or after a register write): re-derive `ipl` =
   INTEN ? highest level of `intreq & intena & $3FFF` per the F-II5
   map : 0. A 14-entry level table and a max scan, or group masks —
   implementer's choice, same observable.
Infallible on the real-work path (ADR-0022's tick rule).

## 5. The poll composition (machine step)

`am_machine_step`'s boundary poll reads the chipset level via the
unchanged accessor, then composes: `level = chipset_level |
bus.external_ipl` (**CC-9**: bitwise OR of the 3-bit encodings — the
wired-lines reading; the wired-AND premise about Paula's own output
stage is UNSOURCED, which is why this is a convention). The level-7
edge rule and `prev_ipl` mechanics operate on the composed value,
unchanged. **Disclosed consequences:** (i) OR makes level 7
synthesisable from two sub-7 maskable drivers (Paula 3 | connector 4
= 7 → NMI — measured); any release giving `external_ipl` a real
driver must confront rkm_0305's critical-section warning; (ii) a
held connector 7 forces the wires to 7 and masks Paula while held —
the faithful behaviour of holding all three lines low. Composition
at the read point is what fixes the reviewer's measured staleness
(31 failures → 1 under this shape).

## 6. Existing-test migration (the ONE named casualty class)

R0353 suites driving `m.chipset.ipl = N` (15 sites in
`test_machine_boundary_poll.c`): migrate to
`m.bus.external_ipl = N`; plus one assertion that read the chipset
*field* rather than the presented level (the reviewer's line 880),
reworded to the accessor-plus-composition. Semantics unchanged,
including level 7 (the connector's alone — F-II7/rkm_0305).
Everything else in `verify` must hold unchanged. The **five**
`machine_state_equal` helpers (R0406's `test_machine_cia.c` added a
fifth) compare the bus **field by field**, so `external_ipl` is
covered nowhere until added explicitly in all five, plus
`machine_wiring_is_sound` per shape.

## 7. Acceptance suites (Gate 3 shape)

New `tests/machine/test_machine_interrupts.c` — **ordering and
reachability assertions, never exact CCK totals**, wherever a total
rests on H-M4 (CIA pages UNCONDITIONED) or H-M7 (custom regs
ARBITRATED by inference) — both open hypotheses this suite must not
freeze (ADR-0023 D7's restated rider):
1. Register protocol: set/clear both registers, 0-bits untouched,
   read-back, bit 15 reads 0 (CC-8), I-3's width observable
   ($C000→$0000), byte read = lane rule, byte write ignored (CC-7),
   bench posture.
2. Derivation: each bit alone presents its documented level; several
   present the highest; INTEN off → 0; enabled-not-requested and
   requested-not-enabled → 0.
3. Soft interrupt end-to-end: SOFT+INTEN via memory writes → level-1
   autovector entry at $064.
4. The full CIA chain: CIA-A one-shot (node02E1 idiom), ICR mask,
   INTENA PORTS+INTEN → level-2 entry at $068; INTREQ.PORTS latched;
   ICR read in the handler releases /IRQ; INTREQ clear then sticks.
5. **I-4's observable, both orders:** clear INTREQ.PORTS while the
   CIA still holds /IRQ → the bit STAYS clear and the interrupt is
   LOST (node030C's documented hazard); ICR-first order → line
   rises, next CIA event's fresh edge re-raises.
6. **RESET clause (D6):** program INTENA/INTREQ non-zero, execute
   RESET via the machine → both clear, Paula level 0, CIAs at
   node0153 state, overlay asserted.
7. NMI/connector: the migrated R0353 level-7 edge suite holds;
   composition — Paula 2 with connector 5 reads 7 (CC-9); held 7
   masks Paula (disclosed consequence asserted).
8. Determinism: two identical machines through the chain.

## 8. Accuracy classification (§17.6)

| mechanism | class | note |
|---|---|---|
| INTREQ latch + INTENA gate + level derivation | functional accuracy | inference labelled (rkm_0303/0304/030A); per-CCK observation granularity is the machine's resolution — Paula's internal sampling clock unstated (silence noted; no observable consumer at 2-CCK access granularity) |
| Edge sampling (I-4) | functional accuracy | interpretation resting on F-II4's transition wording (node030C corroborates the loss is REAL on these multi-driver bits, not which latch model — stated accurately per the re-attempt); both loss paths disclosed, incl. mask-clear-while-asserted |
| Register access timing | inherited — and both encodings named | the window's ARBITRATED class is H-M7 (promoted by this release from unobservable inference to live timing class — "the one to watch"); CIA access in chain tests carries H-M4's debt; the suite therefore asserts ordering, not totals |

## 9. No oracle

Corpus/MCL68 never touch $DFF000. R0402 S-6 precedent; purpose-built
tests are the evidence. The MC68000-side half (masking, entry) is
oracle-covered from R0353/ADR-0012 and does not move.
