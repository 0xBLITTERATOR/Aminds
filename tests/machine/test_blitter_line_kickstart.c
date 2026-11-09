/*
 * test_blitter_line_kickstart.c
 *
 * Host-Side Automated Validation for R0450 - Blitter LINE fidelity:
 * the start bit and the D pointer (ADR-0036 Amendment A1, RATIFIED by
 * Francesco 2026-09-10 together with the evidence-class ruling of A1.5).
 * Same tiny, dependency-free [PASS]/[FAIL] style as test_blitter.c.
 *
 * WHAT IS UNDER TEST - exactly A1.2's two decisions and nothing else:
 *
 *   C-BL20  at BLTSIZE with LINE = 1, blt_a_hold := rot16(BLTADAT,
 *           START as of BLTSIZE) - the load-time rotation of BLTADAT
 *           (C-BL13) is superseded at the start of a LINE blit
 *   C-BL21  a LINE vertical step moves BOTH the C and the D pointer by
 *           BLTCMOD; BLTDMOD is not consulted in LINE mode
 *           [R0556 / ADR-0036 Amendment A4, RATIFIED 2026-11-08: C-BL21
 *           RE-DECIDED - pixel 0 at BLTDPT, then D := C after every pixel
 *           (D4-A4); BLTDMOD still not consulted. The BLTCPT != BLTDPT
 *           probe below is rewritten to assert it; apply_line places
 *           pixel 0 at BLTDPT and later pixels at C's address, which for
 *           C = D (the 28 programs, every other probe) is the old
 *           placement. The release's own probes (shallow, SING, the end
 *           value) are in releases/R0556_Spooky_Missing_Pictures/tests/.]
 *
 * FIVE GROUPS (A1.6's list, in its order):
 *
 *   1. THE 28 LINE PROGRAMS OF KICKSTART 1.3'S HAND, replayed from the
 *      committed per-program write stream
 *      releases/R0450_Blitter_Line_Fidelity/tests/host/
 *      kickstart13_blitter_write_stream.txt - every CPU write the ROM
 *      made to $040-$074 from reset through BLTSIZE #36, in the ROM's
 *      order, values as written (odd BLTAPTL and BLTCPTL values
 *      included), with the ABSENT BLTADAT write before each second-plane
 *      blit. The eight AREA programs among them (#1-#4, #7, #8, #11,
 *      #12) are replayed too, because they set the register state the
 *      line programs inherit (the ASH in force when BLTADAT is loaded is
 *      the previous blit's); their results are NOT asserted - AREA mode
 *      is out of R0450's scope and test_blitter owns it. NO ROM CODE IS
 *      EMBEDDED OR READ: the file holds addresses, registers and values
 *      only (milestone rule 1), and this suite drives the registers
 *      directly through am_chipset_custom_write_offset, the entry the
 *      CPU's $DFF000 bus path dispatches into.
 *   2. THE ORACLE, computed HERE from the program's own register values
 *      and never from the model: (x1, y1) from BLTCPT and START; the
 *      octant from SUD/SUL/AUL; dx = h - 1, cross-checked against
 *      (BLTBMOD - BLTAMOD)/2, and dy = BLTBMOD/2 (the ROM's consistent
 *      1x triple, itself asserted); pixel k at major offset k and minor
 *      offset j_k = floor((2k*dy + dx) / (2dx)), ties toward the minor
 *      step - C-BL4's convention, and the programs whose pixels rest on
 *      a tie (#27/#28 and #33/#34, one pixel each) SAY SO: they assert
 *      the convention, not a hardware fact. Each program is checked as a
 *      DELTA over the whole of chip RAM: after = before with the
 *      oracle's pixels put through the program's own minterm, so a
 *      missing pixel, a displaced one and a stray write anywhere in the
 *      512 KB all fail it. Plane 2 is pre-set ENTIRELY to ones, so the
 *      fourteen LF $2A (C AND NOT A) programs clear visible bits and can
 *      fail (ADR-0036 A1.6, M-4).
 *   3. THE PROBES: C-BL20 (ASH changed between the BLTADAT load and
 *      BLTSIZE); the continuation (two LINE blits, one BLTADAT load);
 *      C-BL21 with BLTDMOD != BLTCMOD and with BLTCPT != BLTDPT, so the
 *      chosen rendering is ASSERTED and not only the rejected one
 *      excluded. The probes use node0129's own 2x setup triple, the ROM
 *      programs a 1x one: C-BL4 as rewritten says any consistent triple
 *      draws the same line, and both scales pass through one oracle.
 *   4. THE WHITE-BOX ASSERTION behind the structural clause (C-9):
 *      blt_a_hold read after the BLTSIZE write and BEFORE the first step
 *      (an AREA blit's first word overwrites it, D3 step 2): an AREA
 *      BLTSIZE leaves it as the load left it; a LINE BLTSIZE sets
 *      rot16(blt_adat, START).
 *   5. D11'S LISTING ORACLES are NOT repeated here: test_blitter runs
 *      simpleline.asm and rotatebits.asm unchanged, and R0450's Gate 3
 *      showed its output bit-identical against main's library.
 *
 * WHAT THE EVIDENCE IS, and is not (ADR-0036 A1.5): the write stream is
 * MODEL + ROM evidence - what the ROM writes, which does not depend on
 * the line engine (the stream is identical on main's library and on the
 * amended one). The hardware behaviour the two decisions render rests on
 * the admitted secondary evidence class ("the universally observed
 * behaviour of original Commodore system software on the original
 * machine it shipped with"): a closed outline and contained fills. That
 * class establishes NO PIXEL POSITION; the oracle's positions are the
 * line geometry the program specifies, and the two tie pixels are C-BL4.
 *
 * BARE-METAL TARGET VALIDATION is not performed here; it is Francesco's.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef AM_SOURCE_DIR
#error "AM_SOURCE_DIR must name the repository root (CMakeLists.txt defines it)"
#endif
#define STREAM_PATH AM_SOURCE_DIR \
    "/releases/R0450_Blitter_Line_Fidelity/tests/host/kickstart13_blitter_write_stream.txt"

static int g_failures = 0;

#define CHECK(cond, message) \
    do { \
        if (cond) { \
            printf("  [PASS] %s\n", message); \
        } else { \
            printf("  [FAIL] %s\n", message); \
            g_failures++; \
        } \
    } while (0)

/* ------------------------------------------------------------------ *
 * Register OFFSETS, spelled from node0060's address table - a test
 * that imports its oracle from the implementation proves nothing.
 * ------------------------------------------------------------------ */
