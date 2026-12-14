/*
 * test_custom_mirror.c - R0591 (ADR-0016 Amendment A3, CC-52, RATIFIED by Francesco 2026-12-14, his Q1 "a: ratifico (Recommended)" and Q2 "a: tutto il blocco $DF
 * (Recommended)"; releases/R0591_Custom_Mirror/specs/spec.md section 4): a CPU access with A23-A16 = $DF is a custom-register access at register offset (address AND $1FE),
 * class ARBITRATED, both directions, the word and lane rules unchanged. T-M1 .. T-M10.
 *
 * ONE SOURCE BUILT TWICE (R0565's, R0584's and R0585's shape): against aminds_machine and, with R0591_TREE_REFERENCE, against aminds_reference (the Frozen Reference corrected for the
 * thirteenth time). FAIL-FIRST: with -DR0591_BASE the SAME source is linked by hand against the libraries of a `git archive` of the base (tests/host/failfirst_base_r0591.sh); the new
 * behaviours fail there. R0591_BASE changes only the tree's name in the report.
 *
 * THE METHOD: two identical composed machines are run in LOCKSTEP. Every access made through the CANONICAL address ($DFF000 + offset) on machine A is made through the MIRROR address on
 * machine B, so a register that depends on the beam (VPOSR, VHPOSR) or has a read effect (DSKBYTR, CLXDAT, the strobes) is compared fairly. Expected values that no machine produces
 * are written as literals from the ratified text and the AHRM (INTENAR after INTENA $C020 is $4020: bit 15 SETs, node0060/F-II2); the equality with the canonical address is the
 * rule itself. Every assertion a mutant must fail is printed "*** T-M<n>" so that mutate_custom_mirror.py can match it. Nothing here reads the ROM or an ADF.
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

#if defined(R0591_BASE) && defined(R0591_TREE_REFERENCE)
#define TREE_NAME "the FROZEN REFERENCE tree (BASE, before R0591)"
#elif defined(R0591_BASE)
#define TREE_NAME "the machine tree (BASE, before R0591)"
#elif defined(R0591_TREE_REFERENCE)
#define TREE_NAME "the FROZEN REFERENCE tree (corrected)"
#else
#define TREE_NAME "the machine tree"
#endif

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond, ...) \
    do { \
        g_checks++; \
        if (cond) { \
            printf("  [PASS] "); printf(__VA_ARGS__); printf("\n"); \
        } else { \
            printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); \
            g_failures++; \
        } \
    } while (0)

/* Literals, never imported from the implementation. */
#define CANON 0x00DFF000u      /* the register page's base: canonical address = CANON + offset */
#define BANK  0x00DF0000u      /* the bank's base: mirror address = BANK + (page << 9) + offset */

static am_machine_t *new_machine(void)
{
    am_machine_t *m = calloc(1u, sizeof(am_machine_t));

    if (m == NULL) {
        fprintf(stderr, "out of memory\n");
        exit(2);
    }
    if (am_machine_init(m) != AM_OK) {
        fprintf(stderr, "am_machine_init failed\n");
        exit(2);
    }
    return m;
}

static uint16_t rd16(am_machine_t *m, uint32_t a) { uint16_t v = 0xEEEEu; (void)am_memory_read16(&m->memory, a, &v); return v; }
static uint8_t  rd8 (am_machine_t *m, uint32_t a) { uint8_t  v = 0xEEu;   (void)am_memory_read8 (&m->memory, a, &v); return v; }
static uint32_t rd32(am_machine_t *m, uint32_t a) { uint32_t v = 0xEEEEEEEEu; (void)am_memory_read32(&m->memory, a, &v); return v; }
static void wr16(am_machine_t *m, uint32_t a, uint16_t v) { (void)am_memory_write16(&m->memory, a, v); }
static void wr8 (am_machine_t *m, uint32_t a, uint8_t  v) { (void)am_memory_write8 (&m->memory, a, v); }

/* a lockstep pair: A takes the canonical address, B the mirror */
typedef struct { am_machine_t *a, *b; } pair_t;

static pair_t new_pair(void)
{
    pair_t p;

    p.a = new_machine();
    p.b = new_machine();
    return p;
}

