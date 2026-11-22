/*
 * test_cpu_move_sr.c
 *
 * Host-Side Automated Validation for R0285 - CPU Move SR:
 * MOVE <ea>,SR across all twelve addressing modes (Dn, An, AI, PI,
 * PD, DI, IX, AW, AL, PCDI, PCIX, IMM). Same tiny dependency-free
 * [PASS]/[FAIL] style as test_cpu_move_ccr.c, whose own handlers this
 * Release's own handlers are directly copy-adapted from.
 *
 * Privileged. The source is a word read, ALL 16 BITS used, REPLACING
 * sr entirely (not just the low byte, unlike MOVE <ea>,CCR).
 *
 * R0286 extension (extended in place, mirroring how CLR/NOT and ANDI/
 * ORI/EORI already bundle a mnemonic's own multiple forms in one
 * file): a dedicated "MOVE SR,<ea> (destination forms)" section
 * covers the reverse direction - UNPRIVILEGED (unlike this file's own
 * MOVE <ea>,SR forms above), no CCR effect at all, and a CLEAN write
 * with no discarded read (deliberately NOT mirroring CLR's own R0264
 * quirk - see AM_CPU_OPCODE_MOVE_SR_DEST_DN_MASK's own doc comment in
 * am_cpu.h for the full reasoning). See releases/R0286_CPU_Move_Sr_
 * Destination/specs/.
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

static uint16_t move_sr_dn_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DN_MATCH | reg); }
static uint16_t move_sr_an_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_SR_AN_MATCH | reg); }
static uint16_t move_sr_ai_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_SR_AI_MATCH | reg); }
static uint16_t move_sr_pi_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_SR_PI_MATCH | reg); }
static uint16_t move_sr_pd_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_SR_PD_MATCH | reg); }
static uint16_t move_sr_di_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DI_MATCH | reg); }
static uint16_t move_sr_ix_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_SR_IX_MATCH | reg); }
static uint16_t move_sr_aw_opcode(void) { return (uint16_t)AM_CPU_OPCODE_MOVE_SR_AW_MATCH; }
static uint16_t move_sr_al_opcode(void) { return (uint16_t)AM_CPU_OPCODE_MOVE_SR_AL_MATCH; }
static uint16_t move_sr_pcdi_opcode(void) { return (uint16_t)AM_CPU_OPCODE_MOVE_SR_PCDI_MATCH; }
static uint16_t move_sr_pcix_opcode(void) { return (uint16_t)AM_CPU_OPCODE_MOVE_SR_PCIX_MATCH; }
static uint16_t move_sr_imm_opcode(void) { return (uint16_t)AM_CPU_OPCODE_MOVE_SR_IMM_MATCH; }

/* ===================== AI (full battery) ===================== */

static void test_move_sr_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0015u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (A0),SR returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no extension words for (An)");
    CHECK(cpu.sr == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0015u), "sr = the FULL source word");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_move_sr_ai_touches_full_sr_not_just_ccr(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_ai_touches_full_sr_not_just_ccr\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, (uint16_t)(AM_CPU_SR_SUPERVISOR | AM_CPU_SR_TRACE));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR; /* Trace clear beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_TRACE) != 0u,
          "*** the FULL 16-bit sr is the operand - Trace is genuinely set, unlike MOVE <ea>,CCR "
          "(R0284), which would have left the system byte completely untouched");
}

static void test_move_sr_ai_can_demote_itself_out_of_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_ai_can_demote_itself_out_of_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0x0000u); /* Supervisor clear in the source value */
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR; /* currently IN Supervisor mode */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (A0),SR executed while already "
          "in Supervisor mode is NOT itself a Privilege Violation - only the pre-existing mode is "
          "checked, not the resulting one");
    CHECK((cpu.sr & AM_CPU_SR_SUPERVISOR) == 0u,
          "*** the CPU genuinely demotes itself to User mode as part of this single instruction's "
          "own effect - the same self-demotion consequence ANDI #imm,SR (R0282) already "
          "demonstrated, not special-cased or rejected by the handler");
}

static void test_move_sr_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_sr_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_ai_opcode(0u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the read fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_move_sr_ai_does_not_misdecode_ccr_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_ai_does_not_misdecode_ccr_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* MOVE (An),CCR (0x44D0) - differs from MOVE (An),SR (0x46D0) in exactly bit 9 */
    am_memory_write16(&memory, 0x00000110u, AM_CPU_OPCODE_MOVE_CCR_AI_MATCH);
    am_memory_write16(&memory, 0x00000300u, 0xFFFFu);
    cpu.pc = 0x00000110u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_TRACE) == 0u, "*** the CCR-shaped opcode still decodes to its OWN "
          "real effect (Trace is NOT touched, only the low byte) - the single differing bit never "
          "collides");
}

