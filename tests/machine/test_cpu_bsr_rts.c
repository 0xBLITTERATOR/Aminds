/*
 * test_cpu_bsr_rts.c
 *
 * Host-Side Automated Validation for BSR and RTS (R0022 - CPU Program
 * Control), and for the public am_cpu_get_a7/am_cpu_set_a7 accessors
 * this Release introduces. New file, two mnemonics sharing one new
 * mechanism (the project's first real stack-pointer-based
 * instructions), the same "bundle mnemonics sharing exactly one new
 * mechanism" pattern R0016 (AND+OR) and R0021 (all fourteen Bcc)
 * already established. Same tiny dependency-free [PASS]/[FAIL] style
 * as every prior test_cpu_*.c file.
 *
 * BSR is the project's first handler-initiated Memory WRITE (every
 * prior handler-initiated Memory access - R0020's BRA, R0021's Bcc -
 * was a read). Both BSR and RTS are the first instructions to
 * genuinely exercise am_cpu_get_a7/set_a7's own user/supervisor
 * stack-selection logic - deferred since R0004, added now that a
 * Release genuinely needs it.
 *
 * NULL/uninitialized-argument handling for am_cpu_execute_instruction
 * itself is opcode-independent and already fully covered by
 * test_cpu_instruction_cycle.c - not duplicated here. am_cpu_get_a7/
 * set_a7 are NEW public functions this Release introduces, so they
 * get their own dedicated NULL/uninitialized coverage below, mirroring
 * how am_cpu_init/am_cpu_reset each got their own in test_cpu_reset.c.
 *
 * See releases/R0022_CPU_Program_Control_Bsr_Rts/specs/bsr_rts_semantics.md.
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

static void poison_registers(am_cpu_t *cpu)
{
    int i;
    for (i = 0; i < 8; i++) {
        cpu->d[i] = 0xDEAD0000u + (uint32_t)i;
    }
    for (i = 0; i < 7; i++) {
        cpu->a[i] = 0xBEEF0000u + (uint32_t)i;
    }
    cpu->usp = 0xCAFEBABEu;
    cpu->ssp = 0xF00DF00Du;
}

static uint16_t bsr_opcode(uint8_t disp_byte)
{
    return (uint16_t)(AM_CPU_OPCODE_BSR_MATCH | disp_byte);
}

/* ===================== am_cpu_get_a7 / am_cpu_set_a7 ===================== */

static void test_get_a7_returns_usp_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    uint32_t value = 0;

    printf("test_get_a7_returns_usp_in_user_mode\n");
    am_cpu_init(&cpu);
    cpu.sr = 0u; /* Supervisor bit clear */
    cpu.usp = 0x00001111u;
    cpu.ssp = 0x00002222u;

    CHECK(am_cpu_get_a7(&cpu, &value) == AM_OK, "am_cpu_get_a7 returns AM_OK");
    CHECK(value == 0x00001111u, "A7 resolves to usp when the Supervisor bit is clear");
}

static void test_get_a7_returns_ssp_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    uint32_t value = 0;

    printf("test_get_a7_returns_ssp_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.usp = 0x00001111u;
    cpu.ssp = 0x00002222u;

    CHECK(am_cpu_get_a7(&cpu, &value) == AM_OK, "am_cpu_get_a7 returns AM_OK");
    CHECK(value == 0x00002222u, "A7 resolves to ssp when the Supervisor bit is set");
}

static void test_set_a7_writes_usp_in_user_mode(void)
{
    am_cpu_t cpu = {0};

    printf("test_set_a7_writes_usp_in_user_mode\n");
    am_cpu_init(&cpu);
    cpu.sr = 0u;
    cpu.ssp = 0x00009999u;

    CHECK(am_cpu_set_a7(&cpu, 0x00003333u) == AM_OK, "am_cpu_set_a7 returns AM_OK");
    CHECK(cpu.usp == 0x00003333u, "usp receives the new value");
    CHECK(cpu.ssp == 0x00009999u, "ssp is untouched");
}

static void test_set_a7_writes_ssp_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};

    printf("test_set_a7_writes_ssp_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.usp = 0x00009999u;

    CHECK(am_cpu_set_a7(&cpu, 0x00004444u) == AM_OK, "am_cpu_set_a7 returns AM_OK");
    CHECK(cpu.ssp == 0x00004444u, "ssp receives the new value");
    CHECK(cpu.usp == 0x00009999u, "usp is untouched");
}

