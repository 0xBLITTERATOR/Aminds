/*
 * test_usbp_glue.c - R0574 Gate 3, T-PTR (spec revision 3, MJ-13.1 T-PTR, MJ-16.4 FP1-FP35, section 21 N-3 RATIFIED 2026-11-29): the mouse and joystick glue (usb_ptr.c) and the enumeration
 * steps, the unmount paths and the shared publisher that call it, built -DUSBH_HOST_FAKE=1 -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1 against R0568's fake xHCI as R0573 EXTENDED it
 * (fake_xhc_p.c, fake_hub_p.c, fake_dev_p.c, fake_p.h: COPIES of R0573's fake_*_k.* with the additions named in fake_p.h and in each file; R0573's and R0568's files are untouched):
 *   - a LS boot mouse behind the TT (DK_MOUSE: mps 4, bInterval 10, S2b #16-#17) and an 8-byte variant (DK_MOUSE8) and a two-interface one (DK_MOUSE2): SCRIPTED reports (the device NAKs, keeping
 *     its report, until a TD is armed); SET_PROTOCOL answered OK, STALL, Transaction Error or not at all (kreq_mouse + kreq_*);
 *   - the Competition Pro (DK_PRO: 0079:181C, mps 64, bInterval 8, a 123-byte report descriptor, scripted 9-byte reports) that leaves the bus at the report-descriptor request and returns as
 *     0738:2217 (pro_variant_d + reconnect_ms; descriptor 49 bytes) and one that does not;
 *   - the receiver DK_RECV (3151:4011; if1 177 bytes mps 16, if2 20 bytes mps 8) and DK_GEN3 (one 3/0/0 interface of gen_rdlen bytes): the other class 3/0/0 interfaces and the dump of MJ-9.
 * Core 0's side is a drain into am_input_bridge (16 bytes a step, R0573 KB-10.2) whose pointing sink posts into the REAL pointing model (src/machine/am_pointing_model.c): a detach clears
 * the device state, a gap clears button and switch (MJ-6.9, MJ-7.10). Core 0 can be NOT LIVE until a scripted instant (T-PTR-PRE: nothing is read before kbd_input_init, R0573 N-8; the
 * drain body is that of kbd_input_poll's wire body: ldar wr, at most 16 bytes, stlr rd), and the bridge and the model are initialised AT that instant.
 * Expected frames are written by hand from the units' rules (am_mouse_report.c, am_pad_report.c, MJ-7.8's vectors); the glue is what is under test.
 * Frame tokens: S<arg> STATUS, M<hex> MAKE, B<hex> BREAK, R RESET, H<hex> HOST, X<hex> PTR_DX, Y<hex> PTR_DY, T<hex> PTR_BTN, W<hex> SW_STATE, D<hex> DEV_STATUS.
 * COLLAPSED text (core_frames): a T token equal to the previous T and a D token equal to the previous D of the same device family (mouse: arg bit 1 clear; pad: set) are dropped: they are the
 * mouse's floor (every 8 ms) and repeat (every second), counted by their own counters; a state change is always kept.
 * Usage: test_usbp_glue [scenario]      exit 0 when every scenario passes.
 */
#include "fake_p.h"
#include "usb_host.h"
#include "usb_cells.h"
#include "usbp_iface.h"
#include "aminds/am_packet.h"
#include "aminds/am_input_bridge.h"
#include "aminds/am_pointing_model.h"
#include "am_keymap.h"
#include "am_hostmap.h"
#include "am_hid_report.h"
#include "am_kbd_state.h"
#include "am_packetizer.h"
#include "am_mouse_report.h"
#include "am_hid_descriptor.h"
#include "am_pad_quirk.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

#if !defined(AM_CORES_USB_PTR) || !defined(AM_CORES_USB_KBD)
#error "T-PTR is built with -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1"
#endif

#define S usbh_state
#define KB(i) (S.kb.kb[i])

void (*usbp_seam)(int where);                 /* the seam of usbp_iface.h */
static int seam_calls;

static char tx[1u << 20];
static int g_checks, g_bad;
static const char *g_name = "";
static int g_scn_bad;

static void chk(int ok, const char *fmt, ...)
{
    va_list ap;

    g_checks++;
    if (ok) {
        return;
    }
    g_bad++;
    g_scn_bad++;
    printf("  [FAIL] %s: ", g_name);
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
}
#define CHK(c, ...) chk((c) ? 1 : 0, __VA_ARGS__)

