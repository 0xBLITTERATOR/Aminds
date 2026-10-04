/*
 * x3_rom_crossing.c - R0529 Gate 0, experiment X3 (scratch; NOT a test, NOT tree code).
 *
 * The crossing of R-IC-SWAPTIME with the REAL Kickstart 1.3 as the guest, on the
 * host model, by HASHES ONLY:
 *   A = a SCRATCH copy of Wb13_1.adf (in the scratchpad) whose s/Startup-Sequence
 *       was rewritten by R0462's adf_startup_edit.py so that the guest writes
 *       four small files with pauses (the R0462 Gate 4 method);
 *   B = the incoming diskette, a game image read IN PLACE (never written; the
 *       model's medium is a RAM buffer).
 * Scenarios (each from one snapshot of the booted machine, same end point):
 *   control : no swap
 *   Z(k)    : the board's swap (eject + insert B in ZERO Amiga time) k fields
 *             after the snapshot
 *   E(k,T)  : eject, the drive EMPTY for T fields, then insert B (no model
 *             change: this is design A's guest-visible behaviour, scripted)
 * Reported: the sectors of A and of B that differ from their pristine images,
 * and how many of B's changed sectors are BYTE-IDENTICAL to what the guest wrote
 * to A in the control run (the crossing's signature). Positions only.
 *
 * HANDLING: ROM and B read in place; A is the scratchpad copy; no byte printed.
 * USE: x3_rom_crossing <rom> <A_scratch.adf> <B.adf>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_drive.h"

#define NSEC 1760u
static am_machine_t m, snap_m;
static am_disk_medium_t med, snap_med, a_orig, b_orig, ctrl_a;
static uint8_t rom[262144];


static int read_file(const char *path, uint8_t *dst, size_t n)
{
    FILE *f = fopen(path, "rb"); size_t got;
    if (!f) { perror(path); return 0; }
    got = fread(dst, 1, n, f); fclose(f);
    return got == n;
}

static int write_armed(void)
{
    return m.chipset.dsk_active != 0u && (m.chipset.dsk_len & 0x4000u) != 0u;
}

static void step1(void)
{
    if (am_machine_step(&m) != AM_OK) { puts("step failed"); exit(4); }
}

static void to_boundary(void)
{
    uint32_t f = m.timing.frame;
    while (m.timing.frame == f) { step1(); }
}

static void run_to(uint32_t frame)
{
    while (m.timing.frame < frame) { step1(); }
}

static void init_machine(const am_disk_medium_t *first)
{
    memset(&m, 0, sizeof m);
    memcpy(&med, first, sizeof med);
    if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, rom, (uint32_t)sizeof rom) != AM_OK
            || am_machine_reset(&m) != AM_OK || am_machine_disk_insert(&m, &med) != AM_OK) {
        puts("init failed"); exit(3);
    }
}

static unsigned diff_count(const am_disk_medium_t *x, const am_disk_medium_t *y)
{
    unsigned s, n = 0u;
    for (s = 0u; s < NSEC; s++) {
        if (memcmp(&x->bytes[s * 512u], &y->bytes[s * 512u], 512u) != 0) { n++; }
    }
    return n;
}

/* B's changed sectors: how many equal the control run's A at the same LBA */
static void report_b(const am_disk_medium_t *b)
{
    unsigned s, n = 0u, eq = 0u;
    char list[200]; list[0] = '\0';
    for (s = 0u; s < NSEC; s++) {
        if (memcmp(&b->bytes[s * 512u], &b_orig.bytes[s * 512u], 512u) != 0) {
            n++;
            if (memcmp(&b->bytes[s * 512u], &ctrl_a.bytes[s * 512u], 512u) == 0) { eq++; }
            if (n <= 6u) {
                char t[40];
                snprintf(t, sizeof t, " lba%u(c%u/h%u/s%u)", s, s / 22u, (s / 11u) & 1u, s % 11u);
                strncat(list, t, sizeof list - strlen(list) - 1u);
            }
        }
    }
    printf("      B: %u sector(s) differ from B's own image; %u of them are byte-identical to the sector the guest wrote to A (the crossing's signature)%s%s\n",
           n, eq, n ? " e.g.:" : "", list);
}

