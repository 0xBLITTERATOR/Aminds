/*
 * test_cpu_address_error_data.c
 *
 * Host-Side Automated Validation for R0311 - CPU Address Error for
 * DATA accesses, first slice: MOVE's own plain Address Register
 * Indirect word/long forms (MOVE.W/L (An),Dn and MOVE.W/L Dn,(An)).
 * Same tiny dependency-free [PASS]/[FAIL] style as every other test
 * file in this project.
 *
 * Proves ADR-0011's own CPU-level wrapper mechanism: a word/long
 * data access at an ODD computed effective address raises Address
 * Error (vector 3) with the full Group-0 frame, using the DATA-space
 * function codes (5=supervisor data, 1=user data - distinct from
 * R0310's own program-space 6/2), before any Memory byte is touched.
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

#define OPCODE_MOVE_W_AI_DN(dst, src) ((uint16_t)(AM_CPU_OPCODE_MOVE_W_AI_DN_MATCH | ((dst) << 9) | (src)))
#define OPCODE_MOVE_L_AI_DN(dst, src) ((uint16_t)(AM_CPU_OPCODE_MOVE_L_AI_DN_MATCH | ((dst) << 9) | (src)))
#define OPCODE_MOVE_W_DN_AI(an, dn)   ((uint16_t)(AM_CPU_OPCODE_MOVE_W_DN_AI_MATCH | ((an) << 9) | (dn)))
#define OPCODE_MOVE_L_DN_AI(an, dn)   ((uint16_t)(AM_CPU_OPCODE_MOVE_L_DN_AI_MATCH | ((an) << 9) | (dn)))

/* ---------------------------------------------------------------- */
/* Read direction: MOVE.W/L (An),Dn at an odd address                */
/* ---------------------------------------------------------------- */

static void test_move_w_ai_dn_odd_address_raises_address_error(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;
    uint16_t status_word;

    printf("test_move_w_ai_dn_odd_address_raises_address_error\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_W_AI_DN(1u, 0u));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u; /* ODD data address */
    cpu.d[1] = 0xDEADBEEFu;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "the trap itself completes successfully");
    CHECK(cpu.pc == 0x00000200u, "*** pc is loaded from vector 3's own handler address - the odd DATA read never happened");
    CHECK(cpu.d[1] == 0xDEADBEEFu, "D1 (the would-be destination) is completely unchanged");

    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    am_memory_read16(&memory, cpu.ssp, &status_word);
    CHECK(fault_addr == 0x00000101u, "*** the fault address in the pushed frame is the odd DATA address, not the (even) pc");
    CHECK(status_word == 0x0011u, "*** status word: bit4=1 (read), bit3=0 (DATA, not instruction), fc=1 (user data) == 0x0011");
}

static void test_move_l_ai_dn_odd_address_raises_address_error(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_move_l_ai_dn_odd_address_raises_address_error\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000020u, OPCODE_MOVE_L_AI_DN(1u, 0u));
    cpu.pc = 0x00000020u;
    cpu.a[0] = 0x00000103u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L (A0),D1 at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000103u, "the fault address is the odd long-access address");
}

/* ---------------------------------------------------------------- */
/* Write direction: MOVE.W/L Dn,(An) at an odd address               */
/* ---------------------------------------------------------------- */

static void test_move_w_dn_ai_odd_address_raises_address_error_before_any_write(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t status_word;
    uint8_t untouched;

    printf("test_move_w_dn_ai_odd_address_raises_address_error_before_any_write\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000030u, OPCODE_MOVE_W_DN_AI(0u, 1u));
    cpu.pc = 0x00000030u;
    cpu.a[0] = 0x00000101u; /* ODD destination address */
    cpu.d[1] = 0x00005555u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W D1,(A0) at an odd address traps");
    am_memory_read8(&memory, 0x00000101u, &untouched);
    CHECK(untouched == 0u, "*** NOT ONE BYTE was written at the odd destination - the check fires before any Memory access");
    am_memory_read16(&memory, cpu.ssp, &status_word);
    CHECK(status_word == 0x0001u, "*** status word: bit4=0 (WRITE), bit3=0 (data), fc=1 (user data) == 0x0001");
}

static void test_move_l_dn_ai_odd_address_supervisor_uses_fc_5(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t status_word;

    printf("test_move_l_dn_ai_odd_address_supervisor_uses_fc_5\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000040u, OPCODE_MOVE_L_DN_AI(0u, 1u));
    cpu.pc = 0x00000040u;
    cpu.a[0] = 0x00000103u;
    cpu.d[1] = 0x12345678u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, cpu.ssp, &status_word);
    CHECK((status_word & 0x07u) == 5u, "*** function code is 5 (supervisor DATA) - the data-space codes, distinct from the fetch trigger's own program-space 6");
    CHECK((status_word & 0x0008u) == 0u, "the instruction/not bit marks a DATA access, not an instruction fetch");
}

/* ---------------------------------------------------------------- */
/* Even addresses: completely unaffected                             */
/* ---------------------------------------------------------------- */

static void test_even_data_addresses_are_completely_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_even_data_addresses_are_completely_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, OPCODE_MOVE_W_DN_AI(0u, 1u));
    cpu.pc = 0x00000050u;
    cpu.a[0] = 0x00000100u; /* EVEN */
    cpu.d[1] = 0x00005555u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W D1,(A0) at an even address executes normally");
    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x5555u, "the value is written normally");
    CHECK(cpu.pc == 0x00000052u, "*** pc advances normally - no trap fires for an even data address");
}

