# Technical Specification — DBcc Semantics
Release: R0024_CPU_Program_Control_Dbcc

## Objective
Derive all sixteen DBcc mnemonics' encoding and effects precisely,
and give the full account of the R0023-anticipated regression
correction and the reused-mask-shape lesson, per Manifest Sec 4.2.

## Encoding

Ground-truth-verified via the Musashi 68000 core's own opcode table
(the same source that resolved R0023's own mask-derivation bug):

```
dbcc 16 . . 0101....11001...
```

```
DBcc: 0101 cccc 11001 rrr
```

The `11001` marker is one bit over from Scc's own `11000` (R0023,
bit 3 differs) - both share the same top nibble (`0101`) and the same
sixteen condition values.

```
0000 DBT   0x50C8   1000 DBVC  0x58C8
0001 DBRA  0x51C8   1001 DBVS  0x59C8
0010 DBHI  0x52C8   1010 DBPL  0x5AC8
0011 DBLS  0x53C8   1011 DBMI  0x5BC8
0100 DBCC  0x54C8   1100 DBGE  0x5CC8
0101 DBCS  0x55C8   1101 DBLT  0x5DC8
0110 DBNE  0x56C8   1110 DBGT  0x5EC8
0111 DBEQ  0x57C8   1111 DBLE  0x5FC8
```

`MASK = 0xFFF8` for all sixteen - **R0023's own corrected shape**
(fix the entire condition field per row, wildcard only the 3-bit
register field), reused directly here without re-deriving from
scratch and without repeating either of R0023's own two wrong
attempts (`0xF1F8`, copied from a structurally different instruction;
`0xF0F8`, appropriate only for a single-shared-row design this project
does not use). This is a direct, load-bearing lesson carried from one
Release into the very next one - see `docs/README.md`.

## Effect

Confirmed via direct fetch and cross-checked against the Musashi
core's own implementation:

- An extension word (always word-sized - "No short 8 bit form is
  available") immediately follows the opcode and is **always read**,
  regardless of the eventual outcome - the same unconditional-
  instruction-fetch discipline Bcc's own word-extension form
  established (R0021): a bus fault reading that word would occur
  independent of the condition or the register's own value.
- **Condition true:** nothing else happens. The specified `Dn` is left
  completely untouched; `pc` advances past the extension word
  (`base + 2`).
- **Condition false:** the specified `Dn`'s own LOW WORD is
  decremented by 1 - masked-preserve, upper word untouched, the same
  partial-width idiom `EXT.W`/`MOVE.W` established. This happens
  **unconditionally** within the "condition false" branch, even on the
  iteration that causes the counter to expire. Then:
  - if the new low word is **not** `0xFFFF`: branch to
    `base + displacement` (the same PC-relative rule BRA/Bcc/BSR all
    use).
  - if the new low word **is** `0xFFFF` (the counter has expired):
    fall through to `base + 2` instead, exactly like the condition-true
    case.

## The classic DBRA loop, traced by hand and by test

`DBRA Dn,label` (cccc=`0001`, F - "never terminate" via the condition
alone) is the extremely common unconditional decrement-loop idiom.
`test_dbra_classic_loop_terminates_after_counter_plus_one_iterations`
constructs a genuinely self-referential loop (a `DBRA D0` instruction
branching back to its own address) and executes it repeatedly, tracing
`D0` and `pc` after each individual `am_cpu_execute_instruction` call
- not just a single-instruction snapshot. Starting from `D0 = 2`: the
loop runs exactly 3 times (`2→1` branch, `1→0` branch, `0→0xFFFF` fall
through) - the documented "counter + 1 iterations" behavior, and the
single strongest demonstration in this Release's own test suite that
the decrement/branch mechanism is correct across genuinely repeated
execution, not just isolated instruction calls.

## CCR effects

Entirely unaffected - the same "no CCR effect at all" shape every
Program Control instruction so far has (BRA, Bcc, BSR, RTS, Scc).

## No adjacency hazard, proven from both sides

Scc's own `11000` marker (R0023) is a fully disjoint bit pattern from
DBcc's own `11001`. This Release adds a dedicated regression test
(`OPCODE_ST_SHAPE`) from DBcc's own side, confirming `0x50C0`
dispatches to ST's own real effect (not DBT's) - the mirror image of
`test_cpu_scc.c`'s own regression, confirming the exclusion holds in
both directions, not just the direction each file's own author
happened to test first.

## The R0023-anticipated correction to `test_cpu_scc.c`

R0023's own `OPCODE_DBT_SHAPE` (`0x50C8`) constant was explicitly
documented as a "future regression opcode now real" target for
whichever Release implemented DBcc - this Release. It is now DBT's own
real opcode. `test_scc_does_not_misdecode_dbt_shaped_opcode` is
updated in place - same test name, same constant, new assertion
proving DBT's own real effect (always falls through, `D0` completely
unchanged, since DBT's own condition, T, is always true) instead of
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`.

## A test-authoring mistake, caught and corrected (not a production
bug)

An initial version of this Release's own `test_dbcc_does_not_misdecode_st_shaped_opcode`
reused `ST`'s own real opcode (`0x50C0`, real since R0023) as if it
were still an unimplemented "shape" - asserting
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`, which was simply **wrong**, not a
production defect: ST has decoded correctly since R0023, and this
Release's own dispatch table does not disturb it. The build's own
`[FAIL]` output caught the mistake immediately; the test was corrected
to assert ST's own real effect (byte set to `0xFF`, no extension word
consumed) instead. Recorded explicitly as a distinct category from
every prior "own regression opcode now real" correction: those
corrected a PRODUCTION assumption that became outdated; this one
corrected a TEST's own incorrect premise about a fact that was already
true before the test was even written.

## What remains deferred

The full-EA forms of anything; JMP, JSR (a different mechanism); RTE,
RTD; any memory-addressing-mode form of anything; odd-`pc` Address
Error checking.
