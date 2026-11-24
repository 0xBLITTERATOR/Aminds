/*
 * usb_probe.c - R0567 (ADR-0089, RATIFIED by Francesco 2026-11-23, "a: ratifico (D1 a) (Recommended)"; releases/
 * R0567_USB_Board_Probe/specs/usb_probe.md revision 4): THE USB BOARD PROBE, P2 of Native USB Input. On core 0, once, at
 * initialisation (kernel_main, after the secondary release and before marker 5): the root complex read before it is touched, its
 * reset and configuration, the link, the VL805's identity and firmware word, the VideoCore notify (form A, then B only without
 * configuration-space evidence), BAR0, the xHCI's capability, operational, extended-capability and port registers, a controller
 * reset, the structures of ADR-0089 D4 handed over, Run, one No Op and one Enable Slot command through the event ring by polling,
 * Stop and the stop-and-disable; every result printed as the [USBP] lines of spec 7, whose meanings are fixed before the sitting
 * and judged on the host by tests/target/read_s1.py. Research only; built only with AMINDS_USB_PROBE.
 *
 * Every hardware touch goes through usb_probe_hw.h (the seam); the root complex's register work is pcie_rpi4.c's. Polling only:
 * USBCMD.INTE = 0, IMAN.IE = 0, nothing unmasked (ADR-0089 D7.2). 32-bit accesses only, 64-bit address registers low dword first
 * (D7.3). The xHCI layout and meaning are xHCI 1.2c's [PRIMARY]; the VL805's values are printed, never assumed (D7.1).
 *
 * The controller's DMA memory (ADR-0089 D4, option (a), the session's choice under his instruction, ratified): one static block of
 * 4 KiB pages in .bss, cacheable, maintained by hand - dc cvac before a structure is handed to the controller, dc civac before the
 * CPU reads what the controller may have written; read back after its clean and invalidate before the first hand-over.
 *
 * Revision 5 (ADR-0089 Amendment A1, RATIFIED by Francesco 2026-11-23: "a: ratifico (Recommended)", A1.11 (a) by "a: spegni sempre
 * (Recommended)"; spec revision 5), after sitting S1 FAILED: S0 reads SW_INIT_1 ALONE (A1.1); no root-complex offset other than SW_INIT_1
 * is accessed while its bit 1 (the bridge reset) may be set (A1.2; pcie_rpi4.c's reset guards the release, A1.3); the other registers
 * are read after the release (S1r), each behind its own marker, with their own durations (A1.4, A1.8); S5's check compares the Command
 * half (A1.5); isr_a on L1, L2, L3, L3r, L4 (A1.7); DISABLE runs on every FAIL once a notify was sent, and S8 writes the device's
 * Command register 0 before it sizes BAR0/BAR1 (A1.11 (a.1), (a.2)): the notify's handler sets Memory Space and Bus Master (S1: L8
 * 0x00100000, L9 0x00100146).
 *
 * The CPU-milestone documentation conventions do not apply here (no 68000 instruction, CCR formula, fallible-operation count, A7
 * aliasing or PC advancement is added: R0567 touches no machine state).
 */
#include "usb_probe.h"
#include "usb_probe_hw.h"
#include "pcie_rpi4.h"
#ifndef USBP_HOST_FAKE
#include "am_fb_rpi4.h"   /* am_fb_rpi4_probe_property, the one new mailbox function (ADR-0089 D6.3) */
#endif

#include <stdint.h>

/* ---- the DMA block (spec 4) ---------------------------------------------------------------------------------------------- */
#define USBP_PAGE        4096u
#define USBP_SP_RESERVE  128u      /* ADR-0089 D7.5 */
#define USBP_PAGES       (5u + USBP_SP_RESERVE)          /* 133 pages, 544,768 bytes */
#define USBP_PW          (USBP_PAGE / 4u)                /* dwords per page */
#define USBP_PG_DCBAA    0u
#define USBP_PG_SPARR    1u
#define USBP_PG_ERST     2u
#define USBP_PG_CR       3u
#define USBP_PG_ER       4u
#define USBP_PG_SP0      5u
#define USBP_CR_TRBS     16u       /* the command ring: 16 TRBs, TRB 15 a Link TRB (D7.5) */
#define USBP_ER_TRBS     64u       /* the event ring: 64 TRBs (Table 6-95 p.474: 16 to 4096) */
#define USBP_TRB_DW      4u
static volatile uint32_t usbp_dma[USBP_PAGES * USBP_PAGE / 4u] __attribute__((aligned(65536)));

/* ---- xHCI 1.2c registers [PRIMARY layout] -------------------------------------------------------------------------------- */
#define USBP_XB          PCIE_RPI4_OUT_CPU               /* BAR0 at PCIe OUT_PCIE = CPU OUT_CPU (spec 6.2) */
#define USBP_CAP_HCSP1   0x04u     /* Table 5-9 p.348 */
#define USBP_CAP_HCSP2   0x08u
#define USBP_CAP_HCSP3   0x0Cu
#define USBP_CAP_HCCP1   0x10u
#define USBP_CAP_DBOFF   0x14u
#define USBP_CAP_RTSOFF  0x18u
#define USBP_CAP_HCCP2   0x1Cu
#define USBP_CAP_MIN     0x20u     /* the capability block is 0x20 bytes (Table 5-9) [CONV for S8's validity test] */
#define USBP_OP_USBCMD   0x00u     /* Table 5-18 p.355 */
#define USBP_OP_USBSTS   0x04u
#define USBP_OP_PAGESIZE 0x08u
#define USBP_OP_CRCR     0x18u
#define USBP_OP_DCBAAP   0x30u
#define USBP_OP_CONFIG   0x38u
#define USBP_OP_PORTSC   0x400u    /* PORTSC n = OP + 0x400 + 0x10 * (n - 1) */
#define USBP_OP_PORT_STRIDE 0x10u
#define USBP_RT_IR0      0x20u     /* the primary interrupter (Table 5-35 p.389) */
#define USBP_IR_IMAN     0x00u
#define USBP_IR_ERSTSZ   0x08u
#define USBP_IR_ERSTBA   0x10u
#define USBP_IR_ERDP     0x18u
#define USBP_IR_SPAN     0x40u     /* rt + 0x40: the interrupter's registers lie inside the BAR (S9's refusal) */
#define USBP_CMD_RS      0x00000001u   /* Run/Stop (p.358) */
#define USBP_CMD_HCRST   0x00000002u   /* p.360 */
#define USBP_CMD_INTE    0x00000004u
#define USBP_CMD_HSEE    0x00000008u
#define USBP_STS_HCH     0x00000001u   /* HCHalted (p.362) */
#define USBP_STS_CNR     0x00000800u   /* Controller Not Ready, bit 11 (p.365) */
#define USBP_CONFIG_SLOTS 0x000000FFu  /* MaxSlotsEn (p.370) */
#define USBP_ERSTSZ_MASK 0x0000FFFFu
#define USBP_CRCR_RCS    0x00000001u   /* p.367 */
#define USBP_ERDP_EHB    0x00000008u   /* RW1C (p.394-395) */
#define USBP_ALL_ONES    PCIE_RPI4_ALL_ONES
/* TRBs (Table 6-86 p.464, 6-91 p.471, 6-59 p.450, 6-40..6-42 p.441-442) */
#define USBP_TRB_TYPE_SHIFT 10u
#define USBP_TRB_TYPE_MASK  0x3Fu
#define USBP_TRB_CYCLE   0x00000001u
#define USBP_TRB_TC      0x00000002u   /* the Link TRB's Toggle Cycle */
#define USBP_TRB_LINK    6u
#define USBP_TRB_ENSLOT  9u
#define USBP_TRB_NOOP    23u
#define USBP_TRB_CCE     33u
#define USBP_TRB_ST_SHIFT 16u      /* Enable Slot's Slot Type, 20:16 */
#define USBP_CC_SUCCESS  1u        /* Table 6-90 p.466 */
#define USBP_XCAP_MAX    32u
#define USBP_XCAP_PROTO  2u        /* Supported Protocol (Tables 7-6..7-9 p.480-481) */
#define USBP_MAX_PORTS   255u

/* ---- the notify and the board facts (ADR-0089 D6; spec 5.2) --------------------------------------------------------------- */
#define USBP_TAG_FW_REV     0x00000001u   /* "get firmware revision" (am_fb_rpi4.c's existing query's tag) */
#define USBP_TAG_BOARD_REV  0x00010002u   /* "get board revision" (E3) */
#define USBP_TAG_NOTIFY     0x00030058u   /* the VL805 notify [HYP] (D6.1) */
#define USBP_REQ_A          0u            /* form A: 0 in the tag's third word (D6.2) */
#define USBP_REQ_B          4u            /* form B: 4 */
#define USBP_MBOX_SUCCESS   0x80000000u   /* the overall response code */
#define USBP_TAG_RESP       0x80000000u   /* the tag's response bit (E2) */
#define USBP_FW_THRESHOLD   0x000138C0u   /* H9a/H9b's threshold (rpi-6.12.y xhci-pci.c:30) [HYP] */
#define USBP_ISR_A_SHIFT    8u            /* ISR_EL1.A (D8.3) */