static void free_pair(pair_t *p) { free(p->a); free(p->b); }

/* the same prologue on both: INTENA SET, ADKCON SET, a joystick on port 1 (JOY1DAT) and a mouse step on port 0 (JOY0DAT), made through the CANONICAL page on both */
static void seed(pair_t *p)
{
    am_machine_t *m[2];
    unsigned i;

    m[0] = p->a; m[1] = p->b;
    for (i = 0u; i < 2u; i++) {
        wr16(m[i], CANON + 0x09Au, 0xC020u);                       /* INTENA: SET | INTEN | VERTB */
        wr16(m[i], CANON + 0x09Eu, 0x8100u);                       /* ADKCON: SET | bit 8 */
        (void)am_chipset_joy_pins(&m[i]->chipset, 1u, 1u, 0u, 0u, 1u);   /* a direction on port 1 */
        (void)am_chipset_joy_pins(&m[i]->chipset, 0u, 0u, 1u, 1u, 0u);   /* a movement on port 0 */
    }
}

static int step_both(pair_t *p, uint32_t cck)
{
    return am_bus_elapse(&p->a->bus, cck, &p->a->memory) == AM_OK && am_bus_elapse(&p->b->bus, cck, &p->b->memory) == AM_OK;
}

/* ------------------------------------------------------------------ T-M1: reads, the register and its mirror */
static void t_m1(void)
{
    pair_t p = new_pair();
    uint16_t c, v;

    printf("T-M1: a word read at the bank equals the read at $DFF000 + offset\n");
    seed(&p);
    (void)step_both(&p, 400u);
    c = rd16(p.a, CANON + 0x00Cu); v = rd16(p.b, BANK + 0x00Cu);
    CHECK(c != 0u && v == c, "*** T-M1 JOY1DAT: read16 $DF000C = $%04X, read16 $DFF00C = $%04X (the pad's direction, not $0000)", v, c);
    c = rd16(p.a, CANON + 0x00Au); v = rd16(p.b, BANK + 0x00Au);
    CHECK(c != 0u && v == c, "*** T-M1 JOY0DAT: read16 $DF000A = $%04X, read16 $DFF00A = $%04X", v, c);
    c = rd16(p.a, CANON + 0x01Cu); v = rd16(p.b, BANK + 0x01Cu);
    CHECK(c == 0x4020u && v == 0x4020u, "*** T-M1 INTENAR: read16 $DF001C = $%04X, $DFF01C = $%04X (want $4020 both: INTENA SET $C020, bit 15 sets, F-II2)", v, c);
    c = rd16(p.a, CANON + 0x010u); v = rd16(p.b, BANK + 0x010u);
    CHECK(c != 0u && v == c, "*** T-M1 ADKCONR: read16 $DF0010 = $%04X, $DFF010 = $%04X", v, c);
    c = rd16(p.a, CANON + 0x006u); v = rd16(p.b, BANK + 0x006u);
    CHECK(c != 0u && v == c, "*** T-M1 VHPOSR (the beam): read16 $DF0006 = $%04X, $DFF006 = $%04X (the beam has moved: not $0000)", v, c);
    c = rd16(p.a, CANON + 0x004u); v = rd16(p.b, BANK + 0x004u);
    CHECK(v == c, "*** T-M1 VPOSR (the beam): read16 $DF0004 = $%04X, $DFF004 = $%04X", v, c);
    c = rd16(p.a, CANON + 0x002u); v = rd16(p.b, BANK + 0x002u);
    CHECK(v == c, "*** T-M1 DMACONR: read16 $DF0002 = $%04X, $DFF002 = $%04X", v, c);
    free_pair(&p);
}

