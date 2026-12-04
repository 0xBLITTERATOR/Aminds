/*
 * test_tp_assign.c - R0578 Gate 3 (ADR-0093 Amendment A3, ADR-0090 Amendment A7, ADR-0034 Amendment A3, RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)";
 * specs/usb_two_players.txt revision 4, section 9 and section 10 T-ASSIGN, AT-3): WHO IS PLAYER 1 AND PLAYER 2, on core 3. The glue src/hal/rpi4/usb_ptr.c under AM_CORES_USB_PAD2
 * (included unedited by ptr_wrap.c, its entry points wrapped) against R0568's fake xHCI as R0574 extended it (fake_xhc_p.c, fake_hub_p.c, fake_p.h: NOT edited) with R0576's device model
 * (fake_dev_x.c, fake_x.h: NOT edited). Core 0's side is R0576's: a drain of at most 16 bytes a step into the REAL am_input_bridge and the REAL pointing model (compiled here with the
 * macro; the model never presents a field in this test: the registers are T-E2E's). Built -DUSBH_HOST_FAKE=1 -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1 -DAM_CORES_USB_PAD=1
 * -DAM_CORES_USB_PAD2=1.
 * EVERY ROW of section 9 that core 3 decides is a scenario (1-18, 22, 22b, 23, 24, 25a with its variants; 19-21 are the port's, the menu's and the model's: T-PORT, T-MENU, T-MODEL;
 * 25b's core-3 side is 25a's, its port side T-PORT's), with the frames compared with the expected list token for token (the ORDER of TP-7.5, both cases), and AFTER EVERY STEP (an entry
 * point's exit, ptr_wrap.c) the invariants I-DIRTY and I-MOUSE (TP-7.5) and IPX5 (px_flush <= px_defer). The targets of I-DIRTY are computed HERE from TP-7.3/TP-7.4 (the slots' ord, dev
 * and word, the mouse tracker), independently of the glue's reconcile.
 * Frame tokens: W<hex> SW_STATE, D<hex> DEV_STATUS; DX/DY/BTN (the mouse's, and the room scenarios' filler DX(0)) are omitted, and a pointing-family DEV_STATUS equal to the previous
 * pointing-family one (the mouse's 1 Hz repeat) is collapsed - a pad-family one never is.
 * Usage: test_tp_assign [scenario]
 */
#include "fake_x.h"
#include "usb_host.h"
#include "usb_cells.h"
#include "pads_iface.h"
#include "ptr_wrap.h"
#include "aminds/am_packet.h"
#include "aminds/am_input_bridge.h"
#include "aminds/am_pointing_model.h"
#include "am_keymap.h"
#include "am_hostmap.h"
#include "am_hid_descriptor.h"
#include "am_hid_mount.h"
#include "am_pad_report.h"
#include "am_pad_quirk.h"
#include "am_packetizer.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

#if !defined(AM_CORES_USB_PAD2) || !defined(AM_CORES_USB_PAD) || !defined(AM_CORES_USB_PTR) || !defined(AM_CORES_USB_KBD)
#error "T-ASSIGN is built with -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1 -DAM_CORES_USB_PAD=1 -DAM_CORES_USB_PAD2=1"
#endif

#define S usbh_state
#define P2 (S.ptr)
#define KB(i) (S.kb.kb[i])
#define PT(i) (S.ptr.pt[i])

static char tx[1u << 20];
static int g_checks, g_bad, g_scn_bad;
static const char *g_name = "";
static void chk(int ok, const char *fmt, ...)
{
    va_list ap;
    g_checks++;
    if (ok) return;
    g_bad++; g_scn_bad++;
    printf("  [FAIL] %s: ", g_name);
    va_start(ap, fmt); vprintf(fmt, ap); va_end(ap);
    printf("\n");
}
#define CHK(c, ...) chk((c) ? 1 : 0, __VA_ARGS__)

/* ---- core 0 (R0576 T-PADGLUE's) ---------------------------------------------------------------------------------------------------------------- */
static uint8_t wire_buf[1u << 16];
static size_t wire_n;
static am_input_bridge_t br;
static am_pointing_model_t pm;
static char dummy_chipset[8];
static int drain_on, drain_max;
static uint32_t fillers;
static void on_event(void *ctx, am_kbd_event_t ev) { (void)ctx; (void)ev; }
static void on_reset(void *ctx) { (void)ctx; }
static void on_host(void *ctx, uint8_t fn) { (void)ctx; (void)fn; }
static void on_pointing(void *ctx, am_pointing_event_t ev) { (void)ctx; (void)am_pointing_post(&pm, ev); }
/* T-E2E (test_tp_e2e.c INCLUDES this file, its main renamed, as R0574's test_ptr_wire.c includes R0573's test_usbk_wire.c) replaces core 0 by the REAL one: kbd_input.c's drain into
 * the real bridge, port, model and chipset. These five pointers are NULL here: T-ASSIGN's own core 0 below runs. */
static void (*core0_alt_start)(void);
static void (*core0_alt_drain)(uint32_t max);
static void (*core0_alt_prefill)(uint32_t free_target);
static void (*core0_alt_enter)(int which, uint32_t ws, uint32_t pi);
static void (*core0_alt_exit)(int which, uint32_t ws, uint32_t pi);
static void core0_start(void)
{
    if (core0_alt_start != NULL) { core0_alt_start(); return; }
    am_input_bridge_init(&br, on_event, on_reset, on_pointing, on_host, NULL);
    am_pointing_model_init(&pm);
    pm.chipset = (struct am_chipset *)(void *)dummy_chipset;
}
static void core0_drain(uint32_t max)
{
    usb_cells_t *c = fk_cells();
    uint32_t rd, wr, n, i;
    if (core0_alt_drain != NULL) { core0_alt_drain(max); return; }
    rd = __atomic_load_n(&c->kbr.rd, __ATOMIC_RELAXED); wr = __atomic_load_n(&c->kbw.wr, __ATOMIC_ACQUIRE); n = wr - rd;
    if (n > max) n = max;
    for (i = 0u; i < n; i++) {
        uint8_t b = c->kbw.data[(rd + i) & (USB_KBW_N - 1u)];
        if (wire_n < sizeof wire_buf) wire_buf[wire_n++] = b;
        am_input_bridge_byte(&br, b);
    }
    if (n != 0u) __atomic_store_n(&c->kbr.rd, rd + n, __ATOMIC_RELEASE);
}
static uint32_t room(void) { usb_cells_t *c = fk_cells(); return USB_KBW_N - (c->kbw.wr - c->kbr.rd); }
static void finish_drain(void) { while ((fk_cells()->kbw.wr - fk_cells()->kbr.rd) != 0u) core0_drain(16); }
static void put_filler(void)
{
    usb_cells_t *c = fk_cells();
    uint8_t f[AM_PKT_LEN];
    uint32_t wr = KB(KB_WR), i;
    am_pkt_encode(f, S.kb.pk.seq, AM_PKT_PTR_DX, 0u);                  /* a valid PTR_DX(0) with the packetizer's own SEQ: no gap, no change in the model */
    S.kb.pk.seq = (uint8_t)(S.kb.pk.seq + 1u);
    for (i = 0u; i < AM_PKT_LEN; i++) c->kbw.data[(wr + i) & (USB_KBW_N - 1u)] = f[i];
    KB(KB_WR) = wr + AM_PKT_LEN;
    __atomic_store_n(&c->kbw.wr, wr + AM_PKT_LEN, __ATOMIC_RELEASE);
    fillers++;
}
/* the ring's free bytes made EXACTLY free_target (R0576's prefill_to): whole filler frames, and core 0 reading where a whole frame would overshoot */
static void prefill_to(uint32_t free_target)
{
    if (core0_alt_prefill != NULL) { core0_alt_prefill(free_target); return; }
    while (room() > free_target && room() >= AM_PKT_LEN) put_filler();
    if (room() > free_target) {
        core0_drain(free_target + AM_PKT_LEN - room());
        put_filler();
    }
    if (room() < free_target) core0_drain(free_target - room());
}

