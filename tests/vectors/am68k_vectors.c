/*
 * am68k_vectors.c - R0367's reference-vector runner.
 *
 * Compares this CPU against SingleStepTests/m68000 - test vectors
 * generated from MAME's microcoded 68000 core. It is the project's
 * first check against a SECOND IMPLEMENTATION rather than against the
 * manual or against itself.
 *
 * A DISAGREEMENT IS A QUESTION, NOT A VERDICT (Manifest Sec 6.4). The
 * corpus is another emulator's opinion; its own README says so. Every
 * divergence this runner reports must be investigated against the
 * Authorized Technical Ground Truth before anything is changed here.
 *
 * Input: a flattened case stream on stdin (one case per line), produced
 * by tools/vecflat.py from the decoded JSON. The vectors themselves are
 * ~138 MB and are NOT committed - they are fetched on demand.
 *
 * Reported per mnemonic, and never silently aggregated away:
 *   registers  d0-d7, a0-a6, usp, ssp        - directly comparable
 *   sr         every flag                     - directly comparable
 *   pc         with the -4 prefetch offset    - see H-V1
 *   memory     every byte the case names      - directly comparable
 *   cycles     published n vs the vector's `length`
 *
 * Not compared, with reasons in the Gate 0 research record: prefetch
 * pipeline state (Aminds has none - S-1) and the bus transaction
 * stream (same cause).
 */
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
#include "vecmem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * R0387. Was 64, which is smaller than the largest case this corpus
 * actually contains: MOVEM.l reaches 70 initial RAM entries. Those
 * five cases hit the `ram_n > MAX_RAM` guard below and were skipped -
 * SILENTLY, which is the real defect. A skipped case leaves the
 * denominator, so every percentage this runner has ever printed for
 * MOVEM.l was computed over 2495 cases while claiming the family.
 * R0378 raised the same constant in the frame instrument
 * (am68k_frames.c) and did not raise it here; this closes that.
 * 256 is chosen with the same headroom the frame instrument uses.
 */
/*
 * R0402. An address no MC68000 handler can legitimately occupy - it is
 * odd, so entering it would itself raise an Address Error - used purely
 * as a marker that vector 4 was taken. Seeded AFTER the case's own RAM,
 * so a case that happens to define vector 4 does not mask the check.
 */
#define VECFOUR_SENTINEL 0x00BADD01u

#define MAX_RAM 256

struct tally {
    long cases;
    long unparsed; /* R0387 - see MAX_RAM */
    long decode_gap; /* R0402 - an Illegal Instruction entry on a legal encoding */
    /* R0389 - the cycles column, told apart by KIND instead of lumped.
     * A tabulated MAXIMUM is not a prediction of the cycle count, so
     * comparing it for equality reports a disclosed figure as a
     * defect; it is checked against its BOUND instead. */
    long cyc_exact_agree;
    long cyc_exact_differ;
    long cyc_max_within;    /* MAXIMUM published, corpus <= it: consistent */
    long cyc_max_exceeded;  /* MAXIMUM published, corpus ABOVE it: a real defect */
    long cyc_convention;    /* CONVENTION (entry cost): not comparable */
    long cyc_unavailable;   /* no timing data attached to this form yet */
    long cyc_quarantined;   /* R0392 - the ORACLE is disclosed-wrong here */
    long executed;
    long regs;
    long sr;
    long pc;
    long memory;
    long cycles;
    long all;
    long not_implemented;
    long trapped;        /* our model took an exception during the case */
    long trapped_agreed;
};

static am_cpu_t g_cpu;
static am_memory_t g_memory;   /* never actually consulted: every access is wrapped */

/*
 * R0392 - THE ORACLE QUARANTINE REGISTER.
 *
 * Every entry here says: "this corpus's own authors state their figure
 * is wrong for this form, so comparing against it measures their bug,
 * not ours." It is the mirror image of this project's own quarantines,
 * which disclose OUR gaps.
 *
 * The discipline is R0370's, unchanged and deliberately strict: an
 * entry carries a written justification, the register PRINTS EVERY RUN
 * including hit counts, and an entry that never fires must be removed
 * rather than left standing as decoration.
 *
 * Applied here, that rule also decided what NOT to add. The corpus
 * README disclaims two mnemonics - "all of the tests except TAS and
 * TRAPV are verified as good" - but TRAPV measures 2500/2500 on all
 * five dimensions, so an entry for it would never fire and is not
 * written.
 *
 * Only TAS's MEMORY forms are listed. TAS Dn agrees 392/392, and the
 * README's disclaimer is specifically about read-modify-write timing,
 * which a register destination does not perform. Quarantining the Dn
 * form would hide a real agreement.
 *
 * The encodings are the model's own AM_CPU_OPCODE_TAS_* rows, one per
 * form, so a reader can check the register against the dispatch table
 * line by line instead of decoding a clever mask.
 */
