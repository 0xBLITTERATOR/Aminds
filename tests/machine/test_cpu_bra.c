/*
 * test_cpu_bra.c
 *
 * Host-Side Automated Validation for BRA (R0020 - CPU Program
 * Control). New file, new mnemonic, new instruction family (the
 * milestone's first Program Control instruction) - one file per
 * mnemonic, matching every prior test_cpu_*.c file's own convention.
 * Same tiny dependency-free [PASS]/[FAIL] style. NULL/uninitialized-
 * argument handling is opcode-independent and already fully covered
 * by test_cpu_instruction_cycle.c - not duplicated here.
 *
 * BRA is the first instruction whose new pc is a COMPUTED branch
 * target (base + signed displacement) rather than pc plus a fixed
 * constant, and the first whose own handler can itself fail (a
 * word-extension read past the end of memory) after the opcode fetch
 * already succeeded - see
 * releases/R0020_CPU_Program_Control_Bra/specs/bra_semantics.md.
 *
 * R0021 note: this file's own two misdecode-regression tests
 * (test_bra_does_not_misdecode_bcc_lowest_shaped_opcode,
 * ..._highest_shaped_opcode) were UPDATED (not deleted) that Release:
 * their opcodes (0x6200, 0x6F00) were this file's own "not yet
 * implemented" misdecode-regression opcodes, predicted by this file's
 * own comments to become real once the fourteen conditional Bcc
 * mnemonics existed - now BHI's and BLE's own real opcodes. Same
 * planned-correction category R0013/R0014/R0015/R0018 each
 * established: same test names, same constant names, new assertions
 * proving the real effect. See
 * releases/R0021_CPU_Program_Control_Bcc/specs/bcc_semantics.md.
 *
 * R0022 note: same treatment for test_bra_does_not_misdecode_bsr_shaped_opcode
 * - OPCODE_BSR_SHAPE (0x6100) is BSR's own real opcode now. See
 * releases/R0022_CPU_Program_Control_Bsr_Rts/specs/bsr_rts_semantics.md.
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

/* BSR-shaped opcode (top byte 0x61, cccc=0001=F's slot): 0x6100. R0020
 * predicted this would need correcting once BSR was implemented -
 * this is now BSR's own real opcode (word-extension form, disp byte
 * 0x00). A different mnemonic (Branch to Subroutine, pushes a return
 * address) living at a structurally different top byte than BRA - the
 * corrected test below confirms it is decoded as BSR's own real
 * effect, not misdecoded as BRA (R0022). */
#define OPCODE_BSR_SHAPE ((uint16_t)0x6100u)

/* Lowest Bcc-shaped opcode (top byte 0x62, cccc=0010=HI): 0x6200. R0020
 * predicted this would need correcting once the fourteen real
 * conditional branches were implemented (R0021) - this is BHI's own
 * real opcode (disp byte 0x00, word-extension form) now. With a fresh
 * am_cpu_init'd cpu (sr=0, so C=0 and Z=0) and a fresh am_memory_init'd
 * memory (extension word defaults to 0x0000), BHI's condition
 * (!C && !Z) holds and its displacement is 0 - the branch is taken to
 * exactly base (no net displacement). Must not be misdecoded as BRA
 * (which would also compute the same target here, since BRA's own
 * disp_byte=0x00 form reads the same zero-valued extension word - the
 * two are only distinguishable by testing a NON-zero-flag state,
 * which test_cpu_bcc.c's own truth tables do exhaustively; this test's
 * job is only to confirm 0x6200 dispatches to a real handler at all,
 * not specifically which one). */
#define OPCODE_BCC_LOWEST_SHAPE ((uint16_t)0x6200u)

/* Highest Bcc-shaped opcode (top byte 0x6F, cccc=1111=LE): 0x6F00. Same
 * R0020-predicted correction as OPCODE_BCC_LOWEST_SHAPE above - this
 * is BLE's own real opcode now. With sr=0 (Z=0, N=0, V=0), BLE's
 * condition (Z || (N!=V)) is false - the branch is NOT taken, so pc
 * advances past the full word-extension-form instruction (base+2). */
#define OPCODE_BCC_HIGHEST_SHAPE ((uint16_t)0x6F00u)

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

static uint16_t bra_opcode(uint8_t disp_byte)
{
    return (uint16_t)(AM_CPU_OPCODE_BRA_MATCH | disp_byte);
}

static void test_bra_forward_byte_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bra_forward_byte_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, bra_opcode(0x10u)); /* disp = +16 */
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BRA (forward byte) returns AM_OK");
    CHECK(cpu.pc == 0x00000022u,
          "pc = base(0x12) + 16 = 0x22, NOT opcode_addr + 2 the way every prior instruction advanced");
}

