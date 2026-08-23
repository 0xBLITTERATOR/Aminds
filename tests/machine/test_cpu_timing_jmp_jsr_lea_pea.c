/*
 * test_cpu_timing_jmp_jsr_lea_pea.c
 *
 * Host-Side Automated Validation for R0346 (Machine Timing milestone,
 * data-rollout batch B12): Table 8-10's JMP, JSR, LEA and PEA rows -
 * 28 forms, seven CONTROL addressing modes each.
 *
 * MOVEM, the table's fifth mnemonic, is deliberately NOT here. Its cost
 * is register-count-dependent and it owns two transcription-flagged
 * cells that R0326 quarantined until the batch implementing MOVEM
 * settles them (specs/instruction_timing_semantics.md Sec 8.3). That is
 * a different kind of work and gets its own Release.
 *
 * Each Table 8-10 cell is COMPLETE: the effective-address time is
 * already folded in, so unlike Tables 8-4 to 8-8 nothing is composed
 * with Table 8-1 here.
 *
 * FOUR of the 28 forms document one read more than this model performs
 * - the target prefetch S-1 does not model - and are recorded as X-P11:
 * JMP (An), JMP (d8,An,Xn), JMP (d8,PC,Xn), JSR (An). The other 24
 * match exactly. This file publishes and asserts the DOCUMENTED
 * figures per ADR-0014's contract; the real-access side of X-P11 is
 * asserted in test_cpu_timing_access_count.c.
 *
 * One printed asymmetry is noted rather than quarantined: JMP
 * (d8,An,Xn) is 14(3/0) while JSR (d8,An,Xn) is 22(2/2), so JMP
 * documents MORE reads than JSR for the same addressing mode even
 * though JSR does strictly more work. The cell is arithmetically and
 * semantically possible, so it rolls out as printed - the same
 * treatment R0326 gave MOVE to CCR beside MOVE to SR.
 *
 * NULL/argument handling, opcode correctness, branch targets and PC
 * advancement are covered by this project's own JMP/JSR/LEA/PEA suites.
 */
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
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

static void expect(const am_cpu_t *cpu, unsigned n, unsigned r, unsigned w, const char *what)
{
    char msg[220];
    snprintf(msg, sizeof(msg), "%s publishes %u(%u/%u)", what, n, r, w);
    CHECK(cpu->last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT
          && cpu->last_instruction_timing.n == (uint16_t)n
          && cpu->last_instruction_timing.r == (uint16_t)r
          && cpu->last_instruction_timing.w == (uint16_t)w, msg);
}

