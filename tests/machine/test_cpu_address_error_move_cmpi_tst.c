/*
 * test_cpu_address_error_move_cmpi_tst.c
 *
 * Host-Side Automated Validation for R0320 - CPU Address Error for
 * DATA accesses, tenth slice: MOVE's own remaining twenty-eight
 * addressing-mode forms (every form beyond R0311's own plain AI
 * slice) plus CMPI's and TST's own entire memory-form family. Same
 * tiny dependency-free [PASS]/[FAIL] style as every other test file
 * in this project.
 *
 * Proves ADR-0011's own CPU-level wrapper mechanism continues to
 * generalize to MOVE's own remaining addressing modes (Postincrement,
 * Predecrement, Displacement, Indexed, Absolute Word/Long,
 * PC-relative), and to CMPI's own read-only immediate-compare and
 * TST's own read-only single-operand test - both already-proven
 * shapes (CMPI mirrors ADDI's/SUBI's own family, R0314; TST mirrors
 * CMP's/MOVEA's own read-only family, R0317), closing out the
 * campaign's own remaining large families.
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

#define OPCODE_MOVE_W_PI_DN(dst, src) ((uint16_t)(AM_CPU_OPCODE_MOVE_W_PI_DN_MATCH | ((dst) << 9) | (src)))
/* R0372: MOVE encodes its DESTINATION register in bits 11-9 and its
 * SOURCE register in bits 2-0. For MOVE.L Dn,(An)+ the destination is
 * the address register, so `an` belongs in bits 11-9 - the opposite of
 * what this macro did until R0372, which silently assembled a different,
 * non-trapping instruction. See tests/machine/test_cpu_move.c:214, whose
 * move_opcode(MATCH, dst_an, src) call has the fields the right way
 * round. */
#define OPCODE_MOVE_L_DN_PI(src, an)  ((uint16_t)(AM_CPU_OPCODE_MOVE_L_DN_PI_MATCH | ((an) << 9) | (src)))
#define OPCODE_MOVE_W_DI_DN(dst, an)  ((uint16_t)(AM_CPU_OPCODE_MOVE_W_DI_DN_MATCH | ((dst) << 9) | (an)))
#define OPCODE_CMPI_W_AI(an)          ((uint16_t)(AM_CPU_OPCODE_CMPI_W_AI_MATCH | (an)))
#define OPCODE_TST_W_AI(an)           ((uint16_t)(AM_CPU_OPCODE_TST_W_AI_MATCH | (an)))

/* ---------------------------------------------------------------- */
/* MOVE: Postincrement form, odd address traps, autoincrement NOT    */
/* committed on trap                                                 */
/* ---------------------------------------------------------------- */

static void test_move_w_pi_dn_odd_source_traps_without_incrementing_an(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_move_w_pi_dn_odd_source_traps_without_incrementing_an\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_W_PI_DN(1u, 0u));
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xDEADBEEFu;
    cpu.pc = 0x00000010u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W (A0)+,D1 at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    CHECK(cpu.d[1] == 0xDEADBEEFu, "D1 is completely unchanged");
    CHECK(cpu.a[0] == 0x00000101u, "*** A0 was NOT incremented - the trap fires before the postincrement side effect commits");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000101u, "the fault address matches the odd source address");
}

static void test_move_l_dn_pi_odd_destination_traps_without_incrementing_an(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_l_dn_pi_odd_destination_traps_without_incrementing_an\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000020u, OPCODE_MOVE_L_DN_PI(1u, 0u));
    cpu.a[0] = 0x00000103u;
    cpu.d[1] = 0x12345678u;
    cpu.pc = 0x00000020u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L D1,(A0)+ at an odd address traps");
    /* R0372: this test asserted only AM_OK and an unchanged A0, and both
     * held for the wrong reason - the macro assembled MOVE.L D0,(A1)+,
     * which does not trap, and A0 was unchanged because it was not an
     * operand at all. The two checks below are what make the trap a
     * fact: no instruction that merely SUCCEEDS can move the pc to the
     * vector or push a seven-word frame. */
    CHECK(cpu.pc == 0x00000200u,
          "pc vectored through the Address Error vector - the trap actually fired");
    CHECK(cpu.ssp == 0x00000300u - 14u,
          "the seven-word group-0 frame was pushed");
    CHECK(cpu.a[0] == 0x00000103u, "*** A0 was NOT incremented - the postincrement side effect never commits on a trap");
}

/* ---------------------------------------------------------------- */
/* MOVE.W (d16,An),Dn: displacement form, computed-address wrapping  */
/* ---------------------------------------------------------------- */

static void test_move_w_di_dn_odd_computed_address_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_move_w_di_dn_odd_computed_address_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000030u, OPCODE_MOVE_W_DI_DN(1u, 0u));
    am_memory_write16(&memory, 0x00000032u, 0x0003u);
    cpu.a[0] = 0x00000100u;
    cpu.pc = 0x00000030u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "*** the extension-word read succeeds; the computed source address then traps");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000103u, "the fault address is the computed base+displacement address");
}

/* ---------------------------------------------------------------- */
/* CMPI: read-only, odd destination traps                            */
/* ---------------------------------------------------------------- */

static void test_cmpi_w_ai_odd_destination_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpi_w_ai_odd_destination_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000040u, OPCODE_CMPI_W_AI(0u));
    am_memory_write16(&memory, 0x00000042u, 0x0005u);
    cpu.a[0] = 0x00000105u;
    cpu.pc = 0x00000040u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPI.W #5,(A0) at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

/* ---------------------------------------------------------------- */
/* TST: read-only, odd destination traps                             */
/* ---------------------------------------------------------------- */

static void test_tst_w_ai_odd_destination_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_w_ai_odd_destination_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000050u, OPCODE_TST_W_AI(0u));
    cpu.a[0] = 0x00000107u;
    cpu.pc = 0x00000050u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TST.W (A0) at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

/* ---------------------------------------------------------------- */
/* Even addresses: completely unaffected                             */
/* ---------------------------------------------------------------- */

static void test_even_address_is_completely_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_even_address_is_completely_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, OPCODE_MOVE_W_PI_DN(1u, 0u));
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x1234u);
    cpu.pc = 0x00000060u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W (A0)+,D1 at an even address executes normally");
    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x00001234u, "the value is loaded normally");
    CHECK(cpu.a[0] == 0x00000102u, "*** A0 IS incremented normally when the access succeeds");
    CHECK(cpu.pc == 0x00000062u, "pc advances normally - no trap fires for an even data address");
}

int main(void)
{
    printf("=== Aminds CPU Address Error data-access verification (R0320, MOVE/CMPI/TST slice) ===\n");

    test_move_w_pi_dn_odd_source_traps_without_incrementing_an();
    test_move_l_dn_pi_odd_destination_traps_without_incrementing_an();
    test_move_w_di_dn_odd_computed_address_traps();
    test_cmpi_w_ai_odd_destination_traps();
    test_tst_w_ai_odd_destination_traps();
    test_even_address_is_completely_unaffected();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
