/*
 * test_cpu_move_usp.c
 *
 * Host-Side Automated Validation for R0283 - CPU Move USP:
 * MOVE An,USP (0x4E60-0x4E67) and MOVE USP,An (0x4E68-0x4E6F). Same
 * tiny dependency-free [PASS]/[FAIL] style as every prior
 * test_cpu_*.c file.
 *
 * Both directions are privileged: each calls
 * enforce_supervisor_or_raise_privilege_violation (R0281) as its own
 * literal first statement, raising Privilege Violation (vector 8) if
 * Supervisor is clear. Pure register-to-register - no <ea> decoding,
 * no extension words.
 */
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
#include <string.h>
#include <stdio.h>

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

static uint16_t move_an_usp_opcode(uint8_t reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_AN_USP_MATCH | (reg & 0x07u)); }
static uint16_t move_usp_an_opcode(uint8_t reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_USP_AN_MATCH | (reg & 0x07u)); }

/* ===================== MOVE An,USP ===================== */

static void test_move_an_usp_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_an_usp_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_an_usp_opcode(3u));
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.a[3] = 0x00CAFE00u;
    cpu.usp = 0x00000000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE A3,USP returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - single fixed opcode word");
    CHECK(cpu.usp == 0x00CAFE00u, "usp is set to A3's own value");
    CHECK(cpu.a[3] == 0x00CAFE00u, "A3 itself is unchanged");
}

static void test_move_an_usp_a7_resolves_to_ssp(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_an_usp_a7_resolves_to_ssp\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_an_usp_opcode(7u));
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00001234u;
    cpu.usp = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.usp == 0x00001234u, "*** reg=7 (A7) correctly resolves to ssp via "
          "read_address_register's own existing alias (Supervisor is guaranteed set at this "
          "point) - usp is set to the CURRENT ssp value");
}

static void test_move_an_usp_raises_privilege_violation_when_supervisor_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed_pc;

    printf("test_move_an_usp_raises_privilege_violation_when_supervisor_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_an_usp_opcode(3u));
    am_memory_write32(&memory, 8u * 4u, 0x00000400u);
    cpu.pc = 0x00000100u;
    cpu.sr = 0x0000u; /* Supervisor CLEAR */
    cpu.ssp = 0x00000300u;
    cpu.a[3] = 0x00CAFE00u;
    cpu.usp = 0x00000000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE A3,USP with Supervisor clear "
          "returns AM_OK - the Privilege Violation itself is handled successfully");
    CHECK(cpu.pc == 0x00000400u, "pc jumps to vector 8's own handler address");
    CHECK(cpu.usp == 0x00000000u, "*** usp is completely untouched - the instruction never began "
          "executing its own effect");

    am_memory_read32(&memory, cpu.ssp + 2u, &pushed_pc);
    CHECK(pushed_pc == 0x00000100u, "the pushed pc is MOVE An,USP's own unadvanced address");
}

static void test_move_an_usp_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_an_usp_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, move_an_usp_opcode(2u));
    am_memory_write16(&memory_b, 0x00000100u, move_an_usp_opcode(2u));
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;
    cpu_a.sr = AM_CPU_SR_SUPERVISOR;
    cpu_b.sr = AM_CPU_SR_SUPERVISOR;
    cpu_a.a[2] = 0x00001000u;
    cpu_b.a[2] = 0x00001000u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE An,USP with identical starting state are byte-for-byte "
          "identical");
}

/* ===================== MOVE USP,An ===================== */

static void test_move_usp_an_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_usp_an_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_usp_an_opcode(3u));
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.usp = 0x00BEEF00u;
    cpu.a[3] = 0x00000000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE USP,A3 returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2");
    CHECK(cpu.a[3] == 0x00BEEF00u, "A3 is set to usp's own value");
    CHECK(cpu.usp == 0x00BEEF00u, "usp itself is unchanged");
}

static void test_move_usp_an_a7_resolves_to_ssp(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_usp_an_a7_resolves_to_ssp\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_usp_an_opcode(7u));
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.usp = 0x00005678u;
    cpu.ssp = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.ssp == 0x00005678u, "*** reg=7 (A7) correctly resolves to ssp via "
          "write_address_register's own existing alias - ssp is set to usp's own value, exactly "
          "mirroring MOVE An,USP's own reg=7 behavior");
}

static void test_move_usp_an_raises_privilege_violation_when_supervisor_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed_pc;

    printf("test_move_usp_an_raises_privilege_violation_when_supervisor_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_usp_an_opcode(3u));
    am_memory_write32(&memory, 8u * 4u, 0x00000400u);
    cpu.pc = 0x00000100u;
    cpu.sr = 0x0000u; /* Supervisor CLEAR */
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00BEEF00u;
    cpu.a[3] = 0x00000000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE USP,A3 with Supervisor clear "
          "returns AM_OK - the Privilege Violation itself is handled successfully");
    CHECK(cpu.pc == 0x00000400u, "pc jumps to vector 8's own handler address");
    CHECK(cpu.a[3] == 0x00000000u, "*** A3 is completely untouched - the instruction never began "
          "executing its own effect");

    am_memory_read32(&memory, cpu.ssp + 2u, &pushed_pc);
    CHECK(pushed_pc == 0x00000100u, "the pushed pc is MOVE USP,An's own unadvanced address");
}

static void test_move_usp_an_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_usp_an_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, move_usp_an_opcode(2u));
    am_memory_write16(&memory_b, 0x00000100u, move_usp_an_opcode(2u));
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;
    cpu_a.sr = AM_CPU_SR_SUPERVISOR;
    cpu_b.sr = AM_CPU_SR_SUPERVISOR;
    cpu_a.usp = 0x00002000u;
    cpu_b.usp = 0x00002000u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE USP,An with identical starting state are byte-for-byte "
          "identical");
}

/* ===================== Round-trip: MOVE An,USP then MOVE USP,An ===================== */

static void test_move_an_usp_then_usp_an_round_trip(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_an_usp_then_usp_an_round_trip\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_an_usp_opcode(3u)); /* A3 -> USP */
    am_memory_write16(&memory, 0x00000102u, move_usp_an_opcode(5u)); /* USP -> A5 */
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.a[3] = 0x00ABCDEFu;
    cpu.usp = 0x00000000u;
    cpu.a[5] = 0x00000000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE A3,USP returns AM_OK");
    CHECK(cpu.usp == 0x00ABCDEFu, "usp now holds A3's own original value");

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE USP,A5 returns AM_OK");
    CHECK(cpu.a[5] == 0x00ABCDEFu, "*** A5 now holds the exact value that started in A3 - the "
          "round trip through usp is exact");
}

int main(void)
{
    printf("=== Aminds CPU Move USP verification (R0283: MOVE An,USP, MOVE USP,An) ===\n\n");

    test_move_an_usp_basic();
    test_move_an_usp_a7_resolves_to_ssp();
    test_move_an_usp_raises_privilege_violation_when_supervisor_clear();
    test_move_an_usp_is_deterministic_across_instances();

    test_move_usp_an_basic();
    test_move_usp_an_a7_resolves_to_ssp();
    test_move_usp_an_raises_privilege_violation_when_supervisor_clear();
    test_move_usp_an_is_deterministic_across_instances();

    test_move_an_usp_then_usp_an_round_trip();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
