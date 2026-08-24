# R0355 — Test Strategy

## New suite: tests/machine/test_memory_map.c

Eight groups, mirroring specs/historical_map_semantics.md Sec 7: one
decode probe per normative-table row (each cited to its source row);
24-bit masking and the $FFFFFE wrap, both directions, plus the
$FFFFFF seam word; the ROM loading contract (oversize rejected with
prior image intact, short image zero-filled, size 0 clears, timed
writes silently ignored, storage writes reported); the DEVICE/UNMAPPED
conventions with a chip sentinel proving nothing leaks; the storage
sextet's host-API errors and its zero-CCK cost with a bus attached;
the memfault harness self-test (exact-cycle targeting, masked
comparison, whole-call 32-bit semantics, persistence, disarm, nth-call
mode); the sizeof note (ADR-0016 B2/C10); and the disclosed INTERIM
timing posture — chip and ROM both pay arbitrated timing, with the
two odd-slot parity assertions R0356 will legitimately update (a
scheduled expiry, named in the comments).

## The memfault harness: tests/machine/memfault.h/.c

Test-local `-Wl,--wrap` interposition on the six timed accessors.
`memfault_fail_address(a)` is PERSISTENT until reset/re-arm (the range
check it replaces was persistent); `memfault_fail_nth_access(n)` fires
once by construction; both fail whole-call, before any storage
transfer or bus cycle, with AM_ERROR_INVALID_ARGUMENT — the retired
check's status. Nothing in src/machine knows the harness exists
(Manifest Sec 15.7). `test_cpu_timing_access_count` must never join
MEMFAULT_SUITES: it wraps the same six symbols itself.

## Migration

63 suites link the harness (the MEMFAULT_SUITES list in
CMakeLists.txt); 703 functions arm it. The full per-function catalog,
the class definitions, and the even-EA rule are in
docs/migration_catalog.md.

## Test-running notes

`cmake --build build --target verify` — 118 suites + repository checks
+ no-dynamic-allocation + bus-discipline. Host stack must be >= 8 MiB
(the Linux default): am_memory_t is ~768 KiB and suites keep machine
instances on the stack, guarded by -Wframe-larger-than=4500000
(spec Sec 9).
