# R0356 — Technical Specification: the Bus Access Class

Authority: ADR-0016 (Accepted subject to ratification) Decision 3 and
union conditions U5/C4/C7; ADR-0016 Decision 1's normative class
column. Binding on Gate 3.

## 1. The enum (am_bus.h)

```c
typedef enum am_bus_access_class {
    AM_BUS_ACCESS_ARBITRATED,
    AM_BUS_ACCESS_UNCONDITIONED
} am_bus_access_class_t;
```

## 2. The signature

`am_bus_cpu_cycle(am_bus_t *bus, uint32_t address, int is_write,
am_bus_width_t width, am_bus_access_class_t cls)`.

`cls` is validated EXACTLY as `width` is: any value outside the
enumeration returns `AM_ERROR_INVALID_ARGUMENT` before any machine
time moves — never defaulted or clamped (C7). The existing
argument-validation test in test_machine_timed_bus.c gains the
matching probe `(am_bus_access_class_t)7`.

## 3. The one new branch (am_bus.c)

Order per call, preserving R0352's engine end to end:
(1) validation complete; (2) `settle_debt` — BOTH classes consume the
previous grant's debt first; (3) the eligibility loop runs ONLY for
`ARBITRATED`; `UNCONDITIONED` proceeds straight to the grant;
(4) grant: `cpu_word_cycles++`, `cycle_cck_debt = AM_BUS_CYCLE_CCK` —
IDENTICAL for both classes (U5). What the class changes is only
whether the eligibility loop runs; debt, transfer timing and
accounting are one engine. `am_bus_instruction_boundary`, `settle`,
`elapse`: untouched.

## 4. Memory passes the class per window (am_memory.c)

The normative window table gains the ADR-0016 D1 class column:
CHIP → ARBITRATED; custom registers $DFF000–$DFFFFF → ARBITRATED
(H-M7, an inference — C8); ROM → UNCONDITIONED (H-4's convention,
settled by the ADR); CIA pages → UNCONDITIONED (H-M4, until the E
clock exists); every other DEVICE placeholder and ALL UNMAPPED space →
UNCONDITIONED. The class of a 16-bit cycle is the class of the window
its own masked CYCLE ADDRESS resolves to (the per-byte seam
composition of R0355 does not split a cycle's class — one cycle, one
grant, one class; disclosed). Bench posture (bus == NULL) unchanged.

## 5. Acceptance additions

1. test_machine_timed_bus.c: the `(am_bus_access_class_t)7` rejection
   probe beside the width probe; existing calls updated to pass
   `AM_BUS_ACCESS_ARBITRATED` (the R0352 behaviour, unchanged).
2. test_memory_map.c: the two R0355 scheduled expiries updated — ROM
   and CIA reads entered at an ODD slot now cost 2 CCK, not 3, cited
   to this Release and ADR-0016 D3; chip's odd-slot cost stays 3
   (a NEW assertion, so ARBITRATED-still-waits is pinned beside
   UNCONDITIONED-does-not).
3. test_memory_map.c, the U5 observable: with a composed machine and
   pc in ROM (NOP image via load_rom), one am_machine_step from an
   even slot costs exactly 2 CCK — fetch grant 2, boundary charge
   4/2 − 2·1 = 0. A class that failed to count would charge 4. Also
   asserted: `cpu_word_cycles` increments across an UNCONDITIONED
   grant.
4. Custom-register window: an odd-slot read at $DFF002 costs 3 CCK
   (ARBITRATED by H-M7) — pinned so the inference is test-visible.

## 6. Zero-diff for Gate 4

Expected non-empty: `am_bus.h/.c`; `am_memory.c` (table class column
+ the one call site); `am_memory.h` (ONLY its header comment's
interim-posture paragraph, which names R0356 as its closer);
`test_machine_timed_bus.c` (two call sites + one probe);
`test_memory_map.c` (Sec 5 additions). Zero-diff: `am_cpu.*`,
`am_timing.*`, `am_chipset.*`, `am_machine.*`, `am_status.h`,
`src/hal/**`, `src/bootstrap/**`, every other release folder, the
state files, CMakeLists.txt.