static char *frames(char *out, size_t cap)
{
    size_t i, k = 0u;
    int last_pd = -1;
    out[0] = '\0';
    for (i = 0u; i + AM_PKT_LEN <= wire_n; i += AM_PKT_LEN) {
        const uint8_t *f = wire_buf + i;
        char one[16];
        if (!am_pkt_valid(f)) snprintf(one, sizeof one, "?? ");
        else if (f[2] == AM_PKT_SW_STATE) snprintf(one, sizeof one, "W%02X ", f[3]);
        else if (f[2] == AM_PKT_DEV_STATUS) {
            if ((f[3] & AM_PKT_DEV_SWITCH) == 0u) { if (last_pd == (int)f[3]) continue; last_pd = (int)f[3]; }
            snprintf(one, sizeof one, "D%02X ", f[3]);
        }
        else if (f[2] == AM_PKT_PTR_DX || f[2] == AM_PKT_PTR_DY || f[2] == AM_PKT_PTR_BTN) continue;
        else snprintf(one, sizeof one, "t%u:%02X ", f[2], f[3]);
        if (k + strlen(one) + 1u < cap) { memcpy(out + k, one, strlen(one) + 1u); k += strlen(one); }
    }
    if (k > 0u) out[k - 1u] = '\0';
    return out;
}
static void check_frames(const char *want)
{
    static char got[1u << 15];
    finish_drain();
    frames(got, sizeof got);
    CHK(strcmp(got, want) == 0, "frames\n      got:  %s\n      want: %s", got, want);
}

/* ---- the targets (TP-7.3, TP-7.4) and the invariants (TP-7.5), computed here ------------------------------------------------------------------ */
typedef struct { uint32_t m, n, t1, a2, t2; int d0, d1; } tgt_t;
static tgt_t targets(void)
{
    tgt_t t;
    int dev[8], nd = 0, i, j;
    uint32_t key[8], all = 0u;
    memset(&t, 0, sizeof t);
    t.d0 = t.d1 = -1;
    for (i = 0; i < NSLOTS; i++) {
        if (P2.ps[i].ord == 0u) continue;
        all |= P2.ps[i].sw;
        for (j = 0; j < nd; j++) if (dev[j] == (int)P2.ps[i].dev) break;
        if (j == nd) { dev[nd] = (int)P2.ps[i].dev; key[nd] = P2.ps[i].ord; nd++; }
        else if (P2.ps[i].ord < key[j]) key[j] = P2.ps[i].ord;
    }
    for (i = 0; i < nd; i++) {                                           /* the two least keys */
        if (t.d0 < 0 || key[i] < key[t.d0]) { t.d1 = t.d0; t.d0 = i; }
        else if (t.d1 < 0 || key[i] < key[t.d1]) t.d1 = i;
    }
    t.n = (uint32_t)nd;
    t.m = am_hid_mount_count(&P2.mmnt) != 0u ? 1u : 0u;
    if (t.m) { t.t1 = all; t.a2 = 0u; t.t2 = 0u; }
    else {
        uint32_t w0 = 0u, w1 = 0u;
        for (i = 0; i < NSLOTS; i++) {
            if (P2.ps[i].ord == 0u) continue;
            if (t.d0 >= 0 && (int)P2.ps[i].dev == dev[t.d0]) w0 |= P2.ps[i].sw;
            if (t.d1 >= 0 && (int)P2.ps[i].dev == dev[t.d1]) w1 |= P2.ps[i].sw;
        }
        t.t1 = w0; t.a2 = nd >= 2 ? 1u : 0u; t.t2 = t.a2 ? w1 : 0u;
    }
    t.d0 = t.d0 >= 0 ? dev[t.d0] : -1;
    t.d1 = t.d1 >= 0 ? dev[t.d1] : -1;
    return t;
}
static const char *WN[TPW_N] = { "init", "mount", "unmount", "report", "dead", "hold_poll/flush", "tick" };
static int inv_steps, inv_bad;
static void invariants(int which, uint32_t ws, uint32_t pi)
{
    tgt_t t = targets();
    int owed = P2.pd_sent != t.t1 || P2.p2_on != t.a2 || (t.a2 && P2.p2_sent != t.t2);
    inv_steps++;
    if ((owed || P2.p2_on == P2ON_UNKNOWN) && !P2.pd_dirty) {
        inv_bad++;
        CHK(0, "I-DIRTY at the exit of %s(%u, %u): sent %02x/T1 %02x, p2_on %u/A2 %u, p2_sent %02x/T2 %02x, pd_dirty 0", WN[which], ws, pi, P2.pd_sent, t.t1, P2.p2_on, t.a2,
            P2.p2_sent, t.t2);
    }
    if (t.m && P2.p2_on == 1u) {
        inv_bad++;
        CHK(0, "I-MOUSE at the exit of %s(%u, %u): a mouse is mounted and p2_on is 1", WN[which], ws, pi);
    }
    if (PX(PX_FLUSH) > PX(PX_DEFER)) {
        inv_bad++;
        CHK(0, "IPX5 at the exit of %s: px_flush %u > px_defer %u", WN[which], PX(PX_FLUSH), PX(PX_DEFER));
    }
}

/* the ring's level set EXACTLY at the entry of the next matching entry point (the room scenarios) */
enum { ANY = 0, PAD = 2, MOUSE = 1 };
static int arm_which = -1, arm_kind;
static uint32_t arm_level;
static void (*at_exit_fn)(int which, uint32_t ws, uint32_t pi);
static void enter(int which, uint32_t ws, uint32_t pi)
{
    if (which == arm_which && (arm_kind == ANY || S.s[ws].p[pi].pk == (uint8_t)arm_kind)) {
        arm_which = -1;
        prefill_to(arm_level);
    }
    if (core0_alt_enter != NULL) core0_alt_enter(which, ws, pi);
}
static void leave(int which, uint32_t ws, uint32_t pi)
{
    invariants(which, ws, pi);
    if (at_exit_fn != NULL) at_exit_fn(which, ws, pi);
    if (core0_alt_exit != NULL) core0_alt_exit(which, ws, pi);
}
static void arm(int which, int kind, uint32_t level) { arm_which = which; arm_kind = kind; arm_level = level; }

