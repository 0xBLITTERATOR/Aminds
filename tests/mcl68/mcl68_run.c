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

/* The suite's REAL success terminator. Its own source says, above this
 * address: "* Loop here when all tests pass". Control reaches it by
 * `jmp ALL_DONE` at $56E, after the last `jsr op_*`. (The SIMHALT at
 * $45D2 is never reached; it sits past the jump.) A branch-to-self here
 * is therefore a pass, not an assertion failure - the one self-loop in
 * the whole binary that means success. */
#define MCL68_ALL_DONE 0x0000F000uL

/* --- THE FRONTIER -------------------------------------------------
 * Instructions executed before the suite's first surviving assertion
 * failure. Raise this whenever a release pushes the suite further;
 * never lower it.
 *
 *   R0369    334,880  ABCD (exhaustive): carry count exact, results not.
 *   R0370  1,611,724  ALL_DONE - the suite now runs to completion. This
 *                     is the terminal value: the frontier can no longer
 *                     advance, only regress, and a regression fails.
 * ------------------------------------------------------------------ */
#define MCL68_EXPECTED_MIN_STEPS 1611724uL


/* --- QUARANTINE ----------------------------------------------------
 * R0367's specification S-6, extended to MCL68 by R0369's S-5: MCL68
 * is not an Authorized Technical Ground Truth source. Where it is
 * demonstrably wrong, obeying it would mean breaking the CPU to please
 * a test - and leaving it unquarantined would be worse still, because
 * the suite stops at its first failure and every LATER finding would
 * be hidden behind one bad check.
 *
 * An entry may be added ONLY with a written justification that shows
 * the suite contradicts a higher authority. Each is stated below in
 * full. The runner prints every skip it performs, on every run.
 * ------------------------------------------------------------------ */
typedef struct {
    unsigned long address;
    const char *reason;
} mcl68_quarantine_t;

/*
 * R0402. An odd address, so no handler can legitimately occupy it -
 * purely a marker that vector 4 was taken. See the decode-gap check in
 * the step loop.
 */
#define MCL68_VECFOUR_SENTINEL 0x00BADD01u

