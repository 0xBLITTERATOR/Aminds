/*
 * memfault.h - R0355's test-local fault-injection harness (ADR-0016
 * D8/U3).
 *
 * WHY THIS EXISTS. Until R0355, tests forced a CPU memory access to
 * fail by passing an address beyond the interim 1 KB store: the range
 * check was the injection mechanism. ADR-0016 retires that check - on
 * the historical map every address resolves to a window or to the
 * UNMAPPED convention, so no address fails any more. The 421 test
 * functions that validated ACCESSOR-FAILURE ATOMICITY (a failed access
 * leaves am_cpu_t byte-for-byte unchanged - ADR-0015 Decision 2) keep
 * their property by injecting the failure here instead: GNU ld
 * -Wl,--wrap interposition on the six timed accessors, in the test
 * binary ONLY. Nothing in src/machine knows this file exists
 * (Manifest Sec 15.7), and the machine model contains no injection
 * hook - which is precisely why the wrap harness was chosen over a
 * bus-based mechanism (ADR-0016 U3: it reaches bench suites too).
 *
 * LINKING. A suite using this harness compiles memfault.c and links
 * with -Wl,--wrap= on all six am_memory_(read|write)(8|16|32) symbols
 * (the MEMFAULT_SUITES list in CMakeLists.txt). It must NOT be linked
 * into test_cpu_timing_access_count, which already wraps the same six
 * symbols for access counting - two definitions of __wrap_* cannot
 * share a binary, and that suite counts real accesses, it never fails
 * them.
 *
 * SEMANTICS.
 *   - Exactly one fault mode is armed at a time: arming either mode
 *     replaces the other. memfault_reset() disarms everything.
 *   - memfault_fail_address(a) is PERSISTENT until reset or re-arm.
 *     Deliberate: the range check it replaces was persistent - a bad
 *     address failed on every call, not once - and migrated tests
 *     keep the closest semantics to what they proved before.
 *   - memfault_fail_nth_access(n) fails only the n-th wrapped CALL
 *     (1-based, counted from arming); every other call passes
 *     through. It fires once by construction.
 *   - A faulted call returns AM_ERROR_INVALID_ARGUMENT - the same
 *     status the retired range check returned, so migrated assertions
 *     keep their expected status unchanged - and performs NO storage
 *     transfer and NO bus cycle: the wrapper decides BEFORE
 *     delegating. For read32/write32 the decision covers BOTH word
 *     cycles (address and address+2, each masked) and fails the WHOLE
 *     call, matching how the retired range check failed whole-call -
 *     the atomicity shape the migrated tests assert.
 *   - Addresses compare MASKED to 24 bits (F-M5), because the map
 *     itself masks per cycle: arming $1000100 and accessing $000100
 *     is the same cycle address on the pins.
 *   - The storage sextet (am_memory_storage_*) is NEVER wrapped:
 *     seeding and observation stay reliable while faults are armed.
 */
#ifndef AMINDS_TESTS_MEMFAULT_H
#define AMINDS_TESTS_MEMFAULT_H

#include <stdint.h>

/* Disarms all fault injection; wrapped calls pass through untouched. */
void memfault_reset(void);

/* Arms a persistent fault: any timed accessor call touching a 16-bit
 * cycle whose MASKED address equals `address` (for 32-bit calls:
 * either word) fails whole-call with AM_ERROR_INVALID_ARGUMENT. */
void memfault_fail_address(uint32_t address);

/* Arms a counter fault: the n-th wrapped call (1-based, counted from
 * this arming) fails with AM_ERROR_INVALID_ARGUMENT; all others pass
 * through. n == 0 is equivalent to memfault_reset(). */
void memfault_fail_nth_access(unsigned n);

#endif /* AMINDS_TESTS_MEMFAULT_H */
