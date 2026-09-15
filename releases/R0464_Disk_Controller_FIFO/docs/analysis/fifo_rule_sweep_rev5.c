/*
 * R0464 — ADR-0031 Amendment A1 revision 5: re-arm sweep of the write
 * serializer clock (Gate 2 attempt 4, C-1). Analysis code, not project code
 * and not a test. The steady-state, length, suspend and no-drive results of
 * revision 4 stand (fifo_rule_sweep_rev4_result.txt); this file adds what
 * revision 4 never exercised: a start that finds the clock already running.
 *
 * Rules as revision 4 (slots, fetch cap, start at a full FIFO or all
 * remaining words, boundary steps: presented word finishes, completion,
 * DMACON-gated take), with the two clock sentences under test:
 *   reading A: every start puts a boundary at the start instant (the clock
 *              re-phases);
 *   reading B: a start finds the clock running -> it keeps its phase; a
 *              start with the clock stopped puts a boundary at that instant.
 *   run condition (both): the clock runs while a write is active or a word
 *              is presented.
 * Drive: its own boundary every P CCK at phase dph; stores a presented word
 * not yet stored.
 * Scenarios (PAL, P = 112, no suspend):
 *   E1: write of 12 words armed at arm1; write re-armed while active at t2
 *       with a new length len2 (queued words discarded, as A1 item 3).
 *   E2: the same write disarmed at t2, then a write armed at t3 = t2 + d.
 * Checks: every TAKEN word stored exactly once (none lost, none twice), in
 * taken order; zero underruns; the final transfer takes all len2 words and
 * raises exactly one DSKBLK, after its last word is stored.
 */
#include <stdio.h>
#include <string.h>

#define TOTAL 6000
#define MAXW  64
static unsigned char hp[TOTAL];
static void build_pal(void)
{
    for (int t = 0; t < TOTAL; t++) hp[t] = (unsigned char)(t % 227);
}
static int slot(int t) { int h = hp[t]; return h == 7 || h == 9 || h == 11; }

typedef struct { long lost, dup, order_bad, und, blk_bad, short2, blk_before_store; } res_t;

static void sim(int readingB, int P, int dph, int arm1, int t2, int t3, int len2,
                int sorder, res_t *R)
{
    int q[3], n = 0, lc = 0, active = 0, started = 0, next_word = 0;
    int sercnt = -1, wout = -1, wout_valid = 0;
    int stored[MAXW], taken_seq[MAXW], ntaken = 0, last_stored = -1;
    int gen = 0, taken2 = 0, blk2 = 0, stored_all_at_blk = 1;
    memset(stored, 0, sizeof stored);
    static const int seqs[4][3] = { {0,1,2}, {2,1,0}, {1,2,0}, {0,2,1} };
    for (int t = 0; t < TOTAL; t++) {
        if (t == arm1) { active = 1; lc = 12; n = 0; started = 0; gen = 1; }
        if (t == t2) {
            if (t3 < 0) { active = 1; lc = len2; n = 0; started = 0; gen = 2; }  /* E1 re-arm */
            else { active = 0; n = 0; started = 0; }                              /* E2 disarm */
        }
        if (t3 >= 0 && t == t3) { active = 1; lc = len2; n = 0; started = 0; gen = 2; }
        for (int k = 0; k < 3; k++) {
            int what = seqs[sorder][k];
            if (what == 0) {
                if (active && slot(t)) {
                    if (lc > 0 && n < 3) { q[n++] = next_word++; lc--; }
                    if (!started && (n == 3 || (lc == 0 && n > 0))) {
                        started = 1;
                        if (!readingB || sercnt < 0) sercnt = 0;
                    }
                }
            } else if (what == 1) {
                if (sercnt == 0) {
                    wout_valid = 0;
                    if (active && started && n == 0 && lc == 0) {
                        active = 0;
                        if (gen == 2) {
                            blk2++;
                            for (int i = 0; i < ntaken; i++) if (!stored[taken_seq[i]]) stored_all_at_blk = 0;
                        }
                    } else if (active && started) {
                        if (n > 0) {
                            wout = q[0]; q[0] = q[1]; q[1] = q[2]; n--;
                            wout_valid = 1; taken_seq[ntaken++] = wout;
                            if (gen == 2) taken2++;
                        } else if (lc > 0) {
                            R->und++;
                        }
                    }
                }
            } else {
                if (t >= dph && (t - dph) % P == 0 && wout_valid) {
                    if (stored[wout]) { /* already stored in this presentation */ }
                    else {
                        stored[wout] = 1;
                        if (wout < last_stored) R->order_bad++;
                        last_stored = wout;
                    }
                }
            }
        }
        if (sercnt >= 0) {
            if (active || wout_valid) sercnt = (sercnt + 1) % P;
            else sercnt = -1;
        }
    }
    /* duplicates are impossible by the stored[] flag; count a word presented
     * across two drive boundaries as a second store attempt instead */
    for (int i = 0; i < ntaken; i++) if (!stored[taken_seq[i]]) R->lost++;
    if (blk2 != 1) R->blk_bad++;
    if (taken2 != len2) R->short2++;
    if (!stored_all_at_blk) R->blk_before_store++;
}

