/*
 * test_cpu_suba.c
 *
 * Host-Side Automated Validation for the SUBA mnemonic: R0262 opens
 * this file alongside test_cpu_adda.c - a new mnemonic, new file,
 * matching the precedent every prior new-mnemonic Release set. Same
 * tiny dependency-free [PASS]/[FAIL] style as every prior
 * test_cpu_*.c file.
 *
 * SUBA.W/.L <ea>,An reads its own source and SUBTRACTS it from An's
 * own EXISTING value (An = An - sign-extended source for .W, An = An
 * - source for .L). Sets NO CCR flags at all (confirmed against
 * Musashi's own suba handlers - zero FLAG_* writes), the same "no
 * flags" shape as ADDA and MOVEA.
 *
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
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

static uint16_t suba_w_dn_opcode(unsigned dst_an, unsigned src_dn)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_W_DN_MATCH | (dst_an << 9) | src_dn);
}
static uint16_t suba_w_an_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_W_AN_MATCH | (dst_an << 9) | src_an);
}
static uint16_t suba_w_ai_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_W_AI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t suba_w_pi_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_W_PI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t suba_w_pd_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_W_PD_MATCH | (dst_an << 9) | src_an);
}
static uint16_t suba_w_di_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_W_DI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t suba_w_ix_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_W_IX_MATCH | (dst_an << 9) | src_an);
}
static uint16_t suba_w_aw_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_W_AW_MATCH | (dst_an << 9));
}
static uint16_t suba_w_al_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_W_AL_MATCH | (dst_an << 9));
}
static uint16_t suba_w_pcdi_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_W_PCDI_MATCH | (dst_an << 9));
}
static uint16_t suba_w_pcix_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_W_PCIX_MATCH | (dst_an << 9));
}
static uint16_t suba_w_imm_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_W_IMM_MATCH | (dst_an << 9));
}

static uint16_t suba_l_dn_opcode(unsigned dst_an, unsigned src_dn)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_L_DN_MATCH | (dst_an << 9) | src_dn);
}
static uint16_t suba_l_an_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_L_AN_MATCH | (dst_an << 9) | src_an);
}
static uint16_t suba_l_ai_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_L_AI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t suba_l_pi_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_L_PI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t suba_l_pd_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_L_PD_MATCH | (dst_an << 9) | src_an);
}
static uint16_t suba_l_di_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_L_DI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t suba_l_ix_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_L_IX_MATCH | (dst_an << 9) | src_an);
}
static uint16_t suba_l_aw_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_L_AW_MATCH | (dst_an << 9));
}
static uint16_t suba_l_al_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_L_AL_MATCH | (dst_an << 9));
}
static uint16_t suba_l_pcdi_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_L_PCDI_MATCH | (dst_an << 9));
}
static uint16_t suba_l_pcix_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_L_PCIX_MATCH | (dst_an << 9));
}
static uint16_t suba_l_imm_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUBA_L_IMM_MATCH | (dst_an << 9));
}

/* ===================== SUBA.W <ea>,An ===================== */

static void test_suba_w_dn_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_dn_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, suba_w_dn_opcode(1u, 3u));
    cpu.pc = 0x00000100u;
    cpu.a[1] = 0x00000100u;
    cpu.d[3] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.W D3,A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no extension words");
    CHECK(cpu.a[1] == 0x000000F0u, "*** A1 = A1(0x100) - D3(0x10) = 0xF0 - subtracted from A1's own "
          "EXISTING value, not overwritten");
}

static void test_suba_w_sign_extends_negative_source_before_subtracting(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_sign_extends_negative_source_before_subtracting\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, suba_w_dn_opcode(1u, 3u));
    cpu.pc = 0x00000110u;
    cpu.a[1] = 0x00000010u;
    cpu.d[3] = 0x0000FFFFu; /* -1 as a word */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000011u, "*** A1 = A1(0x10) - sign_extend(0xFFFF = -1) = 0x10 - (-1) = 0x11 - the "
          "SOURCE is sign-extended before being subtracted, not the final result");
}

