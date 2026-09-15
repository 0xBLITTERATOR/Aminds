/*
 * R0464 — ADR-0031 Amendment A1 revision 4: sweep of the rules with the
 * write serializer clocked by the controller (Gate 2 attempt 2 on ADR-0061,
 * B-1). Analysis code, not project code and not a test; Gate 3 moves an
 * extended oracle into the release's tests/host/ (A1 attempt 3, C-2).
 *
 * Model, one CCK at a time, per line model:
 *   PAL  : every line 227 CCK;
 *   NTSC : lines alternate 228 and 227 CCK (both parities).
 * DMA slots at hpos $07, $09, $0B.
 *
 * READ (unchanged from revision 3): an arrival every P CCK at phase ph is
 * admitted when armed, gate open and length left; slots move the oldest
 * word; DSKBLK when a slot empties the FIFO with the length spent.
 *
 * WRITE (revision 4):
 *   - slot: under the gate, fetch while length left and room (as rev 3);
 *     the serializer starts when the FIFO holds 3 or every remaining word;
 *   - SERIALIZER (new): from the start instant, a boundary every P CCK,
 *     the first one AT the start instant. At a boundary: `wout_valid` = 0
 *     (the presented word has finished); then, if started with the FIFO
 *     empty and the length spent, DSKBLK and active = 0 (the last word has
 *     finished shifting); otherwise, with active, gate open and started, a
 *     queued word is TAKEN (wout = it, wout_valid = 1), and an empty FIFO
 *     with length left is an underrun. The counter runs while active or
 *     wout_valid.
 *   - DRIVE: its own boundary every P CCK at phase dph, both same-CCK
 *     orders against the serializer. At a drive boundary, a valid word
 *     not yet stored is stored (the drive stores what is presented; each
 *     presented word stays valid for exactly one serializer period, so with
 *     equal periods exactly one drive boundary falls in it).
 * Checks: every word taken in order, stored exactly once, contiguous
 * positions, no underrun without a suspend, exactly one DSKBLK, and every
 * taken word already stored when DSKBLK fires (with a drive present).
 */
#include <stdio.h>
#include <string.h>

#define TOTAL 5000
static unsigned char hp[TOTAL];
static void build(int pal, int start_long)
{
    int t = 0, L = start_long;
    while (t < TOTAL) {
        int n = pal ? 227 : (L ? 228 : 227);
        for (int i = 0; i < n && t + i < TOTAL; i++)
            hp[t + i] = (unsigned char)(i > 255 ? 255 : i);
        t += n;
        L = !L;
    }
}
static int slot(int t) { int h = hp[t]; return h == 7 || h == 9 || h == 11; }
static int gs, gd;
static int gate(int t) { return !(gd > 0 && t >= gs && t < gs + gd); }

static void read_sim(int P, int phase, int arm, int order, int len,
                     int *peak, int *ovf, int *done)
{
    int n = 0, lc = 0, active = 0;
    *peak = 0; *ovf = 0; *done = 0;
    for (int t = 0; t < TOTAL; t++) {
        if (t == arm) { active = 1; lc = len; n = 0; }
        int g = gate(t);
        for (int k = 0; k < 2; k++) {
            int doArr = (order == 0) ? (k == 0) : (k == 1);
            if (doArr) {
                if (t >= phase && (t - phase) % P == 0 && active && g && lc > 0) {
                    if (n < 3) { n++; lc--; if (n > *peak) *peak = n; }
                    else (*ovf)++;
                }
            } else if (active && g && slot(t) && n > 0) {
                n--;
                if (n == 0 && lc == 0) { active = 0; *done = t; }
            }
        }
    }
}

typedef struct { int und, dskblk, taken, stored, order_bad, dup, gap, blk_before_store; } wres_t;

/* sorder: 0 = slot then serializer then drive; 1 = drive, serializer, slot;
 * 2 = serializer, drive, slot; 3 = slot, drive, serializer. */
static void write_sim(int P, int dph, int arm, int sorder, int len, wres_t *r)
{
    int q[3], n = 0, lc = 0, active = 0, started = 0, next_word = 0;
    int sercnt = -1, wout = -1, wout_valid = 0, wout_stored = 0;
    int last_pos = -1, expect = 0;
    const int with_drive = dph < TOTAL;
    memset(r, 0, sizeof *r);
    for (int t = 0; t < TOTAL; t++) {
        if (t == arm) { active = 1; lc = len; n = 0; started = 0; }
        int g = gate(t);
        int seqs[4][3] = { {0,1,2}, {2,1,0}, {1,2,0}, {0,2,1} };
        for (int k = 0; k < 3; k++) {
            int what = seqs[sorder][k];
            if (what == 0) {                      /* DMA slot: fetch */
                if (active && g && slot(t)) {
                    if (lc > 0 && n < 3) { q[n++] = next_word++; lc--; }
                    if (!started && (n == 3 || (lc == 0 && n > 0))) {
                        started = 1; sercnt = 0;  /* boundary at this CCK */
                    }
                }
            } else if (what == 1) {               /* serializer boundary */
                if (sercnt == 0) {
                    wout_valid = 0;               /* the presented word has finished */
                    if (active && started && n == 0 && lc == 0) {
                        /* DSKBLK once the last word has finished shifting */
                        active = 0; r->dskblk++;
                        if (with_drive && r->stored != r->taken) r->blk_before_store++;
                    } else if (active && g && started) {
                        if (n > 0) {
                            wout = q[0]; q[0] = q[1]; q[1] = q[2]; n--;
                            wout_valid = 1; wout_stored = 0; r->taken++;
                        } else if (lc > 0) {
                            r->und++;
                        }
                    }
                }
            } else {                              /* drive boundary */
                if (t >= dph && (t - dph) % P == 0 && wout_valid) {
                    if (wout_stored) { r->dup++; }
                    else {
                        int pos = (t - dph) / P;
                        if (wout != expect) r->order_bad++;
                        if (last_pos >= 0 && pos != last_pos + 1) r->gap++;
                        last_pos = pos; expect = wout + 1;
                        wout_stored = 1; r->stored++;
                    }
                }
            }
        }
        if (sercnt >= 0) {
            if (active || wout_valid) sercnt = (sercnt + 1) % P;
            else sercnt = -1;                     /* idle: no cadence */
        }
    }
}

