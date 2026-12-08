/* draw_cmp.c - SIMD-more RESEARCH prototype (no Gate, no src/ change): the presentation draw's pixel expansion (src/hal/rpi4/am_fb_rpi4.c fb_head_quads1/2,
 * expand_12_to_xrgb8888, g_xrgb_lut) as today's general-register form against a NEON form that expands by arithmetic (one TBL per nibble class), 8 pixels a pass.
 * EXACT: the differential covers EVERY 16-bit source value (the draw masks & 0x0FFF). Static instruction counts are taken with the board compiler
 * (-O3 -mcpu=cortex-a72, the NEON form WITHOUT -mgeneral-regs-only: a research datum, the image's scan forbids it). The draw is store/refill-bound on the board
 * (R0581 round3_design 3.2/3.4, PMU), which instruction counts do not see: this file bounds the ISSUE side only.
 * build host: gcc -O3 -DHOSTTEST draw_cmp.c -o draw_cmp  ;  board: aarch64-none-elf-gcc -O3 -mcpu=cortex-a72 -ffreestanding -fno-builtin -S draw_cmp.c */
#include <stdint.h>
#include <string.h>
#include <arm_neon.h>
uint32_t g_xrgb_lut[4096] __attribute__((aligned(64)));
static uint32_t expand_12(uint16_t c) { uint32_t r4=(c>>8)&0xF,g4=(c>>4)&0xF,b4=c&0xF; return (r4|(r4<<4)) | ((g4|(g4<<4))<<8) | ((b4|(b4<<4))<<16); }
void lut_init(void) { for (unsigned c = 0; c < 4096; c++) g_xrgb_lut[c] = expand_12((uint16_t)c); }

/* today (verbatim logic of fb_head_quads2: one 16-byte store per quad, the same quad to both rows) */
void quads2_scalar(volatile uint8_t *row, volatile uint8_t *row2, const uint16_t *src, uint32_t n)
{
    const uint16_t *s = src, *e = src + (n & ~3u); volatile uint8_t *d = row, *d2 = row2;
    while (s != e) {
        uint64_t a = (uint64_t)g_xrgb_lut[s[0] & 0x0FFFu] | ((uint64_t)g_xrgb_lut[s[1] & 0x0FFFu] << 32);
        uint64_t b = (uint64_t)g_xrgb_lut[s[2] & 0x0FFFu] | ((uint64_t)g_xrgb_lut[s[3] & 0x0FFFu] << 32);
        unsigned __int128 q = (unsigned __int128)a | ((unsigned __int128)b << 64);
        *(volatile unsigned __int128 *)d = q; *(volatile unsigned __int128 *)d2 = q;
        s += 4; d += 16; d2 += 16;
    }
}
/* NEON: 8 pixels a pass, expansion by arithmetic (no table in memory) */
static const uint8_t k_x17[16] = {0,17,34,51,68,85,102,119,136,153,170,187,204,221,238,255};
static const uint8_t k_sh0[16] = {1,16,0,0xFF, 3,18,2,0xFF, 5,20,4,0xFF, 7,22,6,0xFF};      /* pixel bytes [R,G,B,0]: R = A odd byte, G = B even byte, B = A even byte */
static const uint8_t k_sh1[16] = {9,24,8,0xFF, 11,26,10,0xFF, 13,28,12,0xFF, 15,30,14,0xFF};
void quads2_neon(volatile uint8_t *row, volatile uint8_t *row2, const uint16_t *src, uint32_t n)
{
    uint8x16_t t17 = vld1q_u8(k_x17), s0 = vld1q_u8(k_sh0), s1 = vld1q_u8(k_sh1);
    uint8x16_t mlo = vdupq_n_u8(0x0F);
    uint32_t i;
    for (i = 0; i + 8 <= (n & ~7u); i += 8) {
        uint16x8_t c = vandq_u16(vld1q_u16(src + i), vdupq_n_u16(0x0FFF));
        uint8x16_t v = vreinterpretq_u8_u16(c);
        uint8x16_t A = vqtbl1q_u8(t17, vandq_u8(v, mlo));                  /* even: b8, odd: r8 */
        uint8x16_t B = vqtbl1q_u8(t17, vandq_u8(vshrq_n_u8(v, 4), mlo));  /* even: g8 */
        uint8x16x2_t AB = {{A, B}};
        uint8x16_t p0 = vqtbl2q_u8(AB, s0), p1 = vqtbl2q_u8(AB, s1);
        vst1q_u8((uint8_t *)row + 4 * i, p0);      vst1q_u8((uint8_t *)row + 4 * i + 16, p1);
        vst1q_u8((uint8_t *)row2 + 4 * i, p0);     vst1q_u8((uint8_t *)row2 + 4 * i + 16, p1);
    }
}
#ifdef HOSTTEST
#include <stdio.h>
#include <time.h>
static uint16_t src[65536]; static uint8_t o1[2][4 * 65536] __attribute__((aligned(16))), o2[2][4 * 65536] __attribute__((aligned(16)));
int main(void) {
    lut_init(); for (unsigned i = 0; i < 65536; i++) src[i] = (uint16_t)i;
    quads2_scalar(o1[0], o1[1], src, 65536); quads2_neon(o2[0], o2[1], src, 65536);
    printf("DRAW expansion differential over every 16-bit source value (both rows): %s\n", (!memcmp(o1[0], o2[0], 4 * 65536) && !memcmp(o1[1], o2[1], 4 * 65536)) ? "0 mismatches" : "MISMATCH");
    return 0; }
#endif