#define O_BLTCON0 0x040u
#define O_BLTCON1 0x042u
#define O_BLTAFWM 0x044u
#define O_BLTALWM 0x046u
#define O_BLTCPTH 0x048u
#define O_BLTCPTL 0x04Au
#define O_BLTBPTH 0x04Cu
#define O_BLTBPTL 0x04Eu
#define O_BLTAPTH 0x050u
#define O_BLTAPTL 0x052u
#define O_BLTDPTH 0x054u
#define O_BLTDPTL 0x056u
#define O_BLTSIZE 0x058u
#define O_BLTCMOD 0x060u
#define O_BLTBMOD 0x062u
#define O_BLTAMOD 0x064u
#define O_BLTDMOD 0x066u
#define O_BLTCDAT 0x070u
#define O_BLTBDAT 0x072u
#define O_BLTADAT 0x074u
#define O_DMACON  0x096u
#define O_COP1LCH 0x080u
#define O_COP1LCL 0x082u

/* node001A's maps, transcribed. */
#define USEA  0x0800u
#define USEB  0x0400u
#define USEC  0x0200u
#define USED  0x0100u
#define LINEM 0x0001u
#define SING  0x0002u
#define AUL   0x0004u
#define SUL   0x0008u
#define SUD   0x0010u
#define SIGNF 0x0040u

#define CHIP_BYTES  0x00080000u          /* the ratified 512 KB chip window */
#define CHIP_WORDS  (CHIP_BYTES / 2u)
#define COPPER_PARK 0x00002800u

/* ------------------------------------------------------------------ *
 * Harness
 * ------------------------------------------------------------------ */
static am_machine_t g_m;
static uint16_t g_before[CHIP_WORDS];
static uint16_t g_expect[CHIP_WORDS];

static void wr(am_machine_t *m, uint16_t offset, uint16_t value)
{
    (void)am_chipset_custom_write_offset(&m->chipset, offset, value);
}

static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

static uint16_t peek(am_machine_t *m, uint32_t address)
{
    uint16_t value = 0xEEEEu;

    (void)am_memory_storage_read16(&m->memory, address, &value);
    return value;
}

static void snapshot(am_machine_t *m, uint16_t *out)
{
    uint32_t i;

    for (i = 0u; i < CHIP_WORDS; i++) {
        out[i] = peek(m, 2u * i);
    }
}

/* The machine every group starts from: composed, the Copper parked on a
 * WAIT that never wakes (the R0411 idiom), DMAEN + BLTEN and nothing
 * else - test_blitter's own posture. */
static int fresh_machine(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    if (am_machine_init(m) != AM_OK) {
        return 0;
    }
    put(m, COPPER_PARK, 0xFFFFu);
    put(m, COPPER_PARK + 2u, 0xFFFEu);
    wr(m, O_COP1LCH, 0x0000u);
    wr(m, O_COP1LCL, (uint16_t)COPPER_PARK);
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    wr(m, O_DMACON, 0x7FFFu);
    wr(m, O_DMACON, (uint16_t)(0x8000u | 0x0200u | 0x0040u));
    return 1;
}

static int finish_blit(am_machine_t *m)
{
    unsigned guard = 0u;

    while (m->chipset.blt_busy != 0u && guard < 400000u) {
        (void)am_bus_elapse(&m->bus, 1u, &m->memory);
        guard++;
    }
    return m->chipset.blt_busy == 0u;
}

/* The test's OWN rotation, written from D3 step 0 / C-BL13's words: a
 * 16-bit rotation RIGHT by n (LINE = 1 is always rightward). */
static uint16_t ror16(uint16_t v, unsigned n)
{
    n &= 15u;
    if (n == 0u) {
        return v;
    }
    return (uint16_t)((uint16_t)(v >> n) | (uint16_t)(v << (16u - n)));
}

static int16_t s16(uint16_t v)
{
    return (int16_t)v;
}

/* node011C's minterm: bit (4a + 2b + c) of LF, per bit position. */
static uint16_t minterm(uint8_t lf, uint16_t a, uint16_t b, uint16_t c)
{
    uint16_t d = 0u;
    unsigned bit;

    for (bit = 0u; bit < 16u; bit++) {
        unsigned ab = (unsigned)((a >> bit) & 1u);
        unsigned bb = (unsigned)((b >> bit) & 1u);
        unsigned cb = (unsigned)((c >> bit) & 1u);

        if ((lf >> (4u * ab + 2u * bb + cb)) & 1u) {
            d = (uint16_t)(d | (uint16_t)(1u << bit));
        }
    }
    return d;
}

/* ------------------------------------------------------------------ *
 * The line oracle, from the program's register values alone.
 *
 * The pixels are placed in a word-addressed raster whose row pitch is
 * `bpr` bytes: pixel (X, Y) relative to the first pixel's word lives at
 * word address  cpt + Y*bpr + floor((START + X)/16)*2, bit
 * 15 - ((START + X) mod 16). No plane base is needed for the placement,
 * only for reporting (x, y) in the bitmap's own coordinates.
 * ------------------------------------------------------------------ */
