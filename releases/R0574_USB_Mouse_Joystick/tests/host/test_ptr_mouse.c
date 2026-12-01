/*
 * test_ptr_mouse.c - R0574 Gate 3 (tests first), T-MOUSE (spec revision 3, MJ-13.1 T-MOUSE, MJ-6.8, MJ-6.7, MJ-1.4 (a)(b), MJ-19.2):
 * the mouse converter am_mouse_report_feed / _floor on recorded boot reports (3, 4 and 5 bytes). The frames are TYPED from the units' rule
 * (MJ-6.8: buttons = report[0] & 0x07, a PTR_BTN frame on a change and on the FIRST report after init; dx and dy converted by
 * acc += delta * 200, out = acc / cpi, clamped to +/-127, the residual kept and capped at +/-4*127*cpi; a zero result is not sent; the order BTN, DX, DY)
 * and from the sign mapping of MJ-1.4: a positive HID dx is a positive PTR_DX argument, a positive dy a positive PTR_DY (identity, no inversion:
 * HUT 1.7 4.2 X grows rightwards, Y towards the user; AHRM node017F the counters increase rightwards and "down").
 * Every expected number is arithmetic written in the comment next to it (CPI 1000: one count is 200/1000 = 0.2 Amiga counts).
 * The unit is NOT edited by R0574 (MJ-1.3): this test builds and passes on the base tree; its power is the typed frames
 * (the vector mutant -DT_MUTANT_VECTOR flips one typed frame and must FAIL). Built with src/hal/usbhid/am_mouse_report.c, -I src/hal/usbhid -I include.
 */
#include "am_mouse_report.h"
#include <stdio.h>
#include <string.h>

static int fails, passes;
#define CHECK(c, ...) do { if (!(c)) { printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); fails++; } else passes++; } while (0)

typedef struct { uint8_t type, arg; } fr_t;
static fr_t g_fr[64];
static unsigned g_n;
static void sink(void *ctx, uint8_t type, uint8_t arg) { (void)ctx; if (g_n < 64u) { g_fr[g_n].type = type; g_fr[g_n].arg = arg; } g_n++; }
static void clr(void) { g_n = 0u; }
#define BTN AM_PKT_PTR_BTN
#define DX  AM_PKT_PTR_DX
#define DY  AM_PKT_PTR_DY

/* feed one report and compare with the typed frames */
static void feed(am_mouse_report_t *r, const uint8_t *rep, uint16_t len, const fr_t *want, unsigned nwant, const char *what)
{
    unsigned i;
    clr();
    am_mouse_report_feed(r, rep, len, sink, NULL);
    CHECK(g_n == nwant, "%s: %u frames expected, %u got", what, nwant, g_n);
    for (i = 0u; i < nwant && i < g_n && i < 64u; i++)
        CHECK(g_fr[i].type == want[i].type && g_fr[i].arg == want[i].arg, "%s: frame %u want type %u arg 0x%02X got type %u arg 0x%02X", what, i, want[i].type, want[i].arg, g_fr[i].type, g_fr[i].arg);
}

static void init_state(void)
{
    am_mouse_report_t r;
    memset(&r, 0xA5, sizeof r);
    am_mouse_report_init(&r);
    CHECK(r.buttons == 0u && r.acc_x == 0 && r.acc_y == 0 && r.cpi == 1000u && AM_MOUSE_DEFAULT_CPI == 1000u && AM_MOUSE_AMIGA_CPI == 200u && !r.have_previous,
          "init: no buttons, no residual, cpi 1000 (the convention, MJ-19.2), the Amiga's 200, nothing previous");
    CHECK(AM_PKT_PTR_DX == 0x05 && AM_PKT_PTR_DY == 0x06 && AM_PKT_PTR_BTN == 0x07, "the packet codes: DX 5, DY 6, BTN 7 (the contract)");
    CHECK(AM_MOUSE_REPORT_MIN_LEN == 3u && AM_MOUSE_BUTTON_LEFT == 1u && AM_MOUSE_BUTTON_RIGHT == 2u && AM_MOUSE_BUTTON_MIDDLE == 4u && AM_MOUSE_BUTTON_MASK == 7u,
          "the button mask 0x07: left bit 0, right bit 1, middle bit 2");
}

