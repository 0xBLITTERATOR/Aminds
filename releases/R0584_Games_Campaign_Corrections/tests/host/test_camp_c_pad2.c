/*
 * test_camp_c_pad2.c - R0584 C (Live and Let Die): the Frozen Reference carries R0578's player-2 pointing model under the same macro
 * AM_CORES_USB_PAD2 (ADR-0034 Amendment A4, RATIFIED 2026-12-10, his Q4 "a: ratifico A4 (Recommended)" and Q5 "a: bersagli CMake dedicati
 * (Recommended)"; releases/R0584_Games_Campaign_Corrections/specs/spec.md section C).
 *
 * ONE source, built against aminds_tp_machine (R0578's PAD2 machine library) and against aminds_reference_pad2 (the Reference compiled with the
 * macro), including only am_machine.h, am_chipset.h and am_pointing_model.h: no HAL. A third build, WITHOUT the macro, against the DEFAULT
 * aminds_reference, is T-C6 (the PAD2 cases are #ifdef'd away): the default Reference is the model of R0580, bits 6 of SW and 3 of DEV_STATUS
 * ignored. A real chipset (am_machine_init, R0471's technique); the model bound to ports 0 and 1; the pins read back through
 * am_chipset_custom_read (JOY0DAT/JOY1DAT), CIA-A PRA bits 6/7 and POTGOR, decoded by the AHRM's Table 8-3 as releases/R0578_USB_Two_Players/
 * tests/host/test_tp_model.c does (its `model` group, whose cases this file RE-USES BY STATEMENT, not by inclusion: that file defines main()).
 *
 * T-C1..T-C4 are expected values written from A3.1/A3.2/A3.5 as ratified (R0578's text), never read back; T-C5 is the differential: one fixed
 * script of 400 events, the trace written to the file named by argv[1], and run_camp_c_diff.sh cmp's the two builds' traces.
 *
 * FAIL-FIRST for C: against the Reference BASE the macro-on build does not compile (the model has no sw2 or p2: the compile-time absence);
 * the macro-off build (T-C6) passes on the base and after the patch (a regression guard).
 */
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_pointing_model.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

#if defined(R0584_TREE_REFERENCE)
#define TREE_NAME "the FROZEN REFERENCE tree"
#else
#define TREE_NAME "the machine tree"
#endif

static int g_checks, g_bad;
static void chk(int ok, const char *fmt, ...)
{
    va_list ap;

    g_checks++;
    if (ok) {
        return;
    }
    g_bad++;
    printf("  [FAIL] ");
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
}
#define CHK(c, ...) chk((c) != 0, __VA_ARGS__)

static am_machine_t        g_m;
static am_pointing_model_t g_p;

static void fresh(void)
{
    memset(&g_m, 0, sizeof g_m);
    (void)am_machine_init(&g_m);
    am_pointing_model_init(&g_p);
    am_pointing_bind(&g_p, &g_m.chipset, AM_PTR_PORT, AM_SW_PORT);
}
static void post(am_pointing_ev_kind_t k, uint8_t a) { am_pointing_event_t e; e.kind = k; e.arg = a; (void)am_pointing_post(&g_p, e); }
static void SW(uint8_t a) { post(AM_PTR_EV_SW, a); }
static void DEV(uint8_t a) { post(AM_PTR_EV_DEV_STATUS, a); }
static void field(void) { am_pointing_model_field(&g_p); }

/* the guest's reading, by Table 8-3: right = bit 1, left = bit 9, back = bit 1 XOR bit 0, forward = bit 9 XOR bit 8; in the wire's bit order (bit 0 forward,
 * 1 back, 2 left, 3 right); the fire button on CIA-A PRA bit 6 + port (0 = pressed); button 2 on the port's pot pin (POTGOR DATLY/DATRY: 0 = pressed) */
static uint16_t joydat(unsigned port)
{
    uint16_t v = 0u;

    (void)am_chipset_custom_read(&g_m.chipset, port == 0u ? AM_CHIPSET_CUSTOM_JOY0DAT : AM_CHIPSET_CUSTOM_JOY1DAT, &v);
    return v;
}
static uint8_t dirs(unsigned port)
{
    uint16_t v = joydat(port);
    unsigned b0 = v & 1u, b1 = (v >> 1) & 1u, b8 = (v >> 8) & 1u, b9 = (v >> 9) & 1u;

    return (uint8_t)(((b9 ^ b8) << 0) | ((b1 ^ b0) << 1) | (b9 << 2) | (b1 << 3));
}
static int fire(unsigned port) { return (g_m.chipset.cia_a.port_a_input & (1u << (6u + port))) == 0u; }
static int btn2(unsigned port)
{
    uint16_t v = 0u;

    (void)am_chipset_custom_read(&g_m.chipset, AM_CHIPSET_CUSTOM_POTGOR, &v);
    return ((v >> (10u + 4u * port)) & 1u) == 0u;
}
static uint8_t view(unsigned port) { return (uint8_t)(dirs(port) | (fire(port) ? 0x10u : 0u) | (btn2(port) ? 0x20u : 0u)); }