/* ------------------------------------------------------------------ T-M2: writes (the write half; no title executes it, row R-CUST-MIRROR-POTGO) */
static void t_m2(void)
{
    pair_t p = new_pair();
    uint16_t pot_before;

    printf("T-M2: a word write at the bank reaches the chipset as at $DFF000 + offset (POTGO, INTENA SET/CLR)\n");
    seed(&p);
    pot_before = p.b->chipset.potgo;
    wr16(p.a, CANON + 0x034u, 0x0C00u);
    wr16(p.b, BANK + 0x034u, 0x0C00u);
    CHECK(p.a->chipset.potgo == 0x0C00u && p.b->chipset.potgo == 0x0C00u && pot_before != 0x0C00u,
          "*** T-M2 POTGO: write16 $0C00 at $DF0034 leaves potgo = $%04X, at $DFF034 $%04X (want $0C00 both; before $%04X)", p.b->chipset.potgo, p.a->chipset.potgo, pot_before);
    wr16(p.a, CANON + 0x09Au, 0x8008u);                              /* INTENA SET bit 3 */
    wr16(p.b, BANK + 0x409Au, 0x8008u);                              /* the same register through page $20 of the bank */
    CHECK(rd16(p.a, CANON + 0x01Cu) == 0x4028u && rd16(p.b, CANON + 0x01Cu) == 0x4028u,
          "*** T-M2 INTENA SET through $DF409A: INTENAR reads $%04X (want $4028 = $4020 | $0008)", rd16(p.b, CANON + 0x01Cu));
    wr16(p.a, CANON + 0x09Au, 0x0020u);                              /* INTENA CLR bit 5 */
    wr16(p.b, BANK + 0xFE9Au, 0x0020u);                              /* the same register through the bank's LAST page ($DFFE9A) */
    CHECK(rd16(p.a, CANON + 0x01Cu) == 0x4008u && rd16(p.b, CANON + 0x01Cu) == 0x4008u,
          "*** T-M2 INTENA CLR through $DFFE9A (bit 15 clear = CLR, the word reached the chipset whole): INTENAR reads $%04X (want $4008)", rd16(p.b, CANON + 0x01Cu));
    /* a register ABOVE $0FF (A8 set): BPLCON0 $100 and BPL1MOD $108 through two mirror pages - the register select keeps A8 (an absolute check: both pairs of a lockstep run would carry a
     * wrong select alike) */
    wr16(p.b, BANK + 0x4100u, 0x4200u);
    wr16(p.b, BANK + 0xFC08u + 0x100u, 0xFFF0u);                    /* $DFFD08: page 126, offset $108 */
    CHECK(p.b->chipset.bplcon0 == 0x4200u && p.b->chipset.bpl1mod == (int16_t)0xFFF0u,
          "*** T-M2 BPLCON0 written at $DF4100 = $%04X (want $4200), BPL1MOD written at $DFFD08 = $%04X (want $FFF0): A8 selects the register", p.b->chipset.bplcon0, (unsigned)(uint16_t)p.b->chipset.bpl1mod);
    /* a read-only offset written through the bank is ignored (the direction rule travels with the decode) */
    {
        uint16_t j = rd16(p.b, CANON + 0x00Cu);
        wr16(p.b, BANK + 0x00Cu, 0xFFFFu);
        CHECK(rd16(p.b, CANON + 0x00Cu) == j && j != 0u, "*** T-M2 a write16 at $DF000C (JOY1DAT is read-only) is ignored: still $%04X", rd16(p.b, CANON + 0x00Cu));
    }
    /* a write-only offset read through the bank is the placeholder $0000 */
    CHECK(rd16(p.b, BANK + 0x034u) == 0x0000u && rd16(p.a, CANON + 0x034u) == 0x0000u, "*** T-M2 a read16 at $DF0034 (POTGO is write-only) reads $0000, as at $DFF034");
    free_pair(&p);
}