static const char *const k_tas_reason =
    "the corpus's own README: TAS \"does not model the 5-cycle "
    "read-modify-write timing\", and TAS is one of only two mnemonics "
    "its STATUS line does not verify as good. Table 8-6 gives TAS Byte "
    "Memory as 14(2/1)+, which this model publishes; the divergence is "
    "a uniform +4 in every memory mode and nowhere else";

static struct {
    unsigned mask;
    unsigned match;
    const char *form;
    long hits;
} g_cycle_quarantine[] = {
    { 0xFFF8u, 0x4AD0u, "TAS (An)",       0 },
    { 0xFFF8u, 0x4AD8u, "TAS (An)+",      0 },
    { 0xFFF8u, 0x4AE0u, "TAS -(An)",      0 },
    { 0xFFF8u, 0x4AE8u, "TAS (d16,An)",   0 },
    { 0xFFF8u, 0x4AF0u, "TAS (d8,An,Xn)", 0 },
    { 0xFFFFu, 0x4AF8u, "TAS (xxx).W",    0 },
    { 0xFFFFu, 0x4AF9u, "TAS (xxx).L",    0 }
};

static int cycle_is_quarantined(unsigned opcode)
{
    size_t i;
    size_t n = sizeof(g_cycle_quarantine) / sizeof(g_cycle_quarantine[0]);

    for (i = 0; i < n; i++) {
        if ((opcode & g_cycle_quarantine[i].mask) == g_cycle_quarantine[i].match) {
            g_cycle_quarantine[i].hits++;
            return 1;
        }
    }
    return 0;
}

static void report(const char *what, long ok, long total)
{
    double pct = (total > 0) ? (100.0 * (double)ok / (double)total) : 0.0;
    printf("  %-28s %7ld / %-7ld  %6.2f%%\n", what, ok, total, pct);
}

/* R0371: a histogram of which OPCODES diverge. A family-level
 * percentage says something is wrong; this says WHICH form, which is
 * the difference between a number and a lead. */
static unsigned long g_div_by_opcode[65536];

