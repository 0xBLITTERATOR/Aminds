/*
 * test_cpu_movea.c
 *
 * Host-Side Automated Validation for the MOVEA mnemonic: R0261 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * MOVEA.W/.L <ea>,An reads its own source and writes it into An,
 * setting NO CCR flags at all (confirmed against Musashi's own
 * movea handlers - zero FLAG_* writes). MOVEA.W's own word form
 * SIGN-EXTENDS into the full 32-bit destination register - UNLIKE
 * ordinary MOVE.W into Dn, which never sign-extends and always
 * preserves the destination's own upper 16 bits.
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

static uint16_t movea_w_dn_opcode(unsigned dst_an, unsigned src_dn)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_W_DN_MATCH | (dst_an << 9) | src_dn);
}
static uint16_t movea_w_an_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_W_AN_MATCH | (dst_an << 9) | src_an);
}
static uint16_t movea_w_ai_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_W_AI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t movea_w_pi_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_W_PI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t movea_w_pd_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_W_PD_MATCH | (dst_an << 9) | src_an);
}
static uint16_t movea_w_di_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_W_DI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t movea_w_ix_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_W_IX_MATCH | (dst_an << 9) | src_an);
}
static uint16_t movea_w_aw_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_W_AW_MATCH | (dst_an << 9));
}
static uint16_t movea_w_al_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_W_AL_MATCH | (dst_an << 9));
}
static uint16_t movea_w_pcdi_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_W_PCDI_MATCH | (dst_an << 9));
}
static uint16_t movea_w_pcix_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_W_PCIX_MATCH | (dst_an << 9));
}
static uint16_t movea_w_imm_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_W_IMM_MATCH | (dst_an << 9));
}

static uint16_t movea_l_dn_opcode(unsigned dst_an, unsigned src_dn)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_L_DN_MATCH | (dst_an << 9) | src_dn);
}
static uint16_t movea_l_an_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_L_AN_MATCH | (dst_an << 9) | src_an);
}
static uint16_t movea_l_ai_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_L_AI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t movea_l_pi_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_L_PI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t movea_l_pd_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_L_PD_MATCH | (dst_an << 9) | src_an);
}
static uint16_t movea_l_di_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_L_DI_MATCH | (dst_an << 9) | src_an);
}
static uint16_t movea_l_ix_opcode(unsigned dst_an, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_L_IX_MATCH | (dst_an << 9) | src_an);
}
static uint16_t movea_l_aw_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_L_AW_MATCH | (dst_an << 9));
}
static uint16_t movea_l_al_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_L_AL_MATCH | (dst_an << 9));
}
static uint16_t movea_l_pcdi_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_L_PCDI_MATCH | (dst_an << 9));
}
static uint16_t movea_l_pcix_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_L_PCIX_MATCH | (dst_an << 9));
}
static uint16_t movea_l_imm_opcode(unsigned dst_an)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEA_L_IMM_MATCH | (dst_an << 9));
}

/* ===================== MOVEA.W <ea>,An ===================== */

static void test_movea_w_dn_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_dn_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, movea_w_dn_opcode(1u, 3u));
    cpu.pc = 0x00000100u;
    cpu.d[3] = 0x0000BEEFu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.W D3,A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no extension words");
    CHECK(cpu.a[1] == 0xFFFFBEEFu, "*** A1 = sign-extended 0xBEEF = 0xFFFFBEEF");
}

static void test_movea_w_an_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_an_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, movea_w_an_opcode(1u, 3u));
    cpu.pc = 0x00000110u;
    cpu.a[3] = 0x00001234u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.W A3,A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x00001234u, "*** A1 = sign-extended 0x1234 (positive) = 0x00001234 - the FIRST time "
          "this codebase reads An as a genuine source operand, not merely a base address");
    CHECK(cpu.a[3] == 0x00001234u, "A3 (the source) is itself unchanged");
}

static void test_movea_w_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, movea_w_ai_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000300u, 0x8000u);
    cpu.pc = 0x00000120u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.W (A3),A1 returns AM_OK");
    CHECK(cpu.a[1] == 0xFFFF8000u, "A1 = sign-extended 0x8000 (negative) = 0xFFFF8000");
    CHECK(cpu.a[3] == 0x00000300u, "A3 itself is unchanged (AI does not increment/decrement)");
}

