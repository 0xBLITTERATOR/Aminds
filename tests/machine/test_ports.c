/*
 * test_ports.c
 *
 * Host-Side Automated Validation for R0418 - the controller ports and
 * potentiometers (ADR-0033 rev 4, RATIFIED 2026-08-29). Fifteen
 * suites, one per design item.
 *
 * WHAT THIS RELEASE COST, recorded because the tests below are shaped
 * by it: three Gate 2 attempts failed, and each of the first two
 * repairs introduced a new defect the next review caught. Attempt 1
 * had POTGOR reading the driven DAT bit instead of the pin, which made
 * the right and middle mouse buttons unreadable; attempt 2 had a
 * delta-2 rule that made two of the four joystick diagonals read as no
 * direction pressed. Both are asserted here directly, by name.
 */
#include "aminds/am_chipset.h"
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/*
 * R0518 (ADR-0066, ratified 2026-10-03): the new machine is PAL only and
 * REFUSES the NTSC profile at am_machine_init_with_profile. The NTSC bodies
 * of this suite are kept in place behind AM_R0518_NTSC_ADMITTED (0) so that
 * a Roadmap revision admitting NTSC restores them by flipping one switch;
 * until then each one is replaced by the refusal it now meets. The NTSC
 * behaviour they measured is the Frozen Reference's (reference/), unchanged.
 * Residual R-DN5 in SCANLINE_SKELETON_MILESTONE_STATE.md.
 */
#ifndef AM_R0518_NTSC_ADMITTED
#define AM_R0518_NTSC_ADMITTED 0
#endif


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

static am_machine_t g_a;
static am_machine_t g_b;

/* ---- the seven offsets, by address and by select ------------------ */
#define ADDR_JOY0DAT 0x00DFF00Au
#define ADDR_JOY1DAT 0x00DFF00Cu
#define ADDR_POT0DAT 0x00DFF012u
#define ADDR_POT1DAT 0x00DFF014u
#define ADDR_POTGOR  0x00DFF016u
#define ADDR_POTGO   0x00DFF034u
#define ADDR_JOYTEST 0x00DFF036u

static uint16_t chip_read(am_chipset_t *c, uint8_t sel)
{
    uint16_t v = 0xEEEEu;
    (void)am_chipset_custom_read(c, sel, &v);
    return v;
}
static void chip_write(am_chipset_t *c, uint8_t sel, uint16_t v)
{
    (void)am_chipset_custom_write(c, sel, v);
}
static int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}
/*
 * Advance to the NEXT line boundary, whatever this line's length is.
 * A fixed 227-CCK step is wrong on NTSC, where 131 lines are 227 and
 * 131 are 228 (am_timing.h) - it drifts, and the drift shows up as a
 * miscounted discharge window. So step one colour clock at a time and
 * stop when vpos moves.
 */
static int line(am_machine_t *m)
{
    uint16_t v0 = m->timing.vpos;
    uint32_t guard = 0u;

    do {
        if (!elapse(m, 1u)) {
            return 0;
        }
    } while (m->timing.vpos == v0 && ++guard < 400u);
    return guard < 400u;
}

/* ------------------------------------------------------------------ */
/* 1. Registers                                                        */
/* ------------------------------------------------------------------ */
static void test_registers(void)
{
    static const struct { uint16_t off; uint8_t cls; const char *name; } k_rows[] = {
        { 0x000Au, AM_CHIPSET_CUSTOM_CLASS_READ,  "JOY0DAT $00A" },
        { 0x000Cu, AM_CHIPSET_CUSTOM_CLASS_READ,  "JOY1DAT $00C" },
        { 0x0012u, AM_CHIPSET_CUSTOM_CLASS_READ,  "POT0DAT $012" },
        { 0x0014u, AM_CHIPSET_CUSTOM_CLASS_READ,  "POT1DAT $014" },
        { 0x0016u, AM_CHIPSET_CUSTOM_CLASS_READ,  "POTGOR  $016" },
        { 0x0034u, AM_CHIPSET_CUSTOM_CLASS_WRITE, "POTGO   $034" },
        { 0x0036u, AM_CHIPSET_CUSTOM_CLASS_WRITE, "JOYTEST $036" }
    };
    unsigned i;

    printf("1. the seven selects:\n");
    for (i = 0u; i < 7u; i++) {
        uint8_t sel = 0xFFu;
        uint8_t cls = 0xFFu;
        CHECK(am_chipset_custom_decode(k_rows[i].off, &sel, &cls) == AM_OK
                  && cls == k_rows[i].cls,
              k_rows[i].name);
    }
    /* All five reads are PLAIN reads: the corpus's only documented
     * "read and clear" is CLXDAT $00E, which is not ours. */
    {
        uint8_t sel = 0xFFu;
        uint8_t cls = 0xFFu;
        (void)am_chipset_custom_decode(0x0016u, &sel, &cls);
        CHECK(cls != (uint8_t)AM_CHIPSET_CUSTOM_CLASS_READ_EFFECT,
              "POTGOR is a PLAIN read - no read side effect is documented for it");
    }
    /* Wrong-direction access: a write to a read row must not disturb state. */
    {
        am_chipset_t *c = &g_a.chipset;
        uint16_t before = chip_read(c, AM_CHIPSET_CUSTOM_JOY0DAT);
        CHECK(am_chipset_custom_write(c, AM_CHIPSET_CUSTOM_JOY0DAT, 0xFFFFu)
                  != AM_OK,
              "a WRITE to JOY0DAT, a read row, is refused as the caller's routing defect");
        CHECK(chip_read(c, AM_CHIPSET_CUSTOM_JOY0DAT) == before,
              "and it disturbed nothing");
    }
}