/* ---- the script (R0576's form) ---------------------------------------------------------------------------------------------------------------- */
enum { ST_REP, ST_UNPLUG, ST_FN, ST_WAIT, ST_DRAIN };
typedef struct { int t, kind, spec, ep; const uint8_t *rp; int len; int (*pred)(void); void (*fn)(void); } step_t;
static step_t *script;
static int script_n, script_i, ready_seen, want_pads, want_ndev;
static uint64_t t0, ready_ms;
static void (*per_step)(uint64_t);
static int npk2_up(void)
{
    uint32_t w, k; int n = 0;
    for (w = 0u; w < USBH_SLOTS; w++) for (k = 0u; k < USBH_PIPES; k++) {
        const usbh_pipe_t *p = &S.s[w].p[k];
        if (S.s[w].used && p->dci != 0u && p->pk == 2u && (p->armed || p->held)) n++;
    }
    return n;
}
static int ready(void) { return S.cur.kind == J_NONE && S.qn == 0u && npk2_up() >= want_pads && (int)S.ndev >= want_ndev; }
static void hook(uint64_t ms)
{
    if (drain_on) core0_drain(drain_max);
    if (per_step != NULL) per_step(ms);
    if (script == NULL) return;
    if (!ready_seen) {
        if (ready_ms != 0u ? ms < ready_ms : !ready()) return;
        ready_seen = 1;
        t0 = ms;
    }
    while (script_i < script_n) {
        step_t *s = &script[script_i];
        if (s->kind != ST_WAIT && ms < t0 + (uint64_t)s->t) break;
        switch (s->kind) {
        case ST_REP: fk_report(s->spec, s->ep, s->rp, s->len); break;
        case ST_UNPLUG: fk_unplug(s->spec); break;
        case ST_FN: s->fn(); break;
        case ST_DRAIN: drain_on = s->spec; break;
        case ST_WAIT: if (!s->pred()) return; t0 = ms; break;
        }
        script_i++;
    }
}
static void prestart(usb_cells_t *c)
{
    am_pad_map_t map;
    uint32_t i;
    am_keymap_build(c->kbt.keymap, AM_KEYMAP_ISO);
    am_hostmap_build(c->kbt.hostmap);
    c->kbt.form = (uint32_t)AM_KEYMAP_ISO;
    __atomic_store_n(&c->kbt.magic, USB_KBT_MAGIC, __ATOMIC_RELEASE);
    memset(&map, 0, sizeof map);
    c->ptt.state = am_hid_descriptor_walk(am_pad_quirk_cpro_desc, AM_PAD_QUIRK_CPRO_DESC_LEN, &map) ? 1u : 2u;
    c->ptt.vid = AM_PAD_QUIRK_CPRO_VID;
    c->ptt.pid = AM_PAD_QUIRK_CPRO_PID;
    c->ptt.maplen = (uint32_t)sizeof map;
    for (i = 0u; i < (uint32_t)sizeof map; i++) c->ptt.map[i] = ((const uint8_t *)&map)[i];
    __atomic_store_n(&c->ptt.magic, USB_PTT_MAGIC, __ATOMIC_RELEASE);
}
static void base(fu_scenario_t *s)
{
    memset(s, 0, sizeof *s);
    s->psic = 1; s->psi[0] = 0x01E00023u; s->psi[1] = 0u; s->next_dw = 8; s->ppc = 1; s->run_ms = 7000; s->ndev = 0;
    memset(fx, 0, sizeof fx);
}
static int add(fu_scenario_t *s, int kind, int port, int at_ms)
{
    int i = s->ndev++;
    s->dev[i] = (fu_devspec_t){ kind, 0, port, at_ms, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    return i;
}
static void xif(int dev, const uint8_t *d, int len, int mps)
{
    fx_if_t *f = &fx[dev].ifs[fx[dev].nif++];
    f->cls[0] = 3u; f->cls[1] = 0u; f->cls[2] = 0u; f->desc = d; f->len = len; f->mps = mps; f->rd_stall = 0; f->drop_at_rd = 0;
}
#define GPT 0x05, 0x01, 0x09, 0x39, 0x15, 0x00, 0x25, 0x07, 0x75, 0x04, 0x95, 0x01, 0x81, 0x42, 0x75, 0x04, 0x95, 0x01, 0x81, 0x01
#define BT2 0x05, 0x09, 0x19, 0x01, 0x29, 0x02, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x02, 0x81, 0x02, 0x75, 0x06, 0x95, 0x01, 0x81, 0x01
static const uint8_t GPD[] = { 0x05, 0x01, 0x09, 0x05, 0xA1, 0x01, GPT, BT2, 0xC0 };                      /* R0576's GPD: byte 0 the hat (8 centred), byte 1 the buttons */
static const uint8_t RECV1[] = {
    0x05,0x0c,0x09,0x01,0xa1,0x01,0x85,0x03,0x19,0x00,0x2a,0x3c,0x03,0x15,0x00,0x26,0x3c,0x03,0x95,0x01,0x75,0x10,0x81,0x00,0xc0,0x05,0x01,0x09,0x80,0xa1,0x01,0x85,0x02,0x05,0x01,0x19,0x81,
    0x29,0x83,0x15,0x00,0x25,0x01,0x95,0x03,0x75,0x01,0x81,0x02,0x95,0x01,0x75,0x05,0x81,0x01,0xc0,0x05,0x01,0x09,0x06,0xa1,0x01,0x85,0x01,0x05,0x07,0x15,0x00,0x25,0x01,0x19,0x00,0x29,0x77,
    0x95,0x78,0x75,0x01,0x81,0x02,0xc0,0x05,0x01,0x09,0x02,0xa1,0x01,0x85,0x06,0x09,0x01,0xa1,0x00,0x05,0x09,0x15,0x00,0x25,0x01,0x19,0x01,0x29,0x05,0x75,0x01,0x95,0x05,0x81,0x02,0x95,0x03,
    0x81,0x01,0x05,0x01,0x16,0x01,0x80,0x26,0xff,0x7f,0x09,0x30,0x09,0x31,0x75,0x10,0x95,0x02,0x81,0x06,0x15,0x81,0x25,0x7f,0x09,0x38,0x75,0x08,0x95,0x01,0x81,0x06,0x05,0x0c,0x0a,0x38,0x02,
    0x95,0x01,0x81,0x06,0xc0,0xc0,0x06,0xff,0xff,0x09,0x01,0xa1,0x01,0x85,0x05,0x09,0x01,0x15,0x00,0x26,0xff,0x00,0x75,0x08,0x95,0x03,0x81,0x02,0xc0 };   /* R0576's RECV1 (the receiver's if1) */
static const uint8_t RECV2[] = { 0x06,0xff,0xff,0x09,0x02,0xa1,0x01,0x09,0x02,0x15,0x80,0x25,0x7f,0x95,0x40,0x75,0x08,0xb1,0x02,0xc0 };
static const uint8_t G_N[] = { 0x08, 0x00 }, G_F[] = { 0x00, 0x00 }, G_R[] = { 0x02, 0x00 }, G_B[] = { 0x04, 0x00 }, G_L[] = { 0x06, 0x00 }, G_B1[] = { 0x08, 0x01 };
static const uint8_t RX[] = { 0x55, 0x66, 0x77, 0x00, 0x11, 0x22, 0x33, 0x44 };
#define VID_X 0x1209u
static int pad(fu_scenario_t *s, int port, int at_ms, uint16_t pid) { int i = add(s, DK_XPAD, port, at_ms); fx[i].vid = VID_X; fx[i].pid = pid; fx[i].nif = 0; xif(i, GPD, (int)sizeof GPD, 8); return i; }

static void run(fu_scenario_t *sc, step_t *st, int n)
{
    memset(wire_buf, 0, sizeof wire_buf); wire_n = 0u; fillers = 0u;
    core0_start();
    script = st; script_n = n; script_i = 0; ready_seen = 0; t0 = 0u;
    drain_on = 1; drain_max = 16;
    inv_steps = 0; inv_bad = 0;                                           /* the arm, set by the scenario before run(), is kept */
    tpw_enter = enter; tpw_exit = leave;
    fk_prestart = prestart;
    fk_hook = hook;
    fu_run(sc, tx, sizeof tx);
    tpw_enter = NULL; tpw_exit = NULL;
    CHK(inv_steps > 0, "no entry point was seen");
    CHK(script_i == script_n, "the script stopped at step %d of %d", script_i, script_n);
}
static int count(const char *s) { int n = 0; const char *p = tx; while ((p = strstr(p, s)) != NULL) { n++; p += strlen(s); } return n; }

#define REPB(t_, sp, ep_, arr) { (t_), ST_REP, (sp), (ep_), (arr), (int)sizeof(arr), NULL, NULL }
#define UNPLUG(t_, sp) { (t_), ST_UNPLUG, (sp), 0, NULL, 0, NULL, NULL }
#define FN(t_, f_) { (t_), ST_FN, 0, 0, NULL, 0, NULL, (f_) }
#define WAIT(p_) { 0, ST_WAIT, 0, 0, NULL, 0, (p_), NULL }
#define DRAIN(t_, on) { (t_), ST_DRAIN, (on), 0, NULL, 0, NULL, NULL }
#define NSTEP(a) ((int)(sizeof(a) / sizeof((a)[0])))

static int mouse_up(void) { return am_hid_mount_count(&P2.mmnt) != 0u; }
static int mouse_gone(void) { return am_hid_mount_count(&P2.mmnt) == 0u; }
static int pads0(void) { return am_hid_mount_count(&P2.pmnt) == 0u; }
static int pads1(void) { return am_hid_mount_count(&P2.pmnt) == 1u; }
static int pads2(void) { return am_hid_mount_count(&P2.pmnt) == 2u; }

/* the wire's identity IP1 (R0574 MJ-12.4) with R0578's three frame counters (TP-7.12) and the filler frames this test wrote itself */
static void ip1(void)
{
    uint32_t sum = KB(KB_FR) + PT(PT_FR) + PT(PT_FLOOR) + PT(PT_STAT) + PT(PT_MOUNT) + PT(PT_UNMOUNT) + PT(PD_CHG) + PT(PD_MOUNT) + PT(PD_UNMOUNT) + PT(PD_UNSUP)
                 + PX(PX_P2ON) + PX(PX_P2OFF) + PX(PX_P2SW) + fillers;
    CHK(KB(KB_WR) == 5u * sum, "IP1: kb_wr %u != 5 * %u (the frame counters, R0578's three included, and %u filler frames)", KB(KB_WR), sum, fillers);
}
/* IPX3 generalised (G3; a reader consequence: every reconcile call site may publish player 1's word) and IPX5 */
static void ipx(void)
{
    CHK(PT(PD_CHG) <= PT(PD_REP) + PX(PX_FLUSH) + PX(PX_MOUNT) + PX(PX_UNMOUNT) + PT(PT_MOUNT) + PT(PT_UNMOUNT), "IPX3': pd_chg %u > rep %u + flush %u + mount %u + unmount %u + pt %u/%u",
        PT(PD_CHG), PT(PD_REP), PX(PX_FLUSH), PX(PX_MOUNT), PX(PX_UNMOUNT), PT(PT_MOUNT), PT(PT_UNMOUNT));
    CHK(PX(PX_FLUSH) <= PX(PX_DEFER), "IPX5: flush %u defer %u", PX(PX_FLUSH), PX(PX_DEFER));
}
static void healthy(void)
{
    finish_drain();
    CHK(fk_cells()->kbw.wr == KB(KB_WR), "wr %u != kb_wr %u", fk_cells()->kbw.wr, KB(KB_WR));
    ip1();
    ipx();
    CHK(br.bad_frame == 0u && br.bad_sync == 0u && br.seq_gaps == 0u, "bridge bad_frame %u bad_sync %u seq_gaps %u", br.bad_frame, br.bad_sync, br.seq_gaps);
    CHK(PT(PD_DROP) == 0u && PT(PT_DROP) == 0u && PT(PD_LOST) == 0u, "pd_drop %u pt_drop %u pd_lost %u", PT(PD_DROP), PT(PT_DROP), PT(PD_LOST));
    CHK(fu_violations()[0] == '\0', "violations:\n%s", fu_violations());
}
static void state(uint32_t p2_on, uint32_t p2_sent, uint32_t dirty, const char *where)
{
    CHK(P2.p2_on == p2_on && P2.p2_sent == p2_sent && P2.pd_dirty == dirty, "%s: p2_on %u (want %u) p2_sent %02x (want %02x) pd_dirty %u (want %u)", where, P2.p2_on, p2_on, P2.p2_sent,
        p2_sent, P2.pd_dirty, dirty);
}
static void model(uint8_t sw, uint8_t sw2, uint8_t p2, const char *where)
{
    CHK(pm.sw == sw && pm.sw2 == sw2 && pm.p2 == p2, "%s: model sw %02x (want %02x) sw2 %02x (want %02x) p2 %u (want %u)", where, pm.sw, sw, pm.sw2, sw2, pm.p2, p2);
}
static int ws_of(int spec)                                                /* the worker slot of a scenario device (fu_devs[] is indexed like sc.dev[]) */
{
    uint32_t w;
    for (w = 0u; w < USBH_SLOTS; w++) if (S.s[w].used && S.s[w].parent != USBH_NONE8 && S.s[w].pport == (uint8_t)fu_sc->dev[spec].port) return (int)w;
    return -1;
}
static void arm_guard(void) { S.guard = 1u; }

/* ======================================================= the rows of section 9 ======================================================= */
static void row1(void)
{
    fu_scenario_t sc;
    base(&sc); want_pads = 0; want_ndev = 0; ready_ms = 3000u; sc.run_ms = 3500;
    run(&sc, NULL, 0); healthy();
    check_frames("");
    CHK(count("what=players") == 0, "no note: the all-zero tuple writes none (TP-7.10)");
}

/* row 2: the first pad, no mouse: DEV 0x03, its word; no player 2 */
static void row2(void)
{
    fu_scenario_t sc; int a;
    step_t st[] = { REPB(20, 0, 1, G_F) };
    base(&sc); a = pad(&sc, 3, 300, 1u); want_pads = 1; want_ndev = 1; (void)a;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 W01");
    state(0u, 0u, 0u, "row 2");
    model(0x01u, 0u, AM_PTR_P2_NONE, "row 2");
    CHK(count("what=players n=1 m=0 ") == 1 && count("what=players") == 1, "row 2: one note (n=1, m=0)");
}

/* rows 3 and M25: the second pad is player 2 AT ONCE (DEV 0x0B, no SW2 for a zero word); each pad's word reaches its own player; the order by MOUNT, not by hub route (A on port 3
 * mounts first, B on port 1 second: M9) */
static void row3(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 1, 1, G_R), REPB(40, 0, 1, G_F), REPB(60, 0, 1, G_N), REPB(80, 1, 1, G_B1) };
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); want_pads = 2; want_ndev = 2;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 D0B W48 W01 W00 W50");
    state(1u, 0x10u, 0u, "row 3");
    model(0x00u, 0x10u, AM_PTR_P2_OWNED, "row 3 (player 1's release leaves player 2's word: M25)");
    CHK(PX(PX_P2ON) == 1u && PX(PX_P2SW) == 2u && PT(PD_CHG) == 2u && PT(PD_MOUNT) == 1u, "row 3 counters: p2on %u p2sw %u pd_chg %u pd_mount %u (want 1 2 2 1)", PX(PX_P2ON), PX(PX_P2SW),
        PT(PD_CHG), PT(PD_MOUNT));
    {
        char want[96];
        snprintf(want, sizeof want, "what=players n=2 m=0 d0=%d d1=%d p2=1", ws_of(0) + 1, ws_of(1) + 1);
        CHK(count(want) == 1, "row 3: the note %s", want);
    }
}