typedef struct line_prog {
    uint16_t con0, con1, afwm, alwm, amod, bmod, cmod, dmod, adat, bdat, aptl, size;
    uint32_t cpt, dpt;
} line_prog_t;

typedef struct pixel {
    uint32_t addr;       /* word address */
    uint16_t bit;        /* the single A bit */
    int dx_rel, dy_rel;  /* offsets from pixel 0, bitmap axes */
    int tie;             /* 1 = j_k decided by a tie (C-BL4) */
} pixel_t;

#define MAX_PIXELS 1100

/* Returns the pixel count, or -1 when the program is not a consistent
 * setup this oracle covers (the caller reports it). */
static int line_oracle(const line_prog_t *p, int scale, pixel_t *out, int *ties)
{
    int h = (int)((p->size >> 6) & 0x03FFu);
    int dx = ((h == 0) ? 1024 : h) - 1;
    int dy = s16(p->bmod) / (2 * scale);
    int start = (int)(p->con0 >> 12);
    int sud = (p->con1 & SUD) != 0u;
    int aul = (p->con1 & AUL) != 0u;
    int sul = (p->con1 & SUL) != 0u;
    int k;

    *ties = 0;
    if (dx < 1 || dx + 1 > MAX_PIXELS) {
        return -1;
    }
    for (k = 0; k <= dx; k++) {
        int num = 2 * k * dy + dx;
        int j = num / (2 * dx);             /* num >= 0: floor */
        int major = aul ? -k : k;
        int minor = sul ? -j : j;
        int X = sud ? major : minor;        /* horizontal offset */
        int Y = sud ? minor : major;        /* vertical offset */
        int xs = start + X;
        int wq = (xs >= 0) ? (xs / 16) : -((15 - xs) / 16);   /* floor */
        int bitpos = xs - 16 * wq;

        out[k].addr = (uint32_t)((int32_t)p->cpt + Y * (int)s16(p->cmod) + wq * 2);
        out[k].bit = (uint16_t)(0x8000u >> bitpos);
        out[k].dx_rel = X;
        out[k].dy_rel = Y;
        out[k].tie = (k > 0 && (num % (2 * dx)) == 0);
        if (out[k].tie) {
            (*ties)++;
        }
    }
    return dx + 1;
}

/* Applies the oracle's pixels to `mem` (a chip-RAM image) in order, each
 * through the program's own minterm with A = the pixel bit (masked by
 * AFWM/ALWM), B = the texture bit replicated (C-BL5: written-word bit
 * (BSH - k) mod 16), C = the word as it stands - which is what makes the
 * result a function of the program and the prior memory alone.
 * [R0556 / ADR-0036 Amendment A4 (D4-A4): pixel 0 is written at BLTDPT
 * (C's address plus dst_minus_src) and every later pixel at C's address,
 * because D takes C's value after each pixel. Was: every pixel at C's
 * address plus dst_minus_src. With C = D at setup the two are the same.] */
static void apply_line(const line_prog_t *p, const pixel_t *px, int n, uint16_t *mem,
                       uint32_t dst_minus_src)
{
    int k;
    unsigned bsh = (unsigned)(p->con1 >> 12);
    uint8_t lf = (uint8_t)(p->con0 & 0x00FFu);

    for (k = 0; k < n; k++) {
        uint32_t ca = px[k].addr & 0x0007FFFEu;
        uint32_t da = (k == 0) ? ((px[k].addr + dst_minus_src) & 0x0007FFFEu) : ca;
        uint16_t a = (uint16_t)(px[k].bit & p->afwm & p->alwm);
        unsigned tb = (unsigned)((p->bdat >> ((bsh - (unsigned)k) & 15u)) & 1u);
        uint16_t b = tb ? 0xFFFFu : 0x0000u;

        mem[da / 2u] = minterm(lf, a, b, mem[ca / 2u]);
    }
}

static unsigned count_diff_bits(const uint16_t *a, const uint16_t *b, unsigned *words)
{
    uint32_t i;
    unsigned bits = 0u;

    *words = 0u;
    for (i = 0u; i < CHIP_WORDS; i++) {
        uint16_t x = (uint16_t)(a[i] ^ b[i]);

        if (x != 0u) {
            unsigned bit;

            (*words)++;
            for (bit = 0u; bit < 16u; bit++) {
                if ((x >> bit) & 1u) { bits++; }
            }
        }
    }
    return bits;
}

/* ------------------------------------------------------------------ *
 * The write stream
 * ------------------------------------------------------------------ */
#define MAX_PROGS  64
#define MAX_WRITES 32

typedef struct stream_prog {
    int number;
    int labelled_line;       /* the file's LINE/AREA label */
    int no_adat_marker;      /* the file's explicit continuation marker */
    int n;
    uint32_t pc[MAX_WRITES];
    uint16_t off[MAX_WRITES];
    uint16_t val[MAX_WRITES];
} stream_prog_t;

static stream_prog_t g_prog[MAX_PROGS];
static int g_nprog;
static uint32_t g_plane[2];
static int g_bpr;

