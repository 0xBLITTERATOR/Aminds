/*
 * usb_boot.c - R0568 (ADR-0090 D3.1, D13.7, D14; RATIFIED by Francesco 2026-11-23, "a: ratifico (Recommended)"; Amendment A1 RATIFIED
 * 2026-11-24; spec revision 5, 6.1, 6.12, 7): CORE 0's part of the USB host. Model in force: Opus 5.5. Built only with AMINDS_USB_HOST,
 * -fno-lto (spec 2).
 *   usb_boot_run (B0-B9): pcie_rpi4's bring-up exactly as R0567 performs it at its revision 5 (S0 reads SW_INIT_1 ALONE; the bridge's
 *     release guarded by its readback; the root complex read only after it, A1.7 I-1 / R-USBP-RCRESET), the VL805's identity, the
 *     notify (THE NOTIFY-SENT FLAG set before the first usb0_prop, A1.1; cmd= read after it, A1.2), the device's Command register
 *     written 0 BEFORE BAR0 is sized (A1.2; 89A1.11 (a.2)), BAR0 placed, memory space and bus master on, ctl filled, start = 1 - or,
 *     on any FAIL, the configuration half of ADR-0089 D8.4 once the notify was sent (why=start2) and start = 2. Core 0 NEVER reads the
 *     xHCI's memory space (XB).
 *   usb0_status_field (inside the status line, from ks_on_status): " usb: ..." under the stat seqlock, and the triggers of CORE 0's
 *     DISABLE latched (6.12: DEAD, start 2 after the notify, a latched core-3 fault, a stalled poll counter). It prints no whole line.
 *   usb0_after_status (just after the status line's newline, from guest.c; spec 3.3 (e), his G3-F1 "a: subito dopo la riga di stato
 *     (Recommended)"): the lost line, CORE 0's DISABLE ("> D disable" flushed before the Command write; pending while the link is
 *     down), then the log drain of 7.3 (at most 512 bytes and 16 records, only with 1,024 bytes of UART room to spare).
 *   usb0_format_rec (static): the record lines of 7.2 (revision 6, ADR-0090 A2 RATIFIED 2026-11-25: ifx and epst, the hid record's cc,
 *     the notes ifmax, mpsmax, cconn, rings C and D) - also the host tests' formatter: by his G3-F3 "a: i test includono usb_boot.c
 *     (Recommended)" the tests #include this file (the formatter alone under USB0_FMT_ONLY), so nothing here is public for them.
 * Printing and time go through R0567's seam (usb_probe_hw.h: usbp_hw_puts, usbp_hw_flush, usbp_hw_now, usbp_hw_freq), the hardware
 * through pcie_rpi4's functions and usb0_prop only (T-STRUCT-U (b)).
 * The CPU-milestone documentation conventions do not apply (no 68000 instruction, CCR, fallible-operation count, A7 aliasing or PC
 * advancement is added: R0568 touches no machine state).
 */
#include "usb_boot.h"
#include "usb_cells.h"

#include <stdint.h>
#ifdef AM_CORES_USB_PAD
#include "am_hid_select.h"                   /* R0576 (OP-11.1): the verdict numbers the PADCLS printer names (the formatter needs them alone too) */
#endif

#ifndef USB0_FMT_ONLY
#include "smp_usb_ctx.h"
#include "usb_probe_hw.h"
#include "pcie_rpi4.h"
#ifndef USBH_HOST_FAKE
#include "am_fb_rpi4.h"   /* am_fb_rpi4_probe_property (ADR-0089 D6.3; widened to AM_CORES_USB, ADR-0090 Amends row 9) */
#include "uart0.h"
#include "smp_rpi4.h"
#include "smp_layout.h"
#endif
#ifdef AM_CORES_USB_KBD
#include "../usbhid/am_keymap.h"
#include "../usbhid/am_hostmap.h"
#endif
#ifdef AM_CORES_USB_PTR
#include "../usbhid/am_hid_descriptor.h"     /* R0574 (MJ-10.1): core 0's walk of the stored descriptor */
#include "../usbhid/am_pad_quirk.h"
#endif
#endif

/* ---- the record formatter (spec 7.2) ----------------------------------------------------------------------------------- */
typedef struct {
    char *p;
    uint32_t n, cap;
} usb0_buf_t;

static void fb_c(usb0_buf_t *b, char c)
{
    if (b->n + 1u < b->cap) {
        b->p[b->n++] = c;
    }
}

static void fb_s(usb0_buf_t *b, const char *s)
{
    while (*s != '\0') {
        fb_c(b, *s++);
    }
}

static void fb_hex(usb0_buf_t *b, uint32_t v, uint32_t digits)
{
    static const char hx[] = "0123456789abcdef";

    fb_s(b, "0x");
    while (digits > 0u) {
        digits--;
        fb_c(b, hx[(v >> (4u * digits)) & 0xFu]);
    }
}

static void fb_dec(usb0_buf_t *b, uint32_t v)
{
    char t[12];
    uint32_t n = 0u;

    do {
        t[n++] = (char)('0' + (int)(v % 10u));
        v /= 10u;
    } while (v != 0u);
    while (n > 0u) {
        fb_c(b, t[--n]);
    }
}

static void fb_key(usb0_buf_t *b, const char *k)
{
    fb_c(b, ' ');
    fb_s(b, k);
    fb_c(b, '=');
}

static void fb_kd(usb0_buf_t *b, const char *k, uint32_t v) { fb_key(b, k); fb_dec(b, v); }
static void fb_kx(usb0_buf_t *b, const char *k, uint32_t v, uint32_t d) { fb_key(b, k); fb_hex(b, v, d); }
static void fb_ks(usb0_buf_t *b, const char *k, const char *v) { fb_key(b, k); fb_s(b, v); }
static void fb_kdash(usb0_buf_t *b, const char *k, uint32_t v) { fb_key(b, k); if (v == 0u) { fb_c(b, '-'); } else { fb_dec(b, v); } }
#ifdef AM_CORES_USB_PAD
#define USB0_PX_US_PER_S 1000000ull          /* R0576: microseconds in a second, for the PADCLS record's dt (N-7) */
#ifdef USB0_FMT_ONLY
#define USB0_PX_FREQ() usbh_hw_freq()        /* the formatter alone (the host tests): the fake counter's frequency, usb_host_hw.h's seam */
#else
#define USB0_PX_FREQ() usbp_hw_freq()        /* core 0: CNTFRQ_EL0 (usb_probe_hw.h), the frequency of CNTPCT_EL0, which usbh_hw_now() reads on core 3 (N-7, OP-20.3) */
#endif
/* R0576 OP-11.1: lower-case hex without "0x" and without leading zeros (app=<page:usage>, as docs/gate1/rdesc_check.py prints it) */
static void fb_hexnz(usb0_buf_t *b, uint32_t v)
{
    static const char hx[] = "0123456789abcdef";
    uint32_t d = 8u;

    while (d > 1u && ((v >> (4u * (d - 1u))) & 0xFu) == 0u) {
        d--;
    }
    while (d > 0u) {
        d--;
        fb_c(b, hx[(v >> (4u * d)) & 0xFu]);
    }
}
#endif

static const char *spd_name(uint32_t cls)
{
    return cls == 1u ? "fs" : cls == 2u ? "ls" : cls == 3u ? "hs" : cls == 4u ? "ss" : "-";
}

static void fb_port(usb0_buf_t *b, uint32_t pref)
{
    if ((pref & 0x8000u) != 0u) {
        fb_s(b, "hub=");
        fb_dec(b, (pref >> 8) & 0x7Fu);
        fb_c(b, '.');
        fb_dec(b, pref & 0xFFu);
    } else {
        fb_s(b, "root=");
        fb_dec(b, pref & 0xFFu);
    }
}

static void fb_cls(usb0_buf_t *b, uint32_t t)
{
    fb_key(b, "cls");
    fb_dec(b, t & 0xFFu);
    fb_c(b, '/');
    fb_dec(b, (t >> 8) & 0xFFu);
    fb_c(b, '/');
    fb_dec(b, (t >> 16) & 0xFFu);
}

static void fb_step(usb0_buf_t *b, uint32_t a)
{
    fb_key(b, "step");
    if (a == USBH_STEP_X) {
        fb_c(b, 'X');
    } else if ((a & USBH_STEP_H) != 0u) {
        fb_c(b, 'H');
        fb_dec(b, a & 0xFFu);
    } else {
        fb_c(b, 'E');
        fb_dec(b, a);
    }
}

