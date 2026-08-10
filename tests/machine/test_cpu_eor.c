/*
 * test_cpu_eor.c
 *
 * Host-Side Automated Validation for EOR.L Dn,Dn (R0017 - CPU
 * Logical). New file, new mnemonic - the mnemonic R0016 deliberately
 * deferred after Gate-0 research found it has no forward form and
 * reverses the source/destination register roles relative to every
 * other two-operand instruction (MOVE/ADD/SUB/CMP/AND/OR). Same tiny
 * dependency-free [PASS]/[FAIL] style as every prior test_cpu_*.c
 * file. NULL/uninitialized-argument handling is opcode-independent
 * and already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * The eor_opcode() helper below is deliberately named (dn, ea), not
 * (dst, src) the way every other opcode helper in this project is -
 * that naming would be actively misleading here, since Dn is the
 * SOURCE and <ea> is the DESTINATION for EOR. The two tests placed
 * first below exist specifically to catch a copy-pasted
 * AND/OR-style role assignment; see
 * releases/R0017_CPU_Logical_Eor_Long/specs/logical_eor_semantics.md.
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

/* CMPA.L-shaped opcode (opmode 111, dst=A0, src=D0 direct): 0xB1C0.
 * A different mnemonic entirely, living at a different opmode value -
 * must not be misdecoded as EOR.L Dn,Dn. */
#define OPCODE_CMPA_L_SHAPE ((uint16_t)0xB1C0u)

/* CMPM.L-shaped opcode (opmode 110 - EOR's own opmode - with <ea>
 * mode fixed at the 001 marker pattern, dn=A0,src=A0): 0xB188. CMPM
 * lives WITHIN EOR's own opmode range but requires this specific
 * fixed mode-001 bit pattern, which EOR.L Dn,Dn's mode-000-fixed mask
 * never reaches. Must not be misdecoded as EOR.L Dn,Dn. */
#define OPCODE_CMPM_L_SHAPE ((uint16_t)0xB188u)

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

/* Parameter names match the real "EOR Dn,<ea>" syntax order:
 * dn = source, ea = destination. NOT (dst, src) like every other
 * opcode helper in this project - see this file's header comment. */
static uint16_t eor_opcode(unsigned dn, unsigned ea)
{
    return (uint16_t)(AM_CPU_OPCODE_EOR_L_DN_DN_MATCH | (dn << 9) | ea);
}

static void test_eor_writes_to_ea_register_not_dn_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_writes_to_ea_register_not_dn_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Dn=D1 (source), <ea>=D5 (destination) - distinct registers,
     * distinct values, so a swapped role assignment is immediately
     * observable. */
    am_memory_write16(&memory, 0x00000010u, eor_opcode(1, 5));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000FFFFu; /* Dn: source */
    cpu.d[5] = 0x12345678u; /* <ea>: destination */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == (0x12345678u ^ 0x0000FFFFu),
          "D5 (the <ea>/destination field, bits 2-0) receives the XOR result - "
          "this is the single most important property this Release proves");
    CHECK(cpu.d[1] == 0x0000FFFFu,
          "D1 (the Dn/source field, bits 11-9) is COMPLETELY UNCHANGED - "
          "a copy-pasted AND/OR-style role assignment would have written here instead");
}

static void test_eor_field_order_is_not_accidentally_symmetric(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_field_order_is_not_accidentally_symmetric\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    /* Same two registers, same two values, but the dn/ea roles are
     * swapped between the two encodings - if the handler's field
     * roles were accidentally symmetric (e.g. via a bug that reads
     * dst=bits11-9 for the write regardless), both cases would leave
     * the same register written and this test would fail to
     * distinguish them, even though XOR's own VALUE is commutative. */
    am_memory_write16(&memory_a, 0x00000020u, eor_opcode(1, 7)); /* Dn=D1,<ea>=D7 */
    am_memory_write16(&memory_b, 0x00000020u, eor_opcode(7, 1)); /* Dn=D7,<ea>=D1 */
    cpu_a.pc = 0x00000020u;
    cpu_b.pc = 0x00000020u;
    cpu_a.d[1] = 0x11111111u;
    cpu_a.d[7] = 0x77777777u;
    cpu_b.d[1] = 0x11111111u;
    cpu_b.d[7] = 0x77777777u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(cpu_a.d[7] == (0x77777777u ^ 0x11111111u) && cpu_a.d[1] == 0x11111111u,
          "eor_opcode(dn=1,ea=7): D7 (the <ea>) changes, D1 (the Dn) does not");
    CHECK(cpu_b.d[1] == (0x11111111u ^ 0x77777777u) && cpu_b.d[7] == 0x77777777u,
          "eor_opcode(dn=7,ea=1): D1 (the <ea>) changes, D7 (the Dn) does not - "
          "swapping which field is dn/ea swaps which register gets written");
}

static void test_eor_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, eor_opcode(0, 1));
    cpu.pc = 0x00000030u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EOR D0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000032u, "pc advances by exactly 2");
}

static void test_eor_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, eor_opcode(0, 1));
    cpu.pc = 0x00000040u;
    cpu.d[0] = 0xFF00FF00u; /* Dn: source */
    cpu.d[1] = 0x0FF00FF0u; /* <ea>: destination */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xF0F0F0F0u, "D1 = D1 ^ D0 (0x0FF00FF0 ^ 0xFF00FF00 = 0xF0F0F0F0)");
}

