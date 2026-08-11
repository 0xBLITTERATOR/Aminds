# Technical Specification — AND.B/W, OR.B/W Dn,Dn Semantics
Release: R0019_CPU_Logical_And_Or_Byte_Word

## Objective
Derive AND.B/W and OR.B/W Dn,Dn's encoding and CCR effects precisely,
and confirm no cross-mnemonic regression correction is needed this
time, per Manifest Sec 4.2.

## Encoding

Derived by substituting AND/OR's own known-correct `.L` opmode (`010`)
for byte (`000`) and word (`001`) - the same opmode pattern CMP.B/W's
own byte/word forms used relative to CMP.L:

```
AND.B Dn,Dn: 1100 DDD 000 000 SSS   ->  MASK 0xF1F8, MATCH 0xC000
AND.W Dn,Dn: 1100 DDD 001 000 SSS   ->  MASK 0xF1F8, MATCH 0xC040
OR.B  Dn,Dn: 1000 DDD 000 000 SSS   ->  MASK 0xF1F8, MATCH 0x8000
OR.W  Dn,Dn: 1000 DDD 001 000 SSS   ->  MASK 0xF1F8, MATCH 0x8040
```

Verified by hand against the known-correct `.L` matches: `AND.L
D0,D1 = 0xC280` (`& 0xF1F8 == 0xC080`); substituting opmode `000`/`001`
for `010` gives `AND.B D0,D1 = 0xC200` (`& 0xF1F8 == 0xC000`), `AND.W
D0,D1 = 0xC240` (`& 0xF1F8 == 0xC040`). Same substitution for OR: `OR.L
D0,D1 = 0x8280` (`& 0xF1F8 == 0x8080`) gives `OR.B D0,D1 = 0x8200`
(`& 0xF1F8 == 0x8000`), `OR.W D0,D1 = 0x8240` (`& 0xF1F8 == 0x8040`).

Same forward-form register roles as the `.L` forms (R0016): AND/OR
were never reversed-role the way EOR is (R0017/R0018) - destination in
bits 11-9, source in bits 2-0, unchanged at every size.

## No adjacency hazard

Same non-hazard shape AND.L/OR.L's own already established, restated
per new size: MULU.W lives at opmode `011` in AND's own top nibble
(`1100`), MULS.W at opmode `111` - both a structurally different
opmode value from this Release's `000`/`001`, already excluded by
`test_cpu_and.c`'s own `OPCODE_AND_OPMODE_011_SHAPE` regression
(`0xC0C0`). DIVU.W (opmode `011`) and DIVS.W (opmode `111`) are OR's
own equivalent, already excluded by `OPCODE_OR_OPMODE_011_SHAPE`
(`0x80C0`). Both MULU.W and DIVU.W are single, always-word
instructions (no `.B` or `.L` opmode variant exists for either) - the
same fixed regression opcode is reused to test all three AND/OR sizes,
not just `.L`, since the opmode value alone (not instruction size)
determines the exclusion. There is no ANDA/ORA at all (address
registers do not support bitwise operations), so no `*A`-family
exclusion is needed the way ADD/SUB/CMP each required one.

## CCR effects

Identical fixed shape to AND.L/OR.L: `X` not affected, `N`/`Z`
data-dependent from the narrow result, `V`/`C` unconditionally
cleared. No boundary-matrix testing needed.

## Same-register case, restated at narrow width: "value no-op," not a
"flags no-op"

`AND.B D3,D3`/`AND.W D3,D3` (and OR's own) are value no-ops at their
own width (`Dn & Dn == Dn`, `Dn | Dn == Dn`, restricted to the low
byte/word) - but NOT flags no-ops: `N`/`Z` are still freshly computed
from the unchanged value, and `V`/`C` are freshly cleared even if they
started poisoned. This is the same framing AND.L/OR.L's own
same-register tests established (R0016) and MOVE.L's own same-register
case established before that (R0008), restated here at narrow width.

## No cross-mnemonic correction needed this time

Checked directly: `grep -rn "OPCODE_.*_SHAPE.*0xC0\|OPCODE_.*_SHAPE.*0x80"
tests/machine/*.c` shows only `test_cpu_and.c`'s own
`OPCODE_AND_OPMODE_011_SHAPE` (`0xC0C0`) and `test_cpu_or.c`'s own
`OPCODE_OR_OPMODE_011_SHAPE` (`0x80C0`) - neither collides with this
Release's own real opcodes (`0xC000`/`0xC040`/`0x8000`/`0x8040`), and
no other file defines a regression-opcode constant anywhere near this
value range. Unlike R0018's EOR.B, which turned out to be the exact
opcode `test_cpu_cmp.c`'s own `0xB100` regression predicted, this
Release is a clean, pure addition to each mnemonic's own file - no
correction to any other file is required or made.

## What remains deferred

ANDI/ORI (immediate forms); any memory-addressing-mode form of
AND/OR; odd-`pc` Address Error checking. With AND, OR, and EOR now all
complete at every size, no further "second wave" work remains open in
the CPU Architecture milestone's Logical family.
