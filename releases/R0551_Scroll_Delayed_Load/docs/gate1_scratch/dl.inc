/* R0551 GATE 1 SCRATCH INSTRUMENT (not in the tree): the scroll as a delayed load, queue form. */
#include <stdint.h>
#include <stdlib.h>
#define DLQ 3
typedef struct { uint16_t w[6]; int c; int alive[2]; } dl_ent_t;
typedef struct { dl_ent_t e[DLQ]; int n; int srl[2]; } dl_t;
static dl_t dl;
static uint32_t dl_hh;
static int dl_phi = -1, dl_phih = -1, dl_hmask = 1, dl_mut = 0, dl_extra = 0, dl_stale = 68;
static void dl_opts(void) {
    if (dl_phi < 0) { const char *e = getenv("DL_PHI"); dl_phi = e ? atoi(e) : 0;
                      e = getenv("DL_PHIH"); dl_phih = e ? atoi(e) : dl_phi;
                      e = getenv("DL_MUT"); dl_mut = e ? atoi(e) : 0;
                      e = getenv("DL_HMASK"); dl_hmask = e ? atoi(e) : 1;
                      e = getenv("DL_EXTRA"); dl_extra = e ? atoi(e) : 0;
                      e = getenv("DL_STALE"); dl_stale = e ? atoi(e) : 68; }
}
static void dl_reset(void) { memset(&dl, 0, sizeof dl); dl_hh = 0u; }
static int dl_busy(void) { return dl.n > 0 || dl.srl[0] || dl.srl[1]; }
static void dl_arrive(const uint16_t *w) {
    int i;
    if (dl.n == (dl_mut == 3 ? 1 : DLQ)) {
        if (dl_mut == 8) return;
        for (i = 1; i < DLQ; i++) { dl.e[i-1] = dl.e[i]; }
        dl.n--;
    }
    for (i = 0; i < 6; i++) dl.e[dl.n].w[i] = w[i];
    dl_opts(); dl.e[dl.n].c = -dl_extra; dl.e[dl.n].alive[0] = dl.e[dl.n].alive[1] = 1; dl.n++;
}
static void dl_shift(uint16_t sr[6], uint64_t hist[6], uint8_t *sr_left, uint8_t *outp,
                     int hires, uint8_t bpu, uint8_t pf1h, uint8_t pf2h, uint8_t bq[4]) {
    static const uint32_t k_spread[16] = {
        0x00000000u, 0x01000000u, 0x00010000u, 0x01010000u,
        0x00000100u, 0x01000100u, 0x00010100u, 0x01010100u,
        0x00000001u, 0x01000001u, 0x00010001u, 0x01010001u,
        0x00000101u, 0x01000101u, 0x00010101u, 0x01010101u };
    int W;
    int hires_in = hires;
    unsigned shown = (bpu == 7u) ? 0u : (unsigned)bpu;
    uint32_t lanes = 0u;
    uint8_t out = *outp;
    unsigned fieldv[6] = {0,0,0,0,0,0};
    int q, i, P, j;
    dl_opts();
    for (q = 0; q < 4; q++) {
        int d[2];
        dl_hh = (dl_hh << 1) | (hires_in ? 1u : 0u);
        hires = (dl_mut == 11) ? (int)((dl_hh >> 6) & 1u) : hires_in;   /* M11: the shift rate follows BPLCON0 6 periods late */
        W = hires ? 16 : 32;
        d[0] = pf1h; d[1] = pf2h;
        if (hires && dl_hmask) { d[0] &= 7; d[1] &= 7; }
        if (dl_mut == 9) { d[0] &= 7; d[1] &= 7; }
        if (dl_mut == 4) { d[1] = d[0]; }
        for (P = 0; P < 2; P++) {
            for (j = 0; j < dl.n; j++) {
                dl_ent_t *en = &dl.e[j];
                int tgt = 2 * d[P] + (hires ? dl_phih : dl_phi);
                if (dl_mut == 6 && en->alive[P] && en->c > tgt && ((en->c - tgt) % W) != 0) { en->alive[P] = 0; }
                if (en->alive[P] && en->c >= tgt && (dl_mut == 2 || ((en->c - tgt) % W) == 0)) {
                    for (i = P; i < 6; i += 2) sr[i] = en->w[i];
                    dl.srl[P] = 16; en->alive[P] = 0;
                    if (dl_mut == 20) { int jj; for (jj = 0; jj < j; jj++) { dl.e[jj].alive[0] = 0; dl.e[jj].alive[1] = 0; } } else if (dl_mut == 21) { if (j > 0) dl.e[j-1].alive[P] = 0; } else if (dl_mut != 13) { int jj; for (jj = 0; jj < j; jj++) dl.e[jj].alive[P] = 0; }
                }
            }
        }
        if (hires || (q & 1) == 0) {
            out = 0;
            for (i = 0; i < 6; i++) {
                P = i & 1;
                if (dl.srl[P] > 0) { out |= (uint8_t)(((sr[i] >> 15) & 1u) << i); sr[i] = (uint16_t)(sr[i] << 1); }
            }
            for (P = 0; P < 2; P++) { if (dl.srl[P] > 0) { dl.srl[P]--; } }
        }
        for (i = 0; i < 6; i++) {
            hist[i] = (hist[i] << 1) | (uint64_t)((out >> i) & 1u);
            if ((unsigned)i < shown) {
                unsigned bit = (unsigned)((hist[i] >> (unsigned)(6 - (hires ? dl_phih : dl_phi))) & 1u);
                fieldv[i] |= bit << (3 - q);
            }
        }
        for (j = 0; j < dl.n; j++) dl.e[j].c++;
        /* drop dead or stale entries from the head */
        while (dl.n > 0 && ((!dl.e[0].alive[0] && !dl.e[0].alive[1]) || dl.e[0].c > dl_stale)) {
            for (i = 1; i < dl.n; i++) { dl.e[i-1] = dl.e[i]; }
            dl.n--;
        }
    }
    for (i = 0; i < 6; i++) if ((unsigned)i < shown) lanes |= k_spread[fieldv[i]] << i;
    *outp = out;
    *sr_left = (uint8_t)(dl.srl[0] > dl.srl[1] ? dl.srl[0] : dl.srl[1]);
    bq[0] = (uint8_t)(lanes & 0xFFu); bq[1] = (uint8_t)((lanes >> 8) & 0xFFu);
    bq[2] = (uint8_t)((lanes >> 16) & 0xFFu); bq[3] = (uint8_t)((lanes >> 24) & 0xFFu);
}