static const mcl68_quarantine_t k_mcl68_quarantine[] = {
    /* The three cumulative accumulators of MCL68's exhaustive ABCD test
     * (23,716 iterations over operands $00..$99 counted in HEX, so the
     * inputs include $0A..$0F and every other non-decimal digit).
     *
     * Why these are quarantined rather than obeyed - R0370's Gate 0
     * record carries the full search:
     *
     *   1. On the DEFINED domain we are provably right. Over all 20,000
     *      valid-BCD operand triples our decimal correction reproduces
     *      plain decimal arithmetic exactly - the manual's own definition,
     *      Source(10) + Destination(10) + X.
     *   2. On the UNDEFINED domain we match hardware. The R0367 reference
     *      corpus agrees 2500/2500 on ABCD, and likewise on SBCD and NBCD.
     *   3. MCL68's three constants are not mutually consistent under ANY
     *      algorithm tried. Its expected carry count ($5AFC) is what a
     *      'clean decimal' rule produces, but that same rule produces
     *      $1C4E44 and $44 for the other two, where MCL68 expects
     *      $1C9A34 and $34. Five candidate rules were simulated over the
     *      exact loop; none reproduces all three. The constants therefore
     *      record Easy68K's behaviour on inputs the manual leaves
     *      undefined, and no correct CPU can satisfy them.
     *
     * The simulation used for (3) reproduces our own CPU's output exactly
     * ($5C0A / $1C45D4 / $D4), so it is faithful to the loop rather than
     * an approximation of it.
     */
    { 0x002D7EuL, "ABCD exhaustive test: cumulative carry count "
                  "(expects $5AFC; see the note above this table)" },
    { 0x002D86uL, "ABCD exhaustive test: cumulative register-form result sum "
                  "(expects $1C9A34)" },
    { 0x002D8EuL, "ABCD exhaustive test: cumulative memory-form result sum "
                  "(expects $34)" },

    /* The same exhaustive ABCD test repeated with X initially SET, and
     * its three trailing d3 re-checks. Same instruction, same 23,716
     * operand pairs, same root cause: the constants encode Easy68K's
     * result for non-decimal digits. Quarantined on the shared
     * justification above, not on a separate one. Only the three
     * cumulative checks of each block need listing: the suite's trailing
     * d3 re-checks pass on their own and are deliberately NOT listed,
     * because a quarantine entry that never fires is an accusation with
     * nothing behind it. */
    { 0x002DF8uL, "ABCD exhaustive test, X set: cumulative carry count" },
    { 0x002E00uL, "ABCD exhaustive test, X set: cumulative register-form sum" },
    { 0x002E08uL, "ABCD exhaustive test, X set: cumulative memory-form sum" },

    /* SBCD's exhaustive test, and a much SHARPER disagreement than
     * ABCD's - which is why only its carry counters are listed here and
     * its two result checks are left to pass or fail on their own.
     *
     * Our SBCD reproduces MCL68's expected cumulative RESULTS exactly:
     * $1C459E and $9E, both matched. Only its cumulative CARRY count
     * differs - $5D18 against an expected $5C0A, i.e. the C flag differs
     * on 270 of 23,716 invalid-BCD operand pairs. Our C rule is the one
     * the R0367 corpus reports on 1230/1230 SBCD cases; MCL68's is what
     * the old clean-decimal rule produced. Two oracles disagree about a
     * flag on inputs the manual leaves undefined, and this project
     * follows the hardware-derived one. */
    { 0x002E94uL, "SBCD exhaustive test: cumulative carry count only "
                  "(expects $5C0A; our results match MCL68 exactly, only C differs)" },
    { 0x002F0EuL, "SBCD exhaustive test, X set: cumulative carry count only" },

    /* R0373 - MCL68's eight MOVE-from-SR checks.
     *
     * Each writes a status register value carrying RESERVED bits, reads
     * it back, and requires it to come back unchanged. For example, at
     * $2394: `move #$275A,SR` then `move SR,d0` then `cmpi.w #$275A,d0`
     * - and $275A has bit 6 set.
     *
     * The MC68000 User's Manual, Section 2: "Bits 5, 6, 7, 11, 12, and
     * 14 are undefined and reserved for future expansion", and the
     * M68000 Reference Manual states of MOVE from SR that "Unimplemented
     * bits are read as zeros". A test that requires them retained is
     * asserting behaviour the Authorized source declares undefined, and
     * asserting it the wrong way round.
     *
     * This is not our conclusion alone. It is a KNOWN, OPEN defect in
     * MCL68 itself, reported upstream by Stovent in 2021 as
     * MicroCoreLabs/Projects issue #6 ("M68k - wrong MOVE from SR
     * test"), which names this exact test, says it should expect $271A
     * rather than $275A, and reports confirming it on real 68000
     * hardware (a Philips CD-i). Our model produces $271A.
     *
     * The R0367 corpus agrees, unanimously, across nine SR-writing
     * families at 2500/2500 each. */
    { 0x00239EuL, "MOVE from SR to Dn: expects reserved SR bits retained (upstream issue #6)" },
    { 0x0023B0uL, "MOVE from SR to (An): same" },
    { 0x0023C8uL, "MOVE from SR to (An)+: same" },
    { 0x0023E0uL, "MOVE from SR to -(An): same" },
    { 0x0023F6uL, "MOVE from SR to d(An): same" },
    { 0x00240EuL, "MOVE from SR to d(An,Xn): same" },
    { 0x00241EuL, "MOVE from SR to (xxx).W: same" },
    { 0x002432uL, "MOVE from SR to (xxx).L: same" },
};

#define MCL68_QUARANTINE_COUNT \
    ((unsigned)(sizeof k_mcl68_quarantine / sizeof k_mcl68_quarantine[0]))