/* ---- the bounds (ADR-0089, "Conventions declared") ------------------------------------------------------------------------ */
#define USBP_US_PER_S       1000000ull
#define USBP_MS             1000u
#define USBP_ID_POLL_US     USBP_MS                /* S6: 1 ms polls, up to 1,000 ms */
#define USBP_ID_MAX_US      (1000u * USBP_MS)
#define USBP_WATCH_POLL_US  10u                    /* S7: STATUS every 10 us for 1 ms after the reply */
#define USBP_WATCH_US       USBP_MS
#define USBP_WATCH_MORE_US  (100u * USBP_MS)       /* then every 1 ms up to 100 ms more */
#define USBP_CNR_MAX_US     (2000u * USBP_MS)      /* S8: CNR, 1 ms polls up to 2,000 ms */
#define USBP_HALT_MAX_US    (100u * USBP_MS)       /* S10, S13, DISABLE: HCH, 1 ms polls up to 100 ms */
#define USBP_HCRST_MAX_US   (1000u * USBP_MS)      /* S10: HCRST, 1 ms polls up to 1,000 ms */
#define USBP_RUN_MAX_US     (100u * USBP_MS)       /* S11 */
#define USBP_EV_POLL_US     10u                    /* S12, S13: event polls every 10 us */
#define USBP_CMD_MAX_US     (100u * USBP_MS)       /* S12: each command, 100 ms */
#define USBP_PORTS_EV_US    (100u * USBP_MS)       /* S13: 100 ms of event polling */
#define USBP_BAR_MAX        PCIE_RPI4_OUT_SIZE     /* S8: BAR0 refused above the outbound window's size */
#define USBP_NONE           (~0ull)

/* ---- the probe's state, reset at every run --------------------------------------------------------------------------------- */
typedef struct {
    uint32_t step;          /* the current step (the last marker) */
    uint64_t step_t0;       /* when it began */
    int done;               /* a FAIL has printed the RESULT */
    int cmd_written;        /* S8 wrote the VL805's Command register 0x6 */
    int notified;           /* revision 5 (A1.11 (a.1)): set immediately BEFORE the first notify's usbp_prop; every FAIL from here
                             * runs DISABLE (the handler sets the device's Memory Space and Bus Master) */
    int caplen_valid;       /* S8's validity test passed */
    uint32_t caplen, size, db, rt;
    char form;              /* 'A', or 'B' if S7 sent B */
    uint32_t isr_base;      /* L0's isr_a */
    int serror;             /* a checkpoint after L0 read 1 (with isr_base = 0) */
    uint32_t serror_step;
    uint32_t spb, ports, slottype_used;
    uint32_t deq, ccs;      /* the event ring's consumer */
    uint32_t rc_r[PCIE_RPI4_CFG_N];   /* S2's readbacks, for the RC POST comparison */
    uint32_t bus_r, mem_r, bcmd_r;    /* S5's */
} usbp_state_t;
static usbp_state_t usbp_st;

/* ---- the line builder (spec 7: "[USBP] " + keyword + space-separated key=value tokens) -------------------------------------- */
#define USBP_LN_CAP 192u
static char usbp_ln[USBP_LN_CAP + 2u];
static uint32_t usbp_ln_n;

static void ln_flush(void)
{
    usbp_ln[usbp_ln_n] = '\0';
    usbp_hw_puts(usbp_ln);
    usbp_ln_n = 0u;
}

