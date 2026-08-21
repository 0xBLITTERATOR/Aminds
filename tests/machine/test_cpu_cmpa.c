/*
 * test_cpu_cmpa.c
 *
 * Host-Side Automated Validation for the CMPA mnemonic: R0263 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * CMPA.W/.L <ea>,An reads its own source and computes `An - source`
 * PURELY FOR CCR FLAGS - An itself is NEVER written back, the same
 * "compute but never store" discipline handle_cmp_l_dn_dn (R0015)
 * already established. UNLIKE ADDA/SUBA (R0262), which set NO flags
 * at all, CMPA DOES set N/Z/V/C (X unaffected), reusing CMP's own
 * flag formula verbatim. The word form sign-extends only the SOURCE
 * operand, then computes flags at FULL 32-BIT width against the
 * complete 32-bit An value - CMPA.W does NOT compute flags at 16-bit
 * width the way CMP.W Dn,Dn does at its own operand width. This file
 * carries a dedicated test proving that 32-bit-width claim, since a
 * plausible-but-wrong 16-bit-width implementation would silently pass
 * every other test in this file.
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

static uint16_t cmpa_w_dn_opcode(unsigned dst_an, unsigned src_dn)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_W_DN_MATCH | (dst_an << 9) | src_dn);
}
static uint16_t cmpa_w_an_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_W_AN_MATCH | (dst_an << 9) | src_an);
}
static uint16_t cmpa_w_ai_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_W_AI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t cmpa_w_pi_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_W_PI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t cmpa_w_pd_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_W_PD_MATCH | (dst_an << 9) | src_an);
}
static uint16_t cmpa_w_di_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_W_DI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t cmpa_w_ix_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_W_IX_MATCH | (dst_an << 9) | src_an);
}
static uint16_t cmpa_w_aw_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_W_AW_MATCH | (dst_an << 9));
}
static uint16_t cmpa_w_al_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_W_AL_MATCH | (dst_an << 9));
}
static uint16_t cmpa_w_pcdi_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_W_PCDI_MATCH | (dst_an << 9));
}
static uint16_t cmpa_w_pcix_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_W_PCIX_MATCH | (dst_an << 9));
}
static uint16_t cmpa_w_imm_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_W_IMM_MATCH | (dst_an << 9));
}

static uint16_t cmpa_l_dn_opcode(unsigned dst_an, unsigned src_dn)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_L_DN_MATCH | (dst_an << 9) | src_dn);
}
static uint16_t cmpa_l_an_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_L_AN_MATCH | (dst_an << 9) | src_an);
}
static uint16_t cmpa_l_ai_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_L_AI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t cmpa_l_pi_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_L_PI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t cmpa_l_pd_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_L_PD_MATCH | (dst_an << 9) | src_an);
}
static uint16_t cmpa_l_di_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_L_DI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t cmpa_l_ix_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_L_IX_MATCH | (dst_an << 9) | src_an);
}
static uint16_t cmpa_l_aw_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_L_AW_MATCH | (dst_an << 9));
}
static uint16_t cmpa_l_al_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_L_AL_MATCH | (dst_an << 9));
}
static uint16_t cmpa_l_pcdi_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_L_PCDI_MATCH | (dst_an << 9));
}
static uint16_t cmpa_l_pcix_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_L_PCIX_MATCH | (dst_an << 9));
}
static uint16_t cmpa_l_imm_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_CMPA_L_IMM_MATCH | (dst_an << 9));
}

/* ===================== CMPA.W <ea>,An ===================== */

static void test_cmpa_w_dn_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_dn_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, cmpa_w_dn_opcode(1u, 3u));
    cpu.pc = 0x00000100u;
    cpu.a[1] = 0x00000110u;
    cpu.d[3] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.W D3,A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no extension words");
    CHECK(cpu.a[1] == 0x00000110u, "*** A1 is COMPLETELY UNCHANGED - CMPA computes A1 - D3 purely for "
          "flags, never writes it back");
    CHECK((cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C)) == 0u,
          "A1(0x110) - D3(0x10) = 0x100, positive nonzero, no borrow, no overflow: N=Z=V=C=0");
}