int main(void)
{
    static char line[1 << 16];
    unsigned long divergent_opcodes = 0;
    struct tally t;
    long first_divergences = 0;

    memset(&t, 0, sizeof(t));

    while (fgets(line, sizeof(line), stdin) != NULL) {
        unsigned long id[19];
        unsigned long fd[19];
        unsigned long ram_n;
        unsigned opcode_word;
        unsigned long ram_a[MAX_RAM];
        unsigned long ram_v[MAX_RAM];
        unsigned long fram_n;
        unsigned long fram_a[MAX_RAM];
        unsigned long fram_v[MAX_RAM];
        unsigned long length;
        char *p = line;
        int consumed = 0;
        unsigned long i;
        int regs_ok = 1;
        int mem_ok = 1;
        int sr_ok;
        int pc_ok;
        int cyc_ok;

        for (i = 0; i < 19u; i++) {
            if (sscanf(p, "%lu%n", &id[i], &consumed) != 1) { break; }
            p += consumed;
        }
        if (i != 19u) { t.unparsed++; continue; }
        if (sscanf(p, "%lu%n", &ram_n, &consumed) != 1 || ram_n > MAX_RAM) { t.unparsed++; continue; }
        p += consumed;
        for (i = 0; i < ram_n; i++) {
            if (sscanf(p, "%lu %lu%n", &ram_a[i], &ram_v[i], &consumed) != 2) { break; }
            p += consumed;
        }
        if (i != ram_n) { t.unparsed++; continue; }
        for (i = 0; i < 19u; i++) {
            if (sscanf(p, "%lu%n", &fd[i], &consumed) != 1) { break; }
            p += consumed;
        }
        if (i != 19u) { t.unparsed++; continue; }
        if (sscanf(p, "%lu%n", &fram_n, &consumed) != 1 || fram_n > MAX_RAM) { t.unparsed++; continue; }
        p += consumed;
        for (i = 0; i < fram_n; i++) {
            if (sscanf(p, "%lu %lu%n", &fram_a[i], &fram_v[i], &consumed) != 2) { break; }
            p += consumed;
        }
        if (i != fram_n) { t.unparsed++; continue; }
        if (sscanf(p, "%lu", &length) != 1) { t.unparsed++; continue; }

        t.cases++;

        /* Set the machine up exactly as the case describes. */
        vecmem_clear();
        am_cpu_init(&g_cpu);
        am_memory_init(&g_memory);
        for (i = 0; i < 8u; i++) { g_cpu.d[i] = (uint32_t)id[i]; }
        for (i = 0; i < 7u; i++) { g_cpu.a[i] = (uint32_t)id[8u + i]; }
        g_cpu.usp = (uint32_t)id[15];
        g_cpu.ssp = (uint32_t)id[16];
        g_cpu.sr = (uint16_t)id[17];
        g_cpu.pc = (uint32_t)id[18] - 4u;    /* their m_au is our pc + 4 (F-V3) */
        for (i = 0; i < ram_n; i++) {
            vecmem_write8((uint32_t)ram_a[i], (uint8_t)ram_v[i]);
        }
        /* R0402: vector 4's slot, written last so the case cannot mask it. */
        vecmem_write8(0x10u, (uint8_t)(VECFOUR_SENTINEL >> 24));
        vecmem_write8(0x11u, (uint8_t)(VECFOUR_SENTINEL >> 16));
        vecmem_write8(0x12u, (uint8_t)(VECFOUR_SENTINEL >> 8));
        vecmem_write8(0x13u, (uint8_t)VECFOUR_SENTINEL);
        /* AFTER seeding, and before executing: the instruction word the
         * case actually runs. */
        opcode_word = (unsigned)((vecmem_read8(g_cpu.pc) << 8)
                                 | vecmem_read8(g_cpu.pc + 1u));

        if (am_cpu_execute_instruction(&g_cpu, &g_memory) != AM_OK) {
            t.not_implemented++;
            continue;
        }
        /*
         * R0402 - THE DECODE-GAP DETECTOR, rebuilt.
         *
         * It used to be the branch above: an undecoded opcode returned
         * AM_ERROR_OPCODE_NOT_IMPLEMENTED and was counted. ADR-0021
         * makes every opcode execute, so that branch can no longer fire
         * and the counter above went permanently zero - a term that had
         * become a tautology inside the exit gate.
         *
         * Losing it would have been worse than losing a count. A decode
         * gap would have presented as a scattering of register and sr
         * divergences INSIDE a family, and a reader would look for an
         * arithmetic bug in ADD.w because nothing said the opcode was
         * never decoded. That is exactly the machine-fault /
         * model-defect conflation ADR-0021 must not create, occurring
         * in this project's primary oracle.
         *
         * The replacement is decisive by construction: THIS CORPUS
         * CONTAINS ONLY LEGAL ENCODINGS, so any Illegal Instruction
         * entry is a decode gap, full stop. Vector 4 is seeded with a
         * sentinel the case's own RAM cannot collide with (odd
         * addresses are impossible handler targets, and the seed is
         * written after the case's RAM), and the test is where the PC
         * landed.
         */
        if (g_cpu.pc == VECFOUR_SENTINEL) {
            t.decode_gap++;
            if (t.decode_gap <= 5) {
                printf("  *** DECODE GAP: opcode %04X took Illegal Instruction.\n"
                       "      This corpus contains only legal encodings, so this\n"
                       "      opcode has no dispatch row and should have one.\n",
                       opcode_word);
            }
            continue;
        }
        t.executed++;

        for (i = 0; i < 8u; i++) { if (g_cpu.d[i] != (uint32_t)fd[i]) { regs_ok = 0; } }
        for (i = 0; i < 7u; i++) { if (g_cpu.a[i] != (uint32_t)fd[8u + i]) { regs_ok = 0; } }
        if (g_cpu.usp != (uint32_t)fd[15] || g_cpu.ssp != (uint32_t)fd[16]) { regs_ok = 0; }
        for (i = 0; i < fram_n; i++) {
            if (vecmem_read8((uint32_t)fram_a[i]) != (uint8_t)fram_v[i]) { mem_ok = 0; }
        }
        sr_ok = (g_cpu.sr == (uint16_t)fd[17]);
        pc_ok = (g_cpu.pc == (uint32_t)fd[18] - 4u);
        /*
         * R0389. `cyc_ok` now means "the published figure is not
         * CONTRADICTED by this case", which is not the same as "equals
         * it" - and the difference is the whole point.
         *
         * ADR-0014 Decision 1 gives a published figure a KIND, and
         * three of the five kinds cannot be compared for equality at
         * all. A MAXIMUM (Table 8-8's starred bit-manipulation
         * register forms, DIVS/DIVU) promises only an upper bound, so
         * equality is the wrong test and reports every disclosed
         * maximum as a divergence. A CONVENTION (an exception entry
         * cost, ADR-0010/H-8) describes the entry, not the aborted
         * instruction. UNAVAILABLE means no data is attached yet.
         *
         * Before this Release all three counted as cycle divergences,
         * which understated correctness and - worse - hid the one case
         * that is a genuine defect: a corpus figure ABOVE a published
         * maximum, which falsifies the maximum itself. That now has
         * its own counter and is the only maximum-related outcome
         * treated as a failure.
         */
        switch (g_cpu.last_instruction_timing.kind) {
        case (uint16_t)AM_CPU_TIMING_KIND_EXACT:
            if (cycle_is_quarantined(opcode_word & 0xFFFFu)) {
                cyc_ok = 1; /* not compared at all - see the register below */
                t.cyc_quarantined++;
                break;
            }
            cyc_ok = (g_cpu.last_instruction_timing.n == (uint16_t)length);
            if (cyc_ok) { t.cyc_exact_agree++; } else { t.cyc_exact_differ++; }
            break;
        case (uint16_t)AM_CPU_TIMING_KIND_MAXIMUM:
            cyc_ok = ((uint16_t)length <= g_cpu.last_instruction_timing.n);
            if (cyc_ok) { t.cyc_max_within++; } else { t.cyc_max_exceeded++; }
            break;
        case (uint16_t)AM_CPU_TIMING_KIND_CONVENTION:
            cyc_ok = 1; /* not comparable; counted separately, never as agreement */
            t.cyc_convention++;
            break;
        default:
            cyc_ok = 0; /* UNAVAILABLE or NONE: no figure to stand behind */
            t.cyc_unavailable++;
            break;
        }

        /*
         * Did this case take an exception in our model? The entry
         * publishes its own CONVENTION cell (ADR-0010 for Address
         * Error), which is how a case that FAULTED is told apart from
         * one that merely disagrees - without it a fault reads as a
         * cycle-count divergence and hides the real question.
         */
        if (g_cpu.last_instruction_timing.kind
                == (uint16_t)AM_CPU_TIMING_KIND_CONVENTION) {
            t.trapped++;
            if (regs_ok && mem_ok && sr_ok && pc_ok) {
                t.trapped_agreed++;
            }
        }

        t.regs += regs_ok;
        t.memory += mem_ok;
        t.sr += sr_ok;
        t.pc += pc_ok;
        t.cycles += cyc_ok;
        if (regs_ok && mem_ok && sr_ok && pc_ok && cyc_ok) {
            t.all++;
        } else {
            g_div_by_opcode[opcode_word & 0xFFFFu]++;
        }
        if (!(regs_ok && mem_ok && sr_ok && pc_ok && cyc_ok)
                && first_divergences < 3) {
            first_divergences++;
            printf("  divergence: regs=%d mem=%d sr=%d pc=%d cycles=%d"
                   "   sr %04X vs %04X   pc %06X vs %06X   n %u vs %lu\n",
                   regs_ok, mem_ok, sr_ok, pc_ok, cyc_ok,
                   (unsigned)g_cpu.sr, (unsigned)fd[17],
                   (unsigned)g_cpu.pc, (unsigned)(fd[18] - 4u),
                   (unsigned)g_cpu.last_instruction_timing.n, length);
            printf("              opcode %04X\n", opcode_word);
            if (!regs_ok) {
                unsigned k;
                for (k = 0; k < 8u; k++) {
                    if (g_cpu.d[k] != (uint32_t)fd[k]) {
                        printf("              d%u  %08lX vs %08lX\n",
                               k, (unsigned long)g_cpu.d[k], fd[k]);
                    }
                }
                for (k = 0; k < 7u; k++) {
                    if (g_cpu.a[k] != (uint32_t)fd[8u + k]) {
                        printf("              a%u  %08lX vs %08lX\n",
                               k, (unsigned long)g_cpu.a[k], fd[8u + k]);
                    }
                }
                if (g_cpu.usp != (uint32_t)fd[15]) {
                    printf("              usp %08lX vs %08lX\n",
                           (unsigned long)g_cpu.usp, fd[15]);
                }
                if (g_cpu.ssp != (uint32_t)fd[16]) {
                    printf("              ssp %08lX vs %08lX\n",
                           (unsigned long)g_cpu.ssp, fd[16]);
                }
            }
        }
        if (0) { (void)divergent_opcodes; }
    }

    printf("\n  cases read                   %ld\n", t.cases);
    /* R0387 - a silently dropped case is a lie in every percentage
     * below it, so the count is printed unconditionally, including
     * when it is zero. */
    printf("  cases UNPARSED (dropped)     %ld\n", t.unparsed);
    printf("  refused (NOT_IMPLEMENTED)    %ld\n", t.not_implemented);
    printf("  DECODE GAPS (took vector 4)  %ld   <-- must be zero\n", t.decode_gap);
    if (t.executed == 0) {
        printf("  nothing executed\n");
        return 1;
    }
    report("registers d/a/usp/ssp", t.regs, t.executed);
    report("sr (every flag)", t.sr, t.executed);
    report("pc (with the -4 offset)", t.pc, t.executed);
    report("memory", t.memory, t.executed);
    report("cycles (not contradicted)", t.cycles, t.executed);
    printf("      EXACT, equal                 %ld\n", t.cyc_exact_agree);
    printf("      EXACT, DIFFERS               %ld\n", t.cyc_exact_differ);
    printf("      MAXIMUM, corpus within it    %ld\n", t.cyc_max_within);
    printf("      MAXIMUM, corpus ABOVE it     %ld   <-- falsifies the maximum\n",
           t.cyc_max_exceeded);
    printf("      CONVENTION (entry cost)      %ld   (not comparable)\n", t.cyc_convention);
    printf("      UNAVAILABLE (no data yet)    %ld\n", t.cyc_unavailable);
    printf("      QUARANTINED (oracle wrong)   %ld\n", t.cyc_quarantined);
    {
        size_t qi;
        size_t qn = sizeof(g_cycle_quarantine) / sizeof(g_cycle_quarantine[0]);
        long fired = 0;

        /* R0370's rule: the register prints EVERY run, hits and all, so
         * an entry that stopped firing is visible rather than dormant. */
        printf("\n  oracle quarantine register (%lu entr%s):\n",
               (unsigned long)qn, (qn == 1u) ? "y" : "ies");
        for (qi = 0; qi < qn; qi++) {
            printf("      %-16s %04X/%04X  %6ld hit(s)%s\n",
                   g_cycle_quarantine[qi].form,
                   g_cycle_quarantine[qi].match, g_cycle_quarantine[qi].mask,
                   g_cycle_quarantine[qi].hits,
                   (g_cycle_quarantine[qi].hits == 0) ? "   <-- NEVER FIRED: remove it" : "");
            fired += g_cycle_quarantine[qi].hits;
        }
        if (fired == 0) {
            printf("      (no entry fired in this run - expected when the family\n"
                   "       under test is not the quarantined one)\n");
        } else {
            printf("      reason: %s\n", k_tas_reason);
        }
    }
    report("ALL FIVE", t.all, t.executed);
    {
        unsigned long shown;
        printf("\n  most divergent opcodes (form, not just family):\n");
        for (shown = 0; shown < 8u; shown++) {
            unsigned long best = 0;
            unsigned long best_i = 0;
            unsigned long i;
            for (i = 0; i < 65536u; i++) {
                if (g_div_by_opcode[i] > best) { best = g_div_by_opcode[i]; best_i = i; }
            }
            if (best == 0) { break; }
            printf("      %04lX  %6lu case(s)\n", best_i, best);
            g_div_by_opcode[best_i] = 0;
            divergent_opcodes++;
        }
        if (divergent_opcodes == 0) {
            printf("      none - every case agreed\n");
        }
    }

    printf("\n  of which took an exception   %ld  (state agreed on %ld)\n",
           t.trapped, t.trapped_agreed);
    printf("  NOTE: an exception case publishes its entry CONVENTION cell,\n"
           "        not the faulting instruction's cycle count, so `cycles`\n"
           "        is not comparable for those - see the Gate 0 record.\n");
    /* R0402: `not_implemented` can no longer fire, so it is kept only
     * as a tripwire against a future status regression; `decode_gap` is
     * the live term. */
    return (t.all == t.executed && t.not_implemented == 0
            && t.decode_gap == 0) ? 0 : 1;
}