static const char *why_name(uint32_t w)
{
    switch (w) {
    case USBH_WHY_DMA: return "dma";
    case USBH_WHY_CAPLEN: return "caplen";
    case USBH_WHY_BAR: return "bar";
    case USBH_WHY_CNR: return "cnr";
    case USBH_WHY_UNREADABLE: return "unreadable";
    case USBH_WHY_HCH: return "hch";
    case USBH_WHY_HCRST: return "hcrst";
    case USBH_WHY_PAGESIZE: return "pagesize";
    case USBH_WHY_SLOTS: return "slots";
    case USBH_WHY_SPB: return "spb";
    case USBH_WHY_XECP: return "xecp";
    case USBH_WHY_USB2: return "usb2";
    case USBH_WHY_PSIC: return "psic";
    case USBH_WHY_MEM: return "mem";
    case USBH_WHY_RUN: return "run";
    case USBH_WHY_CMD: return "cmd";
    case USBH_WHY_HSE: return "hse";
    case USBH_WHY_HCE: return "hce";
    case USBH_WHY_HALTED: return "halted";
    case USBH_WHY_GUARD: return "guard";
    case USBH_WHY_PED: return "ped";
#ifdef AM_CORES_USB_KBD
    case USBH_WHY_KBD: return "kbd";
#endif
#ifdef AM_CORES_USB_PTR
    case USBH_WHY_PTR: return "ptr";
#endif
    default: return "none";
    }
}

static const char *note_name(uint32_t w)
{
    switch (w) {
    case USBH_NOTE_TTQ: return "ttq";
    case USBH_NOTE_DEBOUNCE: return "debounce";
    case USBH_NOTE_LATE: return "late";
    case USBH_NOTE_ERF: return "erf";
    case USBH_NOTE_SS: return "ss";
    case USBH_NOTE_PSIC: return "psic";
    case USBH_NOTE_DEEP: return "deep";
    case USBH_NOTE_PORT16: return "port16";
    case USBH_NOTE_CFGLONG: return "cfglong";
    case USBH_NOTE_IF3: return "if3";
    case USBH_NOTE_SPEED: return "speed";
    case USBH_NOTE_PSI14: return "psi14";
    case USBH_NOTE_IFMAX: return "ifmax";
    case USBH_NOTE_MPSMAX: return "mpsmax";
    case USBH_NOTE_CCONN: return "cconn";
#ifdef AM_CORES_USB_KBD
    case USBH_NOTE_KBT: return "kbt";
    case USBH_NOTE_KBDPROTO: return "kbdproto";
    case USBH_NOTE_LED: return "led";
    case USBH_NOTE_KBSTAGE: return "kbstage";
#endif
#ifdef AM_CORES_USB_PTR
    case USBH_NOTE_PTT: return "ptt";
    case USBH_NOTE_PTRPROTO: return "ptrproto";
    case USBH_NOTE_PTSTAGE: return "ptstage";
#endif
#ifdef AM_CORES_USB_PAD2
    case USBH_NOTE_PLAYERS: return "players";         /* R0578 (TP-7.12) */
#endif
    default: return "?";
    }
}

#ifdef AM_CORES_USB_PAD
/* R0576 OP-11.1: the verdict names, in OP-4.6's numbering */
static const char *padcls_name(uint32_t v)
{
    switch (v) {
    case AM_HID_SEL_DRIVEN: return "driven";
    case AM_HID_SEL_NOTJOY: return "notjoy";
    case AM_HID_SEL_STRUCT: return "struct";
    case AM_HID_SEL_LONG: return "long";
    case AM_HID_SEL_MALFORMED: return "malformed";
    case AM_HID_SEL_PUSHDEEP: return "pushdeep";
    case AM_HID_SEL_EXTUSAGE: return "extusage";
    case AM_HID_SEL_FIELDBIG: return "fieldbig";
    case AM_HID_SEL_MULTIPKT: return "multipkt";
    case AM_HID_SEL_POOLFULL: return "poolfull";
    case AM_HID_SEL_TOORID: return "toorid";
    default: return "?";
    }
}
#endif

static const char *pev_name(uint32_t e)
{
    switch (e) {
    case USBH_PEV_CONNECT: return "connect";
    case USBH_PEV_DISCONNECT: return "disconnect";
    case USBH_PEV_RESET: return "reset";
    case USBH_PEV_ENABLE: return "enable";
    case USBH_PEV_OC: return "oc";
    default: return "debounce";
    }
}

static const char *act_name(uint32_t a)
{
    switch (a) {
    case USBH_ACT_RETRY: return "retry";
    case USBH_ACT_ABANDON: return "abandon";
    case USBH_ACT_RESET: return "reset";
    case USBH_ACT_DISARM: return "disarm";
    default: return "stall";
    }
}