#ifdef AM_CORES_USB_PAD2
/* ------------------------------------------------------------------ T-C1: player 2 appears on the FIRST port */
static void t_c1(void)
{
    unsigned b;

    printf("T-C1: DEV_STATUS 0x0B, SW $40 | bits: player 2's joystick on the first port, each direction and both buttons\n");
    for (b = 0u; b < 6u; b++) {
        uint8_t w = (uint8_t)(1u << b);

        fresh(); DEV(0x0Bu); SW((uint8_t)(0x40u | w)); field(); field();
        CHK(view(0u) == w, "*** T-C1: bit %u (word 0x%02X): port 0 reads 0x%02X, want 0x%02X", b, w, view(0u), w);
        CHK(view(1u) == 0u, "*** T-C1: bit %u: port 1 (player 1's) stays neutral (0x%02X)", b, view(1u));
    }
    fresh(); DEV(0x0Bu); SW(0x40u | 0x10u); field();
    CHK(fire(0u) && !fire(1u), "*** T-C1: button 1 pulls CIA-A PRA bit 6 low (port 0), not bit 7");
    fresh(); DEV(0x0Bu); SW(0x40u | 0x20u); field();
    CHK(btn2(0u) && !btn2(1u), "*** T-C1: button 2 pulls port 0's POTGOR bit low, not port 1's");
}

/* ------------------------------------------------------------------ T-C2: the owner states (A3.5) */
static void t_c2(void)
{
    printf("T-C2: p2 NONE -> OWNED -> RELEASE -> NONE; the mouse's attach EDGE\n");
    fresh();
    CHK(g_p.p2 == AM_PTR_P2_NONE && g_p.sw2 == 0u, "*** T-C2: after init p2 %u sw2 %u (want NONE, 0)", g_p.p2, g_p.sw2);
    DEV(0x0Bu);
    CHK(g_p.p2 == AM_PTR_P2_OWNED && g_p.sw2 == 0u, "*** T-C2: 0x0B: p2 %u (want OWNED)", g_p.p2);
    SW(0x40u | 0x2Au); field();
    CHK(view(0u) == 0x2Au && g_p.sw2 == 0x2Au, "*** T-C2: owned, word 0x2A: port 0 reads 0x%02X, sw2 0x%02X", view(0u), g_p.sw2);
    DEV(0x0Au);
    CHK(g_p.p2 == AM_PTR_P2_RELEASE && g_p.sw2 == 0u, "*** T-C2: 0x0A (player 2's detach): p2 %u (want RELEASE), sw2 %u (want 0)", g_p.p2, g_p.sw2);
    field();
    CHK(g_p.p2 == AM_PTR_P2_NONE && view(0u) == 0u, "*** T-C2: the release field presents the all-open word once: p2 %u (want NONE), port 0 reads 0x%02X (want 0)", g_p.p2, view(0u));
    field(); field();
    CHK(view(0u) == 0u, "*** T-C2: later idle fields keep the first port neutral (0x%02X)", view(0u));
    /* the mouse's attach edge while OWNED releases the port (TP-5.4) */
    fresh(); DEV(0x0Bu); SW(0x40u | 0x05u); field();
    DEV(0x01u);
    CHK(g_p.p2 == AM_PTR_P2_RELEASE && g_p.sw2 == 0u && g_p.ptr_present, "*** T-C2: the mouse's attach edge while OWNED: p2 %u (want RELEASE), sw2 %u, present %d", g_p.p2, g_p.sw2, (int)g_p.ptr_present);
    field();
    CHK(g_p.p2 == AM_PTR_P2_NONE && view(0u) == 0u, "*** T-C2: after the release field the first port returns to the mouse: p2 %u, port 0 reads 0x%02X", g_p.p2, view(0u));
    /* attach before 0x0B: not filtered; a 0x01 REPEAT changes nothing (the rule is keyed on the edge) */
    fresh(); DEV(0x01u); DEV(0x0Bu);
    CHK(g_p.p2 == AM_PTR_P2_OWNED, "*** T-C2: the mouse's 0x01 then 0x0B: p2 %u (want OWNED)", g_p.p2);
    DEV(0x01u);
    CHK(g_p.p2 == AM_PTR_P2_OWNED, "*** T-C2: a 0x01 REPEAT while OWNED: p2 %u (want OWNED)", g_p.p2);
    /* a 0x0B re-owns with sw2 = 0; then SW2 w is followed */
    fresh(); DEV(0x0Bu); SW(0x44u); field(); DEV(0x01u); field(); DEV(0x0Bu); field();
    CHK(g_p.p2 == AM_PTR_P2_OWNED && g_p.sw2 == 0u && view(0u) == 0u, "*** T-C2: released by the edge, re-owned by 0x0B: p2 %u sw2 %u port 0 0x%02X", g_p.p2, g_p.sw2, view(0u));
    SW(0x49u); field();
    CHK(view(0u) == 0x09u, "*** T-C2: SW2 0x09 follows (0x%02X)", view(0u));
}