static int load_stream(const char *path)
{
    FILE *f = fopen(path, "r");
    char line[256];
    stream_prog_t *cur = NULL;

    if (f == NULL) {
        return 0;
    }
    g_nprog = 0;
    g_bpr = 0;
    g_plane[0] = g_plane[1] = 0u;
    while (fgets(line, sizeof line, f) != NULL) {
        unsigned a, b, c;
        int num;
        char kind[16];
        char name[16];

        if (line[0] == '#') {
            if (cur != NULL && strstr(line, "no BLTADAT write") != NULL) {
                cur->no_adat_marker = 1;
            }
            continue;
        }
        if (sscanf(line, "planes %x %x", &a, &b) == 2) {
            g_plane[0] = a;
            g_plane[1] = b;
        } else if (sscanf(line, "bpr %d", &num) == 1) {
            g_bpr = num;
        } else if (sscanf(line, "prog %d %15s", &num, kind) == 2) {
            if (g_nprog >= MAX_PROGS) { fclose(f); return 0; }
            cur = &g_prog[g_nprog++];
            memset(cur, 0, sizeof(*cur));
            cur->number = num;
            cur->labelled_line = (strcmp(kind, "LINE") == 0);
        } else if (sscanf(line, "w %x %x %15s %x", &a, &b, name, &c) == 4) {
            if (cur == NULL || cur->n >= MAX_WRITES) { fclose(f); return 0; }
            cur->pc[cur->n] = a;
            cur->off[cur->n] = (uint16_t)b;
            cur->val[cur->n] = (uint16_t)c;
            cur->n++;
        } else if (strncmp(line, "end", 3) == 0) {
            cur = NULL;
        }
    }
    fclose(f);
    return g_nprog > 0;
}

/* The test's own shadow of the write-only registers, fed from the
 * stream (never read back from the model). */
static uint16_t g_shadow[0x40];

static void shadow_to_prog(line_prog_t *p)
{
    p->con0 = g_shadow[O_BLTCON0 >> 1];
    p->con1 = g_shadow[O_BLTCON1 >> 1];
    p->afwm = g_shadow[O_BLTAFWM >> 1];
    p->alwm = g_shadow[O_BLTALWM >> 1];
    p->amod = g_shadow[O_BLTAMOD >> 1];
    p->bmod = g_shadow[O_BLTBMOD >> 1];
    p->cmod = g_shadow[O_BLTCMOD >> 1];
    p->dmod = g_shadow[O_BLTDMOD >> 1];
    p->adat = g_shadow[O_BLTADAT >> 1];
    p->bdat = g_shadow[O_BLTBDAT >> 1];
    p->aptl = g_shadow[O_BLTAPTL >> 1];
    p->size = g_shadow[O_BLTSIZE >> 1];
    /* node012D: "The least significant bit of all pointers and modulos
     * is ignored"; node011B: 19 address bits on a 512 KB machine. */
    p->cpt = (((uint32_t)(g_shadow[O_BLTCPTH >> 1] & 7u) << 16) | g_shadow[O_BLTCPTL >> 1])
             & 0x0007FFFEu;
    p->dpt = (((uint32_t)(g_shadow[O_BLTDPTH >> 1] & 7u) << 16) | g_shadow[O_BLTDPTL >> 1])
             & 0x0007FFFEu;
}

/* ================================================================== *
 * GROUP 1 + 2 - the 28 programs against the oracle
 * ================================================================== */