static void test_movea_w_pi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_pi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, movea_w_pi_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000300u, 0x0001u);
    cpu.pc = 0x00000130u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.W (A3)+,A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x00000001u, "A1 = sign-extended 0x0001 = 0x00000001");
    CHECK(cpu.a[3] == 0x00000302u, "A3 is postincremented by 2 (word size)");
}

static void test_movea_w_pd_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_pd_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, movea_w_pd_opcode(1u, 3u));
    am_memory_write16(&memory, 0x000002FEu, 0xFFFFu);
    cpu.pc = 0x00000140u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.W -(A3),A1 returns AM_OK");
    CHECK(cpu.a[1] == 0xFFFFFFFFu, "A1 = sign-extended 0xFFFF = 0xFFFFFFFF");
    CHECK(cpu.a[3] == 0x000002FEu, "A3 is predecremented by 2 (word size) BEFORE the read");
}

static void test_movea_w_di_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_di_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, movea_w_di_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000152u, 0x0010u); /* displacement = 16 */
    am_memory_write16(&memory, 0x00000310u, 0x1000u);
    cpu.pc = 0x00000150u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.W (16,A3),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000154u, "pc advances by exactly 4 - opcode word + displacement extension word");
    CHECK(cpu.a[1] == 0x00001000u, "A1 = sign-extended 0x1000 = 0x00001000, address = A3(0x300) + 16 = 0x310");
}

static void test_movea_w_ix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_ix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, movea_w_ix_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000162u, 0x2004u); /* index = D2, long, disp8 = 4 */
    am_memory_write16(&memory, 0x00000314u, 0x2000u);
    cpu.pc = 0x00000160u;
    cpu.a[3] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.W (4,A3,D2.L),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000164u, "pc advances by exactly 4 - opcode word + brief extension word");
    CHECK(cpu.a[1] == 0x00002000u, "A1 = 0x2000, address = A3(0x300) + D2(0x10) + disp8(4) = 0x314");
}

static void test_movea_w_aw_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_aw_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, movea_w_aw_opcode(1u));
    am_memory_write16(&memory, 0x00000172u, 0x0300u);
    am_memory_write16(&memory, 0x00000300u, 0x4000u);
    cpu.pc = 0x00000170u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.W ($300).W,A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000174u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x00004000u, "A1 = 0x4000");
}

static void test_movea_w_al_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_al_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, movea_w_al_opcode(1u));
    am_memory_write32(&memory, 0x00000182u, 0x00000300u);
    am_memory_write16(&memory, 0x00000300u, 0x0080u);
    cpu.pc = 0x00000180u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.W ($00000300).L,A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000186u, "pc advances by exactly 6");
    CHECK(cpu.a[1] == 0x00000080u, "A1 = 0x0080");
}

static void test_movea_w_pcdi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_pcdi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, movea_w_pcdi_opcode(1u));
    am_memory_write16(&memory, 0x00000192u, 0x0010u); /* displacement = 16 */
    am_memory_write16(&memory, 0x000001A2u, 0x9000u);
    cpu.pc = 0x00000190u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.W (16,PC),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000194u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0xFFFF9000u, "*** A1 = sign-extended 0x9000, base = address of the extension word "
          "itself (0x192), address = 0x192 + 16 = 0x1A2");
}

static void test_movea_w_pcix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_pcix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, movea_w_pcix_opcode(1u));
    am_memory_write16(&memory, 0x000001B2u, 0x2004u); /* index = D2, long, disp8 = 4 */
    am_memory_write16(&memory, 0x000001C6u, 0x0042u);
    cpu.pc = 0x000001B0u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.W (4,PC,D2.L),A1 returns AM_OK");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x00000042u, "A1 = 0x0042, base = 0x1B2 + D2(0x10) + disp8(4) = 0x1C6");
}

static void test_movea_w_imm_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_imm_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, movea_w_imm_opcode(1u));
    am_memory_write16(&memory, 0x000001D2u, 0xF000u);
    cpu.pc = 0x000001D0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.W #$F000,A1 returns AM_OK");
    CHECK(cpu.pc == 0x000001D4u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0xFFFFF000u, "A1 = sign-extended 0xF000 = 0xFFFFF000");
}

static void test_movea_w_sets_no_flags(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t all_ccr = (uint16_t)(AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X);

    printf("test_movea_w_sets_no_flags\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, movea_w_dn_opcode(1u, 3u));
    cpu.pc = 0x000001E0u;
    cpu.d[3] = 0x00000000u; /* would set Z if MOVEA computed flags like ordinary MOVE */
    cpu.sr = all_ccr;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & 0x00FFu) == (all_ccr & 0x00FFu), "*** every CCR bit (N,Z,V,C,X) is left EXACTLY as it "
          "was, even though the value moved (0) would set Z under ordinary MOVE's own rule - MOVEA touches "
          "NO flags at all");
}

