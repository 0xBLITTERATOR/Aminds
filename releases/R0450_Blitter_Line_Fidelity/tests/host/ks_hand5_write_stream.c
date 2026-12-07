/* R0450 Gate 3 - the blitter register WRITE STREAM instrument.
 *
 * A COPY of the R0449 Gate 0 investigation instrument
 * research/Historical_Boot_Readiness/tools/gate0_hand/ks_hand4.c,
 * extended to log every CPU write to the blitter registers ($040-$074)
 * as it reaches the chipset, per program (a program = the writes since
 * the previous BLTSIZE write, up to and including its own), and stripped
 * of every output that printed an instruction word (ks_hand4's `op`
 * fields): ADR-0036 A1.6 and milestone rule 1 - the stream holds the
 * writing instruction's address (pc), the register and the value
 * written, and nothing else from the ROM.
 *
 * HOW THE WRITES ARE SEEN: the link wraps am_chipset_custom_write_offset
 * (-Wl,--wrap=am_chipset_custom_write_offset). Its only caller outside
 * am_chipset.c is am_memory.c's word-level $DFF000 clause - the CPU's
 * bus path - so the wrapper sees exactly the CPU's register writes, one
 * per 16-bit bus cycle (a long write is two, high word first), with the
 * value the chipset receives. The Copper's MOVEs are calls inside
 * am_chipset.c and are not wrapped; with CDANG clear they cannot reach
 * $040-$07E anyway (SRC-2). The library itself is not modified.
 *
 * Build (the library of the variant under test; the ROM is read in
 * place, never copied):
 *   gcc -O2 -I include -Wl,--wrap=am_chipset_custom_write_offset \
 *       -o ks_hand5 ks_hand5_write_stream.c <build>/libaminds_machine.a -lm
 *   ./ks_hand5 <rom> 400 --prefix <p> --stream <file> --stream-last 36 \
 *       --rom-sha <sha256 of the image, as printed by sha256sum>
 *
 * Everything else below is ks_hand4 unchanged: CIA-A PA2 (DSKCHANGE*)
 * held low, the investigation's own baseline posture.
 *
 * Original ks_hand4 header follows.
 *
   R0449 Gate 0 host investigation instrument (a COPY of
 * research/Historical_Boot_Readiness/tools/ks_dryrun_nodisk.c, extended).
 * Lives in the scratchpad only; never part of the repository tree.
 *
 * Adds over the readiness instrument:
 *  - every step: a snapshot of display/DMA/interrupt/blitter/CIA registers,
 *    with a change line (cck, frame, pc, module) per changed field;
 *  - per frame: hash of the 64 words at COP1LC (dumped on change), hash of
 *    the bitmap at the tracked BPL1PT (last-change frame reported), copper
 *    PC range, interrupt raise counts;
 *  - blit starts (blt_busy 0->1) with BLTCON0/1, size, pointers, pc;
 *  - the graphics loop: entries into $FCC1D6 from outside with A1/A2/D2 and
 *    the bound words at $0C(A2)/$0E(A2); exits at $FCC25C/$FCC2DE;
 *  - fine PC histogram over $FCB000-$FCC7FF; ring of the last 1M PCs to a
 *    file for offline compression;
 *  - experiments: --tk0 --rdy --wpro --all (CIA-A PA bits low), --feed
 *    (CHNG* idle HIGH, read DMA fed a $4489 sync then $0000 words through
 *    am_chipset_disk_input). */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_timing.h"
#include "aminds/am_chipset.h"

/*
 * R0561 (ADR-0022 Amendment A1 D8 T1, 2026-11-15; RATIFIED with his "R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"):
 * a chipset's CIAs AS STORED are exact only when the deferred E ticks are paid, so this research
 * instrument's reads of a chipset CIA's deferred quantities (the timer counters, CRA/CRB, ICR data) are
 * made through the exact view, am_chipset_cia_exact; what it logs is unchanged. Amended where it lives.
 * (It is not built by CMake, and it does not compile on R0559's code for a reason older than R0561 - it names
 * Denise's fields, which left the chipset at R0518: four errors before this edit and the same four after it, none
 * from it, gcc -fsyntax-only at Gate 3. Not repaired: Smallest Correct Change.)
 */
static am_cia_t r0561_exact(const am_chipset_t *chipset, unsigned which)
{
    am_cia_t e;

    memset(&e, 0, sizeof e);
    (void)am_chipset_cia_exact(chipset, which, &e);
    return e;
}

static am_machine_t g_m;
static unsigned char g_rom[262144];
static uint16_t g_frame[312][912];
static unsigned long g_lines, g_frames, g_nonblack_lines;
static FILE *g_log;

/* module ranges from the ROM's resident-tag table (scan of $4AFC words whose
 * MATCHTAG equals their own address; recorded in the report). */
static const struct { uint32_t lo, hi; const char *name; } g_mods[] = {
    {0xFC00B6,0xFC3276,"exec"},{0xFC3276,0xFC3508,"alert"},{0xFC3508,0xFC445C,"audio"},
    {0xFC4574,0xFC47F8,"cia.res"},{0xFC47FC,0xFC4B5C,"disk.res"},{0xFC4B64,0xFC51D8,"expansion"},
    {0xFC53E4,0xFD08B8,"graphics"},{0xFD08B8,0xFD3D8C,"graphics2"},{0xFD3D8C,0xFDFF94,"intuition"},{0xFE09A4,0xFE3DA4,"layers"},
    {0xFE3DA4,0xFE4288,"mathffp"},{0xFE42D0,0xFE43D8,"misc"},{0xFE43DC,0xFE4524,"potgo"},
    {0xFE4528,0xFE4AC8,"ramlib"},{0xFE4B44,0xFE83E0,"kmap/kbd/gp/inp/con"},
    {0xFE83E0,0xFE8D6C,"strap"},{0xFE8D6C,0xFE9558,"timer"},{0xFE9564,0xFEB05C,"trackdisk"},
    {0xFEB060,0xFEB47C,"romboot"},{0xFEB47C,0xFF3E62,"wb.task"},{0xFF3E62,0x1000000,"dos"},
};
static const char *modname(uint32_t pc)
{
    unsigned i;
    if (pc < 0x080000u) return "chipRAM";
    if (pc >= 0xC00000u && pc < 0xC80000u) return "slowRAM";
    for (i = 0; i < sizeof g_mods / sizeof g_mods[0]; i++) if (pc >= g_mods[i].lo && pc < g_mods[i].hi) return g_mods[i].name;
    return "rom?";
}