int main(int argc, char **argv)
{
    uint32_t f_w = 0u, f_end, f_snap;
    uint32_t wins[64]; unsigned nw = 0u, i;
    int inw = 0;
    struct { const char *name; uint32_t k; int T; } sc[16];
    unsigned nsc = 0u, q;

    if (argc < 4) { fprintf(stderr, "usage\n"); return 2; }
    if (!read_file(argv[1], rom, sizeof rom)) return 2;
    memset(&a_orig, 0, sizeof a_orig); memset(&b_orig, 0, sizeof b_orig);
    if (!read_file(argv[2], a_orig.bytes, sizeof a_orig.bytes)) return 2;
    if (!read_file(argv[3], b_orig.bytes, sizeof b_orig.bytes)) return 2;

    printf("X3: real Kickstart 1.3 as the guest; A = scratch copy writing 4 small files; B = a game image, in place. Hashes/positions only.\n");

    /* pass 1: the guest's write bursts (fields at which a DSKLEN write is armed) */
    init_machine(&a_orig);
    {
        uint32_t last = 0u;
        while (m.timing.frame < 3200u) {
            step1();
            if (write_armed()) {
                if (!inw) { inw = 1; if (nw < 64u) { wins[nw++] = m.timing.frame; } if (!f_w) f_w = m.timing.frame; }
                last = m.timing.frame;
            } else if (inw && m.timing.frame > last + 2u) {
                inw = 0;
            }
        }
    }
    printf("pass 1: the guest armed %u write transfer burst(s) by field 3200; first at field %u; bursts at fields:", nw, f_w);
    for (i = 0u; i < nw && i < 24u; i++) printf(" %u", wins[i]);
    printf("\n");
    f_end = 3200u;
    memcpy(&ctrl_a, &med, sizeof ctrl_a);
    printf("control (no swap) to field %u: A has %u sector(s) different from its pristine image (the guest's writes, by decoded sectors)\n",
           f_end, diff_count(&ctrl_a, &a_orig));

    /* the snapshot: the boundary 2 fields before the first write is armed */
    f_snap = f_w - 2u;
    init_machine(&a_orig);
    run_to(f_snap);
    to_boundary(); /* exactly at a boundary at or after f_snap */
    f_snap = m.timing.frame;
    memcpy(&snap_m, &m, sizeof m); memcpy(&snap_med, &med, sizeof med);
    printf("snapshot at field %u (first write armed at field %u)\n\n", f_snap, f_w);

    sc[nsc].name = "Z"; sc[nsc].k = 3u;  sc[nsc].T = 0;   nsc++;   /* zero-time swap while the first write is in flight */
    sc[nsc].name = "Z"; sc[nsc].k = 5u;  sc[nsc].T = 0;   nsc++;
    sc[nsc].name = "Z"; sc[nsc].k = 8u;  sc[nsc].T = 0;   nsc++;
    sc[nsc].name = "Z"; sc[nsc].k = 14u; sc[nsc].T = 0;   nsc++;
    sc[nsc].name = "Z"; sc[nsc].k = 40u; sc[nsc].T = 0;   nsc++;
    sc[nsc].name = "E"; sc[nsc].k = 3u;  sc[nsc].T = 75;  nsc++;   /* empty 1.5 s */
    sc[nsc].name = "E"; sc[nsc].k = 8u;  sc[nsc].T = 75;  nsc++;
    sc[nsc].name = "E"; sc[nsc].k = 14u; sc[nsc].T = 75;  nsc++;
    sc[nsc].name = "E"; sc[nsc].k = 40u; sc[nsc].T = 75;  nsc++;
    sc[nsc].name = "E"; sc[nsc].k = 8u;  sc[nsc].T = 250; nsc++;   /* empty 5 s */

    if (argc > 4) {   /* optional scenario list "k:T,k:T,..." replaces the built-in one */
        char *l = strdup(argv[4]), *t;
        static char names[32][2];
        nsc = 0u;
        for (t = strtok(l, ","); t != NULL && nsc < 16u; t = strtok(NULL, ",")) {
            unsigned kk = 0u; int tt = 0;
            if (sscanf(t, "%u:%d", &kk, &tt) == 2) {
                names[nsc][0] = tt > 0 ? 'E' : 'Z'; names[nsc][1] = '\0';
                sc[nsc].name = names[nsc]; sc[nsc].k = kk; sc[nsc].T = tt; nsc++;
            }
        }
    }
    for (q = 0u; q < nsc; q++) {
        memcpy(&m, &snap_m, sizeof m); memcpy(&med, &snap_med, sizeof med);
        {
            static am_disk_medium_t bw;   /* the incoming diskette's RAM buffer */
            run_to(f_snap + sc[q].k);
            to_boundary();
            (void)am_machine_disk_eject(&m);
            if (sc[q].T > 0) { run_to(m.timing.frame + (uint32_t)sc[q].T); }
            memcpy(&bw, &b_orig, sizeof bw);
            if (am_machine_disk_insert(&m, &bw) != AM_OK) { puts("insert failed"); return 3; }
            run_to(f_end);
            printf("%s(k=%u fields after the snapshot, empty %d fields = %.2f s): swapped at field %u, run to %u\n",
                   sc[q].name, sc[q].k, sc[q].T, sc[q].T / 50.0, f_snap + sc[q].k, f_end);
            printf("      A: %u sector(s) differ from A's pristine image (control: %u); %u differ from the control's A\n",
                   diff_count(&med, &a_orig), diff_count(&ctrl_a, &a_orig), diff_count(&med, &ctrl_a));
            report_b(&bw);
        }
    }
    return 0;
}