static void test_movea_w_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, movea_w_dn_opcode(2u, 3u));
    cpu.pc = 0x000001F0u;
    poison_registers(&cpu);
    cpu.d[3] = 0x00000005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[2] == 0x00000005u, "A2 receives the sign-extended value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_movea_w_a7_source_and_destination_aliasing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_a7_source_and_destination_aliasing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    /* A7 as SOURCE, supervisor mode: reads ssp, not usp */
    am_memory_write16(&memory, 0x00000200u, movea_w_an_opcode(1u, 7u));
    cpu.pc = 0x00000200u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00007777u;
    cpu.usp = 0x00008888u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.a[1] == 0x00007777u, "*** A7 as SOURCE in supervisor mode reads ssp (0x7777), not usp");

    /* A7 as DESTINATION, user mode: writes usp, not ssp */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, movea_w_dn_opcode(7u, 3u));
    cpu.pc = 0x00000210u;
    cpu.sr = 0u; /* user mode */
    cpu.ssp = 0x00009999u;
    cpu.usp = 0x0000AAAAu;
    cpu.d[3] = 0x00001111u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.usp == 0x00001111u, "*** A7 as DESTINATION in user mode writes usp");
    CHECK(cpu.ssp == 0x00009999u, "ssp is untouched, since the CPU is in user mode");
}

static void test_movea_w_does_not_misdecode_l_shape_or_ordinary_move(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_does_not_misdecode_l_shape_or_ordinary_move\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000220u, movea_l_dn_opcode(1u, 3u)); /* R0261's own real MOVEA.L shape */
    cpu.pc = 0x00000220u;
    cpu.d[3] = 0x0000BEEFu;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.a[1] == 0x0000BEEFu, "the MOVEA.L-shaped opcode still decodes through its OWN handler (no "
          "sign-extension), not MOVEA.W's own");

    /* ordinary MOVE.W Dn,Dn (destination mode 000) must still decode as MOVE, not MOVEA */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, (uint16_t)(AM_CPU_OPCODE_MOVE_W_DN_DN_MATCH | (1u << 9) | 3u));
    cpu.pc = 0x00000230u;
    cpu.d[3] = 0x00000000u;
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "an ordinary MOVE.W Dn,Dn-shaped opcode (destination mode 000) still "
          "sets Z, decoding as MOVE's own real effect, not MOVEA's - the two mnemonics' own MASK values "
          "never collide");
}

static void test_movea_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_movea_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000240u, movea_w_dn_opcode(2u, 3u));
    am_memory_write16(&memory_b, 0x00000240u, movea_w_dn_opcode(2u, 3u));
    cpu_a.pc = 0x00000240u;
    cpu_b.pc = 0x00000240u;
    cpu_a.d[3] = 0x00009999u;
    cpu_b.d[3] = 0x00009999u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVEA.W with identical starting state are byte-for-byte identical");
}

static void test_movea_w_replaces_entire_register_not_just_low_word(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_w_replaces_entire_register_not_just_low_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, movea_w_dn_opcode(1u, 3u));
    cpu.pc = 0x00000250u;
    cpu.a[1] = 0xDEADBEEFu; /* poison A1's own upper bits before the move */
    cpu.d[3] = 0x00000005u; /* positive word: sign extension gives 0x00000005 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000005u, "*** A1's own ENTIRE 32 bits are replaced (0x00000005), NOT merely the "
          "low word with the old upper bits (0xDEAD) preserved - UNLIKE ordinary MOVE.W into Dn, which "
          "always preserves the destination's own upper 16 bits");
}

/* ===================== MOVEA.L <ea>,An ===================== */

static void test_movea_l_dn_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_l_dn_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, movea_l_dn_opcode(1u, 3u));
    cpu.pc = 0x00000100u;
    cpu.d[3] = 0x89ABCDEFu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.L D3,A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2");
    CHECK(cpu.a[1] == 0x89ABCDEFu, "A1 = D3's own full 32-bit value, no sign-extension needed at .L");
}

static void test_movea_l_an_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_l_an_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, movea_l_an_opcode(1u, 3u));
    cpu.pc = 0x00000110u;
    cpu.a[3] = 0x12345678u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.L A3,A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x12345678u, "A1 = A3's own value");
    CHECK(cpu.a[3] == 0x12345678u, "A3 (the source) is itself unchanged");
}