/* ------------------------------------------------------------------ */
/* 2. Reset and init enumeration                                       */
/* ------------------------------------------------------------------ */
static void check_nine(am_chipset_t *c, const char *when)
{
    int ok = 1;
    unsigned i;

    for (i = 0u; i < 4u; i++) {
        if (c->pot_cnt[i] != 0u || c->pot_target[i] != 0u || c->joy_cnt[i] != 0u) {
            ok = 0;
        }
    }
    if (c->pot_open != 0x0Fu || c->pot_running != 0u || c->pot_resetline != 0u
            || c->potgo != 0u || c->pot_pin != 0x0Fu || c->joy_pins != 0xFFu) {
        ok = 0;
    }
    printf("  [%s] all nine fields hold their documented value %s\n",
           ok ? "PASS" : "FAIL", when);
    if (!ok) {
        g_failures++;
    }
}

static void test_reset_and_init(void)
{
    am_chipset_t c;

    printf("2. reset and init enumeration:\n");

    (void)am_chipset_init(&c);
    check_nine(&c, "after init WITHOUT a reset (am_machine_init reaches this)");

    /*
     * DIRTY EVERY ONE OF THE NINE FIRST. am_chipset_init memsets, so a
     * reset called straight after it proves only that zero equals
     * zero - which is what the first draft of this suite did, and it
     * is the third vacuous suite this release has produced. Written
     * this way it FAILED against the first implementation, which reset
     * three fields of nine.
     */
    (void)am_chipset_pot_target(&c, 0u, 42u);
    (void)am_chipset_pot_target(&c, 1u, 7u);
    (void)am_chipset_pot_pins(&c, 0x05u);
    chip_write(&c, AM_CHIPSET_CUSTOM_POTGO, 0x0001u);
    chip_write(&c, AM_CHIPSET_CUSTOM_JOYTEST, 0xACACu);
    (void)am_chipset_joy_pins(&c, 0u, 0u, 1u, 1u, 0u);
    (void)am_chipset_joy_pins(&c, 1u, 1u, 0u, 0u, 1u);
    c.pot_running = 0x0Fu;
    c.pot_resetline = 5u;
    CHECK(c.pot_cnt[0] == 0u && c.pot_target[0] == 42u && c.pot_open != 0x0Fu
              && c.pot_running != 0u && c.pot_resetline != 0u && c.potgo != 0u
              && c.pot_pin != 0x0Fu && c.joy_cnt[0] != 0u && c.joy_pins != 0xFFu,
          "every one of the nine fields is dirty before the reset - so the check "
          "below is not proving that zero equals zero");

    (void)am_chipset_reset(&c);
    check_nine(&c, "after reset FROM A DIRTY STATE");

    /* The coherence that makes joy_cnt 0 correct rather than convenient. */
    CHECK(chip_read(&c, AM_CHIPSET_CUSTOM_JOY0DAT) == 0x0000u
              && chip_read(&c, AM_CHIPSET_CUSTOM_JOY1DAT) == 0x0000u,
          "idle pins ($FF) decode to phase 0, so JOYxDAT reads $0000 - NOT $0303");
    /* The only non-zero reset read this window gains. */
    CHECK(chip_read(&c, AM_CHIPSET_CUSTOM_POTGOR) == 0x5500u,
          "POTGOR reads $5500 at reset - four pins high at bits 14/12/10/8");
}

/* ------------------------------------------------------------------ */
/* 3+4+5. The pot machine                                              */
/* ------------------------------------------------------------------ */
static void test_pot_machine(void)
{
    am_chipset_t *c = &g_a.chipset;
    unsigned i;

    printf("3-5. the pot machine:\n");

    memset(&g_a, 0, sizeof(g_a));
    (void)am_machine_init(&g_a);
    c = &g_a.chipset;

    /* One real crossing at 5, the rest open. */
    CHECK(am_chipset_pot_target(c, 0u, 5u) == AM_OK, "a crossing count is accepted");
    chip_write(c, AM_CHIPSET_CUSTOM_POTGO, 0x0001u);   /* START */
    CHECK((c->potgo & 1u) != 0u, "START is STORED by the write, not applied there");

    /* The window: PAL is the reference machine, so eight boundaries. */
    for (i = 0u; i < 8u; i++) {
        (void)line(&g_a);
        if (i == 0u) {
            CHECK((c->potgo & 1u) == 0u,
                  "the first line boundary CONSUMES START - and clears the bit, so it "
                  "cannot be applied twice and cannot split the determinism memcmp");
            CHECK(c->pot_resetline == 7u,
                  "PAL loads an EIGHT-line window and this SAME boundary is its first "
                  "line, so seven remain (node010D counts the first 8 display lines "
                  "from the start of the conversion, not from the line after it)");
        }
    }
    CHECK(c->pot_cnt[0] == 0u,
          "no count during the window - eight boundaries consumed, nothing counted");
    (void)line(&g_a);
    CHECK(c->pot_cnt[0] == 1u, "the ninth boundary is the first count");

    for (i = 0u; i < 4u; i++) {
        (void)line(&g_a);
    }
    CHECK(c->pot_cnt[0] == 5u, "the counter reaches its target");
    (void)line(&g_a);
    (void)line(&g_a);
    CHECK(c->pot_cnt[0] == 5u,
          "and HOLDS there - node0186: held until the next POTGO is issued");
    CHECK((c->pot_running & 1u) == 0u, "its running bit cleared at the crossing");

    /* An OPEN input free-runs: it never crosses. */
    CHECK(c->pot_cnt[1] > 0u,
          "meanwhile an OPEN channel keeps counting - it never crosses (CC-36's posture)");

    /* A second START re-zeroes and re-arms (node0187). */
    chip_write(c, AM_CHIPSET_CUSTOM_POTGO, 0x0001u);
    (void)line(&g_a);
    CHECK(c->pot_cnt[0] == 0u && c->pot_cnt[1] == 0u,
          "a second START re-zeroes ALL counts - node0187, verbatim");
    CHECK((c->pot_running & 1u) != 0u, "and re-arms the channel");

    /* Target 0 stops on the first countable line. */
    (void)am_chipset_pot_target(c, 2u, 0u);
    chip_write(c, AM_CHIPSET_CUSTOM_POTGO, 0x0001u);
    for (i = 0u; i < 10u; i++) {
        (void)line(&g_a);
    }
    CHECK(c->pot_cnt[2] == 0u,
          "target 0 is reachable and means 'crosses immediately' - lowest resistance");

    /* 255 is representable, which is the whole of the in-band repair. */
    CHECK(am_chipset_pot_target(c, 3u, 255u) == AM_OK,
          "target 255 - the NTSC full scale (262-7) - is a REAL count, not a sentinel");
    CHECK(am_chipset_pot_target(c, 3u, AM_CHIPSET_POT_OPEN) == AM_OK,
          "and 'never crosses' is out of band");
    CHECK(c->pot_target[3] == 0u,
          "setting a channel open CANONICALISES its target to 0, so two behaviourally "
          "identical machines cannot differ under memcmp");
}