static void test_group1_kickstart_programs(void)
{
    static pixel_t px[MAX_PIXELS];
    int i;
    int line_programs = 0;
    int continuation = 0;
    int no_adat_mismatch = 0;
    int label_mismatch = 0;
    int consistent = 1;
    int precondition_ok = 1;
    int whitebox_ok = 1;
    int all_exact = 1;
    int ran_to_end = 1;
    int visible_sum = 0;
    int plane1_pixels = 0;
    int tie_programs[8];
    int n_tie_programs = 0;
    unsigned total_bad_bits = 0u;
    char msg[512];

    printf("test_group1_kickstart_programs\n");

    CHECK(load_stream(STREAM_PATH),
          "the committed write stream loads (releases/R0450_Blitter_Line_Fidelity/tests/"
          "host/kickstart13_blitter_write_stream.txt)");
    if (g_nprog == 0) {
        return;
    }
    CHECK(g_nprog == 36 && g_plane[0] != 0u && g_plane[1] != 0u && g_bpr > 0,
          "...36 programs from reset through BLTSIZE #36, with the two plane bases and the "
          "bitmap's bytes per row in its header");
    CHECK(fresh_machine(&g_m), "a machine composes");

    /* Plane 1 cleared, plane 2 pre-set ENTIRELY to ones (A1.6, M-4). The
     * two rasters are contiguous: plane 1 runs up to plane 2's base. */
    {
        uint32_t a;
        uint32_t len = g_plane[1] - g_plane[0];

        for (a = 0u; a < len; a += 2u) {
            put(&g_m, g_plane[0] + a, 0x0000u);
            put(&g_m, g_plane[1] + a, 0xFFFFu);
        }
    }
    memset(g_shadow, 0, sizeof g_shadow);

    for (i = 0; i < g_nprog; i++) {
        stream_prog_t *sp = &g_prog[i];
        int w;
        int has_adat = 0;
        int is_line;
        line_prog_t p;

        for (w = 0; w < sp->n; w++) {
            uint16_t off = sp->off[w];

            if (off == O_BLTSIZE) {
                break;            /* BLTSIZE is always the program's last record */
            }
            g_shadow[off >> 1] = sp->val[w];
            if (off == O_BLTADAT) { has_adat = 1; }
            wr(&g_m, off, sp->val[w]);
        }
        if (w != sp->n - 1 || sp->off[w] != O_BLTSIZE) {
            precondition_ok = 0;
            snprintf(msg, sizeof msg, "program #%d does not end in its BLTSIZE write",
                     sp->number);
            CHECK(0, msg);
            continue;
        }
        g_shadow[O_BLTSIZE >> 1] = sp->val[w];
        shadow_to_prog(&p);
        is_line = (p.con1 & LINEM) != 0u;
        if (is_line != sp->labelled_line) { label_mismatch++; }

        if (!is_line) {
            /* AREA: replayed for the state it leaves, not asserted. */
            wr(&g_m, O_BLTSIZE, sp->val[w]);
            if (!finish_blit(&g_m)) { ran_to_end = 0; }
            continue;
        }

        line_programs++;
        if (!has_adat) { continuation++; }
        if ((has_adat == 0) != (sp->no_adat_marker != 0)) { no_adat_mismatch++; }

        {
            int h = (int)((p.size >> 6) & 0x03FFu);
            int dx = h - 1;
            int dy = s16(p.bmod) / 2;
            int ties = 0;
            int n;
            int visible = 0;
            unsigned words = 0u;
            unsigned bad;
            int k;
            int plane;
            uint32_t base;
            int x1;
            int y1;

            /* The ROM's setup, asserted rather than assumed: W = 2,
             * SING = 0, C = D, BLTDMOD never written, a CONSISTENT 1x
             * triple (BLTAPTL = 2dy - dx as written, BLTAMOD =
             * 2(dy - dx), BLTBMOD = 2dy, SIGN = the accumulator's sign). */
            if ((p.size & 0x3Fu) != 2u || (p.con1 & SING) != 0u || p.cpt != p.dpt
                    || p.dmod != 0u || (p.con0 & (USEA | USEC | USED)) != (USEA | USEC | USED)
                    || (p.con0 & USEB) != 0u) {
                precondition_ok = 0;
            }
            if (dx != (s16(p.bmod) - s16(p.amod)) / 2
                    || s16(p.aptl) != 2 * dy - dx
                    || (((p.con1 & SIGNF) != 0u) != (2 * dy - dx < 0))) {
                consistent = 0;
            }
            plane = (p.cpt >= g_plane[1]) ? 1 : 0;
            base = g_plane[plane];
            x1 = (int)(((p.cpt - base) % (uint32_t)g_bpr) * 8u) + (int)(p.con0 >> 12);
            y1 = (int)((p.cpt - base) / (uint32_t)g_bpr);

            n = line_oracle(&p, 1, px, &ties);
            if (n < 0) {
                snprintf(msg, sizeof msg, "program #%d: the oracle does not cover its setup",
                         sp->number);
                CHECK(0, msg);
                all_exact = 0;
                continue;
            }

            snapshot(&g_m, g_before);
            memcpy(g_expect, g_before, sizeof g_expect);
            apply_line(&p, px, n, g_expect, p.dpt - p.cpt);
            for (k = 0; k < n; k++) {
                uint32_t wi = (px[k].addr & 0x0007FFFEu) / 2u;

                if ((g_before[wi] & px[k].bit) != (g_expect[wi] & px[k].bit)) { visible++; }
            }

            /* THE WRITE THAT STARTS IT, and the white-box read before
             * the first step: rot16(BLTADAT as last written, START). */
            wr(&g_m, O_BLTSIZE, sp->val[w]);
            if (g_m.chipset.blt_a_hold != ror16(p.adat, (unsigned)(p.con0 >> 12))) {
                whitebox_ok = 0;
            }
            if (!finish_blit(&g_m)) { ran_to_end = 0; }
            snapshot(&g_m, g_before);            /* now the AFTER image */
            bad = count_diff_bits(g_before, g_expect, &words);
            total_bad_bits += bad;
            if (bad != 0u) { all_exact = 0; }
            if ((p.con0 & 0xFFu) == 0xEAu) {
                plane1_pixels += n;
            }
            visible_sum += visible;
            if (ties > 0 && n_tie_programs < 8) {
                tie_programs[n_tie_programs++] = sp->number;
            }
            snprintf(msg, sizeof msg,
                     "#%d %s LF $%02X START %2d oct(SUD,SUL,AUL)=(%d,%d,%d) dx %2d dy %2d "
                     "(%3d,%3d)->(%3d,%3d)%s: %d pixels, %d visible - %s%s",
                     sp->number, plane ? "plane 2" : "plane 1", (unsigned)(p.con0 & 0xFFu),
                     (int)(p.con0 >> 12), (p.con1 & SUD) != 0u, (p.con1 & SUL) != 0u,
                     (p.con1 & AUL) != 0u, dx, dy, x1, y1, x1 + px[n - 1].dx_rel,
                     y1 + px[n - 1].dy_rel, has_adat ? "" : " [no BLTADAT: continuation]",
                     n, visible,
                     bad == 0u ? "the delta over all 512 KB of chip RAM equals the oracle's"
                               : "DIFFERS from the oracle",
                     ties > 0 ? " [*** a pixel here rests on C-BL4's TIE convention, "
                                "not on a hardware fact]" : "");
            CHECK(bad == 0u, msg);
            if (bad != 0u) {
                printf("         %u bit(s) in %u word(s) differ\n", bad, words);
            }
            if (ties > 0) {
                for (k = 0; k < n; k++) {
                    if (px[k].tie) {
                        printf("         tie pixel k=%d at (%d, %d) - C-BL4 steps the minor "
                               "axis on acc = 0\n", k, x1 + px[k].dx_rel, y1 + px[k].dy_rel);
                    }
                }
            }
        }
    }

    CHECK(line_programs == 28 && continuation == 14,
          "*** 28 LINE programs, and the 14 second-plane ones load NO BLTADAT - the "
          "continuation case, exactly as the stream marks them");
    CHECK(no_adat_mismatch == 0 && label_mismatch == 0,
          "...the stream's LINE/AREA labels and continuation markers agree with the writes "
          "themselves");
    CHECK(precondition_ok,
          "...every LINE program is W = 2, SING = 0, BLTCPT = BLTDPT, BLTDMOD never "
          "written, USEA/USEC/USED with USEB clear - the setup the oracle covers");
    CHECK(consistent,
          "...and every one is a CONSISTENT 1x Bresenham triple: dx = h - 1 = (BLTBMOD - "
          "BLTAMOD)/2, dy = BLTBMOD/2, BLTAPTL written as 2dy - dx (ODD for odd dx - D1's "
          "pointer mask drops that bit, decision-neutrally) and SIGN its sign");
    CHECK(plane1_pixels == 351,
          "...the fourteen visible (LF $EA) lines specify 351 pixels, the amendment's own "
          "figure (A1.1, M-1)");
    CHECK(ran_to_end, "every blit of the stream ran to its end");
    CHECK(whitebox_ok,
          "*** at every LINE BLTSIZE, BEFORE the first step, blt_a_hold = rot16(BLTADAT, "
          "START as of BLTSIZE) - never the load's stale rotation, never the previous "
          "blit's final bit (C-BL20)");
    snprintf(msg, sizeof msg,
             "*** ALL 28 PROGRAMS DRAW EXACTLY THE ORACLE'S PIXELS, IN THE ROM'S ORDER - "
             "%d oracle pixels visibly change a bit, %u bit(s) differ in total",
             visible_sum, total_bad_bits);
    CHECK(all_exact, msg);
    {
        int t27 = 0, t28 = 0, t33 = 0, t34 = 0, others = 0, t;

        for (t = 0; t < n_tie_programs; t++) {
            switch (tie_programs[t]) {
            case 27: t27 = 1; break;
            case 28: t28 = 1; break;
            case 33: t33 = 1; break;
            case 34: t34 = 1; break;
            default: others = 1; break;
            }
        }
        CHECK(t27 && t28 && t33 && t34 && !others && n_tie_programs == 4,
              "*** exactly four programs place a pixel by the tie rule - #27 and #33 "
              "(visible) and their plane-2 twins #28 and #34 - and THOSE ASSERT C-BL4's "
              "CONVENTION, NOT A HARDWARE FACT; the other 24 are tie-free");
    }
}