int main(void)
{
    int peak, ovf, done;
    wres_t r;
    static const char *lm[3] = { "PAL", "NTSC-long-first", "NTSC-short-first" };

    printf("R0464 A1 rev4 sweep\n");
    /* 1. every arm over a line pair, every drive phase, all orders, P 100..120 */
    for (int model = 0; model < 3; model++) {
        for (int P = 100; P <= 120; P++) {
            long rpk = 0, rov = 0, rnd = 0, wund = 0, wbad = 0, cases = 0;
            build(model == 0, model == 1);
            for (int arm = 0; arm < 455; arm++)
                for (int ph = 0; ph < P; ph++) {
                    gd = 0;
                    for (int order = 0; order < 2; order++) {
                        read_sim(P, ph + arm, arm, order, 12, &peak, &ovf, &done);
                        if (peak > rpk) rpk = peak;
                        rov += ovf; if (!done) rnd++;
                    }
                    for (int so = 0; so < 4; so++) {
                        write_sim(P, ph + arm, arm, so, 12, &r);
                        cases++;
                        wund += r.und;
                        if (r.dskblk != 1 || r.taken != 12 || r.stored != 12 ||
                            r.order_bad || r.dup || r.gap || r.blk_before_store)
                            wbad++;
                    }
                }
            printf("%s P=%d read_peak=%ld read_ovf=%ld read_notdone=%ld | "
                   "write_cases=%ld write_underruns=%ld write_bad=%ld\n",
                   lm[model], P, rpk, rov, rnd, cases, wund, wbad);
        }
    }
    /* 2. short and odd lengths 1..7 at every phase, P = 100, 112, 120 */
    for (int model = 0; model < 3; model++) {
        build(model == 0, model == 1);
        for (int P = 100; P <= 120; P += 10) {
            int Pm = (P == 110) ? 112 : P;
            for (int len = 1; len <= 7; len++) {
                long bad = 0, und = 0;
                for (int arm = 0; arm < 455; arm++)
                    for (int ph = 0; ph < Pm; ph++)
                        for (int so = 0; so < 4; so++) {
                            gd = 0;
                            write_sim(Pm, ph + arm, arm, so, len, &r);
                            und += r.und;
                            if (r.und || r.dskblk != 1 || r.taken != len ||
                                r.stored != len || r.order_bad || r.dup || r.gap ||
                                r.blk_before_store)
                                bad++;
                        }
                printf("%s P=%d write len=%d bad=%ld underruns=%ld\n",
                       lm[model], Pm, len, bad, und);
            }
        }
    }
    /* 3. suspends at P=112 on PAL: underruns only with a suspend; words
     *    never duplicated or reordered (a gap in positions is C-F2's). */
    build(1, 0);
    {
        long tot = 0, rc = 0, wc = 0, wdup = 0, word_bad = 0, notdone = 0, blk_early = 0;
        int durs[] = { 1, 5, 20, 100, 112, 227, 300, 455, 700 };
        for (int s = 300; s < 760; s++)
            for (unsigned di = 0; di < sizeof durs / sizeof *durs; di++)
                for (int ph = 0; ph < 112; ph += 3) {
                    gs = s; gd = durs[di];
                    for (int order = 0; order < 2; order++) {
                        tot++;
                        read_sim(112, ph, 0, order, 20, &peak, &ovf, &done);
                        if (ovf > 0) rc++;
                    }
                    for (int so = 0; so < 4; so++) {
                        write_sim(112, ph, 0, so, 20, &r);
                        if (r.und > 0) wc++;
                        wdup += r.dup;
                        if (r.order_bad) word_bad++;
                        if (r.dskblk != 1 || r.taken != 20) notdone++;
                        blk_early += r.blk_before_store;
                    }
                }
        printf("PAL suspend P=112: read_cases=%ld read_overflow_cases=%ld | "
               "write_underrun_cases=%ld write_dup=%ld write_order_bad=%ld "
               "write_notdone_or_short=%ld write_dskblk_before_store=%ld\n",
               tot, rc, wc, wdup, word_bad, notdone, blk_early);
        gd = 0;
    }
    /* 4. the new property: completion does not depend on the drive.
     *    No drive boundaries at all (dph beyond TOTAL): DSKBLK still fires. */
    {
        long bad = 0;
        build(1, 0);
        for (int arm = 0; arm < 455; arm++)
            for (int so = 0; so < 4; so++)
                for (int len = 1; len <= 12; len++) {
                    gd = 0;
                    write_sim(112, TOTAL + 1, arm, so, len, &r);
                    if (r.dskblk != 1 || r.taken != len || r.stored != 0 || r.und) bad++;
                }
        printf("PAL no-drive write: bad=%ld (DSKBLK without any drive)\n", bad);
    }
    return 0;
}
