/*
 * test_cpu_jmp_jsr.c
 *
 * Host-Side Automated Validation for R0288 - CPU Program Control:
 * JMP <ea> and JSR <ea>, both across all seven control-addressing
 * forms (AI, DI, IX, AW, AL, PCDI, PCIX). Same tiny dependency-free
 * [PASS]/[FAIL] style as test_cpu_bsr_rts.c, whose own bundled-pair
 * structure and push mechanics this file's own JSR section directly
 * mirrors.
 *
 * JMP sets pc DIRECTLY to the computed effective address (a
 * replacement, not an addition) - the opposite of LEA's own <ea>
 * computation, which writes into An and still advances pc normally.
 * JSR pushes the return address (pc + this instruction's own full
 * length) via am_cpu_get_a7/set_a7 - the ordinary current-mode alias
 * BSR/PEA already use, NOT am_cpu_raise_exception's own explicit-ssp
 * targeting - then sets pc to the computed <ea>, directly
 * complementing RTS's own already-implemented pop-then-jump.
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

static uint16_t jmp_ai_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_JMP_AI_MATCH | reg); }
static uint16_t jmp_di_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_JMP_DI_MATCH | reg); }
static uint16_t jmp_ix_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_JMP_IX_MATCH | reg); }
static uint16_t jmp_aw_opcode(void) { return (uint16_t)AM_CPU_OPCODE_JMP_AW_MATCH; }
static uint16_t jmp_al_opcode(void) { return (uint16_t)AM_CPU_OPCODE_JMP_AL_MATCH; }
static uint16_t jmp_pcdi_opcode(void) { return (uint16_t)AM_CPU_OPCODE_JMP_PCDI_MATCH; }
static uint16_t jmp_pcix_opcode(void) { return (uint16_t)AM_CPU_OPCODE_JMP_PCIX_MATCH; }

static uint16_t jsr_ai_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_JSR_AI_MATCH | reg); }
static uint16_t jsr_di_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_JSR_DI_MATCH | reg); }
static uint16_t jsr_ix_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_JSR_IX_MATCH | reg); }
static uint16_t jsr_aw_opcode(void) { return (uint16_t)AM_CPU_OPCODE_JSR_AW_MATCH; }
static uint16_t jsr_al_opcode(void) { return (uint16_t)AM_CPU_OPCODE_JSR_AL_MATCH; }
static uint16_t jsr_pcdi_opcode(void) { return (uint16_t)AM_CPU_OPCODE_JSR_PCDI_MATCH; }
static uint16_t jsr_pcix_opcode(void) { return (uint16_t)AM_CPU_OPCODE_JSR_PCIX_MATCH; }

/* ===================== JMP (AI: full battery) ===================== */

static void test_jmp_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_jmp_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jmp_ai_opcode(0u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000400u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "JMP (A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000400u, "*** pc is SET DIRECTLY to A0's own value - a replacement, not an "
          "addition to the old pc");
    CHECK(cpu.a[0] == 0x00000400u, "A0 itself is unchanged");
}

static void test_jmp_ai_leaves_sr_and_registers_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t original_sr = 0x0015u;

    printf("test_jmp_ai_leaves_sr_and_registers_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jmp_ai_opcode(0u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000400u;
    cpu.sr = original_sr;
    cpu.d[3] = 0xDEAD0003u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.sr == original_sr, "sr is completely unaffected - JMP has no CCR effect");
    CHECK(cpu.d[3] == 0xDEAD0003u, "no D register is touched");
}

static void test_jmp_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_jmp_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, jmp_ai_opcode(0u));
    am_memory_write16(&memory_b, 0x00000100u, jmp_ai_opcode(0u));
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;
    cpu_a.a[0] = 0x00000400u;
    cpu_b.a[0] = 0x00000400u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed JMP (An) with identical starting state are byte-for-byte "
          "identical");
}

/* ===================== JMP - remaining forms, one basic test each ===================== */

static void test_jmp_di_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_jmp_di_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jmp_di_opcode(0u));
    am_memory_write16(&memory, 0x00000102u, 0x0010u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "JMP (16,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000310u, "pc = A0(0x300) + 16 = 0x310");
}

static void test_jmp_di_extension_word_read_failure_leaves_cpu_untouched(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_jmp_di_extension_word_read_failure_leaves_cpu_untouched\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, jmp_di_opcode(0u)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_jmp_ix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_jmp_ix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jmp_ix_opcode(0u));
    am_memory_write16(&memory, 0x00000102u, 0x2004u); /* D2.L index, disp8=4 */
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "JMP (4,A0,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000314u, "pc = A0(0x300) + D2(0x10) + disp8(4) = 0x314");
}

