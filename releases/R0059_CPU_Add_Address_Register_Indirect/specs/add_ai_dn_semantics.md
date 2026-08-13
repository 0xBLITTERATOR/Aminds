# Technical Specification — ADD.L (An),Dn Semantics
Release: R0059_CPU_Add_Address_Register_Indirect

## Objective
Derive `ADD.L (An),Dn`'s encoding as the CPU Architecture milestone's
FIRST non-MOVE addressing-mode instruction, opening the milestone's
next phase now that MOVE's own addressing-mode surface is 100%
complete (R0025-R0058). Establishes "how does a Memory-sourced operand
compose with a genuinely data-dependent CCR formula" for the first
time, reusing MOVE's own already-proven address computation verbatim.

## Encoding

```
ADD.L (An),Dn: 1101 DDD 010 010 AAA
```
No extension word — Address Register Indirect never needs one.

## Same MASK shape as ADD.L Dn,Dn, only the effective-address MODE
field differs

`AM_CPU_OPCODE_ADD_L_AI_DN_MASK = 0xF1F8` — identical to `ADD.L
Dn,Dn`'s own mask (R0010). That mask already fixes the effective-
address MODE field (bits 5-3) at whatever value `MATCH` specifies (the
`Dn,Dn` form fixes it at `000`); this Release only changes WHAT the
mode field is fixed AT (`010`, Address Register Indirect), reusing
the exact same mask SHAPE MOVE's own R0025 established for the
identical underlying reason (opmode fixed, ea-mode fixed, both
register fields wildcarded).

`AM_CPU_OPCODE_ADD_L_AI_DN_MATCH = 0xD090` (from `0xD080`, changing
only bits 5-3: `000` -> `010`). Verified via direct bit construction
and cross-checked against Musashi's own opcode-table row:

```
add       32  er    .     1101...010......  A+-DXWLdxI  ...
```

`er` = "effective address to register" (the `<ea>,Dn` direction),
opmode `010` for long size — the same unnamed general-catch-all-row
situation MOVE's own first Release of every mechanism already found.
The `A` in the allowed-ea legend confirms Address Register Indirect as
a legal source class for this opmode.

## No adjacency hazard, re-confirmed at this new ea-mode value

`ADDA.L` lives at opmode `111` (R0010's own already-established
finding) — an entirely different OPMODE value. This Release changes
only the EA-MODE field, never the OPMODE field, so ADDA's own
exclusion (proven for the `Dn,Dn` ea-mode-`000` case) applies
identically here, since it was never contingent on the ea-mode value
in the first place. Confirmed via a dedicated regression test
(`test_add_l_ai_does_not_misdecode_adda_shaped_opcode`), not left as
an unstated assumption.

## The source operand: MOVE's own R0025 machinery, reused byte-for-
byte unchanged

`read_address_register(cpu, reg_src_an)` (proven across five
addressing-mode mechanisms in MOVE's own history) and
`am_memory_read32` (proven since R0004) are called exactly as R0025's
own `handle_move_l_ai_dn` calls them — a genuinely NEW call site (an
ADD instruction's own source-address role, not a MOVE instruction's),
confirming these helpers' own design is truly MNEMONIC-agnostic, not
merely addressing-mode-agnostic as MOVE's own internal reuses already
showed.

## The CCR formula: R0010's own ADD.L Dn,Dn formula, reused
unchanged, re-confirmed not assumed

```c
is_carry = (((uint64_t)a + (uint64_t)b) >> 32) != 0u;
is_overflow = ((~(a ^ b) & (a ^ result)) & 0x80000000u) != 0u;
```

Re-confirmed (not merely assumed) that this formula is unaffected by
WHERE the second operand (`b`) came from — the arithmetic only ever
sees two `uint32_t` values; it cannot distinguish a register-sourced
value from a Memory-fetched one. Verified via a full four-quadrant
V/C boundary matrix (identical operand values to R0010's own tests,
with the second operand now Memory-sourced instead of register-
sourced), plus the X-mirrors-C confirmation.

## PC advancement

`pc += 2` (opcode word only) — Address Register Indirect has no
extension word, identical to MOVE's own R0025 finding.

## A7 aliasing

Reuses `read_address_register`'s own already-proven usp/ssp
resolution unchanged, confirmed fresh at this new (ADD's own source-
address) call site via dedicated user-mode/supervisor-mode tests.

## One fallible Memory operation

The effective-address read — identical shape to `MOVE.L (An),Dn`'s
own R0025 finding.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 54th consecutive
Release. ADR-0005 is unaffected — the same `am_memory_read32`
primitive, called exactly as R0025 already calls it. ADR-0007 is
unaffected — one more row, decoded exactly like every other row. A
NEW MNEMONIC combined with an ALREADY-PROVEN addressing mechanism is a
data-flow-level composition (MOVE's own address computation + ADD's
own CCR formula), not a new subsystem relationship or dispatch shape —
the same reasoning every MOVE "mirror release" already established,
now confirmed to hold across a MNEMONIC boundary too, not just a
direction/size boundary within one mnemonic.

## One test-authoring bug caught and fixed during Gate 4 (not a
production bug)

`test_add_l_ai_targets_correct_registers_only`'s first draft omitted
setting `cpu.pc` before executing (the opcode was written to Memory at
address `0x10`, but `cpu.pc` defaults to `0` after `am_cpu_init`,
leaving the CPU trying to execute whatever is at address `0`, not the
intended opcode). Caught on first test run (1 check failed) and fixed
by adding the missing `cpu.pc = 0x00000010u;` line — an ordinary
test-setup omission, not a new category of self-check, but recorded
here for completeness since it was the only bug this Release's own
Gate 4 caught.

## What remains deferred

`ADD.L Dn,(An)` (write direction, R0060, mirroring R0025->R0026's own
pattern); `ADD.B/W (An),Dn`/`Dn,(An)` (byte/word waves); every other
addressing mode ADD does not yet support; SUB/CMP/AND/OR/EOR's own
`<ea>` support (deferred until ADD's own full matrix is complete, per
the sequencing decision recorded in `CPU_MILESTONE_STATE.md`); every
other non-MOVE instruction family's own addressing-mode support; JMP,
JSR.
