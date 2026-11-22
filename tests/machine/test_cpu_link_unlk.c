/*
 * test_cpu_link_unlk.c
 *
 * Host-Side Automated Validation for R0289 - CPU Program Control:
 * LINK An,#<displacement> and UNLK An. Same tiny dependency-free
 * [PASS]/[FAIL] style as test_cpu_bsr_rts.c/test_cpu_jmp_jsr.c,
 * whose own bundled-pair structure this file mirrors.
 *
 * Unprivileged - both only ever touch "the current stack" via the
 * ordinary am_cpu_get_a7/set_a7 alias, never usp/ssp by name.
 *
 * LINK: pushes An's own current value, sets An to the post-push
 * stack pointer (a frame pointer), then separately reserves
 * displacement bytes of further stack space. UNLK: the exact inverse
 * of LINK's own two register-affecting steps (collapses the stack to
 * An's own current value, then pops the saved An value back).
 */
#include "aminds/am_cpu.h"
#include "memfault.h" /* R0355 (ADR-0016 D8): injected accessor failures */
#include "aminds/am_memory.h"
#include <string.h>
#include <stdio.h>

/* R0565 (ADR-0011 Amendment A1, A1.2 item 6, RATIFIED 2026-11-22): amended where it lives. am_cpu_execute_instruction now writes
 * cur_opcode immediately before dispatch - the stated deviation from the untouched-on-failure contract (the field is a transient
 * description of the instruction now executing, as reset_line is) - so this suite's whole-CPU "untouched" comparisons exclude that one
 * field; every other byte of am_cpu_t is still compared. trace_pending needs no exclusion: it is sampled at the top and cleared again on
 * every failed return (ADR-0087 D1). Was: memcmp over the whole am_cpu_t. */
static int r0565_cpu_cmp(const am_cpu_t *a, const am_cpu_t *b)
{
    am_cpu_t x;
    am_cpu_t y;

    memcpy(&x, a, sizeof(x));
    memcpy(&y, b, sizeof(y));
    x.cur_opcode = 0u;
    y.cur_opcode = 0u;
    return memcmp(&x, &y, sizeof(x));
}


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

static uint16_t link_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_LINK_MATCH | reg); }
static uint16_t unlk_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_UNLK_MATCH | reg); }

/* ===================== LINK ===================== */

static void test_link_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_link_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, link_opcode(3u));
    am_memory_write16(&memory, 0x00000102u, 0xFFF8u); /* displacement = -8 */
    cpu.pc = 0x00000100u;
    cpu.a[3] = 0x00001000u;
    cpu.usp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LINK A3,#-8 returns AM_OK");
    CHECK(cpu.pc == 0x00000104u, "pc advances by exactly 4");
    CHECK(cpu.a[3] == 0x000002FCu, "*** A3 becomes the post-push stack pointer (0x300-4=0x2FC) - "
          "the new frame pointer");
    CHECK(cpu.usp == 0x000002F4u, "*** usp is FURTHER adjusted by the displacement (0x2FC-8=0x2F4) "
          "- a separate step from establishing the frame pointer");
    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x00001000u, "the pushed value is A3's own OLD value (0x1000)");
}

static void test_link_a7_pushes_old_a7_and_reserves_space(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_link_a7_pushes_old_a7_and_reserves_space\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, link_opcode(7u));
    am_memory_write16(&memory, 0x00000102u, 0xFFF8u); /* displacement = -8 */
    cpu.pc = 0x00000100u;
    cpu.usp = 0x00000300u; /* A7 itself is being linked */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LINK A7,#-8 returns AM_OK");
    CHECK(cpu.usp == 0x000002F4u, "*** final usp = old_usp(0x300) - 4 (push) - 8 (displacement) "
          "= 0x2F4 - both mutations land on the SAME underlying storage since An IS A7 here");
    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x00000300u, "*** the pushed value is the OLD usp (0x300), captured before "
          "ANY mutation - not affected by A7 being both the pushed value's own source and the "
          "register being updated");
}

static void test_link_displacement_read_failure_leaves_cpu_untouched(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_link_displacement_read_failure_leaves_cpu_untouched\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, link_opcode(3u)); /* displacement word at pc+2 = 0x400 */
    cpu.pc = 0x000003FEu;
    cpu.a[3] = 0x00001000u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the displacement
        word's own address - the retired range check's rejection, injected */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the displacement-word read fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_link_push_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_link_push_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, link_opcode(3u));
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.pc = 0x00000100u;
    cpu.a[3] = 0x00001000u;
    cpu.usp = 0x00000002u; /* new_a7 = usp-4 underflows and wraps - the injected fault's target (R0355) */
    memfault_fail_address(0x00FFFFFEu); /* R0355 (ADR-0016 D8): the push's own
        first word cycle (masked usp-4) - the retired range check's rejection, injected */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the push fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_link_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_link_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, link_opcode(3u));
    am_memory_write16(&memory_b, 0x00000100u, link_opcode(3u));
    am_memory_write16(&memory_a, 0x00000102u, 0xFFF8u);
    am_memory_write16(&memory_b, 0x00000102u, 0xFFF8u);
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;
    cpu_a.a[3] = 0x00001000u;
    cpu_b.a[3] = 0x00001000u;
    cpu_a.usp = 0x00000300u;
    cpu_b.usp = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed LINK with identical starting state are byte-for-byte "
          "identical");
}

/* ===================== UNLK ===================== */