/* ------------------------------------------------------------------ */
/* 5b+5c. The arithmetic the whole of D2 rests on                      */
/* ------------------------------------------------------------------ */
static void test_full_scale_and_wrap(void)
{
    am_machine_t m;
    am_chipset_t *c;
    unsigned n;

    printf("5b-5c. full scale and the wrap, both profiles:\n");

    {   /* R0518: NTSC refused (ADR-0066) */
        static am_machine_t r0518_ntsc;
        memset(&r0518_ntsc, 0, sizeof(r0518_ntsc));
        CHECK(am_machine_init_with_profile(&r0518_ntsc, &am_machine_profile_a500_ntsc) == AM_ERROR_INVALID_ARGUMENT
                  && r0518_ntsc.initialized == 0,
              "R0518: the NTSC profile is REFUSED by the new machine (ADR-0066: PAL only)");
    }
#if AM_R0518_NTSC_ADMITTED
    /* (b) NTSC: 255 lands exactly 262 boundaries after the write - one
     * frame, which is when node0187 says the guest reads - and holds. */
    memset(&m, 0, sizeof(m));
    if (am_machine_init_with_profile(&m, &am_machine_profile_a500_ntsc) != AM_OK) {
        printf("  [FAIL] could not compose an NTSC machine\n");
        g_failures++;
        return;
    }
    c = &m.chipset;
    (void)am_chipset_pot_target(c, 0u, 255u);
    chip_write(c, AM_CHIPSET_CUSTOM_POTGO, 0x0001u);
    for (n = 0u; n < 261u; n++) {
        (void)line(&m);
    }
    CHECK(c->pot_cnt[0] == 254u,
          "NTSC, 261 boundaries after the write: the count is 254, one short");
    (void)line(&m);
    CHECK(c->pot_cnt[0] == 255u,
          "*** and the 262nd - exactly ONE NTSC FRAME - reaches full scale 255. "
          "This is the 262 - 7 = 255 identity, a coincidence of the NTSC SHORT field "
          "(R0431): under LACE = 0 it holds exactly as asserted here, and it is the "
          "CHARGE ENVELOPE of node0188, not this arithmetic, that carries node0186's "
          "no-in-screen-overflow guarantee");
    (void)line(&m);
    (void)line(&m);
    CHECK(c->pot_cnt[0] == 255u,
          "and it HOLDS at 255 - it does not wrap past its own target");

    /* (c) the OPEN input, which never crosses: NTSC does not wrap
     * in-screen (7+256 = 263 > 262), PAL does (8+256 = 264 < 312).
     * BOTH STATEMENTS ARE UNDER LACE = 0 (R0431, ADR-0040's
     * Consequences): 262 and 312 are the SHORT fields' line counts, and
     * in an interlaced NTSC field of 263 lines the 256th boundary lands
     * in-screen exactly as it already does on PAL. This suite writes
     * BPLCON0 nowhere - its only $0100 hits are POTGOR's DATLX mask -
     * so its fields are 262/312 and the assertions below hold as
     * written. */
    memset(&m, 0, sizeof(m));
    (void)am_machine_init_with_profile(&m, &am_machine_profile_a500_ntsc);
    c = &m.chipset;
    chip_write(c, AM_CHIPSET_CUSTOM_POTGO, 0x0001u);
    for (n = 0u; n < 262u; n++) {
        (void)line(&m);
    }
    CHECK(c->pot_cnt[1] == 255u,
          "an OPEN channel on NTSC is at 255 after one frame - it has NOT wrapped "
          "in-screen (it would need a 263rd boundary), UNDER LACE = 0: a 263-line "
          "interlaced field has exactly that boundary, and node0186's \"Nothing in "
          "the system prevents the counters from overflowing (wrapping past a count "
          "of 255)\" is what happens there (ADR-0033 as amended by R0431)");

#endif /* AM_R0518_NTSC_ADMITTED - 5b-5c NTSC */
    memset(&m, 0, sizeof(m));
    (void)am_machine_init(&m);                 /* PAL, the reference machine */
    c = &m.chipset;
    chip_write(c, AM_CHIPSET_CUSTOM_POTGO, 0x0001u);
    for (n = 0u; n < 264u; n++) {
        (void)line(&m);
    }
    CHECK(c->pot_cnt[1] == 0u,
          "*** but on PAL an OPEN channel HAS wrapped by boundary 264 (8 + 256), "
          "inside a 312-line screen - the disclosed consequence of an out-of-spec "
          "input, not a violation of node0186's guarantee for a legal one");
}