static uint32_t usb0_format_rec(const usb_rec_t *r, char *out, uint32_t cap)
{
    usb0_buf_t b;
    uint32_t i, n;

    b.p = out;
    b.n = 0u;
    b.cap = cap;
    fb_s(&b, "[USBH] ");
    switch (r->type) {
    case USBH_REC_UP:
        fb_s(&b, "up");
        break;
    case USBH_REC_UP2:
        fb_s(&b, "up2");
        break;
    case USBH_REC_PSI:
        fb_s(&b, "psi");
        break;
    case USBH_REC_ADDR:
        fb_s(&b, "addr");
        break;
    case USBH_REC_PORT:
        fb_s(&b, "port");
        break;
    case USBH_REC_DEV:
        fb_s(&b, "dev");
        break;
    case USBH_REC_IF:
        fb_s(&b, "if");
        break;
    case USBH_REC_HUB:
        fb_s(&b, "hub");
        break;
    case USBH_REC_HID:
        fb_s(&b, "hid");
        break;
    case USBH_REC_GONE:
        fb_s(&b, "gone");
        break;
    case USBH_REC_ERR:
        fb_s(&b, "err");
        break;
    case USBH_REC_NOTE:
        fb_s(&b, "note");
        break;
    case USBH_REC_DEAD:
        fb_s(&b, "dead");
        break;
    case USBH_REC_IFX:
        fb_s(&b, "ifx");
        break;
    case USBH_REC_EPST:
        fb_s(&b, "epst");
        break;
#ifdef AM_CORES_USB_PTR
    case USBH_REC_RDESC:
        fb_s(&b, "rdesc");
        break;
#ifdef AM_CORES_USB_PAD
    case USBH_REC_PADCLS:
        fb_s(&b, "padcls");
        break;
#endif
#endif
    default:
        fb_s(&b, "unknown");
        break;
    }
    fb_kd(&b, "t", r->t_ms);
    switch (r->type) {
    case USBH_REC_UP:
        fb_kx(&b, "hciver", r->a, 4u);
        fb_kd(&b, "slots", r->b & 0xFFu);
        fb_kd(&b, "ports", (r->b >> 8) & 0xFFu);
        fb_kd(&b, "csz", (r->b >> 16) & 1u);
        fb_kd(&b, "spb", (r->b >> 20) & 0xFFFu);
        fb_kd(&b, "ppc", (r->b >> 17) & 1u);
        fb_key(&b, "usb2");
        fb_dec(&b, r->c & 0xFFu);
        fb_c(&b, '-');
        fb_dec(&b, (r->c >> 8) & 0xFFu);
        fb_kd(&b, "stype", (r->c >> 16) & 0xFFu);
        fb_kd(&b, "psic", (r->c >> 24) & 0xFFu);
        fb_kx(&b, "iman", r->d, 8u);
        fb_kx(&b, "usbsts", r->e, 8u);
        fb_kx(&b, "w50", r->f, 8u);
        break;
    case USBH_REC_UP2:
        fb_kx(&b, "dma", r->b, 8u);
        break;
    case USBH_REC_PSI:
        n = (r->a >> 4) & 7u;
        fb_kd(&b, "psic", r->a & 0xFu);
        fb_key(&b, "d");
        {
            const uint32_t w[4] = { r->b, r->c, r->d, r->e };
            for (i = 0u; i < n; i++) {
                if (i != 0u) {
                    fb_c(&b, ',');
                }
                fb_hex(&b, w[i], 8u);
            }
            if (n == 0u) {
                fb_c(&b, '-');
            }
            fb_key(&b, "past");
            if (((r->a >> 7) & 1u) != 0u && n < 4u) {
                fb_hex(&b, w[n], 8u);
            } else {
                fb_c(&b, '-');
            }
        }
        fb_kdash(&b, "hs", (r->a >> 8) & 0xFu);
        fb_kdash(&b, "fs", (r->a >> 12) & 0xFu);
        fb_kdash(&b, "ls", r->f & 0xFu);
        fb_key(&b, "at");
        if (((r->a >> 8) & 0xFu) == 0u) {
            fb_c(&b, '-');
        } else {
            fb_dec(&b, ((r->f >> 4) & 1u) != 0u ? 14u : 10u);
        }
        break;
    case USBH_REC_ADDR:
        fb_kd(&b, "slot", r->slot);
        fb_kd(&b, "addr", r->a);
        fb_ks(&b, "speed", spd_name((r->b >> 4) & 0xFu));
        fb_kd(&b, "sctx", r->b & 0xFu);
        fb_key(&b, "port");
        fb_port(&b, r->c);
        break;
    case USBH_REC_PORT:
        fb_c(&b, ' ');
        fb_port(&b, r->a);
        fb_ks(&b, "ev", pev_name(r->d & 0xFFu));
        fb_ks(&b, "speed", spd_name((r->d >> 8) & 0xFFu));
        fb_kx(&b, "st", r->b & 0xFFFFu, 4u);
        fb_kx(&b, "ch", r->c & 0xFFFFu, 4u);
        break;
    case USBH_REC_DEV:
        fb_kd(&b, "slot", r->slot);
        fb_kd(&b, "id", r->d >> 24);
        fb_kd(&b, "addr", (r->d >> 16) & 0xFFu);
        fb_ks(&b, "speed", spd_name((r->c >> 20) & 0xFu));
        fb_kd(&b, "root", r->c >> 24);
        fb_kx(&b, "route", r->c & 0xFFFFFu, 5u);
        fb_key(&b, "parent");
        if ((r->d & 0xFFu) == 0xFFu) {
            fb_c(&b, '-');
        } else {
            fb_dec(&b, r->d & 0xFFu);
            fb_c(&b, '.');
            fb_dec(&b, (r->d >> 8) & 0xFFu);
        }
        fb_kx(&b, "vid", r->a, 4u);
        fb_kx(&b, "pid", r->b & 0xFFFFu, 4u);
        fb_kx(&b, "bcd", r->b >> 16, 4u);
        fb_cls(&b, r->e);
        fb_kd(&b, "mps0", r->f & 0xFFu);
        fb_kd(&b, "cfg", (r->f >> 8) & 0xFFu);
        fb_kd(&b, "len", r->f >> 16);
        break;
    case USBH_REC_IF:
        fb_kd(&b, "slot", r->slot);
        fb_kd(&b, "if", r->a);
        fb_cls(&b, r->b);
        fb_kx(&b, "ep", r->c & 0xFFu, 2u);
        fb_kd(&b, "mps", r->c >> 8);
        fb_kd(&b, "bint", r->d & 0xFFu);
        fb_kd(&b, "ival", (r->d >> 8) & 0xFFu);
        fb_ks(&b, "ring", ((r->d >> 16) & 0xFFu) == 1u ? "A" : ((r->d >> 16) & 0xFFu) == 2u ? "B" : ((r->d >> 16) & 0xFFu) == 3u ? "C"
                          : ((r->d >> 16) & 0xFFu) == 4u ? "D" : "-");
        fb_kd(&b, "ce", r->d >> 24);
        break;
    case USBH_REC_HUB:
        fb_kd(&b, "slot", r->slot);
        fb_kd(&b, "nports", r->a);
        fb_kx(&b, "chars", r->b & 0xFFFFu, 4u);
        fb_kd(&b, "ttt", r->c & 0xFFu);
        fb_kd(&b, "p2pg_ms", r->c >> 8);
        fb_kd(&b, "proto", r->d & 0xFFu);
        fb_kd(&b, "ival", (r->d >> 8) & 0xFFu);
        fb_kd(&b, "cfg_cc", r->e & 0xFFu);
        fb_kd(&b, "ce_cc", (r->e >> 8) & 0xFFu);
        break;
    case USBH_REC_HID:
        fb_kd(&b, "slot", r->slot);
        fb_kd(&b, "if", r->a);
        if (r->b == USBH_HID_LEN) {
            fb_kd(&b, "rdlen", r->c);
            fb_kx(&b, "rdsum", r->d, 8u);
        } else {
#ifdef AM_CORES_USB_PTR
            fb_ks(&b, "rd", r->b == USBH_HID_DROPPED ? "dropped" : r->b == USBH_HID_STALL ? "stall" : r->b == USBH_HID_NAMED ? "named" : "skip");
#else
            fb_ks(&b, "rd", r->b == USBH_HID_DROPPED ? "dropped" : r->b == USBH_HID_STALL ? "stall" : "skip");
#endif
            if (r->b == USBH_HID_DROPPED || r->b == USBH_HID_STALL) {
                fb_kd(&b, "cc", r->c);                   /* the request's completion code (A2.7 H32; review C-3) */
            }
        }
        break;
    case USBH_REC_IFX:                                    /* [a if | neps << 8; b class triple; c ep | attr << 8 | bint << 16; d mps] */
        fb_kd(&b, "slot", r->slot);
        fb_kd(&b, "if", r->a & 0xFFu);
        fb_cls(&b, r->b);
        fb_kd(&b, "neps", r->a >> 8);
        if ((r->a >> 8) == 0u || (r->c & 0xFFu) == 0u) { /* "-" when neps = 0 or ep = 0, never from mps or bInterval 0 (review N-3) */
            fb_ks(&b, "ep", "-");
            fb_ks(&b, "attr", "-");
            fb_ks(&b, "mps", "-");
            fb_ks(&b, "bint", "-");
        } else {
            fb_kx(&b, "ep", r->c & 0xFFu, 2u);
            fb_kx(&b, "attr", (r->c >> 8) & 0xFFu, 2u);
            fb_kd(&b, "mps", r->d);
            fb_kd(&b, "bint", (r->c >> 16) & 0xFFu);
        }
        break;
    case USBH_REC_EPST:                                   /* [a dci | st << 8; b deq; c enq; d n; e cc]; deq last, information only */
        fb_kd(&b, "slot", r->slot);
        fb_kd(&b, "dci", r->a & 0xFFu);
        fb_kd(&b, "st", (r->a >> 8) & 7u);
        fb_kd(&b, "enq", r->c);
        fb_kd(&b, "n", r->d);
        fb_kd(&b, "cc", r->e);
        fb_kx(&b, "deq", r->b, 8u);
        break;
#ifdef AM_CORES_USB_PTR
    case USBH_REC_RDESC: {                                /* MJ-9.1 [a ifn << 8 | k; b len; c..f bytes 16k..16k+15, little-endian words]: nothing but the bytes, lower-case hex */
        static const char hxl[] = "0123456789abcdef";
        uint32_t off = 16u * (r->a & 0xFFu), n = r->b > off ? r->b - off : 0u, j;
        const uint32_t w[4] = { r->c, r->d, r->e, r->f };

        n = n < 16u ? n : 16u;
        fb_kd(&b, "slot", r->slot);
        fb_kd(&b, "if", r->a >> 8);
        fb_kd(&b, "off", off);
        fb_kd(&b, "len", r->b);
        fb_key(&b, "hex");
        for (j = 0u; j < n; j++) {
            uint32_t v = (w[j / 4u] >> (8u * (j % 4u))) & 0xFFu;
            fb_c(&b, hxl[v >> 4]);
            fb_c(&b, hxl[v & 0xFu]);
        }
        break;
    }
#ifdef AM_CORES_USB_PAD
    case USBH_REC_PADCLS:                                 /* R0576 OP-11.1 [a if << 8 | verdict; b page << 16 | usage; c rid | cand << 8 | extra << 16 | coll << 24; d src | proj << 16; e dt ticks;
                                                           * f fields | ncoll << 8 | mps << 16]: `slot= if= coll=<k>/<n> verdict= app=<page:usage hex> rid= cand= extra= len=<src>/<proj> mps= dt=<ticks>/<us> f=` */
        fb_kd(&b, "slot", r->slot);
        fb_kd(&b, "if", r->a >> 8);
        fb_key(&b, "coll");
        fb_dec(&b, r->c >> 24);
        fb_c(&b, '/');
        fb_dec(&b, (r->f >> 8) & 0xFFu);
        fb_ks(&b, "verdict", padcls_name(r->a & 0xFFu));
        fb_key(&b, "app");
        if (r->b == AM_HID_SEL_NOAPP) {
            fb_s(&b, "none");
        } else {
            fb_hexnz(&b, r->b >> 16);
            fb_c(&b, ':');
            fb_hexnz(&b, r->b & 0xFFFFu);
        }
        fb_kd(&b, "rid", r->c & 0xFFu);
        fb_kd(&b, "cand", (r->c >> 8) & 0xFFu);
        fb_kd(&b, "extra", (r->c >> 16) & 0xFFu);
        fb_key(&b, "len");
        fb_dec(&b, r->d & 0xFFFFu);
        fb_c(&b, '/');
        fb_dec(&b, r->d >> 16);
        fb_kd(&b, "mps", r->f >> 16);
        fb_key(&b, "dt");
        fb_dec(&b, r->e);
        fb_c(&b, '/');
        fb_dec(&b, (uint32_t)((uint64_t)r->e * USB0_PX_US_PER_S / USB0_PX_FREQ()));   /* N-7: CNTPCT_EL0 ticks (usbh_hw_now) at CNTFRQ_EL0, converted here */
        fb_kx(&b, "f", r->f & 0xFFu, 2u);
        break;
#endif
#endif
    case USBH_REC_GONE:
        fb_kd(&b, "slot", r->slot);
        fb_ks(&b, "reason", r->a == USBH_GONE_DETACH ? "detach" : r->a == USBH_GONE_ABANDON ? "abandon" : "parent");
        fb_kd(&b, "xfer", r->b);
        break;
    case USBH_REC_ERR:
        fb_key(&b, "slot");
        if (r->slot == 0xFFu) {
            fb_c(&b, '-');
        } else {
            fb_dec(&b, r->slot);
        }
        fb_step(&b, r->a);
        fb_kd(&b, "cc", r->b);
        fb_kd(&b, "try", r->c);
        fb_ks(&b, "act", act_name(r->d));
        break;
    case USBH_REC_NOTE:
        fb_ks(&b, "what", note_name(r->a));
#ifdef AM_CORES_USB_KBD
        if (r->a == USBH_NOTE_KBT) {
            fb_kx(&b, "n", r->b, 8u);                    /* KB-13.1: the value read, in hex */
            break;
        }
#endif
        fb_kd(&b, "n", r->b);
#ifdef AM_CORES_USB_KBD
        if (r->a == USBH_NOTE_LED) {
            fb_kd(&b, "byte", r->c);
            fb_kd(&b, "if", r->d);
        }
#endif
#ifdef AM_CORES_USB_PAD2
        if (r->a == USBH_NOTE_PLAYERS) {                 /* R0578 (TP-7.12): n the devices, then M, D0's and D1's worker slot + 1 (0 none), p2_on (2 = UNKNOWN) */
            fb_kd(&b, "m", r->c);
            fb_kd(&b, "d0", r->d);
            fb_kd(&b, "d1", r->e);
            fb_kd(&b, "p2", r->f);
        }
#endif
        break;
    case USBH_REC_DEAD:
        fb_ks(&b, "why", why_name(r->a));
        fb_ks(&b, "rs", r->b != 0u ? "skipped" : "done");
        fb_ks(&b, "hch", r->b != 0u ? "-" : (r->c == 1u ? "1" : r->c == 2u ? "unreadable" : "0"));
        break;
    default:
        break;
    }
    fb_s(&b, " #");
    fb_dec(&b, r->seq);
    fb_c(&b, '\n');
    b.p[b.n] = '\0';
    return b.n;
}

