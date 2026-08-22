# R0324 — Interrupt Autovector Semantics

Full derivation and rationale live in ADR-0012
(`docs/adr/0012-autovectored-interrupt-entry.md`). This file states
the primitive's own exact contract for implementation and test
purposes.

## Signature

```c
am_status_t am_cpu_request_autovector_interrupt(am_cpu_t *cpu,
                                                 am_memory_t *memory,
                                                 uint8_t interrupt_level,
                                                 int *out_taken);
```

## Argument validation

- `cpu == NULL` → `AM_ERROR_INVALID_ARGUMENT`
- `out_taken == NULL` → `AM_ERROR_INVALID_ARGUMENT`
- `!cpu->initialized` → `AM_ERROR_NOT_INITIALIZED`
- `interrupt_level > 7` → `AM_ERROR_INVALID_ARGUMENT`

## Recognition rule

```c
current_mask = (cpu->sr & AM_CPU_SR_IPL_MASK) >> AM_CPU_SR_IPL_SHIFT;
taken = (interrupt_level == 7) || (interrupt_level > current_mask);
```

- `interrupt_level == 0`: never taken (the manual's own "no interrupt
  request" idle encoding) — a valid, guaranteed no-op, NOT an error.
- `interrupt_level == 7`: always taken, unconditionally, regardless of
  `current_mask` (the nonmaskable case — Section 6.3.2).
- Every other level (1-6): taken if and only if strictly greater than
  `current_mask`.

When NOT taken: `*out_taken = 0`; return `AM_OK`; `cpu` and `memory`
completely untouched (byte-for-byte, including every field of `cpu`).

## When taken

1. `vector_number = 24u + interrupt_level` (Table 6-2 / Section 5 of
   the M68000 User's Manual — levels 1-7 map to vector numbers 25-31,
   byte offsets `0x64`-`0x7C`).
2. Call `am_cpu_raise_exception(cpu, memory, vector_number)` —
   VERBATIM, no modification to that function. This reads the handler
   address from `vector_number * 4`, pushes the 6-byte frame (PC at
   `new_ssp+2`, the PRE-exception SR at `new_ssp+0`) onto `ssp`
   explicitly, sets Supervisor, clears Trace, and loads `pc`.
3. If that call returns anything other than `AM_OK`: return that same
   status immediately; set `*out_taken = 0`; apply NO mask update.
   `cpu` is left in whatever state `am_cpu_raise_exception`'s own
   documented failure contract leaves it (completely untouched on a
   vector-read or first-write failure; the PC half already committed
   to memory on a failing second write — both inherited unchanged).
4. On `AM_OK`: apply the interrupt-mask update as the IMMEDIATE next
   statement, with no intervening call of any kind (see ADR-0012's own
   "Implementation invariant"):

   ```c
   cpu->sr = (uint16_t)((cpu->sr & ~(uint16_t)AM_CPU_SR_IPL_MASK)
                        | (uint16_t)((uint16_t)interrupt_level
                                     << AM_CPU_SR_IPL_SHIFT));
   ```

5. `*out_taken = 1`; return `AM_OK`.

## What is NOT touched

- Supervisor (bit 13) and Trace (bit 15): already set/cleared by step
  2, via `am_cpu_raise_exception`'s own unchanged logic.
- All five CCR bits (X/N/Z/V/C, bits 4-0 of `sr`): untouched throughout
  — the mask update in step 4 only ever affects bits 10-8.
- `am_cpu_t`'s own field set: no new field.
- `am_cpu_raise_exception`'s own signature or behavior: unchanged.
- `am_machine.*`, `am_memory.*`, `src/hal/**`: zero diff.

## No pc adjustment

Unlike `handle_trap`, this primitive performs no adjustment to `cpu->
pc` before pushing it — there is no instruction length to account for.
The caller is responsible for invoking this primitive at an
instruction boundary, with `pc` already pointing at the next
instruction (Section 6.3.2: "the saved value of the program counter is
the address of the instruction that would have been executed had the
interrupt not been taken").