/* ---- core 0's side ------------------------------------------------------------------------------------------------------------------ */
static uint8_t wire_buf[1u << 16];
static size_t wire_n;
static am_input_bridge_t br;
static am_pointing_model_t pm;
static char dummy_chipset[8];
typedef struct { int kind; uint8_t code; } ev_t;
static ev_t evs[8192];
static int nev, nreset, nhost, npev;
static int drain_on, drain_max;
static int core0_live;                        /* 0 until live_ms (T-PTR-PRE): nothing is read, the bridge and the model are not initialised */
static uint64_t live_ms;                      /* 0: live from the start */

static void on_event(void *ctx, am_kbd_event_t ev) { (void)ctx; if (nev < 8192) { evs[nev].kind = (int)ev.kind; evs[nev].code = ev.code; nev++; } }
static void on_reset(void *ctx) { (void)ctx; nreset++; }
static void on_host(void *ctx, uint8_t fn) { (void)ctx; if (fn == AM_PKT_HOST_MENU) nhost++; }
static void on_pointing(void *ctx, am_pointing_event_t ev) { (void)ctx; npev++; (void)am_pointing_post(&pm, ev); }

static void core0_start(void)
{
    memset(evs, 0, sizeof evs); nev = 0; nreset = 0; nhost = 0; npev = 0;
    am_input_bridge_init(&br, on_event, on_reset, on_pointing, on_host, NULL);
    am_pointing_model_init(&pm);
    pm.chipset = (struct am_chipset *)(void *)dummy_chipset;      /* am_pointing_post posts only with a bound chipset; nothing here presents */
    core0_live = 1;
}

/* kbd_input_poll's wire body (R0573 KB-10.2): ldar wr, a plain load of rd, at most 16 bytes into the bridge, one stlr of rd */
static void core0_drain(uint32_t max)
{
    usb_cells_t *c = fk_cells();
    uint32_t rd, wr, n, i;

    if (!core0_live) {
        return;
    }
    rd = __atomic_load_n(&c->kbr.rd, __ATOMIC_RELAXED);
    wr = __atomic_load_n(&c->kbw.wr, __ATOMIC_ACQUIRE);
    n = wr - rd;
    if (n > max) {
        n = max;
    }
    for (i = 0u; i < n; i++) {
        uint8_t b = c->kbw.data[(rd + i) & (USB_KBW_N - 1u)];
        if (wire_n < sizeof wire_buf) {
            wire_buf[wire_n++] = b;
        }
        am_input_bridge_byte(&br, b);
    }
    if (n != 0u) {
        __atomic_store_n(&c->kbr.rd, rd + n, __ATOMIC_RELEASE);
    }
}

static uint32_t room(void)
{
    usb_cells_t *c = fk_cells();
    return USB_KBW_N - (c->kbw.wr - c->kbr.rd);
}

static void tok(char *one, size_t cap, const uint8_t *f)
{
    if (!am_pkt_valid(f)) snprintf(one, cap, "?? ");
    else if (f[2] == AM_PKT_STATUS) snprintf(one, cap, "S%u ", f[3]);
    else if (f[2] == AM_PKT_MAKE) snprintf(one, cap, "M%02X ", f[3]);
    else if (f[2] == AM_PKT_BREAK) snprintf(one, cap, "B%02X ", f[3]);
    else if (f[2] == AM_PKT_RESET) snprintf(one, cap, "R ");
    else if (f[2] == AM_PKT_HOST) snprintf(one, cap, "H%02X ", f[3]);
    else if (f[2] == AM_PKT_PTR_DX) snprintf(one, cap, "X%02X ", f[3]);
    else if (f[2] == AM_PKT_PTR_DY) snprintf(one, cap, "Y%02X ", f[3]);
    else if (f[2] == AM_PKT_PTR_BTN) snprintf(one, cap, "T%02X ", f[3]);
    else if (f[2] == AM_PKT_SW_STATE) snprintf(one, cap, "W%02X ", f[3]);
    else if (f[2] == AM_PKT_DEV_STATUS) snprintf(one, cap, "D%02X ", f[3]);
    else snprintf(one, cap, "t%u ", f[2]);
}