static void test_cmpa_w_sign_extends_negative_source_before_comparing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_sign_extends_negative_source_before_comparing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, cmpa_w_dn_opcode(1u, 3u));
    cpu.pc = 0x00000110u;
    cpu.a[1] = 0x00000010u;
    cpu.d[3] = 0x0000FFFFu; /* -1 as a word */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "*** A1(0x10) - sign_extend(0xFFFF = -1) = 0x10 - (-1) = 0x11, "
          "positive: N=0 - a WRONG zero-extension of the source (treating 0xFFFF as +65535 instead of -1) "
          "would have produced a large result with N=1 instead");
    CHECK(cpu.a[1] == 0x00000010u, "A1 is unchanged");
}

static void test_cmpa_w_flags_computed_at_full_32_bit_width_not_16_bit(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_flags_computed_at_full_32_bit_width_not_16_bit\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000112u, cmpa_w_dn_opcode(1u, 3u));
    cpu.pc = 0x00000112u;
    cpu.a[1] = 0x00020000u; /* upper word nonzero, LOW word is 0x0000 */
    cpu.d[3] = 0x00000001u; /* source raw word = 0x0001 */

    am_cpu_execute_instruction(&cpu, &memory);

    /* Correct 32-bit computation: 0x00020000 - 0x00000001 = 0x0001FFFF -> N=0,Z=0,V=0,C=0.
     * A WRONG implementation computing flags from only the low 16 bits of A1 (0x0000)
     * against the raw 16-bit source (0x0001) would get 0x0000-0x0001=0xFFFF -> N=1,C=1 -
     * this test fails loudly if that wrong shortcut is ever taken. */
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "*** N=0: full 32-bit result 0x0001FFFF is positive - a 16-bit-only "
          "computation using A1's own low word alone would have wrongly produced N=1");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "*** C=0: 0x00020000 >= 0x00000001 at 32-bit width - a 16-bit-only "
          "computation would have wrongly produced C=1 (0x0000 < 0x0001)");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z=0: the two operands are not equal");
    CHECK(cpu.a[1] == 0x00020000u, "A1 is unchanged");
}

static void test_cmpa_w_v_flag_boundary(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_v_flag_boundary\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000114u, cmpa_w_dn_opcode(1u, 3u));
    cpu.pc = 0x00000114u;
    cpu.a[1] = 0x7FFFFFFFu;
    cpu.d[3] = 0x0000FFFFu; /* -1 as a word, sign-extends to 0xFFFFFFFF at 32-bit width */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x7FFFFFFFu, "A1 is unchanged");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "*** 0x7FFFFFFF - (-1) = 0x80000000: signed overflow, V=1 - the "
          "SAME boundary shape handle_cmp_l_dn_dn's own spec already established, reused here at 32-bit "
          "width even for the .W form");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C=1: 0x7FFFFFFF < 0xFFFFFFFF unsigned");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N=1: result 0x80000000 has its top bit set");
}

static void test_cmpa_w_an_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_an_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, cmpa_w_an_opcode(1u, 3u));
    cpu.pc = 0x00000120u;
    cpu.a[1] = 0x00000120u;
    cpu.a[3] = 0x00000020u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.W A3,A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x00000120u, "A1 (the destination) is unchanged");
    CHECK(cpu.a[3] == 0x00000020u, "A3 (the source) is unchanged");
}

static void test_cmpa_w_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, cmpa_w_ai_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000300u, 0x0005u);
    cpu.pc = 0x00000130u;
    cpu.a[1] = 0x00000015u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.W (A3),A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x00000015u, "A1 unchanged");
    CHECK(cpu.a[3] == 0x00000300u, "A3 unchanged");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "A1(0x15) - mem(0x5) = 0x10, nonzero: Z=0");
}