/* ------------------------------------------------------------------ T-C3: both players, both ports */
static void t_c3(void)
{
    unsigned a, b;

    printf("T-C3: both players on both ports, every combination\n");
    for (a = 0u; a < 64u; a += 7u) {
        for (b = 0u; b < 64u; b += 5u) {
            fresh(); DEV(0x03u); SW((uint8_t)a); DEV(0x0Bu); SW((uint8_t)(0x40u | b)); field(); field();
            CHK(view(1u) == (uint8_t)a && view(0u) == (uint8_t)b, "*** T-C3: player 1 0x%02X on port 1 reads 0x%02X; player 2 0x%02X on port 0 reads 0x%02X", a, view(1u), b, view(0u));
        }
    }
    /* closures OR (TP-5.6): the mouse's left button and player 2's fire on the same pin */
    fresh(); DEV(0x01u); DEV(0x0Bu); post(AM_PTR_EV_BTN, 0x01u); SW(0x40u); field();
    CHK(fire(0u), "*** T-C3: the mouse's left button alone pulls PA6 low");
    post(AM_PTR_EV_BTN, 0x00u); SW(0x50u); field();
    CHK(fire(0u), "*** T-C3: player 2's fire alone pulls PA6 low");
    post(AM_PTR_EV_BTN, 0x00u); SW(0x40u); field();
    CHK(!fire(0u) && !fire(1u), "*** T-C3: neither: PA6 high, PA7 never touched");
}

/* ------------------------------------------------------------------ T-C4: every ARG of both types against A3.1/A3.2/A3.5 as a literal rule */
typedef struct { uint8_t sw, sw2, p2, btn; int ptr_present, sw_present; } st_t;
static st_t snap(void) { st_t s; s.sw = g_p.sw; s.sw2 = g_p.sw2; s.p2 = g_p.p2; s.btn = g_p.btn; s.ptr_present = g_p.ptr_present; s.sw_present = g_p.sw_present; return s; }
static st_t rule(st_t s, am_pointing_ev_kind_t k, uint8_t a)
{
    if (k == AM_PTR_EV_SW) {
        if ((a & 0x40u) != 0u) { s.sw2 = (uint8_t)(a & 0x3Fu); } else { s.sw = (uint8_t)(a & 0x3Fu); }
    } else {
        int att = (a & 1u) != 0u;

        if ((a & 2u) != 0u && (a & 8u) != 0u) {                       /* class 2: player 2's switch */
            if (att) { if (s.p2 != AM_PTR_P2_OWNED) { s.p2 = AM_PTR_P2_OWNED; s.sw2 = 0u; } }
            else { if (s.p2 == AM_PTR_P2_OWNED) { s.p2 = AM_PTR_P2_RELEASE; } s.sw2 = 0u; }
        } else if ((a & 2u) != 0u) {                                  /* class 1: the switch device (R0471: a detach releases the word) */
            s.sw_present = att;
            if (!att) { s.sw = 0u; }
        } else {                                                      /* class 0: the pointing device, bit 3 ignored */
            if (att && !s.ptr_present && s.p2 == AM_PTR_P2_OWNED) { s.p2 = AM_PTR_P2_RELEASE; s.sw2 = 0u; }
            s.ptr_present = att;
            if (!att) { s.btn = 0u; }
        }
    }
    return s;
}
static void t_c4(void)
{
    unsigned a, st, k;

    printf("T-C4: every ARG of both types from four starting states (64 SW words with bit 6 set and clear; DEV_STATUS $00-$FF)\n");
    for (st = 0u; st < 4u; st++) {
        for (a = 0u; a < 256u; a++) {
            for (k = 0u; k < 2u; k++) {
                st_t want, got;

                fresh();
                if (st >= 1u) { DEV(0x03u); SW(0x2Du); }
                if (st >= 2u) { DEV(0x0Bu); SW(0x40u | 0x13u); }
                if (st == 3u) { DEV(0x01u); post(AM_PTR_EV_BTN, 0x05u); }
                want = rule(snap(), k == 0u ? AM_PTR_EV_SW : AM_PTR_EV_DEV_STATUS, (uint8_t)a);
                post(k == 0u ? AM_PTR_EV_SW : AM_PTR_EV_DEV_STATUS, (uint8_t)a);
                got = snap();
                CHK(memcmp(&want, &got, sizeof want) == 0, "*** T-C4: state %u, %s 0x%02X: sw %02X/%02X sw2 %02X/%02X p2 %u/%u (got/want)", st, k == 0u ? "SW" : "DEV", a, got.sw, want.sw, got.sw2, want.sw2, got.p2, want.p2);
            }
        }
    }
}