static void test_jmp_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_jmp_timing\n");

    /* JMP ai: Table 8-10 complete cell 8(2/0) - real access is 1 read SHORT (X-P11) */
    opcode = (uint16_t)(AM_CPU_OPCODE_JMP_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jmp ai executes");
    expect(&cpu, 8u, 2u, 0u, "jmp ai");

    /* JMP di: Table 8-10 complete cell 10(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_JMP_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jmp di executes");
    expect(&cpu, 10u, 2u, 0u, "jmp di");

    /* JMP ix: Table 8-10 complete cell 14(3/0) - real access is 1 read SHORT (X-P11) */
    opcode = (uint16_t)(AM_CPU_OPCODE_JMP_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jmp ix executes");
    expect(&cpu, 14u, 3u, 0u, "jmp ix");

    /* JMP aw: Table 8-10 complete cell 10(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_JMP_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jmp aw executes");
    expect(&cpu, 10u, 2u, 0u, "jmp aw");

    /* JMP al: Table 8-10 complete cell 12(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_JMP_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jmp al executes");
    expect(&cpu, 12u, 3u, 0u, "jmp al");

    /* JMP pcdi: Table 8-10 complete cell 10(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_JMP_PCDI_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jmp pcdi executes");
    expect(&cpu, 10u, 2u, 0u, "jmp pcdi");

    /* JMP pcix: Table 8-10 complete cell 14(3/0) - real access is 1 read SHORT (X-P11) */
    opcode = (uint16_t)(AM_CPU_OPCODE_JMP_PCIX_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jmp pcix executes");
    expect(&cpu, 14u, 3u, 0u, "jmp pcix");

}

static void test_jsr_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_jsr_timing\n");

    /* JSR ai: Table 8-10 complete cell 16(2/2) - real access is 1 read SHORT (X-P11) */
    opcode = (uint16_t)(AM_CPU_OPCODE_JSR_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jsr ai executes");
    expect(&cpu, 16u, 2u, 2u, "jsr ai");

    /* JSR di: Table 8-10 complete cell 18(2/2) */
    opcode = (uint16_t)(AM_CPU_OPCODE_JSR_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jsr di executes");
    expect(&cpu, 18u, 2u, 2u, "jsr di");

    /* JSR ix: Table 8-10 complete cell 22(2/2) */
    opcode = (uint16_t)(AM_CPU_OPCODE_JSR_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jsr ix executes");
    expect(&cpu, 22u, 2u, 2u, "jsr ix");

    /* JSR aw: Table 8-10 complete cell 18(2/2) */
    opcode = (uint16_t)(AM_CPU_OPCODE_JSR_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jsr aw executes");
    expect(&cpu, 18u, 2u, 2u, "jsr aw");

    /* JSR al: Table 8-10 complete cell 20(3/2) */
    opcode = (uint16_t)(AM_CPU_OPCODE_JSR_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jsr al executes");
    expect(&cpu, 20u, 3u, 2u, "jsr al");

    /* JSR pcdi: Table 8-10 complete cell 18(2/2) */
    opcode = (uint16_t)(AM_CPU_OPCODE_JSR_PCDI_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jsr pcdi executes");
    expect(&cpu, 18u, 2u, 2u, "jsr pcdi");

    /* JSR pcix: Table 8-10 complete cell 22(2/2) */
    opcode = (uint16_t)(AM_CPU_OPCODE_JSR_PCIX_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jsr pcix executes");
    expect(&cpu, 22u, 2u, 2u, "jsr pcix");

}

static void test_lea_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_lea_timing\n");

    /* LEA ai: Table 8-10 complete cell 4(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_LEA_AI_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lea ai executes");
    expect(&cpu, 4u, 1u, 0u, "lea ai");

    /* LEA di: Table 8-10 complete cell 8(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_LEA_DI_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lea di executes");
    expect(&cpu, 8u, 2u, 0u, "lea di");

    /* LEA ix: Table 8-10 complete cell 12(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_LEA_IX_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lea ix executes");
    expect(&cpu, 12u, 2u, 0u, "lea ix");

    /* LEA aw: Table 8-10 complete cell 8(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_LEA_AW_MATCH | (1u << 9));
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lea aw executes");
    expect(&cpu, 8u, 2u, 0u, "lea aw");

    /* LEA al: Table 8-10 complete cell 12(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_LEA_AL_MATCH | (1u << 9));
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lea al executes");
    expect(&cpu, 12u, 3u, 0u, "lea al");

    /* LEA pcdi: Table 8-10 complete cell 8(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_LEA_PCDI_MATCH | (1u << 9));
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lea pcdi executes");
    expect(&cpu, 8u, 2u, 0u, "lea pcdi");

    /* LEA pcix: Table 8-10 complete cell 12(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_LEA_PCIX_MATCH | (1u << 9));
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lea pcix executes");
    expect(&cpu, 12u, 2u, 0u, "lea pcix");

}

static void test_pea_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_pea_timing\n");

    /* PEA ai: Table 8-10 complete cell 12(1/2) */
    opcode = (uint16_t)(AM_CPU_OPCODE_PEA_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "pea ai executes");
    expect(&cpu, 12u, 1u, 2u, "pea ai");

    /* PEA di: Table 8-10 complete cell 16(2/2) */
    opcode = (uint16_t)(AM_CPU_OPCODE_PEA_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "pea di executes");
    expect(&cpu, 16u, 2u, 2u, "pea di");

    /* PEA ix: Table 8-10 complete cell 20(2/2) */
    opcode = (uint16_t)(AM_CPU_OPCODE_PEA_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "pea ix executes");
    expect(&cpu, 20u, 2u, 2u, "pea ix");

    /* PEA aw: Table 8-10 complete cell 16(2/2) */
    opcode = (uint16_t)(AM_CPU_OPCODE_PEA_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "pea aw executes");
    expect(&cpu, 16u, 2u, 2u, "pea aw");

    /* PEA al: Table 8-10 complete cell 20(3/2) */
    opcode = (uint16_t)(AM_CPU_OPCODE_PEA_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "pea al executes");
    expect(&cpu, 20u, 3u, 2u, "pea al");

    /* PEA pcdi: Table 8-10 complete cell 16(2/2) */
    opcode = (uint16_t)(AM_CPU_OPCODE_PEA_PCDI_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "pea pcdi executes");
    expect(&cpu, 16u, 2u, 2u, "pea pcdi");

    /* PEA pcix: Table 8-10 complete cell 20(2/2) */
    opcode = (uint16_t)(AM_CPU_OPCODE_PEA_PCIX_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "pea pcix executes");
    expect(&cpu, 20u, 2u, 2u, "pea pcix");

}

int main(void)
{
    printf("=== Aminds R0346 Machine Timing - Batch B12 (Table 8-10 JMP/JSR/LEA/PEA) verification ===\n\n");

    test_jmp_timing();
    test_jsr_timing();
    test_lea_timing();
    test_pea_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