static void test_get_a7_rejects_null_cpu(void)
{
    uint32_t value = 0;

    printf("test_get_a7_rejects_null_cpu\n");
    CHECK(am_cpu_get_a7(NULL, &value) == AM_ERROR_INVALID_ARGUMENT, "NULL cpu is rejected");
}

static void test_get_a7_rejects_null_out_value(void)
{
    am_cpu_t cpu = {0};

    printf("test_get_a7_rejects_null_out_value\n");
    am_cpu_init(&cpu);

    CHECK(am_cpu_get_a7(&cpu, NULL) == AM_ERROR_INVALID_ARGUMENT, "NULL out_value is rejected");
}

static void test_get_a7_rejects_uninitialized_cpu(void)
{
    am_cpu_t cpu = {0};
    uint32_t value = 0;

    printf("test_get_a7_rejects_uninitialized_cpu\n");
    /* deliberately not am_cpu_init'd */

    CHECK(am_cpu_get_a7(&cpu, &value) == AM_ERROR_NOT_INITIALIZED, "an uninitialized cpu is rejected");
}

static void test_set_a7_rejects_null_cpu(void)
{
    printf("test_set_a7_rejects_null_cpu\n");
    CHECK(am_cpu_set_a7(NULL, 0x1000u) == AM_ERROR_INVALID_ARGUMENT, "NULL cpu is rejected");
}

static void test_set_a7_rejects_uninitialized_cpu(void)
{
    am_cpu_t cpu = {0};

    printf("test_set_a7_rejects_uninitialized_cpu\n");
    CHECK(am_cpu_set_a7(&cpu, 0x1000u) == AM_ERROR_NOT_INITIALIZED, "an uninitialized cpu is rejected");
}

/* ===================== BSR ===================== */

static void test_bsr_byte_form_pushes_return_address_and_branches(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed_value = 0;

    printf("test_bsr_byte_form_pushes_return_address_and_branches\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, bsr_opcode(0x10u)); /* disp = +16 */
    cpu.pc = 0x00000010u;
    cpu.usp = 0x00000200u; /* user mode (sr=0): A7 = usp */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BSR (byte form) returns AM_OK");
    CHECK(cpu.pc == 0x00000022u, "pc = base(0x12) + 16 = 0x22: the branch target");
    CHECK(cpu.usp == 0x000001FCu, "usp decremented by 4 (0x200 -> 0x1FC): the push");
    am_memory_read32(&memory, 0x000001FCu, &pushed_value);
    CHECK(pushed_value == 0x00000012u, "the pushed return address is base(0x12): the byte form's own full length");
}

static void test_bsr_word_form_pushes_return_address_and_branches(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed_value = 0;

    printf("test_bsr_word_form_pushes_return_address_and_branches\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, bsr_opcode(0x00u));
    am_memory_write16(&memory, 0x00000032u, 0x0050u); /* extension word: +80 */
    cpu.pc = 0x00000030u;
    cpu.usp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BSR (word form) returns AM_OK");
    CHECK(cpu.pc == 0x00000082u, "pc = base(0x32) + 80 = 0x82: the branch target");
    CHECK(cpu.usp == 0x000002FCu, "usp decremented by 4 (0x300 -> 0x2FC): the push");
    am_memory_read32(&memory, 0x000002FCu, &pushed_value);
    CHECK(pushed_value == 0x00000034u,
          "the pushed return address is base+2=0x34: the word form's own full length, "
          "including the extension word");
}

static void test_bsr_uses_ssp_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed_value = 0;

    printf("test_bsr_uses_ssp_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, bsr_opcode(0x10u));
    cpu.pc = 0x00000040u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000400u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must stay untouched */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000052u, "pc = base(0x42) + 16 = 0x52");
    CHECK(cpu.ssp == 0x000003FCu, "ssp decremented by 4 (0x400 -> 0x3FC): the supervisor stack was used");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched - the user stack was never involved");
    am_memory_read32(&memory, 0x000003FCu, &pushed_value);
    CHECK(pushed_value == 0x00000042u, "the pushed return address is base(0x42)");
}

static void test_bsr_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_bsr_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, bsr_opcode(0x10u));
    cpu.pc = 0x00000050u;
    cpu.usp = 0x00000002u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00FFFFFEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a push at the injected fault (usp underflow, R0355) fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - usp was NOT decremented and pc was NOT "
          "updated before the failed write");
    memfault_reset();
}