/* row 4 (his D4 b, M11): a third pad contributes nothing */
static void row4(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 2, 1, G_L), REPB(40, 0, 1, G_F), REPB(60, 1, 1, G_R), REPB(80, 2, 1, G_B), REPB(100, 2, 1, G_B1) };
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); pad(&sc, 2, 2700, 3u); want_pads = 3; want_ndev = 3;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 D0B W01 W48");
    state(1u, 0x08u, 0u, "row 4");
    model(0x01u, 0x08u, AM_PTR_P2_OWNED, "row 4");
}

/* row 5 (CASE X): player 1 leaves with two pads: [0x0A, SW1 = W(D1)], one group */
static void row5(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), UNPLUG(200, 0) };
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); want_pads = 2; want_ndev = 2;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 D0B W01 W48 D0A W08");
    state(0u, 0u, 0u, "row 5");
    model(0x08u, 0u, AM_PTR_P2_RELEASE, "row 5");
}

/* row 6 (CASE Y, his answer "a: prende subito il posto"): player 1 leaves with three pads: [SW2 = W(D2), SW1 = W(D1)], SW2 FIRST; no 0x0A */
static void row6(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), REPB(60, 2, 1, G_L), UNPLUG(200, 0) };
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); pad(&sc, 2, 2700, 3u); want_pads = 3; want_ndev = 3;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 D0B W01 W48 W44 W08");
    state(1u, 0x04u, 0u, "row 6");
    model(0x08u, 0x04u, AM_PTR_P2_OWNED, "row 6");
}

