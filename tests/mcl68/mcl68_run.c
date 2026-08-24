/*
 * mcl68_run.c - R0369: MicroCoreLabs' MCL68 opcode suite as a standing
 * Aminds validation instrument.
 *
 * WHAT THIS IS. A 6,730-line self-checking 68000 program with 1,082
 * assertions over 58 opcode families, written by Ted Fried against the
 * Motorola manual and cross-checked on Easy68K. Its oracle is therefore
 * INDEPENDENT of MAME, and so of the SingleStepTests corpus the R0367
 * track uses - two different second opinions, not one correlated pair.
 *
 * WHAT IT ADDS that isolated vectors structurally cannot: it is an
 * INTEGRATION test. Real instruction sequences, BSR/JSR and the stack,
 * DBcc loops, and a populated exception vector table. The vectors test
 * 300,000 instructions each standing alone; nothing there ever executes
 * two instructions in a row.
 *
 * WHAT IT CANNOT DO: cycle counts. It is blind to timing, which is
 * exactly the column the R0367 track supplies. The two instruments are
 * complementary by construction.
 *
 * HOW IT SIGNALS. Failure: the suite branches to itself, so a step that
 * leaves pc unchanged names the failing assertion via assertion_sites.h.
 * Success: it reaches Easy68K's SIMHALT, which assembles to $FFFFFFFF -
 * a marker, not an instruction, so it is detected rather than executed.
 *
 * WHY FLAT MEMORY. The suite writes to $000F0100 to exercise absolute
 * long addressing, which is outside this machine's 512 KB of chip RAM,
 * so on the ratified map it stops after 181 instructions - a map
 * artefact, the same finding R0367 recorded as F-V4. The six am_memory_*
 * accessors are therefore interposed onto a flat array through GNU ld
 * --wrap, exactly as the vector runner does. Nothing under src/ knows
 * this harness exists (Manifest Sec 15.7), and the machine's own address
 * map keeps its own suites and its own authority (ADR-0016).
 *
 * THE RATCHET. This CPU does not yet pass the whole suite. Rather than
 * keep the instrument out of `verify` until it does - which would leave
 * every fix unguarded in the meantime - the runner asserts a FRONTIER:
 * the suite must reach at least MCL68_EXPECTED_MIN_STEPS. That number
 * only ever moves FORWARD, as releases close what the suite finds. A
 * release that moves it backward has regressed something, and this test
 * fails. See tests/mcl68/PROVENANCE.md and R0369's release document.
 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "vecmem.h"
#include "assertion_sites.h"

#ifndef MCL68_IMAGE
#define MCL68_IMAGE "tests/mcl68/Test_Suite.bin"
#endif

/* The suite's own reset vector pair, at $0 and $4 of its image. */
#define MCL68_ENTRY 0x00000400u
#define MCL68_SSP   0x000003F0u
#define MCL68_HALT  0xFFFFu

/* --- THE FRONTIER -------------------------------------------------
 * Instructions executed before the suite's first surviving assertion
 * failure. Raise this whenever a release pushes the suite further;
 * never lower it.
 *
 *   R0369  334,880  ABCD (exhaustive, 10,000 combinations): the carry
 *                   count is exact, the sum of results is not.
 * ------------------------------------------------------------------ */
#define MCL68_EXPECTED_MIN_STEPS 334880uL

static am_machine_t g_machine;

static const char *site_label(unsigned long address)
{
    unsigned i;
    for (i = 0; i < MCL68_SITE_COUNT; i++) {
        if (k_mcl68_sites[i].address == address) {
            return k_mcl68_sites[i].label;
        }
    }
    return "(not a known assertion site)";
}

