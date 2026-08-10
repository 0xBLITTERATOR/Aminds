# Technical Specification — EOR.B/W Dn,Dn Semantics
Release: R0018_CPU_Logical_Eor_Byte_Word

## Objective
Derive EOR.B/W Dn,Dn's encoding and CCR effects precisely, and give a
full account of the cross-mnemonic correction this Release makes to
`test_cpu_cmp.c`, per Manifest Sec 4.2.

## Encoding

Reused directly from R0016's own Gate-0 research (ground-truth 68000
decode table), the same source EOR.L's own encoding (R0017) came from:

```
EOR.B Dn,Dn: 1011 DDD 100 000 SSS   (opmode 100 = byte)
EOR.W Dn,Dn: 1011 DDD 101 000 SSS   (opmode 101 = word)
```

`AM_CPU_OPCODE_EOR_B_DN_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_EOR_B_DN_DN_MATCH = 0xB100`.
`AM_CPU_OPCODE_EOR_W_DN_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_EOR_W_DN_DN_MATCH = 0xB140`.

Verified concretely: `EOR D0,D1` (`Dn=D0` source, `<ea>=D1`
destination) at byte size = `0xB101` (`& 0xF1F8 == 0xB100`); at word
size = `0xB141` (`& 0xF1F8 == 0xB140`).

Same reversed-role assignment EOR.L established (R0017): `DDD` (bits
11-9, `Dn`) is the **source**; `SSS` (bits 2-0, `<ea>`) is the
**destination** that receives the write.

## No adjacency hazard

No hazard from **CMPA**: CMPA.B does not exist on real hardware at
all, and CMPA.W lives at opmode `011`, not `100`/`101`.

**CMPM.B/CMPM.W** live within EOR.B/W's own opmode range (`100`/`101`
respectively) but require the same fixed `<ea>`-mode marker (`= 001`)
CMPM.L already used (R0017) - regression opcodes `0xB108` (CMPM.B-
shaped) and `0xB148` (CMPM.W-shaped) verified excluded by the mask,
the same structural argument reused a third time (after CMP.L→CMPM.L
in R0012, EOR.L→CMPM.L in R0017).

## CCR effects

Identical fixed shape to EOR.L/AND/OR: `X` not affected, `N`/`Z`
data-dependent from the narrow result, `V`/`C` unconditionally
cleared. No boundary-matrix testing needed.

## The combination this Release introduces: reversed roles +
two-sided partial-width, together for the first time

Every prior size-form "second wave" (MOVE.B/W R0009, ADD.B/W R0013,
SUB.B/W R0014) combined the two-sided partial-width idiom (source's
stale upper bits discarded on read; destination's stale upper bits
preserved on write) with a **standard-role** base instruction (`Dn`
destination, `<ea>` source). EOR.B/W is the first to combine that same
partial-width idiom with EOR.L's own **reversed** roles: it is the
**source's** (`Dn` field) stale upper bits that are discarded on read,
and the **destination's** (`<ea>` field) stale upper bits that are
preserved on write - the same idiom, applied to the swapped fields.
Getting the role reversal right at narrow width is exactly as
safety-critical as it was for EOR.L (R0017), and gets the same
dedicated, most-prominent-placement tests, adapted per size:
`test_eor_b_writes_to_ea_register_not_dn_register`/
`test_eor_b_field_order_is_not_accidentally_symmetric` and their `.w`
counterparts.

## Same-register case, restated at narrow width

`EOR.B D3,D3`/`EOR.W D3,D3` (the `Dn` field and `<ea>` field both
select `D3`) compute a self-XOR of the register's own low byte/word,
which is always exactly zero - the same fact EOR.L D3,D3 established
(R0017), now confirmed independently at each narrow width.

## The cross-mnemonic correction: `test_cpu_cmp.c`'s `0xB100`

R0016 first flagged opcode `0xB100`
(`OPCODE_CMP_OPMODE_100_SHAPE` in `test_cpu_cmp.c`) with an imprecise
comment ("CMPM's territory"). R0017 corrected that framing precisely:
`0xB100` is opmode `100` (byte), squarely in **EOR.B's** own future
territory, not CMP.L's (opmode `110`) and not EOR.L's either (also
opmode `110`) - R0017 therefore correctly did not touch
`test_cpu_cmp.c`, deferring the actual fix to whichever Release
implements EOR.B. This Release is that Release.

Concretely: `0xB100` with both the `Dn` and `<ea>` register fields at
`0` is `EOR D0,D0` at byte width - always exactly zero, per the
same-register fact above. `test_cpu_cmp.c`'s own regression test
`test_cmp_does_not_misdecode_opmode_100_shaped_opcode` previously
asserted `AM_ERROR_OPCODE_NOT_IMPLEMENTED` for this opcode (correctly,
through R0012-R0017, since EOR.B did not yet exist). It now asserts
the real effect: `AM_OK`, `D0`'s low byte becomes `0x00000000`, `Z`
set. Test name and constant name are both kept unchanged - the name
still accurately describes "an opmode-100-shaped opcode relative to
CMP's own dispatch," which remains worth testing from CMP's side
precisely because CMP's own mask must still reject it (the corrected
assertion proves CMP's mask rejects it exactly as before; the change
is entirely in what `am_cpu_execute_instruction` does with the
opcode overall, not in what CMP itself decodes).

This is the session's **first cross-mnemonic** occurrence of the "own
regression opcode now real" pattern: every prior occurrence
(R0013/ADD.B-W, R0014/SUB.B-W, R0015/CMP.B-W) corrected a Release's
own prior test of its **own** mnemonic's own file. Here, a different
mnemonic entirely (EOR) invalidates a regression opcode that belongs
to CMP's file, purely because the two mnemonics share the top nibble
`0xB`.

## What remains deferred

AND.B/W and OR.B/W (each mnemonic's own separately deferred "second
wave," R0016's own scope choice - not automatically bundled with
EOR's own); ANDI/ORI/EORI; any memory-addressing-mode form of EOR;
CMPM (a distinct mnemonic, correctly excluded but not implemented);
odd-`pc` Address Error checking.