/* row 7: player 2 leaves with two pads: 0x0A alone */
static void row7(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), UNPLUG(200, 1) };
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); want_pads = 2; want_ndev = 2;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 D0B W01 W48 D0A");
    state(0u, 0u, 0u, "row 7");
    model(0x01u, 0u, AM_PTR_P2_RELEASE, "row 7");
}

/* row 8: player 2 leaves with three pads: the third becomes player 2 at once, SW2 alone, no 0x0A */
static void row8(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), REPB(60, 2, 1, G_L), UNPLUG(200, 1) };
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); pad(&sc, 2, 2700, 3u); want_pads = 3; want_ndev = 3;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 D0B W01 W48 W44");
    state(1u, 0x04u, 0u, "row 8");
}

/* rows 9 and 10 (his D3 a; the counters by frame, TP-7.6 (f), M43): the mouse's mount group [0x01, 0x0A, SW ALL]; its unmount group [0x00, SW W(D0), 0x0B, SW2 W(D1)] */
static void row9_10(int unplug)
{
    fu_scenario_t sc; int m;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), WAIT(mouse_up), UNPLUG(400, 2), WAIT(mouse_gone) };
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); m = add(&sc, DK_MOUSE, 4, 4000); want_pads = 2; want_ndev = 2; (void)m;
    run(&sc, st, unplug ? NSTEP(st) : 3); healthy();
    if (!unplug) {
        check_frames("D03 D0B W01 W48 D01 D0A W09");
        state(0u, 0u, 0u, "row 9");
        model(0x09u, 0u, AM_PTR_P2_RELEASE, "row 9");
        CHK(PT(PT_MOUNT) == 1u && PX(PX_P2OFF) == 1u && PX(PX_P2ON) == 1u && PT(PD_CHG) == 2u && PX(PX_P2SW) == 1u, "row 9 counters: pt_mount %u p2off %u p2on %u pd_chg %u p2sw %u (want 1 1 1 2 1)",
            PT(PT_MOUNT), PX(PX_P2OFF), PX(PX_P2ON), PT(PD_CHG), PX(PX_P2SW));
    } else {
        check_frames("D03 D0B W01 W48 D01 D0A W09 D00 W01 D0B W48");
        state(1u, 0x08u, 0u, "row 10");
        model(0x01u, 0x08u, AM_PTR_P2_OWNED, "row 10");
        CHK(PT(PT_MOUNT) == 1u && PT(PT_UNMOUNT) == 1u && PX(PX_P2OFF) == 1u && PX(PX_P2ON) == 2u && PT(PD_CHG) == 3u && PX(PX_P2SW) == 2u,
            "row 10 counters: pt_mount %u pt_unmount %u p2off %u p2on %u pd_chg %u p2sw %u (want 1 1 1 2 3 2)", PT(PT_MOUNT), PT(PT_UNMOUNT), PX(PX_P2OFF), PX(PX_P2ON), PT(PD_CHG), PX(PX_P2SW));
    }
}
static void row9(void) { row9_10(0); }
static void row10(void) { row9_10(1); }

/* row 11 (M12): the mouse present, three pads: everything summed on port 1, never a player-2 frame */
static void row11(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 1, 1, G_F), REPB(40, 2, 1, G_R), REPB(60, 3, 1, G_L), REPB(80, 1, 1, G_N) };
    base(&sc); add(&sc, DK_MOUSE, 4, 300); pad(&sc, 3, 1500, 1u); pad(&sc, 1, 2700, 2u); pad(&sc, 2, 3900, 3u); want_pads = 3; want_ndev = 4;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D01 D03 W01 W09 W0D W0C");
    state(0u, 0u, 0u, "row 11");
    model(0x0Cu, 0u, AM_PTR_P2_NONE, "row 11");
    CHK(PX(PX_P2ON) == 0u && PX(PX_P2SW) == 0u, "row 11: no player-2 frame with the mouse (M12)");
}

/* row 12 (M13): the mouse and one pad: SW ALL = W(D0) */
static void row12(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 1, 1, G_F), REPB(40, 1, 1, G_B1) };
    base(&sc); add(&sc, DK_MOUSE, 4, 300); pad(&sc, 3, 1500, 1u); want_pads = 1; want_ndev = 2;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D01 D03 W01 W10");
}

/* row 13 (M10): the receiver (two notjoy interfaces) plugged between two pads and unplugged: nothing; the pad after it is player 2 */
static void row13(void)
{
    fu_scenario_t sc; int r;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 2, 1, G_R), REPB(60, 1, 1, RX), REPB(80, 1, 2, RX), UNPLUG(200, 1) };
    base(&sc); pad(&sc, 3, 300, 1u);
    r = add(&sc, DK_XPAD, 2, 1500); fx[r].vid = 0x3151u; fx[r].pid = 0x4011u; xif(r, RECV1, (int)sizeof RECV1, 16); xif(r, RECV2, (int)sizeof RECV2, 8);
    pad(&sc, 1, 2700, 2u); want_pads = 2; want_ndev = 3;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 D0B W01 W48");
    state(1u, 0x08u, 0u, "row 13");
    CHK(PX(PX_NOTJOY) == 2u && PX(PX_MOUNT) == 2u, "row 13: notjoy %u (2) px_mount %u (2)", PX(PX_NOTJOY), PX(PX_MOUNT));
}

/* row 14 (M9 by worker slot, M17): D0 unplugged and replugged with D1 present: D1 is player 1, the replugged pad player 2 (it ranks LAST; it takes back the LOWER worker slot) */
static void row14(void)
{
    fu_scenario_t sc; int a;
    int ws_a1, ws_b;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), UNPLUG(200, 0), WAIT(pads1), WAIT(pads2), REPB(200, 0, 1, G_L) };
    base(&sc); a = pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); sc.dev[a].reconnect_ms = 800; want_pads = 2; want_ndev = 2; sc.run_ms = 8000;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 D0B W01 W48 D0A W08 D0B W44");
    state(1u, 0x04u, 0u, "row 14");
    model(0x08u, 0x04u, AM_PTR_P2_OWNED, "row 14");
    ws_a1 = ws_of(0); ws_b = ws_of(1);
    CHK(ws_a1 >= 0 && ws_a1 < ws_b, "row 14: the replugged pad has the LOWER worker slot (%d < %d), so an order by slot would make it player 1", ws_a1, ws_b);
}