static void on_line(void *ctx, const am_display_line_t *l)
{
    unsigned i; int nb = 0; (void)ctx;
    if (l->vpos < 312) for (i = 0; i < l->units && i < 912; i++) { g_frame[l->vpos][i] = l->colour[i]; if (l->colour[i] != 0) nb = 1; }
    g_lines++; if (nb) g_nonblack_lines++;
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

static uint16_t rd16(uint32_t a) { uint16_t w = 0xDEAD; (void)am_memory_storage_read16(&g_m.memory, a & ~1u, &w); return w; }

typedef struct snap {
    uint32_t cop1lc, cop2lc, bpl_pt[6], spr_pt[8];
    uint16_t bplcon0, bplcon1, bplcon2, diwstrt, diwstop, ddfstrt, ddfstop, dmacon, intena, adkcon;
    uint16_t color[4]; uint16_t bpl1mod, bpl2mod;
    uint32_t dsk_pt; uint16_t dsk_len;
    uint8_t a_pra, a_prb, a_ddra, a_ddrb, a_cra, a_crb, a_icrm; uint16_t a_tal, a_tbl;
    uint8_t b_pra, b_prb, b_ddra, b_ddrb, b_cra, b_crb, b_icrm; uint16_t b_tal, b_tbl;
} snap_t;

static void take(snap_t *s)
{
    am_chipset_t *c = &g_m.chipset; unsigned i;
    s->cop1lc = c->cop1lc; s->cop2lc = c->cop2lc;
    for (i = 0; i < 6; i++) s->bpl_pt[i] = c->bpl_pt[i];
    for (i = 0; i < 8; i++) s->spr_pt[i] = c->spr_pt[i];
    s->bplcon0 = c->bplcon0; s->bplcon1 = c->bplcon1; s->bplcon2 = c->bplcon2;
    s->diwstrt = c->diwstrt; s->diwstop = c->diwstop; s->ddfstrt = c->ddfstrt; s->ddfstop = c->ddfstop;
    s->dmacon = c->dmacon; s->intena = c->intena; s->adkcon = c->adkcon;
    for (i = 0; i < 4; i++) s->color[i] = c->den_color[i];
    s->bpl1mod = c->bpl1mod; s->bpl2mod = c->bpl2mod;
    s->dsk_pt = c->dsk_pt; s->dsk_len = c->dsk_len;
    s->a_pra = c->cia_a.pra; s->a_prb = c->cia_a.prb; s->a_ddra = c->cia_a.ddra; s->a_ddrb = c->cia_a.ddrb;
    s->a_cra = r0561_exact(c, 0u).cra; s->a_crb = r0561_exact(c, 0u).crb; s->a_icrm = c->cia_a.icr_mask; s->a_tal = c->cia_a.ta.latch; s->a_tbl = c->cia_a.tb.latch;
    s->b_pra = c->cia_b.pra; s->b_prb = c->cia_b.prb; s->b_ddra = c->cia_b.ddra; s->b_ddrb = c->cia_b.ddrb;
    s->b_cra = r0561_exact(c, 1u).cra; s->b_crb = r0561_exact(c, 1u).crb; s->b_icrm = c->cia_b.icr_mask; s->b_tal = c->cia_b.ta.latch; s->b_tbl = c->cia_b.tb.latch;
}

static unsigned g_fr; static uint32_t g_pc_before;

/* ---- R0450: the write stream ------------------------------------- */
am_status_t __real_am_chipset_custom_write_offset(am_chipset_t *chipset, uint16_t offset, uint16_t value);
am_status_t __wrap_am_chipset_custom_write_offset(am_chipset_t *chipset, uint16_t offset, uint16_t value);
static const char *blt_reg_name(uint16_t off)
{
    switch (off) {
    case 0x040: return "BLTCON0"; case 0x042: return "BLTCON1"; case 0x044: return "BLTAFWM"; case 0x046: return "BLTALWM";
    case 0x048: return "BLTCPTH"; case 0x04A: return "BLTCPTL"; case 0x04C: return "BLTBPTH"; case 0x04E: return "BLTBPTL";
    case 0x050: return "BLTAPTH"; case 0x052: return "BLTAPTL"; case 0x054: return "BLTDPTH"; case 0x056: return "BLTDPTL";
    case 0x058: return "BLTSIZE"; case 0x05A: return "BLTCON0L"; case 0x05C: return "BLTSIZV"; case 0x05E: return "BLTSIZH";
    case 0x060: return "BLTCMOD"; case 0x062: return "BLTBMOD"; case 0x064: return "BLTAMOD"; case 0x066: return "BLTDMOD";
    case 0x070: return "BLTCDAT"; case 0x072: return "BLTBDAT"; case 0x074: return "BLTADAT";
    default: return "?";
    }
}
static char g_sbody[1u << 20]; static size_t g_sbody_n;
static char g_pbuf[16384]; static size_t g_pbuf_n; static int g_p_has_adat;
static unsigned long g_sprog = 1, g_stream_last = 36, g_writes_while_busy, g_stream_writes;
static uint16_t g_shadow[0x80];
static uint32_t g_planes[2]; static int g_planes_found; static int g_bpr = -1; static uint16_t g_ddf[2], g_bplcon0_l, g_mod1;
static void sappend(char *buf, size_t *n, size_t cap, const char *s) { size_t l = strlen(s); if (*n + l < cap) { memcpy(buf + *n, s, l); *n += l; buf[*n] = 0; } }
static void find_planes(void)
{   /* BPL1PT/BPL2PT as the list at COP2LC (strap's LoadView list) loads them */
    uint32_t a = g_m.chipset.cop2lc; unsigned k; uint16_t h1 = 0xFFFF, l1 = 0xFFFF, h2 = 0xFFFF, l2 = 0xFFFF;
    for (k = 0; k < 128; k += 2) { uint16_t r = rd16(a + 2u * k), v = rd16(a + 2u * k + 2u);
        if (r == 0x00E0u) h1 = v; else if (r == 0x00E2u) l1 = v; else if (r == 0x00E4u) h2 = v; else if (r == 0x00E6u) l2 = v;
        else if (r == 0x0092u) g_ddf[0] = v; else if (r == 0x0094u) g_ddf[1] = v; else if (r == 0x0108u) g_mod1 = v; else if (r == 0x0100u && g_bplcon0_l == 0u) g_bplcon0_l = v; }
    /* lowres (BPLCON0 bit 15 clear): (DDFSTOP - DDFSTRT)/8 + 1 words per row, plus BPL1MOD */
    if ((g_bplcon0_l & 0x8000u) == 0u && g_ddf[1] > g_ddf[0]) g_bpr = 2 * ((g_ddf[1] - g_ddf[0]) / 8 + 1) + (int16_t)g_mod1;
    if (h1 != 0xFFFF && l1 != 0xFFFF && h2 != 0xFFFF && l2 != 0xFFFF) { g_planes[0] = ((uint32_t)h1 << 16) | l1; g_planes[1] = ((uint32_t)h2 << 16) | l2; g_planes_found = 1; }
}
am_status_t __wrap_am_chipset_custom_write_offset(am_chipset_t *chipset, uint16_t offset, uint16_t value)
{
    am_status_t st;
    if (offset >= 0x040u && offset <= 0x074u && g_sprog <= g_stream_last) {
        char line[96];
        if (chipset->blt_busy != 0u) g_writes_while_busy++;
        snprintf(line, sizeof line, "w %06X %03X %-8s %04X\n", (unsigned)g_pc_before, (unsigned)offset, blt_reg_name(offset), (unsigned)value);
        sappend(g_pbuf, &g_pbuf_n, sizeof g_pbuf, line);
        g_shadow[offset >> 1] = value; g_stream_writes++;
        if (offset == 0x074u) g_p_has_adat = 1;
    }
    st = __real_am_chipset_custom_write_offset(chipset, offset, value);
    if (offset == 0x058u && g_sprog <= g_stream_last) {
        char line[160]; int line_mode = (g_shadow[0x042 >> 1] & 1u) != 0u;
        if (line_mode && !g_planes_found) find_planes();
        snprintf(line, sizeof line, "prog %lu %s\n", g_sprog, line_mode ? "LINE" : "AREA");
        sappend(g_sbody, &g_sbody_n, sizeof g_sbody, line);
        if (line_mode && !g_p_has_adat)
            sappend(g_sbody, &g_sbody_n, sizeof g_sbody, "# no BLTADAT write in this program (ADR-0036 A1.6: the continuation case)\n");
        sappend(g_sbody, &g_sbody_n, sizeof g_sbody, g_pbuf);
        sappend(g_sbody, &g_sbody_n, sizeof g_sbody, "end\n");
        g_pbuf_n = 0; g_pbuf[0] = 0; g_p_has_adat = 0; g_sprog++;
    }
    return st;
}

/* copper words executed during the last step: (reg,value) MOVE pairs */
static uint16_t g_cop_regs[64]; static uint16_t g_cop_vals[64]; static unsigned g_cop_n;
static uint32_t g_cop_pc_before;
static void copper_executed(void)
{
    uint32_t a = g_cop_pc_before, b = g_m.chipset.cop_pc; g_cop_n = 0;
    if (b == a) return;
    if (b > a && b - a <= 256u) {
        for (; a < b && g_cop_n < 64; a += 4) { uint16_t w1 = rd16(a), w2 = rd16(a + 2); if ((w1 & 1u) == 0u) { g_cop_regs[g_cop_n] = (uint16_t)(w1 & 0x1FEu); g_cop_vals[g_cop_n] = w2; g_cop_n++; } }
    } else { g_cop_regs[0] = 0xFFFFu; g_cop_vals[0] = 0; g_cop_n = 1; /* jump/restart: unknown */ }
}
static const char *attrib(uint16_t reg, uint16_t reg2)
{
    static char buf[64]; unsigned i;
    for (i = 0; i < g_cop_n; i++) if (g_cop_regs[i] == reg || g_cop_regs[i] == reg2) { snprintf(buf, sizeof buf, "COP(%03X=%04X)", g_cop_regs[i], g_cop_vals[i]); return buf; }
    if (g_cop_n && g_cop_regs[0] == 0xFFFFu) return "COP?(jump)";
    /* CPU decode: MOVE with absolute-long or (d16,An) destination in the custom window */
    {
        uint16_t op = rd16(g_pc_before);   /* ROM read through storage works? only for RAM; use rom[] for ROM */
        if (g_pc_before >= 0xFC0000u) op = (uint16_t)((g_rom[g_pc_before - 0xFC0000u] << 8) | g_rom[g_pc_before - 0xFC0000u + 1]);
        if ((op & 0xC000u) == 0u && (op & 0x3000u) != 0u) {   /* MOVE.B/W/L */
            unsigned dmode = (op >> 6) & 7u, dreg = (op >> 9) & 7u;
            if (dmode == 7u && dreg == 1u) { snprintf(buf, sizeof buf, "CPU(abs.l)"); return buf; }
            if (dmode == 5u) { uint32_t an = (dreg == 7u) ? ((g_m.cpu.sr & 0x2000u) ? g_m.cpu.ssp : g_m.cpu.usp) : g_m.cpu.a[dreg]; snprintf(buf, sizeof buf, "CPU(d16(A%u=%06X))", dreg, (unsigned)an); return buf; }
            if (dmode == 2u || dmode == 3u || dmode == 4u) { snprintf(buf, sizeof buf, "CPU((A%u))", dreg); return buf; }
        }
        (void)op; snprintf(buf, sizeof buf, "?(cpu)"); return buf;
    }
}

#define HDR "chg cck=%llu fr=%u pc=%06X %-10s "
#define HV (unsigned long long)g_m.timing.cck, g_fr, (unsigned)g_pc_before, modname(g_pc_before)
#define CH(field, fmt) do { if (o->field != n->field) fprintf(g_log, HDR #field " %" fmt " -> %" fmt "\n", HV, o->field, n->field); } while (0)
#define CHR(field, fmt, r1, r2) do { if (o->field != n->field) fprintf(g_log, HDR #field " %" fmt " -> %" fmt " [%s]\n", HV, o->field, n->field, attrib(r1, r2)); } while (0)
static void diff(const snap_t *o, const snap_t *n)
{
    unsigned i;
    CHR(cop1lc, "06X", 0x080, 0x082); CHR(cop2lc, "06X", 0x084, 0x086);
    for (i = 0; i < 6; i++) if (o->bpl_pt[i] != n->bpl_pt[i]) fprintf(g_log, HDR "bpl_pt[%u] %06X -> %06X [%s]\n", HV, i, (unsigned)o->bpl_pt[i], (unsigned)n->bpl_pt[i], attrib((uint16_t)(0x0E0u + 4u * i), (uint16_t)(0x0E2u + 4u * i)));
    if (o->spr_pt[0] != n->spr_pt[0]) fprintf(g_log, HDR "spr_pt[0] %06X -> %06X\n", HV, (unsigned)o->spr_pt[0], (unsigned)n->spr_pt[0]);
    CHR(bplcon0, "04X", 0x100, 0x100); CHR(bplcon1, "04X", 0x102, 0x102); CHR(bplcon2, "04X", 0x104, 0x104); CHR(diwstrt, "04X", 0x08E, 0x08E); CHR(diwstop, "04X", 0x090, 0x090); CHR(ddfstrt, "04X", 0x092, 0x092); CHR(ddfstop, "04X", 0x094, 0x094);
    CHR(dmacon, "04X", 0x096, 0x096); CH(intena, "04X"); CH(adkcon, "04X"); CH(bpl1mod, "04X"); CH(bpl2mod, "04X");
    for (i = 0; i < 4; i++) if (o->color[i] != n->color[i]) fprintf(g_log, HDR "COLOR%02u %03X -> %03X [%s]\n", HV, i, o->color[i], n->color[i], attrib((uint16_t)(0x180u + 2u * i), (uint16_t)(0x180u + 2u * i)));
    CH(dsk_pt, "06X"); CH(dsk_len, "04X");
    CH(a_pra, "02X"); CH(a_prb, "02X"); CH(a_ddra, "02X"); CH(a_ddrb, "02X"); CH(a_cra, "02X"); CH(a_crb, "02X"); CH(a_icrm, "02X"); CH(a_tal, "04X"); CH(a_tbl, "04X");
    CH(b_pra, "02X"); CH(b_prb, "02X"); CH(b_ddra, "02X"); CH(b_ddrb, "02X"); CH(b_cra, "02X"); CH(b_crb, "02X"); CH(b_icrm, "02X"); CH(b_tal, "04X"); CH(b_tbl, "04X");
}

static uint64_t hash_mem(uint32_t a, uint32_t bytes)
{
    uint64_t h = 1469598103934665603ull; uint32_t i;
    for (i = 0; i < bytes; i += 2) { h ^= rd16(a + i); h *= 1099511628211ull; }
    return h;
}


static void dump_raster(const char *prefix, const char *tag, uint32_t base)
{
    char path[512]; FILE *f; unsigned y, x; snprintf(path, sizeof path, "%s.%s_%06X.pbm", prefix, tag, (unsigned)base); f = fopen(path, "wb");
    if (!f) return; fprintf(f, "P4\n320 200\n"); for (y = 0; y < 200; y++) for (x = 0; x < 40; x += 2) { uint16_t w = rd16(base + y * 40 + x); fputc(w >> 8, f); fputc(w & 255, f); } fclose(f);
}

static uint16_t g_dsnap[4000]; static uint32_t g_dbase; static int g_dsnap_valid; static unsigned long g_blit_prog_n;
static FILE *g_blog;
static int cpu_writes_bltsize(void)
{
    uint16_t op; uint32_t pc = g_m.cpu.pc; uint16_t ext;
    if (pc < 0xFC0000u) return 0;
    op = (uint16_t)((g_rom[pc - 0xFC0000u] << 8) | g_rom[pc - 0xFC0000u + 1]);
    if ((op & 0xF000u) != 0x3000u) return 0;              /* MOVE.W */
    { unsigned dmode = (op >> 6) & 7u, dreg = (op >> 9) & 7u, smode = (op >> 3) & 7u, sreg = op & 7u, extoff = 2;
      /* source extension words */
      if (smode == 5u || smode == 6u || (smode == 7u && (sreg == 0u || sreg == 2u || sreg == 3u))) extoff += 2; else if (smode == 7u && sreg == 1u) extoff += 4; else if (smode == 7u && sreg == 4u) extoff += 2;
      if (dmode == 5u) { uint32_t an = (dreg == 7u) ? g_m.cpu.usp : g_m.cpu.a[dreg]; ext = (uint16_t)((g_rom[pc - 0xFC0000u + extoff] << 8) | g_rom[pc - 0xFC0000u + extoff + 1]); return an == 0xDFF000u && ext == 0x0058u; }
      if (dmode == 7u && dreg == 1u) { uint32_t abs_ = ((uint32_t)g_rom[pc - 0xFC0000u + extoff] << 24) | ((uint32_t)g_rom[pc - 0xFC0000u + extoff + 1] << 16) | ((uint32_t)g_rom[pc - 0xFC0000u + extoff + 2] << 8) | g_rom[pc - 0xFC0000u + extoff + 3]; return abs_ == 0xDFF058u; }
      if (dmode == 2u || dmode == 3u) { uint32_t an = g_m.cpu.a[dreg]; return an == 0xDFF058u; } }
    return 0;
}

static void blit_program_dump(void)
{
    am_chipset_t *c = &g_m.chipset; unsigned i; uint32_t d = c->blt_pt[3];
    g_blit_prog_n++;
    fprintf(g_blog, "prog #%lu cck=%llu fr=%u pc=%06X con0=%04X con1=%04X A=%06X B=%06X C=%06X D=%06X amod=%04X bmod=%04X cmod=%04X dmod=%04X afwm=%04X alwm=%04X adat=%04X bdat=%04X\n",
            g_blit_prog_n, (unsigned long long)g_m.timing.cck, g_fr, (unsigned)g_m.cpu.pc, c->blt_con0, c->blt_con1, (unsigned)c->blt_pt[0], (unsigned)c->blt_pt[1], (unsigned)c->blt_pt[2], (unsigned)c->blt_pt[3],
            c->blt_mod[0], c->blt_mod[1], c->blt_mod[2], c->blt_mod[3], c->blt_afwm, c->blt_alwm, c->blt_adat, c->blt_bdat);
    /* snapshot the raster containing D (one of the four known rasters) */
    g_dsnap_valid = 0;
    { static const uint32_t bases[4] = {0x5AC2u, 0x7A02u, 0x9942u, 0xB8F2u};
      for (i = 0; i < 4; i++) if (d >= bases[i] && d < bases[i] + 8000u) { unsigned k; g_dbase = bases[i]; for (k = 0; k < 4000; k++) g_dsnap[k] = rd16(g_dbase + 2u * k); g_dsnap_valid = 1; } }
}
static void blit_diff_dump(void)
{
    unsigned k, n = 0, minx = 999, maxx = 0, miny = 999, maxy = 0; char pts[2000]; unsigned pl = 0;
    if (!g_dsnap_valid) { fprintf(g_blog, "  (D outside the four rasters)\n"); return; }
    pts[0] = 0;
    for (k = 0; k < 4000; k++) { uint16_t w = rd16(g_dbase + 2u * k), o = g_dsnap[k], x; if (w == o) continue;
        for (x = 0; x < 16; x++) { uint16_t m = (uint16_t)(0x8000u >> x); if ((w & m) != (o & m)) { unsigned px = (k % 20) * 16 + x, py = k / 20; n++; if (px < minx) minx = px; if (px > maxx) maxx = px; if (py < miny) miny = py; if (py > maxy) maxy = py;
                if (pl < sizeof pts - 16 && n <= 24) pl += (unsigned)snprintf(pts + pl, sizeof pts - pl, " %s(%u,%u)", (w & m) ? "+" : "-", px, py); } } }
    fprintf(g_blog, "  diff raster %06X: %u px changed, bbox x=%u..%u y=%u..%u%s%s\n", (unsigned)g_dbase, n, minx, maxx, miny, maxy, pts, n > 24 ? " ..." : "");
    g_dsnap_valid = 0;
}
#define LOOP_LO 0xFCC1D6u
#define LOOP_HI 0xFCC222u
static unsigned long g_fine[0x1800 / 2];
static unsigned long g_loop_entries, g_exit_found, g_exit_bound;
#define RING_N (1u << 20)
static uint32_t g_ring[RING_N]; static unsigned long g_ring_n;
static unsigned long g_int_raise[16], g_ciaa_icr[8], g_ciab_icr[8];
static uint16_t g_last_intreq; static uint8_t g_last_icra, g_last_icrb;
static unsigned long g_blits, g_blit_done;

int main(int argc, char **argv)
{
    am_machine_t *m = &g_m; FILE *f; size_t n; unsigned frames, fr; am_display_sink_t sink;
    unsigned long long limit, steps = 0; int ai; char path[512];
    int exp_tk0 = 0, exp_rdy = 0, exp_all = 0, exp_feed = 0, exp_wpro = 0; const char *prefix = "run"; const char *stream_path = NULL; const char *rom_sha = "(not given)";
    snap_t so, sn; uint64_t cop_hash = 0, bm_hash = 0; uint32_t bm_addr = 0; unsigned bm_last_change_fr = 0, bm_changes = 0;
    uint32_t cop_min = 0xFFFFFFFFu, cop_max = 0; int fed_sync = 0; unsigned long fed_words = 0; uint8_t tod_a_run = 1, tod_b_run = 1, crb_b = 0; unsigned dump_frames[8] = {356, 400, 500, 700, 1000, 0, 0, 0};
    if (argc < 3) { fprintf(stderr, "usage: %s rom frames [--tk0|--rdy|--wpro|--all|--feed] [--prefix P]\n", argv[0]); return 1; }
    frames = (unsigned)atoi(argv[2]);
    for (ai = 3; ai < argc; ai++) {
        if (!strcmp(argv[ai], "--tk0")) exp_tk0 = 1; else if (!strcmp(argv[ai], "--rdy")) exp_rdy = 1;
        else if (!strcmp(argv[ai], "--all")) exp_all = 1; else if (!strcmp(argv[ai], "--feed")) exp_feed = 1;
        else if (!strcmp(argv[ai], "--wpro")) exp_wpro = 1;
        else if (!strcmp(argv[ai], "--prefix") && ai + 1 < argc) prefix = argv[++ai];
        else if (!strcmp(argv[ai], "--stream") && ai + 1 < argc) stream_path = argv[++ai];
        else if (!strcmp(argv[ai], "--stream-last") && ai + 1 < argc) g_stream_last = strtoul(argv[++ai], NULL, 10);
        else if (!strcmp(argv[ai], "--rom-sha") && ai + 1 < argc) rom_sha = argv[++ai];
    }
    snprintf(path, sizeof path, "%s.changes.log", prefix); g_log = fopen(path, "w"); if (!g_log) return 1;
    snprintf(path, sizeof path, "%s.blits.log", prefix); g_blog = fopen(path, "w"); if (!g_blog) return 1;
    f = fopen(argv[1], "rb"); if (!f) return 1; n = fread(g_rom, 1, sizeof g_rom, f); fclose(f);
    if (am_machine_init(m) != AM_OK) return 1;
    if (am_memory_load_rom(&m->memory, g_rom, (uint32_t)n) != AM_OK) { fprintf(stderr, "load_rom refused\n"); return 2; }
    if (am_machine_reset(m) != AM_OK) return 1;
    sink.on_line = on_line; sink.on_frame = on_frame; sink.ctx = NULL;
    (void)am_machine_attach_display_sink(m, &sink);
    {
        uint8_t mask = 0;
        if (!exp_feed) mask |= 0x04u;
        if (exp_tk0) mask |= 0x10u;
        if (exp_rdy) mask |= 0x20u;
        if (exp_wpro) mask |= 0x08u;
        if (exp_all) mask |= 0x3Cu;
        m->chipset.cia_a.port_a_input = (uint8_t)(m->chipset.cia_a.port_a_input & (uint8_t)~mask);
        printf("experiment: CIA-A port_a_input=%02X (tk0=%d rdy=%d wpro=%d all=%d feed=%d)\n", m->chipset.cia_a.port_a_input, exp_tk0, exp_rdy, exp_wpro, exp_all, exp_feed);
    }
    take(&so); g_last_intreq = m->chipset.intreq; g_last_icra = r0561_exact(&m->chipset, 0u).icr_data; g_last_icrb = r0561_exact(&m->chipset, 1u).icr_data;
    for (fr = 1; fr <= frames; fr++) {
        g_fr = fr;
        limit = (unsigned long long)fr * AM_TIMING_CCK_PER_FRAME_PAL;
        cop_min = 0xFFFFFFFFu; cop_max = 0;
        while (m->timing.cck < limit) {
            uint32_t pc = m->cpu.pc; uint8_t busy0 = m->chipset.blt_busy;
            g_ring[g_ring_n++ & (RING_N - 1)] = pc;
            if (pc >= 0xFCB000u && pc < 0xFCC800u) g_fine[(pc - 0xFCB000u) >> 1]++;
            if (pc == LOOP_LO && !(g_pc_before >= LOOP_LO && g_pc_before < LOOP_HI)) {
                g_loop_entries++;
                if (g_loop_entries <= 40 || (g_loop_entries % 5000) == 0)
                    fprintf(g_log, "loop-entry #%lu cck=%llu fr=%u from=%06X A1=%08X A2=%08X D1=%04X D2=%04X D4=%04X [$0C(A2)]=%04X [$0E(A2)]=%04X (A1)=%04X\n",
                            g_loop_entries, (unsigned long long)m->timing.cck, fr, (unsigned)g_pc_before, m->cpu.a[1], m->cpu.a[2], m->cpu.d[1] & 0xFFFF, m->cpu.d[2] & 0xFFFF, m->cpu.d[4] & 0xFFFF,
                            rd16(m->cpu.a[2] + 0x0C), rd16(m->cpu.a[2] + 0x0E), rd16(m->cpu.a[1]));
            }
            if (pc == 0xFCC25Cu) { g_exit_found++; if (g_exit_found <= 20) fprintf(g_log, "loop-exit FOUND-CLEAR #%lu cck=%llu fr=%u D2=%04X A1=%08X D1=%04X\n", g_exit_found, (unsigned long long)m->timing.cck, fr, m->cpu.d[2] & 0xFFFF, m->cpu.a[1], m->cpu.d[1] & 0xFFFF); }
            if (pc == 0xFCC2DEu) { g_exit_bound++; if (g_exit_bound <= 20 || (g_exit_bound % 5000) == 0) fprintf(g_log, "loop-exit BOUND #%lu cck=%llu fr=%u D2=%04X A1=%08X\n", g_exit_bound, (unsigned long long)m->timing.cck, fr, m->cpu.d[2] & 0xFFFF, m->cpu.a[1]); }
            if (exp_feed && m->chipset.dsk_active && (m->chipset.dmacon & 0x0210u) == 0x0210u && (steps & 3u) == 0u) {
                uint16_t w = fed_sync ? 0x0000u : 0x4489u; fed_sync = 1;
                if (am_chipset_disk_input(&m->chipset, w) == AM_OK) fed_words++;
            }
            if (g_blit_prog_n < 400 && cpu_writes_bltsize()) blit_program_dump();
            g_pc_before = pc; g_cop_pc_before = m->chipset.cop_pc;
            if (am_machine_step(m) != AM_OK) { printf("step failed at pc=%06X cck=%llu\n", (unsigned)m->cpu.pc, (unsigned long long)m->timing.cck); goto done; }
            steps++; copper_executed();
            if (m->chipset.cop_pc < cop_min) cop_min = m->chipset.cop_pc;
            if (m->chipset.cop_pc > cop_max) cop_max = m->chipset.cop_pc;
            { uint16_t r = m->chipset.intreq, rose = (uint16_t)(r & ~g_last_intreq); unsigned b; for (b = 0; b < 15; b++) if (rose & (1u << b)) g_int_raise[b]++; g_last_intreq = r; }
            { uint8_t r = r0561_exact(&m->chipset, 0u).icr_data, rose = (uint8_t)(r & ~g_last_icra); unsigned b; for (b = 0; b < 5; b++) if (rose & (1u << b)) g_ciaa_icr[b]++; g_last_icra = r; }
            { uint8_t r = r0561_exact(&m->chipset, 1u).icr_data, rose = (uint8_t)(r & ~g_last_icrb); unsigned b; for (b = 0; b < 5; b++) if (rose & (1u << b)) g_ciab_icr[b]++; g_last_icrb = r; }
            if (!busy0 && m->chipset.blt_busy) {
                g_blits++;
                if (g_blits <= 80 || (g_blits % 200) == 0)
                    fprintf(g_log, "blit #%lu cck=%llu fr=%u pc=%06X %-10s con0=%04X con1=%04X w=%u h=%u A=%06X B=%06X C=%06X D=%06X mods=%04X/%04X/%04X/%04X afwm=%04X alwm=%04X adat=%04X bdat=%04X\n",
                            g_blits, (unsigned long long)m->timing.cck, fr, (unsigned)g_pc_before, modname(g_pc_before), m->chipset.blt_con0, m->chipset.blt_con1, m->chipset.blt_width, m->chipset.blt_height,
                            (unsigned)m->chipset.blt_pt[0], (unsigned)m->chipset.blt_pt[1], (unsigned)m->chipset.blt_pt[2], (unsigned)m->chipset.blt_pt[3],
                            m->chipset.blt_mod[0], m->chipset.blt_mod[1], m->chipset.blt_mod[2], m->chipset.blt_mod[3], m->chipset.blt_afwm, m->chipset.blt_alwm, m->chipset.blt_adat, m->chipset.blt_bdat);
            }
            if (busy0 && !m->chipset.blt_busy) { g_blit_done++; if (g_dsnap_valid) blit_diff_dump(); }
            take(&sn); diff(&so, &sn);
            if (sn.cop2lc != so.cop2lc) {
                unsigned k; uint32_t v;
                fprintf(g_log, "  regs: D0=%08X D1=%08X A0=%08X A1=%08X A2=%08X A3=%08X A5=%08X A6=%08X\n", m->cpu.d[0], m->cpu.d[1], m->cpu.a[0], m->cpu.a[1], m->cpu.a[2], m->cpu.a[3], m->cpu.a[5], m->cpu.a[6]);
                fprintf(g_log, "  cop2lc list @%06X:", (unsigned)sn.cop2lc);
                for (k = 0; k < 48; k++) fprintf(g_log, "%s%04X", (k % 2) ? " " : "  ", rd16(sn.cop2lc + 2u * k));
                fprintf(g_log, "\n");
                /* GfxBase = A6 in graphics? try: ActiView at $22(A6) if A6 looks like a library base in RAM */
                v = m->cpu.a[6];
                if (v < 0xC80000u) { uint32_t view = ((uint32_t)rd16(v + 0x22) << 16) | rd16(v + 0x24); fprintf(g_log, "  A6-as-GfxBase: ActiView=%08X copinit=%08X LOFlist=%08X SHFlist=%08X\n", view, ((uint32_t)rd16(v+0x26)<<16)|rd16(v+0x28), ((uint32_t)rd16(v+0x32)<<16)|rd16(v+0x34), ((uint32_t)rd16(v+0x36)<<16)|rd16(v+0x38));
                    if (view && view < 0xC80000u) { uint32_t vp = ((uint32_t)rd16(view) << 16) | rd16(view + 2), lof = ((uint32_t)rd16(view+4)<<16)|rd16(view+6);
                        fprintf(g_log, "  View@%06X: ViewPort=%08X LOFCprList=%08X SHFCprList=%08X DyOffset=%04X DxOffset=%04X Modes=%04X\n", view, vp, lof, ((uint32_t)rd16(view+8)<<16)|rd16(view+10), rd16(view+12), rd16(view+14), rd16(view+16));
                        if (lof && lof < 0xC80000u) fprintf(g_log, "  cprlist@%06X: Next=%08X start=%08X MaxCount=%04X\n", lof, ((uint32_t)rd16(lof)<<16)|rd16(lof+2), ((uint32_t)rd16(lof+4)<<16)|rd16(lof+6), rd16(lof+8));
                        while (vp && vp < 0xC80000u) { uint32_t ri = ((uint32_t)rd16(vp+36)<<16)|rd16(vp+38);
                            fprintf(g_log, "  ViewPort@%06X: Next=%08X ColorMap=%08X DspIns=%08X SprIns=%08X ClrIns=%08X UCopIns=%08X DWidth=%d DHeight=%d DxOffset=%d DyOffset=%d Modes=%04X RasInfo=%08X\n", vp, ((uint32_t)rd16(vp)<<16)|rd16(vp+2), ((uint32_t)rd16(vp+4)<<16)|rd16(vp+6), ((uint32_t)rd16(vp+8)<<16)|rd16(vp+10), ((uint32_t)rd16(vp+12)<<16)|rd16(vp+14), ((uint32_t)rd16(vp+16)<<16)|rd16(vp+18), ((uint32_t)rd16(vp+20)<<16)|rd16(vp+22), (int16_t)rd16(vp+24), (int16_t)rd16(vp+26), (int16_t)rd16(vp+28), (int16_t)rd16(vp+30), rd16(vp+32), ri);
                            if (ri && ri < 0xC80000u) { uint32_t bm = ((uint32_t)rd16(ri+4)<<16)|rd16(ri+6);
                                fprintf(g_log, "  RasInfo@%06X: Next=%08X BitMap=%08X RxOffset=%d RyOffset=%d\n", ri, ((uint32_t)rd16(ri)<<16)|rd16(ri+2), bm, (int16_t)rd16(ri+8), (int16_t)rd16(ri+10));
                                if (bm && bm < 0xC80000u) fprintf(g_log, "  BitMap@%06X: BytesPerRow=%u Rows=%u Flags=%02X Depth=%u Planes=%08X %08X %08X %08X\n", bm, rd16(bm), rd16(bm+2), rd16(bm+4)>>8, rd16(bm+4)&0xFF, ((uint32_t)rd16(bm+8)<<16)|rd16(bm+10), ((uint32_t)rd16(bm+12)<<16)|rd16(bm+14), ((uint32_t)rd16(bm+16)<<16)|rd16(bm+18), ((uint32_t)rd16(bm+20)<<16)|rd16(bm+22)); }
                            vp = ((uint32_t)rd16(vp)<<16)|rd16(vp+2); }
                    }
                }
            }
            if (m->chipset.cia_b.tod_running != tod_b_run || m->chipset.cia_a.tod_running != tod_a_run) { fprintf(g_log, HDR "TOD running A=%u B=%u todB=%06X\n", HV, m->chipset.cia_a.tod_running, m->chipset.cia_b.tod_running, (unsigned)m->chipset.cia_b.tod); tod_b_run = m->chipset.cia_b.tod_running; tod_a_run = m->chipset.cia_a.tod_running; }
            if (r0561_exact(&m->chipset, 1u).crb != crb_b) { fprintf(g_log, HDR "CIA-B CRB %02X -> %02X\n", HV, crb_b, r0561_exact(&m->chipset, 1u).crb); crb_b = r0561_exact(&m->chipset, 1u).crb; }
            so = sn;
        }
        {
            uint64_t h = hash_mem(m->chipset.cop1lc, 128);
            if (h != cop_hash) {
                unsigned k; cop_hash = h;
                fprintf(g_log, "coplist fr=%u @%06X:", fr, (unsigned)m->chipset.cop1lc);
                for (k = 0; k < 64; k++) fprintf(g_log, "%s%04X", (k % 2) ? " " : "  ", rd16(m->chipset.cop1lc + 2u * k));
                fprintf(g_log, "\n");
                for (k = 0; k + 3 < 64; k += 2) if (rd16(m->chipset.cop1lc + 2u * k) == 0x00E0u && rd16(m->chipset.cop1lc + 2u * k + 4) == 0x00E2u) { bm_addr = ((uint32_t)rd16(m->chipset.cop1lc + 2u * k + 2) << 16) | rd16(m->chipset.cop1lc + 2u * k + 6); break; }
            }
            if (bm_addr == 0 && m->chipset.bpl_pt[0]) bm_addr = m->chipset.bpl_pt[0];
            if (bm_addr) { uint64_t hb = hash_mem(bm_addr, 8000); if (hb != bm_hash) { bm_hash = hb; bm_last_change_fr = fr; bm_changes++; } }
        }
        { unsigned q; for (q = 0; q < 8; q++) if (dump_frames[q] == fr) { char tag[16]; unsigned k; snprintf(tag, sizeof tag, "fr%u", fr);
            dump_raster(prefix, tag, 0x5AC2u); dump_raster(prefix, tag, 0x7A02u); dump_raster(prefix, tag, 0x9942u); dump_raster(prefix, tag, 0xB8F2u);
            fprintf(g_log, "mem fr=%u $B880..$B8F2:", fr); for (k = 0xB880u; k < 0xB8F4u; k += 2) fprintf(g_log, " %04X", rd16(k)); fprintf(g_log, "\n");
            fprintf(g_log, "mem fr=%u cop2lc list @%06X:", fr, (unsigned)m->chipset.cop2lc); for (k = 0; k < 48; k++) fprintf(g_log, "%s%04X", (k % 2) ? " " : "  ", rd16(m->chipset.cop2lc + 2u * k)); fprintf(g_log, "\n"); } }
        if (fr % 25 == 0 || fr == frames) {
            unsigned b;
            printf("[frame %u] cck=%llu pc=%06X %-10s sr=%04X stopped=%d | dmacon=%04X intena=%04X intreq=%04X bplcon0=%04X diwstrt=%04X diwstop=%04X ddf=%04X/%04X cop1lc=%06X cop_pc[min..max]=%06X..%06X color0=%03X | ciaA pra=%02X ciaB prb=%02X | blits=%lu done=%lu busy=%u | bm@%06X last-change-fr=%u changes=%u | loop entries=%lu found=%lu bound=%lu\n",
                   fr, (unsigned long long)m->timing.cck, (unsigned)m->cpu.pc, modname(m->cpu.pc), m->cpu.sr, m->cpu.stopped, m->chipset.dmacon, m->chipset.intena, m->chipset.intreq, m->chipset.bplcon0, m->chipset.diwstrt, m->chipset.diwstop, m->chipset.ddfstrt, m->chipset.ddfstop,
                   (unsigned)m->chipset.cop1lc, (unsigned)cop_min, (unsigned)cop_max, m->chipset.den_color[0], m->chipset.cia_a.pra, m->chipset.cia_b.prb, g_blits, g_blit_done, m->chipset.blt_busy, (unsigned)bm_addr, bm_last_change_fr, bm_changes, g_loop_entries, g_exit_found, g_exit_bound);
            printf("   intreq raises:"); for (b = 0; b < 15; b++) if (g_int_raise[b]) printf(" b%u=%lu", b, g_int_raise[b]);
            printf(" | ciaA icr:"); for (b = 0; b < 5; b++) if (g_ciaa_icr[b]) printf(" b%u=%lu", b, g_ciaa_icr[b]);
            printf(" | ciaB icr:"); for (b = 0; b < 5; b++) if (g_ciab_icr[b]) printf(" b%u=%lu", b, g_ciab_icr[b]);
            printf(" | ciaA ta=%04X/%04X cra=%02X tb=%04X/%04X crb=%02X icrm=%02X tod=%06X | ciaB ta=%04X/%04X cra=%02X tb=%04X/%04X crb=%02X icrm=%02X tod=%06X | fed=%lu\n",
                   r0561_exact(&m->chipset, 0u).ta.counter, m->chipset.cia_a.ta.latch, r0561_exact(&m->chipset, 0u).cra, r0561_exact(&m->chipset, 0u).tb.counter, m->chipset.cia_a.tb.latch, r0561_exact(&m->chipset, 0u).crb, m->chipset.cia_a.icr_mask, (unsigned)m->chipset.cia_a.tod,
                   r0561_exact(&m->chipset, 1u).ta.counter, m->chipset.cia_b.ta.latch, r0561_exact(&m->chipset, 1u).cra, r0561_exact(&m->chipset, 1u).tb.counter, m->chipset.cia_b.tb.latch, r0561_exact(&m->chipset, 1u).crb, m->chipset.cia_b.icr_mask, (unsigned)m->chipset.cia_b.tod, fed_words);
            fflush(stdout); fflush(g_log);
        }
    }
done:
    printf("steps=%llu frames=%lu nonblack_lines=%lu\n", steps, g_frames, g_nonblack_lines);
    printf("write stream: programs recorded=%lu (last requested %lu), blitter-register writes=%lu, of which made while BBUSY=1: %lu; planes %s %06X %06X\n",
           g_sprog - 1, g_stream_last, g_stream_writes, g_writes_while_busy, g_planes_found ? "found" : "NOT FOUND", (unsigned)g_planes[0], (unsigned)g_planes[1]);
    if (stream_path) { FILE *sf = fopen(stream_path, "w"); if (sf) {
        fprintf(sf, "# R0450 Gate 3 - Kickstart 1.3 (rev 34.5): the CPU's blitter-register write stream, per program,\n");
        fprintf(sf, "# from reset through BLTSIZE #%lu (ADR-0036 Amendment A1, A1.6).\n", g_stream_last);
        fprintf(sf, "# Generated by releases/R0450_Blitter_Line_Fidelity/tests/host/ks_hand5_write_stream.c on the host model,\n");
        fprintf(sf, "# the ROM read in place (image sha256 %s), never copied. MODEL + ROM EVIDENCE.\n", rom_sha);
        fprintf(sf, "# NO instruction words and NO ROM bytes (milestone rule 1): each record is the writing instruction's\n");
        fprintf(sf, "# address, the custom-register offset (with its name) and the 16-bit value the register received -\n");
        fprintf(sf, "# a 32-bit write appears as two records with the same pc, high word first.\n");
        fprintf(sf, "# A program is every write since the previous BLTSIZE, up to and including its own; LINE/AREA is\n");
        fprintf(sf, "# BLTCON1 bit 0 as last written. Writes made while BBUSY = 1 in this run: %lu.\n", g_writes_while_busy);
        fprintf(sf, "# planes: BPL1PT/BPL2PT as the list at COP2LC loads them when the first LINE program starts;\n");
        fprintf(sf, "# bpr: bytes per row from the same list - lowres BPLCON0 %04X, DDFSTRT/DDFSTOP %04X/%04X, BPL1MOD %04X:\n", g_bplcon0_l, g_ddf[0], g_ddf[1], g_mod1);
        fprintf(sf, "# 2*((DDFSTOP-DDFSTRT)/8+1) + BPL1MOD.\n");
        if (g_planes_found) fprintf(sf, "planes %06X %06X\n", (unsigned)g_planes[0], (unsigned)g_planes[1]);
        fprintf(sf, "bpr %d\n", g_bpr);
        fputs(g_sbody, sf); fclose(sf); printf("stream written: %s\n", stream_path); } }
    { unsigned i; printf("fine PC histogram $FCB000-$FCC7FF (>=200 steps):\n"); for (i = 0; i < 0x1800 / 2; i++) if (g_fine[i] >= 200) printf("  %06X %lu\n", 0xFCB000u + 2u * i, g_fine[i]); }
    { snprintf(path, sizeof path, "%s.ring.bin", prefix); f = fopen(path, "wb"); if (f) { unsigned long k, start = g_ring_n > RING_N ? g_ring_n - RING_N : 0; for (k = start; k < g_ring_n; k++) fwrite(&g_ring[k & (RING_N - 1)], 4, 1, f); fclose(f); } }
    if (bm_addr) {
        unsigned y, x; snprintf(path, sizeof path, "%s.plane1.pbm", prefix); f = fopen(path, "wb");
        if (f) { fprintf(f, "P4\n320 256\n"); for (y = 0; y < 256; y++) for (x = 0; x < 40; x += 2) { uint16_t w = rd16(bm_addr + y * 40 + x); fputc(w >> 8, f); fputc(w & 255, f); } fclose(f); }
        printf("plane1 dumped from %06X: %s\n", (unsigned)bm_addr, path);
    }
    snprintf(path, sizeof path, "%s.last.ppm", prefix); dump_ppm(path); printf("frame dumped: %s\n", path);
    printf("regs at end: A0=%08X A1=%08X A2=%08X A3=%08X A4=%08X A5=%08X A6=%08X SP=%08X D0..D7=%08X %08X %08X %08X %08X %08X %08X %08X\n",
           m->cpu.a[0], m->cpu.a[1], m->cpu.a[2], m->cpu.a[3], m->cpu.a[4], m->cpu.a[5], m->cpu.a[6], (m->cpu.sr & 0x2000) ? m->cpu.ssp : m->cpu.usp,
           m->cpu.d[0], m->cpu.d[1], m->cpu.d[2], m->cpu.d[3], m->cpu.d[4], m->cpu.d[5], m->cpu.d[6], m->cpu.d[7]);
    fclose(g_log); fclose(g_blog);
    return 0;
}