static void first_report_and_buttons(void)
{
    am_mouse_report_t r; uint8_t rep[5];
    am_mouse_report_init(&r);
    /* the FIRST report states the button word even when it is zero */
    rep[0] = 0; rep[1] = 0; rep[2] = 0;
    { fr_t w[] = { { BTN, 0x00 } }; feed(&r, rep, 3, w, 1, "first report, nothing held: BTN 0 once"); }
    { feed(&r, rep, 3, NULL, 0, "second identical report: nothing (no change, no motion)"); }
    rep[0] = 0x01;
    { fr_t w[] = { { BTN, 0x01 } }; feed(&r, rep, 3, w, 1, "left pressed: BTN 1"); }
    { feed(&r, rep, 3, NULL, 0, "left still held: nothing"); }
    rep[0] = 0x03;
    { fr_t w[] = { { BTN, 0x03 } }; feed(&r, rep, 3, w, 1, "left+right: BTN 3"); }
    rep[0] = 0x07;
    { fr_t w[] = { { BTN, 0x07 } }; feed(&r, rep, 3, w, 1, "left+right+middle: BTN 7"); }
    rep[0] = 0x18;                       /* bits 3 and 4 (side buttons) are outside the mask 0x07 */
    { fr_t w[] = { { BTN, 0x00 } }; feed(&r, rep, 3, w, 1, "buttons outside the mask: masked away, the change 7 -> 0 states BTN 0"); }
    rep[0] = 0x02;
    { fr_t w[] = { { BTN, 0x02 } }; feed(&r, rep, 3, w, 1, "right alone: BTN 2"); }
    /* the first report after init with a button held states it at once */
    am_mouse_report_init(&r);
    rep[0] = 0x05;
    { fr_t w[] = { { BTN, 0x05 } }; feed(&r, rep, 3, w, 1, "first report with left+middle held: BTN 5"); }
}

static void motion_and_order(void)
{
    am_mouse_report_t r; uint8_t rep[5];
    am_mouse_report_init(&r);
    /* dx = +5, dy = -5 with left held, first report: acc_x = 5 * 200 = 1000 -> 1000 / 1000 = +1, residual 0; acc_y = -1000 -> -1, residual 0.
     * Order: BTN, DX, DY. -1 travels as 0xFF. */
    rep[0] = 0x01; rep[1] = 5; rep[2] = 0xFB;
    { fr_t w[] = { { BTN, 0x01 }, { DX, 0x01 }, { DY, 0xFF } }; feed(&r, rep, 3, w, 3, "left, dx +5, dy -5: BTN 1, DX +1, DY -1 in that order"); }
    CHECK(r.acc_x == 0 && r.acc_y == 0, "residuals 0 after +/-5 counts");
    /* positive dx right, positive dy down are positive arguments (MJ-1.4): dx +10 -> +2; dy +15 -> +3 */
    rep[0] = 0x01; rep[1] = 10; rep[2] = 15;
    { fr_t w[] = {
#ifdef T_MUTANT_VECTOR
          { DX, 0x03 },       /* the mutant: the typed DX is wrong on purpose (+10 counts are +2, not +3): the run must FAIL */
#else
          { DX, 0x02 },
#endif
          { DY, 0x03 } }; feed(&r, rep, 3, w, 2, "dx +10, dy +15 (button unchanged): DX +2, DY +3 (the identity mapping, no inversion)"); }
    /* motion only on X: no DY frame */
    rep[1] = 0xF6; rep[2] = 0;           /* dx = -10 */
    { fr_t w[] = { { DX, 0xFE } }; feed(&r, rep, 3, w, 1, "dx -10, dy 0: DX -2 alone (a zero DY is not sent)"); }
    /* motion only on Y */
    rep[1] = 0; rep[2] = 20;
    { fr_t w[] = { { DY, 0x04 } }; feed(&r, rep, 3, w, 1, "dx 0, dy +20: DY +4 alone"); }
    /* a button change and motion together: BTN first */
    rep[0] = 0x00; rep[1] = 5; rep[2] = 0;
    { fr_t w[] = { { BTN, 0x00 }, { DX, 0x01 } }; feed(&r, rep, 3, w, 2, "release and dx +5: BTN 0 before DX +1"); }
    /* the extremes of a signed byte: +127 -> acc 25400 -> out 25 (0x19), residual 25400 - 25000 = 400; -128 -> acc -25600 -> -25, residual -600 */
    am_mouse_report_init(&r);
    rep[0] = 0; rep[1] = 0x7F; rep[2] = 0x80;
    { fr_t w[] = { { BTN, 0x00 }, { DX, 0x19 }, { DY, 0xE7 } }; feed(&r, rep, 3, w, 3, "dx +127, dy -128: DX +25, DY -25"); }
    CHECK(r.acc_x == 400 && r.acc_y == -600, "residuals +400 and -600 (got %d and %d)", (int)r.acc_x, (int)r.acc_y);
    /* the sign of the residual carries: a second dx +127 -> acc 400 + 25400 = 25800 -> 25, residual 800 */
    rep[1] = 0x7F; rep[2] = 0;
    { fr_t w[] = { { DX, 0x19 } }; feed(&r, rep, 3, w, 1, "second dx +127: the residual carries (25800 -> 25)"); }
    CHECK(r.acc_x == 800, "residual 800 (got %d)", (int)r.acc_x);
}