/* ------------------------------------------------------------------ T-C5: the differential trace */
static uint32_t g_x;
static uint32_t xs32(void)
{
    g_x ^= g_x << 13;
    g_x ^= g_x >> 17;
    g_x ^= g_x << 5;
    return g_x;
}
static void trace_line(FILE *f, unsigned n, const char *what, unsigned arg)
{
    fprintf(f, "%u %s %02X sw %02X sw2 %02X p2 %u btn %02X pp %d sp %d j0 %04X j1 %04X pa %02X pot %04X cnt %02X%02X%02X%02X f %u s %u d %u\n",
            n, what, arg, g_p.sw, g_p.sw2, g_p.p2, g_p.btn, (int)g_p.ptr_present, (int)g_p.sw_present, joydat(0u), joydat(1u),
            (unsigned)(g_m.chipset.cia_a.port_a_input & 0xC0u), (unsigned)g_m.chipset.pot_pin,
            g_m.chipset.joy_cnt[0], g_m.chipset.joy_cnt[1], g_m.chipset.joy_cnt[2], g_m.chipset.joy_cnt[3],
            (unsigned)am_pointing_fields(&g_p), (unsigned)am_pointing_steps(&g_p), (unsigned)am_pointing_dropped(&g_p));
}
static void t_c5(FILE *f)
{
    unsigned n;

    printf("T-C5: one fixed script of 400 events, the trace written for run_camp_c_diff.sh\n");
    fresh();
    g_x = 0x0584C0DEu;
    for (n = 0u; n < 400u; n++) {
        uint32_t r = xs32();
        unsigned kind = (r >> 3) % 8u;
        uint8_t arg = (uint8_t)(xs32() >> 5);

        switch (kind) {
        case 0u: post(AM_PTR_EV_DX, arg); trace_line(f, n, "DX", arg); break;
        case 1u: post(AM_PTR_EV_DY, arg); trace_line(f, n, "DY", arg); break;
        case 2u: post(AM_PTR_EV_BTN, (uint8_t)(arg & 7u)); trace_line(f, n, "BTN", (uint8_t)(arg & 7u)); break;
        case 3u: case 4u: SW(arg); trace_line(f, n, "SW", arg); break;
        case 5u: { static const uint8_t d[] = { 0x00u, 0x01u, 0x02u, 0x03u, 0x08u, 0x09u, 0x0Au, 0x0Bu }; uint8_t v = d[(arg >> 2) % 8u]; DEV(v); trace_line(f, n, "DEV", v); break; }
        default: field(); trace_line(f, n, "FLD", 0u); break;
        }
    }
}
#else
/* ------------------------------------------------------------------ T-C6: the macro OFF - the default model of R0580 */
static void t_c6(void)
{
    unsigned x;

    printf("T-C6: macro off - bit 6 of SW and bit 3 of DEV_STATUS are ignored (the default Reference, as R0580's)\n");
    for (x = 0u; x < 64u; x += 9u) {
        fresh(); DEV(0x03u); SW((uint8_t)(0x40u | x));
        CHK(g_p.sw == (uint8_t)x, "*** T-C6: SW $40|0x%02X sets only the low six bits: sw 0x%02X (want 0x%02X)", x, g_p.sw, x);
    }
    fresh(); DEV(0x0Bu);
    CHK(g_p.sw_present && !g_p.ptr_present, "*** T-C6: DEV_STATUS 0x0B is \"attached, switch\" (bit 3 ignored): sw_present %d ptr_present %d", (int)g_p.sw_present, (int)g_p.ptr_present);
    fresh(); DEV(0x0Bu); SW(0x40u | 0x05u); field(); field();
    CHK(view(0u) == 0u, "*** T-C6: the first port shows nothing of a 'player 2' (0x%02X)", view(0u));
}
#endif

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;
#ifdef AM_CORES_USB_PAD2
    {
        FILE *f = (argc > 1) ? fopen(argv[1], "w") : fopen("/dev/null", "w");

        if (f == NULL) {
            fprintf(stderr, "cannot open the trace file\n");
            return 2;
        }
        t_c1();
        t_c2();
        t_c3();
        t_c4();
        t_c5(f);
        fclose(f);
    }
#else
    t_c6();
#endif
    printf("\ntest_camp_c_pad2 (%s%s): %d checks, %d failed\n", TREE_NAME,
#ifdef AM_CORES_USB_PAD2
           ", AM_CORES_USB_PAD2",
#else
           ", macro off",
#endif
           g_checks, g_bad);
    return g_bad == 0 ? 0 : 1;
}
