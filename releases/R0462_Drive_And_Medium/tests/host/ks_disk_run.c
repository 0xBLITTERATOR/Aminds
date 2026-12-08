/*
 * R0462 Gate 4, specification section 7.2 - THE KICKSTART HOST RUN, WITH A
 * DISKETTE IN DF0.
 *
 * This is the readiness instrument of
 * research/Historical_Boot_Readiness/tools/ks_dryrun.c with exactly two
 * things added, and nothing taken away:
 *
 *   1. a caller-owned static am_disk_medium_t, filled from an ADF file the
 *      caller names and inserted between am_machine_reset and the first
 *      step (ADR-0061 D6: insert is legal between steps, including before
 *      the first);
 *   2. the five figures section 7.2 asks for - DSKBLK, DSKSYN and INDEX
 *      counts, the head's cylinder and side, and the DSKLEN values.
 *
 * It is an INSTRUMENT, not a test: it is not in `verify`, it needs a
 * Kickstart ROM and a disk image that never enter the repository, and its
 * output is the committed evidence rather than a PASS/FAIL line. The
 * control - ADR-0055 D6's GO with no diskette - is the unmodified
 * ks_dryrun.c, run separately; passing no image path here runs the same
 * configuration through this instrument for a like-for-like comparison.
 *
 * NEITHER THE ROM NOR THE IMAGE IS EVER COPIED OR PRINTED. Both are read in
 * place, byte counts and SHA-free identifiers only.
 *
 * HOW THE THREE COUNTS ARE TAKEN, stated because each has a sampling
 * limitation that the figures must be read against:
 *
 *   - DSKBLK and DSKSYN are counted as 0 -> 1 edges of INTREQ bits 1 and 12
 *     (AM_CHIPSET_INT_DSKBLK/DSKSYN), sampled once per machine step. INTREQ
 *     is a latch the guest clears by writing, so a set-and-clear falling
 *     entirely inside ONE step is not counted. A step is one instruction;
 *     the interrupt is raised by the engine inside the step's colour clocks
 *     and cleared by a later instruction, so the miss needs the raise and
 *     the clear in the same instruction - impossible for the DMA-raised
 *     DSKBLK and DSKSYN, which no single instruction both raises and clears.
 *   - INDEX is counted as a 0 -> 1 edge of CIA-B's ICR FLAG bit
 *     (AM_CIA_ICR_FLAG), the guest-visible effect of the drive's index
 *     pulse. THIS ONE GENUINELY UNDERCOUNTS: reading the ICR clears the
 *     latch, so an index falling while the bit is already set is invisible
 *     here. The second count below, index_word0, is the drive's own
 *     rotation crossing word 0 sampled per step, and it is the physical
 *     figure; a gap between the two means Kickstart was not reading the
 *     ICR between pulses, which is information rather than a defect.
 *
 * DSKLEN VALUES: every distinct value the register takes is recorded with
 * the number of times it was entered, capped at 24 distinct values. $4000
 * is the disarmed value ADR-0055 D6's GO line reads.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_timing.h"
#include "aminds/am_chipset.h"
#include "aminds/am_cia.h"
#include "aminds/am_drive.h"
#include "aminds/am_disk_medium.h"

/*
 * R0561 (ADR-0022 Amendment A1 D8 T1, 2026-11-15; RATIFIED with his "R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"):
 * a chipset's CIAs AS STORED are exact only when the deferred E ticks are paid, so this suite's reads of
 * a chipset CIA's deferred quantities (ICR data) are made through the exact view, am_chipset_cia_exact,
 * and its accesses through the chipset's entries; the assertions are unchanged. Amended where they live.
 * (Not built by CMake; it does not compile on R0559's code for an older reason - it names den_color, which left the
 * chipset at R0518: two errors before this edit and the same two after it, none from it. Not repaired.)
 */
static am_cia_t r0561_exact(const am_chipset_t *chipset, unsigned which)
{
    am_cia_t e;

    memset(&e, 0, sizeof e);
    (void)am_chipset_cia_exact(chipset, which, &e);
    return e;
}

static am_machine_t g_m;
static am_disk_medium_t g_medium;          /* the caller's storage (D1.2) */
static unsigned char g_rom[262144];
static uint16_t g_frame[312][912];
static uint16_t g_units[312];
static unsigned long g_lines, g_frames, g_nonblack_lines;
static int g_first_content_frame = -1;
static unsigned long g_pc_ram, g_pc_other, g_pc_rom;
static unsigned long g_steps_stopped;

