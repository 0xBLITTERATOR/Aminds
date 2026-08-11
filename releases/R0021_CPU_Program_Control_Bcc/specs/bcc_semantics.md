# Technical Specification — Bcc Semantics
Release: R0021_CPU_Program_Control_Bcc

## Objective
Derive all fourteen conditional Bcc mnemonics' encoding and condition
formulas precisely, and give the full account of the shared mechanism
and the R0020-anticipated regression correction, per Manifest Sec 4.2.

## Encoding

Confirmed via direct fetch, cross-checked against a second independent
source:

```
Bcc: 0110 cccc dddddddd   (top nibble 0110, same as BRA/BSR)
```

`cccc = 0000` is BRA (R0020). `cccc = 0001` is BSR (deferred). The
remaining fourteen values are real conditions:

```
0010 HI  !C & !Z        0x6200   1000 VC  !V             0x6800
0011 LS   C | Z         0x6300   1001 VS   V             0x6900
0100 CC  !C             0x6400   1010 PL  !N             0x6A00
0101 CS   C             0x6500   1011 MI   N             0x6B00
0110 NE  !Z             0x6600   1100 GE  (N==V)          0x6C00
0111 EQ   Z             0x6700   1101 LT  (N!=V)          0x6D00
                                 1110 GT  (N==V) & !Z     0x6E00
                                 1111 LE   Z | (N!=V)     0x6F00
```

All fourteen use `MASK 0xFF00`, the same shape R0020's own `BRA`/`BSR`
family established - a fully-pinned top byte, wildcarded low byte
(displacement field).

## The shared mechanism, reused from R0020

Base address, byte-vs-word-extension displacement rule: identical to
BRA's own (`base = opcode address + 2`, regardless of displacement
form). See `releases/R0020_CPU_Program_Control_Bra/specs/bra_semantics.md`
for the full derivation - not re-derived here, reused directly.

## The one new fact: NOT taken

BRA is unconditional - its own pc is always `base + displacement`.
Bcc's pc depends on its condition:

- **Condition true:** `pc = base + displacement` - identical to BRA.
- **Condition false:** `pc` advances past the FULL instruction instead
  - `base` for the byte form (the same value byte-form instructions
  have always used to mean "past the one-word opcode"), or `base + 2`
  for the word form (skipping the two-byte extension word that was
  read but whose value goes unused).

**The extension word is always read when the displacement byte is
`0x00`, regardless of whether the branch will end up taken.** This
matches real MC68000 hardware: instruction words (including any
extension word an opcode's own encoding requires) are fetched as part
of the instruction fetch itself, before the condition is even
evaluated - a bus fault reading that word would occur independent of
the CCR's contents. `resolve_conditional_branch` therefore performs
the extension-word read unconditionally whenever `disp_byte == 0`, and
only branches on `condition_true` afterward, to decide which of the
two resulting pc values to commit. Two dedicated tests
(`test_bcc_word_extension_still_read_when_not_taken`,
`test_bcc_word_extension_read_failure_when_taken`) prove this
precisely: both fail identically (`AM_ERROR_INVALID_ARGUMENT`,
`cpu` fully unchanged), regardless of which CCR state was used.

## CCR effects

Bcc **reads** N/Z/V/C (the specific subset each condition needs) but
**writes** none of them, and does not touch X either - `sr` is
byte-identical before and after, in both the taken and not-taken
cases. The same "no CCR effect at all" shape BRA established (R0020),
now on an instruction whose *behavior* genuinely depends on the CCR's
contents - `test_bcc_does_not_modify_sr_when_taken` and
`..._when_not_taken` both verify this explicitly, since it would be a
believable bug for a careless implementation to accidentally
recompute N/Z the way every prior data-processing instruction does.

## Fourteen formulas, one shared branch/no-branch mechanism

`resolve_conditional_branch(cpu, memory, opcode, condition_true)` is
the shared, non-branching helper (the "extract once N≥2 callers exist"
idiom `set_nz_flags` established, R0005) performing the base/
displacement/extension-word/taken-vs-not-taken computation identically
for all fourteen conditions. Each of the fourteen dispatch-table
handlers (`handle_bhi` through `handle_ble`) supplies only its own
one-line `condition_true` expression, read directly from `cpu->sr`'s
already-defined `AM_CPU_SR_N/Z/V/C` bits - no handler branches on the
opcode's own condition field at runtime; ADR-0007's "no shared/
branching handlers" is preserved at the dispatch level (which handler
runs is decided purely by mask/match).

**`handle_bra` (R0020) is deliberately NOT refactored to call this new
helper**, even though BRA's own case is trivially "always
`condition_true`." A few duplicated lines in
`resolve_conditional_branch` were preferred over modifying an
already-frozen Release's own handler - see `docs/README.md` for the
full reasoning.

## Exhaustive, independently-computed truth-table verification

Given how safety-critical getting these fourteen formulas exactly
right is (every future conditional code path any emulated 68000
program takes depends on them), each condition receives full coverage
across all sixteen N/Z/V/C combinations - not spot-checks. The
expected result for each combination is computed by a small function
in the test file itself, deliberately phrased differently from
`am_cpu.c`'s own boolean expressions (e.g. GE's production code uses
`n == v`; the test's own `expected_ge` uses `(n && v) || (!n && !v)`)
so the test is a genuine independent re-derivation from the verified
formula table above, not a tautological mirror of the implementation.

## The R0020-anticipated correction to `test_cpu_bra.c`

R0020's own `OPCODE_BCC_LOWEST_SHAPE` (`0x6200`) and
`OPCODE_BCC_HIGHEST_SHAPE` (`0x6F00`) constants were explicitly
documented as "future regression opcodes now real" targets for
whichever Release implemented the conditional Bcc family - this
Release. Both are now real: `0x6200` is BHI's own opcode (word-
extension form, since its own displacement byte is `0x00`); `0x6F00`
is BLE's. With a freshly-`am_cpu_init`'d cpu (`sr = 0`, so `N=Z=V=C=0`)
and freshly-`am_memory_init`'d memory (the extension word defaults to
`0x0000`, giving a zero displacement):

- BHI's condition (`!C && !Z`) holds with `sr=0` - the branch is
  taken, to exactly `base` (zero net displacement): `pc = 0x22` (from
  a starting `pc = 0x20`).
- BLE's condition (`Z || N!=V`) does NOT hold with `sr=0` - the branch
  is not taken: `pc = base + 2 = 0x34` (from a starting `pc = 0x30`),
  skipping the word-extension-form instruction.

Both of `test_cpu_bra.c`'s own tests are updated in place - same test
names, same constant names, new assertions proving the real BHI/BLE
effects - the same planned-correction pattern R0013/R0014/R0015/R0018
each established, applied here within a two-Release family the same
author planned together from the start.

## What remains deferred

BSR (needs its own new mechanism: handler-initiated Memory writes,
real stack-pointer use); DBcc, Scc (share condition evaluation but
have distinct effects); JMP, JSR, RTS, RTE; any memory-addressing-mode
form of anything; odd-`pc` Address Error checking.
