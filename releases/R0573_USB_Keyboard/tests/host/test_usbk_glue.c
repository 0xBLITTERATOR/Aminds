/*
 * test_usbk_glue.c - R0573 Gate 3, T-KBD (spec revision 5, KB-14.1 "T-KBD", KB-17.4): the keyboard glue (usb_kbd.c) and the enumeration steps, the
 * LED job and the removal paths that call it, built -DUSBH_HOST_FAKE=1 -DAM_CORES_USB_KBD=1, against R0568's fake xHCI EXTENDED (fake_xhc_k.c,
 * fake_hub_k.c, fake_dev_k.c, fake_k.h: copies, R0568's originals untouched) with a boot keyboard device model:
 *   - scripted 8-byte boot reports (the device NAKs, keeping its report, until a TD is armed);
 *   - per-request answers for SET_IDLE, SET_PROTOCOL and SET_REPORT: success, STALL, Transaction Error, timeout, slow (kreq_* of the scenario);
 *   - the OUT data stage in the fake's control model (immediate data, the Setup TRT, IDT and DIR checked), TRBs read from the NON-COHERENT DRAM;
 *   - the TT model's Clear_TT_Buffer log with bit 15 asserted against the direction of the failed stage, written down from USB 2.0 Table 11-18.
 * Frames are read back by draining the wire into am_input_bridge (core 0's drain, 16 bytes per step as KB-10.2) and by decoding the 5-byte frames.
 * Each scenario asserts its own rows (the F-rows of KB-17.4 named in the headings) and the fake's violation list is empty.
 * Usage: test_usbk_glue [scenario]      exit 0 when every scenario passes.
 */
#include "fake_k.h"
#include "usb_host.h"
#include "usb_cells.h"
#include "aminds/am_packet.h"
#include "aminds/am_input_bridge.h"
#include "am_keymap.h"
#include "am_hostmap.h"
#include "am_hid_report.h"
#include "am_kbd_state.h"
#include "am_packetizer.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

#ifndef AM_CORES_USB_KBD
#error "T-KBD is built with -DAM_CORES_USB_KBD=1"
#endif

#define S usbh_state
#define KB(i) (S.kb.kb[i])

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

/* ---- core 0's side: the drain into am_input_bridge, 16 bytes a step (KB-10.2) ------------------------------------------------------ */
static uint8_t wire_buf[1u << 16];
static size_t wire_n;
static am_input_bridge_t br;
typedef struct { int kind; uint8_t code; } ev_t;
static ev_t evs[8192];
static int nev, nreset, nhost;
static int drain_on, drain_max;

static void on_event(void *ctx, am_kbd_event_t ev) { (void)ctx; if (nev < 8192) { evs[nev].kind = (int)ev.kind; evs[nev].code = ev.code; nev++; } }
static void on_reset(void *ctx) { (void)ctx; nreset++; }
static void on_host(void *ctx, uint8_t fn) { (void)ctx; if (fn == AM_PKT_HOST_MENU) nhost++; }

static void core0_drain(uint32_t max)
{
    usb_cells_t *c = fk_cells();
    uint32_t rd = __atomic_load_n(&c->kbr.rd, __ATOMIC_RELAXED), wr = __atomic_load_n(&c->kbw.wr, __ATOMIC_ACQUIRE), n = wr - rd, i;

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
    __atomic_store_n(&c->kbr.rd, rd + n, __ATOMIC_RELEASE);
}

static uint32_t room(void)
{
    usb_cells_t *c = fk_cells();
    return USB_KBW_N - (c->kbw.wr - c->kbr.rd);
}