/* ================================================================== *
 * GROUP 3 - the probes
 * ================================================================== */
#define PROBE_BUF   0x00010000u      /* C raster */
#define PROBE_DBUF  0x00012000u      /* a separate D raster (C-BL21's second probe) */
#define PROBE_BPR   8u
#define PROBE_ROWS  64u

static void probe_clear(am_machine_t *m, uint32_t base, uint16_t fill)
{
    uint32_t a;

    for (a = 0u; a < PROBE_BPR * PROBE_ROWS; a += 2u) {
        put(m, base + a, fill);
    }
}

/* One LINE program in node0129's own 2x setup (4dy - 2dx, 4(dy - dx),
 * 4dy), register by register - a program THIS test writes, so the
 * oracle's inputs are the test's own numbers. Everything but BLTADAT and
 * BLTSIZE; the caller orders those. */
static void probe_setup(am_machine_t *m, line_prog_t *p, int start, uint16_t oct,
                        int dx, int dy, uint32_t cpt, uint32_t dpt, uint16_t cmod,
                        uint16_t dmod)
{
    int acc = 4 * dy - 2 * dx;

    memset(p, 0, sizeof(*p));
    p->con0 = (uint16_t)(((unsigned)start << 12) | USEA | USEC | USED | 0xEAu);
    p->con1 = (uint16_t)(oct | LINEM | ((acc < 0) ? SIGNF : 0u));
    p->afwm = 0xFFFFu;
    p->alwm = 0xFFFFu;
    p->amod = (uint16_t)(4 * (dy - dx));
    p->bmod = (uint16_t)(4 * dy);
    p->cmod = cmod;
    p->dmod = dmod;
    p->adat = 0x8000u;
    p->bdat = 0xFFFFu;
    p->aptl = (uint16_t)acc;
    p->size = (uint16_t)(((unsigned)(dx + 1) << 6) | 2u);
    p->cpt = cpt;
    p->dpt = dpt;
    wr(m, O_BLTCON0, p->con0);
    wr(m, O_BLTCON1, p->con1);
    wr(m, O_BLTAFWM, p->afwm);
    wr(m, O_BLTALWM, p->alwm);
    wr(m, O_BLTAMOD, p->amod);
    wr(m, O_BLTBMOD, p->bmod);
    wr(m, O_BLTCMOD, p->cmod);
    wr(m, O_BLTDMOD, p->dmod);
    wr(m, O_BLTAPTH, 0x0000u);
    wr(m, O_BLTAPTL, p->aptl);
    wr(m, O_BLTCPTH, (uint16_t)(cpt >> 16));
    wr(m, O_BLTCPTL, (uint16_t)cpt);
    wr(m, O_BLTDPTH, (uint16_t)(dpt >> 16));
    wr(m, O_BLTDPTL, (uint16_t)dpt);
    wr(m, O_BLTBDAT, p->bdat);
}

static int probe_run_and_compare(am_machine_t *m, const line_prog_t *p, unsigned *bad_out)
{
    static pixel_t px[MAX_PIXELS];
    int ties = 0;
    int n = line_oracle(p, 2, px, &ties);
    unsigned words = 0u;

    if (n < 0) { *bad_out = 9999u; return 0; }
    snapshot(m, g_before);
    memcpy(g_expect, g_before, sizeof g_expect);
    apply_line(p, px, n, g_expect, p->dpt - p->cpt);
    wr(m, O_BLTSIZE, p->size);
    if (!finish_blit(m)) { *bad_out = 9999u; return 0; }
    snapshot(m, g_before);
    *bad_out = count_diff_bits(g_before, g_expect, &words);
    return *bad_out == 0u;
}