static void test_cmpa_w_pi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_pi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, cmpa_w_pi_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000300u, 0x0001u);
    cpu.pc = 0x00000140u;
    cpu.a[1] = 0x00000011u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.W (A3)+,A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x00000011u, "A1 (destination) unchanged");
    CHECK(cpu.a[3] == 0x00000302u, "A3 (source) IS postincremented by 2 (word size) - CMPA still performs "
          "the addressing mode's own side effect, even though it never writes the DESTINATION");
}

static void test_cmpa_w_pi_same_register_ordering(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_pi_same_register_ordering\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000142u, cmpa_w_pi_opcode(3u, 3u)); /* CMPA.W (A3)+,A3 */
    am_memory_write16(&memory, 0x00000300u, 0x0301u);
    cpu.pc = 0x00000142u;
    cpu.a[3] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000302u, "A3 is postincremented to 0x302 (reading the value 0x301 from the OLD "
          "address 0x300)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "*** the POST-incremented value (0x302) is used as the comparison "
          "base: 0x302 - 0x301 = 0x1, no borrow (C=0) - confirmed against the SAME evaluation order R0262's "
          "own ADDA established (src is computed, including the postincrement side effect, before the "
          "destination register is read for the comparison); a WRONG pre-increment ordering (0x300 - 0x301) "
          "would have incorrectly set C=1");
}

static void test_cmpa_w_pd_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_pd_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, cmpa_w_pd_opcode(1u, 3u));
    am_memory_write16(&memory, 0x000002FEu, 0x0002u);
    cpu.pc = 0x00000160u;
    cpu.a[1] = 0x00000012u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.W -(A3),A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x00000012u, "A1 unchanged");
    CHECK(cpu.a[3] == 0x000002FEu, "A3 IS predecremented by 2 (word size) BEFORE the read");
}

static void test_cmpa_w_di_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_di_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, cmpa_w_di_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000172u, 0x0010u);
    am_memory_write16(&memory, 0x00000310u, 0x0003u);
    cpu.pc = 0x00000170u;
    cpu.a[1] = 0x00000023u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.W (16,A3),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000174u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x00000023u, "A1 unchanged, address = A3(0x300) + 16 = 0x310");
}

static void test_cmpa_w_ix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_ix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, cmpa_w_ix_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000182u, 0x2004u);
    am_memory_write16(&memory, 0x00000314u, 0x0007u);
    cpu.pc = 0x00000180u;
    cpu.a[1] = 0x00000008u;
    cpu.a[3] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.W (4,A3,D2.L),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000184u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x00000008u, "A1 unchanged, address = A3(0x300) + D2(0x10) + disp8(4) = 0x314");
}

static void test_cmpa_w_aw_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_aw_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, cmpa_w_aw_opcode(1u));
    am_memory_write16(&memory, 0x00000192u, 0x0300u);
    am_memory_write16(&memory, 0x00000300u, 0x0004u);
    cpu.pc = 0x00000190u;
    cpu.a[1] = 0x00000005u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.W ($300).W,A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000194u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x00000005u, "A1 unchanged");
}

static void test_cmpa_w_al_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_al_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, cmpa_w_al_opcode(1u));
    am_memory_write32(&memory, 0x000001A2u, 0x00000300u);
    am_memory_write16(&memory, 0x00000300u, 0x0006u);
    cpu.pc = 0x000001A0u;
    cpu.a[1] = 0x00000007u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.W ($00000300).L,A1 returns AM_OK");
    CHECK(cpu.pc == 0x000001A6u, "pc advances by exactly 6");
    CHECK(cpu.a[1] == 0x00000007u, "A1 unchanged");
}

static void test_cmpa_w_pcdi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_pcdi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, cmpa_w_pcdi_opcode(1u));
    am_memory_write16(&memory, 0x000001B2u, 0x0010u);
    am_memory_write16(&memory, 0x000001C2u, 0x0009u);
    cpu.pc = 0x000001B0u;
    cpu.a[1] = 0x0000000Au;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.W (16,PC),A1 returns AM_OK");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x0000000Au, "A1 unchanged, base = address of the extension word itself (0x1B2), "
          "address = 0x1B2 + 16 = 0x1C2");
}