#ifndef USB0_FMT_ONLY

/* ---- the seams of core 0's status line (board branch; the host tests define the USBH_HOST_FAKE ones) ------------------------ */
#ifndef USBH_HOST_FAKE
static uint32_t usb0_hw_tx_room(void)
{
    return uart0_tx_room();
}

/* core 3's fault, latched in its smp record (the words smp_rpi4_status_field reads for " smp=", ADR-0074 D10; smp_rpi4.c:261-263),
 * read with that file's protocol: dc civac, dsb sy, ldr */
static uint64_t usb0_fetch(const volatile uint64_t *p)
{
    uint64_t v;
    __asm__ volatile("dc civac, %1\n\tdsb sy\n\tldr %0, [%1]" : "=r"(v) : "r"(p) : "memory");
    return v;
}

static uint32_t usb0_hw_core3_fault(void)
{
    const smp_rec_t *r = &g_smp_rec[2];

    return usb0_fetch(&r->e_f_valid) != 0u || usb0_fetch(&r->l_f_valid) != 0u || usb0_fetch(&r->l_state) == SMP_ST_FAULT;
}

/* stk=: core 3's painted slice (g_smp_stack[2]) read from above its canary, as fc_stack_high_water reads core 2's (main.c) */
static uint32_t usb0_hw_stack_hw(void)
{
    const volatile uint64_t *w = (const volatile uint64_t *)(uintptr_t)&g_smp_stack[2][8];
    const volatile uint64_t *top = (const volatile uint64_t *)(uintptr_t)&g_smp_stack[2][SMP_STACK_SIZE];

    while (w < top && *w == SMP_STK_PATTERN) {
        w++;
    }
    return (uint32_t)((uintptr_t)top - (uintptr_t)w);
}

int usb0_prop(uint32_t tag, uint32_t req_word, uint32_t value_in, uint32_t *code, uint32_t *tag_word, uint32_t *value_out)
{
    return am_fb_rpi4_probe_property(tag, req_word, value_in, code, tag_word, value_out);
}
#endif

/* ---- constants (spec 6.1; ADR-0089's conventions, carried) ----------------------------------------------------------------- */
#define USB0_TAG_NOTIFY     0x00030058u   /* the VL805 notify [HYP] (ADR-0089 D6.1) */
#define USB0_REQ_A          0u
#define USB0_REQ_B          4u
#define USB0_MBOX_SUCCESS   0x80000000u
#define USB0_TAG_RESP       0x80000000u
#define USB0_VL805_ID       0x34831106u   /* [P2:H6] */
#define USB0_FW_THRESHOLD   0x000138C0u   /* H9a/H9b's threshold [HYP] */
#define USB0_CFG_W50        0x50u
#define USB0_US_PER_S       1000000ull
#define USB0_MS             1000u
#define USB0_ID_POLL_US     USB0_MS
#define USB0_ID_MAX_US      (1000u * USB0_MS)
#define USB0_WATCH_POLL_US  10u
#define USB0_WATCH_US       USB0_MS
#define USB0_WATCH_MORE_US  (100u * USB0_MS)
#define USB0_NONE           (~0ull)
#define USB0_DRAIN_BYTES    512u          /* spec 7.3 (ADR-0090 D14.3) [CONV] */
#define USB0_DRAIN_RECS     16u
#define USB0_ROOM_RESERVE   1024u
#define USB0_SEQ_TRIES      8u
#define USB0_STALL_LINES    3u            /* stat.polls equal at three consecutive status lines (6.12 (d)) */
#define USB0_LINE_CAP       224u

/* ---- core 0's state (core 0 only) ------------------------------------------------------------------------------------- */
typedef struct {
    uint32_t step;
    uint64_t step_t0;
    int notified;            /* THE NOTIFY-SENT FLAG (A1.1): set after the marker "> B6 notify A", before the first usb0_prop */
    int failed;
    int disable_due, disable_done, pending_printed, pending_link;
    const char *why;
    uint32_t polls_last, polls_same, lost_last;
    uint32_t rc_r[PCIE_RPI4_CFG_N];
    uint32_t bus_r, mem_r, bcmd_r;
    int lost_due;            /* stat.lost grew: the lost line, printed by usb0_after_status */
    uint32_t lost_n;
} usb0_state_t;
static usb0_state_t usb0;

static char usb0_ln[USB0_LINE_CAP + 2u];
static uint32_t usb0_ln_n;

static void ln_flush(void)
{
    usb0_ln[usb0_ln_n] = '\0';
    usbp_hw_puts(usb0_ln);
    usb0_ln_n = 0u;
}

static void ln_c(char c)
{
    usb0_ln[usb0_ln_n++] = c;
    if (usb0_ln_n >= USB0_LINE_CAP) {
        ln_flush();
    }
}

static void ln_s(const char *s)
{
    while (*s != '\0') {
        ln_c(*s++);
    }
}

static void ln_hex(uint64_t v, uint32_t digits)
{
    static const char hx[] = "0123456789abcdef";

    ln_s("0x");
    while (digits > 0u) {
        digits--;
        ln_c(hx[(v >> (4u * digits)) & 0xFu]);
    }
}

static void ln_dec(uint64_t v)
{
    char b[24];
    uint32_t n = 0u;

    do {
        b[n++] = (char)('0' + (int)(v % 10u));
        v /= 10u;
    } while (v != 0u);
    while (n > 0u) {
        ln_c(b[--n]);
    }
}

static void ln_key(const char *k) { ln_c(' '); ln_s(k); ln_c('='); }
static void ln_x8(const char *k, uint32_t v) { ln_key(k); ln_hex(v, 8u); }
static void ln_d(const char *k, uint64_t v) { ln_key(k); ln_dec(v); }
static void ln_txt(const char *k, const char *v) { ln_key(k); ln_s(v); }
static void ln_wr(const char *k, uint32_t w, uint32_t r) { ln_key(k); ln_hex(w, 8u); ln_c('/'); ln_hex(r, 8u); }
static void ln_begin(const char *kw) { ln_s("[USBH] "); ln_s(kw); }
static void ln_end(void) { ln_c('\n'); ln_flush(); }

static void ln_diff(const char *const *names, const uint32_t *w, const uint32_t *r, uint32_t n)
{
    uint32_t i, k = 0u;

    ln_key("diff");
    for (i = 0u; i < n; i++) {
        if (w[i] != r[i]) {
            if (k++ != 0u) {
                ln_c(',');
            }
            ln_s(names[i]);
        }
    }
    if (k == 0u) {
        ln_s("none");
    }
}

static uint64_t usb0_us_since(uint64_t t0)
{
    return (usbp_hw_now() - t0) * USB0_US_PER_S / usbp_hw_freq();
}

static void usb0_wait_us(uint64_t us)
{
    uint64_t t0 = usbp_hw_now();

    while (usb0_us_since(t0) < us) {
    }
}

static void usb0_marker(uint32_t step, const char *text)
{
    usb0.step = step;
    ln_begin("> B");
    ln_dec(step);
    ln_c(' ');
    ln_s(text);
    ln_end();
    usbp_hw_flush();   /* before the step's first risky access: the last line of a hang names it */
    usb0.step_t0 = usbp_hw_now();
}

/* the configuration half of ADR-0089 D8.4 as amended by 89A1.11 (a.1): the device's Command register written 0, the link checked
 * first (pcie_rpi4_cfg1_wr makes no access with it down), read back; the marker after the link reads up, just before the write (C3-6) */
static void usb0_disable_try(void)
{
    uint32_t r = 0u;

    if (!pcie_rpi4_link_up()) {
        if (!usb0.pending_printed || usb0.pending_link != 0) {
            ln_begin("boot disable pending");
            ln_txt("why", usb0.why);
            ln_txt("link", "down");
            ln_end();
            usb0.pending_printed = 1;
            usb0.pending_link = 0;
        }
        return;
    }
    usb0.pending_link = 1;
    ln_begin("> D disable");
    ln_end();
    usbp_hw_flush();
    if (!pcie_rpi4_cfg1_wr(PCIE_RPI4_CFG_CMD, 0u) || !pcie_rpi4_cfg1_rd(PCIE_RPI4_CFG_CMD, &r)) {
        return;                                          /* the link fell between the check and the access: tried again */
    }
    usb0.disable_done = 1;
    ln_begin("boot disable");
    ln_x8("cmd", r & PCIE_RPI4_CMD_HALF);
    ln_txt("why", usb0.why);
    ln_end();
}