static void residual(void)
{
    am_mouse_report_t r; uint8_t rep[3] = { 0, 1, 0 };
    unsigned i;
    /* one count is 0.2: four reports of dx = 1 move nothing (residual 200, 400, 600, 800), the fifth completes 1000 -> DX +1, residual 0 */
    am_mouse_report_init(&r);
    clr(); am_mouse_report_feed(&r, rep, 3, sink, NULL);                       /* the first report: BTN 0 only */
    CHECK(g_n == 1u && g_fr[0].type == BTN && g_fr[0].arg == 0u && r.acc_x == 200, "dx 1 (1): BTN 0 only, residual 200");
    for (i = 2u; i <= 4u; i++) {
        clr(); am_mouse_report_feed(&r, rep, 3, sink, NULL);
        CHECK(g_n == 0u && r.acc_x == (int32_t)(200u * i), "dx 1 (%u): no frame, residual %u (got %d)", i, 200u * i, (int)r.acc_x);
    }
    clr(); am_mouse_report_feed(&r, rep, 3, sink, NULL);
    CHECK(g_n == 1u && g_fr[0].type == DX && g_fr[0].arg == 0x01u && r.acc_x == 0, "dx 1 (5): DX +1, residual 0");
    /* negative slow motion: -1 five times: truncation toward zero, residual -200 ... -800, then -1000 -> -1 */
    am_mouse_report_init(&r);
    rep[1] = 0xFF;
    clr(); am_mouse_report_feed(&r, rep, 3, sink, NULL);
    CHECK(g_n == 1u && r.acc_x == -200, "dx -1 (1): BTN 0, residual -200");
    for (i = 2u; i <= 4u; i++) { clr(); am_mouse_report_feed(&r, rep, 3, sink, NULL); CHECK(g_n == 0u && r.acc_x == -(int32_t)(200u * i), "dx -1 (%u): residual -%u", i, 200u * i); }
    clr(); am_mouse_report_feed(&r, rep, 3, sink, NULL);
    CHECK(g_n == 1u && g_fr[0].type == DX && g_fr[0].arg == 0xFFu && r.acc_x == 0, "dx -1 (5): DX -1 (0xFF), residual 0");
}