static void test_unlk_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_unlk_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, unlk_opcode(3u));
    am_memory_write32(&memory, 0x000002FCu, 0x00001000u); /* the saved old A3 value */
    cpu.pc = 0x00000100u;
    cpu.a[3] = 0x000002FCu; /* the frame pointer, as LINK would have left it */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "UNLK A3 returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no extension words");
    CHECK(cpu.a[3] == 0x00001000u, "*** A3 is restored to its own saved (pre-LINK) value");
    CHECK(cpu.usp == 0x00000300u, "*** usp collapses to the frame pointer (0x2FC) then advances "
          "past the popped word (+4 = 0x300)");
}

static void test_unlk_a7_final_sp_reflects_the_restored_value_plus_4(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_unlk_a7_final_sp_reflects_the_restored_value_plus_4\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, unlk_opcode(7u));
    am_memory_write32(&memory, 0x000002FCu, 0x00000300u); /* the saved old A7/usp value */
    cpu.pc = 0x00000100u;
    cpu.usp = 0x000002FCu; /* A7 itself is the frame pointer */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "UNLK A7 returns AM_OK");
    CHECK(cpu.usp == 0x00000304u, "*** final usp is the RESTORED value (0x300) plus 4 (0x304) - "
          "NOT simply the restored value alone, since An and the stack pointer are the SAME "
          "underlying storage when reg==7: UNLK's own final \"+4\" step compounds sequentially "
          "on top of whatever the pop step JUST wrote there, exactly matching real hardware's own "
          "\"SP <- An; An <- (SP); SP <- SP + 4\" definition applied to a single physical register");
}

static void test_unlk_pop_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_unlk_pop_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, unlk_opcode(3u));
    cpu.pc = 0x00000100u;
    cpu.a[3] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the pop fails when it runs past Memory's own range - deliberately attempted "
          "before A7 is touched at all");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_unlk_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_unlk_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, unlk_opcode(3u));
    am_memory_write16(&memory_b, 0x00000100u, unlk_opcode(3u));
    am_memory_write32(&memory_a, 0x000002FCu, 0x00001000u);
    am_memory_write32(&memory_b, 0x000002FCu, 0x00001000u);
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;
    cpu_a.a[3] = 0x000002FCu;
    cpu_b.a[3] = 0x000002FCu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed UNLK with identical starting state are byte-for-byte "
          "identical");
}

/* ===================== Round-trip: LINK then UNLK ===================== */

static void test_link_then_unlk_round_trip_restores_original_state(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_link_then_unlk_round_trip_restores_original_state\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, link_opcode(3u));
    am_memory_write16(&memory, 0x00000102u, 0xFFF8u); /* displacement = -8 */
    /* R0425 (ADR-0035): UNLK is laid down up front, at LINK's own
     * end (0x104), so the prefetch model's tail fetch-ahead reads the
     * real UNLK rather than a stale word. Writing it after LINK executed
     * relied on the pre-prefetch model (the fetch-ahead had already read
     * 0x104). This is a real two-instruction stream, the correct setup. */
    am_memory_write16(&memory, 0x00000104u, unlk_opcode(3u));
    cpu.pc = 0x00000100u;
    cpu.a[3] = 0x00001000u;
    cpu.usp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LINK A3,#-8 returns AM_OK");
    CHECK(cpu.a[3] == 0x000002FCu && cpu.usp == 0x000002F4u, "LINK's own effect matches "
          "test_link_basic's own already-verified values");

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "UNLK A3 returns AM_OK");
    CHECK(cpu.a[3] == 0x00001000u, "*** A3 is restored to its EXACT original pre-LINK value");
    CHECK(cpu.usp == 0x00000300u, "*** usp is restored to its EXACT original pre-LINK value - "
          "LINK's own push and UNLK's own pop are exact inverses for a non-A7 register, the same "
          "pairing precedent BSR+RTS and JSR+RTS already established");
}

/*
 * *** DELIBERATELY NOT TESTED AS A ROUND TRIP: "LINK A7,#d" followed by "UNLK A7" is NOT
 * expected to restore the original usp, even with displacement=0 - hand-verified and confirmed
 * directly against this codebase's own handlers before writing this comment. Once A7 becomes its
 * own frame pointer, UNLK's own final "SP <- SP + 4" step operates on whatever value the
 * immediately-preceding pop step just wrote into that SAME physical register, not on a
 * separately-remembered "original" SP - so the final usp after "LINK A7,#0; UNLK A7" starting
 * from usp=0x300 is 0x304, not 0x300 (confirmed: LINK leaves usp=0x2FC, UNLK's own pop restores
 * usp to the pushed value 0x300, then UNLK's own "+4" advances that same register to 0x304). This
 * is genuine, correct MC68000 behavior (not an emulation bug) - using A7 as its own LINK/UNLK
 * frame pointer is an unusual, self-referential pattern real code rarely uses for exactly this
 * reason. See test_link_a7_pushes_old_a7_and_reserves_space and
 * test_unlk_a7_final_sp_reflects_the_restored_value_plus_4 above for the correct, individually
 * verified single-instruction effects instead.
 */

int main(void)
{
    printf("=== Aminds CPU Program Control verification (R0289: LINK, UNLK) ===\n\n");

    test_link_basic();
    test_link_a7_pushes_old_a7_and_reserves_space();
    test_link_displacement_read_failure_leaves_cpu_untouched();
    test_link_push_failure_leaves_cpu_completely_unchanged();
    test_link_is_deterministic_across_instances();

    test_unlk_basic();
    test_unlk_a7_final_sp_reflects_the_restored_value_plus_4();
    test_unlk_pop_failure_leaves_cpu_completely_unchanged();
    test_unlk_is_deterministic_across_instances();

    test_link_then_unlk_round_trip_restores_original_state();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