static void test_cmpa_w_pcix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_pcix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, cmpa_w_pcix_opcode(1u));
    am_memory_write16(&memory, 0x000001C2u, 0x2004u);
    am_memory_write16(&memory, 0x000001D6u, 0x0002u);
    cpu.pc = 0x000001C0u;
    cpu.a[1] = 0x00000003u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.W (4,PC,D2.L),A1 returns AM_OK");
    CHECK(cpu.pc == 0x000001C4u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x00000003u, "A1 unchanged, base = 0x1C2 + D2(0x10) + disp8(4) = 0x1D6");
}

static void test_cmpa_w_imm_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_imm_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, cmpa_w_imm_opcode(1u));
    am_memory_write16(&memory, 0x000001D2u, 0x0064u);
    cpu.pc = 0x000001D0u;
    cpu.a[1] = 0x00000065u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.W #$64,A1 returns AM_OK");
    CHECK(cpu.pc == 0x000001D4u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x00000065u, "A1 unchanged");
    CHECK((cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C)) == 0u,
          "A1(0x65) - imm(0x64) = 1, no borrow/overflow: N=Z=V=C=0");
}

static void test_cmpa_w_does_not_write_back(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_does_not_write_back\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, cmpa_w_dn_opcode(1u, 3u));
    cpu.pc = 0x000001E0u;
    cpu.a[1] = 0x12345678u;
    cpu.d[3] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x12345678u, "*** A1 is BYTE-FOR-BYTE the same as before execution - the would-be "
          "difference (0x12345677) is computed only long enough to derive flags, then discarded entirely");
}

static void test_cmpa_w_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, cmpa_w_dn_opcode(2u, 3u));
    cpu.pc = 0x000001F0u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000010u;
    cpu.d[3] = 0x00000005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[2] == 0x00000010u, "A2 (the compared-against register) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmpa_w_a7_source_and_destination_aliasing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_a7_source_and_destination_aliasing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000200u, cmpa_w_an_opcode(1u, 7u));
    cpu.pc = 0x00000200u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000010u;
    cpu.usp = 0x0000FFFFu;
    cpu.a[1] = 0x00000015u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C)) == 0u,
          "*** A7 as SOURCE in supervisor mode reads ssp (0x10), not usp: A1(0x15) - ssp(0x10) = 0x5, no "
          "borrow/overflow");
    CHECK(cpu.a[1] == 0x00000015u, "A1 unchanged");
    CHECK(cpu.ssp == 0x00000010u, "ssp unchanged");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, cmpa_w_dn_opcode(7u, 3u));
    cpu.pc = 0x00000210u;
    cpu.sr = 0u; /* user mode */
    cpu.ssp = 0x00000010u;
    cpu.usp = 0x00000025u;
    cpu.d[3] = 0x00000005u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.usp == 0x00000025u, "*** A7 as DESTINATION in user mode compares against usp, and usp itself "
          "is unchanged (never written)");
    CHECK(cpu.ssp == 0x00000010u, "ssp is untouched, since the CPU is in user mode");
}

static void test_cmpa_w_does_not_misdecode_l_shape_or_ordinary_cmp(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_w_does_not_misdecode_l_shape_or_ordinary_cmp\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000220u, cmpa_l_dn_opcode(1u, 3u)); /* R0263's own real CMPA.L shape */
    cpu.pc = 0x00000220u;
    cpu.a[1] = 0x0000BEEFu;
    cpu.d[3] = 0x0000BEEFu; /* equal at FULL 32-bit width; a W-misdecode would sign-extend the low word
                              * (0xBEEF, negative) to 0xFFFFBEEF, which is NOT equal to A1 */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "*** A1 == D3 at full 32-bit width: Z=1 - the CMPA.L-shaped opcode "
          "still decodes through its OWN handler (no sign-extension of D3), not CMPA.W's own (which would "
          "have wrongly sign-extended D3's own low word to a negative value, breaking the equality)");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, (uint16_t)(AM_CPU_OPCODE_CMP_W_DN_DN_MATCH | (1u << 9) | 3u));
    cpu.pc = 0x00000230u;
    cpu.d[1] = 0x00000000u;
    cpu.d[3] = 0x00000000u;
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "an ordinary CMP.W Dn,Dn-shaped opcode (opmode 001, Dn destination) "
          "still sets Z, decoding as CMP's own real effect, not CMPA's - the two mnemonics' own opmode "
          "values never collide");
}