static void test_bra_backward_byte_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bra_backward_byte_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, bra_opcode(0xF0u)); /* disp = -16 */
    cpu.pc = 0x00000100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x000000F2u, "pc = base(0x102) + (-16) = 0xF2: negative byte displacements go backward");
}

static void test_bra_max_positive_byte_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bra_max_positive_byte_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, bra_opcode(0x7Fu)); /* disp = +127, max byte value */
    cpu.pc = 0x00000010u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000091u, "pc = base(0x12) + 127 = 0x91: the largest legal byte-form displacement");
}

static void test_bra_max_negative_byte_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bra_max_negative_byte_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, bra_opcode(0x80u)); /* disp = -128, most negative byte value */
    cpu.pc = 0x00000100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000082u, "pc = base(0x102) + (-128) = 0x82: the most negative legal byte-form displacement");
}

static void test_bra_zero_byte_triggers_word_extension(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bra_zero_byte_triggers_word_extension\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, bra_opcode(0x00u)); /* disp byte = 0x00: word-extension marker */
    am_memory_write16(&memory, 0x00000022u, 0x0010u);           /* extension word: +16 */
    cpu.pc = 0x00000020u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000032u,
          "pc = base(0x22) + 16 = 0x32 (from the EXTENSION WORD), not base + 0 = 0x22 - "
          "a 0x00 displacement byte is never itself a literal zero displacement");
}

static void test_bra_forward_word_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bra_forward_word_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, bra_opcode(0x00u));
    am_memory_write16(&memory, 0x00000042u, 0x0100u); /* extension word: +256, beyond any byte-form range */
    cpu.pc = 0x00000040u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000142u, "pc = base(0x42) + 256 = 0x142: a displacement no byte form could reach");
}

static void test_bra_backward_word_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bra_backward_word_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, bra_opcode(0x00u));
    am_memory_write16(&memory, 0x00000202u, 0xFF00u); /* extension word: -256 */
    cpu.pc = 0x00000200u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000102u, "pc = base(0x202) + (-256) = 0x102");
}

static void test_bra_max_positive_word_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bra_max_positive_word_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, bra_opcode(0x00u));
    am_memory_write16(&memory, 0x00000012u, 0x7FFFu); /* extension word: +32767, max word value */
    cpu.pc = 0x00000010u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00008011u, "pc = base(0x12) + 32767 = 0x8011: the largest legal word-form displacement");
}

static void test_bra_max_negative_word_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bra_max_negative_word_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, bra_opcode(0x00u));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* extension word: -32768, most negative word value */
    cpu.pc = 0x00000010u;

    am_cpu_execute_instruction(&cpu, &memory);

    /* base(0x12) + (-32768) underflows uint32_t and wraps, exactly as
     * real 32-bit modular address arithmetic would - this is correct
     * behavior, not a bug: 0x12 - 0x8000 = -32750, which as a uint32_t
     * is 0x100000000 - 32750 = 0xFFFF8012. A small starting pc close
     * to zero kept this opcode placeable back when the interim 1 KB
     * store was the whole of memory, while also reaching the most
     * negative legal word displacement, so the wraparound itself is
     * the point of this test, not an artifact to avoid. */
    CHECK(cpu.pc == 0xFFFF8012u,
          "pc = base(0x12) + (-32768) wraps to 0xFFFF8012 - real 32-bit modular arithmetic, "
          "the same wraparound a physical 68000's own address bus would produce");
}

static void test_bra_word_extension_read_failure_leaves_cpu_untouched(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_bra_word_extension_read_failure_leaves_cpu_untouched\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Opcode word at 0x3FE - under the retired interim store its own
     * extension word (0x400) was out of range; since R0355 that failure
     * is injected below (ADR-0016). This is the FIRST handler in the
     * project that can itself fail after the opcode fetch already
     * succeeded. */
    am_memory_write16(&memory, 0x000003FEu, bra_opcode(0x00u));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "reading the extension word fails at the injected fault (R0355) with AM_ERROR_INVALID_ARGUMENT");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc was NOT partially updated before the failed read");
    memfault_reset();
}

static void test_bra_does_not_modify_any_data_or_address_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bra_does_not_modify_any_data_or_address_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, bra_opcode(0x10u));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged - BRA touches only pc");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
    CHECK(cpu.pc == 0x00000022u, "pc DOES change, to the computed branch target");
}

static void test_bra_does_not_modify_sr_at_all(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t poisoned_sr;

    printf("test_bra_does_not_modify_sr_at_all\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, bra_opcode(0x10u));
    cpu.pc = 0x00000010u;
    poisoned_sr = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK
                              | AM_CPU_SR_X | AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C);
    cpu.sr = poisoned_sr;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.sr == poisoned_sr,
          "sr is BYTE-IDENTICAL before and after - unlike every prior data-processing instruction, "
          "which recomputes at least N/Z, BRA reads and writes no condition code bit whatsoever");
}