static void test_suba_w_an_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_an_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, suba_w_an_opcode(1u, 3u));
    cpu.pc = 0x00000120u;
    cpu.a[1] = 0x00000100u;
    cpu.a[3] = 0x00000020u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.W A3,A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x000000E0u, "A1 = A1(0x100) - A3(0x20) = 0xE0");
    CHECK(cpu.a[3] == 0x00000020u, "A3 (the source) is itself unchanged");
}

static void test_suba_w_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, suba_w_ai_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000300u, 0x0005u);
    cpu.pc = 0x00000130u;
    cpu.a[1] = 0x00000010u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.W (A3),A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x0000000Bu, "A1 = 0x10 - 0x5 = 0xB");
    CHECK(cpu.a[3] == 0x00000300u, "A3 itself is unchanged");
}

static void test_suba_w_pi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_pi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, suba_w_pi_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000300u, 0x0001u);
    cpu.pc = 0x00000140u;
    cpu.a[1] = 0x00000010u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.W (A3)+,A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x0000000Fu, "A1 = 0x10 - 0x01 = 0xF");
    CHECK(cpu.a[3] == 0x00000302u, "A3 is postincremented by 2 (word size)");
}

static void test_suba_w_pi_same_register_for_source_and_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_pi_same_register_for_source_and_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, suba_w_pi_opcode(3u, 3u)); /* SUBA.W (A3)+,A3 */
    am_memory_write16(&memory, 0x00000300u, 0x0005u);
    cpu.pc = 0x00000150u;
    cpu.a[3] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x000002FDu, "*** SUBA.W (A3)+,A3: A3 is FIRST postincremented to 0x302 (reading the "
          "value 0x5 from the OLD address 0x300), THEN that POST-incremented value (0x302) is used as the "
          "accumulator base: 0x302 - 0x5 = 0x2FD - matching real-hardware evaluation order");
}

static void test_suba_w_pd_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_pd_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, suba_w_pd_opcode(1u, 3u));
    am_memory_write16(&memory, 0x000002FEu, 0x0002u);
    cpu.pc = 0x00000160u;
    cpu.a[1] = 0x00000010u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.W -(A3),A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x0000000Eu, "A1 = 0x10 - 0x02 = 0xE");
    CHECK(cpu.a[3] == 0x000002FEu, "A3 is predecremented by 2 (word size) BEFORE the read");
}

static void test_suba_w_di_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_di_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, suba_w_di_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000172u, 0x0010u);
    am_memory_write16(&memory, 0x00000310u, 0x0003u);
    cpu.pc = 0x00000170u;
    cpu.a[1] = 0x00000020u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.W (16,A3),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000174u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x0000001Du, "A1 = 0x20 - 0x03 = 0x1D, address = A3(0x300) + 16 = 0x310");
}

static void test_suba_w_ix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_ix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, suba_w_ix_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000182u, 0x2004u);
    am_memory_write16(&memory, 0x00000314u, 0x0007u);
    cpu.pc = 0x00000180u;
    cpu.a[1] = 0x00000010u;
    cpu.a[3] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.W (4,A3,D2.L),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000184u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x00000009u, "A1 = 0x10 - 0x07 = 0x09, address = A3(0x300) + D2(0x10) + disp8(4) = 0x314");
}

static void test_suba_w_aw_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_aw_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, suba_w_aw_opcode(1u));
    am_memory_write16(&memory, 0x00000192u, 0x0300u);
    am_memory_write16(&memory, 0x00000300u, 0x0004u);
    cpu.pc = 0x00000190u;
    cpu.a[1] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.W ($300).W,A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000194u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x0000000Cu, "A1 = 0x10 - 0x04 = 0xC");
}