static void test_jmp_aw_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_jmp_aw_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jmp_aw_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x0300u);
    cpu.pc = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "JMP ($300).W returns AM_OK");
    CHECK(cpu.pc == 0x00000300u, "pc = 0x300");
}

static void test_jmp_al_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_jmp_al_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jmp_al_opcode());
    am_memory_write32(&memory, 0x00000102u, 0x00000300u);
    cpu.pc = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "JMP ($00000300).L returns AM_OK");
    CHECK(cpu.pc == 0x00000300u, "pc = 0x300");
}

static void test_jmp_pcdi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_jmp_pcdi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jmp_pcdi_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x0010u); /* base = pc+2 = 0x102 */
    cpu.pc = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "JMP (16,PC) returns AM_OK");
    CHECK(cpu.pc == 0x00000112u, "pc = pc+2(0x102) + 16 = 0x112");
}

static void test_jmp_pcix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_jmp_pcix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jmp_pcix_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x2004u); /* D2.L index, disp8=4, base = pc+2 = 0x102 */
    cpu.pc = 0x00000100u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "JMP (4,PC,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000116u, "pc = pc+2(0x102) + D2(0x10) + disp8(4) = 0x116");
}

/* ===================== JSR (AI: full battery) ===================== */

static void test_jsr_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_jsr_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jsr_ai_opcode(0u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000400u;
    cpu.ssp = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "JSR (A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000400u, "pc is set to A0's own value");
    CHECK(cpu.ssp == 0x000002FCu, "ssp decremented by 4");
}

static void test_jsr_ai_pushes_correct_return_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_jsr_ai_pushes_correct_return_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jsr_ai_opcode(0u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000400u;
    cpu.ssp = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x00000102u, "*** the pushed return address is JSR's own address PLUS 2 - the "
          "address of the instruction immediately following this (Address Register Indirect, no "
          "extension words) JSR");
}

static void test_jsr_uses_usp_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_jsr_uses_usp_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jsr_ai_opcode(0u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000400u;
    cpu.usp = 0x00000300u;
    cpu.ssp = 0xDEADBEEFu; /* poison marker: must stay untouched */
    cpu.sr = 0x0000u; /* Supervisor CLEAR: User mode */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.usp == 0x000002FCu, "*** usp (not ssp) is decremented - JSR uses the ORDINARY "
          "current-mode-dependent A7 alias (am_cpu_get_a7/set_a7), the same mechanism BSR/PEA "
          "already use, NOT am_cpu_raise_exception's own explicit-ssp targeting");
    CHECK(cpu.ssp == 0xDEADBEEFu, "ssp is completely untouched - the supervisor stack was never "
          "involved");
    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x00000102u, "the pushed return address is correct");
}

static void test_jsr_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_jsr_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jsr_ai_opcode(0u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000400u;
    cpu.ssp = 0x00000002u; /* new_a7 = ssp-4 underflows and wraps - the injected fault's target (R0355) */
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    memfault_fail_address(0x00FFFFFEu); /* R0355 (ADR-0016 D8): the push's own
        first word cycle (masked ssp-4) - the retired range check's rejection, injected */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the push fails at the injected fault (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_jsr_ai_does_not_modify_other_registers_or_sr(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t original_sr;

    printf("test_jsr_ai_does_not_modify_other_registers_or_sr\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jsr_ai_opcode(0u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000400u;
    cpu.ssp = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    original_sr = cpu.sr;
    cpu.d[3] = 0xDEAD0003u;
    cpu.a[3] = 0xBEEF0003u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.sr == original_sr, "sr is completely unaffected - JSR has no CCR effect");
    CHECK(cpu.d[3] == 0xDEAD0003u && cpu.a[3] == 0xBEEF0003u,
          "no register other than A0 (the source) and ssp (the stack) is touched");
}

static void test_jsr_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_jsr_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, jsr_ai_opcode(0u));
    am_memory_write16(&memory_b, 0x00000100u, jsr_ai_opcode(0u));
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;
    cpu_a.a[0] = 0x00000400u;
    cpu_b.a[0] = 0x00000400u;
    cpu_a.ssp = 0x00000300u;
    cpu_b.ssp = 0x00000300u;
    cpu_a.sr = AM_CPU_SR_SUPERVISOR;
    cpu_b.sr = AM_CPU_SR_SUPERVISOR;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed JSR (An) with identical starting state are byte-for-byte "
          "identical");
}

/* ===================== JSR - remaining forms, one basic test each ===================== */

