# Technical Specification — AND.L/OR.L Dn,Dn Semantics
Release: R0016_CPU_Logical_And_Or_Long

## Objective
Derive AND.L/OR.L Dn,Dn's encoding and CCR effects precisely, and
record the EOR-deferral decision with the facts that justify it, per
Manifest Sec 4.2.

## Encoding

Verified via a ground-truth decode table (a working MC68000 simulator's
own instruction-decode entries, cross-checked against
`nguillaumin.github.io`'s per-instruction pages), not assumed from
surface similarity to ADD/SUB/CMP:

```
AND.L Dn,Dn: 1100 DDD 010 000 SSS   (top nibble 1100, forward: <ea>&Dn->Dn)
OR.L  Dn,Dn: 1000 DDD 010 000 SSS   (top nibble 1000, forward: <ea>|Dn->Dn)
```

Both use the standard destination-bits11-9/source-bits2-0 role
assignment - confirmed directly from the decode table's forward-opmode
entries (`1100xxx010xxxxxx AND`, `1000xxx010xxxxxx OR`), the same
roles ADD.L/SUB.L/CMP.L already use.

`AM_CPU_OPCODE_AND_L_DN_DN_MASK = 0xF1F8`, `_MATCH = 0xC080`.
`AM_CPU_OPCODE_OR_L_DN_DN_MASK = 0xF1F8`, `_MATCH = 0x8080`.

Verified concretely: `AND.L D0,D1 = 0xC280` (`& 0xF1F8 == 0xC080`),
`OR.L D0,D1 = 0x8280` (`& 0xF1F8 == 0x8080`).

## No adjacency hazard, for a different reason than ADDA/SUBA/CMPA's

Opmode `011`/`111` in both AND's and OR's top nibbles belong to
**MULU/MULS** (AND's nibble, `0xC`) and **DIVU/DIVS** (OR's nibble,
`0x8`) respectively - confirmed by the decode table simply not listing
AND/OR at those opmode values. There is no "ANDA"/"ORA" instruction at
all: address registers do not support bitwise operations on this CPU.
This is a genuinely different kind of non-hazard than ADDA/SUBA/CMPA's
(a same-mnemonic-different-destination-type adjacency) - here the
adjacent instruction is an entirely unrelated family (multiply/
divide), confirmed by dedicated regression tests
(`test_and_does_not_misdecode_opmode_011_shaped_opcode`,
`test_or_does_not_misdecode_opmode_011_shaped_opcode`).

## CCR effects (confirmed via direct fetch, cross-checked against two
independent sources)

`X`: not affected. `N`: set from the result's own sign bit. `Z`: set
if the result is zero. `V`/`C`: **always cleared** - not
data-dependent. This is identical to `handle_clr_l`/`handle_not_l`/
`handle_swap`'s CCR shape (R0006), now applied to a two-operand
instruction for the first time. No boundary-matrix testing is needed
(unlike ADD/SUB/CMP, R0010-R0015) since V/C never vary with input.

## Same-register case: a value no-op, not a flags no-op

`AND.L D3,D3` (`Dn & Dn == Dn`) and `OR.L D3,D3` (`Dn | Dn == Dn`) both
leave the value numerically unchanged - but N/Z are still freshly
computed from that value, and V/C are still freshly cleared (not left
at whatever they were before). This mirrors MOVE.L's own same-register
framing (R0008): a value no-op is not the same as a flags no-op. Both
test files verify this by starting with poisoned V/C bits and
confirming they're cleared, not merely left alone.

## EOR: evaluated and deliberately deferred, not bundled

The original framing implied AND/OR/EOR together. Research this
session found a real, non-obvious asymmetry:

**EOR has no forward form at all.** Unlike AND/OR (which have both a
forward form, opmode 000-010, `<ea> op Dn -> Dn`, and a reversed
memory-destination form, opmode 100-110, `Dn op <ea> -> <ea>` with
`<ea>` restricted to non-register modes), **EOR exists only in the
`Dn,<ea>` direction** - confirmed directly: "EOR Dn,<ea>" is its sole
assembler syntax. EOR's reversed-opmode space (100-110) is *not*
restricted away from register-direct `<ea>` the way AND/OR/ADD/SUB's
is - `EOR Dn,Dn` is reached through that same space with `<ea>` mode
fixed at `000`.

**This reverses the register roles.** EOR's `Dn` field (bits 11-9) is
the **source**; its `<ea>` field (bits 5-0, Dn-direct here) is the
**destination that receives the write** - confirmed directly:
"Source XOR Destination -> Destination," with `Dn` explicitly named
the source. Every two-operand instruction so far (MOVE, ADD, SUB, CMP)
has bits 11-9 as the *destination*. Implementing EOR by reusing the
established `reg_dst = bits11-9; reg_src = bits2-0` pattern without
noticing this would silently swap source and destination.

**Given this genuinely new mechanism, EOR is deferred to its own
future Release** - the same treatment ADD.L/SUB.L/CMP.L each received
for introducing their own new mechanism, rather than being bundled
into a Release whose other members (AND, OR) introduce nothing new.

## A related finding for that future Release, not acted on here

R0012's frozen `test_cpu_cmp.c` includes a regression test
(`test_cmp_does_not_misdecode_opmode_100_shaped_opcode`, opcode
`0xB100`) documented as "CMPM's territory." Cross-referencing the same
ground-truth decode table used for this Release shows this is
imprecise: `0xB100` (dst=src=D0, opmode 100, `<ea>` mode 000) is
**EOR.B Dn,Dn's own real future opcode**, not any CMPM encoding (CMPM
requires a distinct fixed bit-pattern at the `<ea>`-mode position,
`= 001`, e.g. `0xB108` - never `000`). The regression test's
*conclusion* (CMP's mask correctly excludes this opcode) remains
correct; the *documented reason* was imprecise. This Release does not
touch `test_cpu_cmp.c` (AND/OR live at top nibbles `0xC`/`0x8`, no
overlap with CMP's `0xB` nibble) - the finding is recorded here so the
eventual EOR Release plans, from its own Gate 0, to update
`test_cpu_cmp.c`'s test in place (the same pattern R0013/R0014/R0015
each used for their own "opcode becomes real" cases) and correct the
documented reasoning.

## No shared handler between AND.L and OR.L

Trivially true - the bodies differ only by `&` vs `|`, and ADR-0007
already settles "one handler per opcode." Not a decision this Release
makes fresh.

## What remains deferred

EOR (see above, its own future Release); AND.B/W, OR.B/W (natural
"second waves," mirroring MOVE/ADD/SUB/CMP's own B/W follow-ups);
ANDI/ORI/EORI (immediate forms); any memory-addressing-mode form of
AND/OR; MULU/MULS, DIVU/DIVS (the adjacent opmode-011/111 instruction
families); odd-`pc` Address Error checking.
