/*
 * test_cpu_addi.c
 *
 * Host-Side Automated Validation for the ADDI mnemonic: R0266 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * ADDI.B/.W/.L #imm,Dn is a GENUINELY SEPARATE opcode from the
 * already-implemented `ADD #imm,Dn` shape (ADD's own general opcode
 * with its EA field set to immediate addressing mode) - see
 * AM_CPU_OPCODE_ADDI_B_DN_MASK's own doc comment in am_cpu.h and
 * R0265's own CMPI-vs-CMP-immediate-EA precedent for the full
 * reasoning. Reuses handle_cmpi_{b,w,l}_dn's own immediate-fetch
 * idiom combined with handle_add_l_dn_dn's own CCR formula (X mirrors
 * C), writing the result back to Dn.
 *
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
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

static uint16_t addi_b_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_ADDI_B_DN_MATCH | reg); }
static uint16_t addi_w_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_ADDI_W_DN_MATCH | reg); }
static uint16_t addi_l_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_ADDI_L_DN_MATCH | reg); }

static void test_addi_l_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_l_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, addi_l_opcode(3u));
    am_memory_write32(&memory, 0x00000102u, 0x00000005u);
    cpu.pc = 0x00000100u;
    cpu.d[3] = 0x0000000Au;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.L #5,D3 returns AM_OK");
    CHECK(cpu.pc == 0x00000106u, "pc advances by exactly 6 - opcode word + two 16-bit immediate words");
    CHECK(cpu.d[3] == 0x0000000Fu, "D3 = 10 + 5 = 15");
}

static void test_addi_l_v_c_boundary(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_l_v_c_boundary\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, addi_l_opcode(1u));
    am_memory_write32(&memory, 0x00000112u, 0x00000001u);
    cpu.pc = 0x00000110u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "*** 0x7FFFFFFF + 1 wraps into a negative-looking result - the same "
          "boundary handle_add_l_dn_dn's own spec already established, reused verbatim");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: signed overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_addi_l_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_l_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, addi_l_opcode(1u));
    am_memory_write32(&memory, 0x00000122u, 0x00000001u);
    cpu.pc = 0x00000120u;
    cpu.d[1] = 0xFFFFFFFFu; /* -1 + 1 = 0, unsigned carry out */
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set (unsigned carry)");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "*** X mirrors C - unlike CMPI, ADDI DOES propagate the carry into X");
}

static void test_addi_l_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_l_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, addi_l_opcode(1u));
    am_memory_write32(&memory, 0x00000132u, 0x00000001u);
    cpu.pc = 0x00000130u;
    cpu.d[1] = 0x00000001u; /* 1 + 1 = 2, no carry */
    cpu.sr = (uint16_t)(AM_CPU_SR_X | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X mirrors C - clears along with it");
}

static void test_addi_l_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_addi_l_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, addi_l_opcode(1u)); /* pc+2 = 0x3FE, +4 = 0x402 > range */
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the immediate read fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_addi_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, addi_l_opcode(2u));
    am_memory_write32(&memory, 0x00000142u, 0x00000001u);
    cpu.pc = 0x00000140u;
    poison_registers(&cpu);
    cpu.d[2] = 0x00000005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x00000006u, "D2 = 5 + 1 = 6");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_addi_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_addi_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, addi_l_opcode(1u));
    am_memory_write32(&memory, 0x00000152u, 0x00000001u);
    cpu.pc = 0x00000150u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by ADDI.L");
}

static void test_addi_l_does_not_misdecode_subi_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_l_does_not_misdecode_subi_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* SUBI.L Dn (top byte 0x04) - structurally adjacent to ADDI's own 0x06 */
    am_memory_write16(&memory, 0x00000160u, (uint16_t)(AM_CPU_OPCODE_SUBI_L_DN_MATCH | 1u));
    am_memory_write32(&memory, 0x00000162u, 0x00000001u);
    cpu.pc = 0x00000160u;
    cpu.d[1] = 0x0000000Au;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000009u, "the SUBI.L-shaped opcode still decodes to its OWN real effect "
          "(10 - 1 = 9), not ADDI's own - the two adjacent top bytes never collide");
}

