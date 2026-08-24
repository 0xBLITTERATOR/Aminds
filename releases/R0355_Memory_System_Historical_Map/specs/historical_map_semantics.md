# R0355 — Technical Specification: the Historical Address Map

Authority: ADR-0016 (Accepted subject to ratification) Decisions 1, 2,
6, 8, B2/C10, and the union conditions U1/U2/U3/U6/U7/U13. This spec is
binding on Gate 3; where it is silent, the ADR's normative window table
governs.

## 1. `am_memory_t`

```c
#define AM_MEMORY_CHIP_SIZE  (512u * 1024u)
#define AM_MEMORY_ROM_SIZE   (256u * 1024u)
#define AM_MEMORY_ROM_BASE   0xFC0000u
/* AM_MEMORY_INTERIM_SIZE is RETIRED - no compatibility alias. */

typedef struct am_memory {
    int initialized;
    struct am_bus *bus;                       /* unchanged, R0352 */
    unsigned char chip[AM_MEMORY_CHIP_SIZE];  /* $000000-$07FFFF */
    unsigned char rom[AM_MEMORY_ROM_SIZE];    /* $FC0000-$FFFFFF, read-only on the timed path */
} am_memory_t;

am_status_t am_memory_load_rom(am_memory_t *memory,
                               const unsigned char *data, uint32_t size);
```
`load_rom`: host-level, untimed; `size > AM_MEMORY_ROM_SIZE` rejected
(`AM_ERROR_INVALID_ARGUMENT`), never truncated; copies `size` bytes,
zero-fills the remainder; NULL data with size>0 rejected; size 0 legal
(clears to zeros).

## 2. The resolver — per 16-bit cycle, never per accessor (U1)

```c
typedef enum am_memory_region_kind {
    AM_MEMORY_REGION_CHIP, AM_MEMORY_REGION_ROM,
    AM_MEMORY_REGION_DEVICE, AM_MEMORY_REGION_UNMAPPED
} am_memory_region_kind_t;
/* internal: kind + byte offset into the backing array (storage kinds) */
```
Resolution of ONE cycle's address: `a &= 0x00FFFFFFu` first (F-M5),
then match against ADR-0016 D1's normative window table (a static
const table in `am_memory.c`, one row per window, in ascending order,
covering the full 16 MB — the table IS the ADR's table, each row
commented with its source row). The resolved window's extent is the
array bound; there is no other range check. A 32-bit access resolves
each of its two word cycles independently: at $FFFFFE the first word is
ROM's last word, the second wraps to $000000 (chip) — the 24-bit bus's
own behaviour, asserted by test.

## 3. The six timed accessors