/* ------------------------------------------------------------------ T-M3: the 512-byte pages of the bank (A8-A1), every register, every page */
static void t_m3(void)
{
    pair_t p = new_pair();
    unsigned page, off, bad = 0u, n = 0u;
    unsigned nonzero = 0u;

    printf("T-M3: every page of the bank decodes alike - all 128 pages x 256 word offsets, lockstep\n");
    seed(&p);
    for (page = 0u; page < 128u; page++) {
        for (off = 0u; off < 512u; off += 2u) {
            uint16_t c = rd16(p.a, CANON + off);
            uint16_t v = rd16(p.b, BANK + (page << 9) + off);

            n++;
            if (c != 0u) { nonzero++; }
            if (c != v) {
                if (bad < 4u) { printf("    page %u offset $%03X: mirror $%04X, canonical $%04X\n", page, off, v, c); }
                bad++;
            }
        }
    }
    CHECK(bad == 0u && nonzero > 1000u, "*** T-M3 %u mirror reads, %u differ from the canonical read; %u canonical reads were non-zero (the sweep is not vacuous)", n, bad, nonzero);
    /* the named boundaries of the amendment */
    CHECK(rd16(p.b, 0xDF0200u + 0x00Cu) == rd16(p.a, CANON + 0x00Cu), "*** T-M3 $DF020C equals $DFF00C (A8-A1 of the mirror's second page)");
    CHECK(rd16(p.b, 0xDF1000u + 0x00Cu) == rd16(p.a, CANON + 0x00Cu), "*** T-M3 $DF100C equals $DFF00C ($DF1000: the old window's base minus $EFF000)");
    CHECK(rd16(p.b, 0xDFEFFEu) == rd16(p.a, CANON + 0x1FEu) && rd16(p.b, 0xDFF200u + 0x00Cu) == rd16(p.a, CANON + 0x00Cu),
          "*** T-M3 $DFEFFE equals $DFF1FE and $DFF20C equals $DFF00C ($DFF200-$DFFFFF repeat the page too, his Q2 a)");
    free_pair(&p);
}

/* ------------------------------------------------------------------ T-M4: the byte lanes at the mirror */
static void t_m4(void)
{
    pair_t p = new_pair();
    uint16_t j;

    printf("T-M4: the lane rule at the mirror (ADR-0023 D2 / R0407): even byte = D15-8, odd byte = D7-0\n");
    seed(&p);
    j = rd16(p.a, CANON + 0x00Cu);
    CHECK(j != 0u && rd8(p.b, BANK + 0x00Cu) == (uint8_t)(j >> 8) && rd8(p.b, BANK + 0x00Du) == (uint8_t)(j & 0xFFu),
          "*** T-M4 JOY1DAT $%04X: read8 $DF000C = $%02X (want $%02X), read8 $DF000D = $%02X (want $%02X)", j, rd8(p.b, BANK + 0x00Cu), (unsigned)(j >> 8), rd8(p.b, BANK + 0x00Du), (unsigned)(j & 0xFFu));
    CHECK(rd8(p.b, 0xDFFE0Du) == (uint8_t)(j & 0xFFu) && rd8(p.b, 0xDF200Cu) == (uint8_t)(j >> 8), "*** T-M4 the same lanes at $DFFE0D and $DF200C");
    /* a byte write follows the same rule as at $DFF035: the machine's lane rule drives the byte at both addresses alike */
    wr8(p.a, CANON + 0x035u, 0x5Au);
    wr8(p.b, BANK + 0x0035u, 0x5Au);
    wr8(p.a, CANON + 0x09Bu, 0x24u);
    wr8(p.b, 0xDF229Bu, 0x24u);
    CHECK(p.a->chipset.potgo == p.b->chipset.potgo && rd16(p.a, CANON + 0x01Cu) == rd16(p.b, CANON + 0x01Cu) && rd16(p.a, CANON + 0x01Eu) == rd16(p.b, CANON + 0x01Eu),
          "*** T-M4 byte writes at $DF0035 and $DF229B reach the same state as $DFF035 and $DFF09B (potgo $%04X/$%04X, INTENAR $%04X/$%04X)",
          p.b->chipset.potgo, p.a->chipset.potgo, rd16(p.b, CANON + 0x01Cu), rd16(p.a, CANON + 0x01Cu));
    free_pair(&p);
}