static void test_eor_leaves_dn_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_leaves_dn_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, eor_opcode(0, 1));
    cpu.pc = 0x00000050u;
    cpu.d[0] = 0xFF00FF00u;
    cpu.d[1] = 0x0FF00FF0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xFF00FF00u, "D0 (Dn, the source) is unchanged");
}

static void test_eor_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, eor_opcode(0, 7)); /* Dn=D0,<ea>=D7 */
    cpu.pc = 0x00000060u;
    cpu.d[0] = 0x0000FFFFu;
    cpu.d[7] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 0x1234A987u, "dn=0,ea=7: D7 = D7 ^ D0 (fields not shifted/masked incorrectly)");
    CHECK(cpu.d[0] == 0x0000FFFFu, "D0 (Dn, source) unchanged");
}

static void test_eor_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, eor_opcode(7, 0)); /* Dn=D7,<ea>=D0 */
    cpu.pc = 0x00000070u;
    cpu.d[7] = 0x0000FFFFu;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x1234A987u, "dn=7,ea=0: D0 = D0 ^ D7 (mirrored endpoint)");
    CHECK(cpu.d[7] == 0x0000FFFFu, "D7 (Dn, source) unchanged");
}

static void test_eor_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, eor_opcode(5, 2)); /* Dn=D5(source),<ea>=D2(dest) */
    cpu.pc = 0x00000080u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == (0xDEAD0002u ^ 0xDEAD0005u), "D2 (<ea>, destination) receives the XOR result");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (Dn, source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eor_same_register_source_and_destination_always_zeroes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_same_register_source_and_destination_always_zeroes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, eor_opcode(3, 3)); /* EOR D3,D3 */
    cpu.pc = 0x00000090u;
    cpu.d[3] = 0x9ABCDEF0u; /* any value - Dn XOR Dn is always 0 */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "EOR D3,D3 (dn field == ea field) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0u,
          "D3 = D3 ^ D3 is always exactly zero - the same surface fact as SUB.L D3,D3's "
          "own always-zero case (R0011), but for a different reason: XOR-with-self is "
          "definitionally zero, not arithmetically zero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for the guaranteed zero result");
    CHECK(cpu.pc == 0x00000092u, "pc still advances by exactly 2");
}

static void test_eor_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, eor_opcode(0, 1));
    cpu.pc = 0x000000A0u;
    cpu.d[0] = 0x80000000u;
    cpu.d[1] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "result is 0x80000000");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_eor_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, eor_opcode(0, 1));
    cpu.pc = 0x000000B0u;
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0x12345678u; /* identical values (different registers) - XOR is exactly zero */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "result is exactly zero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_eor_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eor_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, eor_opcode(0, 1));
    cpu.pc = 0x000000C0u;
    cpu.d[0] = 0xFFFFFFFFu;
    cpu.d[1] = 0x00000000u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_eor_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, eor_opcode(0, 1));
    cpu.pc = 0x000000D0u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eor_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_eor_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, eor_opcode(0, 1));
    cpu.pc = 0x000000E0u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eor_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eor_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, eor_opcode(0, 1));
    cpu.pc = 0x000000F0u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EOR.L");
}

static void test_eor_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x00000100u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a CMPA.L-shaped opcode (opmode 111) is rejected, not misdecoded as EOR.L Dn,Dn");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_eor_does_not_misdecode_cmpm_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eor_does_not_misdecode_cmpm_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, OPCODE_CMPM_L_SHAPE);
    cpu.pc = 0x00000110u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a CMPM.L-shaped opcode (same opmode as EOR, but <ea> mode fixed at the 001 "
          "marker pattern) is rejected, not misdecoded as EOR.L Dn,Dn");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_eor_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eor_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000120u, eor_opcode(2, 4));
    am_memory_write16(&memory_b, 0x00000120u, eor_opcode(2, 4));
    cpu_a.pc = 0x00000120u;
    cpu_b.pc = 0x00000120u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed EOR.L with identical starting state "
          "are byte-for-byte identical");
}

static void test_eor_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_eor_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = eor_opcode((unsigned)i, (unsigned)((i + 1) % 8));
        am_memory_write16(&memory_a, 0x00000130u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000130u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000130u;
    cpu_b.pc = 0x00000130u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000130u + 8u, "pc advances by exactly 2*N after N EOR.L instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction EOR.L sequence twice is reproducible");
}

int main(void)
{
    printf("=== Aminds CPU Logical verification (R0017: EOR.L Dn,Dn) ===\n\n");

    test_eor_writes_to_ea_register_not_dn_register();
    test_eor_field_order_is_not_accidentally_symmetric();
    test_eor_returns_ok_and_advances_pc();
    test_eor_computes_basic_value();
    test_eor_leaves_dn_source_register_unchanged();
    test_eor_extracts_register_fields_without_mixing_low();
    test_eor_extracts_register_fields_without_mixing_high();
    test_eor_targets_correct_registers_only();
    test_eor_same_register_source_and_destination_always_zeroes();
    test_eor_sets_n_for_negative_result();
    test_eor_sets_z_for_zero_result();
    test_eor_clears_v_and_c_unconditionally();
    test_eor_leaves_x_unaffected_when_set();
    test_eor_leaves_x_unaffected_when_clear();
    test_eor_leaves_system_byte_unaffected();
    test_eor_does_not_misdecode_cmpa_shaped_opcode();
    test_eor_does_not_misdecode_cmpm_shaped_opcode();
    test_eor_is_deterministic_across_instances();
    test_eor_repeated_n_times_is_reproducible();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
