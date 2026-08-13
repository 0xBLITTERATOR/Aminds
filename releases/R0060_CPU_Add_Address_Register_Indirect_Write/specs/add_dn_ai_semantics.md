# Technical Specification — ADD.L Dn,(An) Semantics
Release: R0060_CPU_Add_Address_Register_Indirect_Write

## Objective
Derive `ADD.L Dn,(An)`'s encoding as R0059's own write-direction
mirror — but explicitly NOT a plain overwrite the way every one of
MOVE's own ten write-direction mechanisms was. This Release
establishes this project's FIRST read-modify-write instruction.

## Encoding

```
ADD.L Dn,(An): 1101 DDD 110 010 AAA
```
No extension word.

## Same MASK shape, opmode changes from `010` to `110`

`AM_CPU_OPCODE_ADD_L_DN_AI_MASK = 0xF1F8` — identical shape to every
prior ADD row (both register fields wildcarded, opmode and ea-mode
both fixed). `AM_CPU_OPCODE_ADD_L_DN_AI_MATCH = 0xD190` (opmode `110`
instead of `010`, ea-mode `010` unchanged). Verified via direct bit
construction and cross-checked against Musashi's own opcode-table row:

```
add       32  re    .     1101...110......  A+-DXWL...  ...
```

`re` = "register to effective address" — the write direction. The
allowed-ea legend (`A+-DXWL...`, no lowercase `d`/`x`/`I`) confirms
Address Register Indirect as a legal destination and PC-relative/
immediate as NOT legal destinations, consistent with every prior
write-direction finding in this project.

## THE KEY NEW FACT: a genuine read-modify-write, verified via
Musashi's own C decode logic, not assumed from the table alone

The opcode table's own row cannot answer whether this is a plain
write or a read-modify-write — this required fetching Musashi's own
C source directly, the same "table can't answer semantic questions,
C source can" discipline R0053 first established for MOVE's own
PC-relative base-value question:

```c
M68KMAKE_OP(add, 32, re, .)
{
    uint ea = M68KMAKE_GET_EA_AY_32;
    uint src = DX;
    uint dst = m68ki_read_32(ea);
    uint res = src + dst;

    FLAG_N = NFLAG_32(res);
    FLAG_V = VFLAG_ADD_32(src, dst, res);
    FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
    FLAG_Z = MASK_OUT_ABOVE_32(res);

    m68ki_write_32(ea, FLAG_Z);
}
```

`dst` is READ from the effective address (`ea`) BEFORE the add. `res
= src + dst` combines the register (`src`, Dn) with that OLD Memory
value (`dst`). The SUM is then written back to `ea`. `Dn` itself
(`src`) is never modified — it is pure source, the opposite role from
R0059's own `<ea>,Dn` direction, where Dn was both operand and result.

This is `<ea> = <ea> + Dn` — the real MC68000 semantic for ADD's own
memory-destination form. It is the FIRST read-modify-write pattern in
this project's own history; every prior write-direction handler,
across all ten of MOVE's own mechanisms, performed a pure write with
no preceding read of the destination.

## CCR: the identical formula, re-confirmed with operand roles swapped

`src`/`dst`/`res` feed the SAME N/V/C/X/Z bit-trick formulas already
proven at R0010 (register/register) and R0059 (register/Memory-read,
with the Memory value as the SECOND term). This Release confirms the
formula is unaffected by which operand plays which role — reused
unchanged, re-verified via a full four-quadrant boundary matrix, not
assumed.

## Two fallible Memory operations at the SAME address — a new failure-
mode shape

Unlike every prior two-fallible-operation MOVE handler (which
targeted TWO DIFFERENT addresses — an extension word, then a separate
effective address), this handler's own read and write target the
IDENTICAL address. In this project's own flat 1024-byte Memory model,
a single shared bounds check governs both operations at one address —
so a successful read at that address guarantees a successful write
there too. This is documented explicitly (see
`test_add_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged`)
rather than silently assumed: a dedicated "write-only failure"
scenario does not exist in this project's own current Memory model,
though it could in principle exist in a more complex backing store
(e.g. read-only or non-writable regions) — deferred as a future gap,
not fabricated here.

## PC advancement

`pc += 2` (opcode word only), identical to every plain-indirect
ADD/MOVE handler so far.

## A7 aliasing

Reuses `read_address_register` unchanged for the destination address,
identical role to R0059's own source-address usage.

## No adjacency hazard, re-confirmed at this third opmode value

ADDA (opmode `111`) and R0059's own `<ea>,Dn` row (opmode `010`) both
live at different OPMODE values from this row's own `110` — the
opmode field alone continues to disambiguate every ADD-family row.

## No new ADR

Reasoned fresh against Manifest Sec 7.5, despite the genuinely new
read-modify-write handler SHAPE — the 55th consecutive Release. ADR-
0005 is unaffected — still just `am_memory_read32`/`am_memory_write32`,
called twice instead of once each; ADR-0005's own contract never
limited a handler to a single call of either primitive. ADR-0007 is
unaffected — one more row, decoded exactly like every other row.
Reading before writing at the same address is instruction semantics
(what real MC68000 hardware's own `<ea> = <ea> + Dn` actually
requires), not a new CPU-Memory interaction shape or dispatch
mechanism.

## What remains deferred

`ADD.B/W (An),Dn`/`Dn,(An)` (byte/word waves); every other addressing
mode for ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support; every other
non-MOVE instruction family's own addressing-mode support; JMP, JSR.