/* the frames of buf[0..n) as text; collapse: see the header */
static char *frames_of(const uint8_t *buf, size_t n, int collapse, char *out, size_t cap)
{
    size_t i, k = 0u;
    int last_t = -1, last_d[2] = { -1, -1 };

    out[0] = '\0';
    for (i = 0u; i + AM_PKT_LEN <= n; i += AM_PKT_LEN) {
        const uint8_t *f = buf + i;
        char one[16];
        if (collapse && am_pkt_valid(f)) {
            if (f[2] == AM_PKT_PTR_BTN) { if (last_t == (int)f[3]) continue; last_t = (int)f[3]; }
            if (f[2] == AM_PKT_DEV_STATUS) { int fam = (f[3] & 2u) ? 1 : 0; if (last_d[fam] == (int)f[3]) continue; last_d[fam] = (int)f[3]; }
        }
        tok(one, sizeof one, f);
        if (k + strlen(one) + 1u < cap) { memcpy(out + k, one, strlen(one) + 1u); k += strlen(one); }
    }
    if (k > 0u) out[k - 1u] = '\0';
    return out;
}
static char *frames(char *out, size_t cap) { return frames_of(wire_buf, wire_n, 0, out, cap); }
static char *core_frames(char *out, size_t cap) { return frames_of(wire_buf, wire_n, 1, out, cap); }

/* the ring's own bytes from the producer's position `from` up to wr (for scenarios in which core 0 reads nothing) */
static char *ring_frames(uint32_t from, char *out, size_t cap)
{
    usb_cells_t *c = fk_cells();
    uint8_t b[1024];
    uint32_t i, n = c->kbw.wr - from;

    if (n > sizeof b) n = (uint32_t)sizeof b;
    for (i = 0u; i < n; i++) b[i] = c->kbw.data[(from + i) & (USB_KBW_N - 1u)];
    return frames_of(b, n, 0, out, cap);
}

static void check_core(const char *want)
{
    static char got[1u << 15];
    core_frames(got, sizeof got);
    CHK(wire_n % AM_PKT_LEN == 0u, "wire holds %zu bytes (not whole frames)", wire_n);
    CHK(strcmp(got, want) == 0, "frames (collapsed)\n      got:  %s\n      want: %s", got, want);
}
static int ntok(const char *haystack, const char *t) { int n = 0; const char *p = haystack; size_t l = strlen(t); while ((p = strstr(p, t)) != NULL) { if ((p == haystack || p[-1] == ' ') && (p[l] == ' ' || p[l] == 0)) n++; p += l; } return n; }

/* ---- the script ---------------------------------------------------------------------------------------------------------------------- */
enum { ST_REP, ST_UNPLUG, ST_FN, ST_WAIT, ST_DRAIN };
typedef struct {
    int t;                       /* ms after the previous wait (or after ready); WAIT steps ignore it */
    int kind;
    int spec, ep;                /* ST_REP: the spec device (index in sc.dev), its endpoint 1..3; ST_UNPLUG: spec; ST_DRAIN: spec = 0 off, 1 on */
    const uint8_t *rp;           /* ST_REP: the report */
    int len;
    int (*pred)(void);
    void (*fn)(void);
} step_t;

static step_t *script;
static int script_n, script_i, ready_seen;
static uint64_t t0, ready_ms;    /* ready_ms > 0: ready at that machine time instead of by the mount predicate */
static void (*per_step)(uint64_t);
static int need_kbd, need_mouse, need_pad;

static usbh_pipe_t *pipe_where(int kbd, int pk)
{
    uint32_t w, k;

    for (w = 0u; w < USBH_SLOTS; w++) {
        for (k = 0u; k < USBH_PIPES; k++) {
            if (S.s[w].used && S.s[w].p[k].dci != 0u && (kbd ? S.s[w].p[k].kbd == 1u : (pk != 0 && S.s[w].p[k].pk == pk))) {
                return &S.s[w].p[k];
            }
        }
    }
    return NULL;
}
static usbh_pipe_t *mpipe(void) { return pipe_where(0, 1); }
static usbh_pipe_t *ppipe(void) { return pipe_where(0, 2); }
static usbh_pipe_t *kpipe(void) { return pipe_where(1, 0); }
static int up(const usbh_pipe_t *p) { return p != NULL && (p->armed || p->held); }