static void test_move_sr_ai_raises_privilege_violation_when_supervisor_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed_pc;

    printf("test_move_sr_ai_raises_privilege_violation_when_supervisor_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_ai_opcode(0u));
    am_memory_write32(&memory, 8u * 4u, 0x00000400u);
    cpu.pc = 0x00000100u;
    cpu.sr = 0x0000u; /* Supervisor CLEAR */
    cpu.ssp = 0x00000300u;
    cpu.a[0] = 0x00000100u; /* deliberately points at unrelated memory - must never be read */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (A0),SR with Supervisor clear "
          "returns AM_OK - the Privilege Violation itself is handled successfully");
    CHECK(cpu.pc == 0x00000400u, "pc jumps to vector 8's own handler address");
    CHECK((cpu.sr & AM_CPU_SR_SUPERVISOR) != 0u, "Supervisor is set by the violation's own entry");

    am_memory_read32(&memory, cpu.ssp + 2u, &pushed_pc);
    CHECK(pushed_pc == 0x00000100u, "*** the pushed pc is MOVE (A0),SR's own unadvanced address - "
          "the source <ea> was never read at all");
}

static void test_move_sr_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_sr_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, move_sr_ai_opcode(0u));
    am_memory_write16(&memory_b, 0x00000100u, move_sr_ai_opcode(0u));
    am_memory_write16(&memory_a, 0x00000300u, (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x001Fu));
    am_memory_write16(&memory_b, 0x00000300u, (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x001Fu));
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;
    cpu_a.a[0] = 0x00000300u;
    cpu_b.a[0] = 0x00000300u;
    cpu_a.sr = AM_CPU_SR_SUPERVISOR;
    cpu_b.sr = AM_CPU_SR_SUPERVISOR;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE (An),SR with identical starting state are byte-for-byte "
          "identical");
}

/* ===================== Remaining forms - one basic test each ===================== */

static void test_move_sr_dn_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_dn_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_dn_opcode(2u));
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.d[2] = 0xFFFF0000u | (uint32_t)(AM_CPU_SR_SUPERVISOR | 0x0007u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE D2,SR returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2");
    CHECK(cpu.sr == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0007u), "sr = the full low word of D2");
}

static void test_move_sr_an_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_an_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_an_opcode(2u));
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.a[2] = (uint32_t)(AM_CPU_SR_SUPERVISOR | 0x000Fu);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE A2,SR returns AM_OK");
    CHECK(cpu.sr == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x000Fu), "sr = the full low word of A2");
}

static void test_move_sr_pi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_pi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_pi_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0003u));
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (A0)+,SR returns AM_OK");
    CHECK(cpu.sr == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0003u), "sr = the full source word");
    CHECK(cpu.a[0] == 0x00000302u, "A0 IS postincremented by 2 (word size)");
}

static void test_move_sr_pd_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_pd_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_pd_opcode(0u));
    am_memory_write16(&memory, 0x000002FEu, (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0005u));
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE -(A0),SR returns AM_OK");
    CHECK(cpu.sr == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0005u), "sr = the full source word");
    CHECK(cpu.a[0] == 0x000002FEu, "A0 IS predecremented by 2 (word size) BEFORE the read");
}

static void test_move_sr_di_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_di_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_di_opcode(0u));
    am_memory_write16(&memory, 0x00000102u, 0x0010u); /* displacement */
    am_memory_write16(&memory, 0x00000310u, (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0009u));
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (16,A0),SR returns AM_OK");
    CHECK(cpu.pc == 0x00000104u, "pc advances by exactly 4");
    CHECK(cpu.sr == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0009u),
          "address = A0(0x300) + 16 = 0x310, sr = the full source word");
}

static void test_move_sr_ix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_ix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_ix_opcode(0u));
    am_memory_write16(&memory, 0x00000102u, 0x2004u); /* D2.L index, disp8=4 */
    am_memory_write16(&memory, 0x00000314u, (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x000Bu));
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (4,A0,D2.L),SR returns AM_OK");
    CHECK(cpu.pc == 0x00000104u, "pc advances by exactly 4");
    CHECK(cpu.sr == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x000Bu),
          "address = A0(0x300) + D2(0x10) + disp8(4) = 0x314, sr = the full source word");
}

static void test_move_sr_aw_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_aw_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_aw_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x0300u);
    am_memory_write16(&memory, 0x00000300u, (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x000Du));
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE ($300).W,SR returns AM_OK");
    CHECK(cpu.pc == 0x00000104u, "pc advances by exactly 4");
    CHECK(cpu.sr == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x000Du), "sr = the full source word");
}