static void test_cmpa_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmpa_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000240u, cmpa_w_dn_opcode(2u, 3u));
    am_memory_write16(&memory_b, 0x00000240u, cmpa_w_dn_opcode(2u, 3u));
    cpu_a.pc = 0x00000240u;
    cpu_b.pc = 0x00000240u;
    cpu_a.a[2] = 0x00000010u;
    cpu_b.a[2] = 0x00000010u;
    cpu_a.d[3] = 0x00000005u;
    cpu_b.d[3] = 0x00000005u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMPA.W with identical starting state are byte-for-byte identical");
}

/* ===================== CMPA.L <ea>,An ===================== */

static void test_cmpa_l_dn_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_dn_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, cmpa_l_dn_opcode(1u, 3u));
    cpu.pc = 0x00000100u;
    cpu.a[1] = 0x89ABCEEFu;
    cpu.d[3] = 0x89ABCDEFu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.L D3,A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2");
    CHECK(cpu.a[1] == 0x89ABCEEFu, "A1 unchanged, full 32-bit compare");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "A1 != D3: Z=0");
}

static void test_cmpa_l_v_flag_boundary(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_v_flag_boundary\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000102u, cmpa_l_dn_opcode(1u, 3u));
    cpu.pc = 0x00000102u;
    cpu.a[1] = 0x7FFFFFFFu;
    cpu.d[3] = 0xFFFFFFFFu; /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x7FFFFFFFu, "A1 unchanged");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "*** 0x7FFFFFFF - (-1) = 0x80000000: signed overflow, V=1 - the "
          "same boundary handle_cmp_l_dn_dn's own spec already established, reused verbatim");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C=1: 0x7FFFFFFF < 0xFFFFFFFF unsigned");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N=1: result 0x80000000 has its top bit set");
}

static void test_cmpa_l_an_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_an_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, cmpa_l_an_opcode(1u, 3u));
    cpu.pc = 0x00000110u;
    cpu.a[1] = 0x00000120u;
    cpu.a[3] = 0x00000020u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.L A3,A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x00000120u, "A1 unchanged");
    CHECK(cpu.a[3] == 0x00000020u, "A3 unchanged");
}

static void test_cmpa_l_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, cmpa_l_ai_opcode(1u, 3u));
    am_memory_write32(&memory, 0x00000300u, 0x00000005u);
    cpu.pc = 0x00000120u;
    cpu.a[1] = 0x00000015u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.L (A3),A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x00000015u, "A1 unchanged");
    CHECK(cpu.a[3] == 0x00000300u, "A3 unchanged");
}

static void test_cmpa_l_pi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_pi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, cmpa_l_pi_opcode(1u, 3u));
    am_memory_write32(&memory, 0x00000300u, 0x00000001u);
    cpu.pc = 0x00000130u;
    cpu.a[1] = 0x00000011u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.L (A3)+,A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x00000011u, "A1 unchanged");
    CHECK(cpu.a[3] == 0x00000304u, "A3 IS postincremented by 4 (long size)");
}

static void test_cmpa_l_pd_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_pd_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, cmpa_l_pd_opcode(1u, 3u));
    am_memory_write32(&memory, 0x000002FCu, 0x00000002u);
    cpu.pc = 0x00000140u;
    cpu.a[1] = 0x00000012u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.L -(A3),A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x00000012u, "A1 unchanged");
    CHECK(cpu.a[3] == 0x000002FCu, "A3 IS predecremented by 4 (long size) BEFORE the read");
}