static void test_group3_probes(void)
{
    line_prog_t p;
    unsigned bad = 0u;
    char msg[400];

    printf("test_group3_probes\n");

    /* ---- C-BL20: ASH changed between the BLTADAT load and BLTSIZE ---- */
    CHECK(fresh_machine(&g_m), "a machine composes");
    probe_clear(&g_m, PROBE_BUF, 0x0000u);
    /* major right, minor down: SUD = 1, AUL = 0, SUL = 0 (F-BL3). */
    probe_setup(&g_m, &p, 3, SUD, 9, 2, PROBE_BUF + 2u * PROBE_BPR, PROBE_BUF + 2u * PROBE_BPR,
                PROBE_BPR, PROBE_BPR);
    wr(&g_m, O_BLTADAT, 0x8000u);                    /* loaded with ASH 3 ... */
    CHECK(g_m.chipset.blt_a_hold == 0x1000u,
          "C-BL20 probe: BLTADAT $8000 loaded with ASH 3 is rotated AT THE LOAD to $1000 "
          "(C-BL13 still governs the load in LINE mode)");
    p.con0 = (uint16_t)((p.con0 & 0x0FFFu) | (11u << 12));
    wr(&g_m, O_BLTCON0, p.con0);                     /* ... then START becomes 11 */
    CHECK(probe_run_and_compare(&g_m, &p, &bad),
          "*** C-BL20: START changed to 11 AFTER the load - the line starts at bit 11 of "
          "its word (x = 11), START as of BLTSIZE, and every pixel of the 10-pixel line is "
          "where the oracle puts it; the ratified rendering (the load's stale rotation) "
          "would start it at x = 3");
    if (bad != 0u) { printf("         %u bit(s) differ\n", bad); }

    /* ---- the continuation: two LINE blits, ONE BLTADAT load ---- */
    CHECK(fresh_machine(&g_m), "a machine composes");
    probe_clear(&g_m, PROBE_BUF, 0x0000u);
    probe_setup(&g_m, &p, 2, SUD, 20, 0, PROBE_BUF, PROBE_BUF, PROBE_BPR, PROBE_BPR);
    wr(&g_m, O_BLTADAT, 0x8000u);
    CHECK(probe_run_and_compare(&g_m, &p, &bad),
          "continuation probe, first blit: a 21-pixel horizontal line from x = 2 - the bit "
          "moves across a word boundary");
    CHECK(g_m.chipset.blt_adat == 0x8000u && g_m.chipset.blt_a_hold != 0x2000u,
          "...after it the MOVING bit is not START's any more, while BLTADAT still holds "
          "the $8000 the program loaded (the bit moves in blt_a_hold, D4 step 6)");
    probe_setup(&g_m, &p, 5, SUD, 12, 3, PROBE_BUF + 20u * PROBE_BPR,
                PROBE_BUF + 20u * PROBE_BPR, PROBE_BPR, PROBE_BPR);
    /* NO BLTADAT write: Kickstart's second-plane pattern. */
    CHECK(probe_run_and_compare(&g_m, &p, &bad),
          "*** CONTINUATION: the second LINE blit, with NO BLTADAT load since the first, "
          "starts at ITS OWN START (x = 5) - rot16(BLTADAT, START) at BLTSIZE - and not "
          "from the first blit's final bit position (C-BL20's continuation clause)");
    if (bad != 0u) { printf("         %u bit(s) differ\n", bad); }

    /* ---- C-BL21: BLTDMOD != BLTCMOD ---- */
    {
        static const uint16_t dmods[3] = { 0x0000u, 0x0018u, 0xFFF0u };
        int d;

        for (d = 0; d < 3; d++) {
            CHECK(fresh_machine(&g_m), "a machine composes");
            probe_clear(&g_m, PROBE_BUF, 0x0000u);
            /* major down, minor right: SUD = 0, AUL = 0, SUL = 0. */
            probe_setup(&g_m, &p, 6, 0u, 17, 5, PROBE_BUF + 4u * PROBE_BPR,
                        PROBE_BUF + 4u * PROBE_BPR, PROBE_BPR, dmods[d]);
            wr(&g_m, O_BLTADAT, 0x8000u);
            snprintf(msg, sizeof msg,
                     "*** C-BL21: a steep 18-pixel line with BLTCMOD = %u and BLTDMOD = $%04X "
                     "draws every pixel on its own row - D steps by BLTCMOD and BLTDMOD is not "
                     "consulted in LINE mode",
                     (unsigned)PROBE_BPR, (unsigned)dmods[d]);
            CHECK(probe_run_and_compare(&g_m, &p, &bad), msg);
            if (bad != 0u) { printf("         %u bit(s) differ\n", bad); }
        }
    }

    /* ---- C-BL21: BLTCPT != BLTDPT at setup ----
     * [R0556 / ADR-0036 Amendment A4, RATIFIED 2026-11-08 (D4-A4): REWRITTEN
     * to assert the re-decided rule, as R0549 rewrote C-BL1's probe. Before,
     * it asserted "every pixel's word lands in D's raster at D's own row" and
     * "C's raster is untouched": the rendering A1 chose, D stepping by
     * BLTCMOD from BLTDPT. Now pixel 0 lands at BLTDPT and pixels 1-21 in C's
     * raster at C's address, each through LF with the C word of its own step;
     * D's raster holds pixel 0's word alone.] */
    {
        uint32_t a;
        unsigned d_changed = 0u;
        unsigned c_changed = 0u;

        CHECK(fresh_machine(&g_m), "a machine composes");
        /* C raster: a pattern that differs row by row, so a D word that
         * took the WRONG C row, or D written into C's raster, shows. */
        for (a = 0u; a < PROBE_BPR * PROBE_ROWS; a += 2u) {
            put(&g_m, PROBE_BUF + a, (uint16_t)(0x0101u * (uint16_t)((a / PROBE_BPR) + 1u)));
        }
        probe_clear(&g_m, PROBE_DBUF, 0x0000u);
        /* major down, minor left: SUD = 0, AUL = 0, SUL = 1. */
        probe_setup(&g_m, &p, 9, SUL, 21, 8, PROBE_BUF + 3u * PROBE_BPR + 2u,
                    PROBE_DBUF + 3u * PROBE_BPR + 2u, PROBE_BPR, 0x0000u);
        wr(&g_m, O_BLTADAT, 0x8000u);
        CHECK(probe_run_and_compare(&g_m, &p, &bad),
              "*** C-BL21 with BLTCPT != BLTDPT (separate C and D rasters, BLTDMOD 0), "
              "R0556 / ADR-0036 A4: pixel 0 lands at BLTDPT and every later pixel at C's "
              "address, each word the C word of its own step through LF - D takes C after "
              "every pixel (D4-A4). The whole 512 KB equals the oracle");
        if (bad != 0u) { printf("         %u bit(s) differ\n", bad); }
        for (a = 0u; a < PROBE_BPR * PROBE_ROWS; a += 2u) {
            if (peek(&g_m, PROBE_DBUF + a) != 0x0000u) {
                d_changed++;
            }
            if (peek(&g_m, PROBE_BUF + a) != (uint16_t)(0x0101u * (uint16_t)((a / PROBE_BPR) + 1u))) {
                c_changed++;
            }
        }
        snprintf(msg, sizeof msg,
                 "...and D's raster holds exactly ONE written word, pixel 0's at BLTDPT (%u), "
                 "while C's raster took the other pixels (%u word(s) changed)",
                 d_changed, c_changed);
        CHECK(d_changed == 1u && peek(&g_m, p.dpt) != 0x0000u && c_changed >= 1u, msg);
    }
}

