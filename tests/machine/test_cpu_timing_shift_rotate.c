/*
 * test_cpu_timing_shift_rotate.c
 *
 * Host-Side Automated Validation for R0343 (Machine Timing milestone,
 * data-rollout batch B9): the 103 remaining shift/rotate dispatch rows
 * of Table 8-7 (transcribed in R0325's Research record, finding F-10).
 *
 * Table 8-7 is ONE printed row covering all eight mnemonics
 * (ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR):
 *
 *     Register  Byte, Word : 6+2n(1/0)      Memory  Byte, Word : 8(1/1)+
 *               Long       : 8+2n(1/0)              Long       : -
 *
 * This is the campaign's first batch whose published `n` is COMPUTED
 * from runtime CPU state rather than selected from fixed constants.
 * ADR-0014 Decision 4 provides for exactly this shape ("count- and
 * mask-dependent forms use the documented formulas (6+2n ...) with n
 * supplied by the handler, which alone knows it") and Decision 1
 * defines EXACT as "the documented cell OR FORMULA" - so no new
 * mechanism, Class or ADR is involved. R0326 already attached one
 * proof-set form of this shape, LSL.W #n,Dn.
 *
 * THE INTERPRETIVE RISK THIS FILE EXISTS TO PIN DOWN. `n` is the RAW
 * shift count as loaded (masked to 6 bits, 0-63), never a reduced
 * "effective" rotate amount. ROXL/ROXR compute
 * `shift = orig_shift % (bits+1)` - 9 for Byte, 17 for Word, 33 for
 * Long - so a ROXL.B by 9 has NO net rotate effect and takes the
 * handler's own zero-effect early-return path, yet still costs
 * 6+2*9 = 24 clocks, because the hardware really performs nine rotate
 * steps. Those exact counts are asserted below, per size, for both
 * ROXL and ROXR. The plain shifts and rotates are likewise asserted at
 * count 0 (the other early-return path, 6+0) and at the 6-bit maximum
 * 63.
 *
 * Register forms perform NO memory access at any count: r/w stay (1/0)
 * throughout, which test_cpu_timing_access_count.c's own
 * test_match_rows_b9 confirms against the real bus.
 *
 * NULL/uninitialized-argument handling, opcode correctness, CCR
 * semantics and PC advancement are already covered by this project's
 * own per-mnemonic shift/rotate suites - not duplicated here.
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

static void expect(am_cpu_t *cpu, unsigned n, unsigned r, unsigned w, const char *what)
{
    char msg[220];
    snprintf(msg, sizeof(msg), "%s publishes %u(%u/%u)", what, n, r, w);
    CHECK(cpu->last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT
          && cpu->last_instruction_timing.n == (uint16_t)n
          && cpu->last_instruction_timing.r == (uint16_t)r
          && cpu->last_instruction_timing.w == (uint16_t)w, msg);
}

static void test_asl_immediate_counts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_asl_immediate_counts\n");

    /* ASL.B #1,D0 - Table 8-7 Register Byte: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_B_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.b #1,D0 executes");
    expect(&cpu, 8u, 1u, 0u, "asl.b #1,D0");

    /* ASL.B #8,D0 - Table 8-7 Register Byte: 6+2*8 = 22(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_B_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.b #8,D0 executes");
    expect(&cpu, 22u, 1u, 0u, "asl.b #8,D0");

    /* ASL.W #1,D0 - Table 8-7 Register Word: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w #1,D0 executes");
    expect(&cpu, 8u, 1u, 0u, "asl.w #1,D0");

    /* ASL.W #8,D0 - Table 8-7 Register Word: 6+2*8 = 22(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w #8,D0 executes");
    expect(&cpu, 22u, 1u, 0u, "asl.w #8,D0");

    /* ASL.L #1,D0 - Table 8-7 Register Long: 8+2*1 = 10(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.l #1,D0 executes");
    expect(&cpu, 10u, 1u, 0u, "asl.l #1,D0");

    /* ASL.L #8,D0 - Table 8-7 Register Long: 8+2*8 = 24(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.l #8,D0 executes");
    expect(&cpu, 24u, 1u, 0u, "asl.l #8,D0");

}

static void test_asl_register_counts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_asl_register_counts\n");

    /* ASL.B D1,D0 with D1=0: 6+2*0 = 6(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.b D1,D0 count=0 executes");
    expect(&cpu, 6u, 1u, 0u, "asl.b D1,D0 count=0");

    /* ASL.B D1,D0 with D1=1: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.b D1,D0 count=1 executes");
    expect(&cpu, 8u, 1u, 0u, "asl.b D1,D0 count=1");

    /* ASL.B D1,D0 with D1=63: 6+2*63 = 132(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.b D1,D0 count=63 executes");
    expect(&cpu, 132u, 1u, 0u, "asl.b D1,D0 count=63");

    /* ASL.W D1,D0 with D1=0: 6+2*0 = 6(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w D1,D0 count=0 executes");
    expect(&cpu, 6u, 1u, 0u, "asl.w D1,D0 count=0");

    /* ASL.W D1,D0 with D1=1: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w D1,D0 count=1 executes");
    expect(&cpu, 8u, 1u, 0u, "asl.w D1,D0 count=1");

    /* ASL.W D1,D0 with D1=63: 6+2*63 = 132(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w D1,D0 count=63 executes");
    expect(&cpu, 132u, 1u, 0u, "asl.w D1,D0 count=63");

    /* ASL.L D1,D0 with D1=0: 8+2*0 = 8(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.l D1,D0 count=0 executes");
    expect(&cpu, 8u, 1u, 0u, "asl.l D1,D0 count=0");

    /* ASL.L D1,D0 with D1=1: 8+2*1 = 10(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.l D1,D0 count=1 executes");
    expect(&cpu, 10u, 1u, 0u, "asl.l D1,D0 count=1");

    /* ASL.L D1,D0 with D1=63: 8+2*63 = 134(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.l D1,D0 count=63 executes");
    expect(&cpu, 134u, 1u, 0u, "asl.l D1,D0 count=63");

}

static void test_asl_memory_forms(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_asl_memory_forms\n");

    /* ASL.W <ai> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(ai, Word): 12(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_AI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w ai executes");
    expect(&cpu, 12u, 2u, 1u, "asl.w ai");

    /* ASL.W <pi> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(pi, Word): 12(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_PI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w pi executes");
    expect(&cpu, 12u, 2u, 1u, "asl.w pi");

    /* ASL.W <pd> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(pd, Word): 14(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_PD_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w pd executes");
    expect(&cpu, 14u, 2u, 1u, "asl.w pd");

    /* ASL.W <di> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(di, Word): 16(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_DI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w di executes");
    expect(&cpu, 16u, 3u, 1u, "asl.w di");

    /* ASL.W <ix> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(ix, Word): 18(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_IX_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w ix executes");
    expect(&cpu, 18u, 3u, 1u, "asl.w ix");

    /* ASL.W <aw> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(aw, Word): 16(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_AW_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w aw executes");
    expect(&cpu, 16u, 3u, 1u, "asl.w aw");

    /* ASL.W <al> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(al, Word): 20(4/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_AL_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w al executes");
    expect(&cpu, 20u, 4u, 1u, "asl.w al");

}

static void test_asr_immediate_counts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_asr_immediate_counts\n");

    /* ASR.B #1,D0 - Table 8-7 Register Byte: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_B_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.b #1,D0 executes");
    expect(&cpu, 8u, 1u, 0u, "asr.b #1,D0");

    /* ASR.B #8,D0 - Table 8-7 Register Byte: 6+2*8 = 22(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_B_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.b #8,D0 executes");
    expect(&cpu, 22u, 1u, 0u, "asr.b #8,D0");

    /* ASR.W #1,D0 - Table 8-7 Register Word: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w #1,D0 executes");
    expect(&cpu, 8u, 1u, 0u, "asr.w #1,D0");

    /* ASR.W #8,D0 - Table 8-7 Register Word: 6+2*8 = 22(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w #8,D0 executes");
    expect(&cpu, 22u, 1u, 0u, "asr.w #8,D0");

    /* ASR.L #1,D0 - Table 8-7 Register Long: 8+2*1 = 10(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.l #1,D0 executes");
    expect(&cpu, 10u, 1u, 0u, "asr.l #1,D0");

    /* ASR.L #8,D0 - Table 8-7 Register Long: 8+2*8 = 24(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.l #8,D0 executes");
    expect(&cpu, 24u, 1u, 0u, "asr.l #8,D0");

}

static void test_asr_register_counts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_asr_register_counts\n");

    /* ASR.B D1,D0 with D1=0: 6+2*0 = 6(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.b D1,D0 count=0 executes");
    expect(&cpu, 6u, 1u, 0u, "asr.b D1,D0 count=0");

    /* ASR.B D1,D0 with D1=1: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.b D1,D0 count=1 executes");
    expect(&cpu, 8u, 1u, 0u, "asr.b D1,D0 count=1");

    /* ASR.B D1,D0 with D1=63: 6+2*63 = 132(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.b D1,D0 count=63 executes");
    expect(&cpu, 132u, 1u, 0u, "asr.b D1,D0 count=63");

    /* ASR.W D1,D0 with D1=0: 6+2*0 = 6(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w D1,D0 count=0 executes");
    expect(&cpu, 6u, 1u, 0u, "asr.w D1,D0 count=0");

    /* ASR.W D1,D0 with D1=1: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w D1,D0 count=1 executes");
    expect(&cpu, 8u, 1u, 0u, "asr.w D1,D0 count=1");

    /* ASR.W D1,D0 with D1=63: 6+2*63 = 132(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w D1,D0 count=63 executes");
    expect(&cpu, 132u, 1u, 0u, "asr.w D1,D0 count=63");

    /* ASR.L D1,D0 with D1=0: 8+2*0 = 8(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.l D1,D0 count=0 executes");
    expect(&cpu, 8u, 1u, 0u, "asr.l D1,D0 count=0");

    /* ASR.L D1,D0 with D1=1: 8+2*1 = 10(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.l D1,D0 count=1 executes");
    expect(&cpu, 10u, 1u, 0u, "asr.l D1,D0 count=1");

    /* ASR.L D1,D0 with D1=63: 8+2*63 = 134(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.l D1,D0 count=63 executes");
    expect(&cpu, 134u, 1u, 0u, "asr.l D1,D0 count=63");

}

static void test_asr_memory_forms(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_asr_memory_forms\n");

    /* ASR.W <ai> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(ai, Word): 12(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_AI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w ai executes");
    expect(&cpu, 12u, 2u, 1u, "asr.w ai");

    /* ASR.W <pi> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(pi, Word): 12(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_PI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w pi executes");
    expect(&cpu, 12u, 2u, 1u, "asr.w pi");

    /* ASR.W <pd> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(pd, Word): 14(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_PD_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w pd executes");
    expect(&cpu, 14u, 2u, 1u, "asr.w pd");

    /* ASR.W <di> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(di, Word): 16(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_DI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w di executes");
    expect(&cpu, 16u, 3u, 1u, "asr.w di");

    /* ASR.W <ix> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(ix, Word): 18(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_IX_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w ix executes");
    expect(&cpu, 18u, 3u, 1u, "asr.w ix");

    /* ASR.W <aw> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(aw, Word): 16(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_AW_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w aw executes");
    expect(&cpu, 16u, 3u, 1u, "asr.w aw");

    /* ASR.W <al> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(al, Word): 20(4/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_AL_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w al executes");
    expect(&cpu, 20u, 4u, 1u, "asr.w al");

}

static void test_lsl_immediate_counts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_lsl_immediate_counts\n");

    /* LSL.B #1,D0 - Table 8-7 Register Byte: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_B_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.b #1,D0 executes");
    expect(&cpu, 8u, 1u, 0u, "lsl.b #1,D0");

    /* LSL.B #8,D0 - Table 8-7 Register Byte: 6+2*8 = 22(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_B_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.b #8,D0 executes");
    expect(&cpu, 22u, 1u, 0u, "lsl.b #8,D0");

    /* LSL.W #1,D0 - Table 8-7 Register Word: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w #1,D0 executes");
    expect(&cpu, 8u, 1u, 0u, "lsl.w #1,D0");

    /* LSL.W #8,D0 - Table 8-7 Register Word: 6+2*8 = 22(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w #8,D0 executes");
    expect(&cpu, 22u, 1u, 0u, "lsl.w #8,D0");

    /* LSL.L #1,D0 - Table 8-7 Register Long: 8+2*1 = 10(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_L_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.l #1,D0 executes");
    expect(&cpu, 10u, 1u, 0u, "lsl.l #1,D0");

    /* LSL.L #8,D0 - Table 8-7 Register Long: 8+2*8 = 24(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_L_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.l #8,D0 executes");
    expect(&cpu, 24u, 1u, 0u, "lsl.l #8,D0");

}

static void test_lsl_register_counts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_lsl_register_counts\n");

    /* LSL.B D1,D0 with D1=0: 6+2*0 = 6(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.b D1,D0 count=0 executes");
    expect(&cpu, 6u, 1u, 0u, "lsl.b D1,D0 count=0");

    /* LSL.B D1,D0 with D1=1: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.b D1,D0 count=1 executes");
    expect(&cpu, 8u, 1u, 0u, "lsl.b D1,D0 count=1");

    /* LSL.B D1,D0 with D1=63: 6+2*63 = 132(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.b D1,D0 count=63 executes");
    expect(&cpu, 132u, 1u, 0u, "lsl.b D1,D0 count=63");

    /* LSL.W D1,D0 with D1=0: 6+2*0 = 6(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w D1,D0 count=0 executes");
    expect(&cpu, 6u, 1u, 0u, "lsl.w D1,D0 count=0");

    /* LSL.W D1,D0 with D1=1: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w D1,D0 count=1 executes");
    expect(&cpu, 8u, 1u, 0u, "lsl.w D1,D0 count=1");

    /* LSL.W D1,D0 with D1=63: 6+2*63 = 132(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w D1,D0 count=63 executes");
    expect(&cpu, 132u, 1u, 0u, "lsl.w D1,D0 count=63");

    /* LSL.L D1,D0 with D1=0: 8+2*0 = 8(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.l D1,D0 count=0 executes");
    expect(&cpu, 8u, 1u, 0u, "lsl.l D1,D0 count=0");

    /* LSL.L D1,D0 with D1=1: 8+2*1 = 10(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.l D1,D0 count=1 executes");
    expect(&cpu, 10u, 1u, 0u, "lsl.l D1,D0 count=1");

    /* LSL.L D1,D0 with D1=63: 8+2*63 = 134(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.l D1,D0 count=63 executes");
    expect(&cpu, 134u, 1u, 0u, "lsl.l D1,D0 count=63");

}

static void test_lsl_memory_forms(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_lsl_memory_forms\n");

    /* LSL.W <ai> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(ai, Word): 12(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_AI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w ai executes");
    expect(&cpu, 12u, 2u, 1u, "lsl.w ai");

    /* LSL.W <pi> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(pi, Word): 12(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_PI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w pi executes");
    expect(&cpu, 12u, 2u, 1u, "lsl.w pi");

    /* LSL.W <pd> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(pd, Word): 14(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_PD_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w pd executes");
    expect(&cpu, 14u, 2u, 1u, "lsl.w pd");

    /* LSL.W <di> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(di, Word): 16(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_DI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w di executes");
    expect(&cpu, 16u, 3u, 1u, "lsl.w di");

    /* LSL.W <ix> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(ix, Word): 18(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_IX_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w ix executes");
    expect(&cpu, 18u, 3u, 1u, "lsl.w ix");

    /* LSL.W <aw> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(aw, Word): 16(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_AW_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w aw executes");
    expect(&cpu, 16u, 3u, 1u, "lsl.w aw");

    /* LSL.W <al> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(al, Word): 20(4/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_AL_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w al executes");
    expect(&cpu, 20u, 4u, 1u, "lsl.w al");

}

static void test_lsr_immediate_counts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_lsr_immediate_counts\n");

    /* LSR.B #1,D0 - Table 8-7 Register Byte: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_B_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.b #1,D0 executes");
    expect(&cpu, 8u, 1u, 0u, "lsr.b #1,D0");

    /* LSR.B #8,D0 - Table 8-7 Register Byte: 6+2*8 = 22(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_B_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.b #8,D0 executes");
    expect(&cpu, 22u, 1u, 0u, "lsr.b #8,D0");

    /* LSR.W #1,D0 - Table 8-7 Register Word: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w #1,D0 executes");
    expect(&cpu, 8u, 1u, 0u, "lsr.w #1,D0");

    /* LSR.W #8,D0 - Table 8-7 Register Word: 6+2*8 = 22(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w #8,D0 executes");
    expect(&cpu, 22u, 1u, 0u, "lsr.w #8,D0");

    /* LSR.L #1,D0 - Table 8-7 Register Long: 8+2*1 = 10(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_L_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.l #1,D0 executes");
    expect(&cpu, 10u, 1u, 0u, "lsr.l #1,D0");

    /* LSR.L #8,D0 - Table 8-7 Register Long: 8+2*8 = 24(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_L_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.l #8,D0 executes");
    expect(&cpu, 24u, 1u, 0u, "lsr.l #8,D0");

}

static void test_lsr_register_counts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_lsr_register_counts\n");

    /* LSR.B D1,D0 with D1=0: 6+2*0 = 6(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.b D1,D0 count=0 executes");
    expect(&cpu, 6u, 1u, 0u, "lsr.b D1,D0 count=0");

    /* LSR.B D1,D0 with D1=1: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.b D1,D0 count=1 executes");
    expect(&cpu, 8u, 1u, 0u, "lsr.b D1,D0 count=1");

    /* LSR.B D1,D0 with D1=63: 6+2*63 = 132(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.b D1,D0 count=63 executes");
    expect(&cpu, 132u, 1u, 0u, "lsr.b D1,D0 count=63");

    /* LSR.W D1,D0 with D1=0: 6+2*0 = 6(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w D1,D0 count=0 executes");
    expect(&cpu, 6u, 1u, 0u, "lsr.w D1,D0 count=0");

    /* LSR.W D1,D0 with D1=1: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w D1,D0 count=1 executes");
    expect(&cpu, 8u, 1u, 0u, "lsr.w D1,D0 count=1");

    /* LSR.W D1,D0 with D1=63: 6+2*63 = 132(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w D1,D0 count=63 executes");
    expect(&cpu, 132u, 1u, 0u, "lsr.w D1,D0 count=63");

    /* LSR.L D1,D0 with D1=0: 8+2*0 = 8(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.l D1,D0 count=0 executes");
    expect(&cpu, 8u, 1u, 0u, "lsr.l D1,D0 count=0");

    /* LSR.L D1,D0 with D1=1: 8+2*1 = 10(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.l D1,D0 count=1 executes");
    expect(&cpu, 10u, 1u, 0u, "lsr.l D1,D0 count=1");

    /* LSR.L D1,D0 with D1=63: 8+2*63 = 134(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.l D1,D0 count=63 executes");
    expect(&cpu, 134u, 1u, 0u, "lsr.l D1,D0 count=63");

}

static void test_lsr_memory_forms(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_lsr_memory_forms\n");

    /* LSR.W <ai> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(ai, Word): 12(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_AI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w ai executes");
    expect(&cpu, 12u, 2u, 1u, "lsr.w ai");

    /* LSR.W <pi> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(pi, Word): 12(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_PI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w pi executes");
    expect(&cpu, 12u, 2u, 1u, "lsr.w pi");

    /* LSR.W <pd> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(pd, Word): 14(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_PD_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w pd executes");
    expect(&cpu, 14u, 2u, 1u, "lsr.w pd");

    /* LSR.W <di> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(di, Word): 16(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_DI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w di executes");
    expect(&cpu, 16u, 3u, 1u, "lsr.w di");

    /* LSR.W <ix> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(ix, Word): 18(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_IX_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w ix executes");
    expect(&cpu, 18u, 3u, 1u, "lsr.w ix");

    /* LSR.W <aw> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(aw, Word): 16(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_AW_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w aw executes");
    expect(&cpu, 16u, 3u, 1u, "lsr.w aw");

    /* LSR.W <al> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(al, Word): 20(4/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_AL_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w al executes");
    expect(&cpu, 20u, 4u, 1u, "lsr.w al");

}

static void test_rol_immediate_counts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_rol_immediate_counts\n");

    /* ROL.B #1,D0 - Table 8-7 Register Byte: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_B_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.b #1,D0 executes");
    expect(&cpu, 8u, 1u, 0u, "rol.b #1,D0");

    /* ROL.B #8,D0 - Table 8-7 Register Byte: 6+2*8 = 22(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_B_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.b #8,D0 executes");
    expect(&cpu, 22u, 1u, 0u, "rol.b #8,D0");

    /* ROL.W #1,D0 - Table 8-7 Register Word: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w #1,D0 executes");
    expect(&cpu, 8u, 1u, 0u, "rol.w #1,D0");

    /* ROL.W #8,D0 - Table 8-7 Register Word: 6+2*8 = 22(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w #8,D0 executes");
    expect(&cpu, 22u, 1u, 0u, "rol.w #8,D0");

    /* ROL.L #1,D0 - Table 8-7 Register Long: 8+2*1 = 10(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_L_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.l #1,D0 executes");
    expect(&cpu, 10u, 1u, 0u, "rol.l #1,D0");

    /* ROL.L #8,D0 - Table 8-7 Register Long: 8+2*8 = 24(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_L_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.l #8,D0 executes");
    expect(&cpu, 24u, 1u, 0u, "rol.l #8,D0");

}

static void test_rol_register_counts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_rol_register_counts\n");

    /* ROL.B D1,D0 with D1=0: 6+2*0 = 6(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.b D1,D0 count=0 executes");
    expect(&cpu, 6u, 1u, 0u, "rol.b D1,D0 count=0");

    /* ROL.B D1,D0 with D1=1: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.b D1,D0 count=1 executes");
    expect(&cpu, 8u, 1u, 0u, "rol.b D1,D0 count=1");

    /* ROL.B D1,D0 with D1=63: 6+2*63 = 132(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.b D1,D0 count=63 executes");
    expect(&cpu, 132u, 1u, 0u, "rol.b D1,D0 count=63");

    /* ROL.W D1,D0 with D1=0: 6+2*0 = 6(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w D1,D0 count=0 executes");
    expect(&cpu, 6u, 1u, 0u, "rol.w D1,D0 count=0");

    /* ROL.W D1,D0 with D1=1: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w D1,D0 count=1 executes");
    expect(&cpu, 8u, 1u, 0u, "rol.w D1,D0 count=1");

    /* ROL.W D1,D0 with D1=63: 6+2*63 = 132(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w D1,D0 count=63 executes");
    expect(&cpu, 132u, 1u, 0u, "rol.w D1,D0 count=63");

    /* ROL.L D1,D0 with D1=0: 8+2*0 = 8(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.l D1,D0 count=0 executes");
    expect(&cpu, 8u, 1u, 0u, "rol.l D1,D0 count=0");

    /* ROL.L D1,D0 with D1=1: 8+2*1 = 10(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.l D1,D0 count=1 executes");
    expect(&cpu, 10u, 1u, 0u, "rol.l D1,D0 count=1");

    /* ROL.L D1,D0 with D1=63: 8+2*63 = 134(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.l D1,D0 count=63 executes");
    expect(&cpu, 134u, 1u, 0u, "rol.l D1,D0 count=63");

}

static void test_rol_memory_forms(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_rol_memory_forms\n");

    /* ROL.W <ai> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(ai, Word): 12(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_AI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w ai executes");
    expect(&cpu, 12u, 2u, 1u, "rol.w ai");

    /* ROL.W <pi> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(pi, Word): 12(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_PI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w pi executes");
    expect(&cpu, 12u, 2u, 1u, "rol.w pi");

    /* ROL.W <pd> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(pd, Word): 14(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_PD_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w pd executes");
    expect(&cpu, 14u, 2u, 1u, "rol.w pd");

    /* ROL.W <di> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(di, Word): 16(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_DI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w di executes");
    expect(&cpu, 16u, 3u, 1u, "rol.w di");

    /* ROL.W <ix> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(ix, Word): 18(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_IX_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w ix executes");
    expect(&cpu, 18u, 3u, 1u, "rol.w ix");

    /* ROL.W <aw> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(aw, Word): 16(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_AW_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w aw executes");
    expect(&cpu, 16u, 3u, 1u, "rol.w aw");

    /* ROL.W <al> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(al, Word): 20(4/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_AL_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w al executes");
    expect(&cpu, 20u, 4u, 1u, "rol.w al");

}

static void test_ror_immediate_counts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ror_immediate_counts\n");

    /* ROR.B #1,D0 - Table 8-7 Register Byte: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_B_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.b #1,D0 executes");
    expect(&cpu, 8u, 1u, 0u, "ror.b #1,D0");

    /* ROR.B #8,D0 - Table 8-7 Register Byte: 6+2*8 = 22(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_B_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.b #8,D0 executes");
    expect(&cpu, 22u, 1u, 0u, "ror.b #8,D0");

    /* ROR.W #1,D0 - Table 8-7 Register Word: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w #1,D0 executes");
    expect(&cpu, 8u, 1u, 0u, "ror.w #1,D0");

    /* ROR.W #8,D0 - Table 8-7 Register Word: 6+2*8 = 22(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w #8,D0 executes");
    expect(&cpu, 22u, 1u, 0u, "ror.w #8,D0");

    /* ROR.L #1,D0 - Table 8-7 Register Long: 8+2*1 = 10(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_L_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.l #1,D0 executes");
    expect(&cpu, 10u, 1u, 0u, "ror.l #1,D0");

    /* ROR.L #8,D0 - Table 8-7 Register Long: 8+2*8 = 24(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_L_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.l #8,D0 executes");
    expect(&cpu, 24u, 1u, 0u, "ror.l #8,D0");

}

static void test_ror_register_counts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ror_register_counts\n");

    /* ROR.B D1,D0 with D1=0: 6+2*0 = 6(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.b D1,D0 count=0 executes");
    expect(&cpu, 6u, 1u, 0u, "ror.b D1,D0 count=0");

    /* ROR.B D1,D0 with D1=1: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.b D1,D0 count=1 executes");
    expect(&cpu, 8u, 1u, 0u, "ror.b D1,D0 count=1");

    /* ROR.B D1,D0 with D1=63: 6+2*63 = 132(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.b D1,D0 count=63 executes");
    expect(&cpu, 132u, 1u, 0u, "ror.b D1,D0 count=63");

    /* ROR.W D1,D0 with D1=0: 6+2*0 = 6(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w D1,D0 count=0 executes");
    expect(&cpu, 6u, 1u, 0u, "ror.w D1,D0 count=0");

    /* ROR.W D1,D0 with D1=1: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w D1,D0 count=1 executes");
    expect(&cpu, 8u, 1u, 0u, "ror.w D1,D0 count=1");

    /* ROR.W D1,D0 with D1=63: 6+2*63 = 132(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w D1,D0 count=63 executes");
    expect(&cpu, 132u, 1u, 0u, "ror.w D1,D0 count=63");

    /* ROR.L D1,D0 with D1=0: 8+2*0 = 8(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.l D1,D0 count=0 executes");
    expect(&cpu, 8u, 1u, 0u, "ror.l D1,D0 count=0");

    /* ROR.L D1,D0 with D1=1: 8+2*1 = 10(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.l D1,D0 count=1 executes");
    expect(&cpu, 10u, 1u, 0u, "ror.l D1,D0 count=1");

    /* ROR.L D1,D0 with D1=63: 8+2*63 = 134(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.l D1,D0 count=63 executes");
    expect(&cpu, 134u, 1u, 0u, "ror.l D1,D0 count=63");

}

static void test_ror_memory_forms(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ror_memory_forms\n");

    /* ROR.W <ai> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(ai, Word): 12(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_AI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w ai executes");
    expect(&cpu, 12u, 2u, 1u, "ror.w ai");

    /* ROR.W <pi> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(pi, Word): 12(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_PI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w pi executes");
    expect(&cpu, 12u, 2u, 1u, "ror.w pi");

    /* ROR.W <pd> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(pd, Word): 14(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_PD_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w pd executes");
    expect(&cpu, 14u, 2u, 1u, "ror.w pd");

    /* ROR.W <di> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(di, Word): 16(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_DI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w di executes");
    expect(&cpu, 16u, 3u, 1u, "ror.w di");

    /* ROR.W <ix> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(ix, Word): 18(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_IX_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w ix executes");
    expect(&cpu, 18u, 3u, 1u, "ror.w ix");

    /* ROR.W <aw> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(aw, Word): 16(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_AW_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w aw executes");
    expect(&cpu, 16u, 3u, 1u, "ror.w aw");

    /* ROR.W <al> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(al, Word): 20(4/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_AL_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w al executes");
    expect(&cpu, 20u, 4u, 1u, "ror.w al");

}

static void test_roxl_immediate_counts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_roxl_immediate_counts\n");

    /* ROXL.B #1,D0 - Table 8-7 Register Byte: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_B_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.b #1,D0 executes");
    expect(&cpu, 8u, 1u, 0u, "roxl.b #1,D0");

    /* ROXL.B #8,D0 - Table 8-7 Register Byte: 6+2*8 = 22(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_B_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.b #8,D0 executes");
    expect(&cpu, 22u, 1u, 0u, "roxl.b #8,D0");

    /* ROXL.W #1,D0 - Table 8-7 Register Word: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w #1,D0 executes");
    expect(&cpu, 8u, 1u, 0u, "roxl.w #1,D0");

    /* ROXL.W #8,D0 - Table 8-7 Register Word: 6+2*8 = 22(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w #8,D0 executes");
    expect(&cpu, 22u, 1u, 0u, "roxl.w #8,D0");

    /* ROXL.L #1,D0 - Table 8-7 Register Long: 8+2*1 = 10(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_L_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.l #1,D0 executes");
    expect(&cpu, 10u, 1u, 0u, "roxl.l #1,D0");

    /* ROXL.L #8,D0 - Table 8-7 Register Long: 8+2*8 = 24(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_L_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.l #8,D0 executes");
    expect(&cpu, 24u, 1u, 0u, "roxl.l #8,D0");

}

static void test_roxl_register_counts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_roxl_register_counts\n");

    /* ROXL.B D1,D0 with D1=0: 6+2*0 = 6(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.b D1,D0 count=0 executes");
    expect(&cpu, 6u, 1u, 0u, "roxl.b D1,D0 count=0");

    /* ROXL.B D1,D0 with D1=1: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.b D1,D0 count=1 executes");
    expect(&cpu, 8u, 1u, 0u, "roxl.b D1,D0 count=1");

    /* ROXL.B D1,D0 with D1=63: 6+2*63 = 132(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.b D1,D0 count=63 executes");
    expect(&cpu, 132u, 1u, 0u, "roxl.b D1,D0 count=63");

    /* ROXL.B D1,D0 with D1=9: 6+2*9 = 24(1/0) - NO net rotate effect (count %% 9 == 0) yet still 6+2*9 clocks */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 9u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.b D1,D0 count=9 executes");
    expect(&cpu, 24u, 1u, 0u, "roxl.b D1,D0 count=9");

    /* ROXL.W D1,D0 with D1=0: 6+2*0 = 6(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w D1,D0 count=0 executes");
    expect(&cpu, 6u, 1u, 0u, "roxl.w D1,D0 count=0");

    /* ROXL.W D1,D0 with D1=1: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w D1,D0 count=1 executes");
    expect(&cpu, 8u, 1u, 0u, "roxl.w D1,D0 count=1");

    /* ROXL.W D1,D0 with D1=63: 6+2*63 = 132(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w D1,D0 count=63 executes");
    expect(&cpu, 132u, 1u, 0u, "roxl.w D1,D0 count=63");

    /* ROXL.W D1,D0 with D1=17: 6+2*17 = 40(1/0) - NO net rotate effect (count %% 17 == 0) yet still 6+2*17 clocks */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 17u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w D1,D0 count=17 executes");
    expect(&cpu, 40u, 1u, 0u, "roxl.w D1,D0 count=17");

    /* ROXL.L D1,D0 with D1=0: 8+2*0 = 8(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.l D1,D0 count=0 executes");
    expect(&cpu, 8u, 1u, 0u, "roxl.l D1,D0 count=0");

    /* ROXL.L D1,D0 with D1=1: 8+2*1 = 10(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.l D1,D0 count=1 executes");
    expect(&cpu, 10u, 1u, 0u, "roxl.l D1,D0 count=1");

    /* ROXL.L D1,D0 with D1=63: 8+2*63 = 134(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.l D1,D0 count=63 executes");
    expect(&cpu, 134u, 1u, 0u, "roxl.l D1,D0 count=63");

    /* ROXL.L D1,D0 with D1=33: 8+2*33 = 74(1/0) - NO net rotate effect (count %% 33 == 0) yet still 8+2*33 clocks */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 33u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.l D1,D0 count=33 executes");
    expect(&cpu, 74u, 1u, 0u, "roxl.l D1,D0 count=33");

}