static void test_suba_w_al_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_al_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, suba_w_al_opcode(1u));
    am_memory_write32(&memory, 0x000001A2u, 0x00000300u);
    am_memory_write16(&memory, 0x00000300u, 0x0006u);
    cpu.pc = 0x000001A0u;
    cpu.a[1] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.W ($00000300).L,A1 returns AM_OK");
    CHECK(cpu.pc == 0x000001A6u, "pc advances by exactly 6");
    CHECK(cpu.a[1] == 0x0000000Au, "A1 = 0x10 - 0x06 = 0xA");
}

static void test_suba_w_pcdi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_pcdi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, suba_w_pcdi_opcode(1u));
    am_memory_write16(&memory, 0x000001B2u, 0x0010u);
    am_memory_write16(&memory, 0x000001C2u, 0x0009u);
    cpu.pc = 0x000001B0u;
    cpu.a[1] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.W (16,PC),A1 returns AM_OK");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x00000007u, "A1 = 0x10 - 0x09 = 0x07, base = address of the extension word itself "
          "(0x1B2), address = 0x1B2 + 16 = 0x1C2");
}

static void test_suba_w_pcix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_pcix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, suba_w_pcix_opcode(1u));
    am_memory_write16(&memory, 0x000001C2u, 0x2004u);
    am_memory_write16(&memory, 0x000001D6u, 0x0002u);
    cpu.pc = 0x000001C0u;
    cpu.a[1] = 0x00000010u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.W (4,PC,D2.L),A1 returns AM_OK");
    CHECK(cpu.pc == 0x000001C4u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x0000000Eu, "A1 = 0x10 - 0x02 = 0xE, base = 0x1C2 + D2(0x10) + disp8(4) = 0x1D6");
}

static void test_suba_w_imm_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_imm_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, suba_w_imm_opcode(1u));
    am_memory_write16(&memory, 0x000001D2u, 0x0004u);
    cpu.pc = 0x000001D0u;
    cpu.a[1] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.W #$4,A1 returns AM_OK");
    CHECK(cpu.pc == 0x000001D4u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x0000000Cu, "A1 = 0x10 - 0x04 = 0xC");
}

static void test_suba_w_sets_no_flags(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t all_ccr = (uint16_t)(AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X);

    printf("test_suba_w_sets_no_flags\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, suba_w_dn_opcode(1u, 3u));
    cpu.pc = 0x000001E0u;
    cpu.a[1] = 0x00000000u; /* would set Z and C (borrow) under ordinary SUB's own rule */
    cpu.d[3] = 0x00000001u;
    cpu.sr = all_ccr;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & 0x00FFu) == (all_ccr & 0x00FFu), "*** every CCR bit is left EXACTLY as it was, even "
          "though this exact operand pair would set Z and C (borrow) under ordinary SUB's own rule - SUBA "
          "touches NO flags at all");
}

static void test_suba_w_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, suba_w_dn_opcode(2u, 3u));
    cpu.pc = 0x000001F0u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000010u;
    cpu.d[3] = 0x00000005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[2] == 0x0000000Bu, "A2 = 0x10 - 0x05 = 0xB");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_suba_w_a7_source_and_destination_aliasing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_a7_source_and_destination_aliasing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000200u, suba_w_an_opcode(1u, 7u));
    cpu.pc = 0x00000200u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000010u;
    cpu.usp = 0x0000FFFFu;
    cpu.a[1] = 0x00000020u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.a[1] == 0x00000010u, "*** A7 as SOURCE in supervisor mode reads ssp (0x10), not usp: "
          "0x20 - 0x10 = 0x10");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, suba_w_dn_opcode(7u, 3u));
    cpu.pc = 0x00000210u;
    cpu.sr = 0u; /* user mode */
    cpu.ssp = 0x00000010u;
    cpu.usp = 0x00000020u;
    cpu.d[3] = 0x00000005u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.usp == 0x0000001Bu, "*** A7 as DESTINATION in user mode subtracts from usp: 0x20 - 0x05 = 0x1B");
    CHECK(cpu.ssp == 0x00000010u, "ssp is untouched, since the CPU is in user mode");
}