static int all_ready(void)
{
    if (S.cur.kind != J_NONE || S.qn != 0u) return 0;
    if (need_kbd && !up(kpipe())) return 0;
    if (need_mouse && !up(mpipe())) return 0;
    if (need_pad && !up(ppipe())) return 0;
    return need_kbd || need_mouse || need_pad;
}

static void hook(uint64_t ms)
{
    if (!core0_live && live_ms != 0u && ms >= live_ms) {
        core0_start();
    }
    if (core0_live && drain_on) {
        core0_drain(drain_max);
    }
    if (per_step != NULL) {
        per_step(ms);
    }
    if (script == NULL) {
        return;
    }
    if (!ready_seen) {
        if (ready_ms != 0u ? ms < ready_ms : !all_ready()) {
            return;
        }
        ready_seen = 1;
        t0 = ms;
    }
    while (script_i < script_n) {
        step_t *s = &script[script_i];
        if (s->kind != ST_WAIT && ms < t0 + (uint64_t)s->t) {
            break;
        }
        switch (s->kind) {
        case ST_REP: fk_report(s->spec, s->ep, s->rp, s->len); break;
        case ST_UNPLUG: fk_unplug(s->spec); break;
        case ST_FN: s->fn(); break;
        case ST_DRAIN: drain_on = s->spec; break;
        case ST_WAIT:
            if (!s->pred()) {
                return;
            }
            t0 = ms;
            break;
        }
        script_i++;
    }
}

/* ---- core 0's tables (R0573 KB-10.1 and MJ-10.1), written before ctl.start by the fake's prestart ------------------------------------------ */
static int ptt_mode;                          /* 0 good; 1 absent (never written); 2 wrong magic; 3 wrong maplen; 4 state 2 (the walk failed) */
enum { PTT_GOOD = 0, PTT_ABSENT, PTT_BADMAGIC, PTT_BADLEN, PTT_STATE2 };

static void prestart(usb_cells_t *c)
{
    uint8_t *p = (uint8_t *)c + PTT_OFF;
    am_pad_map_t map;
    uint32_t v, i, state = 1u, maplen = (uint32_t)sizeof map;

    am_keymap_build(c->kbt.keymap, AM_KEYMAP_ISO);
    am_hostmap_build(c->kbt.hostmap);
    c->kbt.form = (uint32_t)AM_KEYMAP_ISO;
    __atomic_store_n(&c->kbt.magic, USB_KBT_MAGIC, __ATOMIC_RELEASE);
    if (ptt_mode == PTT_ABSENT) {
        return;
    }
    memset(&map, 0, sizeof map);
    if (!am_hid_descriptor_walk(am_pad_quirk_cpro_desc, AM_PAD_QUIRK_CPRO_DESC_LEN, &map)) {
        state = 2u;
    }
    if (ptt_mode == PTT_STATE2) {
        state = 2u;
    }
    if (ptt_mode == PTT_BADLEN) {
        maplen += 4u;
    }
    v = state; memcpy(p + 4, &v, 4);
    { uint16_t h = AM_PAD_QUIRK_CPRO_VID; memcpy(p + 8, &h, 2); h = AM_PAD_QUIRK_CPRO_PID; memcpy(p + 10, &h, 2); }
    v = maplen; memcpy(p + 12, &v, 4);
    for (i = 0u; i < (uint32_t)sizeof map && i < 64u; i++) {
        p[16 + i] = ((const uint8_t *)&map)[i];
    }
    v = ptt_mode == PTT_BADMAGIC ? 0x50545432u : PTT_MAGIC;
    __atomic_store_n((uint32_t *)(void *)p, v, __ATOMIC_RELEASE);
}