/* row 15: a device with two accepted interfaces is ONE player (TP-7.1) */
static void row15(void)
{
    fu_scenario_t sc; int a;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 0, 2, G_R), REPB(60, 1, 1, G_L), REPB(80, 0, 1, G_N) };
    base(&sc); a = pad(&sc, 3, 300, 1u); xif(a, GPD, (int)sizeof GPD, 8); pad(&sc, 1, 1500, 2u); want_pads = 3; want_ndev = 2;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 D0B W01 W09 W44 W08");
    state(1u, 0x04u, 0u, "row 15");
}

/* row 16 (M20): DEAD with two pads and player 2: one 0x02 and the 0x0A, the state cleared; and with the mouse (p2_on 0: no 0x0A) */
static void row16(int mouse)
{
    fu_scenario_t sc;
    static char f[4096];
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), FN(300, arm_guard) };
    step_t stm[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), WAIT(mouse_up), FN(300, arm_guard) };
    int i;
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); if (mouse) add(&sc, DK_MOUSE, 4, 4000); want_pads = 2; want_ndev = 2;
    if (mouse) run(&sc, stm, NSTEP(stm)); else run(&sc, st, NSTEP(st));
    finish_drain();
    frames(f, sizeof f);
    CHK(S.phase == USB_ST_DEAD, "not DEAD");
    CHK(strcmp(f, mouse ? "D03 D0B W01 W48 D01 D0A W09 D02 D00" : "D03 D0B W01 W48 D02 D0A") == 0, "row 16%s: frames at DEAD %s", mouse ? " (mouse)" : "", f);
    state(0u, 0u, 0u, "row 16");
    CHK(P2.pd_ord == 0u && P2.pl_m == 0u && P2.pl_on == 0u && P2.pl_d0 == 0u && P2.pl_d1 == 0u, "row 16: pd_ord %u, the note's tuple %u %u %u %u cleared", P2.pd_ord, P2.pl_m, P2.pl_on,
        P2.pl_d0, P2.pl_d1);
    for (i = 0; i < NSLOTS; i++) CHK(P2.ps[i].ord == 0u && P2.ps[i].dev == 0u, "row 16: slot %d ord %u dev %u", i, P2.ps[i].ord, P2.ps[i].dev);
    CHK(PX(PX_P2OFF) == (mouse ? 1u : 1u), "row 16: px_p2off %u", PX(PX_P2OFF));
    CHK(pm.p2 == AM_PTR_P2_RELEASE, "row 16: the model released player 2 (p2 %u)", pm.p2);
}
static void row16a(void) { row16(0); }
static void row16m(void) { row16(1); }

/* row 17 (M21): the ring without room at a reassignment (7 free bytes, [0x0A, SW1] needs 10): nothing staged, the flag set, the flush completes it */
static int seen_defer_state;
static void watch17(int which, uint32_t ws, uint32_t pi)
{
    (void)ws; (void)pi;
    if (which == TPW_UNMOUNT && P2.pd_dirty && P2.p2_on == 1u && PX(PX_DEFER) == 1u) seen_defer_state = 1;
}
static void row17(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), DRAIN(150, 0), UNPLUG(200, 0), DRAIN(600, 1) };
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); want_pads = 2; want_ndev = 2;
    seen_defer_state = 0; at_exit_fn = watch17;
    arm(TPW_UNMOUNT, PAD, 7u);
    run(&sc, st, NSTEP(st));
    at_exit_fn = NULL;
    check_frames("D03 D0B W01 W48 D0A W08");
    CHK(seen_defer_state, "row 17: at the unmount's exit the 0x0A and SW1 were owed (dirty, p2_on 1, px_defer 1)");
    state(0u, 0u, 0u, "row 17 after the flush");
    CHK(PX(PX_DEFER) == 1u && PX(PX_FLUSH) == 1u, "row 17: defer %u flush %u (1 1)", PX(PX_DEFER), PX(PX_FLUSH));
    model(0x08u, 0u, AM_PTR_P2_RELEASE, "row 17");
    ip1(); ipx();
}

/* row 17's dropped-0x01 sub-case (M49) and row 18 (the SEQ gap: BTN, SW, SW2 cleared; the owner survives): fewer than 5 free bytes at the mouse's mount: the publisher drops the 0x01,
 * the reconcile defers, core 3 marks p2_on UNKNOWN; the flush resends [0x0A, SW1 = ALL] (CASE X from UNKNOWN with A2 = 0) */
static int seen_unknown;
static uint8_t p2_at_gap;
static void watch_unknown(int which, uint32_t ws, uint32_t pi)
{
    (void)pi;
    if (which == TPW_MOUNT && S.s[ws].p[pi].pk == 1u) seen_unknown = P2.p2_on == P2ON_UNKNOWN && P2.p2_sent == P2SENT_UNKNOWN && P2.pd_dirty ? 1 : 2;
}
static void note_gap(void) { p2_at_gap = pm.p2; }
static void row17b(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), DRAIN(150, 0), WAIT(mouse_up), DRAIN(100, 1), FN(300, note_gap) };
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); add(&sc, DK_MOUSE, 4, 4000); want_pads = 2; want_ndev = 2;
    seen_unknown = 0; at_exit_fn = watch_unknown;
    arm(TPW_MOUNT, MOUSE, 3u);
    run(&sc, st, NSTEP(st));
    at_exit_fn = NULL;
    check_frames("D03 D0B W01 W48 D0A W09 D01");
    CHK(seen_unknown == 1, "row 17b: at the mouse mount's exit p2_on UNKNOWN, p2_sent 0xFF, dirty (seen %d)", seen_unknown);
    CHK(PT(PT_DROP) == 1u && PT(PT_MOUNT) == 0u, "row 17b: the 0x01 dropped (pt_drop %u pt_mount %u)", PT(PT_DROP), PT(PT_MOUNT));
    CHK(br.seq_gaps == 1u, "row 18: the dropped group's spent SEQ values raise one gap (%u)", br.seq_gaps);
    state(0u, 0u, 0u, "row 17b after the flush");
    CHK(PX(PX_P2OFF) == 1u && PX(PX_FLUSH) == 1u, "row 17b: p2off %u flush %u", PX(PX_P2OFF), PX(PX_FLUSH));
    model(0x09u, 0u, AM_PTR_P2_RELEASE, "row 17b (the gap cleared both words; the owner survived it; the flush's 0x0A released)");
    ip1(); ipx();
}