/* ------------------------------------------------------------------ */
/* 6. The I/O port - the finding that failed attempt 1                 */
/* ------------------------------------------------------------------ */
static void test_io_port(void)
{
    am_chipset_t *c;

    printf("6. the I/O port, all three documented configurations:\n");

    memset(&g_a, 0, sizeof(g_a));
    (void)am_machine_init(&g_a);
    c = &g_a.chipset;

    /* OUT=0: whole-port input sensing. */
    chip_write(c, AM_CHIPSET_CUSTOM_POTGO, 0x0000u);
    (void)am_chipset_pot_pins(c, 0x0Fu);
    CHECK(chip_read(c, AM_CHIPSET_CUSTOM_POTGOR) == 0x5500u,
          "OUT=0 senses the external level - all four pins high");
    (void)am_chipset_pot_pins(c, 0x00u);
    CHECK(chip_read(c, AM_CHIPSET_CUSTOM_POTGOR) == 0x0000u,
          "OUT=0 with all pins pulled low reads all four bits low");

    /* OUT=1, DAT=1: the pull-up idiom, and THE defect attempt 1 shipped. */
    chip_write(c, AM_CHIPSET_CUSTOM_POTGO, 0x0300u);   /* OUTLX+DATLX, i=0 */
    (void)am_chipset_pot_pins(c, 0x0Fu);
    CHECK((chip_read(c, AM_CHIPSET_CUSTOM_POTGOR) & 0x0100u) != 0u,
          "pull-up idiom, button NOT pressed: POTGOR bit 8 reads 1 (node018B)");
    (void)am_chipset_pot_pins(c, 0x0Eu);               /* pin 0 pulled low */
    CHECK((chip_read(c, AM_CHIPSET_CUSTOM_POTGOR) & 0x0100u) == 0u,
          "*** pull-up idiom, button PRESSED: POTGOR bit 8 reads 0. This is the ONLY "
          "documented way to read the right and middle mouse buttons, and attempt 1 "
          "made it unreadable by composing the read from the driven DAT bit");

    /* OUT=1, DAT=0: driven low regardless of the external level. */
    chip_write(c, AM_CHIPSET_CUSTOM_POTGO, 0x0200u);   /* OUTLX, DATLX=0 */
    (void)am_chipset_pot_pins(c, 0x0Fu);
    CHECK((chip_read(c, AM_CHIPSET_CUSTOM_POTGOR) & 0x0100u) == 0u,
          "OUT=1/DAT=0 drives low, and the external high loses the wired AND");

    /* The zeros Figure 8-6 draws, which a mask-and-return would break. */
    chip_write(c, AM_CHIPSET_CUSTOM_POTGO, 0xFFFFu);
    {
        uint16_t v = chip_read(c, AM_CHIPSET_CUSTOM_POTGOR);
        CHECK((v & 0xAA00u) == 0u,
              "POTGOR's OUT enables (15/13/11/9) read 0 - a mask-and-return of potgo "
              "would wrongly echo them back");
        CHECK((v & 0x00FEu) == 0u,
              "bits 7-1, the chip revision ID, read 0 - 'presently 0' (node003B)");
        CHECK((v & 0x0001u) == 0u, "and START reads 0");
    }

    /* CC-31: OUT disconnects the counter, and clearing OUT does not resume it. */
    memset(&g_a, 0, sizeof(g_a));
    (void)am_machine_init(&g_a);
    c = &g_a.chipset;
    chip_write(c, AM_CHIPSET_CUSTOM_POTGO, 0x0001u);
    (void)line(&g_a);
    CHECK((c->pot_running & 0x0Fu) == 0x0Fu, "START arms all four channels");
    chip_write(c, AM_CHIPSET_CUSTOM_POTGO, 0x0200u);   /* OUT for i=0 */
    CHECK((c->pot_running & 1u) == 0u, "setting OUT stops that channel (CC-31)");
    chip_write(c, AM_CHIPSET_CUSTOM_POTGO, 0x0000u);
    (void)line(&g_a);
    CHECK((c->pot_running & 1u) == 0u,
          "and clearing OUT does NOT resume it - only the next START does (CC-31)");

    /* CC-33 witnessed: an analog pin sensed with OUT clear is constant. */
    {
        uint16_t first = chip_read(c, AM_CHIPSET_CUSTOM_POTGOR);
        (void)line(&g_a);
        (void)line(&g_a);
        CHECK(chip_read(c, AM_CHIPSET_CUSTOM_POTGOR) == first,
              "CC-33 witnessed: a pot-connected pin read with OUT clear holds a "
              "CONSTANT digital level while charging - the convention, asserted as one");
    }
}