/* B9: a FAIL - its line; the disable once the notify was sent (why=start2), pending with the link down; start = 2 */
static void usb0_fail(const char *reason)
{
    uint64_t t = usb0_us_since(usb0.step_t0);

    ln_begin("boot FAIL B");
    ln_dec(usb0.step);
    ln_txt("reason", reason);
    ln_d("t_us", t);
    ln_end();
    usb0.failed = 1;
    if (usb0.notified) {
        usb0.disable_due = 1;
        usb0.why = "start2";
        usb0_disable_try();
    }
    __atomic_store_n(&g_usb_cells.ctl.start, 2u, __ATOMIC_RELEASE);
    ln_begin("boot start=2");
    ln_end();
    usbp_hw_flush();
}

static int cfg_rd(uint32_t off, uint32_t *v)
{
    if (!pcie_rpi4_cfg1_rd(off, v)) {
        usb0_fail("link lost");
        return 0;
    }
    return 1;
}

static int cfg_wr(uint32_t off, uint32_t v)
{
    if (!pcie_rpi4_cfg1_wr(off, v)) {
        usb0_fail("link lost");
        return 0;
    }
    return 1;
}

static int usb0_evidence(uint32_t w50_0, uint32_t id, uint32_t w50)
{
    return id != PCIE_RPI4_ALL_ONES && w50 != PCIE_RPI4_ALL_ONES && (w50 != w50_0 || w50 >= USB0_FW_THRESHOLD);
}

static int usb0_pre(uint32_t w50_0)
{
    return w50_0 >= USB0_FW_THRESHOLD && w50_0 != PCIE_RPI4_ALL_ONES;
}

static const char *const usb0_cfg_names[PCIE_RPI4_CFG_N] = { "miscctl", "bar1", "bar2", "bar2hi", "bar3", "linkcap", "idval3", "win0lo",
                                                             "win0hi", "bl", "bh", "lh", "vreg1" };
static const char *const usb0_post_names[11] = { "bar2", "bar2hi", "win0lo", "win0hi", "bl", "bh", "lh", "miscctl", "bus", "mem", "cmd" };
#define USB0_S1R_N 7u
static const char *const usb0_s1r_marker[USB0_S1R_N] = { "rd rev", "rd status", "rd hdbg", "rd miscctl", "rd id", "rd class", "rd hdr" };
static const char *const usb0_s1r_name[USB0_S1R_N] = { "rev", "status", "hdbg", "miscctl", "id", "class", "hdr" };
static const uint32_t usb0_s1r_off[USB0_S1R_N] = { PCIE_RPI4_REVISION, PCIE_RPI4_STATUS, PCIE_RPI4_HARD_DEBUG, PCIE_RPI4_MISC_CTRL,
                                                   PCIE_RPI4_CFG_ID, PCIE_RPI4_CFG_CLASS, PCIE_RPI4_CFG_HDR };

/* B1-B4: pcie_rpi4's bring-up as R0567's S0-S5 at its revision 5 perform it (89A1.1-A1.5); 0 on a FAIL */
static int usb0_b1_b4(void)
{
    uint32_t i, v, s1r[USB0_S1R_N], bw[3], brr[3], bdw[3], bdr[3];
    uint64_t t0, d;
    pcie_rpi4_reset_t rs;
    pcie_rpi4_cfg_t cf;
    pcie_rpi4_link_t lk;
    pcie_rpi4_ssc_t ss;
    pcie_rpi4_bridge_t br;
    static const char *const bridge_names[3] = { "bus", "mem", "cmd" };

    usb0_marker(1u, "rd swinit");                        /* S0: SW_INIT_1 ALONE (A1.1); no isr_a sample (A1.7, (A1-vii)) */
    t0 = usbp_hw_now();
    v = pcie_rpi4_rd(PCIE_RPI4_SW_INIT_1);
    d = usbp_hw_now_sync() - t0;
    ln_begin("boot rc pre");
    ln_x8("swinit", v);
    ln_d("t_us", d * USB0_US_PER_S / usbp_hw_freq());
    ln_end();
    usb0_marker(1u, "reset");                            /* S1: the release guarded by its readback (THE RULE, 89A1.2) */
    pcie_rpi4_reset(&rs);
    ln_begin("boot rc reset");
    ln_x8("swinit", rs.swinit);
    if (rs.released) {
        ln_x8("hdbg", rs.hdbg);
    } else {
        ln_txt("hdbg", "none");
    }
    ln_d("ok", rs.released && (rs.swinit & (PCIE_RPI4_SW_INIT_BRIDGE | PCIE_RPI4_SW_INIT_PERST)) == PCIE_RPI4_SW_INIT_PERST
               && (rs.hdbg & PCIE_RPI4_HARD_DEBUG_IDDQ) == 0u);
    ln_end();
    if (!rs.released) {
        usb0_fail("bridge reset");                       /* no notify sent: nothing to disable */
        return 0;
    }
    d = 0u;                                              /* S1r: each read behind its own marker, INFO only */
    for (i = 0u; i < USB0_S1R_N; i++) {
        usb0_marker(1u, usb0_s1r_marker[i]);
        t0 = usbp_hw_now();
        s1r[i] = pcie_rpi4_rd(usb0_s1r_off[i]);
        d += usbp_hw_now_sync() - t0;
    }
    ln_begin("boot rc released");
    for (i = 0u; i < USB0_S1R_N; i++) {
        ln_x8(usb0_s1r_name[i], s1r[i]);
    }
    ln_d("t_us", d * USB0_US_PER_S / usbp_hw_freq());
    ln_end();
    usb0_marker(2u, "rc cfg");                           /* S2 */
    pcie_rpi4_configure(&cf);
    for (i = 0u; i < PCIE_RPI4_CFG_N; i++) {
        usb0.rc_r[i] = cf.r[i];
    }
    ln_begin("boot rc cfg");
    for (i = 0u; i < PCIE_RPI4_CFG_N; i++) {
        ln_wr(usb0_cfg_names[i], cf.w[i], cf.r[i]);
    }
    ln_x8("status", cf.status);
    ln_txt("mode", (cf.status & PCIE_RPI4_STATUS_PORT) != 0u ? "rc" : "ep");
    ln_diff(usb0_cfg_names, cf.w, cf.r, PCIE_RPI4_CFG_N);
    ln_end();
    if ((cf.status & PCIE_RPI4_STATUS_PORT) == 0u) {
        usb0_fail("endpoint");
        return 0;
    }
    usb0_marker(3u, "perst release");                    /* S3 */
    pcie_rpi4_perst_release(&lk);
    if (!lk.up) {
        ln_begin("boot link=down");
        ln_d("t_us", lk.t_us);
        ln_d("speed", 0u);
        ln_d("width", 0u);
        ln_end();
        usb0_fail("link down");
        return 0;
    }
    usb0_marker(4u, "ssc");                              /* S4: never a FAIL; LNKSTA gives the link line's speed and width */
    pcie_rpi4_ssc(&ss);
    ln_begin("boot link=up");
    ln_d("t_us", lk.t_us);
    ln_d("speed", ss.lnksta & 0xFu);                     /* PCIe Link Status: speed 3:0, width 9:4 [HYP, H17: printed only] */
    ln_d("width", (ss.lnksta >> 4) & 0x3Fu);
    ln_end();
    ln_begin("boot rc ssc");
    if (ss.err) {
        ln_txt("set", "err");
    } else {
        ln_d("set", (uint64_t)(ss.ssc != 0u && ss.pll != 0u));
    }
    ln_d("ssc", ss.ssc);
    ln_d("pll", ss.pll);
    ln_key("lnksta");
    ln_hex(ss.lnksta, 4u);
    ln_end();
    usb0_marker(4u, "bridge");                           /* S5: never a FAIL; cmd compared on its Command half (A1.5) */
    pcie_rpi4_bridge(&br);
    usb0.bus_r = br.bus_r;
    usb0.mem_r = br.mem_r;
    usb0.bcmd_r = br.cmd_r;
    bw[0] = br.bus_w; brr[0] = br.bus_r;
    bw[1] = br.mem_w; brr[1] = br.mem_r;
    bw[2] = br.cmd_w; brr[2] = br.cmd_r;
    ln_begin("boot rc bridge");
    ln_x8("id", br.id);
    ln_x8("class", br.cls);
    ln_x8("hdr", br.hdr);
    for (i = 0u; i < 3u; i++) {
        ln_wr(bridge_names[i], bw[i], brr[i]);
        bdw[i] = bw[i];
        bdr[i] = brr[i];
    }
    bdw[2] &= PCIE_RPI4_CMD_HALF;
    bdr[2] &= PCIE_RPI4_CMD_HALF;
    ln_diff(bridge_names, bdw, bdr, 3u);
    ln_end();
    return 1;
}

