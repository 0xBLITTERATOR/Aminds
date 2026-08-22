# Technical Specification — JMP/JSR Semantics
Release: R0288_CPU_Program_Control_Jmp_Jsr

## Objective

Define the exact behavior of `JMP <ea>` and `JSR <ea>`, per Manifest
Sec 4.3.1 (Motorola MC68000 Family Programmer's Reference Manual as
Authorized Technical Ground Truth).

## Encoding

```
JSR <ea>: 0100 1110 10 mmmrrr   (base 0x4E80)
JMP <ea>: 0100 1110 11 mmmrrr   (base 0x4EC0)

JSR (An):        MASK 0xFFF8, MATCH 0x4E90
JSR (d16,An):    MASK 0xFFF8, MATCH 0x4EA8
JSR (d8,An,Xn):  MASK 0xFFF8, MATCH 0x4EB0
JSR (xxx).W:     MASK 0xFFFF, MATCH 0x4EB8
JSR (xxx).L:     MASK 0xFFFF, MATCH 0x4EB9
JSR (d16,PC):    MASK 0xFFFF, MATCH 0x4EBA
JSR (d8,PC,Xn):  MASK 0xFFFF, MATCH 0x4EBB

JMP (An):        MASK 0xFFF8, MATCH 0x4ED0
JMP (d16,An):    MASK 0xFFF8, MATCH 0x4EE8
JMP (d8,An,Xn):  MASK 0xFFF8, MATCH 0x4EF0
JMP (xxx).W:     MASK 0xFFFF, MATCH 0x4EF8
JMP (xxx).L:     MASK 0xFFFF, MATCH 0x4EF9
JMP (d16,PC):    MASK 0xFFFF, MATCH 0x4EFA
JMP (d8,PC,Xn):  MASK 0xFFFF, MATCH 0x4EFB
```

Each base plus the identical per-mode offset ladder LEA's/PEA's own
already-frozen constants establish (AI=+0x10, DI=+0x28, IX=+0x30,
AW=+0x38, AL=+0x39, PCDI=+0x3A, PCIX=+0x3B), cross-checked bit-for-bit
against PEA's own already-frozen constants (JSR/JMP share PEA's own
shape — no destination-register field — not LEA's own).

## Legal addressing forms

Both instructions reuse LEA's/PEA's own identical seven-form control-
addressing-mode set: AI, DI, IX, AW, AL, PCDI, PCIX. Dn-direct,
An-direct, postincrement, predecrement, and immediate are all
architecturally excluded — none of these can produce a meaningful
"effective address" to jump to or call.

## `handle_jmp_*`

Each handler computes the effective address using the identical
decode ladder its own same-suffixed `handle_lea_*` counterpart
already uses, then:

```c
cpu->pc = address;
```

This is a REPLACEMENT, not an addition — unlike LEA's own trailing
`cpu->pc += N` (LEA writes the address into An, not into pc itself).
No CCR effect, no register write of any kind beyond `pc`.

## `handle_jsr_*`

Each handler computes the effective address using the identical
decode ladder its own same-suffixed `handle_pea_*` counterpart
already uses, then:

1. Computes `return_address = cpu->pc + N` (N = this instruction's
   own full byte length: 2 for AI, 4 for DI/IX/AW/PCDI/PCIX, 6 for
   AL — the same N each form's own `handle_lea_*`/`handle_pea_*`
   counterpart already adds).
2. `am_cpu_get_a7(cpu, &old_a7)` — the ordinary current-mode-
   dependent A7 alias (usp in User mode, ssp in Supervisor mode), the
   same mechanism BSR/PEA already use. Deliberately NOT
   `am_cpu_raise_exception`'s own explicit-ssp targeting — JSR is an
   ordinary subroutine call, not an exception.
3. `new_a7 = old_a7 - 4`.
4. `am_memory_write32(memory, new_a7, return_address)` — on failure,
   `cpu` is completely untouched (the push failed before any state
   change).
5. `am_cpu_set_a7(cpu, new_a7)`.
6. `cpu->pc = address;` (the computed `<ea>`, NOT the return address
   — the key difference from PEA, which pushes the address and
   leaves `pc` alone via ordinary `+=`).

No CCR effect.

## The JSR/RTS relationship

JSR's own push and RTS's own pop (R0022) are exact inverses: JSR
pushes the address of the instruction following itself and jumps to
`<ea>`; RTS pops that same address back into `pc`. A dedicated
round-trip test confirms this directly.
