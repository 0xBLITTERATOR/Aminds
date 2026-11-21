/*
 * test_machine_skeleton.c
 *
 * Host-Side Automated Validation for R0002 - Machine Skeleton.
 * A tiny, dependency-free test "framework": each check prints
 * [PASS]/[FAIL] and the process exits non-zero on any failure, so it
 * composes with tests/verify_repository.sh exactly like R0001's checks
 * did.
 */
#include "aminds/am_machine.h"
#include <stdio.h>
#include <string.h>

static int g_failures = 0;

#define CHECK(cond, message) \
    do { \
        if (cond) { \
            printf("  [PASS] %s\n", message); \
        } else { \
            printf("  [FAIL] %s\n", message); \
            g_failures++; \
        } \
    } while (0)

/*
 * DISCLOSED REVISION (R0352, ADR-0015 Decision 8). CAUSE: from R0352 on,
 * am_machine_t contains WIRING POINTERS - memory->bus, bus->timing,
 * bus->chipset - set once by am_machine_init. Two machines at different
 * addresses necessarily hold different values there, so the two
 * cross-instance whole-struct memcmps this suite has used since R0002
 * can no longer be the determinism assertion. No attachment design
 * survives them (Gate 0 record, the wiring-pointer collision finding).
 *
 * The PROPERTY is unchanged and is still asserted: two machines fed the
 * same inputs evolve identically. It is asserted as EQUALITY OF STATE -
 * every field machine execution can change, compared field by field -
 * with the wiring excluded and its topology asserted separately by
 * machine_wiring_is_sound below. The exclusion rests on a checked fact,
 * not on an exemption. SAME-instance snapshot comparisons, which the
 * other ~48 suites use, are entirely unaffected.
 */
static int machine_state_equal(const am_machine_t *a, const am_machine_t *b)
{
    if (a->initialized != b->initialized) {
        return 0;
    }
    if (memcmp(&a->cpu, &b->cpu, sizeof(a->cpu)) != 0) {
        return 0;
    }
    if (a->memory.initialized != b->memory.initialized) {
        return 0;
    }
    if (a->memory.overlay != b->memory.overlay) {
        return 0; /* R0357: the overlay is owned decode STATE, not wiring */
    }
    /* R0355 (ADR-0016): the interim store became the historical map's
     * two storage windows - state equality compares both. */
    if (memcmp(a->memory.chip, b->memory.chip, sizeof(a->memory.chip)) != 0) {
        return 0;
    }
    if (memcmp(a->memory.rom, b->memory.rom, sizeof(a->memory.rom)) != 0) {
        return 0;
    }
    if (memcmp(a->memory.slow, b->memory.slow, sizeof(a->memory.slow)) != 0) {
        return 0; /* R0358: the third storage window */
    }
    if (memcmp(&a->timing, &b->timing, sizeof(a->timing)) != 0) {
        return 0;
    }
    if (!(am_chipset_state_equal(&a->chipset, &b->chipset) && am_paula_state_equal(&a->paula, &b->paula) /* R0519 (ADR-0067 R-PA2) */)) {
        return 0;
    }
    if (a->bus.initialized != b->bus.initialized) {
        return 0;
    }
    if (a->bus.cpu_word_cycles != b->bus.cpu_word_cycles) {
        return 0;
    }
    if (a->bus.cycle_cck_debt != b->bus.cycle_cck_debt) {
        return 0;
    }
    if (a->bus.external_ipl != b->bus.external_ipl) {
        return 0; /* R0407 (ADR-0023 D4): the expansion connector's raw
                   * drive. The bus is compared FIELD BY FIELD, so unlike
                   * the memcmp'd chipset it is covered NOWHERE until it
                   * is named here - in every one of these helpers. R0407
                   * wrote "all five"; there were seven by R0408 and are
                   * EIGHT with R0409's own suite, so the count is
                   * replaced by the predicate the ADR states it with
                   * (ADR-0025 Consequences: by predicate, not by count). */
    }
    if (a->bus.cpu_req_cck != b->bus.cpu_req_cck || a->bus.cpu_req_end != b->bus.cpu_req_end) {
        return 0; /* R0563 (ADR-0023 Amendment A2, G2 C-3): the 68000's sample point - the last bus cycle's request
                   * CCK and the step-end stamp - named here because the bus is compared field by field (R0407's
                   * predicate rule: every file that compares external_ipl compares these too). */
    }
    return 1;
}

/* The wiring topology, per instance: every pointer non-NULL and
 * referencing THIS machine's own subsystems. */
static int machine_wiring_is_sound(const am_machine_t *m)
{
    return m->memory.bus == &m->bus
        /* R0406 (ADR-0022 D3): memory's second wiring pointer, named in
         * the ADR's Consequences so every one of these helpers learns it
         * together. (R0406 wrote "all four" and there were five even
         * then; R0409, which adds the third pointer below, corrects the
         * count to the obligation it was always standing in for.)
         * Wiring, not state - the equality helper above still excludes
         * memory's pointers and this is the checked fact that licenses
         * the exclusion. */
        && m->memory.chipset == &m->chipset
        /* R0409 (ADR-0025 Consequences): memory's THIRD wiring pointer,
         * and the obligation is stated by PREDICATE - every file
         * defining this helper learns it, all eight of them. Asserted as
         * pointer IDENTITY rather than non-NULL: the hazard is not an
         * absent clock but a DIFFERENT one, diverging from the clock the
         * bus arbitrated on. */
        && m->memory.timing == &m->timing
        && m->bus.timing == &m->timing
        && m->bus.chipset == &m->chipset
        && m->bus.initialized == 1
        /* [R0563 / ADR-0023 Amendment A3 (RATIFIED by Francesco 2026-11-21, "ratifico, tutte a (Recommended)"), D-A3.3, G2 C-2:
         * the chipset's wiring pointer to Master Machine Time, read by the register-write note, asserted as pointer
         * IDENTITY (ADR-0025 Consequences' form): the hazard is a divergent clock, not an absent one. Thirteen files define
         * this helper at R0563 (grep; R0409's "all eight of them" was its own count), each amended where it lives.] */
        && m->chipset.ipl_clock_src == &m->timing;
}