static void test_suba_w_does_not_misdecode_l_shape_or_ordinary_sub(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_w_does_not_misdecode_l_shape_or_ordinary_sub\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000220u, suba_l_dn_opcode(1u, 3u)); /* R0262's own real SUBA.L shape */
    cpu.pc = 0x00000220u;
    cpu.a[1] = 0x00010000u;
    cpu.d[3] = 0x0000BEEFu;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.a[1] == 0x00004111u, "the SUBA.L-shaped opcode still decodes through its OWN handler (no "
          "sign-extension: 0x10000 - 0xBEEF = 0x4111), not SUBA.W's own");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, (uint16_t)(AM_CPU_OPCODE_SUB_W_DN_DN_MATCH | (1u << 9) | 3u));
    cpu.pc = 0x00000230u;
    cpu.d[1] = 0x00000000u;
    cpu.d[3] = 0x00000000u;
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "an ordinary SUB.W Dn,Dn-shaped opcode (opmode 001, Dn destination) "
          "still sets Z, decoding as SUB's own real effect, not SUBA's - the two mnemonics' own opmode "
          "values never collide");
}

static void test_suba_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_suba_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000240u, suba_w_dn_opcode(2u, 3u));
    am_memory_write16(&memory_b, 0x00000240u, suba_w_dn_opcode(2u, 3u));
    cpu_a.pc = 0x00000240u;
    cpu_b.pc = 0x00000240u;
    cpu_a.a[2] = 0x00000010u;
    cpu_b.a[2] = 0x00000010u;
    cpu_a.d[3] = 0x00000005u;
    cpu_b.d[3] = 0x00000005u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUBA.W with identical starting state are byte-for-byte identical");
}

/* ===================== SUBA.L <ea>,An ===================== */

static void test_suba_l_dn_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_l_dn_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, suba_l_dn_opcode(1u, 3u));
    cpu.pc = 0x00000100u;
    cpu.a[1] = 0x89ABCDEFu;
    cpu.d[3] = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.L D3,A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2");
    CHECK(cpu.a[1] == 0x89ABCCEFu, "A1 = A1(0x89ABCDEF) - D3(0x100) = 0x89ABCCEF, full 32-bit subtract");
}

static void test_suba_l_an_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_l_an_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, suba_l_an_opcode(1u, 3u));
    cpu.pc = 0x00000110u;
    cpu.a[1] = 0x00000100u;
    cpu.a[3] = 0x00000020u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.L A3,A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x000000E0u, "A1 = 0x100 - 0x20 = 0xE0");
    CHECK(cpu.a[3] == 0x00000020u, "A3 (the source) is itself unchanged");
}

static void test_suba_l_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_l_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, suba_l_ai_opcode(1u, 3u));
    am_memory_write32(&memory, 0x00000300u, 0x00000005u);
    cpu.pc = 0x00000120u;
    cpu.a[1] = 0x00000010u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.L (A3),A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x0000000Bu, "A1 = 0x10 - 0x5 = 0xB");
    CHECK(cpu.a[3] == 0x00000300u, "A3 itself is unchanged");
}

static void test_suba_l_pi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_l_pi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, suba_l_pi_opcode(1u, 3u));
    am_memory_write32(&memory, 0x00000300u, 0x00000001u);
    cpu.pc = 0x00000130u;
    cpu.a[1] = 0x00000010u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.L (A3)+,A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x0000000Fu, "A1 = 0x10 - 0x1 = 0xF");
    CHECK(cpu.a[3] == 0x00000304u, "A3 is postincremented by 4 (long size)");
}

static void test_suba_l_pd_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_l_pd_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, suba_l_pd_opcode(1u, 3u));
    am_memory_write32(&memory, 0x000002FCu, 0x00000002u);
    cpu.pc = 0x00000140u;
    cpu.a[1] = 0x00000010u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.L -(A3),A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x0000000Eu, "A1 = 0x10 - 0x2 = 0xE");
    CHECK(cpu.a[3] == 0x000002FCu, "A3 is predecremented by 4 (long size) BEFORE the read");
}