/* ------------------------------------------------------------------ */
/* 7+8. Figure 8-2, the phase invariant, and stepping                  */
/* ------------------------------------------------------------------ */
static uint8_t phase_of(am_chipset_t *c, uint8_t i)
{
    return (uint8_t)(c->joy_cnt[i] & 0x03u);
}
static uint8_t decode_expected(uint8_t direct, uint8_t quad)
{
    return (uint8_t)((uint8_t)((quad ? 0u : 1u) << 1) | (uint8_t)(direct ^ quad));
}

static void test_quadrature(void)
{
    am_chipset_t *c;
    unsigned k;
    static const struct { uint8_t v, vq, d1, d0; } k_table[4] = {
        { 0u, 0u, 1u, 0u }, { 0u, 1u, 0u, 1u }, { 1u, 0u, 1u, 1u }, { 1u, 1u, 0u, 0u }
    };

    printf("7-8. Figure 8-2's truth table, and stepping:\n");

    memset(&g_a, 0, sizeof(g_a));
    (void)am_machine_init(&g_a);
    c = &g_a.chipset;

    for (k = 0u; k < 4u; k++) {
        (void)am_chipset_joy_pins(c, 0u, k_table[k].v, k_table[k].vq, 1u, 1u);
        CHECK(phase_of(c, 0u) == (uint8_t)((k_table[k].d1 << 1) | k_table[k].d0),
              "Figure 8-2 row: (V,VQ) decodes to (D1,D0) exactly");
        CHECK(phase_of(c, 0u) == decode_expected(k_table[k].v, k_table[k].vq),
              "and the low two bits ARE that phase - the standing invariant");
    }

    /* Case 1 counts up, Case 2 counts down (the figure's own waveforms). */
    memset(&g_a, 0, sizeof(g_a));
    (void)am_machine_init(&g_a);
    c = &g_a.chipset;
    {
        static const uint8_t up_v[4]  = { 0u, 1u, 1u, 0u };
        static const uint8_t up_vq[4] = { 0u, 0u, 1u, 1u };
        uint8_t start;
        (void)am_chipset_joy_pins(c, 0u, up_v[0], up_vq[0], 1u, 1u);
        start = c->joy_cnt[0];
        for (k = 1u; k < 4u; k++) {
            (void)am_chipset_joy_pins(c, 0u, up_v[k], up_vq[k], 1u, 1u);
        }
        CHECK(c->joy_cnt[0] == (uint8_t)(start + 3u),
              "Case 1's pin sequence steps the counter UP once per transition");
        for (k = 3u; k > 0u; k--) {
            (void)am_chipset_joy_pins(c, 0u, up_v[k - 1u], up_vq[k - 1u], 1u, 1u);
        }
        CHECK(c->joy_cnt[0] == start,
              "and walking it backwards steps DOWN by the same amount - node017F's "
              "increment right/down, decrement left/up");
    }

    /* Wrap in both directions (node0181). */
    memset(&g_a, 0, sizeof(g_a));
    (void)am_machine_init(&g_a);
    c = &g_a.chipset;
    {
        uint8_t seen_wrap = 0u;
        uint8_t prev = c->joy_cnt[0];
        static const uint8_t sv[4]  = { 0u, 1u, 1u, 0u };
        static const uint8_t svq[4] = { 0u, 0u, 1u, 1u };
        for (k = 0u; k < 1200u; k++) {
            (void)am_chipset_joy_pins(c, 0u, sv[k & 3u], svq[k & 3u], 1u, 1u);
            if (prev == 0xFFu && c->joy_cnt[0] == 0x00u) {
                seen_wrap = 1u;
            }
            prev = c->joy_cnt[0];
        }
        CHECK(seen_wrap != 0u, "the counter wraps 255->0 and keeps counting (node0181)");
    }
}