static void test_bsr_extension_word_read_failure_leaves_cpu_untouched(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_bsr_extension_word_read_failure_leaves_cpu_untouched\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Opcode at 0x3FE - the retired interim store's last word, the same
     * edge setup R0020's own BRA test used; the extension word's failure
     * is injected below (R0355, ADR-0016). */
    am_memory_write16(&memory, 0x000003FEu, bsr_opcode(0x00u));
    cpu.pc = 0x000003FEu;
    cpu.usp = 0x00000200u; /* a valid stack address - irrelevant, the read fails first */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word read fails at the injected fault (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_bsr_does_not_modify_data_or_address_registers(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bsr_does_not_modify_data_or_address_registers\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, bsr_opcode(0x10u));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.usp = 0x00000200u; /* override poison_registers' own out-of-range usp so the push succeeds */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged - BSR touches only pc and A7 (here, usp)");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.ssp == 0xF00DF00Du, "ssp is unchanged - only usp (the active A7) is touched");
    CHECK(cpu.usp == 0x000001FCu, "usp DOES change (0x200 -> 0x1FC): the push");
    CHECK(cpu.pc == 0x00000022u, "pc DOES change, to the branch target");
}

static void test_bsr_does_not_modify_sr(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t poisoned_sr;

    printf("test_bsr_does_not_modify_sr\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, bsr_opcode(0x10u));
    cpu.pc = 0x00000010u;
    poisoned_sr = (uint16_t)(AM_CPU_SR_SUPERVISOR | AM_CPU_SR_TRACE | AM_CPU_SR_IPL_MASK
                              | AM_CPU_SR_X | AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C);
    cpu.sr = poisoned_sr;
    cpu.ssp = 0x00000200u; /* Supervisor bit is set in poisoned_sr, so A7 = ssp */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.sr == poisoned_sr,
          "sr is BYTE-IDENTICAL before and after - BSR reads the Supervisor bit to select A7 "
          "but writes no part of sr at all, the same 'no CCR effect' shape BRA and Bcc both have");
}

static void test_bsr_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_bsr_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, bsr_opcode(0x20u));
    am_memory_write16(&memory_b, 0x00000010u, bsr_opcode(0x20u));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.usp = 0x00000200u;
    cpu_b.usp = 0x00000200u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0
              && memcmp(memory_a.chip, memory_b.chip, sizeof(memory_a.chip)) == 0 /* ADR-0016 */
              && memcmp(memory_a.rom, memory_b.rom, sizeof(memory_a.rom)) == 0
              && memcmp(memory_a.slow, memory_b.slow, sizeof(memory_a.slow)) == 0, /* R0358 */
          "two independently executed BSR with identical starting state are byte-for-byte "
          "identical, including the pushed stack value");
}

/* ===================== RTS ===================== */

static void test_rts_pops_return_address_into_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rts_pops_return_address_into_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, AM_CPU_OPCODE_RTS_MATCH);
    am_memory_write32(&memory, 0x000000FCu, 0x00001234u); /* pre-seeded return address on the stack */
    cpu.pc = 0x00000060u;
    cpu.usp = 0x000000FCu; /* user mode (sr=0): A7 = usp */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "RTS returns AM_OK");
    CHECK(cpu.pc == 0x00001234u, "pc is popped from the stack");
    CHECK(cpu.usp == 0x00000100u, "usp incremented by 4 (0xFC -> 0x100): the pop");
}

static void test_rts_uses_ssp_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rts_uses_ssp_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, AM_CPU_OPCODE_RTS_MATCH);
    am_memory_write32(&memory, 0x000000FCu, 0x00005678u);
    cpu.pc = 0x00000060u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x000000FCu;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must stay untouched */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00005678u, "pc is popped from the supervisor stack");
    CHECK(cpu.ssp == 0x00000100u, "ssp incremented by 4 (0xFC -> 0x100)");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_rts_read_failure_leaves_cpu_untouched(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_rts_read_failure_leaves_cpu_untouched\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, AM_CPU_OPCODE_RTS_MATCH);
    cpu.pc = 0x00000060u;
    cpu.usp = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "a pop at the injected fault (R0355) fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - usp was NOT incremented and pc was NOT "
          "updated before the failed read");
    memfault_reset();
}