/* the frames drained so far as text: S1 S0 (STATUS), Mxx (MAKE), Bxx (BREAK), R (RESET), H10 (HOST) */
static char *frames(char *out, size_t cap)
{
    size_t i, n = 0u;

    out[0] = '\0';
    for (i = 0u; i + AM_PKT_LEN <= wire_n; i += AM_PKT_LEN) {
        const uint8_t *f = wire_buf + i;
        char one[16];
        if (!am_pkt_valid(f)) {
            snprintf(one, sizeof one, "?%zu ", i);
        } else if (f[2] == AM_PKT_STATUS) {
            snprintf(one, sizeof one, "S%u ", f[3]);
        } else if (f[2] == AM_PKT_MAKE) {
            snprintf(one, sizeof one, "M%02X ", f[3]);
        } else if (f[2] == AM_PKT_BREAK) {
            snprintf(one, sizeof one, "B%02X ", f[3]);
        } else if (f[2] == AM_PKT_RESET) {
            snprintf(one, sizeof one, "R ");
        } else if (f[2] == AM_PKT_HOST) {
            snprintf(one, sizeof one, "H%02X ", f[3]);
        } else {
            snprintf(one, sizeof one, "t%u ", f[2]);
        }
        if (n + strlen(one) + 1u < cap) {
            memcpy(out + n, one, strlen(one) + 1u);
            n += strlen(one);
        }
    }
    if (n > 0u) {
        out[n - 1u] = '\0';        /* the trailing blank */
    }
    return out;
}

static void check_frames(const char *want)
{
    static char got[1u << 15];

    frames(got, sizeof got);
    CHK(wire_n % AM_PKT_LEN == 0u, "wire holds %zu bytes (not whole frames)", wire_n);
    CHK(strcmp(got, want) == 0, "frames\n      got:  %s\n      want: %s", got, want);
}

/* ---- the oracle: the same units fed the same reports on a private instance, for the long sequences --------------------------------------- */
typedef struct { char s[1u << 15]; size_t n; am_kbd_mcu_t mcu; am_hid_report_t rep; am_packetizer_t pk; uint8_t keymap[256], hostmap[256]; am_hid_host_sink_t hs; uint8_t fr[5]; int nb; } oracle_t;

static void or_tx(void *ctx, uint8_t b)
{
    oracle_t *o = ctx;
    o->fr[o->nb++] = b;
    if (o->nb == 5) {
        char one[16];
        o->nb = 0;
        if (o->fr[2] == AM_PKT_STATUS) snprintf(one, sizeof one, "S%u ", o->fr[3]);
        else if (o->fr[2] == AM_PKT_MAKE) snprintf(one, sizeof one, "M%02X ", o->fr[3]);
        else if (o->fr[2] == AM_PKT_BREAK) snprintf(one, sizeof one, "B%02X ", o->fr[3]);
        else if (o->fr[2] == AM_PKT_RESET) snprintf(one, sizeof one, "R ");
        else snprintf(one, sizeof one, "H%02X ", o->fr[3]);
        memcpy(o->s + o->n, one, strlen(one) + 1u);
        o->n += strlen(one);
    }
}
static void or_emit(void *ctx, am_kbd_out_t out) { oracle_t *o = ctx; am_packetizer_send(&o->pk, out); }
static void or_key(void *ctx, uint8_t code, bool down) { oracle_t *o = ctx; am_kbd_mcu_key(&o->mcu, code, down); }
static void or_host(void *ctx, uint8_t fn, bool down) { oracle_t *o = ctx; am_kbd_mcu_host(&o->mcu, fn, down); }

static void or_init(oracle_t *o)
{
    memset(o, 0, sizeof *o);
    am_keymap_build(o->keymap, AM_KEYMAP_ISO);
    am_hostmap_build(o->hostmap);
    am_hid_report_init(&o->rep);
    am_packetizer_init(&o->pk, or_tx, o);
    am_kbd_mcu_init(&o->mcu, or_emit, o);
    o->hs.map = o->hostmap; o->hs.on_host = or_host; o->hs.ctx = o;
}
static void or_attach(oracle_t *o) { am_kbd_mcu_attached(&o->mcu); }
static void or_report(oracle_t *o, const uint8_t *r) { am_hid_report_feed(&o->rep, r, 8, o->keymap, or_key, o, &o->hs); }
static void or_strip(oracle_t *o) { if (o->n > 0u && o->s[o->n - 1u] == ' ') o->s[--o->n] = '\0'; }

/* ---- the script: reports, unplugs and functions at times relative to "the keyboard is mounted, armed and its LED job done" ------------------ */
enum { ST_REP, ST_UNPLUG, ST_FN, ST_WAIT, ST_DRAIN };
typedef struct {
    int t;                       /* ms after the previous wait (or after ready) */
    int kind;
    int spec, ep;                /* ST_REP: the spec device, its endpoint (1 = interface 0, 2 = interface 1); ST_UNPLUG: spec; ST_DRAIN: spec = 0 off, 1 on */
    uint8_t rep[8];
    int len;
    int (*pred)(void);           /* ST_WAIT */
    void (*fn)(void);            /* ST_FN */
} step_t;

