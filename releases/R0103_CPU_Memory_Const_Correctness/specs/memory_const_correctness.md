# CPU Memory API const Correctness — Specification

## Before

```c
typedef am_status_t (*am_cpu_opcode_handler_t)(am_cpu_t *cpu,
                                                const am_memory_t *memory,
                                                uint16_t opcode);

am_status_t am_cpu_execute_instruction(am_cpu_t *cpu, const am_memory_t *memory);

/* every write-direction handler: */
static am_status_t handle_move_l_dn_ai(am_cpu_t *cpu, const am_memory_t *memory, uint16_t opcode)
{
    ...
    /* am_cpu_opcode_handler_t's shared signature takes `const
     * am_memory_t *` - see am_cpu_execute_instruction's own doc
     * comment in am_cpu.h for why this handler discards const locally
     * ... */
    status = am_memory_write32((am_memory_t *)memory, address, value);
    ...
}
```

## After

```c
typedef am_status_t (*am_cpu_opcode_handler_t)(am_cpu_t *cpu,
                                                am_memory_t *memory,
                                                uint16_t opcode);

am_status_t am_cpu_execute_instruction(am_cpu_t *cpu, am_memory_t *memory);

static am_status_t handle_move_l_dn_ai(am_cpu_t *cpu, am_memory_t *memory, uint16_t opcode)
{
    ...
    status = am_memory_write32(memory, address, value);
    ...
}
```

## What does NOT change

Three functions genuinely only read Memory and correctly keep
`const am_memory_t *`, confirmed by direct inspection (not assumed):

- `am_cpu_reset` — reads the initial SSP/PC (ADR-0005).
- `resolve_conditional_branch` — the Bcc family's shared helper; only
  calls `am_memory_read16` for the displacement extension word.
- `resolve_dbcc` — the DBcc family's shared helper; only calls
  `am_memory_read16` for the same reason.

## Why this is safe

Every caller of `am_cpu_execute_instruction` (all twenty test
executables) already passes a genuinely non-const `am_memory_t`
object — no caller anywhere in the codebase ever passes a `const
am_memory_t *` into this call chain. Widening the parameter's own
mutability does not narrow what any caller can pass; it only removes
a type-level claim ("this won't be written") that was already false
at every write-direction call site. No test file requires any change.
