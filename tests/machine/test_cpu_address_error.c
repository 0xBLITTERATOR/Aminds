/*
 * test_cpu_address_error.c
 *
 * Host-Side Automated Validation for R0310 - CPU Address Error
 * (vector 3), scoped to instruction-fetch alignment checking only.
 * Same tiny dependency-free [PASS]/[FAIL] style as every other test
 * file in this project.
 *
 * The FIRST exception trigger in this codebase's own history whose
 * own stack frame is NOT the simple 6-byte (PC, SR) shape every
 * other trigger (ILLEGAL, TRAP, CHK, TRAPV, DIVU's/DIVS's zero-
 * divide) uses - real MC68000 hardware's own "Group 0" frame is 7
 * words (14 bytes): PC, SR, IR, the faulting access address, and a
 * status word. See ADR-0010 for the full derivation.
 */
#include "aminds/am_cpu.h"
#include "memfault.h" /* R0355 (ADR-0016 D8): injected accessor failures */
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

/* ---------------------------------------------------------------- */
/* am_cpu_raise_address_error - direct primitive tests               */
/* ---------------------------------------------------------------- */

static void test_raise_address_error_pushes_the_full_group_0_frame(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t status_word;
    uint32_t fault_addr;
    uint16_t ir;
    uint16_t sr_pushed;
    uint32_t pc_pushed;

    printf("test_raise_address_error_pushes_the_full_group_0_frame\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    cpu.pc = 0x00000101u;
    cpu.sr = 0x0015u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_raise_address_error(&cpu, &memory, 0x00000101u, 2u, 0u, 1u) == AM_OK,
          "am_cpu_raise_address_error returns AM_OK");

    CHECK(cpu.ssp == 0x000002F2u, "*** ssp decrements by exactly 14 (the real Group-0 frame size), not 6");

    am_memory_read16(&memory, cpu.ssp, &status_word);
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    am_memory_read16(&memory, cpu.ssp + 6u, &ir);
    am_memory_read16(&memory, cpu.ssp + 8u, &sr_pushed);
    am_memory_read32(&memory, cpu.ssp + 10u, &pc_pushed);

    CHECK(status_word == 0x001Au, "*** status word: bit4=1 (read), bit3=1 (instruction), fc=2 (user program) == 0x001A");
    CHECK(fault_addr == 0x00000101u, "the faulting access address (ssp+2) is exactly what was passed in");
    CHECK(ir == 0x0000u, "*** IR (ssp+6) is the disclosed placeholder, 0x0000");
    CHECK(sr_pushed == 0x0015u, "sr (ssp+8) is the OLD (pre-exception) value");
    CHECK(pc_pushed == 0x00000101u, "pc (ssp+10) is the OLD (pre-exception) value");
}

static void test_raise_address_error_status_word_reflects_write_and_data_access(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t status_word;

    printf("test_raise_address_error_status_word_reflects_write_and_data_access\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    cpu.pc = 0x00000100u;
    cpu.ssp = 0x00000300u;

    /* a WRITE, DATA (not instruction) access, supervisor data space (fc=5) */
    am_cpu_raise_address_error(&cpu, &memory, 0x00000201u, 5u, 1u, 0u);

    am_memory_read16(&memory, cpu.ssp, &status_word);
    CHECK(status_word == 0x0005u, "*** status word: bit4=0 (write), bit3=0 (data, not instruction), fc=5 (supervisor data) == 0x0005");
}

static void test_raise_address_error_sets_supervisor_and_clears_trace(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_raise_address_error_sets_supervisor_and_clears_trace\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_TRACE; /* Trace set, Supervisor clear */
    cpu.ssp = 0x00000300u;

    am_cpu_raise_address_error(&cpu, &memory, 0x00000101u, 2u, 0u, 1u);

    CHECK((cpu.sr & AM_CPU_SR_SUPERVISOR) != 0u, "Supervisor is set");
    CHECK((cpu.sr & AM_CPU_SR_TRACE) == 0u, "Trace is cleared");
}

static void test_raise_address_error_pc_push_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_raise_address_error_pc_push_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* vector 3's own table entry (address 12) is always in-bounds for any valid Memory
     * instance, so the vector read itself always succeeds trivially. To force a genuine
     * failure, use an ssp so small that ssp-14 underflows to a huge uint32_t value, and
     * the FIRST frame write (pc, at new_ssp+10) lands far outside the valid range. */
    cpu.pc = 0x00000100u;
    cpu.ssp = 0x00000000u; /* new_ssp = 0-14 underflows to 0xFFFFFFF2; pc push lands at 0xFFFFFFFC */
    memfault_fail_address(0x00FFFFFCu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_raise_address_error(&cpu, &memory, 0x00000101u, 2u, 0u, 1u) == AM_ERROR_INVALID_ARGUMENT,
          "the pc push fails (ssp underflows far outside the valid Memory range)");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

/* ---------------------------------------------------------------- */
/* am_cpu_execute_instruction - the real, live trigger               */
/* ---------------------------------------------------------------- */

static void test_execute_instruction_traps_on_odd_pc_before_any_opcode_read(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_execute_instruction_traps_on_odd_pc_before_any_opcode_read\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    /* deliberately do NOT write any opcode at 0x101 - if the implementation ever
     * attempted the opcode read, it would find zero, decode as ORI.B #0,D1 (opcode
     * 0x0000 shape), and NOT trap - proving the check runs BEFORE the fetch */
    cpu.pc = 0x00000101u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "the address-error trap itself completes successfully");
    CHECK(cpu.pc == 0x00000200u, "*** pc is loaded from vector 3's own handler address - the opcode fetch never happened");
}

