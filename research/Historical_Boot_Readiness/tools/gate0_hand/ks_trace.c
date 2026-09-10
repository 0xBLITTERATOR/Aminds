/* R0449 Gate 0 host investigation instrument (scratchpad only, not part of the
 * repository). Extends research/Historical_Boot_Readiness/tools/ks_dryrun_nodisk.c:
 * runs the ROM image for N PAL frames and logs CHANGES of the chipset/CIA state
 * sampled after every CPU step (there is no write hook in the model), blitter
 * starts/completions, interrupt entries, the copper PC histogram, the bitmap's
 * checksum per frame, and a fine PC histogram of the steady-state loop with the
 * opcode words at each PC (for hand decoding against the PRM).
 *
 * usage: ks_trace <rom> <frames> <mode> [ppm-prefix]
 *   mode letters (combine): c = CIA-A PA2 (CHNG*) low   t = PA4 (TK0*) low
 *                           r = PA5 (RDY*) low          w = PA3 (WPRO*) low
 *                           z = feed zero words into the disk read DMA while armed
 *                           - = none (original idle levels)
 *   env KS_HIST_FROM=<frame>  start the fine PC histogram at that frame (default frames-100)
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_chipset.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_timing.h"

static am_machine_t g_m;
static unsigned char g_rom[262144];
static uint16_t g_frame[312][912];
static unsigned long g_frames;
static uint32_t g_rom_hist[131072];      /* one counter per even ROM address */
static uint32_t g_ram_hist[262144];      /* one counter per even chip-RAM address (PC) */
static uint32_t g_cop_hist[262144];      /* one counter per even chip-RAM address (cop_pc) */
static uint32_t g_ring[65536]; static unsigned g_ring_n;
static unsigned g_hist_from;
static unsigned g_cur_frame;
static void write_png_rgb(const char *path, const unsigned char *rgb, unsigned w, unsigned h)
{   /* PPM despite the name; converted to PNG afterwards with ppm2png.py */
    FILE *f = fopen(path, "wb"); if (!f) return; fprintf(f, "P6\n%u %u\n255\n", w, h); fwrite(rgb, 1, (size_t)w * h * 3u, f); fclose(f);
}
static uint16_t peek16(uint32_t a);
/* planes at 5AC2/7A02 -> 640x400 PNG (2x), colours: 0 white, 1 black, 2 blue, 3 grey (the final palette seen) */
static void render_planes(const char *path)
{
    static unsigned char rgb[640 * 400 * 3]; unsigned x, y;
    for (y = 0; y < 200; y++) for (x = 0; x < 320; x++) {
        uint32_t off = y * 40u + (x >> 3); unsigned bit = 7u - (x & 7u); unsigned p1 = (peek16((0x5AC2u + off) & ~1u) >> (((0x5AC2u + off) & 1u) ? bit : bit + 8u)) & 1u; unsigned p2 = (peek16((0x7A02u + off) & ~1u) >> (((0x7A02u + off) & 1u) ? bit : bit + 8u)) & 1u;
        unsigned c = p1 | (p2 << 1); unsigned char r = 255, g = 255, b = 255; if (c == 1) { r = g = b = 0; } else if (c == 2) { r = 0x77; g = 0x77; b = 0xCC; } else if (c == 3) { r = g = b = 0xBB; }
        { unsigned dx, dy; for (dy = 0; dy < 2; dy++) for (dx = 0; dx < 2; dx++) { unsigned char *q = rgb + ((y * 2 + dy) * 640 + x * 2 + dx) * 3; q[0] = r; q[1] = g; q[2] = b; } }
    }
    write_png_rgb(path, rgb, 640, 400);
}
static uint16_t peek16(uint32_t a);
static uint32_t g_blk[512]; static unsigned long g_scan_ret, g_drv_ret;
static uint32_t blk_sum(uint32_t base){ uint32_t s=0,i; for(i=0;i<1024;i+=2) s=s*31u+peek16(base+i); return s; }
static unsigned bits_in(uint32_t a, uint32_t bytes){ unsigned n=0; uint32_t i; for(i=0;i<bytes;i+=2){ uint16_t w=peek16(a+i); while(w){ n+=w&1u; w>>=1; } } return n; }

#define LINE_CCK 227u

static void on_line(void *ctx, const am_display_line_t *l)
{
    unsigned i; (void)ctx;
    if (l->vpos < 312) for (i = 0; i < l->units && i < 912; i++) g_frame[l->vpos][i] = l->colour[i];
}
static void on_frame(void *ctx) { (void)ctx; g_frames++; }

