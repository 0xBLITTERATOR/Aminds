# R0311 — Data-Access Alignment Semantics

## The four wrapper functions

```c
static uint8_t data_access_function_code(const am_cpu_t *cpu)
{
    return ((cpu->sr & AM_CPU_SR_SUPERVISOR) != 0u) ? 5u : 1u;
}

static am_status_t data_read16(am_cpu_t *cpu, am_memory_t *memory, uint32_t address,
                                uint16_t *out_value, int *out_trapped);
static am_status_t data_read32(am_cpu_t *cpu, am_memory_t *memory, uint32_t address,
                                uint32_t *out_value, int *out_trapped);
static am_status_t data_write16(am_cpu_t *cpu, am_memory_t *memory, uint32_t address,
                                 uint16_t value, int *out_trapped);
static am_status_t data_write32(am_cpu_t *cpu, am_memory_t *memory, uint32_t address,
                                 uint32_t value, int *out_trapped);
```

Each wrapper checks `address & 1u`. If odd: calls `am_cpu_raise_
address_error(cpu, memory, address, data_access_function_code(cpu),
is_write, 0u)` (is_instruction = 0, always — these are data
accesses), sets `*out_trapped = 1`, and returns the trap's own
status. If even: delegates to the corresponding `am_memory_*` call
unchanged, with `*out_trapped = 0`.

## Function codes: data space, distinct from R0310's program space

- `5` = supervisor data space (vs. R0310's `6` = supervisor program)
- `1` = user data space (vs. R0310's `2` = user program)

Both pairs share the same Supervisor-bit-derived selection logic; only
the resulting numeric code differs, per the standard MC68000 3-bit
function-code encoding.

## The uniform handler-conversion pattern

```c
status = data_read16(cpu, memory, address, &value, &trapped);
if (status != AM_OK) return status;
if (trapped) return AM_OK; /* the Address Error trap consumed this instruction */
```

Three lines, identical shape for all four wrapper directions/sizes.
The handler's own remaining body (register write, `pc` advance) is
skipped entirely when `trapped` is set — the trap has already
produced the correct final CPU/Memory state.

## The four converted handlers

- `handle_move_w_ai_dn` — `MOVE.W (An),Dn`: read direction, word.
  Source address = `cpu->a[reg_src]`. On trap, `Dn` is left untouched.
- `handle_move_l_ai_dn` — `MOVE.L (An),Dn`: read direction, long.
- `handle_move_w_dn_ai` — `MOVE.W Dn,(An)`: write direction, word.
  Destination address = `cpu->a[reg_dst]`. On trap, NOT ONE byte is
  written at the destination — the check fires before any Memory
  access is attempted.
- `handle_move_l_dn_ai` — `MOVE.L Dn,(An)`: write direction, long.

None of the four have auto-modify (postincrement/predecrement)
addressing — plain Address Register Indirect only — so there is no
side-effect-commit-on-trap question for this specific slice (deferred
to whichever future handler in the rollout first combines auto-modify
with a checked access).

## Byte accesses: correctly exempt

Real MC68000 hardware imposes no alignment constraint on byte-sized
Memory accesses. `handle_move_b_dn_ai`/`handle_move_b_ai_dn` and every
other byte-sized handler are untouched by this Release and correctly
have no wrapper call.

## Extension-word and vector-table reads: correctly exempt

Every extension-word read happens at `cpu->pc + even offset`, with
`pc` itself guaranteed even at handler entry (R0310's own
instruction-fetch check). Vector-table reads happen at `vector * 4`.
Neither path can ever produce an odd address — only a COMPUTED
effective address (the four converted handlers' own `An`-derived
address) can be odd, so only those call sites are wrapped.

## The pushed `pc`: a disclosed, deterministic choice

The four converted handlers never advance `cpu->pc` before their own
Memory access succeeds (the codebase's own long-established
discipline). This means the frame's own pushed `pc` is always exactly
the faulting instruction's own address — fully deterministic. Real
hardware's own mid-instruction value is less deterministic (Musashi
itself pushes its own mid-instruction `REG_PC`, which can vary by
implementation detail); this codebase's own choice trades a small
amount of hardware fidelity for a genuinely more debuggable, fully
reproducible frame — stated explicitly here and in ADR-0011, not left
implicit.