static void test_addi_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addi_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000170u, addi_l_opcode(2u));
    am_memory_write16(&memory_b, 0x00000170u, addi_l_opcode(2u));
    am_memory_write32(&memory_a, 0x00000172u, 5u);
    am_memory_write32(&memory_b, 0x00000172u, 5u);
    cpu_a.pc = 0x00000170u;
    cpu_b.pc = 0x00000170u;
    cpu_a.d[2] = 10u;
    cpu_b.d[2] = 10u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDI.L with identical starting state are byte-for-byte identical");
}

static void test_addi_b_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_b_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, addi_b_opcode(3u));
    am_memory_write16(&memory, 0x00000182u, 0x0005u);
    cpu.pc = 0x00000180u;
    cpu.d[3] = 0x1234000Au;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.B #5,D3 returns AM_OK");
    CHECK(cpu.pc == 0x00000184u, "pc advances by exactly 4");
    CHECK(cpu.d[3] == 0x1234000Fu, "D3's low byte = 10 + 5 = 15, upper 24 bits preserved");
}

static void test_addi_b_does_not_misdecode_w_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_b_does_not_misdecode_w_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, addi_l_opcode(3u));
    am_memory_write32(&memory, 0x00000192u, 1u);
    cpu.pc = 0x00000190u;
    cpu.d[3] = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 1u, "ADDI.L (size field 10) still decodes to its own real effect, unaffected by "
          "this Release's own new size-00 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, addi_w_opcode(3u));
    am_memory_write16(&memory, 0x000001A2u, 1u);
    cpu.pc = 0x000001A0u;
    cpu.d[3] = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 1u, "ADDI.W (size field 01) still decodes to its own real effect, unaffected by "
          "this Release's own new size-00 row");
}

static void test_addi_w_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_w_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, addi_w_opcode(3u));
    am_memory_write16(&memory, 0x000001B2u, 0x0005u);
    cpu.pc = 0x000001B0u;
    cpu.d[3] = 0x1234000Au;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.W #5,D3 returns AM_OK");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by exactly 4");
    CHECK(cpu.d[3] == 0x1234000Fu, "D3's low word = 10 + 5 = 15, upper 16 bits preserved");
}

static void test_addi_w_does_not_misdecode_b_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_w_does_not_misdecode_b_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, addi_l_opcode(3u));
    am_memory_write32(&memory, 0x000001C2u, 1u);
    cpu.pc = 0x000001C0u;
    cpu.d[3] = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 1u, "ADDI.L (size field 10) still decodes to its own real effect, unaffected by "
          "this Release's own new size-01 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, addi_b_opcode(3u));
    am_memory_write16(&memory, 0x000001D2u, 1u);
    cpu.pc = 0x000001D0u;
    cpu.d[3] = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 1u, "ADDI.B (size field 00) still decodes to its own real effect, unaffected by "
          "this Release's own new size-01 row");
}

/* ===================== ADDI.L <ea> memory forms (R0269) ===================== */

static uint16_t addi_l_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ADDI_L_AI_MATCH | reg_an); }
static uint16_t addi_l_pi_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ADDI_L_PI_MATCH | reg_an); }
static uint16_t addi_l_pd_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ADDI_L_PD_MATCH | reg_an); }
static uint16_t addi_l_di_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ADDI_L_DI_MATCH | reg_an); }
static uint16_t addi_l_ix_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ADDI_L_IX_MATCH | reg_an); }
static uint16_t addi_l_aw_opcode(void) { return (uint16_t)AM_CPU_OPCODE_ADDI_L_AW_MATCH; }
static uint16_t addi_l_al_opcode(void) { return (uint16_t)AM_CPU_OPCODE_ADDI_L_AL_MATCH; }

static uint16_t addi_b_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ADDI_B_AI_MATCH | reg_an); }
static uint16_t addi_w_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ADDI_W_AI_MATCH | reg_an); }

