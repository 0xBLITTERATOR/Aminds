# Technical Specification — EOR.L Dn,Dn Semantics
Release: R0017_CPU_Logical_Eor_Long

## Objective
Derive EOR.L Dn,Dn's encoding and CCR effects precisely, and prove
(not just assert) the register-role reversal that makes this Release
the most novel one since the arithmetic trio's own new-mechanism
Releases (R0010/R0011/R0012), per Manifest Sec 4.2.

## The defining new property: reversed register roles

Every two-operand instruction implemented so far - MOVE.L
(`handle_move_l_dn_dn`, R0008), ADD.L (R0010), SUB.L (R0011), CMP.L
(R0012), AND.L/OR.L (R0016) - reads the destination register from
bits 11-9 and the source register from bits 2-0. **EOR reverses
this.** EOR has no forward form at all: "EOR Dn,<ea>" is its only
assembler syntax, confirmed directly (68k.hax.com's EOR page, fetched
during R0016's own planning and reused here): "Source XOR Destination
-> Destination," with `Dn` explicitly named the source. `Dn` occupies
bits 11-9; `<ea>` (fixed to Dn-direct mode `000` for this Release's
Dn,Dn scope) occupies bits 5-0, its register field at bits 2-0.

**Therefore, for EOR.L Dn,Dn: bits 11-9 is the SOURCE, bits 2-0 is
the DESTINATION that receives the write** - the opposite of every
prior two-operand handler. This is not a stylistic detail; it is the
single fact this Release exists to implement correctly, and the two
most prominent tests in `test_cpu_eor.c`
(`test_eor_writes_to_ea_register_not_dn_register`,
`test_eor_field_order_is_not_accidentally_symmetric`) exist
specifically to catch the natural mistake of copy-pasting AND/OR's
role assignment.

## Encoding

Reused directly from R0016's own Gate-0 research (a ground-truth
68000 decode table, no new web search needed this Release):

```
EOR.L Dn,Dn: 1011 DDD 110 000 SSS
```

`AM_CPU_OPCODE_EOR_L_DN_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_EOR_L_DN_DN_MATCH = 0xB180`.

Verified concretely: `EOR Dn,<ea>` with `Dn=D0` (source), `<ea>=D1`
(destination) = `0xB181` (`& 0xF1F8 == 0xB180`).

## No adjacency hazard

**CMPA.L** lives at opmode `111` (`0xB1C0`) - a different opmode value
entirely, same non-hazard shape as every prior `xxxA`-family exclusion
in this project.

**CMPM.L** lives *within EOR's own opmode* (`110`) but requires a
fixed `<ea>`-mode bit pattern (`= 001`, e.g. `0xB188`) - a marker
distinguishing it from EOR, the same structural argument R0012 already
established for CMP.L's own exclusion of CMPM, reused directly rather
than re-derived. Since this Release's match fixes `<ea>` mode at
`000`, CMPM.L's real encoding can never collide here regardless of
which register fields it uses.

Both facts are proven by dedicated regression tests
(`test_eor_does_not_misdecode_cmpa_shaped_opcode`,
`test_eor_does_not_misdecode_cmpm_shaped_opcode`).

## CCR effects

Identical shape to AND.L/OR.L (R0016): `X` not affected, `N`/`Z`
data-dependent from the result, `V`/`C` unconditionally cleared. No
boundary-matrix testing needed.

## Same-register case: a different reason than SUB.L's "always zero"

`EOR.L D3,D3` (the `Dn` field and `<ea>` field both select `D3`)
computes `D3 XOR D3`, which is always exactly zero for any value of
`D3` - the same *surface* fact as `SUB.L D3,D3`'s own always-zero case
(R0011), but for a **genuinely different reason**: XOR-with-self is
*definitionally* zero (every bit XORed with itself is 0, true for any
input), whereas subtraction-from-self is *arithmetically* zero
(`x - x = 0`, a property of the operation applied to equal operands,
not a bit-level identity). Worth stating precisely rather than
conflating "these two instructions both zero themselves out" into one
undifferentiated fact.

## This Release does NOT touch `test_cpu_cmp.c`

R0016's own docs flagged that `test_cpu_cmp.c`'s regression test at
opcode `0xB100` (labeled "CMPM's territory," actually imprecise -
it's really EOR.B Dn,Dn's own future opcode) would need updating
"when EOR is implemented." Re-examined precisely now that scope is
set: `0xB100` corresponds to **opmode `100` (byte)** - EOR.B's
territory. This Release implements **EOR.L only** (opmode `110`),
deferring EOR.B/W to a future "second wave" the same way ADD/SUB/CMP
each deferred their own byte/word forms. `test_cpu_cmp.c`'s
correction remains deferred specifically to whichever future Release
implements EOR.B - verified via `git diff` showing this file
untouched, not merely assumed.

## No shared helper, no shared handler

Trivially true - `handle_eor_l_dn_dn` is a new, independent function;
ADR-0007 already settles "one handler per opcode."

## What remains deferred

EOR.B/W (the natural "second wave," mirroring MOVE/ADD/SUB/CMP's own
byte/word follow-ups - and the Release that will need to correct
`test_cpu_cmp.c`'s `0xB100` regression test); ANDI/ORI/EORI; any
memory-addressing-mode form of EOR; CMPM (a distinct mnemonic,
correctly excluded but not implemented); odd-`pc` Address Error
checking.