static const char *quarantined_reason(unsigned long address)
{
    unsigned i;
    for (i = 0; i < MCL68_QUARANTINE_COUNT; i++) {
        if (k_mcl68_quarantine[i].address == address) {
            return k_mcl68_quarantine[i].reason;
        }
    }
    return NULL;
}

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
    unsigned quarantined = 0;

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
    /* R0402: vector 4's slot, so a decode gap lands somewhere this
     * runner recognises instead of wandering into the image. */
    vecmem_write8(0x10u, (uint8_t)(MCL68_VECFOUR_SENTINEL >> 24));
    vecmem_write8(0x11u, (uint8_t)(MCL68_VECFOUR_SENTINEL >> 16));
    vecmem_write8(0x12u, (uint8_t)(MCL68_VECFOUR_SENTINEL >> 8));
    vecmem_write8(0x13u, (uint8_t)MCL68_VECFOUR_SENTINEL);
    m->cpu.sr = 0x2700u; /* supervisor, interrupts masked - the suite's own reset state */
    printf("  booted at pc=0x%06lX ssp=0x%06lX\n\n",
           (unsigned long)m->cpu.pc, (unsigned long)m->cpu.ssp);

    for (;;) {
        am_status_t status;

        opcode = (uint16_t)(((uint16_t)vecmem_read8(m->cpu.pc) << 8)
                            | vecmem_read8(m->cpu.pc + 1u));
        if (opcode == MCL68_HALT) {
            /* R0457: NOT a pass. The suite's only SIMHALT sits past the
             * `jmp ALL_DONE` and is never reached (see MCL68_ALL_DONE);
             * control arriving at a $FFFF word means it left the program.
             * From R0425 to R0457 this branch reported "the ENTIRE suite
             * passed" after 1,351 instructions: every opcode read came
             * from the model's map instead of the image (vecmem.c), the
             * CPU slid through ORI.B, and landed on a $FFFF word inside
             * the image at $191C. Success is ALL_DONE and the frontier,
             * nothing else. */
            printf("  [FAIL] a $FFFF word (SIMHALT) was reached at pc=0x%06lX after %lu "
                   "instructions - the suite never reaches its SIMHALT; control left the "
                   "program (the recorded frontier is %lu)\n",
                   (unsigned long)m->cpu.pc, steps, MCL68_EXPECTED_MIN_STEPS);
            printf("\n=== RESULT: 1 CHECK(S) FAILED ===\n");
            return 1;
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
        /*
         * R0402 - THE DECODE-GAP DIAGNOSTIC, rebuilt.
         *
         * It used to be the branch above: an undecoded opcode returned
         * a non-AM_OK status and this loop stopped with the opcode and
         * its address in one line. ADR-0021 makes every opcode execute,
         * so that branch can no longer fire for a decode gap - and
         * without a replacement, a gap would have sent the machine into
         * whatever this image holds at vector 4 and left the two-billion
         * step cap as the only backstop. A one-line located diagnostic
         * would have become a very long wander.
         *
         * MCL68 is a real 68000 program and executes only legal
         * encodings, so ANY Illegal Instruction entry is a decode gap.
         * Vector 4 is seeded with a sentinel before the run; landing on
         * it is the test.
         */
        if (m->cpu.pc == MCL68_VECFOUR_SENTINEL) {
            printf("  *** DECODE GAP: opcode 0x%04X at pc=0x%06lX took Illegal\n"
                   "      Instruction. MCL68 executes only legal encodings, so\n"
                   "      this opcode has no dispatch row and should have one.\n",
                   (unsigned)opcode, (unsigned long)prev_pc);
            failed = 1;
            break;
        }
        if (m->cpu.stopped) {
            printf("  the suite STOPped at pc=0x%06lX\n", (unsigned long)m->cpu.pc);
            failed = 1;
            break;
        }
        if (m->cpu.pc == prev_pc && (unsigned long)prev_pc == MCL68_ALL_DONE) {
            printf("  ALL_DONE reached after %lu instructions\n", steps);
            if (quarantined != 0u) {
                printf("\n  %u quarantined check(s) were stepped over on the way -\n"
                       "  see the reasons printed above.\n", quarantined);
            }
            printf("\n  [PASS] *** the MCL68 suite ran to completion: 58 opcode\n"
                   "         families, every assertion but the %u quarantined ones ***\n",
                   quarantined);
            printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
            return 0;
        }
        if (m->cpu.pc == prev_pc) {
            const char *why = quarantined_reason((unsigned long)prev_pc);
            if (why != NULL) {
                /* Step over the two-byte branch-to-self and carry on, so
                 * that one bad check does not hide every later finding. */
                printf("  QUARANTINED, stepped over: %s (pc=0x%06lX)\n",
                       site_label((unsigned long)prev_pc),
                       (unsigned long)prev_pc);
                printf("      %s\n", why);
                quarantined++;
                m->cpu.pc = prev_pc + 2u;
                continue;
            }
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
    if (quarantined != 0u) {
        printf("\n  %u quarantined check(s) were stepped over - see the reasons above\n",
               quarantined);
    }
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