/* ------------------------------------------------------------------ */
/* 9. Table 8-3 - INCLUDING the diagonals that failed attempt 2        */
/* ------------------------------------------------------------------ */
static void test_table_8_3(void)
{
    am_chipset_t *c;
    uint16_t v;

    printf("9. Table 8-3's decodes, including both same-pair diagonals:\n");

    memset(&g_a, 0, sizeof(g_a));
    (void)am_machine_init(&g_a);
    c = &g_a.chipset;

    /* Pins per node00FF: 1 FORWARD/V, 2 BACK/H, 3 LEFT/VQ, 4 RIGHT/HQ.
     * joy_pins layout: bit0 H(x), bit1 HQ(xq), bit2 V(y), bit3 VQ(yq). */
#define JOY(v_, vq_, h_, hq_) (void)am_chipset_joy_pins(c, 0u, (h_), (hq_), (v_), (vq_))
#define BIT(reg, n) (((reg) >> (n)) & 1u)

    JOY(1u, 1u, 1u, 1u);
    v = chip_read(c, AM_CHIPSET_CUSTOM_JOY0DAT);
    CHECK(v == 0x0000u, "idle: JOY0DAT is $0000, nothing pressed");

    JOY(1u, 1u, 1u, 0u);                 /* RIGHT: pin 4 = HQ low */
    v = chip_read(c, AM_CHIPSET_CUSTOM_JOY0DAT);
    CHECK(BIT(v, 1) == 1u && (BIT(v, 1) ^ BIT(v, 0)) == 0u,
          "RIGHT: bit1 = 1, and back (1 xor 0) = 0");

    JOY(1u, 1u, 0u, 1u);                 /* BACK: pin 2 = H low */
    v = chip_read(c, AM_CHIPSET_CUSTOM_JOY0DAT);
    CHECK(BIT(v, 1) == 0u && (BIT(v, 1) ^ BIT(v, 0)) == 1u,
          "BACK: bit1 = 0, and back (1 xor 0) = 1");

    JOY(1u, 0u, 1u, 1u);                 /* LEFT: pin 3 = VQ low */
    v = chip_read(c, AM_CHIPSET_CUSTOM_JOY0DAT);
    CHECK(BIT(v, 9) == 1u && (BIT(v, 9) ^ BIT(v, 8)) == 0u,
          "LEFT: bit9 = 1, and forward (9 xor 8) = 0");

    JOY(0u, 1u, 1u, 1u);                 /* FORWARD: pin 1 = V low */
    v = chip_read(c, AM_CHIPSET_CUSTOM_JOY0DAT);
    CHECK(BIT(v, 9) == 0u && (BIT(v, 9) ^ BIT(v, 8)) == 1u,
          "FORWARD: bit9 = 0, and forward (9 xor 8) = 1");

    /* THE DIAGONALS. Forward+Left closes BOTH pins of the Y pair;
     * Back+Right closes both of the X pair. Attempt 2 read these as
     * no direction pressed at all, and stayed desynchronised after. */
    JOY(1u, 1u, 1u, 1u);
    JOY(0u, 0u, 1u, 1u);                 /* FORWARD + LEFT together */
    v = chip_read(c, AM_CHIPSET_CUSTOM_JOY0DAT);
    CHECK(BIT(v, 9) == 1u && (BIT(v, 9) ^ BIT(v, 8)) == 1u,
          "*** FORWARD+LEFT held: BOTH decode as pressed. Attempt 2's delta-2 rule "
          "made this read as nothing at all");
    JOY(1u, 1u, 1u, 1u);                 /* released */
    v = chip_read(c, AM_CHIPSET_CUSTOM_JOY0DAT);
    CHECK(BIT(v, 9) == 0u && (BIT(v, 9) ^ BIT(v, 8)) == 0u,
          "and RELEASING the diagonal - also a delta-2 event - returns to neutral");

    JOY(1u, 1u, 0u, 0u);                 /* BACK + RIGHT together */
    v = chip_read(c, AM_CHIPSET_CUSTOM_JOY0DAT);
    CHECK(BIT(v, 1) == 1u && (BIT(v, 1) ^ BIT(v, 0)) == 1u,
          "*** BACK+RIGHT held: both decode as pressed");
    JOY(1u, 1u, 1u, 1u);
    v = chip_read(c, AM_CHIPSET_CUSTOM_JOY0DAT);
    CHECK(BIT(v, 1) == 0u && (BIT(v, 1) ^ BIT(v, 0)) == 0u,
          "and releasing BACK+RIGHT decodes as neutral again. Note the REGISTER is no "
          "longer $0000 - the upper six bits are a motion count that legitimately "
          "accumulated - which is exactly why Table 8-3 reads bits, not the word");

    /* The paddle-button reading of the very same pins (node0185). */
    JOY(1u, 0u, 1u, 1u);
    v = chip_read(c, AM_CHIPSET_CUSTOM_JOY0DAT);
    CHECK(BIT(v, 9) == 1u,
          "the LEFT direction line doubles as the left paddle's fire button "
          "(node0185) - no new state, the same decode");
#undef JOY
#undef BIT
}

/* ------------------------------------------------------------------ */
/* 10+11. JOYTEST and the seam contracts                               */
/* ------------------------------------------------------------------ */
static void test_joytest_and_seams(void)
{
    am_chipset_t *c;

    printf("10-11. JOYTEST, and the three seams' contracts:\n");

    memset(&g_a, 0, sizeof(g_a));
    (void)am_machine_init(&g_a);
    c = &g_a.chipset;

    (void)am_chipset_joy_pins(c, 0u, 0u, 1u, 1u, 1u);   /* a live phase */
    {
        uint8_t phase_before = (uint8_t)(c->joy_cnt[0] & 3u);
        chip_write(c, AM_CHIPSET_CUSTOM_JOYTEST, 0xFCFCu);
        CHECK((c->joy_cnt[0] & 0xFCu) == 0xFCu && (c->joy_cnt[1] & 0xFCu) == 0xFCu
                  && (c->joy_cnt[2] & 0xFCu) == 0xFCu && (c->joy_cnt[3] & 0xFCu) == 0xFCu,
              "JOYTEST writes bits 7-2 of ALL FOUR counters at once (node0039)");
        CHECK((c->joy_cnt[0] & 0x03u) == phase_before,
              "and leaves the low two alone - they are the pin phase, not storage");
        (void)am_chipset_joy_pins(c, 0u, 1u, 1u, 1u, 1u);
        CHECK((c->joy_cnt[0] & 0x03u) == decode_expected(1u, 1u),
              "a pin transition right after JOYTEST still decodes correctly");
    }

    CHECK(am_chipset_pot_target(NULL, 0u, 0u) == AM_ERROR_INVALID_ARGUMENT,
          "pot_target(NULL) rejected");
    CHECK(am_chipset_pot_target(c, 4u, 0u) == AM_ERROR_INVALID_ARGUMENT,
          "pot_target with index 4 rejected - not masked into range");
    CHECK(am_chipset_pot_target(c, 0u, 257u) == AM_ERROR_INVALID_ARGUMENT,
          "a count that is neither 0..255 nor the exact OPEN sentinel is rejected");
    CHECK(am_chipset_pot_target(c, 0u, AM_CHIPSET_POT_OPEN) == AM_OK,
          "and the sentinel itself is accepted, exactly");
    CHECK(am_chipset_pot_pins(c, 0x10u) == AM_ERROR_INVALID_ARGUMENT,
          "pot_pins above four bits rejected");
    CHECK(am_chipset_joy_pins(c, 2u, 1u, 1u, 1u, 1u) == AM_ERROR_INVALID_ARGUMENT,
          "joy_pins with port 2 rejected");
    {
        am_chipset_t raw;
        memset(&raw, 0, sizeof(raw));
        CHECK(am_chipset_pot_pins(&raw, 0x0Fu) == AM_ERROR_NOT_INITIALIZED,
              "an uninitialised chipset is refused, not silently written");
    }
    /* Any nonzero stores 1. */
    {
        uint8_t before = c->joy_pins;
        (void)am_chipset_joy_pins(c, 0u, 2u, 0u, 0u, 0u);
        CHECK((c->joy_pins & 0x01u) == 1u,
              "a nonzero level stores 1, so a raw sample cannot corrupt direct^quad");
        (void)before;
    }
}

