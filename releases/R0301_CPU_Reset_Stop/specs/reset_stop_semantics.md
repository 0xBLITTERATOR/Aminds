# R0301 — RESET and STOP Semantics

## Encoding

`RESET`: fixed single-word opcode `0x4E70`, MASK `0xFFFF`.
`STOP #imm`: fixed single-word opcode `0x4E72`, MASK `0xFFFF`, plus
one 16-bit immediate extension word.

Both sit in the `0x4E70`-`0x4E77` reserved sub-range: RESET=`0x4E70`,
NOP=`0x4E71`, STOP=`0x4E72`, RTE=`0x4E73`, `0x4E74` architecturally
unassigned (RTD is 68010+ only), RTS=`0x4E75`, TRAPV=`0x4E76`,
RTR=`0x4E77`. With this Release, the entire range is implemented or
accounted for.

## Semantics

```
RESET:
    if not Supervisor: raise Privilege Violation (vector 8)
    pc += 2
    # (real hardware: pulses the external RESET line - out of scope)

STOP #imm:
    if not Supervisor: raise Privilege Violation (vector 8)
    new_sr = read16(pc + 2)
    sr = new_sr   # the FULL word, including the system byte
    pc += 4
    # (real hardware: also halts fetching until interrupt/trace - out of scope)
```

## Scope Boundary, Stated Precisely

| Real hardware effect | In scope? |
|---|---|
| RESET: privilege check | Yes |
| RESET: pulse external RESET line | No - no bus/peripheral model exists |
| STOP: privilege check | Yes |
| STOP: load `sr` from immediate | Yes |
| STOP: halt fetching until interrupt | No - no continuously-running instruction loop exists (ADR-0006) |

Both "No" rows are not implementation gaps discovered after the fact
— they are direct, disclosed consequences of scope boundaries this
codebase's own `am_cpu_execute_instruction` documentation has stated
since R0004 (single-call decode-execute, not a running loop) and the
Manifest's own Sec 20.1/20.3 (no external bus/peripheral modeling
until a later milestone).

## CCR

RESET does not touch any CCR bits (or any register at all beyond
`pc`). STOP replaces `sr` in its entirety, including the CCR portion
— unlike RTR's own partial (CCR-only) restore, STOP's own load is a
full-word replacement, matching RTE's own `sr` handling shape but via
an immediate operand rather than a stack pop.

## PC Advancement

RESET: `+2` (opcode word only). STOP: `+4` (opcode word + one 16-bit
immediate extension word).
