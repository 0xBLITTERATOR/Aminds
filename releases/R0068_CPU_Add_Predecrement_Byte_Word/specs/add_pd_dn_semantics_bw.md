# Technical Specification — ADD.B/W -(An),Dn / Dn,-(An) Semantics
Release: R0068_CPU_Add_Predecrement_Byte_Word

## Objective
Derive the byte/word second wave for BOTH directions of ADD's own
Predecrement mechanism, mirroring R0065's own analogous byte/word wave
for postincrement. Since Predecrement has an auto-modify side effect
that MOVE's own R0035 already found has a real hardware exception at
byte size (A7 decrements by 2, not 1), this Release must re-confirm —
not assume — whether that exception transfers to ADD.

## Encoding

```
ADD.B -(An),Dn: 1101 DDD 000 100 AAA
ADD.W -(An),Dn: 1101 DDD 001 100 AAA
ADD.B Dn,-(An): 1101 SSS 100 100 AAA
ADD.W Dn,-(An): 1101 SSS 101 100 AAA
```
No extension word at any size.

## Same MASK shape, opmode substitution onto the already-proven
ea-mode-100 field

`AM_CPU_OPCODE_ADD_B_PD_DN_MASK`/`ADD_W_PD_DN_MASK`/`ADD_B_DN_PD_MASK`/
`ADD_W_DN_PD_MASK` = `0xF1F8` (unchanged). MATCH values derived by the
same `+0x10` ea-mode step R0066/R0067 already used, applied to R0061's/
R0062's own byte/word plain-indirect matches:

- `ADD_B_PD_DN_MATCH = 0xD020` (from R0061's own `0xD010`)
- `ADD_W_PD_DN_MATCH = 0xD060` (from R0061's own `0xD050`)
- `ADD_B_DN_PD_MATCH = 0xD120` (from R0062's own `0xD110`)
- `ADD_W_DN_PD_MATCH = 0xD160` (from R0062's own `0xD150`)

Verified via direct bit construction and cross-checked against the
cached Musashi opcode-table source (`add 8/16 er .` / `add 8/16 re .`,
allowed-ea legend including `-` for predecrement at both sizes and
both directions).

## THE A7 BYTE-SIZE PREDECREMENT EXCEPTION, RE-CONFIRMED FOR ADD

MOVE's own R0035 established that a byte-sized predecrement of A7
specifically decrements by 2, not 1, keeping the real MC68000's own
stack pointer word-aligned — the mirror of R0031's own postincrement
finding, already confirmed to transfer to ADD at R0065. Re-derived
fresh here: the SAME exception applies to `ADD.B -(An),Dn` and `ADD.B
Dn,-(An)`, for the SAME hardware reason — An is aliased to the SAME
physical A7 register regardless of which opcode (MOVE or ADD) is
manipulating it. Reuses `predecrement_byte_amount` (R0035, file-local
to `am_cpu.c`) completely unchanged — the same reusability already
established for `read_address_register`/`write_address_register`
across the MOVE-to-ADD mnemonic boundary and across addressing modes.
WORD size needs no equivalent handling: the decrement (2) is already
even for every register.

Confirmed for BOTH directions: `handle_add_b_dn_pd` (a read-modify-
write) is the first PREdecrement read-modify-write handler to need
this exception — `handle_add_b_pd_dn` (a pure read) mirrors MOVE's own
already-proven case exactly, and R0065's own POSTincrement
read-modify-write finding.

## Genuine narrow reads/writes, re-confirmed

Via Musashi's own C decode logic: the fetched/written value at both
byte and word size is a direct `m68ki_read_8`/`write_8` (or `_16`) at
the NEW (decremented) address — NOT a wider operation masked down,
mirroring R0061's/R0062's own byte/word finding for plain indirect
exactly.

## Ordering (write direction only): unchanged from R0067's own finding

The new (decremented) address is computed FIRST, and BOTH the internal
read and the final write happen AT that SAME new address — the address
register is committed ONLY AFTER the WRITE (the LAST of the two Memory
operations) succeeds, using the correct (A7-aware) decrement amount.

## CCR

R0013's own byte/word ADD formula reused unchanged at both sizes,
re-confirmed via a four-quadrant boundary matrix per size, unaffected
by the pending decrement.

## PC advancement

`pc += 2` (opcode word only) at every size — predecrement has no
extension word.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own plain-
indirect-byte/word/postincrement-byte/word/predecrement-long/Dn,Dn
rows (different ea-mode or opmode).

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 64th and 65th
consecutive Releases (one count per direction, read then write). Both
`predecrement_byte_amount` (R0035) and the read-modify-write-plus-
decrement composition (R0067) are reused unchanged at narrower widths
— a data-flow-level combination of already-proven pieces, not a new
subsystem relationship or dispatch shape.

## MILESTONE THIS RELEASE COMPLETES

With this Release, ADD's own Predecrement mechanism is 100% COMPLETE
at all three sizes, both directions — the THIRD ADD addressing-mode
mechanism (after plain Address Register Indirect and Postincrement) to
reach that state.

## What remains deferred

Every other addressing mode for ADD (displacement, indexed, absolute
short/long, PC-relative, immediate); SUB/CMP/AND/OR/EOR's own `<ea>`
support; every other non-MOVE instruction family's own addressing-mode
support; JMP, JSR.