static void test_movea_l_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_l_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, movea_l_ai_opcode(1u, 3u));
    am_memory_write32(&memory, 0x00000300u, 0xFEDCBA98u);
    cpu.pc = 0x00000120u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.L (A3),A1 returns AM_OK");
    CHECK(cpu.a[1] == 0xFEDCBA98u, "A1 = the memory long value");
    CHECK(cpu.a[3] == 0x00000300u, "A3 itself is unchanged");
}

static void test_movea_l_pi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_l_pi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, movea_l_pi_opcode(1u, 3u));
    am_memory_write32(&memory, 0x00000300u, 0x00000042u);
    cpu.pc = 0x00000130u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.L (A3)+,A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x00000042u, "A1 = 0x42");
    CHECK(cpu.a[3] == 0x00000304u, "A3 is postincremented by 4 (long size)");
}

static void test_movea_l_pd_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_l_pd_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, movea_l_pd_opcode(1u, 3u));
    am_memory_write32(&memory, 0x000002FCu, 0x11223344u);
    cpu.pc = 0x00000140u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.L -(A3),A1 returns AM_OK");
    CHECK(cpu.a[1] == 0x11223344u, "A1 = 0x11223344");
    CHECK(cpu.a[3] == 0x000002FCu, "A3 is predecremented by 4 (long size) BEFORE the read");
}

static void test_movea_l_di_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_l_di_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, movea_l_di_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000152u, 0x0010u);
    am_memory_write32(&memory, 0x00000310u, 0x55667788u);
    cpu.pc = 0x00000150u;
    cpu.a[3] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.L (16,A3),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000154u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x55667788u, "A1 = 0x55667788, address = A3(0x300) + 16 = 0x310");
}

static void test_movea_l_ix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_l_ix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, movea_l_ix_opcode(1u, 3u));
    am_memory_write16(&memory, 0x00000162u, 0x2004u);
    am_memory_write32(&memory, 0x00000314u, 0x99AABBCCu);
    cpu.pc = 0x00000160u;
    cpu.a[3] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.L (4,A3,D2.L),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000164u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x99AABBCCu, "A1 = 0x99AABBCC, address = A3(0x300) + D2(0x10) + disp8(4) = 0x314");
}

static void test_movea_l_aw_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_l_aw_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, movea_l_aw_opcode(1u));
    am_memory_write16(&memory, 0x00000172u, 0x0300u);
    am_memory_write32(&memory, 0x00000300u, 0xAAAAAAAAu);
    cpu.pc = 0x00000170u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.L ($300).W,A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000174u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0xAAAAAAAAu, "A1 = 0xAAAAAAAA");
}

static void test_movea_l_al_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_l_al_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, movea_l_al_opcode(1u));
    am_memory_write32(&memory, 0x00000182u, 0x00000300u);
    am_memory_write32(&memory, 0x00000300u, 0x0000FFFFu);
    cpu.pc = 0x00000180u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.L ($00000300).L,A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000186u, "pc advances by exactly 6 - opcode word + four bytes forming the 32-bit "
          "absolute address");
    CHECK(cpu.a[1] == 0x0000FFFFu, "A1 = 0x0000FFFF");
}

static void test_movea_l_pcdi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_l_pcdi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, movea_l_pcdi_opcode(1u));
    am_memory_write16(&memory, 0x00000192u, 0x0010u);
    am_memory_write32(&memory, 0x000001A2u, 0x13571357u);
    cpu.pc = 0x00000190u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.L (16,PC),A1 returns AM_OK");
    CHECK(cpu.pc == 0x00000194u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x13571357u, "A1 = 0x13571357, base = address of the extension word itself (0x192)");
}

static void test_movea_l_pcix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_l_pcix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, movea_l_pcix_opcode(1u));
    am_memory_write16(&memory, 0x000001B2u, 0x2004u);
    am_memory_write32(&memory, 0x000001C6u, 0x24682468u);
    cpu.pc = 0x000001B0u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.L (4,PC,D2.L),A1 returns AM_OK");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by exactly 4");
    CHECK(cpu.a[1] == 0x24682468u, "A1 = 0x24682468, base = 0x1B2 + D2(0x10) + disp8(4) = 0x1C6");
}