static void test_roxl_memory_forms(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_roxl_memory_forms\n");

    /* ROXL.W <ai> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(ai, Word): 12(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_AI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w ai executes");
    expect(&cpu, 12u, 2u, 1u, "roxl.w ai");

    /* ROXL.W <pi> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(pi, Word): 12(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_PI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w pi executes");
    expect(&cpu, 12u, 2u, 1u, "roxl.w pi");

    /* ROXL.W <pd> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(pd, Word): 14(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_PD_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w pd executes");
    expect(&cpu, 14u, 2u, 1u, "roxl.w pd");

    /* ROXL.W <di> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(di, Word): 16(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_DI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w di executes");
    expect(&cpu, 16u, 3u, 1u, "roxl.w di");

    /* ROXL.W <ix> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(ix, Word): 18(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_IX_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w ix executes");
    expect(&cpu, 18u, 3u, 1u, "roxl.w ix");

    /* ROXL.W <aw> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(aw, Word): 16(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_AW_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w aw executes");
    expect(&cpu, 16u, 3u, 1u, "roxl.w aw");

    /* ROXL.W <al> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(al, Word): 20(4/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_AL_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w al executes");
    expect(&cpu, 20u, 4u, 1u, "roxl.w al");

}

static void test_roxr_immediate_counts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_roxr_immediate_counts\n");

    /* ROXR.B #1,D0 - Table 8-7 Register Byte: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_B_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.b #1,D0 executes");
    expect(&cpu, 8u, 1u, 0u, "roxr.b #1,D0");

    /* ROXR.B #8,D0 - Table 8-7 Register Byte: 6+2*8 = 22(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_B_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.b #8,D0 executes");
    expect(&cpu, 22u, 1u, 0u, "roxr.b #8,D0");

    /* ROXR.W #1,D0 - Table 8-7 Register Word: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w #1,D0 executes");
    expect(&cpu, 8u, 1u, 0u, "roxr.w #1,D0");

    /* ROXR.W #8,D0 - Table 8-7 Register Word: 6+2*8 = 22(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w #8,D0 executes");
    expect(&cpu, 22u, 1u, 0u, "roxr.w #8,D0");

    /* ROXR.L #1,D0 - Table 8-7 Register Long: 8+2*1 = 10(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_L_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.l #1,D0 executes");
    expect(&cpu, 10u, 1u, 0u, "roxr.l #1,D0");

    /* ROXR.L #8,D0 - Table 8-7 Register Long: 8+2*8 = 24(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_L_DN_MATCH | (0u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.l #8,D0 executes");
    expect(&cpu, 24u, 1u, 0u, "roxr.l #8,D0");

}

static void test_roxr_register_counts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_roxr_register_counts\n");

    /* ROXR.B D1,D0 with D1=0: 6+2*0 = 6(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.b D1,D0 count=0 executes");
    expect(&cpu, 6u, 1u, 0u, "roxr.b D1,D0 count=0");

    /* ROXR.B D1,D0 with D1=1: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.b D1,D0 count=1 executes");
    expect(&cpu, 8u, 1u, 0u, "roxr.b D1,D0 count=1");

    /* ROXR.B D1,D0 with D1=63: 6+2*63 = 132(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.b D1,D0 count=63 executes");
    expect(&cpu, 132u, 1u, 0u, "roxr.b D1,D0 count=63");

    /* ROXR.B D1,D0 with D1=9: 6+2*9 = 24(1/0) - NO net rotate effect (count %% 9 == 0) yet still 6+2*9 clocks */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_B_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 9u;
    cpu.d[0] = 0x00000012u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.b D1,D0 count=9 executes");
    expect(&cpu, 24u, 1u, 0u, "roxr.b D1,D0 count=9");

    /* ROXR.W D1,D0 with D1=0: 6+2*0 = 6(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w D1,D0 count=0 executes");
    expect(&cpu, 6u, 1u, 0u, "roxr.w D1,D0 count=0");

    /* ROXR.W D1,D0 with D1=1: 6+2*1 = 8(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w D1,D0 count=1 executes");
    expect(&cpu, 8u, 1u, 0u, "roxr.w D1,D0 count=1");

    /* ROXR.W D1,D0 with D1=63: 6+2*63 = 132(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w D1,D0 count=63 executes");
    expect(&cpu, 132u, 1u, 0u, "roxr.w D1,D0 count=63");

    /* ROXR.W D1,D0 with D1=17: 6+2*17 = 40(1/0) - NO net rotate effect (count %% 17 == 0) yet still 6+2*17 clocks */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 17u;
    cpu.d[0] = 0x00001234u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w D1,D0 count=17 executes");
    expect(&cpu, 40u, 1u, 0u, "roxr.w D1,D0 count=17");

    /* ROXR.L D1,D0 with D1=0: 8+2*0 = 8(1/0) - the zero-count early-return path */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.l D1,D0 count=0 executes");
    expect(&cpu, 8u, 1u, 0u, "roxr.l D1,D0 count=0");

    /* ROXR.L D1,D0 with D1=1: 8+2*1 = 10(1/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.l D1,D0 count=1 executes");
    expect(&cpu, 10u, 1u, 0u, "roxr.l D1,D0 count=1");

    /* ROXR.L D1,D0 with D1=63: 8+2*63 = 134(1/0) - the 6-bit maximum */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 63u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.l D1,D0 count=63 executes");
    expect(&cpu, 134u, 1u, 0u, "roxr.l D1,D0 count=63");

    /* ROXR.L D1,D0 with D1=33: 8+2*33 = 74(1/0) - NO net rotate effect (count %% 33 == 0) yet still 8+2*33 clocks */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_L_DN_R_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 33u;
    cpu.d[0] = 0x12345678u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.l D1,D0 count=33 executes");
    expect(&cpu, 74u, 1u, 0u, "roxr.l D1,D0 count=33");

}