/* rows 22 and 22b (G2-2, R2-4; M28, M29, M46): the last pad's unmount settles player 2 */
static int seen22;
static void watch22(int which, uint32_t ws, uint32_t pi)
{
    (void)ws; (void)pi;
    if (which == TPW_UNMOUNT && am_hid_mount_count(&P2.pmnt) == 0u) seen22 = P2.p2_on == 1u && P2.pd_dirty ? 1 : (P2.p2_on == 0u ? 3 : 2);
    if (which == TPW_MOUNT && am_hid_mount_count(&P2.pmnt) == 1u && seen22 >= 1) seen22 = 10 + (P2.p2_on == 1u && P2.pd_dirty ? 1 : (P2.p2_on == 0u ? 3 : 2));
}
static void row22v(void)
{
    /* A's unplug deferred (7 free, [0x0A, SW1] needs 10); B's unplug with the drain still off: the 0x02 published (7 -> 2 free), the reconcile's 0x0A deferred: p2_on 1, dirty; the flush */
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), DRAIN(150, 0), UNPLUG(200, 0), UNPLUG(500, 1), WAIT(pads0), DRAIN(300, 1) };
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); want_pads = 2; want_ndev = 2;
    seen22 = 0; at_exit_fn = watch22;
    arm(TPW_UNMOUNT, PAD, 7u);
    run(&sc, st, NSTEP(st));
    at_exit_fn = NULL;
    check_frames("D03 D0B W01 W48 D02 D0A");
    CHK(seen22 == 1, "row 22: at the last pad's unmount exit the 0x0A was owed and flagged (%d)", seen22);
    CHK(PX(PX_FLUSH) == 1u && PX(PX_DEFER) == 2u, "row 22: flush %u defer %u (1 2: the kind-2 path cleared the flag and the reconcile set it again)", PX(PX_FLUSH), PX(PX_DEFER));
    state(0u, 0u, 0u, "row 22 at the end");
    model(0u, 0u, AM_PTR_P2_RELEASE, "row 22 at the end (the 0x0A delivered)");
    ip1(); ipx();
}
static void arm15_at_second(int which, uint32_t ws, uint32_t pi) { watch22(which, ws, pi); if (which == TPW_UNMOUNT && am_hid_mount_count(&P2.pmnt) == 1u) arm(TPW_UNMOUNT, PAD, 15u); }
static void arm_c(int which, uint32_t ws, uint32_t pi);
static uint32_t c_level;
static void arm_c(int which, uint32_t ws, uint32_t pi) { watch22(which, ws, pi); if (which == TPW_UNMOUNT && am_hid_mount_count(&P2.pmnt) == 0u) arm(TPW_MOUNT, PAD, c_level); }
static void row22(void) { row22v(); }
static void row22r(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), DRAIN(150, 0), UNPLUG(200, 0), UNPLUG(500, 1), WAIT(pads0), DRAIN(300, 1) };
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); want_pads = 2; want_ndev = 2;
    seen22 = 0; at_exit_fn = arm15_at_second;
    arm(TPW_UNMOUNT, PAD, 7u);
    run(&sc, st, NSTEP(st));
    at_exit_fn = NULL;
    check_frames("D03 D0B W01 W48 D02 D0A");
    CHK(seen22 == 3, "row 22 (room): the 0x0A at once after the 0x02 (%d)", seen22);
    CHK(PX(PX_FLUSH) == 0u && PX(PX_DEFER) == 1u && P2.pd_dirty == 0u, "row 22 (room): a deferral CLOSED WITHOUT A FLUSH: defer %u flush %u", PX(PX_DEFER), PX(PX_FLUSH));
    state(0u, 0u, 0u, "row 22 (room)");
    ip1(); ipx();
}
static void row22b(uint32_t level)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), DRAIN(150, 0), UNPLUG(200, 0), UNPLUG(500, 1), WAIT(pads0), WAIT(pads1), DRAIN(300, 1) };
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); pad(&sc, 2, 5200, 3u); want_pads = 2; want_ndev = 2; sc.run_ms = 9000;
    seen22 = 0; c_level = level; at_exit_fn = arm_c;
    arm(TPW_UNMOUNT, PAD, 7u);
    run(&sc, st, NSTEP(st));
    at_exit_fn = NULL;
    check_frames("D03 D0B W01 W48 D02 D03 D0A");
    CHK(seen22 == (level >= 10u ? 13 : 11), "row 22b (%u free): at the new first pad's mount exit %d (13: [0x03, 0x0A] at once; 11: [0x03], the 0x0A owed and flagged)", level, seen22);
    CHK(PT(PD_MOUNT) == 2u && PX(PX_P2OFF) == 1u, "row 22b: pd_mount %u (the 0x03 alone) p2off %u", PT(PD_MOUNT), PX(PX_P2OFF));
    CHK(PX(PX_FLUSH) == (level >= 10u ? 0u : 1u), "row 22b (%u free): flush %u", level, PX(PX_FLUSH));
    state(0u, 0u, 0u, "row 22b at the end");
    model(0u, 0u, AM_PTR_P2_RELEASE, "row 22b at the end");
    ip1(); ipx();
}
static void row22b10(void) { row22b(10u); }
static void row22b7(void) { row22b(7u); }

/* row 23 (G2-1, M26): player 2 held across three stat periods with no mouse: the tick stages nothing */
static void row23(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 1, 1, G_R), FN(3500, NULL) };
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); want_pads = 2; want_ndev = 2; sc.run_ms = 7500;
    st[1].kind = ST_WAIT; st[1].pred = pads2;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 D0B W48");
    CHK(PT(PT_STAT) == 0u && PT(PT_FLOOR) == 0u, "row 23: the mouse's timed duties never ran (stat %u floor %u)", PT(PT_STAT), PT(PT_FLOOR));
    model(0u, 0x08u, AM_PTR_P2_OWNED, "row 23");
}

/* row 24: the third pad unplugged: nothing */
static void row24(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), REPB(60, 2, 1, G_L), UNPLUG(200, 2) };
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); pad(&sc, 2, 2700, 3u); want_pads = 3; want_ndev = 3;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 D0B W01 W48");
    state(1u, 0x08u, 0u, "row 24");
}

/* row 25a (R2-1; M47, M48) and its variants: the mouse's mount leaves the 0x0A owed (7 free bytes) and the mouse leaves again before the flush */
static uint32_t unmount_level;
static void watch25(int which, uint32_t ws, uint32_t pi)
{
    watch_unknown(which, ws, pi);
    if (which == TPW_MOUNT && S.s[ws].p[pi].pk == 1u && unmount_level != 0u) arm(TPW_UNMOUNT, MOUSE, unmount_level);
}
static void row25(int b_word, uint32_t ulevel, int stays)
{
    fu_scenario_t sc;
    step_t st_r[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), DRAIN(150, 0), WAIT(mouse_up), UNPLUG(100, 2), WAIT(mouse_gone), DRAIN(300, 1) };
    step_t st_0[] = { REPB(20, 0, 1, G_F), DRAIN(150, 0), WAIT(mouse_up), UNPLUG(100, 2), WAIT(mouse_gone), DRAIN(300, 1) };
    step_t st_s[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), DRAIN(150, 0), WAIT(mouse_up), DRAIN(100, 1) };
    char want[128];
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); add(&sc, DK_MOUSE, 4, 4000); want_pads = 2; want_ndev = 2;
    seen_unknown = 0; unmount_level = stays ? 0u : ulevel; at_exit_fn = watch25;
    arm(TPW_MOUNT, MOUSE, 7u);
    if (stays) run(&sc, st_s, NSTEP(st_s));
    else if (b_word) run(&sc, st_r, NSTEP(st_r));
    else run(&sc, st_0, NSTEP(st_0));
    at_exit_fn = NULL;
    CHK(seen_unknown == 1, "row 25: at the mouse mount's exit: p2_on P2ON_UNKNOWN, p2_sent P2SENT_UNKNOWN, dirty (I-MOUSE; seen %d)", seen_unknown);
    if (stays) {
        check_frames("D03 D0B W01 W48 D01 D0A W09");
        state(0u, 0u, 0u, "row 25a, the mouse stays");
        model(0x09u, 0u, AM_PTR_P2_RELEASE, "row 25a, the mouse stays");
    } else {
        snprintf(want, sizeof want, "D03 D0B W01 %sD01 D00 D0B W4%c", b_word ? "W48 " : "", b_word ? '8' : '0');
        check_frames(want);
        state(1u, b_word ? 0x08u : 0u, 0u, "row 25a at the end");
        model(0x01u, b_word ? 0x08u : 0u, AM_PTR_P2_OWNED, "row 25a at the end (the model re-owned port 0 for D1)");
        CHK(PX(PX_DEFER) == 1u && PX(PX_FLUSH) == (ulevel >= 15u ? 0u : 1u), "row 25a (%u free at the unmount): defer %u (once per episode) flush %u", ulevel, PX(PX_DEFER), PX(PX_FLUSH));
    }
    ip1(); ipx();
}
static void row25a(void) { row25(1, 15u, 0); }
static void row25a_flush(void) { row25(1, 7u, 0); }
static void row25a_zero(void) { row25(0, 15u, 0); }
static void row25a_stays(void) { row25(1, 0u, 1); }