static void test_movea_l_imm_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_l_imm_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, movea_l_imm_opcode(1u));
    am_memory_write32(&memory, 0x000001D2u, 0xF0F0F0F0u);
    cpu.pc = 0x000001D0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEA.L #$F0F0F0F0,A1 returns AM_OK");
    CHECK(cpu.pc == 0x000001D6u, "pc advances by exactly 6");
    CHECK(cpu.a[1] == 0xF0F0F0F0u, "A1 = 0xF0F0F0F0");
}

static void test_movea_l_sets_no_flags(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t all_ccr = (uint16_t)(AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C | AM_CPU_SR_X);

    printf("test_movea_l_sets_no_flags\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, movea_l_dn_opcode(1u, 3u));
    cpu.pc = 0x000001E0u;
    cpu.d[3] = 0x00000000u;
    cpu.sr = all_ccr;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & 0x00FFu) == (all_ccr & 0x00FFu), "*** every CCR bit is left EXACTLY as it was");
}

static void test_movea_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, movea_l_dn_opcode(2u, 3u));
    cpu.pc = 0x000001F0u;
    poison_registers(&cpu);
    cpu.d[3] = 0x00000005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[2] == 0x00000005u, "A2 receives the value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_movea_l_a7_source_and_destination_aliasing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_l_a7_source_and_destination_aliasing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000200u, movea_l_an_opcode(1u, 7u));
    cpu.pc = 0x00000200u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00777777u;
    cpu.usp = 0x00888888u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.a[1] == 0x00777777u, "*** A7 as SOURCE in supervisor mode reads ssp, not usp");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, movea_l_dn_opcode(7u, 3u));
    cpu.pc = 0x00000210u;
    cpu.sr = 0u;
    cpu.ssp = 0x00999999u;
    cpu.usp = 0x00AAAAAAu;
    cpu.d[3] = 0x00111111u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.usp == 0x00111111u, "*** A7 as DESTINATION in user mode writes usp");
    CHECK(cpu.ssp == 0x00999999u, "ssp is untouched");
}

static void test_movea_l_does_not_misdecode_w_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movea_l_does_not_misdecode_w_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, movea_w_dn_opcode(1u, 3u)); /* R0261's own real MOVEA.W shape */
    cpu.pc = 0x00000220u;
    cpu.d[3] = 0x0000BEEFu;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.a[1] == 0xFFFFBEEFu, "the MOVEA.W-shaped opcode still decodes through its OWN handler "
          "(sign-extension), not MOVEA.L's own");
}

static void test_movea_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_movea_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000240u, movea_l_dn_opcode(2u, 3u));
    am_memory_write16(&memory_b, 0x00000240u, movea_l_dn_opcode(2u, 3u));
    cpu_a.pc = 0x00000240u;
    cpu_b.pc = 0x00000240u;
    cpu_a.d[3] = 0x99999999u;
    cpu_b.d[3] = 0x99999999u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVEA.L with identical starting state are byte-for-byte identical");
}

int main(void)
{
    printf("=== Aminds CPU Move Address verification (R0261: MOVEA.W/.L <ea>,An) ===\n\n");

    test_movea_w_dn_basic();
    test_movea_w_an_basic();
    test_movea_w_ai_basic();
    test_movea_w_pi_basic();
    test_movea_w_pd_basic();
    test_movea_w_di_basic();
    test_movea_w_ix_basic();
    test_movea_w_aw_basic();
    test_movea_w_al_basic();
    test_movea_w_pcdi_basic();
    test_movea_w_pcix_basic();
    test_movea_w_imm_basic();
    test_movea_w_sets_no_flags();
    test_movea_w_targets_correct_register_only();
    test_movea_w_a7_source_and_destination_aliasing();
    test_movea_w_does_not_misdecode_l_shape_or_ordinary_move();
    test_movea_w_is_deterministic_across_instances();
    test_movea_w_replaces_entire_register_not_just_low_word();

    test_movea_l_dn_basic();
    test_movea_l_an_basic();
    test_movea_l_ai_basic();
    test_movea_l_pi_basic();
    test_movea_l_pd_basic();
    test_movea_l_di_basic();
    test_movea_l_ix_basic();
    test_movea_l_aw_basic();
    test_movea_l_al_basic();
    test_movea_l_pcdi_basic();
    test_movea_l_pcix_basic();
    test_movea_l_imm_basic();
    test_movea_l_sets_no_flags();
    test_movea_l_targets_correct_register_only();
    test_movea_l_a7_source_and_destination_aliasing();
    test_movea_l_does_not_misdecode_w_shape();
    test_movea_l_is_deterministic_across_instances();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