static void dump_ppm(const char *path)
{
    FILE *f = fopen(path, "wb"); unsigned y, x;
    if (!f) return;
    fprintf(f, "P6\n912 312\n255\n");
    for (y = 0; y < 312; y++) for (x = 0; x < 912; x++) {
        uint16_t c = g_frame[y][x];
        unsigned char rgb[3] = { (unsigned char)(((c >> 8) & 15) * 17), (unsigned char)(((c >> 4) & 15) * 17), (unsigned char)((c & 15) * 17) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static uint16_t peek16(uint32_t a) { uint16_t w = 0; (void)am_memory_storage_read16(&g_m.memory, a, &w); return w; }
static uint32_t peek32(uint32_t a) { return ((uint32_t)peek16(a) << 16) | peek16(a + 2); }
static uint16_t rom16(uint32_t pc) { uint32_t o = pc - 0xFC0000u; return (uint16_t)((g_rom[o] << 8) | g_rom[o + 1]); }

/* ---- sampled register set ---- */
enum {
    R_DMACON, R_INTENA, R_INTREQ, R_ADKCON,
    R_BPLCON0, R_BPLCON1, R_BPLCON2, R_BPL1MOD, R_BPL2MOD,
    R_BPL1PT, R_BPL2PT, R_BPL3PT, R_BPL4PT, R_BPL5PT, R_BPL6PT,
    R_DIWSTRT, R_DIWSTOP, R_DDFSTRT, R_DDFSTOP,
    R_COP1LC, R_COP2LC, R_COPCON,
    R_COLOR00, R_COLOR01, R_COLOR02, R_COLOR03, R_COLOR17,
    R_SPR0PT, R_SPR1PT,
    R_DSKPT, R_DSKLEN, R_DSKSYNC, R_DSKACT,
    R_CIAA_PRA, R_CIAA_PRB, R_CIAA_DDRA, R_CIAA_DDRB, R_CIAA_CRA, R_CIAA_CRB, R_CIAA_ICRM, R_CIAA_TAL, R_CIAA_TBL, R_CIAA_ALARM,
    R_CIAB_PRA, R_CIAB_PRB, R_CIAB_DDRA, R_CIAB_DDRB, R_CIAB_CRA, R_CIAB_CRB, R_CIAB_ICRM, R_CIAB_TAL, R_CIAB_TBL, R_CIAB_ALARM,
    R_CIAA_TODRUN, R_CIAB_TODRUN, R_CIAB_TODVAL_STOPPED,
    R_VEC_L1, R_VEC_L2, R_VEC_L3, R_VEC_L4, R_VEC_L5, R_VEC_L6,
    R_N
};
static const char *g_rname[R_N] = {
    "DMACON", "INTENA", "INTREQ", "ADKCON",
    "BPLCON0", "BPLCON1", "BPLCON2", "BPL1MOD", "BPL2MOD",
    "BPL1PT", "BPL2PT", "BPL3PT", "BPL4PT", "BPL5PT", "BPL6PT",
    "DIWSTRT", "DIWSTOP", "DDFSTRT", "DDFSTOP",
    "COP1LC", "COP2LC", "COPCON",
    "COLOR00", "COLOR01", "COLOR02", "COLOR03", "COLOR17",
    "SPR0PT", "SPR1PT",
    "DSKPT", "DSKLEN", "DSKSYNC", "DSK_ACTIVE",
    "CIAA.PRA", "CIAA.PRB", "CIAA.DDRA", "CIAA.DDRB", "CIAA.CRA", "CIAA.CRB", "CIAA.ICRMASK", "CIAA.TA.LATCH", "CIAA.TB.LATCH", "CIAA.ALARM",
    "CIAB.PRA", "CIAB.PRB", "CIAB.DDRA", "CIAB.DDRB", "CIAB.CRA", "CIAB.CRB", "CIAB.ICRMASK", "CIAB.TA.LATCH", "CIAB.TB.LATCH", "CIAB.ALARM",
    "CIAA.TODRUN", "CIAB.TODRUN", "CIAB.TOD(when stopped)",
    "VEC$64(L1)", "VEC$68(L2)", "VEC$6C(L3)", "VEC$70(L4)", "VEC$74(L5)", "VEC$78(L6)"
};
static void sample(uint32_t *v)
{
    am_chipset_t *c = &g_m.chipset;
    v[R_DMACON] = c->dmacon; v[R_INTENA] = c->intena; v[R_INTREQ] = c->intreq; v[R_ADKCON] = c->adkcon;
    v[R_BPLCON0] = c->bplcon0; v[R_BPLCON1] = c->bplcon1; v[R_BPLCON2] = c->bplcon2; v[R_BPL1MOD] = c->bpl1mod; v[R_BPL2MOD] = c->bpl2mod;
    v[R_BPL1PT] = c->bpl_pt[0]; v[R_BPL2PT] = c->bpl_pt[1]; v[R_BPL3PT] = c->bpl_pt[2]; v[R_BPL4PT] = c->bpl_pt[3]; v[R_BPL5PT] = c->bpl_pt[4]; v[R_BPL6PT] = c->bpl_pt[5];
    v[R_DIWSTRT] = c->diwstrt; v[R_DIWSTOP] = c->diwstop; v[R_DDFSTRT] = c->ddfstrt; v[R_DDFSTOP] = c->ddfstop;
    v[R_COP1LC] = c->cop1lc; v[R_COP2LC] = c->cop2lc; v[R_COPCON] = c->copcon;
    v[R_COLOR00] = c->den_color[0]; v[R_COLOR01] = c->den_color[1]; v[R_COLOR02] = c->den_color[2]; v[R_COLOR03] = c->den_color[3]; v[R_COLOR17] = c->den_color[17];
    v[R_SPR0PT] = c->spr_pt[0]; v[R_SPR1PT] = c->spr_pt[1];
    v[R_DSKPT] = c->dsk_pt; v[R_DSKLEN] = c->dsk_len; v[R_DSKSYNC] = c->dsk_sync; v[R_DSKACT] = c->dsk_active;
    v[R_CIAA_PRA] = c->cia_a.pra; v[R_CIAA_PRB] = c->cia_a.prb; v[R_CIAA_DDRA] = c->cia_a.ddra; v[R_CIAA_DDRB] = c->cia_a.ddrb;
    v[R_CIAA_CRA] = c->cia_a.cra; v[R_CIAA_CRB] = c->cia_a.crb; v[R_CIAA_ICRM] = c->cia_a.icr_mask; v[R_CIAA_TAL] = c->cia_a.ta.latch; v[R_CIAA_TBL] = c->cia_a.tb.latch; v[R_CIAA_ALARM] = c->cia_a.alarm;
    v[R_CIAB_PRA] = c->cia_b.pra; v[R_CIAB_PRB] = c->cia_b.prb; v[R_CIAB_DDRA] = c->cia_b.ddra; v[R_CIAB_DDRB] = c->cia_b.ddrb;
    v[R_CIAB_CRA] = c->cia_b.cra; v[R_CIAB_CRB] = c->cia_b.crb; v[R_CIAB_ICRM] = c->cia_b.icr_mask; v[R_CIAB_TAL] = c->cia_b.ta.latch; v[R_CIAB_TBL] = c->cia_b.tb.latch; v[R_CIAB_ALARM] = c->cia_b.alarm;
    v[R_CIAA_TODRUN] = c->cia_a.tod_running; v[R_CIAB_TODRUN] = c->cia_b.tod_running; v[R_CIAB_TODVAL_STOPPED] = c->cia_b.tod_running ? 0xFFFFFFu : c->cia_b.tod;
    v[R_VEC_L1] = peek32(0x64); v[R_VEC_L2] = peek32(0x68); v[R_VEC_L3] = peek32(0x6C); v[R_VEC_L4] = peek32(0x70); v[R_VEC_L5] = peek32(0x74); v[R_VEC_L6] = peek32(0x78);
}

/* change-log with repeat suppression: identical (reg, old, new) transitions after the 3rd are counted, not printed */
static uint32_t g_last_old[R_N], g_last_new[R_N]; static unsigned long g_rep[R_N];
static unsigned long g_intreq_rise[16], g_intreq_fall[16], g_icra_rise[8], g_icrb_rise[8];
static uint8_t g_prev_icra, g_prev_icrb;
static unsigned long g_int_entry[8];
static unsigned long g_blits, g_blit_done; static uint8_t g_prev_bbusy;
static unsigned long long g_blit_start_cck;
static unsigned long g_printed_intreq;

static void stamp(unsigned long long cck, uint32_t pc)
{
    unsigned long long inframe = cck % AM_TIMING_CCK_PER_FRAME_PAL;
    printf("[f%4u v%3llu cck=%10llu pc=%06X] ", g_cur_frame, inframe / LINE_CCK, cck, (unsigned)pc);
}

static void log_change(int r, uint32_t o, uint32_t n, unsigned long long cck, uint32_t pc)
{
    if (r == R_INTREQ) {
        unsigned b; for (b = 0; b < 16; b++) { unsigned ob = (o >> b) & 1u, nb = (n >> b) & 1u; if (!ob && nb) g_intreq_rise[b]++; if (ob && !nb) g_intreq_fall[b]++; }
        if (g_printed_intreq < 60) { g_printed_intreq++; stamp(cck, pc); printf("INTREQ %04X -> %04X\n", o, n); }
        return;
    }
    if (g_last_old[r] == o && g_last_new[r] == n && g_rep[r] >= 3) { g_rep[r]++; return; }
    if (g_last_old[r] == o && g_last_new[r] == n) g_rep[r]++; else { g_last_old[r] = o; g_last_new[r] = n; g_rep[r] = 1; }
    stamp(cck, pc);
    if (pc >= 0xFC0000u && pc < 0x1000000u)
        printf("%-13s %06X -> %06X   (opc %04X %04X %04X %04X)\n", g_rname[r], o, n, rom16(pc), rom16(pc + 2), rom16(pc + 4), rom16(pc + 6));
    else
        printf("%-13s %06X -> %06X   (opc %04X %04X %04X %04X, RAM)\n", g_rname[r], o, n, peek16(pc), peek16(pc + 2), peek16(pc + 4), peek16(pc + 6));
}

static void dump_list(const char *tag, uint32_t a, unsigned words)
{
    unsigned k; printf("%s @%06X:", tag, (unsigned)a);
    for (k = 0; k < words; k++) { if (k % 16 == 0) printf("\n   %06X:", (unsigned)(a + 2u * k)); printf(" %04X", peek16(a + 2u * k)); }
    printf("\n");
}

static uint32_t bitmap_sum(uint32_t a, uint32_t bytes, unsigned *nonzero)
{
    uint32_t s = 0, i; unsigned nz = 0;
    for (i = 0; i < bytes; i += 2) { uint16_t w = peek16(a + i); s = s * 31u + w; if (w) nz++; }
    *nonzero = nz; return s;
}

int main(int argc, char **argv)
{
    am_machine_t *m = &g_m; FILE *f; size_t n; unsigned frames, fr; am_display_sink_t sink;
    unsigned long long limit, steps = 0, stopped_steps = 0, last_feed = 0; unsigned i; char path[256];
    uint32_t prev[R_N], cur[R_N]; const char *mode; int feed_zero = 0;
    uint32_t bm_addr = 0; uint32_t bm_sum = 0; unsigned bm_changes = 0;
    if (argc < 4) { fprintf(stderr, "usage: %s rom frames mode [ppm-prefix]\n", argv[0]); return 1; }
    frames = (unsigned)atoi(argv[2]); mode = argv[3];
    g_hist_from = getenv("KS_HIST_FROM") ? (unsigned)atoi(getenv("KS_HIST_FROM")) : (frames > 100 ? frames - 100 : 0);
    f = fopen(argv[1], "rb"); if (!f) return 1; n = fread(g_rom, 1, sizeof g_rom, f); fclose(f);
    if (am_machine_init(m) != AM_OK) return 1;
    if (am_memory_load_rom(&m->memory, g_rom, (uint32_t)n) != AM_OK) { fprintf(stderr, "load_rom refused\n"); return 2; }
    if (am_machine_reset(m) != AM_OK) return 1;
    sink.on_line = on_line; sink.on_frame = on_frame; sink.ctx = NULL;
    (void)am_machine_attach_display_sink(m, &sink);
    {
        uint8_t clr = 0;
        if (strchr(mode, 'c')) clr |= 0x04; if (strchr(mode, 'w')) clr |= 0x08; if (strchr(mode, 't')) clr |= 0x10; if (strchr(mode, 'r')) clr |= 0x20;
        if (strchr(mode, 'z')) feed_zero = 1;
        m->chipset.cia_a.port_a_input = (uint8_t)(m->chipset.cia_a.port_a_input & (uint8_t)~clr);
        printf("mode=%s  CIA-A port_a_input=%02X  feed_zero=%d  hist_from=frame %u\n", mode, m->chipset.cia_a.port_a_input, feed_zero, g_hist_from);
    }
    sample(prev);
    for (fr = 1; fr <= frames; fr++) {
        g_cur_frame = fr;
        limit = (unsigned long long)fr * AM_TIMING_CCK_PER_FRAME_PAL;
        while (m->timing.cck < limit) {
            uint32_t pc = m->cpu.pc; unsigned long long cck = m->timing.cck;
            if (m->cpu.stopped) stopped_steps++;
            else {
                if (fr >= g_hist_from) {
                    g_ring[g_ring_n++ & 65535u] = pc;
                    if (pc >= 0xFC0000u && pc < 0x1000000u) g_rom_hist[(pc - 0xFC0000u) >> 1]++;
                    else if (pc < 0x80000u) g_ram_hist[pc >> 1]++;
                }
                /* interrupt entry: this step starts at an autovector target (L1..L6) */
                { int lv; for (lv = 1; lv <= 6; lv++) if (pc == prev[R_VEC_L1 + lv - 1] && pc != 0) g_int_entry[lv]++; }
            }
            {   /* strap -> graphics calls (JSR d16(A6) sites inside strap, rom+283E0..28D6C): args by the register convention D0/D1/D2, A0/A1 (HYPOTHESIS: standard LVO table; RKRM absent) */
                static unsigned long ncall; const char *nm = NULL;
                if (pc == 0xFE88DCu) nm = "Move(-240) x=D0 y=D1"; else if (pc == 0xFE8918u) nm = "Draw(-246) x=D0 y=D1"; else if (pc == 0xFE8904u) nm = "Flood(-330) x=D0 y=D1 mode=D2";
                else if (pc == 0xFE86CEu) nm = "PolyDraw(-336) n=D0 A0=array"; else if (pc == 0xFE88CEu || pc == 0xFE88F4u || pc == 0xFE8926u) nm = "SetAPen(-342) pen=D0"; else if (pc == 0xFE88A8u) nm = "SetDrMd(-354) mode=D0";
                if (nm) { ncall++; if (ncall <= 600) { stamp(cck, pc); printf("CALL #%lu %s  D0=%08X D1=%08X D2=%08X A0=%06X A1=%06X\n", ncall, nm, m->cpu.d[0], m->cpu.d[1], m->cpu.d[2], m->cpu.a[0], m->cpu.a[1]); if (pc == 0xFE86CEu) { unsigned k; printf("   poly:"); for (k = 0; k < (m->cpu.d[0] & 0xFFFFu) && k < 64; k++) printf(" (%d,%d)", (int16_t)peek16(m->cpu.a[0] + 4u * k), (int16_t)peek16(m->cpu.a[0] + 4u * k + 2u)); printf("\n"); } } }
            }
            if (pc == 0xFCC2DEu) { g_scan_ret++; if (g_scan_ret <= 24 || (g_scan_ret % 1000) == 0) { stamp(cck, pc); printf("SCAN-RET #%lu D0=%08X D1=%04X D2(x)=%04X D3=%04X D4=%04X D5=%04X D6=%08X A1=%06X A2=%06X [12(A2)=%04X 14(A2)=%04X] A5=%06X\n", g_scan_ret, m->cpu.d[0], m->cpu.d[1]&0xFFFF, m->cpu.d[2]&0xFFFF, m->cpu.d[3]&0xFFFF, m->cpu.d[4]&0xFFFF, m->cpu.d[5]&0xFFFF, m->cpu.d[6], m->cpu.a[1], m->cpu.a[2], peek16(m->cpu.a[2]+12), peek16(m->cpu.a[2]+14), m->cpu.a[5]); } }
            if (pc == 0xFCBE62u) { g_drv_ret++; if (g_drv_ret <= 24 || (g_drv_ret % 1000) == 0) { stamp(cck, pc); printf("DRV #%lu D0=%08X locals -16..-2(A5)= %04X %04X %04X %04X %04X %04X %04X %04X  A3=%06X A5=%06X\n", g_drv_ret, m->cpu.d[0], peek16(m->cpu.a[5]-16), peek16(m->cpu.a[5]-14), peek16(m->cpu.a[5]-12), peek16(m->cpu.a[5]-10), peek16(m->cpu.a[5]-8), peek16(m->cpu.a[5]-6), peek16(m->cpu.a[5]-4), peek16(m->cpu.a[5]-2), m->cpu.a[3], m->cpu.a[5]); } }
            if (feed_zero && m->chipset.dsk_active && cck - last_feed >= 113u) { last_feed = cck; (void)am_chipset_disk_input(&m->chipset, 0); }
            if (am_machine_step(m) != AM_OK) { printf("step failed at pc=%06X cck=%llu\n", (unsigned)m->cpu.pc, (unsigned long long)m->timing.cck); goto done; }
            steps++;
            /* copper PC histogram (bits 18:1) */
            if (fr >= g_hist_from) { uint32_t cp = m->chipset.cop_pc & 0x7FFFFu; if (cp < 0x80000u) g_cop_hist[cp >> 1]++; }
            /* blitter */
            if (!g_prev_bbusy && m->chipset.blt_busy) {
                g_blits++; g_blit_start_cck = m->timing.cck;
                if (g_blits <= 80 || (m->chipset.blt_con1 & 1u)) { stamp(cck, pc); printf("BLIT #%lu start con0=%04X con1=%04X A=%06X B=%06X C=%06X D=%06X mods=%04X/%04X/%04X/%04X w=%u h=%u afwm=%04X alwm=%04X adat=%04X bdat=%04X\n",
                    g_blits, m->chipset.blt_con0, m->chipset.blt_con1, (unsigned)m->chipset.blt_pt[0], (unsigned)m->chipset.blt_pt[1], (unsigned)m->chipset.blt_pt[2], (unsigned)m->chipset.blt_pt[3],
                    m->chipset.blt_mod[0], m->chipset.blt_mod[1], m->chipset.blt_mod[2], m->chipset.blt_mod[3], m->chipset.blt_width, m->chipset.blt_height, m->chipset.blt_afwm, m->chipset.blt_alwm, m->chipset.blt_adat, m->chipset.blt_bdat); }
            } else if (g_prev_bbusy && !m->chipset.blt_busy) {
                g_blit_done++;
                if (g_blit_done <= 80) { stamp(cck, pc); printf("BLIT #%lu done after %llu cck (zero=%u, intreq=%04X)\n", g_blit_done, (unsigned long long)(m->timing.cck - g_blit_start_cck), m->chipset.blt_zero, m->chipset.intreq); }
            }
            g_prev_bbusy = m->chipset.blt_busy;
            /* CIA ICR data rising bits */
            { uint8_t a = m->chipset.cia_a.icr_data, b = m->chipset.cia_b.icr_data; unsigned k;
              for (k = 0; k < 5; k++) { if (!((g_prev_icra >> k) & 1) && ((a >> k) & 1)) g_icra_rise[k]++; if (!((g_prev_icrb >> k) & 1) && ((b >> k) & 1)) g_icrb_rise[k]++; }
              g_prev_icra = a; g_prev_icrb = b; }
            /* register changes */
            sample(cur);
            for (i = 0; i < R_N; i++) if (cur[i] != prev[i]) {
                if ((i >= R_BPL1PT && i <= R_BPL6PT) || i == R_SPR0PT || i == R_SPR1PT) { g_rep[i]++; continue; }   /* copper-reloaded every frame: counted, not logged */
                log_change((int)i, prev[i], cur[i], cck, pc);
                if (i == R_COP1LC || i == R_COP2LC) dump_list(i == R_COP1LC ? "  COP1LC list" : "  COP2LC list", cur[i], 64);
                if (i == R_BPL1PT && cur[i] != 0 && bm_addr == 0) { bm_addr = cur[i]; printf("  (bitmap candidate %06X; tracking 320x256x1 = 10240 bytes)\n", (unsigned)bm_addr); }
            }
            memcpy(prev, cur, sizeof cur);
        }
        if (bm_addr) { unsigned nz; uint32_t s = bitmap_sum(bm_addr, 10240, &nz); if (s != bm_sum) { bm_sum = s; bm_changes++; if (bm_changes <= 40) { stamp(m->timing.cck, m->cpu.pc); printf("BITMAP @%06X changed (sum %08X, nonzero words %u)\n", (unsigned)bm_addr, s, nz); } } }
        { const char *ra = getenv("KS_RENDER_AT"); if (ra) { char buf[256]; char *tok; snprintf(buf, sizeof buf, "%s", ra); for (tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) if ((unsigned)atoi(tok) == fr) { snprintf(path, sizeof path, "planes_f%u.ppm", fr); render_planes(path); stamp(m->timing.cck, m->cpu.pc); printf("PLANES rendered to %s\n", path); } } }
        if (fr >= 300 && (fr % 10 == 0 || fr == frames)) {   /* chip-RAM write activity map: 1K blocks whose content changed since the previous sample */
            unsigned k, nchg = 0; char line[600]; unsigned len = 0;
            for (k = 0; k < 512; k++) { uint32_t s = blk_sum(k * 1024u); if (s != g_blk[k]) { g_blk[k] = s; nchg++; if (len < 560) len += (unsigned)sprintf(line + len, " %05X", k * 1024u); } }
            if (nchg) { stamp(m->timing.cck, m->cpu.pc); printf("RAM-CHANGED %u blocks:%s%s\n", nchg, line, nchg > 60 ? " ..." : ""); }
            stamp(m->timing.cck, m->cpu.pc); printf("BITS plane1@5AC2=%u plane2@7A02=%u  A800-C740=%u  C800-E740=%u  scan-rets=%lu drv-rets=%lu\n", bits_in(0x5AC2, 8000), bits_in(0x7A02, 8000), bits_in(0xA800, 8000), bits_in(0xC800, 8000), g_scan_ret, g_drv_ret);
        }
        if (fr % 50 == 0 || fr == frames) {
            stamp(m->timing.cck, m->cpu.pc);
            printf("STATUS sr=%04X stopped=%d dmacon=%04X intena=%04X intreq=%04X bplcon0=%04X cop1lc=%06X cop_pc=%06X color0=%03X bpl1pt=%06X | ciaA pra=%02X icrm=%02X ta=%04X/%04X cra=%02X tb=%04X/%04X crb=%02X tod=%06X | ciaB pra=%02X prb=%02X icrm=%02X ta=%04X/%04X cra=%02X tb=%04X/%04X crb=%02X tod=%06X | blits=%lu/%lu int-entries L1..L6=%lu %lu %lu %lu %lu %lu\n",
                m->cpu.sr, m->cpu.stopped, m->chipset.dmacon, m->chipset.intena, m->chipset.intreq, m->chipset.bplcon0, (unsigned)m->chipset.cop1lc, (unsigned)m->chipset.cop_pc, m->chipset.den_color[0], (unsigned)m->chipset.bpl_pt[0],
                m->chipset.cia_a.pra, m->chipset.cia_a.icr_mask, m->chipset.cia_a.ta.counter, m->chipset.cia_a.ta.latch, m->chipset.cia_a.cra, m->chipset.cia_a.tb.counter, m->chipset.cia_a.tb.latch, m->chipset.cia_a.crb, (unsigned)m->chipset.cia_a.tod,
                m->chipset.cia_b.pra, m->chipset.cia_b.prb, m->chipset.cia_b.icr_mask, m->chipset.cia_b.ta.counter, m->chipset.cia_b.ta.latch, m->chipset.cia_b.cra, m->chipset.cia_b.tb.counter, m->chipset.cia_b.tb.latch, m->chipset.cia_b.crb, (unsigned)m->chipset.cia_b.tod,
                g_blits, g_blit_done, g_int_entry[1], g_int_entry[2], g_int_entry[3], g_int_entry[4], g_int_entry[5], g_int_entry[6]);
            fflush(stdout);
        }
    }
done:
    printf("\n==== SUMMARY ====\nsteps=%llu stopped-steps=%llu frames=%lu\n", steps, stopped_steps, g_frames);
    printf("repeat-suppressed/uncounted transitions:"); for (i = 0; i < R_N; i++) if (g_rep[i] > 3) printf(" %s(%06X->%06X x%lu)", g_rname[i], g_last_old[i], g_last_new[i], g_rep[i]); printf("\n");
    printf("INTREQ bit rises/falls:"); for (i = 0; i < 15; i++) if (g_intreq_rise[i] || g_intreq_fall[i]) printf(" b%u:%lu/%lu", i, g_intreq_rise[i], g_intreq_fall[i]); printf("\n");
    printf("CIA-A ICR data rises (TA TB ALRM SP FLG):"); for (i = 0; i < 5; i++) printf(" %lu", g_icra_rise[i]); printf("   CIA-B:"); for (i = 0; i < 5; i++) printf(" %lu", g_icrb_rise[i]); printf("\n");
    printf("interrupt entries L1..L6: %lu %lu %lu %lu %lu %lu\n", g_int_entry[1], g_int_entry[2], g_int_entry[3], g_int_entry[4], g_int_entry[5], g_int_entry[6]);
    printf("blits started=%lu completed=%lu\n", g_blits, g_blit_done);
    printf("final: pc=%06X sr=%04X D0-7=%08X %08X %08X %08X %08X %08X %08X %08X A0-6=%08X %08X %08X %08X %08X %08X %08X usp=%08X ssp=%08X\n",
        (unsigned)m->cpu.pc, m->cpu.sr, m->cpu.d[0], m->cpu.d[1], m->cpu.d[2], m->cpu.d[3], m->cpu.d[4], m->cpu.d[5], m->cpu.d[6], m->cpu.d[7],
        m->cpu.a[0], m->cpu.a[1], m->cpu.a[2], m->cpu.a[3], m->cpu.a[4], m->cpu.a[5], m->cpu.a[6], m->cpu.usp, m->cpu.ssp);
    printf("final regs: dmacon=%04X intena=%04X intreq=%04X adkcon=%04X bplcon0=%04X bplcon1=%04X bplcon2=%04X diwstrt=%04X diwstop=%04X ddfstrt=%04X ddfstop=%04X bpl1mod=%04X bpl2mod=%04X cop1lc=%06X cop2lc=%06X cop_pc=%06X cop_state=%u color0-3=%03X %03X %03X %03X bplpt=%06X %06X %06X sprpt0=%06X dsk_pt=%06X dsk_len=%04X dsk_active=%u blt_busy=%u\n",
        m->chipset.dmacon, m->chipset.intena, m->chipset.intreq, m->chipset.adkcon, m->chipset.bplcon0, m->chipset.bplcon1, m->chipset.bplcon2, m->chipset.diwstrt, m->chipset.diwstop, m->chipset.ddfstrt, m->chipset.ddfstop, m->chipset.bpl1mod, m->chipset.bpl2mod,
        (unsigned)m->chipset.cop1lc, (unsigned)m->chipset.cop2lc, (unsigned)m->chipset.cop_pc, m->chipset.cop_state, m->chipset.den_color[0], m->chipset.den_color[1], m->chipset.den_color[2], m->chipset.den_color[3],
        (unsigned)m->chipset.bpl_pt[0], (unsigned)m->chipset.bpl_pt[1], (unsigned)m->chipset.bpl_pt[2], (unsigned)m->chipset.spr_pt[0], (unsigned)m->chipset.dsk_pt, m->chipset.dsk_len, m->chipset.dsk_active, m->chipset.blt_busy);
    dump_list("COP1LC list", m->chipset.cop1lc, 64);
    if (m->chipset.cop2lc) dump_list("COP2LC list", m->chipset.cop2lc, 64);
    {   /* copper PC histogram: addresses visited (bits 18:1), top 40 */
        unsigned k, j; uint32_t top[40]; uint32_t topc[40]; unsigned nt = 0;
        for (k = 0; k < 262144u; k++) if (g_cop_hist[k]) {
            uint32_t c = g_cop_hist[k]; unsigned pos = nt;
            while (pos > 0 && topc[pos - 1] < c) pos--;
            if (pos < 40) { for (j = (nt < 40 ? nt : 39); j > pos; j--) { top[j] = top[j - 1]; topc[j] = topc[j - 1]; } top[pos] = k * 2u; topc[pos] = c; if (nt < 40) nt++; }
        }
        printf("copper PC histogram (since frame %u, top %u; count = CPU steps during which cop_pc had that value):\n", g_hist_from, nt);
        for (k = 0; k < nt; k++) printf("  %06X x%u\n", (unsigned)top[k], (unsigned)topc[k]);
    }
    {   /* fine CPU PC histogram since g_hist_from: every ROM/RAM PC with its count and opcode words */
        unsigned k, nd = 0; unsigned long tot = 0;
        for (k = 0; k < 131072u; k++) if (g_rom_hist[k]) { nd++; tot += g_rom_hist[k]; }
        printf("CPU PC histogram since frame %u: %u distinct ROM PCs, %lu steps; RAM PCs:", g_hist_from, nd, tot);
        { unsigned r = 0; for (k = 0; k < 262144u; k++) if (g_ram_hist[k]) r++; printf(" %u distinct\n", r); }
        for (k = 0; k < 131072u; k++) if (g_rom_hist[k] && g_rom_hist[k] * 400u > tot) { uint32_t pc = 0xFC0000u + 2u * k; printf("  %06X (rom+%05X) x%-8u  %04X %04X %04X %04X %04X\n", (unsigned)pc, (unsigned)(2u * k), (unsigned)g_rom_hist[k], rom16(pc), rom16(pc + 2), rom16(pc + 4), rom16(pc + 6), rom16(pc + 8)); }
        for (k = 0; k < 262144u; k++) if (g_ram_hist[k]) { uint32_t pc = 2u * k; printf("  RAM %06X x%-8u  %04X %04X %04X %04X %04X\n", (unsigned)pc, (unsigned)g_ram_hist[k], peek16(pc), peek16(pc + 2), peek16(pc + 4), peek16(pc + 6), peek16(pc + 8)); }
    }
    {   /* the last 512 PCs in order (one pass of the loop, for control-flow reading) */
        unsigned k, start = g_ring_n > 512u ? g_ring_n - 512u : 0; printf("last 512 PCs in order:");
        for (k = start; k < g_ring_n; k++) { if ((k - start) % 16 == 0) printf("\n  "); printf("%06X ", (unsigned)g_ring[k & 65535u]); } printf("\n");
    }
    { unsigned pl; for (pl = 0; pl < 2; pl++) { uint32_t pa = pl ? 0x7A02u : 0x5AC2u; unsigned y, x; printf("plane %u @%06X (320x200, 4x4 cells):\n", pl + 1, (unsigned)pa);
        for (y = 0; y < 200; y += 4) { printf("  "); for (x = 0; x < 320; x += 4) { unsigned any = 0, dy, dx; for (dy = 0; dy < 4; dy++) for (dx = 0; dx < 4; dx++) { uint32_t a = pa + (y + dy) * 40u + ((x + dx) >> 3); uint16_t w = peek16(a & ~1u); unsigned bit = 15u - ((a & 1u) * 8u + ((x + dx) & 7u)); if ((w >> bit) & 1u) any = 1; } putchar(any ? '#' : '.'); } printf("\n"); } } }
    if (0) {   /* bitmap render: 320x256x1 at bm_addr, 4x4 downsample -> 80x64 chars */
        unsigned nz; uint32_t s = bitmap_sum(bm_addr, 10240, &nz); unsigned y, x;
        printf("bitmap @%06X final sum %08X nonzero words %u/5120, changes seen %u\n", (unsigned)bm_addr, s, nz, bm_changes);
        for (y = 0; y < 256; y += 4) { printf("  "); for (x = 0; x < 320; x += 4) { unsigned any = 0, dy, dx; for (dy = 0; dy < 4; dy++) for (dx = 0; dx < 4; dx++) { uint32_t a = bm_addr + (y + dy) * 40u + ((x + dx) >> 3); uint16_t w = peek16(a & ~1u); unsigned bit = 15u - ((a & 1u) * 8u + ((x + dx) & 7u)); if ((w >> bit) & 1u) any = 1; } putchar(any ? '#' : '.'); } printf("\n"); }
    }
    if (argc > 4) { snprintf(path, sizeof path, "%s_last.ppm", argv[4]); dump_ppm(path); printf("frame dumped: %s\n", path); }
    return 0;
}