static void test_rts_does_not_modify_data_or_address_registers(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rts_does_not_modify_data_or_address_registers\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, AM_CPU_OPCODE_RTS_MATCH);
    am_memory_write32(&memory, 0x000000FCu, 0x00001234u);
    poison_registers(&cpu);
    cpu.pc = 0x00000060u; /* poison_registers doesn't touch pc */
    cpu.usp = 0x000000FCu; /* override poison_registers' own out-of-range usp so the pop succeeds */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "D registers are unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.ssp == 0xF00DF00Du, "ssp is unchanged - only usp (the active A7) is touched");
    CHECK(cpu.usp == 0x00000100u, "usp DOES change (0xFC -> 0x100): the pop");
    CHECK(cpu.pc == 0x00001234u, "pc DOES change, to the popped return address");
}

static void test_rts_does_not_modify_sr(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t poisoned_sr;

    printf("test_rts_does_not_modify_sr\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, AM_CPU_OPCODE_RTS_MATCH);
    am_memory_write32(&memory, 0x000000FCu, 0x00001234u);
    poisoned_sr = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_IPL_MASK
                              | AM_CPU_SR_X | AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C);
    cpu.sr = poisoned_sr; /* Supervisor bit clear: A7 = usp */
    cpu.pc = 0x00000060u;
    cpu.usp = 0x000000FCu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.sr == poisoned_sr, "sr is BYTE-IDENTICAL before and after");
}

static void test_rts_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_rts_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000060u, AM_CPU_OPCODE_RTS_MATCH);
    am_memory_write16(&memory_b, 0x00000060u, AM_CPU_OPCODE_RTS_MATCH);
    am_memory_write32(&memory_a, 0x000000FCu, 0x00001234u);
    am_memory_write32(&memory_b, 0x000000FCu, 0x00001234u);
    cpu_a.pc = 0x00000060u;
    cpu_b.pc = 0x00000060u;
    cpu_a.usp = 0x000000FCu;
    cpu_b.usp = 0x000000FCu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed RTS with identical starting state are byte-for-byte identical");
}

/* ===================== BSR + RTS round trip ===================== */

static void test_bsr_then_rts_round_trip_restores_flow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bsr_then_rts_round_trip_restores_flow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, bsr_opcode(0x20u)); /* BSR at 0x10, disp=+32 */
    am_memory_write16(&memory, 0x00000032u, AM_CPU_OPCODE_RTS_MATCH); /* RTS at the subroutine's own entry */
    cpu.pc = 0x00000010u;
    cpu.usp = 0x00000200u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BSR returns AM_OK");
    CHECK(cpu.pc == 0x00000032u, "pc reaches the subroutine: base(0x12) + 32 = 0x32");
    CHECK(cpu.usp == 0x000001FCu, "usp decremented by 4: the call's own push");

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "RTS returns AM_OK");
    CHECK(cpu.pc == 0x00000012u,
          "pc returns to EXACTLY the address just past the original BSR instruction (0x12) - "
          "the core call/return proof");
    CHECK(cpu.usp == 0x00000200u,
          "usp is fully restored to its pre-call value (0x200) - the stack is balanced "
          "after a matched BSR/RTS pair");
}

int main(void)
{
    printf("=== Aminds CPU Program Control verification (R0022: BSR, RTS, A7 accessors) ===\n\n");

    test_get_a7_returns_usp_in_user_mode();
    test_get_a7_returns_ssp_in_supervisor_mode();
    test_set_a7_writes_usp_in_user_mode();
    test_set_a7_writes_ssp_in_supervisor_mode();
    test_get_a7_rejects_null_cpu();
    test_get_a7_rejects_null_out_value();
    test_get_a7_rejects_uninitialized_cpu();
    test_set_a7_rejects_null_cpu();
    test_set_a7_rejects_uninitialized_cpu();

    test_bsr_byte_form_pushes_return_address_and_branches();
    test_bsr_word_form_pushes_return_address_and_branches();
    test_bsr_uses_ssp_in_supervisor_mode();
    test_bsr_write_failure_leaves_cpu_completely_unchanged();
    test_bsr_extension_word_read_failure_leaves_cpu_untouched();
    test_bsr_does_not_modify_data_or_address_registers();
    test_bsr_does_not_modify_sr();
    test_bsr_is_deterministic_across_instances();

    test_rts_pops_return_address_into_pc();
    test_rts_uses_ssp_in_supervisor_mode();
    test_rts_read_failure_leaves_cpu_untouched();
    test_rts_does_not_modify_data_or_address_registers();
    test_rts_does_not_modify_sr();
    test_rts_is_deterministic_across_instances();

    test_bsr_then_rts_round_trip_restores_flow();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