static void test_byte_access_at_odd_address_is_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_byte_access_at_odd_address_is_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, (uint16_t)(AM_CPU_OPCODE_MOVE_B_DN_AI_MATCH | (0u << 9) | 1u)); /* MOVE.B D1,(A0) */
    cpu.pc = 0x00000060u;
    cpu.a[0] = 0x00000101u; /* odd - but byte accesses have NO alignment constraint */
    cpu.d[1] = 0x000000AAu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.B D1,(A0) at an ODD address executes normally");
    am_memory_read8(&memory, 0x00000101u, &written);
    CHECK(written == 0xAAu, "*** the byte is written normally - real hardware has no alignment constraint on byte accesses, and neither does this Release");
    CHECK(cpu.pc == 0x00000062u, "pc advances normally");
}

/* ---------------------------------------------------------------- */
/* Frame integrity and determinism                                   */
/* ---------------------------------------------------------------- */

static void test_data_trap_pushes_the_faulting_instructions_own_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed_pc;

    printf("test_data_trap_pushes_the_faulting_instructions_own_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000070u, OPCODE_MOVE_W_AI_DN(1u, 0u));
    cpu.pc = 0x00000070u;
    cpu.a[0] = 0x00000101u;
    cpu.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, cpu.ssp + 10u, &pushed_pc);
    /* R0565 ADR-0011 A1 (CC-47, RATIFIED 2026-11-22): amended where it lives. The pushed pc of a DATA-access Address Error is X + 2 +
     * the extension bytes consumed before the access: MOVE.W (A0),D1 has none, so $72. Was: the faulting instruction's own address,
     * $70 ("disclosed as cleaner than real hardware's own ... value"; UM 6.3.9.1 bounds it to 2-10 bytes beyond, so +0 was outside). */
    CHECK(pushed_pc == 0x00000072u, "*** the pushed pc is X + 2 + E (R0565 ADR-0011 A1, CC-47): the first instruction word not yet consumed, $72 - handlers never advance pc before their accesses succeed, so the frame is computed from X and the executing opcode");
}

static void test_data_trap_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_data_trap_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write32(&memory1, 3u * 4u, 0x00000200u);
    am_memory_write32(&memory2, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory1, 0x00000080u, OPCODE_MOVE_L_DN_AI(0u, 1u));
    am_memory_write16(&memory2, 0x00000080u, OPCODE_MOVE_L_DN_AI(0u, 1u));
    cpu1.pc = cpu2.pc = 0x00000080u;
    cpu1.a[0] = cpu2.a[0] = 0x00000103u;
    cpu1.d[1] = cpu2.d[1] = 0xABCDEF01u;
    cpu1.ssp = cpu2.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
    CHECK(memcmp(&memory1, &memory2, sizeof(memory1)) == 0, "and identical memory contents");
}

int main(void)
{
    printf("=== Aminds CPU Address Error data-access verification (R0311, MOVE AI slice) ===\n");

    test_move_w_ai_dn_odd_address_raises_address_error();
    test_move_l_ai_dn_odd_address_raises_address_error();
    test_move_w_dn_ai_odd_address_raises_address_error_before_any_write();
    test_move_l_dn_ai_odd_address_supervisor_uses_fc_5();
    test_even_data_addresses_are_completely_unaffected();
    test_byte_access_at_odd_address_is_unaffected();
    test_data_trap_pushes_the_faulting_instructions_own_pc();
    test_data_trap_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