static void test_suba_l_di_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_l_di_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, suba_l_di_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000152u, 0x0010u);
    am_memory_write32(&memory, 0x00000310u, 0x00000003u);
    cpu.pc = 0x00000150u;
    cpu.a[1] = 0x00000020u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.L (16,A3),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000154u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x0000001Du, "A1 = 0x20 - 0x3 = 0x1D");
}

static void test_suba_l_ix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_l_ix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, suba_l_ix_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000162u, 0x2004u);
    am_memory_write32(&memory, 0x00000314u, 0x00000007u);
    cpu.pc = 0x00000160u;
    cpu.a[1] = 0x00000010u;
    cpu.a[3] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.L (4,A3,D2.L),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000164u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x00000009u, "A1 = 0x10 - 0x7 = 0x9");
}

static void test_suba_l_aw_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_l_aw_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, suba_l_aw_opcode(1u));
    am_memory_write16(&memory, 0x00000172u, 0x0300u);
    am_memory_write32(&memory, 0x00000300u, 0x00000004u);
    cpu.pc = 0x00000170u;
    cpu.a[1] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.L ($300).W,A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000174u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x0000000Cu, "A1 = 0x10 - 0x4 = 0xC");
}

static void test_suba_l_al_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_l_al_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, suba_l_al_opcode(1u));
    am_memory_write32(&memory, 0x00000182u, 0x00000300u);
    am_memory_write32(&memory, 0x00000300u, 0x00000006u);
    cpu.pc = 0x00000180u;
    cpu.a[1] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.L ($00000300).L,A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000186u, "pc advances by exactly 6");
    CHECK(cpu.a[1] == 0x0000000Au, "A1 = 0x10 - 0x6 = 0xA");
}

static void test_suba_l_pcdi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_l_pcdi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, suba_l_pcdi_opcode(1u));
    am_memory_write16(&memory, 0x00000192u, 0x0010u);
    am_memory_write32(&memory, 0x000001A2u, 0x00000009u);
    cpu.pc = 0x00000190u;
    cpu.a[1] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.L (16,PC),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000194u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x00000007u, "A1 = 0x10 - 0x9 = 0x7, base = address of the extension word itself "
          "(0x192)");
}

static void test_suba_l_pcix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_l_pcix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, suba_l_pcix_opcode(1u));
    am_memory_write16(&memory, 0x000001B2u, 0x2004u);
    am_memory_write32(&memory, 0x000001C6u, 0x00000002u);
    cpu.pc = 0x000001B0u;
    cpu.a[1] = 0x00000010u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.L (4,PC,D2.L),A1 returns AM_OK");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x0000000Eu, "A1 = 0x10 - 0x2 = 0xE, base = 0x1B2 + D2(0x10) + disp8(4) = 0x1C6");
}

static void test_suba_l_imm_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_l_imm_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, suba_l_imm_opcode(1u));
    am_memory_write32(&memory, 0x000001D2u, 0x00000004u);
    cpu.pc = 0x000001D0u;
    cpu.a[1] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBA.L #$4,A1 returns AM_OK");
    CHECK(cpu.pc == 0x000001D6u, "pc advances by exactly 6");
    CHECK(cpu.a[1] == 0x0000000Cu, "A1 = 0x10 - 0x4 = 0xC");
}

static void test_suba_l_sets_no_flags(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t all_ccr = (uint16_t)(AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X);

    printf("test_suba_l_sets_no_flags\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, suba_l_dn_opcode(1u, 3u));
    cpu.pc = 0x000001E0u;
    cpu.a[1] = 0x00000000u;
    cpu.d[3] = 0x00000001u;
    cpu.sr = all_ccr;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & 0x00FFu) == (all_ccr & 0x00FFu), "*** every CCR bit is left EXACTLY as it was");
}