/* B6: one form of the notify (ADR-0089 D6.2's rule unchanged); 0 on a FAIL */
static int usb0_notify(char form, uint32_t req, uint32_t w50_0, int *recognised, int *evidence, uint32_t *w50_out)
{
    static const uint32_t post_off[11] = { PCIE_RPI4_RC_BAR2_LO, PCIE_RPI4_RC_BAR2_HI, PCIE_RPI4_WIN0_LO, PCIE_RPI4_WIN0_HI,
                                           PCIE_RPI4_BASE_LIMIT, PCIE_RPI4_BASE_HI, PCIE_RPI4_LIMIT_HI, PCIE_RPI4_MISC_CTRL,
                                           PCIE_RPI4_CFG_BUS, PCIE_RPI4_CFG_MEM, PCIE_RPI4_CFG_CMD };
    uint32_t code = 0u, tagw = 0u, val = 0u, status, id = 0u, w50 = 0u, cmd = 0u, i, k;
    uint32_t was[11], now_[11];
    uint64_t tr, el, first;
    int up, down_seen = 0, last_up = 1;

    *evidence = 0;
    usb0_marker(6u, form == 'A' ? "notify A" : "notify B");
    usb0.notified = 1;                                   /* A1.1: BEFORE the first usb0_prop, whatever its reply */
    (void)usb0_prop(USB0_TAG_NOTIFY, req, pcie_rpi4_cfg_index(1u, 0u, 0u), &code, &tagw, &val);
    *recognised = (code == USB0_MBOX_SUCCESS) && ((tagw & USB0_TAG_RESP) != 0u);
    tr = usbp_hw_now();                                  /* the 1 ms delay with the link watched (ADR-0089 D6.5) */
    for (;;) {
        status = pcie_rpi4_rd(PCIE_RPI4_STATUS);
        el = usb0_us_since(tr);
        up = (status & PCIE_RPI4_STATUS_LINK) == PCIE_RPI4_STATUS_LINK;
        if (!up) {
            down_seen = 1;
        }
        last_up = up;
        if (el >= USB0_WATCH_US) {
            break;
        }
        usb0_wait_us(USB0_WATCH_POLL_US);
    }
    if (!last_up) {
        first = usbp_hw_now();
        for (;;) {
            status = pcie_rpi4_rd(PCIE_RPI4_STATUS);
            if ((status & PCIE_RPI4_STATUS_LINK) == PCIE_RPI4_STATUS_LINK) {
                last_up = 1;
                break;
            }
            if (usb0_us_since(first) >= USB0_WATCH_MORE_US) {
                break;
            }
            usb0_wait_us(USB0_MS);
        }
    }
    if (last_up) {
        if (!cfg_rd(PCIE_RPI4_CFG_ID, &id) || !cfg_rd(USB0_CFG_W50, &w50)) {
            return 0;
        }
        *evidence = usb0_evidence(w50_0, id, w50);
    }
    /* the RC POST comparison (ADR-0089 D6.4) */
    was[0] = usb0.rc_r[2];  was[1] = usb0.rc_r[3];  was[2] = usb0.rc_r[7];  was[3] = usb0.rc_r[8];
    was[4] = usb0.rc_r[9];  was[5] = usb0.rc_r[10]; was[6] = usb0.rc_r[11]; was[7] = usb0.rc_r[0];
    was[8] = usb0.bus_r;    was[9] = usb0.mem_r;    was[10] = usb0.bcmd_r;
    for (i = 0u; i < 11u; i++) {
        now_[i] = pcie_rpi4_rd(post_off[i]);
    }
    /* A1.2 (A1-ii): the device's Command register after the notify, for cmd= (INFO; "none" with the link down) */
    if (last_up && !pcie_rpi4_cfg1_rd(PCIE_RPI4_CFG_CMD, &cmd)) {
        last_up = 0;
    }
    ln_begin("boot notify");
    ln_key("form");
    ln_c(form);
    ln_x8("code", code);
    ln_x8("tagw", tagw);
    ln_key("id");
    if (last_up) {
        ln_hex(id, 8u);
    } else {
        ln_s("none");
    }
    ln_key("w50");
    if (last_up) {
        ln_hex(w50, 8u);
    } else {
        ln_s("none");
    }
    ln_key("cmd");
    if (last_up) {
        ln_hex(cmd, 8u);
    } else {
        ln_s("none");
    }
    ln_d("evidence", (uint64_t)*evidence);
    ln_d("pre", (uint64_t)usb0_pre(w50_0));
    ln_txt("link", !down_seen ? "up" : (last_up ? "bounced" : "down"));
    ln_key("rc");
    for (i = 0u, k = 0u; i < 11u; i++) {
        if (was[i] != now_[i]) {
            ln_s(k++ == 0u ? "diff:" : ",");
            ln_s(usb0_post_names[i]);
        }
    }
    if (k == 0u) {
        ln_s("same");
    }
    ln_end();
    if (!last_up) {
        usb0_fail("link lost");
        return 0;
    }
    *w50_out = w50;
    return 1;
}