/* the disk observables */
static unsigned long g_dskblk, g_dsksyn, g_index_flag, g_index_word0;
static unsigned long g_steps_seek;         /* head cylinder changes        */
static unsigned long g_motor_on;           /* motor latch 0 -> 1 edges     */
static unsigned g_cyl_max;
static uint16_t g_dsklen_val[24];
static unsigned long g_dsklen_cnt[24];
static unsigned g_dsklen_n;
static int g_have_medium;

static void note_dsklen(uint16_t v)
{
    unsigned i;
    for (i = 0; i < g_dsklen_n; i++) {
        if (g_dsklen_val[i] == v) { g_dsklen_cnt[i]++; return; }
    }
    if (g_dsklen_n < 24) {
        g_dsklen_val[g_dsklen_n] = v;
        g_dsklen_cnt[g_dsklen_n] = 1;
        g_dsklen_n++;
    }
}

static void on_line(void *ctx, const am_display_line_t *l)
{
    unsigned i; int nb = 0;
    (void)ctx;
    if (l->vpos < 312) {
        g_units[l->vpos] = l->units;
        for (i = 0; i < l->units && i < 912; i++) {
            g_frame[l->vpos][i] = l->colour[i];
            if (l->colour[i] != 0) nb = 1;
        }
    }
    g_lines++;
    if (nb) g_nonblack_lines++;
}
static void on_frame(void *ctx) { (void)ctx; g_frames++; }