static void test_roxr_memory_forms(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_roxr_memory_forms\n");

    /* ROXR.W <ai> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(ai, Word): 12(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_AI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w ai executes");
    expect(&cpu, 12u, 2u, 1u, "roxr.w ai");

    /* ROXR.W <pi> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(pi, Word): 12(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_PI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w pi executes");
    expect(&cpu, 12u, 2u, 1u, "roxr.w pi");

    /* ROXR.W <pd> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(pd, Word): 14(2/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_PD_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w pd executes");
    expect(&cpu, 14u, 2u, 1u, "roxr.w pd");

    /* ROXR.W <di> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(di, Word): 16(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_DI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w di executes");
    expect(&cpu, 16u, 3u, 1u, "roxr.w di");

    /* ROXR.W <ix> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(ix, Word): 18(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_IX_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w ix executes");
    expect(&cpu, 18u, 3u, 1u, "roxr.w ix");

    /* ROXR.W <aw> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(aw, Word): 16(3/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_AW_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w aw executes");
    expect(&cpu, 16u, 3u, 1u, "roxr.w aw");

    /* ROXR.W <al> - Table 8-7 Memory base (8,1,1) + Table 8-1 EA(al, Word): 20(4/1) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_AL_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w al executes");
    expect(&cpu, 20u, 4u, 1u, "roxr.w al");

}

int main(void)
{
    printf("=== Aminds R0343 Machine Timing - Batch B9 (Table 8-7 Shift/Rotate) verification ===\n\n");

    test_asl_immediate_counts();
    test_asl_register_counts();
    test_asl_memory_forms();
    test_asr_immediate_counts();
    test_asr_register_counts();
    test_asr_memory_forms();
    test_lsl_immediate_counts();
    test_lsl_register_counts();
    test_lsl_memory_forms();
    test_lsr_immediate_counts();
    test_lsr_register_counts();
    test_lsr_memory_forms();
    test_rol_immediate_counts();
    test_rol_register_counts();
    test_rol_memory_forms();
    test_ror_immediate_counts();
    test_ror_register_counts();
    test_ror_memory_forms();
    test_roxl_immediate_counts();
    test_roxl_register_counts();
    test_roxl_memory_forms();
    test_roxr_immediate_counts();
    test_roxr_register_counts();
    test_roxr_memory_forms();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