void usb_boot_run(void)
{
    uint32_t id = PCIE_RPI4_ALL_ONES, w50_0 = 0u, w50 = 0u, c0 = 0u, c1 = 0u, r0 = 0u, r1 = 0u, type, size = 0u, cmd0_r = 0u, cmd_r = 0u;
    uint64_t t0, first, t_id = 0u;
    int recA = 0, evA = 0, recB = 0, evB = 0, ev, cmd0_done = 0, sized = 0;
    char form = 'A';

    if (!usb0_b1_b4()) {
        return;
    }
    usb0_marker(5u, "vl805 id");                         /* B5 [P2:H6] */
    t0 = usbp_hw_now();
    first = t0;
    for (;;) {
        if (!cfg_rd(PCIE_RPI4_CFG_ID, &id)) {
            return;
        }
        t_id = usb0_us_since(t0);
        if (id != PCIE_RPI4_ALL_ONES || usb0_us_since(first) >= USB0_ID_MAX_US) {
            break;
        }
        usb0_wait_us(USB0_ID_POLL_US);
    }
    if (id != PCIE_RPI4_ALL_ONES && !cfg_rd(USB0_CFG_W50, &w50_0)) {
        return;
    }
    ln_begin("boot dev");
    ln_x8("id", id);
    ln_x8("w50pre", w50_0);
    ln_d("t_us", t_id);
    ln_end();
    if (id != USB0_VL805_ID) {
        usb0_fail(id == PCIE_RPI4_ALL_ONES ? "no device" : "not vl805");
        return;
    }
    if (!usb0_notify('A', USB0_REQ_A, w50_0, &recA, &evA, &w50)) {   /* B6: form A; form B only if A unrecognised or no evidence */
        return;
    }
    ev = evA;
    if (!recA || !evA) {
        form = 'B';
        if (!usb0_notify('B', USB0_REQ_B, w50_0, &recB, &evB, &w50)) {
            return;
        }
        ev = evB;
    }
    if (!ev) {
        usb0_fail("no firmware evidence");
        return;
    }
    usb0_marker(7u, "bar0");                             /* B7: Command 0 BEFORE the BAR is sized (A1.2; 89A1.11 (a.2)) */
    if (!cfg_wr(PCIE_RPI4_CFG_CMD, 0u) || !cfg_rd(PCIE_RPI4_CFG_CMD, &cmd0_r)) {
        return;
    }
    cmd0_done = 1;
    if (!cfg_rd(PCIE_RPI4_CFG_BAR0, &c0) || !cfg_rd(PCIE_RPI4_CFG_BAR1, &c1)) {
        goto bar_line_fail;
    }
    type = (c0 >> 1) & 3u;
    if (type == 2u) {
        if (!pcie_rpi4_cfg1_wr(PCIE_RPI4_CFG_BAR0, PCIE_RPI4_ALL_ONES) || !pcie_rpi4_cfg1_wr(PCIE_RPI4_CFG_BAR1, PCIE_RPI4_ALL_ONES)
            || !pcie_rpi4_cfg1_rd(PCIE_RPI4_CFG_BAR0, &r0) || !pcie_rpi4_cfg1_rd(PCIE_RPI4_CFG_BAR1, &r1)
            || !pcie_rpi4_cfg1_wr(PCIE_RPI4_CFG_BAR0, c0) || !pcie_rpi4_cfg1_wr(PCIE_RPI4_CFG_BAR1, c1)) {
            goto bar_link;
        }
        size = ~(r0 & 0xFFFFFFF0u) + 1u;
        sized = 1;
        if (r1 != PCIE_RPI4_ALL_ONES) {
            goto bar_size;
        }
    } else if (type == 0u) {
        if (!pcie_rpi4_cfg1_wr(PCIE_RPI4_CFG_BAR0, PCIE_RPI4_ALL_ONES) || !pcie_rpi4_cfg1_rd(PCIE_RPI4_CFG_BAR0, &r0)
            || !pcie_rpi4_cfg1_wr(PCIE_RPI4_CFG_BAR0, c0)) {
            goto bar_link;
        }
        size = ~(r0 & 0xFFFFFFF0u) + 1u;
        sized = 1;
    } else {
        ln_begin("boot bar0");
        ln_wr("cmd0", 0u, cmd0_r);
        ln_txt("pcie", "-");
        ln_txt("size", "-");
        ln_txt("cmd", "-");
        ln_end();
        usb0_fail("bar type");
        return;
    }
    if ((uint64_t)size > PCIE_RPI4_OUT_SIZE) {
        goto bar_size;
    }
    if (!pcie_rpi4_cfg1_wr(PCIE_RPI4_CFG_BAR0, (uint32_t)PCIE_RPI4_OUT_PCIE)
        || (type == 2u && !pcie_rpi4_cfg1_wr(PCIE_RPI4_CFG_BAR1, 0u))
        || !pcie_rpi4_cfg1_wr(PCIE_RPI4_CFG_CMD, PCIE_RPI4_CMD_MEM_MASTER)        /* memory space, bus master (not 0x146) */
        || !pcie_rpi4_cfg1_rd(PCIE_RPI4_CFG_CMD, &cmd_r)) {
        goto bar_link;
    }
    ln_begin("boot bar0");
    ln_wr("cmd0", 0u, cmd0_r);
    ln_x8("pcie", (uint32_t)PCIE_RPI4_OUT_PCIE);
    ln_x8("size", size);
    ln_x8("cmd", cmd_r);
    ln_end();
    usb0.step = 7u;                                      /* B7a: memory space and bus master both 1, read back (N-12) */
    if ((cmd_r & PCIE_RPI4_CMD_MEM_MASTER) != PCIE_RPI4_CMD_MEM_MASTER) {
        usb0_fail("cmd readback");
        return;
    }
#ifdef AM_CORES_USB_KBD
    /* KB-10.1: core 0 builds the two 256-byte tables (the units' argument) BEFORE B8's store-release of ctl.start; magic last (KB-4.5). Never on a FAIL path. */
    am_keymap_build(g_usb_cells.kbt.keymap, AM_KEYMAP_ISO);       /* the RP2040's form factor constant (firmware/rp2040/src/main.c:74) */
    am_hostmap_build(g_usb_cells.kbt.hostmap);
    g_usb_cells.kbt.form = (uint32_t)AM_KEYMAP_ISO;
    __atomic_store_n(&g_usb_cells.kbt.magic, USB_KBT_MAGIC, __ATOMIC_RELEASE);
#endif
#ifdef AM_CORES_USB_PTR
    {
        /* MJ-10.1: core 0 walks the stored descriptor ONCE (the call the RP2040 makes at init, main.c:513-514) into a local map and stores the table beside kbt's, BEFORE B8's
         * store-release of ctl.start: vid and pid from am_pad_quirk.h (the one source), maplen, the map's bytes, the state, and the magic LAST (MJ-4.3). Never on a FAIL path. */
        am_pad_map_t pmap;
        const uint8_t *pb = (const uint8_t *)&pmap;
        uint32_t pi;
        int ok = am_hid_descriptor_walk(am_pad_quirk_cpro_desc, AM_PAD_QUIRK_CPRO_DESC_LEN, &pmap) ? 1 : 0;

        for (pi = 0u; pi < (uint32_t)sizeof g_usb_cells.ptt.map; pi++) {
            g_usb_cells.ptt.map[pi] = pi < (uint32_t)sizeof pmap ? pb[pi] : 0u;
        }
        g_usb_cells.ptt.vid = AM_PAD_QUIRK_CPRO_VID;
        g_usb_cells.ptt.pid = AM_PAD_QUIRK_CPRO_PID;
        g_usb_cells.ptt.maplen = (uint32_t)sizeof pmap;
        g_usb_cells.ptt.state = ok ? 1u : 2u;
        __atomic_store_n(&g_usb_cells.ptt.magic, USB_PTT_MAGIC, __ATOMIC_RELEASE);
    }
#endif
    usb0_marker(8u, "start");                            /* B8: ctl filled, then stlr ctl.start = 1 */
    g_usb_cells.ctl.w50 = w50;
    g_usb_cells.ctl.form = form == 'A' ? 1u : 2u;
    g_usb_cells.ctl.xhci_cpu_base = PCIE_RPI4_OUT_CPU;
    g_usb_cells.ctl.bar_size = size;
    __atomic_store_n(&g_usb_cells.ctl.start, 1u, __ATOMIC_RELEASE);
    ln_begin("boot start=1");
    ln_end();
    usbp_hw_flush();
    return;
bar_size:
    ln_begin("boot bar0");
    ln_wr("cmd0", 0u, cmd0_r);
    ln_txt("pcie", "-");
    ln_x8("size", size);
    ln_txt("cmd", "-");
    ln_end();
    usb0_fail("bar size");
    return;
bar_link:
    ln_begin("boot bar0");
    ln_wr("cmd0", 0u, cmd0_r);
    ln_txt("pcie", "-");
    if (sized) {
        ln_x8("size", size);
    } else {
        ln_txt("size", "-");
    }
    ln_txt("cmd", "-");
    ln_end();
bar_line_fail:
    (void)cmd0_done;
    usb0_fail("link lost");
}

/* ---- the status field (spec 7.3) and CORE 0's DISABLE (6.12) ------------------------------------------------------------ */
static int usb0_read_stat(usb_stat_t *o)
{
    const usb_stat_t *st = &g_usb_cells.stat;
    uint32_t t, s0, s1, i;

    for (t = 0u; t < USB0_SEQ_TRIES; t++) {
        s0 = __atomic_load_n(&st->seq, __ATOMIC_ACQUIRE);
        if ((s0 & 1u) != 0u) {
            continue;
        }
        o->state = st->state;
        o->dead_why = st->dead_why;
        o->polls = st->polls;
        o->events = st->events;
        o->commands = st->commands;
        o->errors = st->errors;
        o->lost = st->lost;
        o->late = st->late;
        o->ttq = st->ttq;
        o->ndev = st->ndev;
        o->nhub = st->nhub;
        for (i = 0u; i < USB_SLOTS; i++) {
            o->xfer[i] = st->xfer[i];
            o->slot_id[i] = st->slot_id[i];
        }
#ifdef AM_CORES_USB_KBD
        for (i = 0u; i < USB_KB_N; i++) {
            o->kb[i] = st->kb[i];
        }
#endif
#ifdef AM_CORES_USB_PTR
        for (i = 0u; i < USB_PT_N; i++) {
            o->pt[i] = st->pt[i];                        /* R0574 (MJ-12.3): the pt and pd words ride the same seqlock snapshot; ks_on_status's one capture holds them: no main.c edit */
        }
#ifdef AM_CORES_USB_PAD
        for (i = 0u; i < USB_PX_N; i++) {
            o->px[i] = st->px[i];                        /* R0576 (OP-11.3): the px words in the same snapshot */
        }
#endif
#endif
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        s1 = __atomic_load_n(&st->seq, __ATOMIC_RELAXED);
        if (s0 == s1) {
            return 1;
        }
    }
    return 0;
}

#ifdef AM_CORES_USB_KBD
/* KB-13.3: the status line's captures, ONCE, at the start of ks_on_status and before its first uart0_puts (no drain can intervene): the stat snapshot (the seqlock,
 * retried until stable), then rd (core 0's own word), then wr (ldar); main.c reads wire_rd and the kbd_ words after. The printed values are these. */
static usb_stat_t usb0_kbst;
static int usb0_kbok;
static uint32_t usb0_kb_rd, usb0_kb_wr;
void usb0_kb_capture(void)
{
    usb0_kbok = __atomic_load_n(&g_usb_cells.ctl.start, __ATOMIC_ACQUIRE) == 1u && usb0_read_stat(&usb0_kbst);
    usb0_kb_rd = g_usb_cells.kbr.rd;
    usb0_kb_wr = __atomic_load_n(&g_usb_cells.kbw.wr, __ATOMIC_ACQUIRE);
}
uint32_t usb0_kb_cap_rd(void) { return usb0_kb_rd; }
uint32_t usb0_kb_cap_wr(void) { return usb0_kb_wr; }

/* KB-13.3's " kb:" tokens from the captured snapshot and the two live words */
static void usb0_kb_field(void)
{
    const uint32_t *k = usb0_kbst.kb;

    if (!usb0_kbok) {
        ln_s(" kb: -");
        return;
    }
    ln_s(" kb:");
    ln_d("rep", k[KB_REP]);
    ln_d("short", k[KB_SHORT]);
    ln_d("edge", k[KB_EDGE]);
    ln_d("fr", k[KB_FR]);
    ln_d("drop", k[KB_DROP]);
    ln_d("hold", k[KB_HOLD]);
    ln_key("idle"); ln_dec(k[KB_IDLE_OK]); ln_c('/'); ln_dec(k[KB_IDLE_STALL]); ln_c('/'); ln_dec(k[KB_IDLE_FAIL]);
    ln_key("prot"); ln_dec(k[KB_PROT_OK]); ln_c('/'); ln_dec(k[KB_PROT_STALL]); ln_c('/'); ln_dec(k[KB_PROT_FAIL]);
    ln_key("led"); ln_dec(k[KB_LED_SENT]); ln_c('/'); ln_dec(k[KB_LED_OK]); ln_c('/'); ln_dec(k[KB_LED_STALL]); ln_c('/'); ln_dec(k[KB_LED_FAIL]);
    ln_c('/'); ln_dec(k[KB_LED_LAST]);
    ln_key("mnt"); ln_dec(k[KB_MOUNT]); ln_c('/'); ln_dec(k[KB_UNMOUNT]);
    ln_d("skip", k[KB_SKIP]);
    ln_d("kbwr", k[KB_WR]);
    ln_d("wr", usb0_kb_wr);
    ln_d("rd", usb0_kb_rd);
}
#endif