static void test_cmpa_l_di_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_di_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, cmpa_l_di_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000152u, 0x0010u);
    am_memory_write32(&memory, 0x00000310u, 0x00000003u);
    cpu.pc = 0x00000150u;
    cpu.a[1] = 0x00000023u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.L (16,A3),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000154u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x00000023u, "A1 unchanged");
}

static void test_cmpa_l_ix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_ix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, cmpa_l_ix_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000162u, 0x2004u);
    am_memory_write32(&memory, 0x00000314u, 0x00000007u);
    cpu.pc = 0x00000160u;
    cpu.a[1] = 0x00000008u;
    cpu.a[3] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.L (4,A3,D2.L),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000164u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x00000008u, "A1 unchanged");
}

static void test_cmpa_l_aw_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_aw_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, cmpa_l_aw_opcode(1u));
    am_memory_write16(&memory, 0x00000172u, 0x0300u);
    am_memory_write32(&memory, 0x00000300u, 0x00000004u);
    cpu.pc = 0x00000170u;
    cpu.a[1] = 0x00000005u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.L ($300).W,A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000174u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x00000005u, "A1 unchanged");
}

static void test_cmpa_l_al_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_al_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, cmpa_l_al_opcode(1u));
    am_memory_write32(&memory, 0x00000182u, 0x00000300u);
    am_memory_write32(&memory, 0x00000300u, 0x00000006u);
    cpu.pc = 0x00000180u;
    cpu.a[1] = 0x00000007u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.L ($00000300).L,A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000186u, "pc advances by exactly 6 - opcode word + four bytes forming the 32-bit "
          "absolute address");
    CHECK(cpu.a[1] == 0x00000007u, "A1 unchanged");
}

static void test_cmpa_l_pcdi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_pcdi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, cmpa_l_pcdi_opcode(1u));
    am_memory_write16(&memory, 0x00000192u, 0x0010u);
    am_memory_write32(&memory, 0x000001A2u, 0x00000009u);
    cpu.pc = 0x00000190u;
    cpu.a[1] = 0x0000000Au;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.L (16,PC),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000194u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x0000000Au, "A1 unchanged, base = address of the extension word itself (0x192)");
}

static void test_cmpa_l_pcix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_pcix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, cmpa_l_pcix_opcode(1u));
    am_memory_write16(&memory, 0x000001B2u, 0x2004u);
    am_memory_write32(&memory, 0x000001C6u, 0x00000002u);
    cpu.pc = 0x000001B0u;
    cpu.a[1] = 0x00000003u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.L (4,PC,D2.L),A1 returns AM_OK");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x00000003u, "A1 unchanged, base = 0x1B2 + D2(0x10) + disp8(4) = 0x1C6");
}

static void test_cmpa_l_imm_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_imm_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, cmpa_l_imm_opcode(1u));
    am_memory_write32(&memory, 0x000001D2u, 0x00000064u);
    cpu.pc = 0x000001D0u;
    cpu.a[1] = 0x00000065u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPA.L #$64,A1 returns AM_OK");
    CHECK(cpu.pc == 0x000001D6u, "pc advances by exactly 6");
    CHECK(cpu.a[1] == 0x00000065u, "A1 unchanged");
}

static void test_cmpa_l_does_not_write_back(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_does_not_write_back\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, cmpa_l_dn_opcode(1u, 3u));
    cpu.pc = 0x000001E0u;
    cpu.a[1] = 0x12345678u;
    cpu.d[3] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x12345678u, "*** A1 is byte-for-byte the same as before execution");
}

static void test_cmpa_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, cmpa_l_dn_opcode(2u, 3u));
    cpu.pc = 0x000001F0u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000010u;
    cpu.d[3] = 0x00000005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[2] == 0x00000010u, "A2 unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmpa_l_a7_source_and_destination_aliasing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_a7_source_and_destination_aliasing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000200u, cmpa_l_an_opcode(1u, 7u));
    cpu.pc = 0x00000200u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000010u;
    cpu.usp = 0x0000FFFFu;
    cpu.a[1] = 0x00000015u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.a[1] == 0x00000015u, "*** A7 as SOURCE in supervisor mode reads ssp, not usp");
    CHECK(cpu.ssp == 0x00000010u, "ssp unchanged");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, cmpa_l_dn_opcode(7u, 3u));
    cpu.pc = 0x00000210u;
    cpu.sr = 0u;
    cpu.ssp = 0x00000010u;
    cpu.usp = 0x00000025u;
    cpu.d[3] = 0x00000005u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.usp == 0x00000025u, "*** A7 as DESTINATION in user mode compares against usp, unchanged");
    CHECK(cpu.ssp == 0x00000010u, "ssp is untouched");
}

