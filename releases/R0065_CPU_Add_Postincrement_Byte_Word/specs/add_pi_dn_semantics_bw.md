# Technical Specification — ADD.B/W (An)+,Dn / Dn,(An)+ Semantics
Release: R0065_CPU_Add_Postincrement_Byte_Word

## Objective
Derive the byte/word second wave for BOTH directions of ADD's own
Postincrement mechanism, mirroring R0061/R0062's own analogous byte/
word wave for plain indirect. Since Postincrement has an auto-modify
side effect that MOVE's own R0031/R0032 already found has a real
hardware exception at byte size (A7 advances by 2, not 1), this
Release must re-confirm — not assume — whether that exception transfers
to ADD.

## Encoding

```
ADD.B (An)+,Dn: 1101 DDD 000 011 AAA
ADD.W (An)+,Dn: 1101 DDD 001 011 AAA
ADD.B Dn,(An)+: 1101 SSS 100 011 AAA
ADD.W Dn,(An)+: 1101 SSS 101 011 AAA
```
No extension word at any size.

## Same MASK shape, opmode substitution onto the already-proven
ea-mode-011 field

`AM_CPU_OPCODE_ADD_B_PI_DN_MASK`/`ADD_W_PI_DN_MASK`/`ADD_B_DN_PI_MASK`/
`ADD_W_DN_PI_MASK` = `0xF1F8` (unchanged). MATCH values derived by the
same `+0x08` ea-mode step R0063/R0064 already used, applied to R0061's/
R0062's own byte/word plain-indirect matches:

- `ADD_B_PI_DN_MATCH = 0xD018` (from R0061's own `0xD010`)
- `ADD_W_PI_DN_MATCH = 0xD058` (from R0061's own `0xD050`)
- `ADD_B_DN_PI_MATCH = 0xD118` (from R0062's own `0xD110`)
- `ADD_W_DN_PI_MATCH = 0xD158` (from R0062's own `0xD150`)

Verified via direct bit construction and cross-checked against
Musashi's own opcode-table rows (`add 8/16 er .` / `add 8/16 re .`,
allowed-ea legend including `+` for postincrement at both sizes and
both directions).

## THE A7 BYTE-SIZE POSTINCREMENT EXCEPTION, RE-CONFIRMED FOR ADD

MOVE's own R0031 established that a byte-sized postincrement of A7
specifically advances by 2, not 1, keeping the real MC68000's own
stack pointer word-aligned. This was explicitly deferred (not assumed)
at R0063's own `.L`-size Gate 0. Re-derived fresh here: the SAME
exception applies to `ADD.B (An)+,Dn` and `ADD.B Dn,(An)+`, for the
SAME hardware reason — An is aliased to the SAME physical A7 register
regardless of which opcode (MOVE or ADD) is manipulating it. Reuses
`postincrement_byte_amount` (R0031, file-local to `am_cpu.c`)
completely unchanged — the same reusability already established for
`read_address_register`/`write_address_register` across the MOVE-to-
ADD mnemonic boundary now extends to this helper too. WORD size needs
no equivalent handling: the increment (2) is already even for every
register.

Confirmed for BOTH directions: `handle_add_b_dn_pi` (a read-modify-
write) is the first read-modify-write handler to need this exception —
`handle_add_b_pi_dn` (a pure read) mirrors MOVE's own already-proven
case exactly.

## Genuine narrow reads/writes, re-confirmed

Via Musashi's own C decode logic: the fetched/written value at both
byte and word size is a direct `m68ki_read_8`/`write_8` (or `_16`) at
the effective address — NOT a wider operation masked down, mirroring
R0061's/R0062's own byte/word finding for plain indirect exactly.

## Ordering (write direction only): unchanged from R0064's own finding

The read-modify-write happens at the address register's OWN CURRENT
value — the SAME address for both the internal read and the final
write — and the address register is incremented ONLY AFTER the WRITE
(the LAST of the two Memory operations) succeeds, using the correct
(A7-aware) increment amount.

## CCR

R0013's own byte/word ADD formula reused unchanged at both sizes,
re-confirmed via a four-quadrant boundary matrix per size, unaffected
by the pending increment.

## PC advancement

`pc += 2` (opcode word only) at every size — postincrement has no
extension word.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own plain-
indirect-byte/word/postincrement-long/Dn,Dn rows (different ea-mode or
opmode).

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 60th and 61st
consecutive Releases (one count per direction, read then write). Both
`postincrement_byte_amount` (R0031) and the read-modify-write-plus-
postincrement composition (R0064) are reused unchanged at narrower
widths — a data-flow-level combination of already-proven pieces, not a
new subsystem relationship or dispatch shape.

## MILESTONE THIS RELEASE COMPLETES

With this Release, ADD's own Postincrement mechanism is 100% COMPLETE
at all three sizes, both directions — the SECOND ADD addressing-mode
mechanism (after plain Address Register Indirect) to reach that state.

## What remains deferred

Every other addressing mode for ADD (predecrement, displacement,
indexed, absolute short/long, PC-relative, immediate); SUB/CMP/AND/OR/
EOR's own `<ea>` support; every other non-MOVE instruction family's
own addressing-mode support; JMP, JSR.