#ifdef AM_CORES_USB_PTR
/* MJ-12.3's " pt:" and " pd:" tokens from the SAME captured snapshot (tests/target/FORMAT_NOTES.txt); a torn snapshot prints " pt: - pd: -" */
static void usb0_pt_field(void)
{
    const uint32_t *t = usb0_kbst.pt;

    if (!usb0_kbok) {
        ln_s(" pt: - pd: -");
#ifdef AM_CORES_USB_PAD
        ln_s(" px: -");                                   /* R0576: a torn snapshot prints no px word either */
#endif
        return;
    }
    ln_s(" pt:");
    ln_d("rep", t[PT_REP]);
    ln_d("short", t[PT_SHORT]);
    ln_d("lost", t[PT_LOST]);
    ln_d("fr", t[PT_FR]);
    ln_d("floor", t[PT_FLOOR]);
    ln_d("stat", t[PT_STAT]);
    ln_d("defer", t[PT_DEFER]);
    ln_d("drop", t[PT_DROP]);
    ln_d("hold", t[PT_HOLD]);
    ln_key("prot"); ln_dec(t[PT_PROT_OK]); ln_c('/'); ln_dec(t[PT_PROT_STALL]); ln_c('/'); ln_dec(t[PT_PROT_FAIL]);
    ln_key("mnt"); ln_dec(t[PT_MOUNT]); ln_c('/'); ln_dec(t[PT_UNMOUNT]);
    ln_d("skip", t[PT_SKIP]);
    ln_key("park"); ln_dec(t[PT_PARK]); ln_c('/'); ln_dec(t[PT_UNPARK]); ln_c('/'); ln_dec(t[PT_PDROP]);
    ln_s(" pd:");
    ln_d("rep", t[PD_REP]);
    ln_d("chg", t[PD_CHG]);
    ln_d("lost", t[PD_LOST]);
    ln_d("drop", t[PD_DROP]);
    ln_d("hold", t[PD_HOLD]);
    ln_key("mnt"); ln_dec(t[PD_MOUNT]); ln_c('/'); ln_dec(t[PD_UNMOUNT]);
    ln_d("unsup", t[PD_UNSUP]);
    ln_d("named", t[PD_NAMED]);
    ln_d("other", t[PD_OTHER]);
    ln_d("map", t[PD_MAP]);
#ifdef AM_CORES_USB_PAD
    {
        const uint32_t *x = usb0_kbst.px;                /* R0576 OP-11.3: " px:" after " pd:", from the SAME snapshot */
        ln_s(" px:");
        ln_d("walk", x[PX_WALK]);
        ln_d("drv", x[PX_DRV]);
        ln_d("notjoy", x[PX_NOTJOY]);
        ln_d("struct", x[PX_STRUCT]);
        ln_d("other", x[PX_OTHER]);
        ln_d("full", x[PX_FULL]);
        ln_key("mnt"); ln_dec(x[PX_MOUNT]); ln_c('/'); ln_dec(x[PX_UNMOUNT]);
        ln_d("rid", x[PX_RID]);
        ln_d("or", x[PX_OR]);
        ln_d("defer", x[PX_DEFER]);
        ln_d("flush", x[PX_FLUSH]);
        ln_d("coll", x[PX_COLL]);
        ln_d("dtmax", x[PX_DTMAX]);
        ln_d("prj", x[PX_PRJ]);
        ln_d("mfull", x[PX_MFULL]);
#ifdef AM_CORES_USB_PAD2
        ln_d("p2on", x[PX_P2ON]);                        /* R0578 (TP-7.12): the " px:" token grows by three values */
        ln_d("p2off", x[PX_P2OFF]);
        ln_d("p2sw", x[PX_P2SW]);
#endif
    }
#endif
}
#endif

void usb0_status_field(void)
{
    usb_stat_t st;
    uint32_t start = __atomic_load_n(&g_usb_cells.ctl.start, __ATOMIC_ACQUIRE), i, k;
    int ok;

    if (start != 1u) {
        usbp_hw_puts(" usb: st=none dev=0 hub=0 ev=0 cmd=0 err=0 lost=0 late=0 polls=0 ttq=0 stk=0 x=-");
    } else {
        ok = usb0_read_stat(&st);
        if (!ok) {
            usbp_hw_puts(" usb: torn");
        } else {
            ln_s(" usb: st=");
            ln_s(st.state == USB_ST_RUN ? "run" : st.state == USB_ST_DEAD ? "dead" : "start");
            ln_d("dev", st.ndev);
            ln_d("hub", st.nhub);
            ln_d("ev", st.events);
            ln_d("cmd", st.commands);
            ln_d("err", st.errors);
            ln_d("lost", st.lost);
            ln_d("late", st.late);
            ln_d("polls", st.polls);
            ln_d("ttq", st.ttq);
            ln_d("stk", usb0_hw_stack_hw());
            ln_key("x");
            for (i = 0u, k = 0u; i < USB_SLOTS; i++) {
                if (st.slot_id[i] != 0u) {
                    if (k++ != 0u) {
                        ln_c(',');
                    }
                    ln_dec(i);
                    ln_c(':');
                    ln_dec(st.xfer[i]);
                }
            }
            if (k == 0u) {
                ln_c('-');
            }
#ifdef AM_CORES_USB_KBD
            usb0_kb_field();
#endif
#ifdef AM_CORES_USB_PTR
            usb0_pt_field();
#endif
            usb0_ln[usb0_ln_n] = '\0';
            usbp_hw_puts(usb0_ln);                       /* the field itself: inline, after fc_status's flip block */
            usb0_ln_n = 0u;
            /* the triggers (6.12): (a) DEAD; (d) only with start = 1, polls equal at three consecutive untorn lines */
            if (!usb0.disable_due && st.state == USB_ST_DEAD) {
                usb0.disable_due = 1;
                usb0.why = "dead";
            }
            if (st.state != USB_ST_DEAD) {
                if (st.polls == usb0.polls_last) {
                    usb0.polls_same++;
                } else {
                    usb0.polls_same = 1u;
                }
                usb0.polls_last = st.polls;
                if (!usb0.disable_due && usb0.polls_same >= USB0_STALL_LINES) {
                    usb0.disable_due = 1;
                    usb0.why = "stalled";
                }
            }
            if (st.lost != usb0.lost_last) {             /* its line after the newline (usb0_after_status) */
                usb0.lost_last = st.lost;
                usb0.lost_due = 1;
                usb0.lost_n = st.lost;
            }
        }
        if (!usb0.disable_due && usb0_hw_core3_fault()) {   /* (c) */
            usb0.disable_due = 1;
            usb0.why = "fault";
        }
    }
}

/* the log drain (spec 7.3; ADR-0090 D14.3): whole record lines only while 1,024 bytes of UART room stay free, at most 512 bytes and
 * 16 records a call; then stlr tail */
static void usb0_drain(void)
{
    char line[USB0_LINE_CAP];
    uint32_t head = __atomic_load_n(&g_usb_cells.logw.head, __ATOMIC_ACQUIRE), tail = g_usb_cells.logr.tail, n, spent = 0u, recs = 0u;
    usb_rec_t r;
    const usb_rec_t *s;

    while (tail != head && recs < USB0_DRAIN_RECS) {
        s = &g_usb_cells.logw.rec[tail % USB_LOG_N];
        r.seq = s->seq; r.t_ms = s->t_ms; r.type = s->type; r.slot = s->slot; r.a = s->a;
        r.b = s->b; r.c = s->c; r.d = s->d; r.e = s->e; r.f = s->f;
        n = usb0_format_rec(&r, line, sizeof line);
        if (spent + n > USB0_DRAIN_BYTES || usb0_hw_tx_room() < USB0_ROOM_RESERVE + n) {
            break;
        }
        usbp_hw_puts(line);
        spent += n;
        recs++;
        tail++;
    }
    __atomic_store_n(&g_usb_cells.logr.tail, tail, __ATOMIC_RELEASE);
}

/* just after the status line's newline (guest.c; spec 3.3 (e), his G3-F1 a): the lost line, CORE 0's DISABLE when due and not done
 * (usb0_disable_try: "> D disable" and the flush after the link reads up, BEFORE the Command write, C3-6; else the pending line),
 * then the drain. Whole lines only here, so the status line is never split (ADR-0059 D3). */
void usb0_after_status(void)
{
    if (usb0.lost_due) {
        usb0.lost_due = 0;
        ln_begin("lost");
        ln_d("n", usb0.lost_n);
        ln_end();
    }
    if (usb0.disable_due && !usb0.disable_done) {
        usb0_disable_try();
    }
    usb0_drain();
}

#endif /* USB0_FMT_ONLY */
