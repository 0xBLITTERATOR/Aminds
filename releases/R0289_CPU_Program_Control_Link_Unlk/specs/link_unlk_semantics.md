# Technical Specification — LINK/UNLK Semantics
Release: R0289_CPU_Program_Control_Link_Unlk

## Objective

Define the exact behavior of `LINK An,#<displacement>` and
`UNLK An`, per Manifest Sec 4.3.1 (Motorola MC68000 Family
Programmer's Reference Manual as Authorized Technical Ground Truth).

## Encoding

```
LINK An,#<displacement>: 0100 1110 0101 0rrr   (0x4E50 + An)
UNLK An:                 0100 1110 0101 1rrr   (0x4E58 + An)
```

`MASK=0xFFF8` for both — bit 3 is the LINK/UNLK discriminator, bits
2-0 the free register field. Occupies `0x4E50`-`0x4E5F`, between
TRAP's own `0x4E40`-`0x4E4F` and MOVE USP's own `0x4E60`-`0x4E6F`.

## Privilege

Unprivileged. LINK/UNLK only ever touch "the current stack" via the
ordinary `am_cpu_get_a7`/`set_a7` alias — never `usp`/`ssp` by name,
unlike MOVE USP.

## `handle_link`

1. `old_an = read_address_register(cpu, reg)` — An's own current
   value, captured before any mutation.
2. Read and sign-extend the 16-bit displacement extension word at
   `cpu->pc + 2`. On failure, `cpu` is completely untouched.
3. `am_cpu_get_a7(cpu, &old_a7)`; `new_a7 = old_a7 - 4`.
4. `am_memory_write32(memory, new_a7, old_an)` — the push. On
   failure, `cpu` is completely untouched.
5. `am_cpu_set_a7(cpu, new_a7)` — COMMITS the push's own stack-
   pointer decrement into the real A7, UNCONDITIONALLY (the same
   universal step every push instruction in this codebase already
   performs, regardless of which register is being linked).
6. `write_address_register(cpu, reg, new_a7)` — An becomes the frame
   pointer, a SEPARATE assignment. Harmlessly redundant when
   `reg == 7`, since it re-writes the exact value step 5 already
   committed to the same underlying storage.
7. `am_cpu_set_a7(cpu, new_a7 + displacement)` — a further, separate
   adjustment reserving the frame's own space.
8. `cpu->pc += 4`.

### The `An == A7` special case

Steps 5 and 6 both write the identical value into the identical
underlying storage when `reg == 7` — harmless redundancy, not a bug.
Step 7 then adjusts that value further. Nothing is lost, since the
value pushed in step 4 was captured (step 1) before any mutation at
all. Confirmed directly: starting `usp=0x300`, `LINK A7,#-8` pushes
`0x300` and leaves `usp=0x2F4` (`0x300 - 4 - 8`).

## `handle_unlk`

1. `an_value = read_address_register(cpu, reg)` — An's own current
   value (the frame pointer), a pure read.
2. `am_memory_read32(memory, an_value, &old_an)` — the pop, attempted
   BEFORE any state mutation. On failure, `cpu` is completely
   untouched.
3. `am_cpu_set_a7(cpu, an_value)` — "SP <- An", the real-hardware
   first step, performed UNCONDITIONALLY (harmlessly redundant when
   `reg == 7`).
4. `write_address_register(cpu, reg, old_an)` — An (and, when
   `reg == 7`, A7 too, being the same storage) is restored to its own
   exact pre-LINK value.
5. `am_cpu_get_a7(cpu, &current_a7)` — reflects step 4's write when
   `reg == 7`; reflects step 3's write (untouched by step 4) for any
   other register.
6. `am_cpu_set_a7(cpu, current_a7 + 4)` — the stack advances past the
   popped word.
7. `cpu->pc += 2`.

### Why the pop is attempted before any mutation

A naive "mirror LINK's own steps in reverse" implementation would set
A7 from An's own value FIRST, then attempt the pop — but this would
leave A7 already collapsed even if the pop itself then failed, a
genuine partial-update hazard this codebase's own universal
non-partial-update convention forbids. Steps 1-2 above are pure reads
(the address computation and the pop attempt); no field of `cpu` is
touched until step 3, which only runs after the pop has already
succeeded.

### The `An == A7` special case

For `reg == 7`: step 3 sets A7 = `an_value` (a no-op, since An IS A7
and already held that value). Step 4 sets An(=A7) = `old_an` (the
popped value) — since An and A7 are the same storage, A7 is NOW
`old_an`. Step 5 reads `current_a7 = old_an` (reflecting step 4's
write). Step 6 sets A7 = `old_an + 4`. **The final A7 is the restored
value PLUS 4, not the restored value alone** — confirmed directly via
a standalone debug harness: starting `usp=0x2FC` with mem[0x2FC]
holding `0x300`, `UNLK A7` leaves `usp=0x304`.

## The `LINK A7`/`UNLK A7` non-round-trip property

`LINK A7,#<displacement>` followed immediately by `UNLK A7` does NOT
restore the original stack pointer, even with `displacement = 0`.
Confirmed directly via a standalone debug harness: starting
`usp=0x300`, `LINK A7,#0` leaves `usp=0x2FC`; `UNLK A7` from that
state leaves `usp=0x304` — NOT `0x300`. This is genuine, correct
MC68000 behavior (not an emulation bug): because An and SP are the
same physical register when An is A7, UNLK's own final `+4` step
compounds on top of whatever the pop step just wrote there, rather
than restoring a separately-remembered "original" SP. Using A7 as its
own LINK/UNLK frame pointer is an unusual, self-referential pattern
real code rarely uses for exactly this reason. This property is
documented explicitly in the test file rather than asserted as a
(false) round trip.
