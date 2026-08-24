# R0358 — Technical Specification: the Slow RAM Configuration

Authority: ADR-0016 (ratified) Decisions 1/7 and the written
configuration decision of 2026-08-24. Binding on Gate 3.

## 1. Constants, storage, kind (am_memory.h/.c)

```c
#define AM_MEMORY_SLOW_SIZE  (512u * 1024u)
#define AM_MEMORY_SLOW_BASE  0xC00000u
    unsigned char slow[AM_MEMORY_SLOW_SIZE];  /* after rom[] */
    AM_MEMORY_REGION_SLOW                      /* new region kind */
```
Window table row: `{ 0xC00000u, 0xC7FFFFu, SLOW, ARBITRATED }`, cited
to F-M1 ("Internal expansion (slow) memory (on some systems)"),
ADR-0016 D1/D7's "when configured" provision, and the ratification.
$C80000–$D7FFFF remains UNMAPPED fall-through, comment updated. The
CHIP row is byte-identical to R0355's.

## 2. Semantics — the CHIP pattern, verbatim

SLOW is storage: timed reads/writes transfer `slow[]`; the storage
sextet reads AND writes it (it is RAM — seeding is legal); ARBITRATED
class (H-3 even-slot contention); 24-bit masking, per-byte seam rule,
memfault, and the overlay ($000000–$03FFFF only) all apply unchanged
by construction. `am_memory_init` zero-fills it; reset preserves it.

## 3. State-equality completeness

Every comparison that enumerates the storage windows gains `slow`:
the four machine-suite state-equality helpers and the 38 inline
determinism `memcmp(chip)+memcmp(rom)` sites (uniform idiom). The
whole-struct `memcmp(&memory_before, &memory, sizeof)` sites cover it
automatically.

## 4. Frame budget (P1-R4 continuation)

am_memory_t grows to ~1.25 MiB; am_machine_t follows. Frames holding
several machines may now exceed the 4,500,000-byte guard. Remedy IN
THIS ORDER: (a) convert offending locals to `static` (the established
test_machine_timed_bus precedent for large instances); (b) only if a
frame is irreducible, raise the guard with the new measured worst
case recorded. The 8 MiB host-stack note stands.

## 5. Acceptance (test_memory_map.c)

1. Group 1's $C00000 row probe REWRITTEN (it asserted "UNMAPPED, slow
   absent in reference config" — expired by this configuration, cited)
   to a storage roundtrip; $C80000 probe stays UNMAPPED.
2. New group: slow roundtrips (storage+timed) at $C00000 and $C7FFFE;
   $C80000/$D7FFFE conventions + sextet errors; odd-slot 3-CCK
   arbitration pin; sextet write legal and 0-CCK with a bus; masking
   probe ($1C00100 → $C00100); overlay-ON non-interaction; the
   $C7FFFF seam word (slow last byte + $C80000's $00).
3. Group 7 sizeof updated: both bounds now include SLOW_SIZE, and a
   `sizeof(slow) == AM_MEMORY_SLOW_SIZE` assert, cause-commented.

## 6. Zero-diff for Gate 4

Expected non-empty: am_memory.h/.c; test_memory_map.c; the
state-equality/determinism test files (Sec 3); any file whose frames
Sec 4 converts. Zero-diff: am_cpu.*, am_bus.*, am_timing.*,
am_chipset.*, am_machine.*, am_status.h, CMakeLists.txt (unless
Sec 4(b) proves necessary — then the guard line only), src/hal/**,
src/bootstrap/**, every other release, memfault.h/.c.