/* A presentation must meet exactly one drive boundary: count boundaries per
 * presentation in a separate pass. */
static long presentations_with_two_boundaries(int readingB, int P, int dph, int arm1,
                                              int t2, int t3, int len2, int sorder);

int main(void)
{
    const int P = 112;
    build_pal();
    printf("R0464 A1 rev5 re-arm sweep (PAL, P=112)\n");
    for (int readingB = 0; readingB <= 1; readingB++) {
        res_t e1 = {0}, e2 = {0};
        long c1 = 0, c2 = 0, twice1 = 0, twice2 = 0;
        static const int lens[] = { 1, 3, 12 };
        static const int ds[] = { 0, 1, 37, 56, 111, 112, 150, 300 };
        for (int arm1 = 0; arm1 < 227; arm1 += 3)
            for (int dph = 0; dph < P; dph += 5)
                for (int so = 0; so < 4; so++)
                    for (unsigned li = 0; li < 3; li++) {
                        for (int off = 200; off <= 1700; off += 9) {
                            sim(readingB, P, dph, arm1, arm1 + off, -1, lens[li], so, &e1);
                            twice1 += presentations_with_two_boundaries(readingB, P, dph, arm1, arm1 + off, -1, lens[li], so);
                            c1++;
                        }
                        for (int off = 200; off <= 1700; off += 41)
                            for (unsigned di = 0; di < sizeof ds / sizeof *ds; di++) {
                                sim(readingB, P, dph, arm1, arm1 + off, arm1 + off + ds[di], lens[li], so, &e2);
                                twice2 += presentations_with_two_boundaries(readingB, P, dph, arm1, arm1 + off, arm1 + off + ds[di], lens[li], so);
                                c2++;
                            }
                    }
        printf("reading %c  E1 write re-arm while active: cases=%ld lost=%ld order_bad=%ld und=%ld "
               "blk_bad=%ld short=%ld blk_before_store=%ld stored_twice=%ld\n",
               readingB ? 'B' : 'A', c1, e1.lost, e1.order_bad, e1.und, e1.blk_bad, e1.short2,
               e1.blk_before_store, twice1);
        printf("reading %c  E2 disarm then arm write:     cases=%ld lost=%ld order_bad=%ld und=%ld "
               "blk_bad=%ld short=%ld blk_before_store=%ld stored_twice=%ld\n",
               readingB ? 'B' : 'A', c2, e2.lost, e2.order_bad, e2.und, e2.blk_bad, e2.short2,
               e2.blk_before_store, twice2);
    }
    return 0;
}

static long presentations_with_two_boundaries(int readingB, int P, int dph, int arm1,
                                              int t2, int t3, int len2, int sorder)
{
    /* Re-run the same rules, counting drive boundaries that see the SAME
     * presentation more than once (a word written at two positions). */
    int q[3], n = 0, lc = 0, active = 0, started = 0, next_word = 0;
    int sercnt = -1, wout_valid = 0, seen = 0;
    long twice = 0;
    static const int seqs[4][3] = { {0,1,2}, {2,1,0}, {1,2,0}, {0,2,1} };
    for (int t = 0; t < TOTAL; t++) {
        if (t == arm1) { active = 1; lc = 12; n = 0; started = 0; }
        if (t == t2) {
            if (t3 < 0) { active = 1; lc = len2; n = 0; started = 0; }
            else { active = 0; n = 0; started = 0; }
        }
        if (t3 >= 0 && t == t3) { active = 1; lc = len2; n = 0; started = 0; }
        for (int k = 0; k < 3; k++) {
            int what = seqs[sorder][k];
            if (what == 0) {
                if (active && slot(t)) {
                    if (lc > 0 && n < 3) { q[n++] = next_word++; lc--; }
                    if (!started && (n == 3 || (lc == 0 && n > 0))) {
                        started = 1;
                        if (!readingB || sercnt < 0) sercnt = 0;
                    }
                }
            } else if (what == 1) {
                if (sercnt == 0) {
                    wout_valid = 0;
                    if (active && started && n == 0 && lc == 0) active = 0;
                    else if (active && started && n > 0) {
                        q[0] = q[1]; q[1] = q[2]; n--; wout_valid = 1; seen = 0;
                    }
                }
            } else if (t >= dph && (t - dph) % P == 0 && wout_valid) {
                if (seen) twice++;
                seen = 1;
            }
        }
        if (sercnt >= 0) {
            if (active || wout_valid) sercnt = (sercnt + 1) % P;
            else sercnt = -1;
        }
    }
    return twice;
}