static void test_jsr_di_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_jsr_di_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jsr_di_opcode(0u));
    am_memory_write16(&memory, 0x00000102u, 0x0010u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.ssp = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "JSR (16,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000310u, "pc = A0(0x300) + 16 = 0x310");
    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x00000104u, "*** the pushed return address is JSR's own address PLUS 4 - "
          "opcode word + one 16-bit displacement extension word");
}

static void test_jsr_ix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_jsr_ix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jsr_ix_opcode(0u));
    am_memory_write16(&memory, 0x00000102u, 0x2004u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;
    cpu.ssp = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "JSR (4,A0,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000314u, "pc = A0(0x300) + D2(0x10) + disp8(4) = 0x314");
    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x00000104u, "the pushed return address is JSR's own address plus 4");
}

static void test_jsr_aw_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_jsr_aw_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jsr_aw_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x0300u);
    cpu.pc = 0x00000100u;
    cpu.ssp = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "JSR ($300).W returns AM_OK");
    CHECK(cpu.pc == 0x00000300u, "pc = 0x300");
    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x00000104u, "the pushed return address is JSR's own address plus 4");
}

static void test_jsr_al_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_jsr_al_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jsr_al_opcode());
    am_memory_write32(&memory, 0x00000102u, 0x00000300u);
    cpu.pc = 0x00000100u;
    cpu.ssp = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "JSR ($00000300).L returns AM_OK");
    CHECK(cpu.pc == 0x00000300u, "pc = 0x300");
    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x00000106u, "*** the pushed return address is JSR's own address PLUS 6 - "
          "opcode word + four bytes forming the 32-bit absolute address");
}

static void test_jsr_pcdi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_jsr_pcdi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jsr_pcdi_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x0010u);
    cpu.pc = 0x00000100u;
    cpu.ssp = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "JSR (16,PC) returns AM_OK");
    CHECK(cpu.pc == 0x00000112u, "pc = pc+2(0x102) + 16 = 0x112");
    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x00000104u, "the pushed return address is JSR's own address plus 4");
}

static void test_jsr_pcix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_jsr_pcix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jsr_pcix_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x2004u);
    cpu.pc = 0x00000100u;
    cpu.d[2] = 0x00000010u;
    cpu.ssp = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "JSR (4,PC,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000116u, "pc = pc+2(0x102) + D2(0x10) + disp8(4) = 0x116");
    am_memory_read32(&memory, 0x000002FCu, &pushed);
    CHECK(pushed == 0x00000104u, "the pushed return address is JSR's own address plus 4");
}

/* ===================== Round-trip: JSR then RTS ===================== */

static void test_jsr_then_rts_round_trip_restores_flow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_jsr_then_rts_round_trip_restores_flow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, jsr_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000200u, 0x4E75u); /* RTS, the subroutine's own body */
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "JSR (A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000200u, "pc is now at the subroutine (RTS itself)");
    CHECK(cpu.ssp == 0x000002FCu, "ssp decremented by 4");

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "RTS returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "*** pc is restored to JSR's own address PLUS 2 - the exact "
          "return address JSR itself pushed - JSR's own push and RTS's own pop are exact inverses, "
          "the same pairing precedent BSR+RTS already established (R0022)");
    CHECK(cpu.ssp == 0x00000300u, "ssp is restored to its original value - the frame is fully "
          "unwound");
}

int main(void)
{
    printf("=== Aminds CPU Program Control verification (R0288: JMP <ea>, JSR <ea>) ===\n\n");

    test_jmp_ai_basic();
    test_jmp_ai_leaves_sr_and_registers_unaffected();
    test_jmp_ai_is_deterministic_across_instances();

    test_jmp_di_basic();
    test_jmp_di_extension_word_read_failure_leaves_cpu_untouched();
    test_jmp_ix_basic();
    test_jmp_aw_basic();
    test_jmp_al_basic();
    test_jmp_pcdi_basic();
    test_jmp_pcix_basic();

    test_jsr_ai_basic();
    test_jsr_ai_pushes_correct_return_address();
    test_jsr_uses_usp_in_user_mode();
    test_jsr_write_failure_leaves_cpu_completely_unchanged();
    test_jsr_ai_does_not_modify_other_registers_or_sr();
    test_jsr_ai_is_deterministic_across_instances();

    test_jsr_di_basic();
    test_jsr_ix_basic();
    test_jsr_aw_basic();
    test_jsr_al_basic();
    test_jsr_pcdi_basic();
    test_jsr_pcix_basic();

    test_jsr_then_rts_round_trip_restores_flow();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