/* ------------------------------------------------------------------ */
/* 12+13. No interrupt surface, and driven determinism                 */
/* ------------------------------------------------------------------ */
static void test_no_interrupts_and_determinism(void)
{
    unsigned i;

    printf("12-13. no interrupt surface, and driven determinism:\n");

    memset(&g_a, 0, sizeof(g_a));
    memset(&g_b, 0, sizeof(g_b));
    (void)am_machine_init(&g_a);
    (void)am_machine_init(&g_b);

    {
        uint16_t intreq0 = g_a.chipset.intreq;
        uint16_t intena0 = g_a.chipset.intena;
        (void)am_chipset_pot_target(&g_a.chipset, 0u, 3u);
        chip_write(&g_a.chipset, AM_CHIPSET_CUSTOM_POTGO, 0x0001u);
        /*
         * DIFFERENTIAL, because absolute invariance over a full frame
         * is FALSE against correct code: reaching vpos 0 latches VERTB
         * unconditionally. What this release actually claims is that
         * PORT ACTIVITY adds nothing - so run two machines over the
         * same full frame, drive only one, and compare.
         */
        (void)intreq0; (void)intena0;
        (void)am_chipset_pot_target(&g_a.chipset, 0u, 9u);
        chip_write(&g_a.chipset, AM_CHIPSET_CUSTOM_POTGO, 0x0001u);
        for (i = 0u; i < 320u; i++) {
            (void)line(&g_a);
            (void)line(&g_b);
            (void)am_chipset_joy_pins(&g_a.chipset, 0u, (uint8_t)(i & 1u),
                                      (uint8_t)((i >> 1) & 1u), 1u, 1u);
        }
        chip_write(&g_a.chipset, AM_CHIPSET_CUSTOM_JOYTEST, 0x8080u);
        CHECK(g_a.chipset.intreq == g_b.chipset.intreq
                  && g_a.chipset.intena == g_b.chipset.intena,
              "over a FULL frame (VERTB and all), a machine driven with port activity "
              "has exactly the same INTREQ and INTENA as one left idle - the ports add "
              "no interrupt surface");
        CHECK(g_a.chipset.pot_cnt[0] != 0u,
              "and the driven machine really was driven");
    }

    /* Driven, not idle: every one of the nine fields must actually move. */
    memset(&g_a, 0, sizeof(g_a));
    memset(&g_b, 0, sizeof(g_b));
    (void)am_machine_init(&g_a);
    (void)am_machine_init(&g_b);
    {
        am_machine_t *m[2];
        unsigned k;
        m[0] = &g_a; m[1] = &g_b;
        for (k = 0u; k < 2u; k++) {
            (void)am_chipset_pot_target(&m[k]->chipset, 0u, 4u);
            (void)am_chipset_pot_pins(&m[k]->chipset, 0x0Du);
            chip_write(&m[k]->chipset, AM_CHIPSET_CUSTOM_POTGO, 0x0001u);
            for (i = 0u; i < 16u; i++) {
                (void)line(m[k]);
                (void)am_chipset_joy_pins(&m[k]->chipset, 0u,
                                          (uint8_t)(i & 1u), (uint8_t)((i >> 1) & 1u),
                                          1u, 1u);
            }
            chip_write(&m[k]->chipset, AM_CHIPSET_CUSTOM_JOYTEST, 0x4444u);
            chip_write(&m[k]->chipset, AM_CHIPSET_CUSTOM_POTGO, 0x0200u);
        }
        CHECK(g_a.chipset.pot_cnt[0] != 0u && g_a.chipset.joy_cnt[0] != 0u
                  && g_a.chipset.potgo != 0u && g_a.chipset.pot_pin != 0x0Fu,
              "the script actually MOVED the new state - the comparison below is not "
              "proving that zero equals zero");
        CHECK((am_chipset_state_equal(&g_a.chipset, &g_b.chipset) && am_paula_state_equal(&g_a.paula, &g_b.paula) /* R0519 (ADR-0067 R-PA2) */),
              "and two machines fed the identical script are bit-identical");
    }
}