static void test_execute_instruction_reports_the_odd_pc_as_the_fault_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_execute_instruction_reports_the_odd_pc_as_the_fault_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    cpu.pc = 0x00000137u;
    cpu.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000137u, "the faulting access address in the pushed frame is exactly the odd pc");
}

static void test_execute_instruction_function_code_reflects_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t status_word;

    printf("test_execute_instruction_function_code_reflects_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    cpu.pc = 0x00000101u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, cpu.ssp, &status_word);
    CHECK((status_word & 0x07u) == 6u, "*** function code is 6 (supervisor program) when Supervisor is set");
}

static void test_execute_instruction_function_code_reflects_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t status_word;

    printf("test_execute_instruction_function_code_reflects_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    cpu.pc = 0x00000101u;
    cpu.sr = 0u; /* User mode */
    cpu.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, cpu.ssp, &status_word);
    CHECK((status_word & 0x07u) == 2u, "*** function code is 2 (user program) when Supervisor is clear");
}

static void test_execute_instruction_status_word_marks_read_and_instruction(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t status_word;

    printf("test_execute_instruction_status_word_marks_read_and_instruction\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    cpu.pc = 0x00000101u;
    cpu.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, cpu.ssp, &status_word);
    CHECK((status_word & 0x0010u) != 0u, "*** the R/W bit marks a READ (instruction fetches are always reads)");
    CHECK((status_word & 0x0008u) != 0u, "*** the instruction/not bit marks an INSTRUCTION fetch");
}

static void test_execute_instruction_even_pc_is_completely_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_execute_instruction_even_pc_is_completely_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, 0x4E71u); /* NOP */
    cpu.pc = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "a normal instruction at an EVEN pc executes normally");
    CHECK(cpu.pc == 0x00000102u, "*** pc advances normally by 2 - no address-error trap fires for an even pc");
    CHECK((cpu.sr & AM_CPU_SR_SUPERVISOR) == 0u, "sr is not forced into Supervisor mode - the trap never fired");
}

static void test_execute_instruction_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_execute_instruction_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write32(&memory1, 3u * 4u, 0x00000200u);
    am_memory_write32(&memory2, 3u * 4u, 0x00000200u);
    cpu1.pc = cpu2.pc = 0x00000101u;
    cpu1.ssp = cpu2.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
    CHECK(memcmp(&memory1, &memory2, sizeof(memory1)) == 0, "and identical memory contents");
}

int main(void)
{
    printf("=== Aminds CPU Address Error verification (R0310, instruction-fetch only) ===\n");

    test_raise_address_error_pushes_the_full_group_0_frame();
    test_raise_address_error_status_word_reflects_write_and_data_access();
    test_raise_address_error_sets_supervisor_and_clears_trace();
    test_raise_address_error_pc_push_failure_leaves_cpu_and_memory_completely_unchanged();

    test_execute_instruction_traps_on_odd_pc_before_any_opcode_read();
    test_execute_instruction_reports_the_odd_pc_as_the_fault_address();
    test_execute_instruction_function_code_reflects_supervisor_mode();
    test_execute_instruction_function_code_reflects_user_mode();
    test_execute_instruction_status_word_marks_read_and_instruction();
    test_execute_instruction_even_pc_is_completely_unaffected();
    test_execute_instruction_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