/* ------------------------------------------------------------------ T-M5: the edges of the bank */
static void t_m5(void)
{
    am_machine_t *m = new_machine();
    pair_t p = new_pair();
    static const uint32_t outside[] = { 0xDEF00Cu, 0xDE000Cu, 0xDEFFFEu, 0xDDF00Cu, 0xDC000Cu, 0xD8000Cu, 0xC8000Cu, 0xD7F00Cu, 0xE0000Cu };
    static const uint32_t outside2[] = { 0xE0000Cu, 0xE7FFFEu, 0xE8000Cu, 0xE9000Cu, 0xBFF00Cu, 0xBF000Cu };
    unsigned i, ok = 0u, n = 0u;
    uint16_t pot;

    printf("T-M5: the edges - $DF0000 and $DFFFFF inside; $DEFFFE and everything below the bank, $E00000 and everything above, outside\n");
    seed(&p);
    (void)m;
    for (i = 0u; i < sizeof(outside) / sizeof(outside[0]); i++) { n++; if (rd16(p.b, outside[i] & ~1u) == 0x0000u) { ok++; } }
    for (i = 0u; i < sizeof(outside2) / sizeof(outside2[0]); i++) { n++; if (rd16(p.b, outside2[i] & ~1u) == 0x0000u) { ok++; } }
    CHECK(ok == n, "*** T-M5 %u of %u reads outside the bank ($DEF00C, $DE000C, $DEFFFE, $DDF00C, $DC000C, $D8000C, $C8000C, $D7F00C, $E0000C, $E7FFFE, $E8000C, $E9000C, $BFF00C, $BF000C) return $0000 although JOY1DAT is non-zero", ok, n);
    CHECK(rd16(p.b, 0xDF000Cu) == rd16(p.a, CANON + 0x00Cu) && rd16(p.b, 0xDF000Cu) != 0u, "*** T-M5 $DF000C, the bank's first page, is inside");
    CHECK(rd16(p.b, 0xDFFE0Cu) == rd16(p.a, CANON + 0x00Cu), "*** T-M5 $DFFE0C, the bank's last page, is inside");
    CHECK(rd8(p.b, 0xDFFC0Du) == rd8(p.a, CANON + 0x00Du) && rd8(p.b, 0xDFFC0Du) != 0u, "*** T-M5 read8 $DFFC0D, a byte in the bank's last pages, is inside");
    CHECK(rd8(p.b, 0xDEFF0Du) == 0u && rd8(p.b, 0xE0000Du) == 0u, "*** T-M5 read8 $DEFF0D and $E0000D (the byte just below and above the bank) are $00");
    pot = p.b->chipset.potgo;
    wr16(p.b, 0xDEF034u, 0x0C00u); wr16(p.b, 0xE00034u, 0x0C00u); wr16(p.b, 0xDDF034u, 0x0C00u); wr16(p.b, 0xC80034u, 0x0C00u);
    CHECK(p.b->chipset.potgo == pot, "*** T-M5 writes of POTGO at $DEF034, $E00034, $DDF034, $C80034 do not reach the chipset (potgo $%04X still $%04X)", p.b->chipset.potgo, pot);
    /* a long read across two registers: JOY0DAT:JOY1DAT at $DF000A */
    {
        uint32_t lc = rd32(p.a, CANON + 0x00Au), lv = rd32(p.b, BANK + 0x00Au);
        CHECK(lc != 0u && lv == lc, "*** T-M5 read32 $DF000A = $%08X, $DFF00A = $%08X (two cycles, JOY0DAT then JOY1DAT)", lv, lc);
    }
    free_pair(&p);
    free(m);
}

/* ------------------------------------------------------------------ T-M6: timing - a mirror cycle contends as the register page's does */
static uint64_t cost_of(am_machine_t *m, uint32_t addr)
{
    uint64_t t0 = m->timing.cck;

    (void)rd16(m, addr);
    return m->timing.cck - t0;
}