static void test_addi_l_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_addi_l_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, addi_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000102u, 0x00000005u); /* immediate, right after the opcode word */
    am_memory_write32(&memory, 0x00000300u, 0x0000000Au);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.L #5,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000106u, "pc advances by exactly 6 - opcode word + two 16-bit immediate words, "
          "no ea extension word for (An)");
    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 0x0000000Fu, "mem(10) + #5 = 15, written back to the SAME address");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_addi_l_ai_v_c_boundary(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_addi_l_ai_v_c_boundary\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, addi_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000112u, 0x00000001u);
    am_memory_write32(&memory, 0x00000300u, 0x7FFFFFFFu); /* largest positive */
    cpu.pc = 0x00000110u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 0x80000000u, "*** 0x7FFFFFFF + 1 wraps into a negative-looking result - the same "
          "boundary handle_add_l_dn_dn's own spec already established, reused verbatim");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: signed overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_addi_l_ai_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_l_ai_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, addi_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000122u, 0x00000001u);
    am_memory_write32(&memory, 0x00000300u, 0xFFFFFFFFu); /* -1 + 1 = 0, unsigned carry out */
    cpu.pc = 0x00000120u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set (unsigned carry)");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "*** X mirrors C, same as the Dn-only forms (R0266)");
}

static void test_addi_l_ai_immediate_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_addi_l_ai_immediate_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, addi_l_ai_opcode(0u)); /* pc+2 = 0x3FE, +4 = 0x402 > range */
    cpu.pc = 0x000003FCu;
    cpu.a[0] = 0x00000300u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the immediate read fails FIRST, before the destination is ever touched");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

static void test_addi_l_ai_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_addi_l_ai_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, addi_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000132u, 0x00000001u); /* immediate read SUCCEEDS */
    cpu.pc = 0x00000130u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the immediate read SUCCEEDS but the subsequent destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the immediate was already "
          "successfully read");
    memfault_reset();
}

static void test_addi_l_ai_targets_correct_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_addi_l_ai_targets_correct_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, addi_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000142u, 0x00000001u);
    am_memory_write32(&memory, 0x00000300u, 0xFFFFFFFFu);
    am_memory_write8(&memory, 0x000002FFu, 0xAAu);
    am_memory_write8(&memory, 0x00000304u, 0xBBu);
    cpu.pc = 0x00000140u;
    poison_registers(&cpu);
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000002FFu, &before_byte);
    am_memory_read8(&memory, 0x00000304u, &after_byte);
    CHECK(before_byte == 0xAAu, "the byte immediately before the target long word is untouched");
    CHECK(after_byte == 0xBBu, "the byte immediately after the target long word is untouched");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0x00000300u && cpu.a[1] == 0xBEEF0001u, "A0 and every other A register are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_addi_l_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_addi_l_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, addi_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000152u, 0x00000001u);
    cpu.pc = 0x00000150u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by ADDI.L (An)");
}

static void test_addi_l_ai_does_not_misdecode_dn_form_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_l_ai_does_not_misdecode_dn_form_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, addi_l_opcode(3)); /* R0266's own real ADDI.L Dn shape */
    am_memory_write32(&memory, 0x00000162u, 0x00000001u);
    cpu.pc = 0x00000160u;
    cpu.d[3] = 0x0000000Au;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0x0000000Bu, "the Dn-shaped opcode still decodes through its OWN handler (register, "
          "not memory), unaffected by this Release's own new mode-010 row");
}

static void test_addi_l_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addi_l_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000170u, addi_l_ai_opcode(0u));
    am_memory_write16(&memory_b, 0x00000170u, addi_l_ai_opcode(0u));
    am_memory_write32(&memory_a, 0x00000172u, 5u);
    am_memory_write32(&memory_b, 0x00000172u, 5u);
    am_memory_write32(&memory_a, 0x00000300u, 10u);
    am_memory_write32(&memory_b, 0x00000300u, 10u);
    cpu_a.pc = 0x00000170u;
    cpu_b.pc = 0x00000170u;
    cpu_a.a[0] = 0x00000300u;
    cpu_b.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed ADDI.L (An) with identical starting state are byte-for-byte "
          "identical");
}

/* ===================== ADDI.L remaining forms - one basic test each ===================== */