static void test_bra_does_not_misdecode_bsr_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed_value = 0;

    printf("test_bra_does_not_misdecode_bsr_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_BSR_SHAPE);
    cpu.pc = 0x00000010u;
    cpu.usp = 0x00000100u; /* valid stack address; sr=0 (user mode) selects usp as A7 */

    /* R0022 correction: 0x6100 is BSR's own real opcode now, not a
     * rejected shape - confirmed from BRA's own test file too, not
     * just test_cpu_bsr_rts.c's own dedicated suite. Word-extension
     * form (disp byte 0x00): base=0x12, zero-valued extension word
     * gives a zero branch displacement (target=0x12) and a return
     * address of base+2=0x14, pushed at usp-4=0xFC. */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "0x6100 is BSR's own real opcode (word-extension form), not rejected");
    CHECK(cpu.pc == 0x00000012u, "pc = base(0x12) + 0 = 0x12: BSR's own branch target, not BRA's usual +2 skip");
    CHECK(cpu.usp == 0x000000FCu, "usp decremented by 4 (0x100 -> 0xFC): BSR pushed onto the user stack");
    am_memory_read32(&memory, 0x000000FCu, &pushed_value);
    CHECK(pushed_value == 0x00000014u, "the pushed return address is base+2=0x14 (the word-extension form's own full length)");
}

static void test_bra_does_not_misdecode_bcc_lowest_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bra_does_not_misdecode_bcc_lowest_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, OPCODE_BCC_LOWEST_SHAPE);
    cpu.pc = 0x00000020u; /* sr=0 (C=0,Z=0): BHI's condition holds */

    /* R0021 correction: 0x6200 is BHI's own real opcode now, not a
     * rejected shape - confirmed from BRA's own test file too, not
     * just test_cpu_bcc.c's own exhaustive truth table. */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "0x6200 is BHI Dn,Dn's own real opcode (word-extension form), not rejected");
    CHECK(cpu.pc == 0x00000022u,
          "with sr=0, BHI's condition (!C && !Z) holds and the zero-valued extension word "
          "gives a zero displacement: pc = base(0x22) + 0 = 0x22");
}

static void test_bra_does_not_misdecode_bcc_highest_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bra_does_not_misdecode_bcc_highest_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, OPCODE_BCC_HIGHEST_SHAPE);
    cpu.pc = 0x00000030u; /* sr=0 (Z=0,N=0,V=0): BLE's condition does not hold */

    /* R0021 correction: 0x6F00 is BLE's own real opcode now. */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "0x6F00 is BLE Dn,Dn's own real opcode (word-extension form), not rejected");
    CHECK(cpu.pc == 0x00000034u,
          "with sr=0, BLE's condition (Z || N!=V) does not hold: pc = base(0x32) + 2 = 0x34, "
          "skipping the full word-extension-form instruction rather than branching");
}

static void test_bra_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_bra_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, bra_opcode(0x20u));
    am_memory_write16(&memory_b, 0x00000010u, bra_opcode(0x20u));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed BRA with identical starting state are byte-for-byte identical");
}

static void test_bra_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;
    /* A chain of 4 BRA instructions, each jumping forward by disp=0x08
     * (so each instruction is exactly 2+8=10 bytes after the previous
     * one): 0x10 -> 0x1A -> 0x24 -> 0x2E -> 0x38. */
    static const uint32_t addresses[4] = { 0x00000010u, 0x0000001Au, 0x00000024u, 0x0000002Eu };

    printf("test_bra_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write16(&memory_a, addresses[i], bra_opcode(0x08u));
        am_memory_write16(&memory_b, addresses[i], bra_opcode(0x08u));
    }
    cpu_a.pc = addresses[0];
    cpu_b.pc = addresses[0];

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000038u, "pc reaches the fourth hop's own target after 4 chained BRA executions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same 4-instruction BRA chain twice is reproducible");
}

int main(void)
{
    printf("=== Aminds CPU Program Control verification (R0020: BRA) ===\n\n");

    test_bra_forward_byte_displacement();
    test_bra_backward_byte_displacement();
    test_bra_max_positive_byte_displacement();
    test_bra_max_negative_byte_displacement();
    test_bra_zero_byte_triggers_word_extension();
    test_bra_forward_word_displacement();
    test_bra_backward_word_displacement();
    test_bra_max_positive_word_displacement();
    test_bra_max_negative_word_displacement();
    test_bra_word_extension_read_failure_leaves_cpu_untouched();
    test_bra_does_not_modify_any_data_or_address_register();
    test_bra_does_not_modify_sr_at_all();
    test_bra_does_not_misdecode_bsr_shaped_opcode();
    test_bra_does_not_misdecode_bcc_lowest_shaped_opcode();
    test_bra_does_not_misdecode_bcc_highest_shaped_opcode();
    test_bra_is_deterministic_across_instances();
    test_bra_repeated_n_times_is_reproducible();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