static void test_move_sr_al_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_al_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_al_opcode());
    am_memory_write32(&memory, 0x00000102u, 0x00000300u);
    am_memory_write16(&memory, 0x00000300u, (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0011u));
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE ($00000300).L,SR returns AM_OK");
    CHECK(cpu.pc == 0x00000106u, "pc advances by exactly 6");
    CHECK(cpu.sr == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0011u), "sr = the full source word");
}

static void test_move_sr_pcdi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_pcdi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_pcdi_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x0010u); /* displacement, base = pc+2 = 0x102 */
    am_memory_write16(&memory, 0x00000112u, (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0013u));
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (16,PC),SR returns AM_OK");
    CHECK(cpu.sr == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0013u),
          "address = pc+2(0x102) + 16 = 0x112, sr = the full source word");
}

static void test_move_sr_pcix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_pcix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_pcix_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x2004u); /* D2.L index, disp8=4, base = pc+2 = 0x102 */
    am_memory_write16(&memory, 0x00000116u, (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0015u));
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (4,PC,D2.L),SR returns AM_OK");
    CHECK(cpu.sr == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0015u),
          "address = pc+2(0x102) + D2(0x10) + disp8(4) = 0x116, sr = the full source word");
}

static void test_move_sr_imm_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_imm_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_imm_opcode());
    am_memory_write16(&memory, 0x00000102u, (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0017u));
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE #imm,SR returns AM_OK");
    CHECK(cpu.pc == 0x00000104u, "pc advances by exactly 4");
    CHECK(cpu.sr == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0017u), "sr = the full immediate");
}

/* ===================== MOVE SR,<ea> (destination forms, R0286) ===================== */

static uint16_t move_sr_dest_dn_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_DN_MATCH | reg); }
static uint16_t move_sr_dest_ai_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_AI_MATCH | reg); }
static uint16_t move_sr_dest_pi_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_PI_MATCH | reg); }
static uint16_t move_sr_dest_pd_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_PD_MATCH | reg); }
static uint16_t move_sr_dest_di_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_DI_MATCH | reg); }
static uint16_t move_sr_dest_ix_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_IX_MATCH | reg); }
static uint16_t move_sr_dest_aw_opcode(void) { return (uint16_t)AM_CPU_OPCODE_MOVE_SR_DEST_AW_MATCH; }
static uint16_t move_sr_dest_al_opcode(void) { return (uint16_t)AM_CPU_OPCODE_MOVE_SR_DEST_AL_MATCH; }

/* ---- AI (full battery) ---- */

static void test_move_sr_dest_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_move_sr_dest_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_dest_ai_opcode(0u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = (uint16_t)(AM_CPU_SR_SUPERVISOR | AM_CPU_SR_TRACE | 0x0015u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE SR,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no extension words for (An)");
    am_memory_read16(&memory, 0x00000300u, &written);
    CHECK(written == (uint16_t)(AM_CPU_SR_SUPERVISOR | AM_CPU_SR_TRACE | 0x0015u),
          "*** the destination holds the FULL sr word - Trace and Supervisor included, not just "
          "the CCR bits");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_move_sr_dest_ai_is_unprivileged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_move_sr_dest_ai_is_unprivileged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_dest_ai_opcode(0u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = 0x0000u; /* Supervisor CLEAR */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** MOVE SR,(A0) with Supervisor clear still returns AM_OK and performs its own real "
          "effect - unlike MOVE <ea>,SR (this same file's own privileged reverse direction), this "
          "form is unprivileged on the base MC68000 and does NOT raise Privilege Violation");
    CHECK(cpu.pc == 0x00000102u, "pc advances normally, confirming the instruction executed, not a "
          "Privilege Violation entry");
    am_memory_read16(&memory, 0x00000300u, &written);
    CHECK(written == 0x0000u, "the destination correctly holds sr's own value");
}

static void test_move_sr_dest_ai_leaves_ccr_completely_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t original_sr;

    printf("test_move_sr_dest_ai_leaves_ccr_completely_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_dest_ai_opcode(0u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x001Fu); /* every CCR bit set */
    original_sr = cpu.sr;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.sr == original_sr, "*** sr itself is completely unaffected - MOVE SR,<ea> reads sr, "
          "it never writes back to it; Condition Codes are documented as \"Not affected\"");
}