static void clamp_and_cap(void)
{
    am_mouse_report_t r; uint8_t rep[3] = { 0, 0x7F, 0 };
    /* the clamp and the cap are reached only with a finer resolution (at CPI 1000 a signed byte gives at most 25 a report): cpi 100 (a test value).
     * dx +127 -> acc = 127 * 200 = 25400 -> out 254 -> clamped to 127 (0x7F); residual = 25400 - 127 * 100 = 12700. The cap is 4 * 127 * 100 = 50800.
     * Each further report adds 25400 and removes 12700: 12700, 25400, 38100, 50800, then 63500 which the cap holds at 50800. */
    static const int32_t acc_after[] = { 12700, 25400, 38100, 50800, 50800 };
    unsigned i;
    am_mouse_report_init(&r);
    r.cpi = 100u;
    for (i = 0u; i < 5u; i++) {
        clr(); am_mouse_report_feed(&r, rep, 3, sink, NULL);
        CHECK(g_n == (i == 0u ? 2u : 1u) && g_fr[g_n - 1u].type == DX && g_fr[g_n - 1u].arg == 0x7Fu, "clamp: report %u: DX +127 (0x7F)", i + 1u);
        CHECK(r.acc_x == acc_after[i], "clamp: report %u: residual %d (got %d)", i + 1u, (int)acc_after[i], (int)r.acc_x);
    }
    /* the negative side is clamped at -127 (0x81), not -128: dx = -128 -> acc -25600 -> -256 -> clamped to -127; residual = -25600 + 12700 = -12900 */
    am_mouse_report_init(&r);
    r.cpi = 100u;
    rep[0] = 0; rep[1] = 0x80; rep[2] = 0;
    clr(); am_mouse_report_feed(&r, rep, 3, sink, NULL);
    CHECK(g_n == 2u && g_fr[1].type == DX && g_fr[1].arg == 0x81u, "clamp: dx -128 at cpi 100: DX -127 (0x81), not -128");
    CHECK(r.acc_x == -12900, "clamp: residual -12900 (got %d)", (int)r.acc_x);
    /* cpi 0 never divides: nothing moves */
    am_mouse_report_init(&r);
    r.cpi = 0u;
    rep[1] = 0x10;
    clr(); am_mouse_report_feed(&r, rep, 3, sink, NULL);
    CHECK(g_n == 1u && g_fr[0].type == BTN, "cpi 0: only the button word, no division, no motion");
}

static void lengths(void)
{
    am_mouse_report_t a, b; uint8_t rep[5] = { 0x01, 5, 0xFB, 0x01, 0x02 };
    /* a 4- or 5-byte report (wheel, pan) is read past: the same three frames as the 3-byte report (MJ-6.7, am_mouse_report.h) */
    am_mouse_report_init(&a); am_mouse_report_init(&b);
    { fr_t w[] = { { BTN, 0x01 }, { DX, 0x01 }, { DY, 0xFF } }; feed(&a, rep, 3, w, 3, "3 bytes"); feed(&b, rep, 5, w, 3, "5 bytes (wheel and pan read past)"); }
    { am_mouse_report_t c; fr_t w[] = { { BTN, 0x01 }, { DX, 0x01 }, { DY, 0xFF } }; am_mouse_report_init(&c); feed(&c, rep, 4, w, 3, "4 bytes (wheel read past)"); }
    CHECK(a.acc_x == b.acc_x && a.acc_y == b.acc_y && a.buttons == b.buttons, "the state after 3 and after 5 bytes is the same");
    /* below three bytes the unit ignores the report ENTIRELY: no frame and no state (have_previous stays false: the next first report still states BTN) */
    { am_mouse_report_t c; uint8_t r2[2] = { 0x01, 5 }; fr_t w[] = { { BTN, 0x00 } }; uint8_t z[3] = { 0, 0, 0 };
      am_mouse_report_init(&c);
      feed(&c, r2, 2, NULL, 0, "2 bytes: ignored");
      feed(&c, r2, 0, NULL, 0, "0 bytes: ignored");
      CHECK(!c.have_previous && c.acc_x == 0 && c.buttons == 0u, "an ignored report changes no state");
      feed(&c, z, 3, w, 1, "the first usable report after ignored ones still states BTN 0"); }
    /* null arguments do nothing (the unit tolerates them) */
    { am_mouse_report_t c; am_mouse_report_init(&c); clr(); am_mouse_report_feed(&c, NULL, 3, sink, NULL); am_mouse_report_feed(&c, rep, 3, NULL, NULL); am_mouse_report_feed(NULL, rep, 3, sink, NULL);
      CHECK(g_n == 0u, "null report, null sink or null state: no frame"); }
}