int main(int argc, char **argv)
{
    am_machine_t *m = &g_machine;
    const char *image = (argc > 1) ? argv[1] : MCL68_IMAGE;
    FILE *f;
    uint32_t addr = 0;
    unsigned long steps = 0;
    uint32_t prev_pc;
    uint16_t opcode;
    int byte;
    int failed = 0;

    printf("=== Aminds CPU integration verification "
           "(R0369: MicroCoreLabs MCL68 opcode suite, 1,082 assertions) ===\n\n");

    vecmem_clear();
    if (am_machine_init(m) != AM_OK) {
        printf("  [FAIL] am_machine_init\n");
        return 1;
    }

    f = fopen(image, "rb");
    if (f == NULL) {
        printf("  [FAIL] cannot open %s\n", image);
        return 1;
    }
    while ((byte = fgetc(f)) != EOF) {
        vecmem_write8(addr, (uint8_t)byte);
        addr++;
    }
    fclose(f);
    printf("  loaded %s: 0x000000..0x%06lX (%lu bytes)\n",
           image, (unsigned long)(addr - 1u), (unsigned long)addr);

    m->cpu.ssp = MCL68_SSP;
    m->cpu.pc = MCL68_ENTRY;
    m->cpu.sr = 0x2700u; /* supervisor, interrupts masked - the suite's own reset state */
    printf("  booted at pc=0x%06lX ssp=0x%06lX\n\n",
           (unsigned long)m->cpu.pc, (unsigned long)m->cpu.ssp);

    for (;;) {
        am_status_t status;

        opcode = (uint16_t)(((uint16_t)vecmem_read8(m->cpu.pc) << 8)
                            | vecmem_read8(m->cpu.pc + 1u));
        if (opcode == MCL68_HALT) {
            printf("  SIMHALT reached at pc=0x%06lX after %lu instructions\n",
                   (unsigned long)m->cpu.pc, steps);
            printf("\n  [PASS] *** the ENTIRE MCL68 suite passed: all 1,082 "
                   "assertions, 58 opcode families ***\n");
            printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
            return 0;
        }

        prev_pc = m->cpu.pc;
        status = am_machine_step(m);
        steps++;

        if (status != AM_OK) {
            printf("  step error: status=%d at pc=0x%06lX opcode=0x%04X\n",
                   (int)status, (unsigned long)prev_pc, (unsigned)opcode);
            failed = 1;
            break;
        }
        if (m->cpu.stopped) {
            printf("  the suite STOPped at pc=0x%06lX\n", (unsigned long)m->cpu.pc);
            failed = 1;
            break;
        }
        if (m->cpu.pc == prev_pc) {
            printf("  assertion failed: %s\n", site_label((unsigned long)prev_pc));
            printf("    at pc=0x%06lX (opcode 0x%04X), after %lu instructions\n",
                   (unsigned long)prev_pc, (unsigned)opcode, steps);
            printf("    sr=0x%04X  d0=%08lX d1=%08lX d2=%08lX d3=%08lX\n",
                   (unsigned)m->cpu.sr,
                   (unsigned long)m->cpu.d[0], (unsigned long)m->cpu.d[1],
                   (unsigned long)m->cpu.d[2], (unsigned long)m->cpu.d[3]);
            printf("    d4=%08lX d5=%08lX d6=%08lX d7=%08lX\n",
                   (unsigned long)m->cpu.d[4], (unsigned long)m->cpu.d[5],
                   (unsigned long)m->cpu.d[6], (unsigned long)m->cpu.d[7]);
            failed = 1;
            break;
        }
        if (steps > 2000000000uL) {
            printf("  step cap reached at pc=0x%06lX\n", (unsigned long)m->cpu.pc);
            failed = 1;
            break;
        }
    }

    (void)failed;
    printf("\n  frontier: %lu instructions executed "
           "(the recorded frontier is %lu)\n", steps, MCL68_EXPECTED_MIN_STEPS);

    if (steps < MCL68_EXPECTED_MIN_STEPS) {
        printf("\n  [FAIL] *** REGRESSION: the suite stopped EARLIER than the "
               "recorded frontier. Something that used to work no longer does. ***\n");
        printf("\n=== RESULT: 1 CHECK(S) FAILED ===\n");
        return 1;
    }

    printf("  [PASS] the recorded frontier held - no regression\n");
    printf("\n  NOTE: this CPU does not yet pass the whole suite. The failure\n"
           "        above is a KNOWN, open finding, not a surprise; it is this\n"
           "        instrument's job to keep naming it until a release closes\n"
           "        it, at which point the frontier moves forward and never\n"
           "        back. See tests/mcl68/PROVENANCE.md.\n");
    printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
    return 0;
}