/* G2-6 (iv), M38: the reconcile's room boundary at the mouse's mount, AM_PKT_LEN x (staged + n) - 1 = 14 (the mouse's frame published, the reassignment deferred) and 15 (whole) */
static void room_boundary(uint32_t level)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), DRAIN(150, 0), WAIT(mouse_up), DRAIN(100, 1) };
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); add(&sc, DK_MOUSE, 4, 4000); want_pads = 2; want_ndev = 2;
    seen_unknown = 0; unmount_level = 0u; at_exit_fn = watch_unknown;
    arm(TPW_MOUNT, MOUSE, level);
    run(&sc, st, NSTEP(st));
    at_exit_fn = NULL;
    check_frames("D03 D0B W01 W48 D01 D0A W09");
    CHK(seen_unknown == (level >= 15u ? 2 : 1), "room %u: at the mouse mount's exit %s", level, level >= 15u ? "the group was whole (p2_on 0)" : "the reassignment deferred (UNKNOWN)");
    CHK(PT(PT_MOUNT) == 1u && PT(PT_DROP) == 0u, "room %u: the mouse's frame published (pt_mount %u pt_drop %u: M38 drops the whole group)", level, PT(PT_MOUNT), PT(PT_DROP));
    CHK(PX(PX_FLUSH) == (level >= 15u ? 0u : 1u), "room %u: flush %u", level, PX(PX_FLUSH));
    ip1(); ipx();
}
static void room14(void) { room_boundary(14u); }
static void room15(void) { room_boundary(15u); }

/* R3-3, M50: THE COUNTING SCENARIO: a deferral with free bytes in [5, need) for many flush calls (each re-defers: px_defer +1 ONCE, px_flush +0), then room (px_flush +1); IPX5 at every
 * step (the exit hook) */
static int flush_calls_while_dirty, count_bad;
static void watch_count(int which, uint32_t ws, uint32_t pi)
{
    (void)ws; (void)pi;
    if (which == TPW_FLUSH && P2.pd_dirty) {
        flush_calls_while_dirty++;
        if (PX(PX_DEFER) != 1u || PX(PX_FLUSH) != 0u) count_bad++;
    }
}
static void counting(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, G_F), REPB(40, 1, 1, G_R), DRAIN(150, 0), UNPLUG(200, 0), DRAIN(700, 1) };
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); want_pads = 2; want_ndev = 2;
    flush_calls_while_dirty = 0; count_bad = 0; at_exit_fn = watch_count;
    arm(TPW_UNMOUNT, PAD, 7u);
    run(&sc, st, NSTEP(st));
    at_exit_fn = NULL;
    check_frames("D03 D0B W01 W48 D0A W08");
    CHK(flush_calls_while_dirty >= 50, "the counting scenario re-deferred at %d flush calls (want many)", flush_calls_while_dirty);
    CHK(count_bad == 0, "the counting scenario: %d re-deferring flush calls moved px_defer or px_flush (M50)", count_bad);
    CHK(PX(PX_DEFER) == 1u && PX(PX_FLUSH) == 1u, "the counting scenario: defer %u flush %u (1 1)", PX(PX_DEFER), PX(PX_FLUSH));
}

/* the NOTE's trigger includes M (G2-13): one pad, the mouse unplugged and replugged: a note each, nothing sent, no px_p2* */
static void note_m(void)
{
    fu_scenario_t sc; int m;
    step_t st[] = { REPB(20, 0, 1, G_F), WAIT(mouse_up), UNPLUG(200, 1), WAIT(mouse_gone), WAIT(mouse_up) };
    base(&sc); pad(&sc, 3, 300, 1u); m = add(&sc, DK_MOUSE, 4, 3000); sc.dev[m].reconnect_ms = 600; want_pads = 1; want_ndev = 1;
    run(&sc, st, NSTEP(st)); healthy();
    check_frames("D03 W01 D01 D00 D01");
    CHK(count("what=players") == 4 && count("what=players n=1 m=1 ") == 2 && count("what=players n=1 m=0 ") == 2, "the notes: %d (want 4: m=0, m=1, m=0, m=1)", count("what=players"));
    CHK(PX(PX_P2ON) == 0u && PX(PX_P2OFF) == 0u && PX(PX_P2SW) == 0u, "no px_p2* moved");
}

/* the status line's px token carries the three new words (the printer through the fake's own transcript is the reader's test; here the snapshot) */
static void snapshot(void)
{
    fu_scenario_t sc; int i, ok = 1;
    step_t st[] = { REPB(20, 1, 1, G_R), FN(1500, NULL) };
    usb_cells_t *c = fk_cells();
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); want_pads = 2; want_ndev = 2;
    st[1].kind = ST_WAIT; st[1].pred = pads2;
    run(&sc, st, NSTEP(st)); healthy();
    for (i = 0; i < (int)USB_PX_N; i++) if (c->stat.px[i] != PX(i) && i != PX_DTMAX) ok = 0;
    CHK(USB_PX_N == 19u && ok && c->stat.px[PX_P2ON] == 1u && c->stat.px[PX_P2SW] == 1u, "stat.px[19] equals the live words (p2on %u p2sw %u)", c->stat.px[PX_P2ON], c->stat.px[PX_P2SW]);
}

typedef struct { const char *name; void (*fn)(void); } scn_t;
static const scn_t SCN[] = {
    { "row1", row1 }, { "row2", row2 }, { "row3", row3 }, { "row4", row4 }, { "row5", row5 }, { "row6", row6 }, { "row7", row7 }, { "row8", row8 }, { "row9", row9 }, { "row10", row10 },
    { "row11", row11 }, { "row12", row12 }, { "row13", row13 }, { "row14", row14 }, { "row15", row15 }, { "row16", row16a }, { "row16_mouse", row16m }, { "row17", row17 },
    { "row17b_row18", row17b }, { "row22", row22 }, { "row22_room", row22r }, { "row22b_10", row22b10 }, { "row22b_7", row22b7 }, { "row23", row23 }, { "row24", row24 },
    { "row25a", row25a }, { "row25a_flush", row25a_flush }, { "row25a_zero", row25a_zero }, { "row25a_stays", row25a_stays }, { "room14", room14 }, { "room15", room15 },
    { "counting", counting }, { "note_m", note_m }, { "snapshot", snapshot },
    { NULL, NULL } };

int main(int argc, char **argv)
{
    int i, fails = 0, total = 0;
    const char *only = argc > 1 ? argv[1] : NULL;
    for (i = 0; SCN[i].name != NULL; i++) {
        if (only != NULL && strcmp(only, SCN[i].name) != 0) continue;
        g_name = SCN[i].name; g_scn_bad = 0; per_step = NULL; ready_ms = 0u; want_pads = 0; want_ndev = 0; at_exit_fn = NULL; arm_which = -1;
        total++;
        SCN[i].fn();
        if (getenv("TP_TX") != NULL) { static char fb[65536]; printf("---- %s ----\n%s\n---- frames: %s\n", SCN[i].name, tx, frames(fb, sizeof fb)); }
        printf("%s %s (%d steps checked)\n", g_scn_bad == 0 ? "[PASS]" : "[FAIL]", SCN[i].name, inv_steps);
        if (g_scn_bad != 0) fails++;
    }
    printf("T-ASSIGN: %d of %d scenarios passed, %d of %d checks held\n", total - fails, total, g_checks - g_bad, g_checks);
    return fails == 0 && total > 0 ? 0 : 1;
}
