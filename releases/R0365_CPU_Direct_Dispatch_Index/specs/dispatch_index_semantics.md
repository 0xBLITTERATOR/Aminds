# R0365 — Technical Specification: the Direct Dispatch Index

Binding on Gate 3. Authority: ADR-0018. Where this is silent, the
current dispatcher's observable behaviour governs — it is what is
being preserved.

## 1. The structure

```c
/* row_number + 1; 0 means "no row". Caps the table at 65,535 rows. */
static uint16_t g_dispatch_index[65536];
static int g_dispatch_index_built;
```

131,072 bytes in `.bss`. Both objects live in `am_cpu.c`, are `static`,
are never exposed (§15.7), and **must not be placed inside
`am_cpu_t`** — `machine_state_equal` walks `am_machine_t`'s members, so
their exclusion from state comparison is a property of placement.

## 2. The build

Called from `am_cpu_init`, **after** the `cpu == NULL` check, behind
`g_dispatch_index_built`. `am_cpu_init` otherwise behaves exactly as
today: it `memset`s the CPU, sets `initialized`, and returns `AM_OK` on
every call. Only the build is guarded.

The builder is defined next to `k_opcode_table`; `am_cpu_init` reaches
it via a **forward declaration** immediately above `am_cpu_init`.
Relocating `am_cpu_init` is forbidden (§6.5).

Algorithm, normative — free-bit subset enumeration, NOT a
1,394 × 65,536 double loop:

```c
for each row r (ascending):
    if ((r.match & (uint16_t)~r.mask) != 0u) -> defect, see Sec 3
    free = (uint16_t)~r.mask;
    sub  = 0u;
    do {
        op = (uint16_t)(r.match | sub);
        if (g_dispatch_index[op] == 0u) {
            g_dispatch_index[op] = (uint16_t)(row_number + 1u);
        } else {
            /* first writer wins - see Sec 3 */
        }
        sub = (uint16_t)((sub - free) & free);
    } while (sub != 0u);
```

Total writes = number of covered opcodes = **44,944**. Measured build
time **28.7 µs**, once per process. The naive double loop is 91 M
operations and is explicitly not what is specified.

No libc: the build must not call `memset`/`memcpy` (the target links
`-nostdlib -ffreestanding -fno-builtin`). `.bss` arrives zeroed —
on the host by C's static-storage guarantee, on the Raspberry Pi 4 by
`src/hal/rpi4/boot.S` zeroing `__bss_start`..`__bss_end` before
`kernel_main`, with `link.ld` marking `.bss (NOLOAD)`.

## 3. Two defect conditions, and what happens

- **`match` bits outside `mask`.** Such a row is unreachable under
  `(op & mask) == match` and reachable under subset enumeration: it
  would go from dead code to live dispatch, silently. Zero rows violate
  it today. The build **skips such a row entirely** (preserving the
  linear scan's behaviour exactly), and a host test fails `verify`.
- **A collision** (an entry already written). **First writer wins**, so
  a defective table can never change the machine's behaviour — this is
  byte-for-byte ADR-0007's first-match-wins. A host test fails
  `verify`.

Neither uses `assert()` (unused project-wide; compiled out under
`NDEBUG`, i.e. exactly the Release build Gate 4 measures on), neither
prints, and neither changes `am_cpu_init`'s signature or contract.
This is deliberate **double entry** with R0361's source-parsing
assertion, not duplication.

## 4. The dispatcher

Everything before the table lookup is unchanged: the `NULL` and
`initialized` guards, the odd-`pc` Address Error, the
`am_memory_read16` fetch and its failure propagation. Then:

```c
row = g_dispatch_index[opcode];
if (row == 0u) {
    return AM_ERROR_OPCODE_NOT_IMPLEMENTED;   /* cpu untouched */
}
entry = &k_opcode_table[row - 1u];
status = entry->handler(cpu, memory, opcode);
if (status == AM_OK && entry->publishes_timing == 0u) {
    timing_publish(cpu, (uint16_t)AM_CPU_TIMING_KIND_UNAVAILABLE, 0u, 0u, 0u);
}
return status;
```

The UNAVAILABLE write **stays behind `status == AM_OK`** — pre-writing
it would mutate the CPU on failure paths and break the
untouched-on-failure contract. The now-unused loop variable must be
removed (`-Wextra -Werror`).

## 5. Acceptance tests

1. **Full-opcode-space identity.** For all 65,536 opcodes, the
   dispatcher's observable behaviour is identical to first-match over
   `k_opcode_table` computed independently: same `am_status_t`, same
   `am_cpu_t` bytes, same memory. Explicitly including **`0x23FA`** —
   the table's only `publishes_timing == 0` row, so the only opcode
   exercising the UNAVAILABLE write — at least one odd-`pc` Address
   Error path, and at least one of the **20,592** uncovered opcodes.
   This is ADR-0014 Decision 4's independent second record for the
   index, and it must read the table independently rather than through
   the index.
2. **Whole-table disjointness and the match-outside-mask guard**, owned
   by this release rather than inherited from `test_cpu_move_matrix.c`
   (which remains as corroborating double entry).
3. **The timed guest** (R0362) re-run: step count and total colour
   clocks bit-identical to the pre-change values 26,916,013 and
   134,782,605.
4. `verify` green in **both** Debug and Release.

## 6. Zero-diff

Expected non-empty: `src/machine/am_cpu.c`, a new test file,
`CMakeLists.txt` (the new suite only), `tests/bench/` (the committed
benchmark), this release folder. **Zero-diff explicitly including
`k_opcode_table` itself** — no reordering, no row edits — plus
`include/aminds/am_cpu.h`, every other suite, `am_memory.*`,
`am_bus.*`, `am_timing.*`, `am_chipset.*`, `am_machine.*`,
`src/hal/**`, `src/bootstrap/**`, every other release folder.
