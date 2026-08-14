# ADD.L #imm,Dn — Semantics

## Encoding

```
1101 DDD 010 111 100
```

- Bits 15-12 (`1101`): ADD opcode class.
- Bits 11-9 (`DDD`): destination data register `Dn`.
- Bits 8-6 (`010`): opmode — long-sized register-direction (destination
  receives the result, matching every other `.L` ADD form's own
  opmode value).
- Bits 5-3 (`111`): effective-address mode field — mode 111, the
  "extended" family.
- Bits 2-0 (`100`): mode-111 sub-selector — Immediate. Continues the
  established one-per-step sequence: `000` Absolute Short (R0075),
  `001` Absolute Long (R0078), `010` PC-relative Displacement (R0081),
  `011` PC-relative Indexed (R0083), `100` Immediate (this Release).

`AM_CPU_OPCODE_ADD_L_IMM_DN_MASK = 0xF1FF`, `MATCH = 0xD0BC`.

## Operand fetch

Unlike every other addressing mode, Immediate has **no effective
address**. The two 16-bit extension words immediately following the
opcode word ARE the operand's own 32-bit value, read directly via one
`am_memory_read32(memory, cpu->pc + 2u, &b)` call — matching the real
MC68000's own big-endian, two-extension-word convention.

This is reused directly from MOVE's own R0057 finding: Musashi's
`OPER_I_32()` calls `m68ki_read_imm_32()`, which never calls any
`m68ki_get_ea_*` function — grounding the "no effective address"
determination independently for ADD as well, since the fetch mechanism
belongs to the addressing mode, not the mnemonic.

## Execution

```
a = D[Dn]
b = imm32
result = a + b
D[Dn] = result
N = result < 0
Z = result == 0
V = signed overflow of a + b
C = unsigned carry of a + b
X = C
pc += 6
```

Same ADD.L CCR formula as every other ADD mechanism since R0010 —
reused unchanged. `pc += 6` (opcode word + two 16-bit immediate
extension words), matching MOVE.L's own R0057 Immediate advancement.

## Failure mode

The single fallible operation is the immediate read itself
(`am_memory_read32` at `cpu->pc + 2`). On failure, `cpu` (all `d[]`,
`a[]`, `pc`, `sr`) is left **completely unchanged** — there is no
partial state to unwind, since the read happens before any register is
touched.

There is no separate "effective address read failure" category, since
no effective address exists for this addressing mode at all.

## No write direction

`ADD.L Dn,#imm` is not merely hardware-forbidden (as with PC-relative
destinations) — it is not even semantically well-formed. An immediate
value has no address at all to serve as a write target; there is
nothing to be an lvalue. Confirmed via Musashi's own opcode table:
Immediate never appears in any destination `<ea>` column, for any
instruction, matching the PC-relative modes' own absence but for a
genuinely distinct underlying reason.

## Register independence

No register operand of any role — not `An` (no base), not `Xn` (no
index), not even implicitly. This is the first ADD addressing-mode
handler where full A-register isolation holds trivially: nothing reads
any `a[]` slot at all.