static void test_addi_l_pi_writes_back_and_postincrements(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_addi_l_pi_writes_back_and_postincrements\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, addi_l_pi_opcode(0u));
    am_memory_write32(&memory, 0x00000182u, 5u);
    am_memory_write32(&memory, 0x00000300u, 10u);
    cpu.pc = 0x00000180u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.L #5,(A0)+ returns AM_OK");
    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 15u, "mem(10) + #5 = 15");
    CHECK(cpu.a[0] == 0x00000304u, "A0 IS postincremented by 4 (long size)");
}

static void test_addi_l_pd_predecrements_and_writes_back(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_addi_l_pd_predecrements_and_writes_back\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, addi_l_pd_opcode(0u));
    am_memory_write32(&memory, 0x00000192u, 5u);
    am_memory_write32(&memory, 0x000002FCu, 10u);
    cpu.pc = 0x00000190u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.L #5,-(A0) returns AM_OK");
    am_memory_read32(&memory, 0x000002FCu, &after);
    CHECK(after == 15u, "mem(10) + #5 = 15");
    CHECK(cpu.a[0] == 0x000002FCu, "A0 IS predecremented by 4 (long size) BEFORE the read");
}

static void test_addi_l_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_addi_l_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, addi_l_di_opcode(0u));
    am_memory_write32(&memory, 0x000001A2u, 5u); /* immediate: right after the opcode word */
    am_memory_write16(&memory, 0x000001A6u, 0x0010u); /* ea displacement: right after the immediate */
    am_memory_write32(&memory, 0x00000310u, 10u);
    cpu.pc = 0x000001A0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.L #5,(16,A0) returns AM_OK");
    CHECK(cpu.pc == 0x000001A8u, "pc advances by exactly 8 - opcode + 4-byte immediate + 2-byte "
          "displacement");
    am_memory_read32(&memory, 0x00000310u, &after);
    CHECK(after == 15u, "address = A0(0x300) + 16 = 0x310, mem(10) + #5 = 15");
}

static void test_addi_l_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_addi_l_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, addi_l_ix_opcode(0u));
    am_memory_write32(&memory, 0x000001B2u, 5u);
    am_memory_write16(&memory, 0x000001B6u, 0x2004u);
    am_memory_write32(&memory, 0x00000314u, 10u);
    cpu.pc = 0x000001B0u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.L #5,(4,A0,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x000001B8u, "pc advances by exactly 8");
    am_memory_read32(&memory, 0x00000314u, &after);
    CHECK(after == 15u, "address = A0(0x300) + D2(0x10) + disp8(4) = 0x314, mem(10) + #5 = 15");
}

static void test_addi_l_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_addi_l_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, addi_l_aw_opcode());
    am_memory_write32(&memory, 0x000001C2u, 5u);
    am_memory_write16(&memory, 0x000001C6u, 0x0300u);
    am_memory_write32(&memory, 0x00000300u, 10u);
    cpu.pc = 0x000001C0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.L #5,($300).W returns AM_OK");
    CHECK(cpu.pc == 0x000001C8u, "pc advances by exactly 8");
    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 15u, "mem(10) + #5 = 15");
}

static void test_addi_l_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_addi_l_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, addi_l_al_opcode());
    am_memory_write32(&memory, 0x000001D2u, 5u);
    am_memory_write32(&memory, 0x000001D6u, 0x00000300u);
    am_memory_write32(&memory, 0x00000300u, 10u);
    cpu.pc = 0x000001D0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.L #5,($00000300).L returns AM_OK");
    CHECK(cpu.pc == 0x000001DAu, "pc advances by exactly 10 - opcode + 4-byte immediate + 4-byte absolute "
          "address");
    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 15u, "mem(10) + #5 = 15");
}

/* ===================== ADDI.B/.W (An) - compact coverage ===================== */

static void test_addi_b_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_addi_b_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, addi_b_ai_opcode(0u));
    am_memory_write16(&memory, 0x000001E2u, 0x0005u);
    am_memory_write8(&memory, 0x00000300u, 0x0Au);
    cpu.pc = 0x000001E0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.B #5,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x000001E4u, "pc advances by exactly 4");
    am_memory_read8(&memory, 0x00000300u, &after);
    CHECK(after == 0x0Fu, "mem(10) + #5 = 15");
}