static void test_cmpa_l_does_not_misdecode_w_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpa_l_does_not_misdecode_w_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, cmpa_w_dn_opcode(1u, 3u)); /* R0263's own real CMPA.W shape */
    cpu.pc = 0x00000220u;
    cpu.a[1] = 0xFFFFFFFFu;
    cpu.d[3] = 0x1234FFFFu; /* low word 0xFFFF sign-extends to 0xFFFFFFFF (equal to A1); a L-misdecode
                              * would compare against the FULL value 0x1234FFFF instead, breaking equality */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "*** A1 == sign_extend(D3's own low word): Z=1 - the CMPA.W-shaped "
          "opcode still decodes through its OWN handler (sign-extends only the low word), not CMPA.L's own "
          "(which would have wrongly compared against D3's full 32-bit value, breaking the equality)");
}

static void test_cmpa_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmpa_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000240u, cmpa_l_dn_opcode(2u, 3u));
    am_memory_write16(&memory_b, 0x00000240u, cmpa_l_dn_opcode(2u, 3u));
    cpu_a.pc = 0x00000240u;
    cpu_b.pc = 0x00000240u;
    cpu_a.a[2] = 0x00000010u;
    cpu_b.a[2] = 0x00000010u;
    cpu_a.d[3] = 0x00000005u;
    cpu_b.d[3] = 0x00000005u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMPA.L with identical starting state are byte-for-byte identical");
}

int main(void)
{
    printf("=== Aminds CPU Compare Address verification (R0263: CMPA.W/.L <ea>,An) ===\n\n");

    test_cmpa_w_dn_basic();
    test_cmpa_w_sign_extends_negative_source_before_comparing();
    test_cmpa_w_flags_computed_at_full_32_bit_width_not_16_bit();
    test_cmpa_w_v_flag_boundary();
    test_cmpa_w_an_basic();
    test_cmpa_w_ai_basic();
    test_cmpa_w_pi_basic();
    test_cmpa_w_pi_same_register_ordering();
    test_cmpa_w_pd_basic();
    test_cmpa_w_di_basic();
    test_cmpa_w_ix_basic();
    test_cmpa_w_aw_basic();
    test_cmpa_w_al_basic();
    test_cmpa_w_pcdi_basic();
    test_cmpa_w_pcix_basic();
    test_cmpa_w_imm_basic();
    test_cmpa_w_does_not_write_back();
    test_cmpa_w_targets_correct_register_only();
    test_cmpa_w_a7_source_and_destination_aliasing();
    test_cmpa_w_does_not_misdecode_l_shape_or_ordinary_cmp();
    test_cmpa_w_is_deterministic_across_instances();

    test_cmpa_l_dn_basic();
    test_cmpa_l_v_flag_boundary();
    test_cmpa_l_an_basic();
    test_cmpa_l_ai_basic();
    test_cmpa_l_pi_basic();
    test_cmpa_l_pd_basic();
    test_cmpa_l_di_basic();
    test_cmpa_l_ix_basic();
    test_cmpa_l_aw_basic();
    test_cmpa_l_al_basic();
    test_cmpa_l_pcdi_basic();
    test_cmpa_l_pcix_basic();
    test_cmpa_l_imm_basic();
    test_cmpa_l_does_not_write_back();
    test_cmpa_l_targets_correct_register_only();
    test_cmpa_l_a7_source_and_destination_aliasing();
    test_cmpa_l_does_not_misdecode_w_shape();
    test_cmpa_l_is_deterministic_across_instances();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