static void test_move_sr_dest_ai_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_sr_dest_ai_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_dest_ai_opcode(0u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the write fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_move_sr_dest_ai_does_not_misdecode_clr_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_move_sr_dest_ai_does_not_misdecode_clr_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* CLR.B (An) (0x4210) - structurally adjacent to MOVE SR,(An)'s own 0x40D0 */
    am_memory_write16(&memory, 0x00000110u, AM_CPU_OPCODE_CLR_B_AI_MATCH);
    am_memory_write8(&memory, 0x00000300u, 0xFFu);
    cpu.pc = 0x00000110u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read16(&memory, 0x00000300u, &written);
    CHECK((written & 0xFF00u) == 0x0000u, "*** the CLR.B-shaped opcode still decodes to its OWN "
          "real effect (clears the byte at (A0)), unaffected by this Release's own new row - the "
          "two opcodes never collide");
}

static void test_move_sr_dest_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_sr_dest_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, move_sr_dest_ai_opcode(0u));
    am_memory_write16(&memory_b, 0x00000100u, move_sr_dest_ai_opcode(0u));
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;
    cpu_a.a[0] = 0x00000300u;
    cpu_b.a[0] = 0x00000300u;
    cpu_a.sr = (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x001Fu);
    cpu_b.sr = (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x001Fu);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed MOVE SR,(An) with identical starting state are byte-for-byte "
          "identical");
}

/* ---- Dn (its own dedicated upper-16-bits-preserved test) ---- */

static void test_move_sr_dest_dn_preserves_upper_16_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_dest_dn_preserves_upper_16_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_dest_dn_opcode(3u));
    cpu.pc = 0x00000100u;
    cpu.d[3] = 0xCAFEBEEFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0007u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE SR,D3 returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2");
    CHECK(cpu.d[3] == (0xCAFE0000u | (uint32_t)(AM_CPU_SR_SUPERVISOR | 0x0007u)),
          "*** the upper 16 bits of D3 (0xCAFE) are preserved exactly - only the low word is "
          "replaced with sr's own value");
}

/* ---- Remaining forms - one basic test each ---- */

static void test_move_sr_dest_pi_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_move_sr_dest_pi_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_dest_pi_opcode(0u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0003u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE SR,(A0)+ returns AM_OK");
    am_memory_read16(&memory, 0x00000300u, &written);
    CHECK(written == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0003u), "the destination holds sr's own value");
    CHECK(cpu.a[0] == 0x00000302u, "A0 IS postincremented by 2 (word size)");
}

static void test_move_sr_dest_pd_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_move_sr_dest_pd_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_dest_pd_opcode(0u));
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0005u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE SR,-(A0) returns AM_OK");
    am_memory_read16(&memory, 0x000002FEu, &written);
    CHECK(written == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0005u), "the destination holds sr's own value");
    CHECK(cpu.a[0] == 0x000002FEu, "A0 IS predecremented by 2 (word size) BEFORE the write");
}

static void test_move_sr_dest_di_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_move_sr_dest_di_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_dest_di_opcode(0u));
    am_memory_write16(&memory, 0x00000102u, 0x0010u); /* displacement */
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0009u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE SR,(16,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000104u, "pc advances by exactly 4");
    am_memory_read16(&memory, 0x00000310u, &written);
    CHECK(written == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0009u),
          "address = A0(0x300) + 16 = 0x310, destination holds sr's own value");
}

static void test_move_sr_dest_ix_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_move_sr_dest_ix_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_dest_ix_opcode(0u));
    am_memory_write16(&memory, 0x00000102u, 0x2004u); /* D2.L index, disp8=4 */
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;
    cpu.sr = (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x000Bu);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE SR,(4,A0,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000104u, "pc advances by exactly 4");
    am_memory_read16(&memory, 0x00000314u, &written);
    CHECK(written == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x000Bu),
          "address = A0(0x300) + D2(0x10) + disp8(4) = 0x314, destination holds sr's own value");
}

static void test_move_sr_dest_aw_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_move_sr_dest_aw_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_dest_aw_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x0300u);
    cpu.pc = 0x00000100u;
    cpu.sr = (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x000Du);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE SR,($300).W returns AM_OK");
    CHECK(cpu.pc == 0x00000104u, "pc advances by exactly 4");
    am_memory_read16(&memory, 0x00000300u, &written);
    CHECK(written == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x000Du), "the destination holds sr's own value");
}

static void test_move_sr_dest_al_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_move_sr_dest_al_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, move_sr_dest_al_opcode());
    am_memory_write32(&memory, 0x00000102u, 0x00000300u);
    cpu.pc = 0x00000100u;
    cpu.sr = (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0011u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE SR,($00000300).L returns AM_OK");
    CHECK(cpu.pc == 0x00000106u, "pc advances by exactly 6");
    am_memory_read16(&memory, 0x00000300u, &written);
    CHECK(written == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0011u), "the destination holds sr's own value");
}


