# Technical Specification — Immediate SR Semantics
Release: R0282_CPU_Immediate_Sr

## Objective

Define the exact behavior of `ANDI #imm,SR`, `ORI #imm,SR`, and
`EORI #imm,SR`, per Manifest Sec 4.3.1 (Motorola MC68000 Family
Programmer's Reference Manual as Authorized Technical Ground Truth).

## Encoding, derived by cross-check against the already-frozen CCR forms

The CCR and SR forms share the same fixed-destination shape (mode
111, reg 100, `MASK=0xFFFF`) and differ in exactly one bit: bit 6
(`0x0040`), the size field's high bit — `0` for the byte-sized CCR
operand, `1` for the word-sized SR operand.

```
             CCR (R0268)    SR (R0282)
ORI  #imm,x  0x003C          0x007C
ANDI #imm,x  0x023C          0x027C
EORI #imm,x  0x0A3C          0x0A7C
```

Both share `MASK=0xFFFF` — fully exact-match, no free bits — so no
table-insertion-order adjacency hazard exists between the CCR and SR
forms of the same mnemonic, or between any two SR forms of different
mnemonics.

## `handle_{ori,andi,eori}_w_sr`

1. Call `enforce_supervisor_or_raise_privilege_violation(cpu, memory,
   &status)` as the literal FIRST statement. If it returns nonzero,
   return `status` immediately — the immediate extension word is
   never read, `sr` is never touched.
2. Read the 16-bit immediate extension word at `cpu->pc + 2`. If this
   fails, `cpu` is completely untouched (Supervisor was already
   confirmed set at this point, so this is a plain fallible-read
   failure, not a privilege failure).
3. Bitwise-combine the FULL 16-bit immediate with the FULL 16-bit
   `cpu->sr` using the mnemonic's own operator (`|`, `&`, `^`). The
   combined value becomes the new `cpu->sr` directly — no
   byte-truncation, unlike the CCR forms' own `& 0x00FFu` step.
4. `cpu->pc += 4` (opcode word + one 16-bit immediate extension word,
   same shape as the CCR forms).

## The one genuine semantic difference from the CCR forms

Because the full `sr` is the operand, Trace, Supervisor, and the
interrupt priority mask are all live — not preserved-verbatim upper
bits the way the CCR forms treat them. In particular, `ANDI #imm,SR`
executed IN Supervisor mode with an immediate whose own bit 13
(`AM_CPU_SR_SUPERVISOR`) is clear genuinely demotes the CPU to User
mode as part of this single instruction's own effect — real,
documented MC68000 behavior. The handler does not special-case or
reject this: it simply writes all 16 bits of the combined result, and
every already-Supervisor-bit-driven mechanism in this codebase (the
`am_cpu_get_a7`/`set_a7` alias) picks up the change naturally on its
own next read. This is confirmed directly by
`test_andi_sr_can_demote_itself_out_of_supervisor_mode`.

## Privilege enforcement, reusing R0281's own helper verbatim

Each handler is the "second privileged instruction" (times three)
`enforce_supervisor_or_raise_privilege_violation`'s own R0281 doc
comment anticipated. The check-first ordering is identical to
`handle_rte`'s own: a violating call is fault-class behavior (the
instruction never begins executing), so the pushed pc is the
SR-instruction's own unadvanced address, matching ILLEGAL/RTE, not
TRAP. The helper itself is completely unmodified by this Release —
zero changes to its own implementation, only three new call sites.

## Non-goal: no memory-form destination

Confirmed via Gate 0 research: SR is always a register-implicit
destination on real MC68000 hardware for these three mnemonics — no
`<ea>`-addressed memory form exists, ever. This Release therefore has
no addressing-mode dimension at all.