static void floor_duty(void)
{
    am_mouse_report_t r; uint8_t rep[3] = { 0x01, 0, 0 };
    am_mouse_report_init(&r);
    /* the floor states the button word on its own clock, moving or still, and never synthesises motion; it sets have_previous */
    clr(); am_mouse_report_floor(&r, sink, NULL);
    CHECK(g_n == 1u && g_fr[0].type == BTN && g_fr[0].arg == 0x00u && r.have_previous, "floor after init: BTN 0, have_previous set");
    clr(); am_mouse_report_feed(&r, rep, 3, sink, NULL);
    CHECK(g_n == 1u && g_fr[0].type == BTN && g_fr[0].arg == 0x01u, "the first report after a floor states a change (0 -> 1)");
    clr(); am_mouse_report_floor(&r, sink, NULL); am_mouse_report_floor(&r, sink, NULL);
    CHECK(g_n == 2u && g_fr[0].type == BTN && g_fr[0].arg == 0x01u && g_fr[1].arg == 0x01u, "the floor restates the CURRENT word (1) every time, nothing else");
    /* the floor never carries the residual: it is untouched */
    { am_mouse_report_t q; uint8_t m[3] = { 0, 1, 0 }; am_mouse_report_init(&q); clr(); am_mouse_report_feed(&q, m, 3, sink, NULL); am_mouse_report_floor(&q, sink, NULL);
      CHECK(g_n == 2u && g_fr[1].type == BTN && q.acc_x == 200, "the floor leaves the residual (200) alone and sends no motion"); }
    /* a floor with no sink or no state does nothing */
    clr(); am_mouse_report_floor(NULL, sink, NULL); am_mouse_report_floor(&r, NULL, NULL);
    CHECK(g_n == 0u, "floor with a null state or a null sink: nothing");
    /* init after use forgets the buttons and the residuals (the unmount's am_mouse_report_init, MJ-6.9) */
    { am_mouse_report_t q; uint8_t m[3] = { 0x03, 1, 1 }; am_mouse_report_init(&q); clr(); am_mouse_report_feed(&q, m, 3, sink, NULL); am_mouse_report_init(&q);
      CHECK(q.buttons == 0u && q.acc_x == 0 && q.acc_y == 0 && !q.have_previous, "init after use: buttons, residuals and the previous flag forgotten"); }
}

int main(void)
{
    int f0;
    printf("=== R0574 T-MOUSE: the mouse converter on recorded boot reports (typed frames) ===\n");
    f0 = fails; init_state();
    printf("  [%s] init, the packet codes, the button mask\n", fails > f0 ? "FAIL" : "PASS");
    f0 = fails; first_report_and_buttons();
    printf("  [%s] the first report states the buttons; edges only; the mask\n", fails > f0 ? "FAIL" : "PASS");
    f0 = fails; motion_and_order();
    printf("  [%s] motion: sign mapping, order BTN DX DY, the extremes\n", fails > f0 ? "FAIL" : "PASS");
    f0 = fails; residual();
    printf("  [%s] the CPI residual: five counts make one\n", fails > f0 ? "FAIL" : "PASS");
    f0 = fails; clamp_and_cap();
    printf("  [%s] the clamp at 127 and the residual cap\n", fails > f0 ? "FAIL" : "PASS");
    f0 = fails; lengths();
    printf("  [%s] 3, 4 and 5 bytes alike; below 3 ignored\n", fails > f0 ? "FAIL" : "PASS");
    f0 = fails; floor_duty();
    printf("  [%s] the floor\n", fails > f0 ? "FAIL" : "PASS");
    printf("T-MOUSE: %d checks, %d PASS, %d FAIL\n[%s] T-MOUSE\n", passes + fails, passes, fails, fails ? "FAIL" : "PASS");
    return fails ? 1 : 0;
}