static void test_addi_b_ai_does_not_misdecode_w_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after_l;
    uint16_t after_w;

    printf("test_addi_b_ai_does_not_misdecode_w_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, addi_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x000001F2u, 5u);
    am_memory_write32(&memory, 0x00000300u, 10u);
    cpu.pc = 0x000001F0u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read32(&memory, 0x00000300u, &after_l);
    CHECK(after_l == 15u, "ADDI.L (An) (size field 10) still decodes to its own real effect, unaffected "
          "by this Release's own new size-00 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, addi_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000202u, 5u);
    am_memory_write16(&memory, 0x00000300u, 10u);
    cpu.pc = 0x00000200u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read16(&memory, 0x00000300u, &after_w);
    CHECK(after_w == 15u, "ADDI.W (An) (size field 01) still decodes to its own real effect, unaffected "
          "by this Release's own new size-00 row");
}

static void test_addi_w_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_addi_w_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, addi_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000212u, 0x0005u);
    am_memory_write16(&memory, 0x00000300u, 0x000Au);
    cpu.pc = 0x00000210u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.W #5,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000214u, "pc advances by exactly 4");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 0x000Fu, "mem(10) + #5 = 15");
}

static void test_addi_w_ai_does_not_misdecode_b_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after_l;
    uint8_t after_b;

    printf("test_addi_w_ai_does_not_misdecode_b_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, addi_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000222u, 5u);
    am_memory_write32(&memory, 0x00000300u, 10u);
    cpu.pc = 0x00000220u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read32(&memory, 0x00000300u, &after_l);
    CHECK(after_l == 15u, "ADDI.L (An) (size field 10) still decodes to its own real effect, unaffected "
          "by this Release's own new size-01 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, addi_b_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000232u, 5u);
    am_memory_write8(&memory, 0x00000300u, 10u);
    cpu.pc = 0x00000230u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read8(&memory, 0x00000300u, &after_b);
    CHECK(after_b == 15u, "ADDI.B (An) (size field 00) still decodes to its own real effect, unaffected "
          "by this Release's own new size-01 row");
}

int main(void)
{
    printf("=== Aminds CPU Add Immediate verification (R0266: ADDI.B/.W/.L #imm,Dn, R0269: ADDI.B/.W/.L <ea>) ===\n\n");

    test_addi_l_basic();
    test_addi_l_v_c_boundary();
    test_addi_l_x_mirrors_c_when_set();
    test_addi_l_x_mirrors_c_when_clear();
    test_addi_l_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_addi_l_targets_correct_register_only();
    test_addi_l_leaves_system_byte_unaffected();
    test_addi_l_does_not_misdecode_subi_shaped_opcode();
    test_addi_l_is_deterministic_across_instances();

    test_addi_b_basic();
    test_addi_b_does_not_misdecode_w_l_shapes();

    test_addi_w_basic();
    test_addi_w_does_not_misdecode_b_l_shapes();

    test_addi_l_ai_basic();
    test_addi_l_ai_v_c_boundary();
    test_addi_l_ai_x_mirrors_c_when_set();
    test_addi_l_ai_immediate_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_addi_l_ai_destination_read_failure_leaves_cpu_completely_unchanged();
    test_addi_l_ai_targets_correct_memory_only();
    test_addi_l_ai_leaves_system_byte_unaffected();
    test_addi_l_ai_does_not_misdecode_dn_form_shape();
    test_addi_l_ai_is_deterministic_across_instances();
    test_addi_l_pi_writes_back_and_postincrements();
    test_addi_l_pd_predecrements_and_writes_back();
    test_addi_l_di_uses_an_plus_displacement();
    test_addi_l_ix_uses_an_plus_index_plus_disp8();
    test_addi_l_aw_uses_sign_extended_absolute_address();
    test_addi_l_al_uses_full_32_bit_absolute_address();

    test_addi_b_ai_basic();
    test_addi_b_ai_does_not_misdecode_w_l_shapes();

    test_addi_w_ai_basic();
    test_addi_w_ai_does_not_misdecode_b_l_shapes();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