static void ln_c(char c)
{
    usbp_ln[usbp_ln_n++] = c;
    if (usbp_ln_n >= USBP_LN_CAP) {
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

static void ln_key(const char *k)
{
    ln_c(' ');
    ln_s(k);
    ln_c('=');
}

static void ln_x8(const char *k, uint32_t v)  { ln_key(k); ln_hex(v, 8u); }
static void ln_x16(const char *k, uint64_t v) { ln_key(k); ln_hex(v, 16u); }
static void ln_d(const char *k, uint64_t v)   { ln_key(k); ln_dec(v); }
static void ln_txt(const char *k, const char *v) { ln_key(k); ln_s(v); }
static void ln_wr(const char *k, uint32_t w, uint32_t r)
{
    ln_key(k);
    ln_hex(w, 8u);
    ln_c('/');
    ln_hex(r, 8u);
}
static void ln_opt(const char *k, uint64_t v, uint32_t digits)   /* <value|none> */
{
    ln_key(k);
    if (v == USBP_NONE) {
        ln_s("none");
    } else if (digits == 0u) {
        ln_dec(v);
    } else {
        ln_hex(v, digits);
    }
}

static void ln_begin(const char *kw)
{
    ln_s("[USBP] ");
    ln_s(kw);
}

static void ln_end(void)
{
    ln_c('\n');
    ln_flush();
}

/* diff=<names,|none>: the names whose written and read values differ, comma-separated */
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

/* ---- time, checkpoints, markers, FAIL ------------------------------------------------------------------------------------- */
static uint64_t usbp_us_since(uint64_t t0)
{
    return (usbp_hw_now() - t0) * USBP_US_PER_S / usbp_hw_freq();
}

static void usbp_wait_us(uint64_t us)
{
    uint64_t t0 = usbp_hw_now();

    while (usbp_us_since(t0) < us) {
    }
}

/* an ISR_EL1 checkpoint (D8.3): bit 8; a 1 after L0's 0 is the first SError's step */
static uint32_t usbp_isr_a(void)
{
    uint32_t a = (usbp_hw_isr() >> USBP_ISR_A_SHIFT) & 1u;

    if (a != 0u && usbp_st.isr_base == 0u && !usbp_st.serror) {
        usbp_st.serror = 1;
        usbp_st.serror_step = usbp_st.step;
    }
    return a;
}

static void usbp_marker(uint32_t step, const char *text)
{
    usbp_st.step = step;
    ln_begin("> S");
    ln_dec(step);
    ln_c(' ');
    ln_s(text);
    ln_end();
    usbp_hw_flush();   /* before the step's first access: the last line of a hang names it (D8.1) */
    usbp_st.step_t0 = usbp_hw_now();
}

static void usbp_result(int pass, uint32_t step, const char *reason)
{
    uint32_t a = usbp_isr_a();   /* the RESULT line's own checkpoint */

    if (pass && usbp_st.serror) {
        pass = 0;
        step = usbp_st.serror_step;
        reason = "serror";
    }
    if (pass) {
        ln_begin("RESULT PASS");
    } else {
        ln_begin("RESULT FAIL step=S");
        ln_dec(step);
        ln_txt("reason", reason);
    }
    ln_d("isr_a", a);
    ln_d("isr_base", usbp_st.isr_base);
    ln_end();
    ln_begin("end");
    ln_end();
    usbp_hw_flush();
}

static void usbp_disable(void);

/* FAIL(n, reason) (spec 6.2): LF; DISABLE if a notify has been sent (revision 5, A1.11 (a.1)); L24's FAIL form; end */
static void usbp_fail(const char *reason)
{
    uint64_t t = usbp_us_since(usbp_st.step_t0);

    ln_begin("FAIL S");
    ln_dec(usbp_st.step);
    ln_txt("reason", reason);
    ln_d("t_us", t);
    ln_end();
    if (usbp_st.notified) {
        usbp_disable();
    }
    usbp_result(0, usbp_st.step, reason);
    usbp_st.done = 1;
}

/* ---- bus-1 accesses: the link checked before every one, else FAIL "link lost" without the access (spec 6.2) ----------------- */
static int cfg_rd(uint32_t off, uint32_t *v)
{
    if (!pcie_rpi4_cfg1_rd(off, v)) {
        usbp_fail("link lost");
        return 0;
    }
    return 1;
}

static int cfg_wr(uint32_t off, uint32_t v)
{
    if (!pcie_rpi4_cfg1_wr(off, v)) {
        usbp_fail("link lost");
        return 0;
    }
    return 1;
}

static int x_rd(uint32_t off, uint32_t *v)
{
    if (!pcie_rpi4_link_up()) {
        usbp_fail("link lost");
        return 0;
    }
    *v = usbp_hw_rd32(USBP_XB + off);
    return 1;
}

static int x_wr(uint32_t off, uint32_t v)
{
    if (!pcie_rpi4_link_up()) {
        usbp_fail("link lost");
        return 0;
    }
    usbp_hw_wr32(USBP_XB + off, v);
    return 1;
}

static int x_rmw(uint32_t off, uint32_t mask, uint32_t val, uint32_t *w, uint32_t *r)
{
    uint32_t c;

    if (!x_rd(off, &c)) {
        return 0;
    }
    *w = (c & ~mask) | (val & mask);
    return x_wr(off, *w) && x_rd(off, r);
}

/* poll an xHCI register every P up to B until (v & mask) == want, a read of all-ones counting as not met: 1 met, 0 bound, -1 FAIL */
static int x_poll(uint32_t off, uint32_t mask, uint32_t want, uint32_t every, uint32_t bound, uint32_t *v, uint64_t t0, uint64_t *t_us)
{
    uint64_t first = usbp_hw_now();

    for (;;) {
        if (!x_rd(off, v)) {
            return -1;
        }
        *t_us = usbp_us_since(t0);
        if (*v != USBP_ALL_ONES && (*v & mask) == want) {
            return 1;
        }
        if (usbp_us_since(first) >= bound) {
            return 0;
        }
        usbp_wait_us(every);
    }
}

/* ---- encoders and decoders (T-ENC includes this file and checks each against the spec's literals) --------------------------- */

/* S7's firmware-evidence rule (ADR-0089 D6.2; Gate 2 C-18): an all-ones id or w50 is an unsupported-request answer, never evidence */
static int usbp_evidence(uint32_t w50_0, uint32_t id, uint32_t w50)
{
    return id != USBP_ALL_ONES && w50 != USBP_ALL_ONES && (w50 != w50_0 || w50 >= USBP_FW_THRESHOLD);
}

/* pre=1: the word met the threshold before any notify (Gate 2 C-8) */
static int usbp_pre(uint32_t w50_0)
{
    return w50_0 >= USBP_FW_THRESHOLD && w50_0 != USBP_ALL_ONES;
}

static uint32_t usbp_trb_dw3(uint32_t type, uint32_t flags)
{
    return (type << USBP_TRB_TYPE_SHIFT) | flags;
}

static uint32_t usbp_noop_dw3(void)            { return usbp_trb_dw3(USBP_TRB_NOOP, USBP_TRB_CYCLE); }
static uint32_t usbp_enslot_dw3(uint32_t st)   { return usbp_trb_dw3(USBP_TRB_ENSLOT, USBP_TRB_CYCLE) | ((st & 0x1Fu) << USBP_TRB_ST_SHIFT); }
static uint32_t usbp_link_dw3(void)            { return usbp_trb_dw3(USBP_TRB_LINK, USBP_TRB_TC); }   /* cycle 0 */
static uint32_t usbp_crcr_lo(uint64_t cr)      { return (uint32_t)cr | USBP_CRCR_RCS; }
static uint32_t usbp_erdp_lo(uint64_t p)       { return (uint32_t)p | USBP_ERDP_EHB; }

typedef struct {
    uint32_t slots, intrs, ports, ist, erstmax, spb, spr, ac64, csz, ppc, xecp;
} usbp_caps_t;

/* Tables 5-10, 5-11, 5-13 (p.349-353) */
static void usbp_decode_caps(uint32_t hcs1, uint32_t hcs2, uint32_t hcc1, usbp_caps_t *c)
{
    c->slots = hcs1 & 0xFFu;
    c->intrs = (hcs1 >> 8) & 0x7FFu;
    c->ports = hcs1 >> 24;
    c->ist = hcs2 & 0xFu;
    c->erstmax = (hcs2 >> 4) & 0xFu;
    c->spb = (((hcs2 >> 21) & 0x1Fu) << 5) | ((hcs2 >> 27) & 0x1Fu);
    c->spr = (hcs2 >> 26) & 1u;
    c->ac64 = hcc1 & 1u;
    c->csz = (hcc1 >> 2) & 1u;
    c->ppc = (hcc1 >> 3) & 1u;
    c->xecp = hcc1 >> 16;
}

typedef struct {
    uint32_t major, minor, port, count, hso, ihi, hlc, blc, psic, slottype;
    char name[5];
} usbp_proto_t;

/* the Supported Protocol capability (Tables 7-6..7-9 p.480-481; Table 7-15 p.488) */
static void usbp_decode_proto(uint32_t d0, uint32_t d1, uint32_t d2, uint32_t d3, usbp_proto_t *p)
{
    uint32_t i;

    p->major = d0 >> 24;
    p->minor = (d0 >> 16) & 0xFFu;
    for (i = 0u; i < 4u; i++) {
        char ch = (char)((d1 >> (8u * i)) & 0xFFu);
        p->name[i] = (ch >= ' ' && ch <= '~') ? ch : '?';
    }
    p->name[4] = '\0';
    p->port = d2 & 0xFFu;
    p->count = (d2 >> 8) & 0xFFu;
    p->hso = (d2 >> 17) & 1u;
    p->ihi = (d2 >> 18) & 1u;
    p->hlc = (d2 >> 19) & 1u;
    p->blc = (d2 >> 20) & 1u;
    p->psic = (d2 >> 28) & 0xFu;
    p->slottype = d3 & 0x1Fu;
}

typedef struct {
    uint32_t code, slot;
    uint64_t ptr;
} usbp_cce_t;

/* the Command Completion Event (Tables 6-40..6-42, p.441-442) */
static void usbp_decode_cce(uint32_t d0, uint32_t d1, uint32_t d2, uint32_t d3, usbp_cce_t *e)
{
    e->code = d2 >> 24;
    e->slot = d3 >> 24;
    e->ptr = (((uint64_t)d1 << 32) | d0) & ~0xFull;
}

/* ---- the DMA block's pages ------------------------------------------------------------------------------------------------ */
static volatile uint32_t *usbp_page(uint32_t pg)
{
    return &usbp_dma[pg * USBP_PW];
}

static uint64_t usbp_page_pa(uint32_t pg)
{
    return usbp_hw_pa(usbp_page(pg));
}

/* ---- DISABLE (spec 6.2; ADR-0089 D8.4; Gate 2 B-3, C-16, C-17): two halves, each guarded, never a FAIL ---------------------------- */
static void usbp_disable(void)
{
    uint64_t t0 = usbp_hw_now(), first;
    const char *why = "none", *hch = "skipped";
    int rs = 0, cmd_ok = 0;
    uint32_t sts = 0u, cmd = 0u, w = 0u, r = 0u, op = usbp_st.caplen;

    /* (1) THE MMIO HALF, its guard evaluated in order; the first clause that fails names why= and no later access is made */
    if (!pcie_rpi4_link_up()) {
        why = "link";
    } else if (!usbp_st.caplen_valid) {
        why = "caplen";
    } else if ((sts = usbp_hw_rd32(USBP_XB + op + USBP_OP_USBSTS)) == USBP_ALL_ONES) {
        why = "unreadable";
    } else if ((sts & USBP_STS_CNR) != 0u) {
        why = "cnr";
    } else if ((cmd = usbp_hw_rd32(USBP_XB + op + USBP_OP_USBCMD)) == USBP_ALL_ONES) {
        why = "unreadable";
    } else if ((cmd & USBP_CMD_HCRST) != 0u) {
        why = "hcrst";
    } else {
        rs = 1;
        w = (usbp_hw_rd32(USBP_XB + op + USBP_OP_USBCMD) & ~USBP_CMD_RS);   /* rmw(USBCMD, 0x1, 0) */
        usbp_hw_wr32(USBP_XB + op + USBP_OP_USBCMD, w);
        (void)usbp_hw_rd32(USBP_XB + op + USBP_OP_USBCMD);
        first = usbp_hw_now();
        for (;;) {
            sts = usbp_hw_rd32(USBP_XB + op + USBP_OP_USBSTS);
            if (sts != USBP_ALL_ONES && (sts & USBP_STS_HCH) != 0u) {
                hch = "1";
                break;
            }
            if (usbp_us_since(first) >= USBP_HALT_MAX_US) {
                hch = (sts == USBP_ALL_ONES) ? "unreadable" : "timeout";   /* all-ones is unreadable, never HCH = 1 */
                break;
            }
            usbp_wait_us(USBP_MS);
        }
    }
    /* (2) THE CONFIGURATION HALF, whenever a notify has been sent (revision 5, A1.11 (a.1)): memory space and bus master off, the
     * link checked first (pcie_rpi4_cfg1_wr); with the link down no configuration access is made and LD prints cmd=link-lost */
    w = 0u;
    if (pcie_rpi4_cfg1_wr(PCIE_RPI4_CFG_CMD, w) && pcie_rpi4_cfg1_rd(PCIE_RPI4_CFG_CMD, &r)) {
        cmd_ok = 1;
    }
    ln_begin("disable");
    ln_txt("rs", rs ? "0" : "skipped");
    ln_txt("why", why);
    ln_txt("hch", hch);
    if (cmd_ok) {
        ln_wr("cmd", w, r);
    } else {
        ln_txt("cmd", "link-lost");
    }
    ln_d("t_us", usbp_us_since(t0));
    ln_end();
}

/* ---- the event ring (S12; xHCI 4.9.4 p.162-164, E19): one pass ------------------------------------------------------------- */
/* takes events while the TRB at deq reads the same twice and its cycle bit is ccs; prints L19 for each; with stop_at_cce, stops after
 * the first Command Completion Event and returns it; writes ERDP once after a pass that moved deq. Returns -1 on a FAIL. */
static int usbp_ev_pass(int stop_at_cce, int *got, usbp_cce_t *cce)
{
    volatile uint32_t *er = usbp_page(USBP_PG_ER);
    uint32_t a[USBP_TRB_DW], b[USBP_TRB_DW], i, took = 0u, ir0 = usbp_st.rt + USBP_RT_IR0;
    uint64_t erdp;

    *got = 0;
    for (;;) {
        volatile uint32_t *t = &er[usbp_st.deq * USBP_TRB_DW];
        int same = 1;

        usbp_hw_civac(t, 16u);
        for (i = 0u; i < USBP_TRB_DW; i++) {
            a[i] = t[i];
        }
        usbp_hw_civac(t, 16u);
        for (i = 0u; i < USBP_TRB_DW; i++) {
            b[i] = t[i];
            if (a[i] != b[i]) {
                same = 0;
            }
        }
        if (!same || (a[3] & USBP_TRB_CYCLE) != usbp_st.ccs) {
            break;   /* torn (not taken this pass), or not yet written */
        }
        ln_begin("ev");
        ln_d("idx", usbp_st.deq);
        ln_d("type", (a[3] >> USBP_TRB_TYPE_SHIFT) & USBP_TRB_TYPE_MASK);
        ln_x8("d0", a[0]);
        ln_x8("d1", a[1]);
        ln_x8("d2", a[2]);
        ln_x8("d3", a[3]);
        ln_end();
        took++;
        usbp_st.deq++;
        if (usbp_st.deq == USBP_ER_TRBS) {
            usbp_st.deq = 0u;
            usbp_st.ccs ^= 1u;
        }
        if (stop_at_cce && ((a[3] >> USBP_TRB_TYPE_SHIFT) & USBP_TRB_TYPE_MASK) == USBP_TRB_CCE) {
            usbp_decode_cce(a[0], a[1], a[2], a[3], cce);
            *got = 1;
            break;
        }
    }
    if (took != 0u) {   /* never two equal ERDP writes in a row (p.164): written only after a pass that moved deq */
        erdp = usbp_page_pa(USBP_PG_ER) + 16u * usbp_st.deq;
        if (!x_wr(ir0 + USBP_IR_ERDP, usbp_erdp_lo(erdp)) || !x_wr(ir0 + USBP_IR_ERDP + 4u, (uint32_t)(erdp >> 32))) {
            return -1;
        }
    }
    return (int)took;
}

/* one command: the TRB written, cleaned, then the doorbell; the first CCE ends the wait (S12). 1 done, 0 timeout, -1 FAIL */
static int usbp_command(uint32_t idx, uint32_t dw3, usbp_cce_t *cce, uint64_t *t_us)
{
    volatile uint32_t *trb = &usbp_page(USBP_PG_CR)[idx * USBP_TRB_DW];
    uint64_t t0, first;
    int got;

    trb[0] = 0u;
    trb[1] = 0u;
    trb[2] = 0u;
    trb[3] = dw3;
    usbp_hw_clean(trb, 16u);                         /* CPU -> controller, BEFORE the doorbell (D4.3) */
    if (!x_wr(usbp_st.db + 0u, 0u)) {                /* doorbell 0, target 0: the command ring (Table 5-43 p.396) */
        return -1;
    }
    t0 = usbp_hw_now();
    first = t0;
    for (;;) {
        if (usbp_ev_pass(1, &got, cce) < 0) {
            return -1;
        }
        if (got) {
            *t_us = usbp_us_since(t0);
            return 1;
        }
        if (usbp_us_since(first) >= USBP_CMD_MAX_US) {
            return 0;
        }
        usbp_wait_us(USBP_EV_POLL_US);
    }
}

/* ---- S7's NOTIFY(form, req) (ADR-0089 D6; spec 6, S7) ------------------------------------------------------------------- */
static const char *const usbp_post_names[] = { "bar2", "bar2hi", "win0lo", "win0hi", "bl", "bh", "lh", "miscctl", "bus", "mem", "cmd" };

static int usbp_notify(char form, uint32_t req, const char *reason, uint32_t w50_0, int *recognised, int *evidence)
{
    static const uint32_t post_off[] = { PCIE_RPI4_RC_BAR2_LO, PCIE_RPI4_RC_BAR2_HI, PCIE_RPI4_WIN0_LO, PCIE_RPI4_WIN0_HI,
                                         PCIE_RPI4_BASE_LIMIT, PCIE_RPI4_BASE_HI, PCIE_RPI4_LIMIT_HI, PCIE_RPI4_MISC_CTRL,
                                         PCIE_RPI4_CFG_BUS, PCIE_RPI4_CFG_MEM, PCIE_RPI4_CFG_CMD };
    uint32_t code = 0u, tagw = 0u, val = 0u, status = 0u, id = 0u, cmd = 0u, w50 = 0u, i;
    uint32_t was[11], now_[11];
    uint64_t t0, rt, tr, el, first, t_down = USBP_NONE, t_up = USBP_NONE;
    int up, last_up = 1;
    const char *link;

    *evidence = 0;
    usbp_marker(7u, form == 'A' ? "notify A" : "notify B");
    usbp_st.notified = 1;   /* revision 5 (A1.11 (a.1); Gate 2 attempt 2 C-4): BEFORE the message, matching G1's "past M(S7 notify A)" */
    t0 = usbp_hw_now();
    (void)usbp_prop(USBP_TAG_NOTIFY, req, pcie_rpi4_cfg_index(1u, 0u, 0u), &code, &tagw, &val);   /* the device address 0x0010_0000 */
    rt = usbp_us_since(t0);
    *recognised = (code == USBP_MBOX_SUCCESS) && ((tagw & USBP_TAG_RESP) != 0u);
    /* THE LINK WATCH (Gate 2 C-2 (b)): STATUS every 10 us for 1 ms from the reply; if down at the mark, every 1 ms up to 100 ms more */
    tr = usbp_hw_now();
    for (;;) {
        status = pcie_rpi4_rd(PCIE_RPI4_STATUS);
        el = usbp_us_since(tr);
        up = (status & PCIE_RPI4_STATUS_LINK) == PCIE_RPI4_STATUS_LINK;
        if (!up) {
            if (t_down == USBP_NONE) {
                t_down = el;
            }
            t_up = USBP_NONE;
        } else if (t_down != USBP_NONE && t_up == USBP_NONE) {
            t_up = el;
        }
        last_up = up;
        if (el >= USBP_WATCH_US) {
            break;
        }
        usbp_wait_us(USBP_WATCH_POLL_US);
    }
    if (!last_up) {
        first = usbp_hw_now();
        for (;;) {
            status = pcie_rpi4_rd(PCIE_RPI4_STATUS);
            if ((status & PCIE_RPI4_STATUS_LINK) == PCIE_RPI4_STATUS_LINK) {
                t_up = usbp_us_since(tr);
                last_up = 1;
                break;
            }
            if (usbp_us_since(first) >= USBP_WATCH_MORE_US) {
                break;
            }
            usbp_wait_us(USBP_MS);
        }
    }
    link = (t_down == USBP_NONE) ? "up" : (last_up ? "bounced" : "down");
    if (last_up) {   /* no bus-1 access without the link (Gate 2 N-4) */
        if (!cfg_rd(PCIE_RPI4_CFG_ID, &id) || !cfg_rd(PCIE_RPI4_CFG_CMD, &cmd) || !cfg_rd(0x50u, &w50)) {
            return 0;
        }
        *evidence = usbp_evidence(w50_0, id, w50);
    }
    ln_begin("notify");
    ln_key("form");
    ln_c(form);
    ln_d("req", req);
    if (reason != 0) {
        ln_txt("reason", reason);
    }
    ln_x8("code", code);
    ln_x8("tag", tagw);
    ln_x8("val", val);
    ln_d("rt_us", rt);
    ln_d("recognised", (uint64_t)*recognised);
    ln_txt("link", link);
    ln_opt("t_down_us", t_down, 0u);
    ln_opt("t_up_us", t_up, 0u);
    ln_x8("status", status);
    ln_opt("id", last_up ? id : USBP_NONE, 8u);
    ln_opt("cmd", last_up ? cmd : USBP_NONE, 8u);
    ln_opt("w50", last_up ? w50 : USBP_NONE, 8u);
    ln_opt("evidence", last_up ? (uint64_t)*evidence : USBP_NONE, 0u);
    ln_d("pre", (uint64_t)usbp_pre(w50_0));
    ln_d("isr_a", usbp_isr_a());
    ln_end();
    if (!last_up) {
        usbp_fail("link lost");
        return 0;
    }
    /* RC POST (Gate 2 C-2 (a)): the windows and the bridge re-read and compared with S2/S5's readbacks; a difference is a FINDING */
    was[0] = usbp_st.rc_r[2];  was[1] = usbp_st.rc_r[3];  was[2] = usbp_st.rc_r[7];  was[3] = usbp_st.rc_r[8];
    was[4] = usbp_st.rc_r[9];  was[5] = usbp_st.rc_r[10]; was[6] = usbp_st.rc_r[11]; was[7] = usbp_st.rc_r[0];
    was[8] = usbp_st.bus_r;    was[9] = usbp_st.mem_r;    was[10] = usbp_st.bcmd_r;
    ln_begin("rc post");
    ln_key("form");
    ln_c(form);
    for (i = 0u; i < 11u; i++) {
        now_[i] = pcie_rpi4_rd(post_off[i]);
        ln_x8(usbp_post_names[i], now_[i]);
    }
    ln_diff(usbp_post_names, was, now_, 11u);
    ln_end();
    return 1;
}

/* ---- the probe ------------------------------------------------------------------------------------------------------------ */
static const char *const usbp_cfg_names[PCIE_RPI4_CFG_N] = { "miscctl", "bar1", "bar2", "bar2hi", "bar3", "linkcap", "idval3", "win0lo",
                                                             "win0hi", "bl", "bh", "lh", "vreg1" };

/* S1r's reads, in A1.4's order (the root port's three header dwords last) */
#define USBP_S1R_N 7u
static const char *const usbp_s1r_marker[USBP_S1R_N] = { "rd rev", "rd status", "rd hdbg", "rd miscctl", "rd id", "rd class", "rd hdr" };
static const char *const usbp_s1r_name[USBP_S1R_N] = { "rev", "status", "hdbg", "miscctl", "id", "class", "hdr" };
static const uint32_t usbp_s1r_off[USBP_S1R_N] = { PCIE_RPI4_REVISION, PCIE_RPI4_STATUS, PCIE_RPI4_HARD_DEBUG, PCIE_RPI4_MISC_CTRL,
                                                   PCIE_RPI4_CFG_ID, PCIE_RPI4_CFG_CLASS, PCIE_RPI4_CFG_HDR };

static void usbp_s0_to_s5(void)
{
    uint32_t fw = 0u, fwc = 0u, fwt = 0u, rev = 0u, rvc = 0u, rvt = 0u, i, v, s1r[USBP_S1R_N];
    uint64_t t0, d;
    pcie_rpi4_reset_t rs;
    pcie_rpi4_cfg_t cf;
    pcie_rpi4_link_t lk;
    pcie_rpi4_ssc_t ss;
    pcie_rpi4_bridge_t br;
    uint32_t bw[3], brr[3], bdw[3], bdr[3];
    static const char *const bridge_names[3] = { "bus", "mem", "cmd" };

    /* S0 - board facts, the DMA window, the root complex read before it is touched (U10) */
    ln_begin("start r0567");
    ln_x16("rc", PCIE_RPI4_RC_BASE);
    ln_x16("xb", USBP_XB);
    ln_x16("dma", usbp_hw_pa(usbp_dma));
    ln_d("dma_len", sizeof usbp_dma);
    ln_d("cntfrq", usbp_hw_freq());
    usbp_st.isr_base = (usbp_hw_isr() >> USBP_ISR_A_SHIFT) & 1u;   /* the baseline (Gate 2 C-6) */
    ln_d("isr_a", usbp_st.isr_base);
    ln_end();
    usbp_st.step_t0 = usbp_hw_now();
    if (!usbp_hw_dma_ok(usbp_hw_pa(usbp_dma), sizeof usbp_dma)) {
        usbp_fail("dma window");
        return;
    }
    (void)usbp_prop(USBP_TAG_FW_REV, 0u, 0u, &fwc, &fwt, &fw);
    (void)usbp_prop(USBP_TAG_BOARD_REV, 0u, 0u, &rvc, &rvt, &rev);
    ln_begin("board");
    ln_x8("fw", fw);
    ln_x8("fw_code", fwc);
    ln_x8("fw_tag", fwt);
    ln_x8("rev", rev);
    ln_x8("rev_code", rvc);
    ln_x8("rev_tag", rvt);
    ln_d("isr_a", usbp_isr_a());   /* revision 5 (A1.7): after the DMA check and the two mailbox calls */
    ln_end();
    /* revision 5 (A1.1): SW_INIT_1 ALONE, read before it is touched (U10, for an SD-card handover); no branch on its value */
    usbp_marker(0u, "rd swinit");
    t0 = usbp_hw_now();
    v = pcie_rpi4_rd(PCIE_RPI4_SW_INIT_1);
    d = usbp_hw_now_sync() - t0;   /* the read's own duration, its second timestamp after a DSB (A1.8) */
    ln_begin("rc pre");
    ln_x8("swinit", v);
    ln_d("t_us", d * USBP_US_PER_S / usbp_hw_freq());
    ln_d("isr_a", usbp_isr_a());
    ln_end();

    /* S1 - reset; the release guarded by its own readback (pcie_rpi4_reset, A1.3) */
    usbp_marker(1u, "reset");
    pcie_rpi4_reset(&rs);
    ln_begin("rc reset");
    ln_x8("swinit", rs.swinit);
    if (rs.released) {
        ln_x8("hdbg", rs.hdbg);
    } else {
        ln_txt("hdbg", "none");   /* bit 1 still 1: HARD_DEBUG was not touched */
    }
    ln_d("ok", rs.released && (rs.swinit & (PCIE_RPI4_SW_INIT_BRIDGE | PCIE_RPI4_SW_INIT_PERST)) == PCIE_RPI4_SW_INIT_PERST
               && (rs.hdbg & PCIE_RPI4_HARD_DEBUG_IDDQ) == 0u);
    ln_d("isr_a", usbp_isr_a());
    ln_end();
    if (!rs.released) {
        usbp_fail("bridge reset");   /* no other root-complex access; no DISABLE (no notify has been sent) */
        return;
    }

    /* S1r - the root complex read after its release (A1.4): each read behind its own marker, the header dwords last; INFO only */
    d = 0u;
    for (i = 0u; i < USBP_S1R_N; i++) {
        usbp_marker(1u, usbp_s1r_marker[i]);
        t0 = usbp_hw_now();
        s1r[i] = pcie_rpi4_rd(usbp_s1r_off[i]);
        d += usbp_hw_now_sync() - t0;
    }
    ln_begin("rc released");
    for (i = 0u; i < USBP_S1R_N; i++) {
        ln_x8(usbp_s1r_name[i], s1r[i]);
    }
    ln_d("t_us", d * USBP_US_PER_S / usbp_hw_freq());
    ln_d("isr_a", usbp_isr_a());
    ln_end();

    /* S2 - the root complex's own block */
    usbp_marker(2u, "rc cfg");
    pcie_rpi4_configure(&cf);
    for (i = 0u; i < PCIE_RPI4_CFG_N; i++) {
        usbp_st.rc_r[i] = cf.r[i];
    }
    ln_begin("rc cfg");
    for (i = 0u; i < PCIE_RPI4_CFG_N; i++) {
        ln_wr(usbp_cfg_names[i], cf.w[i], cf.r[i]);
    }
    ln_x8("status", cf.status);
    ln_txt("mode", (cf.status & PCIE_RPI4_STATUS_PORT) != 0u ? "rc" : "ep");
    ln_diff(usbp_cfg_names, cf.w, cf.r, PCIE_RPI4_CFG_N);
    ln_d("isr_a", usbp_isr_a());   /* revision 5 (A1.7) */
    ln_end();
    if ((cf.status & PCIE_RPI4_STATUS_PORT) == 0u) {
        usbp_fail("endpoint");
        return;
    }

    /* S3 - the link */
    usbp_marker(3u, "perst release");
    pcie_rpi4_perst_release(&lk);
    ln_begin("link");
    ln_d("up", (uint64_t)lk.up);
    ln_d("t_us", lk.t_us);
    ln_x8("status", lk.status);
    ln_d("isr_a", usbp_isr_a());
    ln_end();
    if (!lk.up) {
        usbp_fail("link down");
        return;
    }

    /* S4 - spread spectrum (never a FAIL) and the link status */
    usbp_marker(4u, "ssc");
    pcie_rpi4_ssc(&ss);
    ln_begin("ssc");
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

    /* S5 - the bridge header (never a FAIL) */
    usbp_marker(5u, "bridge");
    pcie_rpi4_bridge(&br);
    usbp_st.bus_r = br.bus_r;
    usbp_st.mem_r = br.mem_r;
    usbp_st.bcmd_r = br.cmd_r;
    bw[0] = br.bus_w; brr[0] = br.bus_r;
    bw[1] = br.mem_w; brr[1] = br.mem_r;
    bw[2] = br.cmd_w; brr[2] = br.cmd_r;
    ln_begin("bridge");
    ln_x8("id", br.id);
    ln_x8("class", br.cls);
    ln_x8("hdr", br.hdr);
    for (i = 0u; i < 3u; i++) {
        ln_wr(bridge_names[i], bw[i], brr[i]);   /* the full w/r printed */
        bdw[i] = bw[i];
        bdr[i] = brr[i];
    }
    /* revision 5 (A1.5): cmd is compared on its Command half only (PCIE_RPI4_CMD_HALF): the probe compares the register it wrote, not
     * the Status half it did not mean to set (S1: Status bit 4 read 1) */
    bdw[2] &= PCIE_RPI4_CMD_HALF;
    bdr[2] &= PCIE_RPI4_CMD_HALF;
    ln_diff(bridge_names, bdw, bdr, 3u);
    ln_end();
}

static void usbp_s6_to_s8(void)
{
    uint32_t id = USBP_ALL_ONES, cls = 0u, hdr = 0u, b0 = 0u, b1 = 0u, cmd = 0u, w50_0 = 0u, w60 = 0u;
    uint32_t c0 = 0u, c1 = 0u, r0 = 0u, r1 = 0u, type, size, d, sts, bar0_r = 0u, bar1_w, bar1_r = 0u, cmd_r = 0u, cmd0_r = 0u;
    uint64_t t0, first, t_id = 0u, t_cnr = 0u;
    int recA = 0, evA = 0, recB = 0, evB = 0, ev, alive, pr;

    /* S6 - the VL805 before the notify */
    usbp_marker(6u, "vl805 id");
    t0 = usbp_hw_now();
    first = t0;
    for (;;) {
        if (!cfg_rd(PCIE_RPI4_CFG_ID, &id)) {
            return;
        }
        t_id = usbp_us_since(t0);
        if (id != USBP_ALL_ONES || usbp_us_since(first) >= USBP_ID_MAX_US) {
            break;
        }
        usbp_wait_us(USBP_ID_POLL_US);
    }
    if (!cfg_rd(PCIE_RPI4_CFG_CLASS, &cls) || !cfg_rd(PCIE_RPI4_CFG_HDR, &hdr) || !cfg_rd(PCIE_RPI4_CFG_BAR0, &b0)
        || !cfg_rd(PCIE_RPI4_CFG_BAR1, &b1) || !cfg_rd(PCIE_RPI4_CFG_CMD, &cmd) || !cfg_rd(0x50u, &w50_0)
        || !cfg_rd(0x60u, &w60)) {
        return;
    }
    ln_begin("vl805 pre");
    ln_x8("id", id);
    ln_d("t_us", t_id);
    ln_x8("class", cls);
    ln_x8("hdr", hdr);
    ln_x8("bar0", b0);
    ln_x8("bar1", b1);
    ln_x8("cmd", cmd);
    ln_x8("w50", w50_0);
    ln_x8("w60", w60);
    ln_d("pre", (uint64_t)usbp_pre(w50_0));
    ln_d("isr_a", usbp_isr_a());
    ln_end();
    if (id == USBP_ALL_ONES) {
        usbp_fail("no device");
        return;
    }

    /* S7 - the notify: form A; form B only if A was unrecognised or left no configuration-space evidence */
    usbp_st.form = 'A';
    if (!usbp_notify('A', USBP_REQ_A, 0, w50_0, &recA, &evA)) {
        return;
    }
    ev = evA;
    if (!recA || !evA) {
        usbp_st.form = 'B';
        if (!usbp_notify('B', USBP_REQ_B, !recA ? "unrecognised" : "no-evidence", w50_0, &recB, &evB)) {
            return;
        }
        ev = evB;
    }
    if (!ev) {   /* NO READ OF THE CONTROLLER'S MEMORY SPACE has been made, and none is made without evidence (Gate 2 C-3) */
        usbp_fail("no firmware evidence");
        return;
    }

    /* S8 - BAR0, the controller alive */
    usbp_marker(8u, "bar0");
    /* revision 5 (A1.11 (a.2) [CONV], beyond Linux, which clears only memory and I/O decode while sizing and restores the old value):
     * the device's Command register written 0 - memory decode and bus master off - and read back BEFORE the BAR is sized; a readback
     * with bits 1-2 set is printed (cmd0 on L11), not a FAIL; the 0x6 write after BAR0 is placed is unchanged */
    if (!cfg_wr(PCIE_RPI4_CFG_CMD, 0u) || !cfg_rd(PCIE_RPI4_CFG_CMD, &cmd0_r)) {
        return;
    }
    if (!cfg_rd(PCIE_RPI4_CFG_BAR0, &c0) || !cfg_rd(PCIE_RPI4_CFG_BAR1, &c1)) {
        return;
    }
    type = (c0 >> 1) & 3u;
    if (type == 2u) {
        if (!cfg_wr(PCIE_RPI4_CFG_BAR0, USBP_ALL_ONES) || !cfg_wr(PCIE_RPI4_CFG_BAR1, USBP_ALL_ONES) || !cfg_rd(PCIE_RPI4_CFG_BAR0, &r0)
            || !cfg_rd(PCIE_RPI4_CFG_BAR1, &r1) || !cfg_wr(PCIE_RPI4_CFG_BAR0, c0) || !cfg_wr(PCIE_RPI4_CFG_BAR1, c1)) {
            return;
        }
        if (r1 != USBP_ALL_ONES) {
            usbp_fail("bar size");   /* 4 GB or more */
            return;
        }
    } else if (type == 0u) {
        if (!cfg_wr(PCIE_RPI4_CFG_BAR0, USBP_ALL_ONES) || !cfg_rd(PCIE_RPI4_CFG_BAR0, &r0) || !cfg_wr(PCIE_RPI4_CFG_BAR0, c0)) {
            return;
        }
    } else {
        usbp_fail("bar type");
        return;
    }
    size = ~(r0 & 0xFFFFFFF0u) + 1u;
    if ((uint64_t)size > USBP_BAR_MAX) {
        usbp_fail("bar size");
        return;
    }
    if (!cfg_wr(PCIE_RPI4_CFG_BAR0, (uint32_t)PCIE_RPI4_OUT_PCIE)) {
        return;
    }
    bar1_w = c1;
    if (type == 2u) {
        bar1_w = 0u;
        if (!cfg_wr(PCIE_RPI4_CFG_BAR1, 0u)) {
            return;
        }
    }
    if (!cfg_wr(PCIE_RPI4_CFG_CMD, PCIE_RPI4_CMD_MEM_MASTER)) {   /* memory space, bus master (ADR-0089 D7.4) */
        return;
    }
    usbp_st.cmd_written = 1;
    if (!cfg_rd(PCIE_RPI4_CFG_BAR0, &bar0_r) || !cfg_rd(PCIE_RPI4_CFG_BAR1, &bar1_r) || !cfg_rd(PCIE_RPI4_CFG_CMD, &cmd_r)) {
        return;
    }
    usbp_st.size = size;
    usbp_marker(8u, "xhci alive");
    if (!x_rd(0x00u, &d)) {
        return;
    }
    usbp_st.caplen = d & 0xFFu;
    /* VALIDITY FIRST (Gate 2 C-9, B-5): an all-ones dword gives caplen 0xFF, and XB + 0xFF + 4 would be an unaligned access to
     * Device memory, which MAY be an Alignment fault (DDI 0487 M.d B2.8.2) */
    usbp_st.caplen_valid = usbp_st.caplen >= USBP_CAP_MIN && (usbp_st.caplen % 4u) == 0u && (d >> 16) != 0x0000u && (d >> 16) != 0xFFFFu;
    alive = 0;
    pr = 0;
    if (usbp_st.caplen_valid) {
        pr = x_poll(usbp_st.caplen + USBP_OP_USBSTS, USBP_STS_CNR, 0u, USBP_MS, USBP_CNR_MAX_US, &sts, usbp_hw_now(), &t_cnr);
        if (pr < 0) {
            return;
        }
        alive = (pr == 1);
    }
    ln_begin("xhci");
    ln_key("form");
    ln_c(usbp_st.form);
    ln_wr("cmd0", 0u, cmd0_r);   /* revision 5 (A1.11 (a.2)): the pre-sizing write and its readback */
    ln_d("bar0_size", size);
    ln_wr("bar0", (uint32_t)PCIE_RPI4_OUT_PCIE, bar0_r);
    ln_wr("bar1", bar1_w, bar1_r);
    ln_wr("cmd", PCIE_RPI4_CMD_MEM_MASTER, cmd_r);
    ln_key("caplen");
    ln_hex(usbp_st.caplen, 2u);
    ln_key("hciver");
    ln_hex(d >> 16, 4u);
    if (!usbp_st.caplen_valid) {
        ln_txt("cnr_us", "notpolled");
    } else if (alive) {
        ln_d("cnr_us", t_cnr);
    } else {
        ln_txt("cnr_us", "timeout");
    }
    ln_d("alive", (uint64_t)alive);
    ln_end();
    if (!alive) {
        usbp_fail("controller silent");
        return;
    }
}

static void usbp_s9_s10(void)
{
    uint32_t c[7], op[6], v, i, n, off, d0, d1, d2, d3, next, w, r, sts, cmd;
    uint64_t t, t0;
    usbp_caps_t cp;
    usbp_proto_t pp;
    int pr, found2 = 0;
    static const uint32_t cap_off[7] = { USBP_CAP_HCSP1, USBP_CAP_HCSP2, USBP_CAP_HCSP3, USBP_CAP_HCCP1, USBP_CAP_DBOFF, USBP_CAP_RTSOFF,
                                         USBP_CAP_HCCP2 };
    static const char *const cap_name[7] = { "hcs1", "hcs2", "hcs3", "hcc1", "dboff", "rtsoff", "hcc2" };
    static const uint32_t op_off[6] = { USBP_OP_USBCMD, USBP_OP_USBSTS, USBP_OP_PAGESIZE, USBP_OP_CRCR, USBP_OP_DCBAAP, USBP_OP_CONFIG };
    static const char *const op_name[6] = { "usbcmd", "usbsts", "pagesize", "crcr", "dcbaap", "config" };
    uint32_t o = usbp_st.caplen;

    /* S9 - the dumps, and the refusals before any controller write */
    usbp_marker(9u, "caps");
    for (i = 0u; i < 7u; i++) {
        if (!x_rd(cap_off[i], &c[i])) {
            return;
        }
    }
    usbp_decode_caps(c[0], c[1], c[3], &cp);
    usbp_st.db = c[4] & ~0x3u;
    usbp_st.rt = c[5] & ~0x1Fu;
    usbp_st.spb = cp.spb;
    usbp_st.ports = cp.ports;
    ln_begin("caps");
    for (i = 0u; i < 7u; i++) {
        ln_x8(cap_name[i], c[i]);
    }
    ln_d("slots", cp.slots);
    ln_d("intrs", cp.intrs);
    ln_d("ports", cp.ports);
    ln_d("ist", cp.ist);
    ln_d("erstmax", cp.erstmax);
    ln_d("spb", cp.spb);
    ln_d("spr", cp.spr);
    ln_d("ac64", cp.ac64);
    ln_d("csz", cp.csz);
    ln_d("ppc", cp.ppc);
    ln_key("xecp");
    ln_hex(cp.xecp, 4u);
    ln_end();
    for (i = 0u; i < 6u; i++) {
        if (!x_rd(o + op_off[i], &op[i])) {
            return;
        }
    }
    ln_begin("op");
    for (i = 0u; i < 6u; i++) {
        ln_x8(op_name[i], op[i]);
    }
    ln_end();
    if ((op[2] & 1u) == 0u) {
        usbp_fail("pagesize");
        return;
    }
    if (cp.slots == 0u) {
        usbp_fail("slots");
        return;
    }
    if (cp.spb > USBP_SP_RESERVE) {
        usbp_fail("scratchpad");
        return;
    }
    if (cp.ports == 0u || cp.ports > USBP_MAX_PORTS || usbp_st.db >= usbp_st.size || usbp_st.rt + USBP_IR_SPAN > usbp_st.size) {
        usbp_fail("offsets");
        return;
    }
    usbp_marker(9u, "xcap");
    n = 0u;
    usbp_st.slottype_used = 0u;
    off = cp.xecp << 2;
    while (cp.xecp != 0u && n < USBP_XCAP_MAX && off < usbp_st.size) {
        if (!x_rd(off, &d0) || !x_rd(off + 4u, &d1) || !x_rd(off + 8u, &d2) || !x_rd(off + 12u, &d3)) {
            return;
        }
        n++;
        ln_begin("xcap");
        ln_d("n", n);
        ln_d("id", d0 & 0xFFu);
        ln_key("off");
        ln_hex(off, 4u);
        ln_x8("d0", d0);
        ln_x8("d1", d1);
        ln_x8("d2", d2);
        ln_x8("d3", d3);
        if ((d0 & 0xFFu) == USBP_XCAP_PROTO) {
            usbp_decode_proto(d0, d1, d2, d3, &pp);
            ln_d("major", pp.major);
            ln_d("minor", pp.minor);
            ln_txt("name", pp.name);
            ln_d("port", pp.port);
            ln_d("count", pp.count);
            ln_d("hso", pp.hso);
            ln_d("ihi", pp.ihi);
            ln_d("hlc", pp.hlc);
            ln_d("blc", pp.blc);
            ln_d("psic", pp.psic);
            ln_d("slottype", pp.slottype);
            if (pp.major == 2u && !found2) {
                found2 = 1;
                usbp_st.slottype_used = pp.slottype;
            }
        }
        ln_end();
        next = (d0 >> 8) & 0xFFu;
        if (next == 0u) {
            break;
        }
        off += next << 2;
    }
    ln_begin("xcap end");
    ln_d("n", n);
    ln_d("slottype_used", usbp_st.slottype_used);
    ln_end();
    usbp_marker(9u, "ports");
    ln_begin("ports pre");
    ln_d("n", cp.ports);
    for (i = 1u; i <= cp.ports; i++) {
        char k[8];
        uint32_t m = 0u, x = i;
        char b[4];
        uint32_t bn = 0u;

        if (!x_rd(o + USBP_OP_PORTSC + USBP_OP_PORT_STRIDE * (i - 1u), &v)) {
            return;
        }
        k[m++] = 'p';
        do {
            b[bn++] = (char)('0' + (int)(x % 10u));
            x /= 10u;
        } while (x != 0u);
        while (bn > 0u) {
            k[m++] = b[--bn];
        }
        k[m] = '\0';
        ln_x8(k, v);
    }
    ln_end();

    /* S10 - controller reset (xHCI p.360, E18) */
    usbp_marker(10u, "hcrst");
    if (!x_rd(o + USBP_OP_USBSTS, &sts)) {
        return;
    }
    if ((sts & USBP_STS_HCH) == 0u) {
        if (!x_rmw(o + USBP_OP_USBCMD, USBP_CMD_RS, 0u, &w, &r)) {
            return;
        }
        pr = x_poll(o + USBP_OP_USBSTS, USBP_STS_HCH, USBP_STS_HCH, USBP_MS, USBP_HALT_MAX_US, &sts, usbp_hw_now(), &t);
        if (pr < 0) {
            return;
        }
        if (pr == 0) {
            usbp_fail("halt");
            return;
        }
    }
    if (!x_rmw(o + USBP_OP_USBCMD, USBP_CMD_HCRST, USBP_CMD_HCRST, &w, &r)) {
        return;
    }
    t0 = usbp_hw_now();
    for (;;) {   /* no other Operational or Runtime write meanwhile */
        if (!x_rd(o + USBP_OP_USBCMD, &cmd) || !x_rd(o + USBP_OP_USBSTS, &sts)) {
            return;
        }
        t = usbp_us_since(t0);
        if ((cmd & USBP_CMD_HCRST) == 0u && (sts & USBP_STS_CNR) == 0u) {
            break;
        }
        if (t >= USBP_HCRST_MAX_US) {
            usbp_fail("reset");
            return;
        }
        usbp_wait_us(USBP_MS);
    }
    ln_begin("hcrst");
    ln_d("t_us", t);
    ln_x8("usbcmd", cmd);
    ln_x8("usbsts", sts);
    ln_end();
}

static void usbp_s11_to_s13(void)
{
    volatile uint32_t *dcbaa = usbp_page(USBP_PG_DCBAA), *sparr = usbp_page(USBP_PG_SPARR), *erst = usbp_page(USBP_PG_ERST);
    volatile uint32_t *cr = usbp_page(USBP_PG_CR);
    uint64_t p_dcbaa = usbp_page_pa(USBP_PG_DCBAA), p_sparr = usbp_page_pa(USBP_PG_SPARR), p_erst = usbp_page_pa(USBP_PG_ERST);
    uint64_t p_cr = usbp_page_pa(USBP_PG_CR), p_er = usbp_page_pa(USBP_PG_ER), sp, t, t0, first;
    uint32_t i, k, w, r, sts, o = usbp_st.caplen, ir0 = usbp_st.rt + USBP_RT_IR0;
    uint32_t want[12], got[12];
    static const char *const rb_names[4] = { "dcbaa0", "sparr0", "erst0", "link" };
    uint32_t rbw[4], rbr[4];
    usbp_cce_t ce;
    int pr, g;

    /* S11 - the structures, the registers, Run */
    usbp_marker(11u, "mem");
    for (i = 0u; i < USBP_PAGES * USBP_PW; i++) {
        usbp_dma[i] = 0u;   /* volatile 32-bit stores: never a memset (spec 1) */
    }
    sp = usbp_st.spb > 0u ? p_sparr : 0u;
    dcbaa[0] = (uint32_t)sp;
    dcbaa[1] = (uint32_t)(sp >> 32);
    dcbaa[2] = 0u;
    dcbaa[3] = 0u;
    for (k = 0u; k < usbp_st.spb; k++) {
        uint64_t pg = usbp_page_pa(USBP_PG_SP0 + k);

        sparr[2u * k] = (uint32_t)pg;
        sparr[2u * k + 1u] = (uint32_t)(pg >> 32);
    }
    cr[(USBP_CR_TRBS - 1u) * USBP_TRB_DW + 0u] = (uint32_t)p_cr;
    cr[(USBP_CR_TRBS - 1u) * USBP_TRB_DW + 1u] = (uint32_t)(p_cr >> 32);
    cr[(USBP_CR_TRBS - 1u) * USBP_TRB_DW + 2u] = 0u;
    cr[(USBP_CR_TRBS - 1u) * USBP_TRB_DW + 3u] = usbp_link_dw3();
    erst[0] = (uint32_t)p_er;
    erst[1] = (uint32_t)(p_er >> 32);
    erst[2] = USBP_ER_TRBS;
    erst[3] = 0u;
    usbp_hw_civac(usbp_dma, (uint32_t)sizeof usbp_dma);   /* from here the CPU holds no line of the block */
    ln_begin("mem");
    ln_x16("dcbaa", p_dcbaa);
    ln_x16("sparr", p_sparr);
    ln_d("sp", usbp_st.spb);
    ln_x16("cr", p_cr);
    ln_x16("er", p_er);
    ln_x16("erst", p_erst);
    ln_end();
    /* READBACK (ADR-0089 D4.3; Gate 2 C-1): each load refills from memory after the civac */
    want[0] = (uint32_t)sp;    want[1] = (uint32_t)(sp >> 32);
    want[2] = usbp_st.spb > 0u ? (uint32_t)usbp_page_pa(USBP_PG_SP0) : 0u;
    want[3] = usbp_st.spb > 0u ? (uint32_t)(usbp_page_pa(USBP_PG_SP0) >> 32) : 0u;
    want[4] = (uint32_t)p_er;  want[5] = (uint32_t)(p_er >> 32); want[6] = USBP_ER_TRBS; want[7] = 0u;
    want[8] = (uint32_t)p_cr;  want[9] = (uint32_t)(p_cr >> 32); want[10] = 0u;         want[11] = usbp_link_dw3();
    got[0] = dcbaa[0]; got[1] = dcbaa[1];
    got[2] = sparr[0]; got[3] = sparr[1];
    for (i = 0u; i < 4u; i++) {
        got[4u + i] = erst[i];
        got[8u + i] = cr[(USBP_CR_TRBS - 1u) * USBP_TRB_DW + i];
    }
    for (i = 0u; i < 4u; i++) {
        rbw[i] = 0u;
        rbr[i] = 0u;
    }
    for (i = 0u; i < 2u; i++) {
        rbr[0] |= want[i] ^ got[i];
        rbr[1] |= want[2u + i] ^ got[2u + i];
    }
    for (i = 0u; i < 4u; i++) {
        rbr[2] |= want[4u + i] ^ got[4u + i];
        rbr[3] |= want[8u + i] ^ got[8u + i];
    }
    ln_begin("mem readback");
    ln_x16("dcbaa0", ((uint64_t)got[1] << 32) | got[0]);
    ln_x16("sparr0", ((uint64_t)got[3] << 32) | got[2]);
    ln_key("erst0");
    for (i = 0u; i < 4u; i++) {
        if (i != 0u) {
            ln_c('/');
        }
        ln_hex(got[4u + i], 8u);
    }
    ln_key("link");
    for (i = 0u; i < 4u; i++) {
        if (i != 0u) {
            ln_c('/');
        }
        ln_hex(got[8u + i], 8u);
    }
    ln_diff(rb_names, rbw, rbr, 4u);   /* a name where any written dword differs from its readback */
    ln_end();
    if ((rbr[0] | rbr[1] | rbr[2] | rbr[3]) != 0u) {
        usbp_fail("mem readback");   /* nothing handed over */
        return;
    }
    /* the registers (no Operational write before CNR = 0 holds: S10 ended on CNR = 0) */
    if (!x_rmw(o + USBP_OP_CONFIG, USBP_CONFIG_SLOTS, 1u, &w, &r)                            /* MaxSlotsEn 1 (p.370) */
        || !x_wr(o + USBP_OP_DCBAAP, (uint32_t)p_dcbaa) || !x_wr(o + USBP_OP_DCBAAP + 4u, (uint32_t)(p_dcbaa >> 32))   /* low first */
        || !x_wr(o + USBP_OP_CRCR, usbp_crcr_lo(p_cr)) || !x_wr(o + USBP_OP_CRCR + 4u, (uint32_t)(p_cr >> 32))      /* RCS = 1 */
        || !x_wr(ir0 + USBP_IR_IMAN, 0u)                                                      /* IE 0; IP (RW1C) written 0 */
        || !x_rmw(ir0 + USBP_IR_ERSTSZ, USBP_ERSTSZ_MASK, 1u, &w, &r)                        /* ERSTSZ 1 */
        || !x_wr(ir0 + USBP_IR_ERDP, (uint32_t)p_er) || !x_wr(ir0 + USBP_IR_ERDP + 4u, (uint32_t)(p_er >> 32))       /* DESI 0, EHB 0 */
        || !x_wr(ir0 + USBP_IR_ERSTBA, (uint32_t)p_erst) || !x_wr(ir0 + USBP_IR_ERSTBA + 4u, (uint32_t)(p_erst >> 32))) {   /* last */
        return;
    }
    usbp_st.deq = 0u;
    usbp_st.ccs = 1u;
    usbp_marker(11u, "run");
    if (!x_rmw(o + USBP_OP_USBCMD, USBP_CMD_RS | USBP_CMD_INTE | USBP_CMD_HSEE, USBP_CMD_RS, &w, &r)) {   /* R/S 1, INTE 0, HSEE 0 */
        return;
    }
    pr = x_poll(o + USBP_OP_USBSTS, USBP_STS_HCH, 0u, USBP_MS, USBP_RUN_MAX_US, &sts, usbp_hw_now(), &t);
    if (pr < 0) {
        return;
    }
    if (pr == 0) {
        usbp_fail("run");
        return;
    }
    ln_begin("run");
    ln_d("t_us", t);
    ln_x8("usbsts", sts);
    ln_d("isr_a", usbp_isr_a());
    ln_end();

    /* S12 - the round trip: No Op, then Enable Slot */
    usbp_marker(12u, "noop");
    pr = usbp_command(0u, usbp_noop_dw3(), &ce, &t);
    if (pr < 0) {
        return;
    }
    if (pr == 0) {
        usbp_fail("noop timeout");
        return;
    }
    ln_begin("noop");
    ln_d("code", ce.code);
    ln_d("slot", ce.slot);
    ln_x16("ptr", ce.ptr);
    ln_d("t_us", t);
    ln_end();
    if (ce.code != USBP_CC_SUCCESS) {
        usbp_fail("noop code");
        return;
    }
    usbp_marker(12u, "enslot");
    pr = usbp_command(1u, usbp_enslot_dw3(usbp_st.slottype_used), &ce, &t);
    if (pr < 0) {
        return;
    }
    if (pr == 0) {
        usbp_fail("enslot timeout");
        return;
    }
    ln_begin("enslot");
    ln_d("code", ce.code);
    ln_d("slot", ce.slot);
    ln_x16("ptr", ce.ptr);
    ln_d("t_us", t);
    ln_end();
    if (ce.code != USBP_CC_SUCCESS) {
        usbp_fail("enslot code");
        return;
    }

    /* S13 - the ports after Run, Stop, the verdict */
    usbp_marker(13u, "ports");
    first = usbp_hw_now();
    for (;;) {
        if (usbp_ev_pass(0, &g, &ce) < 0) {
            return;
        }
        if (usbp_us_since(first) >= USBP_PORTS_EV_US) {
            break;
        }
        usbp_wait_us(USBP_EV_POLL_US);
    }
    ln_begin("ports post");
    ln_d("n", usbp_st.ports);
    for (i = 1u; i <= usbp_st.ports; i++) {
        char key[8];
        uint32_t m = 0u, x = i, v;
        char b[4];
        uint32_t bn = 0u;

        if (!x_rd(o + USBP_OP_PORTSC + USBP_OP_PORT_STRIDE * (i - 1u), &v)) {
            return;
        }
        key[m++] = 'p';
        do {
            b[bn++] = (char)('0' + (int)(x % 10u));
            x /= 10u;
        } while (x != 0u);
        while (bn > 0u) {
            key[m++] = b[--bn];
        }
        key[m] = '\0';
        ln_x8(key, v);
    }
    ln_end();
    usbp_marker(13u, "stop");
    if (!x_rmw(o + USBP_OP_USBCMD, USBP_CMD_RS, 0u, &w, &r)) {
        return;
    }
    t0 = usbp_hw_now();
    pr = x_poll(o + USBP_OP_USBSTS, USBP_STS_HCH, USBP_STS_HCH, USBP_MS, USBP_HALT_MAX_US, &sts, t0, &t);
    if (pr < 0) {
        return;
    }
    ln_begin("stop");
    if (pr == 1) {
        ln_d("t_us", t);
    } else {
        ln_txt("t_us", "timeout");   /* a finding for P3, not a FAIL */
    }
    ln_x8("usbsts", sts);
    ln_end();
    usbp_disable();   /* both halves under their guards: bus mastering off at the end of every run */
    usbp_result(1, 13u, "");
}

#ifndef USBP_HOST_FAKE
/* THE ONE MAILBOX BINDING (spec 5.1, 10.3; Gate 2 B-2, N-7): the probe's only caller of the property mailbox, the only caller of
 * am_fb_rpi4_probe_property (tests/check_flip_mbox.sh M2, M9 (b)); on the host the fake defines it */
int usbp_prop(uint32_t tag, uint32_t req_word, uint32_t value_in, uint32_t *code, uint32_t *tag_word, uint32_t *value_out)
{
    return am_fb_rpi4_probe_property(tag, req_word, value_in, code, tag_word, value_out);
}
#endif

void usb_probe_run(void)
{
    uint32_t i;

    /* every field reset by a plain store (a structure assignment could become a memcpy call; spec 1) */
    usbp_st.step = 0u;
    usbp_st.step_t0 = usbp_hw_now();
    usbp_st.done = 0;
    usbp_st.cmd_written = 0;
    usbp_st.notified = 0;
    usbp_st.caplen_valid = 0;
    usbp_st.caplen = 0u;
    usbp_st.size = 0u;
    usbp_st.db = 0u;
    usbp_st.rt = 0u;
    usbp_st.form = 'A';
    usbp_st.isr_base = 0u;
    usbp_st.serror = 0;
    usbp_st.serror_step = 0u;
    usbp_st.spb = 0u;
    usbp_st.ports = 0u;
    usbp_st.slottype_used = 0u;
    usbp_st.deq = 0u;
    usbp_st.ccs = 1u;
    for (i = 0u; i < PCIE_RPI4_CFG_N; i++) {
        usbp_st.rc_r[i] = 0u;
    }
    usbp_st.bus_r = 0u;
    usbp_st.mem_r = 0u;
    usbp_st.bcmd_r = 0u;
    usbp_ln_n = 0u;
    usbp_s0_to_s5();
    if (usbp_st.done) {
        return;
    }
    usbp_s6_to_s8();
    if (usbp_st.done) {
        return;
    }
    usbp_s9_s10();
    if (usbp_st.done) {
        return;
    }
    usbp_s11_to_s13();
}