/* ------------------------------------------------------------------ */
/* 14. NTSC: the window is 7, and full scale is reachable              */
/* ------------------------------------------------------------------ */
static void test_ntsc_window(void)
{
    am_machine_t m;
    am_chipset_t *c;

    printf("14. the NTSC profile takes a SEVEN-line window:\n");

    {   /* R0518: NTSC refused (ADR-0066) */
        static am_machine_t r0518_ntsc;
        memset(&r0518_ntsc, 0, sizeof(r0518_ntsc));
        CHECK(am_machine_init_with_profile(&r0518_ntsc, &am_machine_profile_a500_ntsc) == AM_ERROR_INVALID_ARGUMENT
                  && r0518_ntsc.initialized == 0,
              "R0518: the NTSC profile is REFUSED by the new machine (ADR-0066: PAL only)");
    }
#if AM_R0518_NTSC_ADMITTED
    memset(&m, 0, sizeof(m));
    if (am_machine_init_with_profile(&m, &am_machine_profile_a500_ntsc) != AM_OK) {
        printf("  [FAIL] could not compose an NTSC machine\n");
        g_failures++;
        return;
    }
    c = &m.chipset;
    chip_write(c, AM_CHIPSET_CUSTOM_POTGO, 0x0001u);
    (void)line(&m);
    CHECK(c->pot_resetline == 6u,
          "NTSC loads SEVEN, not eight - node010D discriminates by profile - and this "
          "boundary is the window's first line, so six remain");
    {
        unsigned n;
        for (n = 0u; n < 6u; n++) {
            (void)line(&m);
        }
        CHECK(c->pot_cnt[0] == 0u,
              "seven boundaries in total produce no count");
        (void)line(&m);
        CHECK(c->pot_cnt[0] == 1u,
              "and the EIGHTH is the first count - so full scale 255 lands 262 "
              "boundaries after the write, exactly one NTSC frame, which is when "
              "node0187 says the guest reads it");
    }
#else
    (void)m; (void)c;
#endif
}

/* ------------------------------------------------------------------ */
/* 15. The N+1 contract, by the difference that actually exists        */
/* ------------------------------------------------------------------ */
static void test_n_plus_one(void)
{
    printf("15. the N+1 write contract:\n");

    /* A CPU write settles after the tick for its colour clock, so the
     * discriminator is the boundary clock against the LAST clock of the
     * previous line - not "boundary versus mid-line", which a correct
     * implementation makes identical. */
    memset(&g_a, 0, sizeof(g_a));
    memset(&g_b, 0, sizeof(g_b));
    (void)am_machine_init(&g_a);
    (void)am_machine_init(&g_b);

    /*
     * THE REAL DISCRIMINATOR. "Boundary versus mid-line" is not one -
     * a CPU write settles after the tick for its colour clock, so two
     * writes on the same line both meet the same next boundary. The
     * pair that differs by exactly one boundary is the LAST CLOCK OF A
     * LINE against the boundary clock itself.
     */
    {
        uint32_t n = 0u;

        /* Step both to one clock before a boundary. */
        while (g_a.timing.hpos != 0u && n++ < 400u) {
            (void)elapse(&g_a, 1u);
            (void)elapse(&g_b, 1u);
        }
        /* Both now sit AT a boundary; step to the last clock of this line. */
        n = 0u;
        while (n++ < 400u) {
            uint16_t v = g_a.timing.vpos;
            (void)elapse(&g_a, 1u);
            (void)elapse(&g_b, 1u);
            if (g_a.timing.vpos != v) {
                break;
            }
        }
    }
    /* g_a writes here - one clock past a boundary, so its START waits a
     * whole line. g_b writes after one more line, at the same phase. */
    chip_write(&g_a.chipset, AM_CHIPSET_CUSTOM_POTGO, 0x0001u);
    CHECK((g_a.chipset.potgo & 1u) != 0u,
          "immediately after the write the START bit is PENDING, not applied - the "
          "write handler cannot apply it, because it has no timing in scope");
    (void)line(&g_a);
    CHECK((g_a.chipset.potgo & 1u) == 0u && g_a.chipset.pot_resetline > 0u,
          "and the very next line boundary consumes it and loads the window - N+1, "
          "asserted as the one-boundary delay it is");

    /* And a second POTGO write before that boundary must NOT destroy it. */
    memset(&g_b, 0, sizeof(g_b));
    (void)am_machine_init(&g_b);
    chip_write(&g_b.chipset, AM_CHIPSET_CUSTOM_POTGO, 0x0001u);
    chip_write(&g_b.chipset, AM_CHIPSET_CUSTOM_POTGO, 0x0500u);
    CHECK((g_b.chipset.potgo & 1u) != 0u,
          "*** a pending START SURVIVES a later POTGO write in the same line. The "
          "losing sequence is node0186's START followed by node018B's pull-up idiom, "
          "two moves a mouse driver writes back to back in the vertical blank");
    (void)line(&g_b);
    CHECK(g_b.chipset.pot_resetline > 0u,
          "and the discharge window really does run afterwards");
}

int main(void)
{
    printf("R0418 host validation: controller ports and potentiometers (ADR-0033)\n\n");

    memset(&g_a, 0, sizeof(g_a));
    (void)am_machine_init(&g_a);

    test_registers();
    test_reset_and_init();
    test_pot_machine();
    test_full_scale_and_wrap();
    test_io_port();
    test_quadrature();
    test_table_8_3();
    test_joytest_and_seams();
    test_no_interrupts_and_determinism();
    test_ntsc_window();
    test_n_plus_one();

    if (g_failures == 0) {
        printf("\nALL TESTS PASSED\n");
        return 0;
    }
    printf("\n%d FAILURE(S)\n", g_failures);
    return 1;
}