/* ================================================================== *
 * GROUP 4 - the white-box assertion (C-9)
 * ================================================================== */
static void test_group4_whitebox(void)
{
    printf("test_group4_whitebox\n");

    /* AREA: the load's rotation stands through BLTSIZE. */
    CHECK(fresh_machine(&g_m), "a machine composes");
    wr(&g_m, O_BLTCON1, 0x0000u);                          /* AREA, DESC 0 */
    wr(&g_m, O_BLTCON0, (uint16_t)(4u << 12));             /* ASH 4, no channel */
    wr(&g_m, O_BLTADAT, 0x0001u);
    CHECK(g_m.chipset.blt_a_hold == ror16(0x0001u, 4u),
          "AREA: BLTADAT $0001 loaded with ASH 4 presents ror16($0001, 4) = $1000");
    wr(&g_m, O_BLTCON0, (uint16_t)(9u << 12));             /* ASH 9 before BLTSIZE */
    wr(&g_m, O_BLTSIZE, (uint16_t)((1u << 6) | 1u));
    CHECK(g_m.chipset.blt_busy == 1u && g_m.chipset.blt_a_hold == 0x1000u,
          "*** AREA: after the BLTSIZE write and BEFORE the first step blt_a_hold is STILL "
          "$1000 - an AREA BLTSIZE leaves it as the load left it (its first word "
          "re-derives it, D3 step 2)");
    (void)finish_blit(&g_m);

    /* LINE: BLTSIZE sets rot16(blt_adat, START). */
    CHECK(fresh_machine(&g_m), "a machine composes");
    wr(&g_m, O_BLTCON1, LINEM);
    wr(&g_m, O_BLTCON0, (uint16_t)(4u << 12));
    wr(&g_m, O_BLTADAT, 0x8000u);
    CHECK(g_m.chipset.blt_a_hold == 0x0800u,
          "LINE: BLTADAT $8000 loaded with ASH 4 presents $0800 at the load (C-BL13, "
          "rightward because LINE = 1)");
    wr(&g_m, O_BLTCON0, (uint16_t)(11u << 12));
    wr(&g_m, O_BLTSIZE, (uint16_t)((4u << 6) | 2u));
    CHECK(g_m.chipset.blt_busy == 1u && g_m.chipset.blt_a_hold == ror16(0x8000u, 11u),
          "*** LINE: after the BLTSIZE write and BEFORE the first step blt_a_hold = "
          "rot16($8000, 11) = $0010 - START as of BLTSIZE, not the load's $0800 (C-BL20)");
    (void)finish_blit(&g_m);

    /* The FORM is the rotation (blt_rot16's one spelling), not a shift. */
    CHECK(fresh_machine(&g_m), "a machine composes");
    wr(&g_m, O_BLTCON1, LINEM);
    wr(&g_m, O_BLTCON0, 0x0000u);
    wr(&g_m, O_BLTADAT, 0x0003u);
    wr(&g_m, O_BLTCON0, (uint16_t)(1u << 12));
    wr(&g_m, O_BLTSIZE, (uint16_t)((2u << 6) | 2u));
    CHECK(g_m.chipset.blt_a_hold == 0x8001u,
          "LINE: BLTADAT $0003 with START 1 gives rot16 = $8001 at BLTSIZE - the rotation "
          "of D3 step 0's one spelling, not a zero-filled shift ($0001)");
    (void)finish_blit(&g_m);

    /* And again without a load: the continuation, at the scalar. */
    wr(&g_m, O_BLTCON0, (uint16_t)(7u << 12));
    wr(&g_m, O_BLTSIZE, (uint16_t)((2u << 6) | 2u));
    CHECK(g_m.chipset.blt_a_hold == ror16(0x0003u, 7u),
          "LINE, no load since the previous LINE blit: BLTSIZE re-derives rot16(blt_adat, "
          "START) from the register the program loaded - the continuation, at the scalar");
    (void)finish_blit(&g_m);
}

int main(void)
{
    printf("R0450 - Blitter LINE fidelity (ADR-0036 Amendment A1): Kickstart 1.3's 28 line "
           "programs, the C-BL20/C-BL21 probes, the white-box assertion\n");
    test_group1_kickstart_programs();
    test_group3_probes();
    test_group4_whitebox();
    if (g_failures != 0) {
        printf("\n%d BLITTER LINE CHECK(S) FAILED\n", g_failures);
        return 1;
    }
    printf("\nALL BLITTER LINE (KICKSTART) CHECKS PASSED\n");
    return 0;
}