static void test_init_is_deterministic(void)
{
    am_machine_t a = {0};
    am_machine_t b = {0};

    printf("test_init_is_deterministic\n");
    CHECK(am_machine_init(&a) == AM_OK, "first init returns AM_OK");
    CHECK(am_machine_init(&b) == AM_OK, "second, independent init returns AM_OK");
    /* R0352 disclosed revision, cause above: state equality replaces the
     * cross-instance memcmp, and the wiring is asserted separately. */
    CHECK(machine_state_equal(&a, &b),
          "two independently initialized machines are STATE-identical");
    CHECK(machine_wiring_is_sound(&a) && machine_wiring_is_sound(&b),
          "each machine's wiring points only into itself - the checked fact the state "
          "comparison's exclusion rests on");
}

static void test_double_init_is_rejected(void)
{
    am_machine_t m = {0};

    printf("test_double_init_is_rejected\n");
    CHECK(am_machine_init(&m) == AM_OK, "first init returns AM_OK");
    CHECK(am_machine_init(&m) == AM_ERROR_ALREADY_INITIALIZED,
          "second init on the same machine is rejected");
}

static void test_reset_is_idempotent(void)
{
    am_machine_t once = {0};
    am_machine_t twice = {0};

    printf("test_reset_is_idempotent\n");
    am_machine_init(&once);
    am_machine_init(&twice);

    CHECK(am_machine_reset(&once) == AM_OK, "first reset returns AM_OK");
    CHECK(am_machine_reset(&twice) == AM_OK, "first reset (2nd machine) returns AM_OK");
    CHECK(am_machine_reset(&twice) == AM_OK, "second reset (2nd machine) returns AM_OK");
    /* R0352 disclosed revision, same cause. */
    CHECK(machine_state_equal(&once, &twice),
          "one reset and two resets leave STATE-identical machines");
    CHECK(machine_wiring_is_sound(&once) && machine_wiring_is_sound(&twice),
          "the wiring survives reset on both machines - am_memory_reset preserves the "
          "attachment and am_machine_reset never re-wires (ADR-0015 Decision 9)");
}

static void test_step_advances_deterministically(void)
{
    am_machine_t m = {0};
    uint64_t after_first;
    uint64_t after_second;

    printf("test_step_advances_deterministically\n");
    am_machine_init(&m);
    /* Monotonic, not an exact CCK count: how much machine time one step costs
     * is ADR-0013's decision, asserted exactly - and under condition C7's
     * declared fragility - by test_timing_master_clock.c, so that R0002's own
     * lifecycle test survives the Machine Timing milestone unchanged. */
    CHECK(m.timing.cck == 0, "machine time (timing.cck) starts at 0");
    CHECK(am_machine_step(&m) == AM_OK, "first step returns AM_OK");
    CHECK(m.timing.cck > 0, "machine time has advanced after one step");
    after_first = m.timing.cck;
    am_machine_step(&m);
    after_second = m.timing.cck;
    am_machine_step(&m);
    CHECK(after_second > after_first && m.timing.cck > after_second,
          "machine time strictly increases on each further step");
}

static void test_subsystem_isolation(void)
{
    am_machine_t m = {0};

    printf("test_subsystem_isolation\n");
    am_machine_init(&m);
    /* No shared/global state exists: every field a subsystem owns lives
     * inside that subsystem's own struct, inside this machine instance. */
    CHECK(m.cpu.initialized == 1, "cpu subsystem is initialized");
    CHECK(m.memory.initialized == 1, "memory subsystem is initialized");
    CHECK(m.timing.initialized == 1, "timing subsystem is initialized");
    CHECK(m.chipset.initialized == 1, "chipset subsystem is initialized");
}

static void test_uninitialized_use_is_rejected(void)
{
    am_machine_t m;
    memset(&m, 0, sizeof(m));

    printf("test_uninitialized_use_is_rejected\n");
    CHECK(am_machine_reset(&m) == AM_ERROR_NOT_INITIALIZED,
          "reset before init is rejected");
    CHECK(am_machine_step(&m) == AM_ERROR_NOT_INITIALIZED,
          "step before init is rejected");
}

static void test_shutdown_then_reinit(void)
{
    am_machine_t m = {0};

    printf("test_shutdown_then_reinit\n");
    am_machine_init(&m);
    CHECK(am_machine_shutdown(&m) == AM_OK, "shutdown returns AM_OK");
    CHECK(am_machine_step(&m) == AM_ERROR_NOT_INITIALIZED,
          "step after shutdown is rejected");
    CHECK(am_machine_init(&m) == AM_OK, "re-init after shutdown returns AM_OK");
}

int main(void)
{
    printf("=== Aminds R0002 Machine Skeleton verification ===\n\n");

    test_init_is_deterministic();
    test_double_init_is_rejected();
    test_reset_is_idempotent();
    test_step_advances_deterministically();
    test_subsystem_isolation();
    test_uninitialized_use_is_rejected();
    test_shutdown_then_reinit();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