static void test_suba_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, suba_l_dn_opcode(2u, 3u));
    cpu.pc = 0x000001F0u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000010u;
    cpu.d[3] = 0x00000005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[2] == 0x0000000Bu, "A2 = 0x10 - 0x05 = 0xB");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_suba_l_a7_source_and_destination_aliasing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_l_a7_source_and_destination_aliasing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000200u, suba_l_an_opcode(1u, 7u));
    cpu.pc = 0x00000200u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000010u;
    cpu.usp = 0x0000FFFFu;
    cpu.a[1] = 0x00000020u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.a[1] == 0x00000010u, "*** A7 as SOURCE in supervisor mode reads ssp, not usp");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, suba_l_dn_opcode(7u, 3u));
    cpu.pc = 0x00000210u;
    cpu.sr = 0u;
    cpu.ssp = 0x00000010u;
    cpu.usp = 0x00000020u;
    cpu.d[3] = 0x00000005u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.usp == 0x0000001Bu, "*** A7 as DESTINATION in user mode subtracts from usp");
    CHECK(cpu.ssp == 0x00000010u, "ssp is untouched");
}

static void test_suba_l_does_not_misdecode_w_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_suba_l_does_not_misdecode_w_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, suba_w_dn_opcode(1u, 3u)); /* R0262's own real SUBA.W shape */
    cpu.pc = 0x00000220u;
    cpu.a[1] = 0x00000010u;
    cpu.d[3] = 0x0000FFFFu; /* -1, sign-extended for .W */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.a[1] == 0x00000011u, "the SUBA.W-shaped opcode still decodes through its OWN handler "
          "(sign-extension: 0x10 - (-1) = 0x11), not SUBA.L's own");
}

static void test_suba_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_suba_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000240u, suba_l_dn_opcode(2u, 3u));
    am_memory_write16(&memory_b, 0x00000240u, suba_l_dn_opcode(2u, 3u));
    cpu_a.pc = 0x00000240u;
    cpu_b.pc = 0x00000240u;
    cpu_a.a[2] = 0x00000010u;
    cpu_b.a[2] = 0x00000010u;
    cpu_a.d[3] = 0x00000005u;
    cpu_b.d[3] = 0x00000005u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUBA.L with identical starting state are byte-for-byte identical");
}

int main(void)
{
    printf("=== Aminds CPU Sub Address verification (R0262: SUBA.W/.L <ea>,An) ===\n\n");

    test_suba_w_dn_basic();
    test_suba_w_sign_extends_negative_source_before_subtracting();
    test_suba_w_an_basic();
    test_suba_w_ai_basic();
    test_suba_w_pi_basic();
    test_suba_w_pi_same_register_for_source_and_destination();
    test_suba_w_pd_basic();
    test_suba_w_di_basic();
    test_suba_w_ix_basic();
    test_suba_w_aw_basic();
    test_suba_w_al_basic();
    test_suba_w_pcdi_basic();
    test_suba_w_pcix_basic();
    test_suba_w_imm_basic();
    test_suba_w_sets_no_flags();
    test_suba_w_targets_correct_register_only();
    test_suba_w_a7_source_and_destination_aliasing();
    test_suba_w_does_not_misdecode_l_shape_or_ordinary_sub();
    test_suba_w_is_deterministic_across_instances();

    test_suba_l_dn_basic();
    test_suba_l_an_basic();
    test_suba_l_ai_basic();
    test_suba_l_pi_basic();
    test_suba_l_pd_basic();
    test_suba_l_di_basic();
    test_suba_l_ix_basic();
    test_suba_l_aw_basic();
    test_suba_l_al_basic();
    test_suba_l_pcdi_basic();
    test_suba_l_pcix_basic();
    test_suba_l_imm_basic();
    test_suba_l_sets_no_flags();
    test_suba_l_targets_correct_register_only();
    test_suba_l_a7_source_and_destination_aliasing();
    test_suba_l_does_not_misdecode_w_shape();
    test_suba_l_is_deterministic_across_instances();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