/* ---- scenario plumbing ---------------------------------------------------------------------------------------------------------------- */
static void base(fu_scenario_t *s)
{
    memset(s, 0, sizeof *s);
    s->psic = 1;
    s->psi[0] = 0x01E00023u;
    s->psi[1] = 0x00000000u;
    s->next_dw = 8;
    s->ppc = 1;
    s->run_ms = 4000;
    s->ndev = 0;
}
static int add(fu_scenario_t *s, int kind, int port, int at_ms)
{
    int i = s->ndev++;
    s->dev[i] = (fu_devspec_t){ kind, 0, port, at_ms, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    return i;
}

static void run(fu_scenario_t *sc, step_t *st, int n)
{
    int i;

    memset(wire_buf, 0, sizeof wire_buf); wire_n = 0u;
    need_kbd = need_mouse = need_pad = 0;
    for (i = 0; i < sc->ndev; i++) {
        int k = sc->dev[i].kind;
        if (k == DK_KBD || k == DK_KBD2 || k == DK_KBD3) need_kbd = 1;
        if (k == DK_MOUSE || k == DK_MOUSE8 || k == DK_MOUSE2) need_mouse = 1;
        if (k == DK_PRO) need_pad = 1;
    }
    core0_live = 0;
    if (live_ms == 0u) {
        core0_start();
    }
    script = st; script_n = n; script_i = 0; ready_seen = 0; t0 = 0u;
    drain_on = 1; drain_max = 16;
    seam_calls = 0;
    fk_prestart = prestart;
    fk_hook = hook;
    fu_run(sc, tx, sizeof tx);
}

static void finish_drain(void) { if (core0_live) while (((fk_cells()->kbw.wr - fk_cells()->kbr.rd) != 0u)) core0_drain(16); }
static int has(const char *s) { return strstr(tx, s) != NULL; }
static int count(const char *s) { int n = 0; const char *p = tx; while ((p = strstr(p, s)) != NULL) { n++; p += strlen(s); } return n; }

#define REPB(t_, sp, ep_, arr) { (t_), ST_REP, (sp), (ep_), (arr), (int)sizeof(arr), NULL, NULL }
#define REPN(t_, sp, ep_, arr, l) { (t_), ST_REP, (sp), (ep_), (arr), (l), NULL, NULL }
#define UNPLUG(t_, sp) { (t_), ST_UNPLUG, (sp), 0, NULL, 0, NULL, NULL }
#define FN(t_, f_) { (t_), ST_FN, 0, 0, NULL, 0, NULL, (f_) }
#define WAIT(p_) { 0, ST_WAIT, 0, 0, NULL, 0, (p_), NULL }
#define DRAIN(t_, on) { (t_), ST_DRAIN, (on), 0, NULL, 0, NULL, NULL }
#define NSTEP(a) ((int)(sizeof(a) / sizeof((a)[0])))

static void check_trbs(const fk_req_t *q, uint32_t s0, uint32_t s1, uint32_t s3, uint32_t ss3)
{
    CHK(q->trb[0][0] == s0, "Setup dw0 0x%08X want 0x%08X", q->trb[0][0], s0);
    CHK(q->trb[0][1] == s1, "Setup dw1 0x%08X want 0x%08X", q->trb[0][1], s1);
    CHK(q->trb[0][2] == 8u, "Setup dw2 0x%08X want 8", q->trb[0][2]);
    CHK((q->trb[0][3] & ~1u) == s3, "Setup dw3 0x%08X want 0x%08X|cyc", q->trb[0][3], s3);
    CHK(q->trb[2][0] == 0u && q->trb[2][1] == 0u && q->trb[2][2] == 0u, "Status dw0-2 not zero");
    CHK((q->trb[2][3] & ~1u) == ss3, "Status dw3 0x%08X want 0x%08X|cyc", q->trb[2][3], ss3);
}
#define RQ_IDLE 0x0Au
#define RQ_PROT 0x0Bu
#define RQ_REPT 0x09u
/* class requests (bmRequestType 0x21) by device kind, from the fake's log of ANY kind */
static int nclass_of(int kind, uint32_t rq)
{
    int i, k = 0;
    for (i = 0; i < fk_nclass(); i++) if (fk_class_kind(i) == kind && (rq == 0u || fk_class(i)->rq == rq)) k++;
    return k;
}
static int nclass_kinds(int kind) { return nclass_of(kind, 0u); }

static void no_violations(void) { CHK(fu_violations()[0] == '\0', "violations:\n%s", fu_violations()); }

/* the end-of-run identities of the wire (MJ-12.4 IP1 over the live counters, I2/I5 of R0573): not for scenarios that wrote filler frames */
static void ip1_live(void)
{
    uint32_t sum = KB(KB_FR) + PT(TP_FR) + PT(TP_FLOOR) + PT(TP_STAT) + PT(TP_MOUNT) + PT(TP_UNMOUNT) + PT(TD_CHG) + PT(TD_MOUNT) + PT(TD_UNMOUNT) + PT(TD_UNSUP);
    CHK(KB(KB_WR) == 5u * sum, "IP1: kb_wr %u != 5 * (kb_fr %u + pt_fr %u + floor %u + stat %u + mnt %u + unmnt %u + pd_chg %u + pd_mnt %u + pd_unmnt %u + unsup %u)", KB(KB_WR), KB(KB_FR),
        PT(TP_FR), PT(TP_FLOOR), PT(TP_STAT), PT(TP_MOUNT), PT(TP_UNMOUNT), PT(TD_CHG), PT(TD_MOUNT), PT(TD_UNMOUNT), PT(TD_UNSUP));
}
static void wire_checks_x(int ip1)
{
    usb_cells_t *c = fk_cells();

    finish_drain();
    CHK(c->kbw.wr == KB(KB_WR), "wr %u != the producer's own copy kb_wr %u", c->kbw.wr, KB(KB_WR));
    if (ip1) ip1_live();
    if (core0_live) {
        CHK(wire_n == c->kbw.wr || live_ms != 0u, "drained %zu bytes, wr %u", wire_n, c->kbw.wr);
        CHK(br.bad_frame == 0u && br.bad_sync == 0u, "bad_frame %u bad_sync %u", br.bad_frame, br.bad_sync);
    }
}
static void wire_checks(void) { wire_checks_x(1); }
static void clean_wire(void)       /* the standard healthy-run row of IP4 */
{
    CHK(KB(KB_DROP) == 0u && PT(TP_DROP) == 0u && PT(TD_DROP) == 0u && PT(TP_LOST) == 0u && br.seq_gaps == 0u,
        "IP4: kb_drop %u pt_drop %u pd_drop %u pt_lost %u seq_gaps %u", KB(KB_DROP), PT(TP_DROP), PT(TD_DROP), PT(TP_LOST), br.seq_gaps);
}

/* filler frames for the room scenarios (MJ-8.5): valid PTR_DX(0) frames with the packetizer's own SEQ values, so that the bridge sees no gap and the model no change.
 * They are counted by no counter: those scenarios call wire_checks_x(0). Core 3 is not running while the harness's hook runs (single-threaded fake). */
static void prefill_to(uint32_t free_target)
{
    usb_cells_t *c = fk_cells();

    while (room() > free_target && room() >= 5u + 2u) {
        uint8_t f[AM_PKT_LEN];
        uint32_t wr = KB(KB_WR), i;
        am_pkt_encode(f, S.kb.pk.seq, AM_PKT_PTR_DX, 0u);
        S.kb.pk.seq = (uint8_t)(S.kb.pk.seq + 1u);
        for (i = 0u; i < AM_PKT_LEN; i++) c->kbw.data[(wr + i) & (USB_KBW_N - 1u)] = f[i];
        KB(KB_WR) = wr + AM_PKT_LEN;
        __atomic_store_n(&c->kbw.wr, wr + AM_PKT_LEN, __ATOMIC_RELEASE);
    }
}

typedef struct { const char *name, *rows; void (*fn)(void); } scn_t;

#include "usbp_scn_a.inc"
#include "usbp_scn_b.inc"

int main(int argc, char **argv)
{
    int i, fails = 0, total = 0;
    const char *only = argc > 1 ? argv[1] : NULL;

    build_scn();
    for (i = 0; SCN[i].name != NULL; i++) {
        if (only != NULL && strcmp(only, SCN[i].name) != 0) {
            continue;
        }
        g_name = SCN[i].name;
        g_scn_bad = 0;
        per_step = NULL; ready_ms = 0u; ptt_mode = PTT_GOOD; live_ms = 0u; usbp_seam = NULL;
        total++;
        SCN[i].fn();
        no_violations();
        if (getenv("USBP_TX") != NULL) { printf("---- transcript of %s ----\n%s\n---- frames: ", g_name, tx); { static char fb[65536]; printf("%s\n", frames(fb, sizeof fb)); } }   /* debugging aid */
        if (g_scn_bad == 0) {
            printf("[PASS] %s (%s)\n", SCN[i].name, SCN[i].rows);
        } else {
            printf("[FAIL] %s (%s): %d checks failed\n", SCN[i].name, SCN[i].rows, g_scn_bad);
            fails++;
        }
    }
    printf("T-PTR: %d of %d scenarios passed, %d of %d checks held\n", total - fails, total, g_checks - g_bad, g_checks);
    return fails == 0 && total > 0 ? 0 : 1;
}