/* ---------------------------------------------------------------- */
/* R0373: the status register's reserved bits are not storage.       */
/*                                                                   */
/* MC68000 User's Manual, Section 2: "Bits 5, 6, 7, 11, 12, and 14   */
/* are undefined and reserved for future expansion", and the M68000  */
/* Reference Manual says of MOVE from SR that "Unimplemented bits    */
/* are read as zeros".                                               */
/* ---------------------------------------------------------------- */

static void test_move_to_sr_drops_every_reserved_bit(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_to_sr_drops_every_reserved_bit\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* MOVE D0,SR with every bit set. Only T, S, I2-I0 and X N Z V C
     * exist, so $FFFF must land as $A71F. */
    am_memory_write16(&memory, 0x00000010u, AM_CPU_OPCODE_MOVE_SR_DN_MATCH);
    cpu.pc = 0x00000010u;
    cpu.sr = 0x2000u;              /* supervisor: MOVE to SR is privileged */
    cpu.d[0] = 0x0000FFFFu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE D0,SR executes");
    CHECK(cpu.sr == 0xA71Fu,
          "$FFFF landed as $A71F - bits 5, 6, 7, 11, 12 and 14 are not storage");
}

static void test_move_to_sr_keeps_every_implemented_bit(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_to_sr_keeps_every_implemented_bit\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, AM_CPU_OPCODE_MOVE_SR_DN_MATCH);
    cpu.pc = 0x00000010u;
    cpu.sr = 0x2000u;
    cpu.d[0] = 0x0000A71Fu;        /* exactly the implemented bits */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE D0,SR executes");
    CHECK(cpu.sr == 0xA71Fu,
          "the mask removes nothing that exists - T, S, the interrupt mask and all "
          "five condition codes survive");
}

static void test_move_to_sr_reproduces_the_upstream_hardware_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_to_sr_reproduces_the_upstream_hardware_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* The exact value from MicroCoreLabs/Projects issue #6, which reports
     * real 68000 hardware (a Philips CD-i) returning $271A where the MCL68
     * suite expects $275A. Bit 6 of $275A is reserved. */
    am_memory_write16(&memory, 0x00000010u, AM_CPU_OPCODE_MOVE_SR_DN_MATCH);
    cpu.pc = 0x00000010u;
    cpu.sr = 0x2000u;
    cpu.d[0] = 0x0000275Au;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE D0,SR executes");
    CHECK(cpu.sr == 0x0000271Au,
          "$275A reads back as $271A, matching the hardware measurement reported "
          "upstream - not the $275A the MCL68 suite asks for");
}

int main(void)
{
    printf("=== Aminds CPU Move SR verification (R0285: MOVE <ea>,SR) ===\n\n");

    test_move_to_sr_drops_every_reserved_bit();
    test_move_to_sr_keeps_every_implemented_bit();
    test_move_to_sr_reproduces_the_upstream_hardware_case();
    test_move_sr_ai_basic();
    test_move_sr_ai_touches_full_sr_not_just_ccr();
    test_move_sr_ai_can_demote_itself_out_of_supervisor_mode();
    test_move_sr_ai_read_failure_leaves_cpu_completely_unchanged();
    test_move_sr_ai_does_not_misdecode_ccr_shaped_opcode();
    test_move_sr_ai_raises_privilege_violation_when_supervisor_clear();
    test_move_sr_ai_is_deterministic_across_instances();

    test_move_sr_dn_basic();
    test_move_sr_an_basic();
    test_move_sr_pi_basic();
    test_move_sr_pd_basic();
    test_move_sr_di_basic();
    test_move_sr_ix_basic();
    test_move_sr_aw_basic();
    test_move_sr_al_basic();
    test_move_sr_pcdi_basic();
    test_move_sr_pcix_basic();
    test_move_sr_imm_basic();

    test_move_sr_dest_ai_basic();
    test_move_sr_dest_ai_is_unprivileged();
    test_move_sr_dest_ai_leaves_ccr_completely_unaffected();
    test_move_sr_dest_ai_write_failure_leaves_cpu_completely_unchanged();
    test_move_sr_dest_ai_does_not_misdecode_clr_shaped_opcode();
    test_move_sr_dest_ai_is_deterministic_across_instances();

    test_move_sr_dest_dn_preserves_upper_16_bits();
    test_move_sr_dest_pi_basic();
    test_move_sr_dest_pd_basic();
    test_move_sr_dest_di_basic();
    test_move_sr_dest_ix_basic();
    test_move_sr_dest_aw_basic();
    test_move_sr_dest_al_basic();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
