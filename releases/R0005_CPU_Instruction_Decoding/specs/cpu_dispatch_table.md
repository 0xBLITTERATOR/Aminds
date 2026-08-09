# Technical Specification — CPU Opcode Dispatch Table
Release: R0005_CPU_Instruction_Decoding

## Objective
Define the `{mask, match, handler}` dispatch mechanism this Release
introduces, and why it replaces R0004's single exact-match comparison
now.

## Background

R0004's `am_cpu_execute_instruction` decoded NOP via a single
`if (opcode == AM_CPU_OPCODE_NOP)`. Its own spec,
`releases/R0004_CPU_Instruction_Cycle/specs/cpu_instruction_cycle.md`
(frozen, not edited by this Release), explicitly declined a dispatch
table and named the trigger for revisiting: "the table becomes
justified the moment a second opcode needs decoding."

## Why MOVEQ is the concrete trigger, not merely "a second opcode"

MOVEQ's encoding (`0111 rrr0 dddddddd`) requires mask/pattern matching
— `(opcode & 0xF100) == 0x7000` — a structurally different comparison
shape than NOP's plain equality. Writing NOP and MOVEQ as two
sequential, differently-shaped `if` statements inline would itself be
the ad hoc inconsistency Manifest Sec 4.6 warns against — ADR-0007
records the full reasoning and alternatives considered.

## The table

```c
typedef am_status_t (*am_cpu_opcode_handler_t)(am_cpu_t *cpu,
                                                const am_memory_t *memory,
                                                uint16_t opcode);

typedef struct am_cpu_opcode_entry {
    uint16_t mask;
    uint16_t match;
    am_cpu_opcode_handler_t handler;
} am_cpu_opcode_entry_t;

static const am_cpu_opcode_entry_t k_opcode_table[] = {
    { 0xFFFFu,                  AM_CPU_OPCODE_NOP,         handle_nop   },
    { AM_CPU_OPCODE_MOVEQ_MASK, AM_CPU_OPCODE_MOVEQ_MATCH, handle_moveq },
};
```

Private to `am_cpu.c` — nothing outside `am_cpu_execute_instruction`
needs to inspect it. NOP's exact-match behavior is represented as the
degenerate case `mask = 0xFFFF` (every bit must match), unifying both
decode shapes under one loop rather than two separate idioms.

## Handler signature

Every handler shares `(am_cpu_t*, const am_memory_t*, uint16_t
opcode)` — a mechanical consequence of a homogeneous function-pointer
array in C, not a discretionary generalization: `opcode` is exercised
immediately by `handle_moveq`, and `memory` stays `const`, matching
`am_cpu_execute_instruction`'s own unchanged public signature.
`handle_nop` ignores its unused `memory`/`opcode` parameters via
`(void)` casts; its body is byte-identical to the inline logic it
replaces (`cpu->pc += 2u; return AM_OK;`) — a pure refactor, verified
by `test_cpu_instruction_cycle.c` requiring zero edits.

## Why linear scan, not a heavier mechanism

Two rows do not justify a jump table, generated decoder, or
nibble-indexed lookup — the same "nothing yet to generalize" reasoning
ADR-0004/0005 applied to the Machine Bus question. Revisit only if/when
table size or a new decode dimension (e.g. addressing-mode sub-decoding
beneath a matched top-level opcode) makes linear scan a genuine
constraint, not before (Manifest Sec 4.6).

## Non-partial-update discipline (unchanged)

An instruction either fully commits its effect (including its `pc`
advance) or leaves `cpu` completely unmodified. This applies uniformly
across every table entry — the loop itself does not commit anything;
only a matched handler's return value determines whether the caller
observes a state change.
