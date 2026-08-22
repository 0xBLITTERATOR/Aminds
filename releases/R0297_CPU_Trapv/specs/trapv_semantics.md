# R0297 — TRAPV Semantics

## Encoding

`TRAPV`: fixed single-word opcode `0x4E76`, MASK `0xFFFF`. No operand
fields at all.

Reserved single-word-opcode sub-range: RESET=`0x4E70`, NOP=`0x4E71`,
STOP=`0x4E72`, RTE=`0x4E73`, `0x4E74` architecturally unassigned,
RTS=`0x4E75`, TRAPV=`0x4E76`, RTR=`0x4E77`. RESET and STOP remain
genuinely unimplemented (privileged, deliberately deferred).

## Semantics

```
if (sr & V) == 0:
    pc += 2       # genuine no-op
else:
    return_pc = pc + 2
    pc = return_pc          # temporarily, so raise_exception pushes the right value
    am_cpu_raise_exception(cpu, memory, 7)
```

`am_cpu_raise_exception` (R0279) handles the rest: reads the vector
7 handler address from `7*4 = 0x1C`, pushes the pre-exception `sr`
and the return `pc` as a 6-byte frame onto `ssp`, sets Supervisor and
clears Trace, and jumps to the handler address.

## Comparison with TRAP and ILLEGAL

| | TRAP #n (R0280) | TRAPV (R0297) | ILLEGAL (R0279) |
|---|---|---|---|
| Trigger | Always | Conditional (`V` set) | Always |
| Vector | 32-47 (`#n`) | 7 (fixed) | 4 (fixed) |
| Pushed `pc` | Address of NEXT instruction | Address of NEXT instruction | Address of ILLEGAL itself |
| "Never completes" semantics? | No | No (when it doesn't trap, it truly completes) | Yes |

## PC Advancement

`+2` when `V` is clear (a genuine, complete instruction). When `V` is
set, `pc` is entirely replaced by the vector 7 handler's own address,
the same as any other exception entry.

## No New Undefined-Flag or Register-Access Question

Unlike R0293's own ABCD/SBCD or R0296's own RTR, this Release
introduces no new CCR resolution or register-access pattern: TRAPV
reads `sr`'s own `V` bit (already fully defined) and, when it traps,
reuses `am_cpu_raise_exception`'s own already-proven mechanics
verbatim, exactly the same way TRAP already does.