static void t_m6(void)
{
    pair_t p = new_pair();
    unsigned k, same = 0u, n = 0u, differ_from_unconditioned = 0u;
    uint32_t pos;
    am_machine_t *u = new_machine();

    printf("T-M6: a mirror read costs the same CCK as the read at $DFF000 + offset, at the same beam position, with bitplane DMA busy (class ARBITRATED)\n");
    seed(&p);
    /* four lores bitplanes, a wide fetch window, the DMA on: slots are taken, so a class that does not arbitrate is visible */
    {
        am_machine_t *m[3];
        unsigned i;
        m[0] = p.a; m[1] = p.b; m[2] = u;
        for (i = 0u; i < 3u; i++) {
            wr16(m[i], CANON + 0x092u, 0x0038u);   /* DDFSTRT */
            wr16(m[i], CANON + 0x094u, 0x00D0u);   /* DDFSTOP */
            wr16(m[i], CANON + 0x100u, 0x4200u);   /* BPLCON0: 4 planes */
            wr16(m[i], CANON + 0x096u, 0x8300u);   /* DMACON: SET | DMAEN | BPLEN */
        }
    }
    for (k = 0u; k < 240u; k++) {
        uint64_t ca, cb, cu;

        pos = (k * 7u) % 227u;
        (void)step_both(&p, pos + 1u);
        (void)am_bus_elapse(&u->bus, pos + 1u, &u->memory);
        ca = cost_of(p.a, CANON + 0x00Cu);
        cb = cost_of(p.b, BANK + (((k * 5u) & 127u) << 9) + 0x00Cu);
        cu = cost_of(u, 0xE8000Cu);             /* an UNCONDITIONED device window: never waits for a slot */
        n++;
        if (ca == cb) { same++; }
        if (ca != cu) { differ_from_unconditioned++; }
    }
    CHECK(same == n, "*** T-M6 %u of %u mirror reads cost exactly what the canonical read cost at the same beam position (bitplane DMA on)", same, n);
    CHECK(differ_from_unconditioned > 0u, "*** T-M6 the register page is ARBITRATED, not UNCONDITIONED (and the instrument can tell): the register page's cost differs from an UNCONDITIONED window's at %u of %u positions (else the test would be vacuous)", differ_from_unconditioned, n);
    free_pair(&p);
    free(u);
}

/* ------------------------------------------------------------------ T-M7: the bench posture, no chipset */
static void t_m7(void)
{
    am_memory_t mem;
    uint16_t w = 0xFFFFu;
    uint8_t b = 0xFFu;

    printf("T-M7: the bench posture (no chipset attached): the bank keeps the DEVICE placeholder, as the register page does\n");
    CHECK(am_memory_init(&mem) == AM_OK, "bench memory initializes");
    CHECK(am_memory_read16(&mem, 0xDF000Cu, &w) == AM_OK && w == 0x0000u, "*** T-M7 read16 $DF000C reads $0000 with no chipset (as $DFF00C)");
    CHECK(am_memory_read16(&mem, 0xDFF00Cu, &w) == AM_OK && w == 0x0000u, "T-M7 read16 $DFF00C reads $0000 with no chipset");
    CHECK(am_memory_read8(&mem, 0xDFFE0Du, &b) == AM_OK && b == 0x00u, "*** T-M7 read8 $DFFE0D reads $00 with no chipset");
    CHECK(am_memory_write16(&mem, 0xDF0034u, 0x0C00u) == AM_OK && am_memory_write8(&mem, 0xDF0035u, 0x01u) == AM_OK, "T-M7 writes at the bank are accepted and discarded with no chipset");
}

/* ------------------------------------------------------------------ T-M8: strobe and read-effect classes through the bank */
static void t_m8(void)
{
    pair_t p = new_pair();

    printf("T-M8: a strobe fires once through the bank; a read-effect register acts once\n");
    seed(&p);
    wr16(p.a, CANON + 0x080u, 0x0000u); wr16(p.a, CANON + 0x082u, 0x2000u);
    wr16(p.b, BANK + 0x6080u, 0x0000u); wr16(p.b, BANK + 0x6082u, 0x2000u);            /* COP1LCH/L through page $30 */
    CHECK(p.b->chipset.cop1lc == 0x2000u && p.a->chipset.cop1lc == 0x2000u, "*** T-M8 COP1LC written through $DF6080/$DF6082 reads back $%08X (want $2000)", (unsigned)p.b->chipset.cop1lc);
    wr16(p.a, CANON + 0x088u, 0x0000u);
    wr16(p.b, 0xDF0088u + 0x4000u, 0x0000u);                                              /* COPJMP1 through page $20 */
    CHECK(p.a->chipset.cop_pc == p.b->chipset.cop_pc && p.b->chipset.cop_pc == 0x2000u && p.a->chipset.cop_state == p.b->chipset.cop_state,
          "*** T-M8 the COPJMP1 strobe at $DF4088 loaded cop_pc = $%X (want $2000) and the same state as $DFF088 ($%X)", (unsigned)p.b->chipset.cop_pc, (unsigned)p.a->chipset.cop_pc);
    /* a read of CLXDAT ($00E, read-effect: clears the collision bits) at the mirror and at the page, twice: equal both times, and the first is not the second's value if the bits were set */
    {
        uint16_t a1 = rd16(p.a, CANON + 0x00Eu), b1 = rd16(p.b, BANK + 0x600Eu), a2 = rd16(p.a, CANON + 0x00Eu), b2 = rd16(p.b, BANK + 0x600Eu);
        CHECK(a1 == b1 && a2 == b2, "*** T-M8 CLXDAT read twice through $DF600E: %04X, %04X; through $DFF00E: %04X, %04X (equal pairwise)", b1, b2, a1, a2);
    }
    free_pair(&p);
}