static step_t *script;
static int script_n, script_i, ready_seen;
static uint64_t t0;
static void (*per_step)(uint64_t);
static int ready_mode;           /* 0: ready when mounted, armed and the LED job done; 1: when mounted and armed (the mount's LED request may be in flight) */

static int kbd_ready(void)
{
    uint32_t w, k;

    if (KB(KB_MOUNT) < 1u || (ready_mode == 0 && (S.cur.kind != J_NONE || S.qn != 0u))) {
        return 0;
    }
    for (w = 0u; w < USBH_SLOTS; w++) {
        for (k = 0u; k < USBH_PIPES; k++) {
            if (S.s[w].used && S.s[w].p[k].kbd && (S.s[w].p[k].armed || S.s[w].p[k].held)) {
                return 1;
            }
        }
    }
    return 0;
}

static void hook(uint64_t ms)
{
    if (drain_on) {
        core0_drain(drain_max);
    }
    if (per_step != NULL) {
        per_step(ms);
    }
    if (script == NULL) {
        return;
    }
    if (!ready_seen) {
        if (!kbd_ready()) {
            return;
        }
        ready_seen = 1;
        t0 = ms;
    }
    while (script_i < script_n) {
        step_t *s = &script[script_i];
        if (ms < t0 + (uint64_t)s->t) {
            break;
        }
        switch (s->kind) {
        case ST_REP: fk_report(s->spec, s->ep, s->rep, s->len); break;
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

static void prestart_default(usb_cells_t *c)
{
    am_keymap_build(c->kbt.keymap, AM_KEYMAP_ISO);
    am_hostmap_build(c->kbt.hostmap);
    c->kbt.form = (uint32_t)AM_KEYMAP_ISO;
    __atomic_store_n(&c->kbt.magic, USB_KBT_MAGIC, __ATOMIC_RELEASE);
}

static uint32_t magic_override;
static int magic_use;
static void prestart_magic(usb_cells_t *c)
{
    prestart_default(c);
    if (magic_use) {
        __atomic_store_n(&c->kbt.magic, magic_override, __ATOMIC_RELEASE);
    }
}

static void base(fu_scenario_t *s)
{
    memset(s, 0, sizeof *s);
    s->psic = 1;
    s->psi[0] = 0x01E00023u;
    s->psi[1] = 0x00000000u;
    s->next_dw = 8;
    s->ppc = 1;
    s->run_ms = 4000;
    s->ndev = 1;
    s->dev[0] = (fu_devspec_t){ DK_KBD, 0, 1, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
}

static void run(fu_scenario_t *sc, step_t *st, int n)
{
    memset(wire_buf, 0, sizeof wire_buf); wire_n = 0u;
    memset(evs, 0, sizeof evs); nev = 0; nreset = 0; nhost = 0;
    am_input_bridge_init(&br, on_event, on_reset, NULL, on_host, NULL);
    script = st; script_n = n; script_i = 0; ready_seen = 0; t0 = 0u;
    drain_on = 1; drain_max = 16;
    fk_prestart = prestart_magic;
    fk_hook = hook;
    fu_run(sc, tx, sizeof tx);
}

static void finish_drain(void) { while (((fk_cells()->kbw.wr - fk_cells()->kbr.rd) != 0u)) core0_drain(16); }

/* transcript helpers */
static int has(const char *s) { return strstr(tx, s) != NULL; }
static int count(const char *s) { int n = 0; const char *p = tx; while ((p = strstr(p, s)) != NULL) { n++; p += strlen(s); } return n; }

/* a keyboard slot and its pipe, for the checks */
static usbh_slot_t *kslot(void)
{
    uint32_t w;
    for (w = 0u; w < USBH_SLOTS; w++) {
        if (S.s[w].used && !S.s[w].is_hub && S.s[w].p[0].dci != 0u) {
            return &S.s[w];
        }
    }
    return NULL;
}

#define REP(t_, sp, ep_, m, a, b, c, d, e, f) { (t_), ST_REP, (sp), (ep_), { (m), 0, (a), (b), (c), (d), (e), (f) }, 8, NULL, NULL }
#define REPL(t_, sp, ep_, l, m, a, b, c, d, e, f) { (t_), ST_REP, (sp), (ep_), { (m), 0, (a), (b), (c), (d), (e), (f) }, (l), NULL, NULL }
#define UNPLUG(t_, sp) { (t_), ST_UNPLUG, (sp), 0, { 0 }, 0, NULL, NULL }
#define FN(t_, f_) { (t_), ST_FN, 0, 0, { 0 }, 0, NULL, (f_) }
#define WAIT(p_) { 0, ST_WAIT, 0, 0, { 0 }, 0, (p_), NULL }
#define DRAIN(t_, on) { (t_), ST_DRAIN, (on), 0, { 0 }, 0, NULL, NULL }
#define NSTEP(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* the literals of KB-7.7, typed here (the cycle bit masked: the ring's cycle is the ring's business) */
static void check_trbs(const fk_req_t *q, uint32_t s0, uint32_t s1, uint32_t s3, int has_data, uint32_t d0, uint32_t d3, uint32_t ss3)
{
    CHK(q->trb[0][0] == s0, "Setup dw0 0x%08X want 0x%08X", q->trb[0][0], s0);
    CHK(q->trb[0][1] == s1, "Setup dw1 0x%08X want 0x%08X", q->trb[0][1], s1);
    CHK(q->trb[0][2] == 8u, "Setup dw2 0x%08X want 8", q->trb[0][2]);
    CHK((q->trb[0][3] & ~1u) == s3, "Setup dw3 0x%08X want 0x%08X|cyc", q->trb[0][3], s3);
    if (has_data) {
        CHK(q->trb[1][0] == d0, "Data dw0 0x%08X want 0x%08X", q->trb[1][0], d0);
        CHK(q->trb[1][1] == 0u, "Data dw1 0x%08X want 0", q->trb[1][1]);
        CHK(q->trb[1][2] == 1u, "Data dw2 0x%08X want 1", q->trb[1][2]);
        CHK((q->trb[1][3] & ~1u) == d3, "Data dw3 0x%08X want 0x%08X|cyc", q->trb[1][3], d3);
    }
    CHK(q->trb[2][0] == 0u && q->trb[2][1] == 0u && q->trb[2][2] == 0u, "Status dw0-2 not zero");
    CHK((q->trb[2][3] & ~1u) == ss3, "Status dw3 0x%08X want 0x%08X|cyc", q->trb[2][3], ss3);
}

/* the requests of one kind, in order */
static const fk_req_t *nth(uint32_t rq, int n)
{
    int i, k = 0;
    for (i = 0; i < fk_nreq(); i++) {
        if (fk_req(i)->rq == rq) {
            if (k++ == n) {
                return fk_req(i);
            }
        }
    }
    return NULL;
}
static int nreqs(uint32_t rq) { int i, k = 0; for (i = 0; i < fk_nreq(); i++) if (fk_req(i)->rq == rq) k++; return k; }
#define RQ_IDLE 0x0Au
#define RQ_PROT 0x0Bu
#define RQ_REPT 0x09u

static void no_violations(void) { CHK(fu_violations()[0] == '\0', "violations:\n%s", fu_violations()); }

#include "test_usbk_scn.inc"

int main(int argc, char **argv)
{
    int i, fails = 0, total = 0;
    const char *only = argc > 1 ? argv[1] : NULL;

    for (i = 0; SCN[i].name != NULL; i++) {
        if (only != NULL && strcmp(only, SCN[i].name) != 0) {
            continue;
        }
        g_name = SCN[i].name;
        g_scn_bad = 0;
        per_step = NULL; ready_mode = 0; magic_use = 0;
        total++;
        SCN[i].fn();
        no_violations();
        if (g_scn_bad == 0) {
            printf("[PASS] %s (%s)\n", SCN[i].name, SCN[i].rows);
        } else {
            printf("[FAIL] %s (%s): %d checks failed\n", SCN[i].name, SCN[i].rows, g_scn_bad);
            fails++;
        }
    }
    printf("T-KBD: %d of %d scenarios passed, %d of %d checks held\n", total - fails, total, g_checks - g_bad, g_checks);
    return fails == 0 && total > 0 ? 0 : 1;
}
