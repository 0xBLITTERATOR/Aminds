# R0295 — TAS Semantics

## Encoding

`TAS <ea>`: `0100 1010 11 mmmrrr`, base `0x4AC0`. No size field
(always byte). Reuses TST's own top byte (`0x4A`) and mode ladder,
with size field fixed at the otherwise-illegal `11`.

| Form         | MASK   | MATCH  |
|--------------|--------|--------|
| TAS Dn       | 0xFFF8 | 0x4AC0 |
| TAS (An)     | 0xFFF8 | 0x4AD0 |
| TAS (An)+    | 0xFFF8 | 0x4AD8 |
| TAS -(An)    | 0xFFF8 | 0x4AE0 |
| TAS (d16,An) | 0xFFF8 | 0x4AE8 |
| TAS (d8,An,Xn) | 0xFFF8 | 0x4AF0 |
| TAS (xxx).W  | 0xFFFF | 0x4AF8 |
| TAS (xxx).L  | 0xFFFF | 0x4AF9 |

The highest slot (`0x4AF9`) sits three values below the already-frozen
`ILLEGAL` opcode (`0x4AFC`) — `0x4AFA`-`0x4AFB` are genuinely unused
by either.

## Semantics

1. Read the operand's own CURRENT value.
2. Set `N`/`Z` from that ORIGINAL value (the plain non-sticky
   `set_nz_flags`, matching TST's own convention).
3. Unconditionally set bit 7 of the same value.
4. Write the modified value back to the same location.

## CCR

- `N` = original value's own sign bit
- `Z` = original value == 0
- `V` = unconditionally cleared
- `C` = unconditionally cleared
- `X` = left completely UNAFFECTED (the same shape CLR/NOT already
  established — not a new mechanism)

## PC Advancement

Identical to CLR/NEG/NOT/NEGX/NBCD at every addressing mode: `+2` for
Dn/(An)/(An)+/-(An), `+4` for (d16,An)/(d8,An,Xn)/(xxx).W, `+6` for
(xxx).L.

## Known Simplification: No Indivisible Bus Cycle

Real MC68000 hardware performs TAS's own read-modify-write as a
single INDIVISIBLE locked bus cycle, specifically so multiple
processors sharing memory can use TAS as a safe test-and-set
synchronization primitive without a race between the read and the
write. This codebase performs the read and the write as two ordinary,
separately-fallible steps (matching every other memory-form handler's
own template) and does not model bus arbitration, multiprocessor
contention, or locked cycles at all. For single-CPU emulation this is
functionally identical; the indivisibility guarantee only matters in
a genuinely multiprocessor context, which is outside this milestone's
own scope entirely (Manifest Sec 20.1/20.3).
