/* den_kernels.h - the per-word Denise kernels of den_word_bench.c (S1 scalar, N1/N2 NEON), shared with kern_board.c for the board compiler's static counts.
 * RESEARCH prototype, never in src/. Needs <stdint.h>, <string.h>; the NEON part needs <arm_neon.h> (DK_NO_NEON drops it). */
#ifndef DEN_KERNELS_H
#define DEN_KERNELS_H
/* ---------------------------------------------------------------- S1: best scalar per-word kernel */
static uint64_t k_spread8[256];            /* byte b -> eight byte lanes, lane j = bit (7 - j) of b : pixel order, MSB first */
static void init_tables(void)
{
    unsigned b, j;
    for (b = 0; b < 256; b++) { uint64_t v = 0; for (j = 0; j < 8; j++) v |= (uint64_t)((b >> (7 - j)) & 1u) << (8 * j); k_spread8[b] = v; }
}
/* per-palette table: the final colour for a 6-bit code, for the ordinary path (code & 31) and EHB (bit 5 halves) */
typedef struct { _Alignas(16) uint16_t tab[64]; _Alignas(16) uint8_t lo[64], hi[64]; } ptab_t;
static void build_ptab(ptab_t *t, const uint16_t colour[32], int ehb)
{
    unsigned c;
    for (c = 0; c < 64; c++) {
        uint16_t rgb = colour[c & 31u];
        if (ehb && (c & 32u)) rgb = (uint16_t)((rgb >> 1) & 0x0777u);
        t->tab[c] = rgb; t->lo[c] = (uint8_t)rgb; t->hi[c] = (uint8_t)(rgb >> 8);
    }
}
typedef struct { uint8_t code[16]; uint16_t rgb[16]; uint8_t den_out; } kw_out_t;   /* per PIXEL (16 of them) */

__attribute__((noinline))
static void s1_word(const uint16_t w[6], unsigned shown, const ptab_t *pt, kw_out_t *o)
{
    uint64_t c0 = 0, c1 = 0; unsigned i, j; uint8_t out = 0;
    for (i = 0; i < 6; i++) {
        uint64_t s0 = k_spread8[w[i] >> 8], s1 = k_spread8[w[i] & 0xFFu];
        if (i < shown) { c0 |= s0 << i; c1 |= s1 << i; }
        out = (uint8_t)(out | ((w[i] & 1u) << i));
    }
    memcpy(o->code, &c0, 8); memcpy(o->code + 8, &c1, 8);
    for (j = 0; j < 16; j++) o->rgb[j] = pt->tab[o->code[j]];
    o->den_out = out;
}

#ifndef DK_NO_NEON
/* ---------------------------------------------------------------- N1: NEON, 64-entry (EHB-capable) table: 4-register TBL */
static const uint8_t k_idx[6][16] = {
    {1,1,1,1,1,1,1,1, 0,0,0,0,0,0,0,0}, {3,3,3,3,3,3,3,3, 2,2,2,2,2,2,2,2}, {5,5,5,5,5,5,5,5, 4,4,4,4,4,4,4,4},
    {7,7,7,7,7,7,7,7, 6,6,6,6,6,6,6,6}, {9,9,9,9,9,9,9,9, 8,8,8,8,8,8,8,8}, {11,11,11,11,11,11,11,11, 10,10,10,10,10,10,10,10}};
static const uint8_t k_bitm[16] = {0x80,0x40,0x20,0x10,8,4,2,1, 0x80,0x40,0x20,0x10,8,4,2,1};

static inline uint8x16_t neon_codes(const uint16_t w[8], unsigned shown)     /* w: 6 words + 2 pad (16 bytes readable) */
{
    uint8x16_t pv = vld1q_u8((const uint8_t *)w), bm = vld1q_u8(k_bitm), code = vdupq_n_u8(0);
    switch (shown) {   /* unrolled by the compiler; every plane is tbl, tst, and, orr */
    case 6: code = vorrq_u8(code, vandq_u8(vtstq_u8(vqtbl1q_u8(pv, vld1q_u8(k_idx[5])), bm), vdupq_n_u8(32))); /* fallthrough */
    case 5: code = vorrq_u8(code, vandq_u8(vtstq_u8(vqtbl1q_u8(pv, vld1q_u8(k_idx[4])), bm), vdupq_n_u8(16))); /* fallthrough */
    case 4: code = vorrq_u8(code, vandq_u8(vtstq_u8(vqtbl1q_u8(pv, vld1q_u8(k_idx[3])), bm), vdupq_n_u8(8)));  /* fallthrough */
    case 3: code = vorrq_u8(code, vandq_u8(vtstq_u8(vqtbl1q_u8(pv, vld1q_u8(k_idx[2])), bm), vdupq_n_u8(4)));  /* fallthrough */
    case 2: code = vorrq_u8(code, vandq_u8(vtstq_u8(vqtbl1q_u8(pv, vld1q_u8(k_idx[1])), bm), vdupq_n_u8(2)));  /* fallthrough */
    case 1: code = vorrq_u8(code, vandq_u8(vtstq_u8(vqtbl1q_u8(pv, vld1q_u8(k_idx[0])), bm), vdupq_n_u8(1)));  /* fallthrough */
    default: break;
    }
    return code;
}
static inline uint8_t neon_den_out(const uint16_t w[8])
{
    uint8_t out = 0; unsigned i; for (i = 0; i < 6; i++) out = (uint8_t)(out | ((w[i] & 1u) << i)); return out;   /* scalar: 6 ands/orrs, same as S1 */
}

__attribute__((noinline))
static void n1_word(const uint16_t w[8], unsigned shown, const ptab_t *pt, kw_out_t *o)
{
    uint8x16_t code = neon_codes(w, shown);
    uint8x16x4_t lo = vld1q_u8_x4(pt->lo), hi = vld1q_u8_x4(pt->hi);
    uint8x16_t l = vqtbl4q_u8(lo, code), h = vqtbl4q_u8(hi, code);
    vst1q_u8(o->code, code);
    vst1q_u16(o->rgb, vreinterpretq_u16_u8(vzip1q_u8(l, h)));
    vst1q_u16(o->rgb + 8, vreinterpretq_u16_u8(vzip2q_u8(l, h)));
    o->den_out = neon_den_out(w);
}

/* N2: ordinary path only (cpath 0, 32-entry palette): 2-register TBL, index & 31 */
__attribute__((noinline))
static void n2_word(const uint16_t w[8], unsigned shown, const ptab_t *pt, kw_out_t *o)
{
    uint8x16_t code = neon_codes(w, shown);
    uint8x16x2_t lo = vld1q_u8_x2(pt->lo), hi = vld1q_u8_x2(pt->hi);
    uint8x16_t ix = vandq_u8(code, vdupq_n_u8(31));
    uint8x16_t l = vqtbl2q_u8(lo, ix), h = vqtbl2q_u8(hi, ix);
    vst1q_u8(o->code, code);
    vst1q_u16(o->rgb, vreinterpretq_u16_u8(vzip1q_u8(l, h)));
    vst1q_u16(o->rgb + 8, vreinterpretq_u16_u8(vzip2q_u8(l, h)));
    o->den_out = neon_den_out(w);
}

#endif
#endif