/* ------------------------------------------------------------------ T-M9: the untimed storage helpers refuse the bank like the register page */
static void t_m9(void)
{
    am_machine_t *m = new_machine();
    uint16_t w = 0xABCDu;
    uint64_t cck0 = m->timing.cck;
    static const uint32_t a[] = { 0xDF0000u, 0xDF000Cu, 0xDF1234u, 0xDFEFFEu, 0xDFFE0Cu, 0xDFF000u };
    unsigned i, ok = 0u;

    printf("T-M9: the storage sextet refuses the bank as it refuses $DFF000 (an instrument that read the alias as storage would be dishonest)\n");
    for (i = 0u; i < sizeof(a) / sizeof(a[0]); i++) {
        w = 0xABCDu;
        if (am_memory_storage_read16(&m->memory, a[i], &w) == AM_ERROR_INVALID_ARGUMENT && am_memory_storage_write16(&m->memory, a[i], 0x0001u) == AM_ERROR_INVALID_ARGUMENT) { ok++; }
    }
    CHECK(ok == sizeof(a) / sizeof(a[0]) && m->timing.cck == cck0, "*** T-M9 %u of %u addresses are refused by the sextet in both directions, and cost nothing", ok, (unsigned)(sizeof(a) / sizeof(a[0])));
    free(m);
}

/* ------------------------------------------------------------------ T-M10: identity of two runs - the Oracle's own pairing */
static void t_m10(void)
{
    pair_t p = new_pair();
    unsigned k, bad = 0u;

    printf("T-M10: a cycle script through the canonical addresses on A and the mirrors on B leaves the same state (the pairing the Oracle compares)\n");
    seed(&p);
    for (k = 0u; k < 400u; k++) {
        uint32_t off = ((k * 38u) & 0x1FEu);
        uint32_t page = (k * 11u) & 127u;
        uint16_t va = rd16(p.a, CANON + off), vb = rd16(p.b, BANK + (page << 9) + off);

        (void)step_both(&p, (k % 9u) + 1u);
        if (va != vb) { bad++; }
        if ((k % 7u) == 0u) { wr16(p.a, CANON + 0x09Au, (uint16_t)(0x8000u | k)); wr16(p.b, BANK + (page << 9) + 0x09Au, (uint16_t)(0x8000u | k)); }
        if (rd16(p.a, CANON + 0x01Cu) != rd16(p.b, CANON + 0x01Cu)) { bad++; }
    }
    CHECK(bad == 0u && p.a->timing.cck == p.b->timing.cck, "*** T-M10 400 mixed cycles: %u disagreements; clocks %llu / %llu", bad, (unsigned long long)p.a->timing.cck, (unsigned long long)p.b->timing.cck);
    free_pair(&p);
}

int main(void)
{
    printf("R0591 - the custom registers repeat across $DF0000-$DFFFFF (%s)\n", TREE_NAME);
    t_m1(); t_m2(); t_m3(); t_m4(); t_m5(); t_m6(); t_m7(); t_m8(); t_m9(); t_m10();
    printf("\ntest_custom_mirror (%s): %d checks, %d failed\n", TREE_NAME, g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