static void dump_ppm(const char *path)
{
    FILE *f = fopen(path, "wb"); unsigned y, x;
    if (!f) return;
    fprintf(f, "P6\n912 312\n255\n");
    for (y = 0; y < 312; y++) for (x = 0; x < 912; x++) {
        uint16_t c = g_frame[y][x];
        unsigned char rgb[3] = { (unsigned char)(((c >> 8) & 15) * 17),
                                 (unsigned char)(((c >> 4) & 15) * 17),
                                 (unsigned char)((c & 15) * 17) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void status(const char *tag)
{
    am_machine_t *m = &g_m; unsigned y, x; uint16_t seen[64]; unsigned ns = 0;
    int quiet = 0; uint64_t lastw = 0; uint32_t gen = 0;
    for (y = 0; y < 312; y += 4) for (x = 0; x < 912; x += 8) {
        uint16_t c = g_frame[y][x]; unsigned k; int found = 0;
        for (k = 0; k < ns; k++) if (seen[k] == c) { found = 1; break; }
        if (!found && ns < 64) seen[ns++] = c;
    }
    (void)am_machine_disk_writes_quiet(m, &quiet, &lastw, &gen);
    printf("[%s] cck=%llu pc=%06X sr=%04X stopped=%d ovl=%d ciaA pra=%02X ddra=%02X ciaB prb=%02X | dmacon=%04X intena=%04X intreq=%04X adkcon=%04X bplcon0=%04X diwstrt=%04X ddfstrt=%04X cop1lc=%06X cop_pc=%06X color0=%03X color1=%03X | dsk_pt=%06X dsk_len=%04X dsk_sync=%04X dsk_lencnt=%04X | frames=%lu nonblack_lines=%lu distinct_colours~%u\n",
           tag, (unsigned long long)m->timing.cck, (unsigned)m->cpu.pc, (unsigned)m->cpu.sr, m->cpu.stopped, m->memory.overlay,
           m->chipset.cia_a.pra, m->chipset.cia_a.ddra, m->chipset.cia_b.prb,
           m->chipset.dmacon, m->chipset.intena, m->chipset.intreq, m->chipset.adkcon, m->chipset.bplcon0, m->chipset.diwstrt, m->chipset.ddfstrt,
           (unsigned)m->chipset.cop1lc, (unsigned)m->chipset.cop_pc, m->chipset.den_color[0], m->chipset.den_color[1],
           (unsigned)m->chipset.dsk_pt, m->chipset.dsk_len, m->chipset.dsk_sync, (unsigned)m->chipset.dsk_lencnt, g_frames, g_nonblack_lines, ns);
    printf("[%s DISK] medium=%d dskblk=%lu dsksyn=%lu index_flag=%lu index_word0=%lu | cyl=%u side=%u motor=%u chng=%u cyl_max=%u seeks=%lu motor_on=%lu | trk_cyl=%u trk_side=%u trk_valid=%u trk_dirty=%u bad_sectors=%lu | quiet=%d generation=%lu last_write_cck=%llu\n",
           tag, g_have_medium, g_dskblk, g_dsksyn, g_index_flag, g_index_word0,
           m->drive.cyl, m->drive.side, m->drive.motor, m->drive.chng,
           g_cyl_max, g_steps_seek, g_motor_on,
           m->drive.trk_cyl, m->drive.trk_side, m->drive.trk_valid, m->drive.trk_dirty,
           (unsigned long)m->drive.bad_sectors,
           quiet, (unsigned long)gen, (unsigned long long)lastw);
    fflush(stdout);
}

int main(int argc, char **argv)
{
    am_machine_t *m = &g_m; FILE *f; size_t n; unsigned frames, fr; am_display_sink_t sink;
    unsigned long long limit, steps = 0; unsigned i; char path[256];
    uint16_t prev_intreq = 0; uint8_t prev_icr = 0; uint16_t prev_word = 0;
    uint8_t prev_cyl = 0, prev_motor = 0; uint16_t prev_dsklen = 0;
    unsigned every = 25;

    if (argc < 3) {
        fprintf(stderr, "usage: %s rom frames [adf|-] [ppm-prefix] [status-every]\n", argv[0]);
        return 1;
    }
    frames = (unsigned)atoi(argv[2]);
    if (argc > 5) every = (unsigned)atoi(argv[5]);
    if (every == 0) every = 25;

    f = fopen(argv[1], "rb"); if (!f) { fprintf(stderr, "rom open failed\n"); return 1; }
    n = fread(g_rom, 1, sizeof g_rom, f); fclose(f);
    printf("# ROM: %s, %lu bytes, read in place\n", argv[1], (unsigned long)n);

    if (argc > 3 && strcmp(argv[3], "-") != 0) {
        size_t got;
        f = fopen(argv[3], "rb"); if (!f) { fprintf(stderr, "adf open failed\n"); return 1; }
        got = fread(g_medium.bytes, 1, sizeof g_medium.bytes, f);
        if (got != AM_DISK_MEDIUM_BYTES || fgetc(f) != EOF) {
            fprintf(stderr, "adf is not exactly %u bytes\n", (unsigned)AM_DISK_MEDIUM_BYTES);
            fclose(f); return 1;
        }
        fclose(f);
        g_have_medium = 1;
        printf("# ADF: %s, %u bytes, read in place (never copied, never printed)\n",
               argv[3], (unsigned)AM_DISK_MEDIUM_BYTES);
    } else {
        printf("# ADF: none - DF0 present and EMPTY (the ADR-0055 D6 configuration)\n");
    }

    if (am_machine_init(m) != AM_OK) return 1;
    if (am_memory_load_rom(&m->memory, g_rom, (uint32_t)n) != AM_OK) { fprintf(stderr, "load_rom refused\n"); return 2; }
    if (am_machine_reset(m) != AM_OK) return 1;
    if (g_have_medium) {
        am_status_t st = am_machine_disk_insert(m, &g_medium);
        if (st != AM_OK) { fprintf(stderr, "insert refused: %d\n", (int)st); return 3; }
        printf("# diskette inserted before the first step (ADR-0061 D6)\n");
    }
    sink.on_line = on_line; sink.on_frame = on_frame; sink.ctx = NULL;
    (void)am_machine_attach_display_sink(m, &sink);

    prev_intreq = m->chipset.intreq;
    prev_icr = r0561_exact(&m->chipset, 1u).icr_data;
    prev_word = m->drive.word;
    prev_cyl = m->drive.cyl;
    prev_motor = m->drive.motor;
    prev_dsklen = m->chipset.dsk_len;
    note_dsklen(prev_dsklen);
    status("reset");

    for (fr = 1; fr <= frames; fr++) {
        limit = (unsigned long long)fr * AM_TIMING_CCK_PER_FRAME_PAL;
        while (m->timing.cck < limit) {
            uint32_t pc = m->cpu.pc;
            uint16_t ir; uint8_t icr; uint16_t w; uint16_t dl;

            if (m->cpu.stopped) g_steps_stopped++;
            else if (pc >= 0xFC0000u && pc < 0x1000000u) g_pc_rom++;
            else if (pc < 0x080000u || (pc >= 0xC00000u && pc < 0xC80000u)) g_pc_ram++;
            else g_pc_other++;

            if (am_machine_step(m) != AM_OK) {
                printf("step failed at pc=%06X cck=%llu\n", (unsigned)m->cpu.pc,
                       (unsigned long long)m->timing.cck);
                goto done;
            }
            steps++;

            ir = m->chipset.intreq;
            if ((ir & AM_CHIPSET_INT_DSKBLK) && !(prev_intreq & AM_CHIPSET_INT_DSKBLK)) g_dskblk++;
            if ((ir & AM_CHIPSET_INT_DSKSYN) && !(prev_intreq & AM_CHIPSET_INT_DSKSYN)) g_dsksyn++;
            prev_intreq = ir;

            icr = r0561_exact(&m->chipset, 1u).icr_data;
            if ((icr & AM_CIA_ICR_FLAG) && !(prev_icr & AM_CIA_ICR_FLAG)) g_index_flag++;
            prev_icr = icr;

            w = m->drive.word;
            if (w == 0u && prev_word != 0u) g_index_word0++;
            prev_word = w;

            if (m->drive.cyl != prev_cyl) { g_steps_seek++; prev_cyl = m->drive.cyl; }
            if (m->drive.cyl > g_cyl_max) g_cyl_max = m->drive.cyl;
            if (m->drive.motor && !prev_motor) g_motor_on++;
            prev_motor = m->drive.motor;

            dl = m->chipset.dsk_len;
            if (dl != prev_dsklen) { note_dsklen(dl); prev_dsklen = dl; }
        }
        if (g_first_content_frame < 0 && g_nonblack_lines > 0) {
            g_first_content_frame = (int)fr; status("first-content");
            if (argc > 4 && strcmp(argv[4], "-") != 0) {
                snprintf(path, sizeof path, "%s_first.ppm", argv[4]); dump_ppm(path);
            }
        }
        if (fr % every == 0 || fr == frames) {
            char tag[32]; snprintf(tag, sizeof tag, "frame %u", fr); status(tag);
            if (argc > 4 && strcmp(argv[4], "-") != 0) {
                snprintf(path, sizeof path, "%s_f%05u.ppm", argv[4], fr); dump_ppm(path);
            }
        }
    }
done:
    printf("steps=%llu stopped-steps=%lu pc-in-ROM=%lu pc-in-RAM=%lu pc-elsewhere=%lu\n",
           steps, g_steps_stopped, g_pc_rom, g_pc_ram, g_pc_other);
    printf("DSKLEN values entered (value x times):");
    for (i = 0; i < g_dsklen_n; i++) printf(" %04X x%lu", g_dsklen_val[i], g_dsklen_cnt[i]);
    printf("%s\n", g_dsklen_n == 24 ? " (capped at 24 distinct)" : "");
    status("final");
    if (g_have_medium) {
        printf("medium: generation=%lu (the caller's copy; the file on disk is untouched)\n",
               (unsigned long)g_medium.generation);
        if (argc > 4 && strcmp(argv[4], "-") != 0) {
            /* The medium's bytes, for section 7.3's independent read-back.
             * Written only where the caller asked for output files. */
            snprintf(path, sizeof path, "%s_medium.adf", argv[4]);
            f = fopen(path, "wb");
            if (f) {
                (void)fwrite(g_medium.bytes, 1, sizeof g_medium.bytes, f);
                fclose(f);
                printf("medium written to %s\n", path);
            }
        }
    }
    if (argc > 4 && strcmp(argv[4], "-") != 0) {
        snprintf(path, sizeof path, "%s_last.ppm", argv[4]); dump_ppm(path);
        printf("frame dumped: %s\n", path);
        /*
         * Chip RAM at the run's end. The guest's own messages live there as
         * plain text (AmigaDOS builds them in memory before the console
         * renders them), and reading THEM is the only way to learn why a
         * boot did what it did: the rendered screen cannot be read back
         * reliably at this resolution. Written only where the caller asked
         * for output files, and it stays outside the repository - it
         * contains the diskette's own bytes.
         */
        snprintf(path, sizeof path, "%s_chipram.bin", argv[4]);
        f = fopen(path, "wb");
        if (f) {
            uint32_t a;
            for (a = 0; a < 0x80000u; a++) {
                uint8_t v = 0;
                if (am_memory_storage_read8(&m->memory, a, &v) != AM_OK) break;
                fputc((int)v, f);
            }
            fclose(f);
            printf("chip RAM dumped: %s\n", path);
        }
        /*
         * Slow RAM ($C00000-$C7FFFF, the A501 trapdoor) as well: exec puts
         * the largest free block first, and on this machine that is the
         * trapdoor, so DOS, the CLI and their message buffers live THERE and
         * not in chip RAM - the guest's PC is inside this window for most of
         * a boot. A dump of chip RAM alone finds none of the guest's text.
         */
        snprintf(path, sizeof path, "%s_slowram.bin", argv[4]);
        f = fopen(path, "wb");
        if (f) {
            uint32_t a;
            for (a = 0xC00000u; a < 0xC80000u; a++) {
                uint8_t v = 0;
                if (am_memory_storage_read8(&m->memory, a, &v) != AM_OK) break;
                fputc((int)v, f);
            }
            fclose(f);
            printf("slow RAM dumped: %s\n", path);
        }
    }
    (void)am_machine_shutdown(m);
    return 0;
}