Order per cycle (preserving R0352's atomicity contract): (1) null/init
validation only — the range check is retired; (2) for each 16-bit
cycle: mask, resolve, then if a bus is attached
`am_bus_cpu_cycle(bus, masked_address, is_write, width)` (signature
UNCHANGED in this release — the class arrives with R0356; interim: all
windows arbitrated, disclosed), on non-AM_OK propagate with NO
transfer; then the transfer by kind:
- CHIP: read/write `chip[offset]`.
- ROM: read `rom[offset]`; **write: silently ignored, AM_OK** (H-M5 —
  the timed path keeps hardware's silence).
- DEVICE / UNMAPPED: **read returns $00 per byte / $0000 per word
  (H-M1/H-M3), write silently ignored, AM_OK.**
`read32`/`write32` remain two word cycles, low address first, each with
its own mask+resolve+grant+transfer; `*out_value` written only after
both words (existing contract).

## 4. The storage sextet — host API, errors on non-storage (U6/C7)

Same resolver. CHIP read/write and ROM read behave as raw storage.
**ROM write, DEVICE any, UNMAPPED any: return
`AM_ERROR_INVALID_ARGUMENT`** (the "distinct status" — Gate 1 names it
here: no new enum member; the doc comment states the meaning). A
silently discarded seed is a test that proves nothing. This amends
ADR-0015 D3's "byte-identical" wording — the §24.2 disclosure lands in
`am_memory.h`'s sextet doc block, citing ADR-0016 U8.

## 5. The `-Wl,--wrap` fault-injection harness (U3) — test-local

New files `tests/machine/memfault.h` / `memfault.c` (linked ONLY into
suites that need injection):
```c
void memfault_reset(void);                       /* no faults armed */
void memfault_fail_address(uint32_t address);    /* any accessor touching
    a cycle whose MASKED address == address fails with
    AM_ERROR_INVALID_ARGUMENT, before any storage transfer */
void memfault_fail_nth_access(unsigned n);       /* the n-th wrapped call
    (1-based) fails; others pass through */
```
Implementation: `__wrap_am_memory_read8/16/32`, `__wrap_...write8/16/32`
consult the armed state, else tail-call `__real_am_memory_*`. For
read32/write32 the wrapper decides BEFORE delegating (the fault is
whole-call, matching how the retired range check failed whole-call —
preserving the atomicity semantics the 421 tests assert). CMake: a list
`MEMFAULT_SUITES`; each listed test target compiles `memfault.c` and
links with
`-Wl,--wrap=am_memory_read8,... (all six)`. Nothing in `src/machine/`
knows the harness exists (§15.7).

## 6. The migration (D8/C2) — rules, not vibes

Gate 0 of this release = the enumeration: grep the test tree for the
out-of-range patterns (addresses ≥ $400/beyond-store idioms used to
force accessor failure) and classify every hit:
(a) **failure-atomicity tests** (the 421): arm `memfault_fail_address`
    (or `_nth`) instead of using a big address; keep the SAME
    assertions (error status; `am_cpu_t`/memory byte-unchanged); a
    test that becomes vacuous is a defect, not a migration;
(b) **memory-API argument tests** (the old `> AM_MEMORY_INTERIM_SIZE`
    rejections): rewritten as the NEW contracts — masking/wrap
    behaviour, unmapped-convention reads, storage-sextet errors — each
    with a comment naming ADR-0016;
(c) **incidental big addresses** in valid flows: now valid chip RAM —
    adjust expected values if the test assumed failure.
Every edit carries `/* ADR-0016 */`-style cause comments. The
enumeration list (file → functions → class a/b/c) goes in this
release's docs/.

## 7. New suite: `tests/machine/test_memory_map.c`

1. Window decode: one probe per normative-table row (read via storage
   sextet where storage; convention where not), each cited to its row.
2. Masking: timed read16 at $1000100 equals chip $000100; wrap: read32
   at $FFFFFE straddles ROM-end/chip-start (assert both halves).
3. ROM: load_rom (full, short+zero-fill, oversize rejected, size 0);
   timed ROM read returns image; timed ROM write AM_OK + no effect;
   storage ROM write errors + no effect.
4. Conventions: DEVICE and UNMAPPED reads $0000/AM_OK at
   representative windows (CIA-A, custom registers, $BF0000 gap,
   autoconfig); writes AM_OK + nothing stored anywhere.
5. Sextet errors on non-storage; seeding chip via sextet with bus
   attached costs 0 CCK (re-assertion).
6. Harness self-test: armed address fails exactly the targeted cycle,
   real path untouched before it; disarm restores.
7. Stack note asserted: a test that verifies `sizeof(am_memory_t)` is
   what the docs claim, and the suite's own frame budget documented.
8. Timed-path interim: a chip access and a ROM access both pay
   arbitrated timing this release (disclosed; changes at R0356 — the
   test says so in its comment).

## 8. Zero-diff for Gate 4

`include/aminds/am_cpu.h`, `src/machine/am_cpu.c`, `am_bus.h/.c`,
`am_timing.*`, `am_chipset.*`, `am_status.h`, `src/hal/**`,
`src/bootstrap/**`, `docs/**`, `releases/**` (other than this folder),
the state files. Expected non-empty: `am_memory.h/.c`, CMakeLists.txt,
`tests/machine/` (the new suite, the harness, the migrated files),
possibly the state-equality helpers' `memory.data`→`chip` references in
the composed suites (rename fallout — cause-commented).

## 9. Compiler guard (P1-R4)

Add `-Wframe-larger-than=4500000` to test-target compile options (the
measured worst frame ≈3.0 MiB; the guard catches pathological growth
without breaking the measured legitimate cases). Record the required
host stack (≥ 8 MiB default) in the test-running notes.
