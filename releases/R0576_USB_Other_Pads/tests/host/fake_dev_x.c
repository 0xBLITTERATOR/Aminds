/*
 * fake_dev_u.c - R0568 Gate 3 (spec revision 5, 11.1): the device models - a LS boot keyboard (3/1/1 and 3/0/0), a LS boot mouse
 * (3/1/2), the Competition Pro (FS, 0079:181C, bMaxPacketSize0 64, 3/0/0; variant D drops off the bus at its report-descriptor request,
 * variant A answers it), the hubs' device side, a device with an IAD and unknown descriptor types, a device with a short interface
 * descriptor, one with bMaxPacketSize0 7, one whose configuration is 3,000 bytes, a keyboard with a third HID interface; each STALLs
 * unknown requests; THE DEVICE TOGGLE (C-1). VIDs and PIDs other than the Competition Pro's are the fake's own [CONV].
 * Revision 6 (B9, ADR-0090 A2.8): F4, the FS receiver DK_RECV (3151:4011, S2's VID:PID and its two logged interfaces #24-#25 [OBS]; the
 * third interface's triple and endpoint the fake's own [CONV]; its configuration 84 bytes, S2's #23), conforming by default to HID 1.11
 * Appendix F.3 (if0 completes a report at every Interval when polled: bInterval 1 at FS = 1 ms), the keys on the interface a scenario
 * field names, a NAK variant; DK_HID5 (five HID interfaces, N40); DK_HIDBIG (a HS HID device with a 1,024-byte interrupt IN, N46).
 * Model in force: Opus 5.5.
 */
/*
 * fake_dev_x.c - R0576 Gate 3 (T-PADGLUE, T-WIRE-PAD, T-CELLS-PA): a COPY of R0574's fake_dev_p.c (releases/R0574_USB_Mouse_Joystick/tests/host, NOT edited), extended with ONE device kind,
 * DK_XPAD (fake_x.h): a FS HID device of one to three interfaces whose class triples, report descriptors (TYPED bytes, the test's corpus), endpoint sizes, VID:PID, report-descriptor STALL
 * and "leaves the bus at this interface's report-descriptor request" are the test's table fx[] (by the scenario's device index); its reports are SCRIPTED (fk_report), as R0574's pad.
 * Everything else is R0574's model unchanged (the additions are marked "R0576").
 * R0574's header follows.
 */
#include "fake_x.h"
#include "usb_host.h"

#include <string.h>

int fu_hub_dev(int h);
int fu_hub_nports(int h);
int fu_hub_proto(int h);
int fu_hub_bint(int h);
int fu_dev_spec_keys(int d);
int fu_dev_spec_nak(int d);

fx_dev_t fx[FU_MAXDEV];                             /* R0576: the DK_XPAD table, by the scenario's device index */
static const fx_dev_t *fx_cur = &fx[0];             /* R0576: the DK_XPAD device being answered */
int fk_specdev(int spec);
static int fx_spec_of(int d) { int i; for (i = 0; i < fu_sc->ndev; i++) if (fk_specdev(i) == d) return i; return 0; }

static uint32_t put_dev(uint8_t *b, int kind, int hubproto, int ident2)
{
    uint16_t vid = 0x1209u, pid = 0x0001u;
    uint8_t cls = 0u, sub = 0u, proto = 0u, mps0 = 8u;
    uint16_t bcd = 0x0110u;

    switch (kind) {
    case DK_HUB_HS: vid = 0x2109u; pid = 0x3431u; cls = HUB_CLASS; proto = (uint8_t)hubproto; mps0 = 64u; bcd = 0x0210u; break;
    case DK_HUB_FS: vid = 0x1209u; pid = 0x0606u; cls = HUB_CLASS; mps0 = 64u; break;
    case DK_KBD: case DK_KBD3: case DK_KBD2: vid = 0x1209u; pid = 0x0001u; break;
    case DK_MOUSE: vid = 0x1209u; pid = 0x0002u; break;
    case DK_PRO: vid = ident2 ? 0x0738u : 0x0079u; pid = ident2 ? 0x2217u : 0x181Cu; mps0 = 64u; break;   /* R0574: S2b #35 [OBS], the identity it came back as */
    case DK_MOUSE8: vid = 0x1209u; pid = 0x0012u; break;
    case DK_MOUSE2: vid = 0x1209u; pid = 0x0013u; break;
    case DK_GEN3: vid = 0x1209u; pid = 0x0010u; mps0 = 64u; break;
    case DK_MPS7: pid = 0x0007u; mps0 = 7u; break;
    case DK_IAD: pid = 0x0003u; cls = 0xEFu; sub = 2u; proto = 1u; break;
    case DK_SHORT: pid = 0x0004u; break;
    case DK_CFG3000: pid = 0x0005u; break;
    case DK_RECV: vid = 0x3151u; pid = 0x4011u; mps0 = 64u; bcd = 0x0200u; break;      /* S2's #23 [OBS] */
    case DK_HID5: pid = 0x0009u; mps0 = 64u; break;
    case DK_MIXKP: pid = 0x0020u; mps0 = 64u; break;       /* R0574 N-4 */
    case DK_MIXPK: pid = 0x0021u; mps0 = 64u; break;
    case DK_HIDBIG: pid = 0x0008u; mps0 = 64u; bcd = 0x0200u; break;
    case DK_XPAD: vid = fx_cur->vid; pid = fx_cur->pid; mps0 = 64u; break;      /* R0576: the test's identity */
    default: break;
    }
    b[0] = 18u; b[1] = DT_DEVICE; b[2] = (uint8_t)bcd; b[3] = (uint8_t)(bcd >> 8); b[4] = cls; b[5] = sub; b[6] = proto; b[7] = mps0;
    b[8] = (uint8_t)vid; b[9] = (uint8_t)(vid >> 8); b[10] = (uint8_t)pid; b[11] = (uint8_t)(pid >> 8); b[12] = 0u; b[13] = 1u;
    b[14] = 0u; b[15] = 0u; b[16] = 0u; b[17] = 1u;
    return 18u;
}

static uint32_t put_if(uint8_t *b, uint32_t n, int ifn, int c, int s, int p, int short_if)
{
    b[n + 0] = short_if ? 8u : 9u; b[n + 1] = DT_INTERFACE; b[n + 2] = (uint8_t)ifn; b[n + 3] = 0u; b[n + 4] = 1u;
    b[n + 5] = (uint8_t)c; b[n + 6] = (uint8_t)s; b[n + 7] = (uint8_t)p;
    if (short_if) return n + 8u;
    b[n + 8] = 0u;
    return n + 9u;
}

static uint32_t put_hid(uint8_t *b, uint32_t n, int rdlen)
{
    b[n + 0] = 9u; b[n + 1] = DT_HID; b[n + 2] = 0x11u; b[n + 3] = 0x01u; b[n + 4] = 0u; b[n + 5] = 1u; b[n + 6] = DT_HID_REPORT;
    b[n + 7] = (uint8_t)rdlen; b[n + 8] = (uint8_t)(rdlen >> 8);
    return n + 9u;
}

static uint32_t put_ep(uint8_t *b, uint32_t n, int addr, int mps, int bint)
{
    b[n + 0] = 7u; b[n + 1] = DT_ENDPOINT; b[n + 2] = (uint8_t)addr; b[n + 3] = EPATTR_INT; b[n + 4] = (uint8_t)mps;
    b[n + 5] = (uint8_t)(mps >> 8); b[n + 6] = (uint8_t)bint;
    return n + 7u;
}

static int cur_id2;                                 /* R0574: the identity of the device being answered (set by fu_dev_std) */

static int rdlen_of(int kind, int ifn)
{
    if (kind == DK_KBD || kind == DK_KBD3) return ifn == 0 ? 63 : 50;
    if (kind == DK_KBD2) return 63;
    if (kind == DK_MOUSE || kind == DK_MOUSE8 || kind == DK_MOUSE2) return 52;
    if (kind == DK_PRO) return cur_id2 ? 49 : 123;   /* 123: the stored descriptor am_pad_quirk.c holds; 49: 0738:2217's, S2b #34 [OBS] */
    if (kind == DK_GEN3) return fu_sc->gen_rdlen;
    if (kind == DK_RECV) return ifn == 0 ? 59 : ifn == 1 ? 177 : 20;                  /* S2's #21-#22 [OBS]; R0574: the third is 20 bytes, mps 8 (the receiver's if2, S2b) */
    if (kind == DK_XPAD) return ifn >= 0 && ifn < fx_cur->nif ? fx_cur->ifs[ifn].len : 0;   /* R0576 */
    return 40;
}

static uint32_t put_cfg(uint8_t *b, int kind, int hub_bint)
{
    uint32_t n = 9u, i;

    switch (kind) {
    case DK_HUB_HS: case DK_HUB_FS:
        n = put_if(b, n, 0, HUB_CLASS, 0, 0, 0);
        n = put_ep(b, n, 0x81, 1, hub_bint);
        break;
    case DK_KBD: case DK_KBD3:
        n = put_if(b, n, 0, HID_CLASS, 1, 1, 0); n = put_hid(b, n, rdlen_of(kind, 0)); n = put_ep(b, n, 0x81, 8, 10);
        n = put_if(b, n, 1, HID_CLASS, 0, 0, 0); n = put_hid(b, n, rdlen_of(kind, 1)); n = put_ep(b, n, 0x82, 8, 10);
        if (kind == DK_KBD3) { n = put_if(b, n, 2, HID_CLASS, 0, 0, 0); n = put_hid(b, n, 20); n = put_ep(b, n, 0x83, 8, 10); }
        break;
    case DK_KBD2:                                       /* R0573: two boot keyboard interfaces */
        n = put_if(b, n, 0, HID_CLASS, 1, 1, 0); n = put_hid(b, n, rdlen_of(kind, 0)); n = put_ep(b, n, 0x81, 8, 10);
        n = put_if(b, n, 1, HID_CLASS, 1, 1, 0); n = put_hid(b, n, rdlen_of(kind, 1)); n = put_ep(b, n, 0x82, 8, 10);
        break;
    case DK_MOUSE:
        n = put_if(b, n, 0, HID_CLASS, 1, 2, 0); n = put_hid(b, n, rdlen_of(kind, 0)); n = put_ep(b, n, 0x81, 4, 10);   /* S2b #17: mps 4, bInterval 10 */
        break;
    case DK_MOUSE2:
        n = put_if(b, n, 0, HID_CLASS, 1, 2, 0); n = put_hid(b, n, rdlen_of(kind, 0)); n = put_ep(b, n, 0x81, 4, 10);
        n = put_if(b, n, 1, HID_CLASS, 1, 2, 0); n = put_hid(b, n, rdlen_of(kind, 1)); n = put_ep(b, n, 0x82, 4, 10);
        break;
    case DK_MOUSE8:
        n = put_if(b, n, 0, HID_CLASS, 1, 2, 0); n = put_hid(b, n, rdlen_of(kind, 0)); n = put_ep(b, n, 0x81, 8, 10);
        break;
    case DK_GEN3:
        n = put_if(b, n, 0, HID_CLASS, 0, 0, 0); n = put_hid(b, n, rdlen_of(kind, 0)); n = put_ep(b, n, 0x81, 8, 10);
        break;
    case DK_PRO:
        n = put_if(b, n, 0, HID_CLASS, 0, 0, 0); n = put_hid(b, n, rdlen_of(kind, 0)); n = put_ep(b, n, 0x81, 64, 8);   /* R0574: S2b #58-#59 [OBS]: mps 64, bInterval 8 */
        break;
    case DK_IAD:
        b[n + 0] = 8u; b[n + 1] = 11u; for (i = 2u; i < 8u; i++) b[n + i] = 0u; n += 8u;          /* an IAD */
        b[n + 0] = 4u; b[n + 1] = 0x30u; b[n + 2] = 0u; b[n + 3] = 0u; n += 4u;                        /* an unknown type */
        n = put_if(b, n, 0, HID_CLASS, 1, 1, 0); n = put_hid(b, n, 30); n = put_ep(b, n, 0x81, 8, 10);
        break;
    case DK_SHORT:
        n = put_if(b, n, 0, HID_CLASS, 1, 1, 1); n = put_ep(b, n, 0x81, 8, 10);
        break;
    case DK_RECV:                                       /* F4: 9 + 3 x (9 + 9 + 7) = 84 bytes, S2's #23 */
        n = put_if(b, n, 0, HID_CLASS, 1, 1, 0); n = put_hid(b, n, rdlen_of(kind, 0)); n = put_ep(b, n, 0x81, 8, 1);
        n = put_if(b, n, 1, HID_CLASS, 0, 0, 0); n = put_hid(b, n, rdlen_of(kind, 1)); n = put_ep(b, n, 0x82, 16, 1);
        n = put_if(b, n, 2, HID_CLASS, 0, 0, 0); n = put_hid(b, n, rdlen_of(kind, 2)); n = put_ep(b, n, 0x83, 8, 1);
        break;
    case DK_MIXKP: case DK_MIXPK:                       /* R0574 N-4: four HID interfaces, a keyboard and a mouse among them */
        n = put_if(b, n, 0, HID_CLASS, 0, 0, 0); n = put_hid(b, n, rdlen_of(kind, 0)); n = put_ep(b, n, 0x81, 8, 10);
        n = put_if(b, n, 1, HID_CLASS, 0, 0, 0); n = put_hid(b, n, rdlen_of(kind, 1)); n = put_ep(b, n, 0x82, 8, 10);
        n = put_if(b, n, 2, HID_CLASS, 1, kind == DK_MIXKP ? 1 : 2, 0); n = put_hid(b, n, rdlen_of(kind, 2)); n = put_ep(b, n, 0x83, 8, 10);
        n = put_if(b, n, 3, HID_CLASS, 1, kind == DK_MIXKP ? 2 : 1, 0); n = put_hid(b, n, rdlen_of(kind, 3)); n = put_ep(b, n, 0x84, 8, 10);
        break;
    case DK_XPAD:                                       /* R0576: the test's interfaces, endpoints 0x81.. , bInterval 8 */
        for (i = 0u; i < (uint32_t)fx_cur->nif; i++) {
            n = put_if(b, n, (int)i, HID_CLASS, fx_cur->ifs[i].cls[1], fx_cur->ifs[i].cls[2], 0); n = put_hid(b, n, rdlen_of(kind, (int)i));
            n = put_ep(b, n, (int)(0x81u + i), fx_cur->ifs[i].mps, 8);
        }
        break;
    case DK_HID5:                                       /* N40: five HID interfaces */
        for (i = 0u; i < 5u; i++) { n = put_if(b, n, (int)i, HID_CLASS, 0, 0, 0); n = put_hid(b, n, 40); n = put_ep(b, n, (int)(0x81u + i), 8, 10); }
        break;
    case DK_HIDBIG:                                     /* N46: a HS HID device, if0's interrupt IN 1,024 bytes, if1's 64 */
        n = put_if(b, n, 0, HID_CLASS, 0, 0, 0); n = put_hid(b, n, 40); n = put_ep(b, n, 0x81, 1024, 4);
        n = put_if(b, n, 1, HID_CLASS, 0, 0, 0); n = put_hid(b, n, 40); n = put_ep(b, n, 0x82, 64, 4);
        break;
    default:
        n = put_if(b, n, 0, HID_CLASS, 1, 1, 0); n = put_hid(b, n, 30); n = put_ep(b, n, 0x81, 8, 10);
        break;
    }
    if (kind == DK_CFG3000) n = 3000u;
    b[0] = 9u; b[1] = DT_CONFIG; b[2] = (uint8_t)n; b[3] = (uint8_t)(n >> 8); b[4] = 1u; b[5] = 1u; b[6] = 0u; b[7] = 0xA0u; b[8] = 50u;
    return n;
}

static int rd_req[32];
int fu_rd_requests(int kind) { return kind >= 0 && kind < 32 ? rd_req[kind] : 0; }
void fu_dev_reset_counts(void) { memset(rd_req, 0, sizeof rd_req); }

int fu_dev_std(int d, uint32_t s0, uint32_t s1, uint8_t *buf, uint32_t *len, int *stall)
{
    uint32_t rt = s0 & 0xFFu, rq = (s0 >> 8) & 0xFFu, wv = s0 >> 16, wi = s1 & 0xFFFFu, n, i;
    int kind = fu_devs[d].kind, hubproto = 1;
    uint8_t tmp[4096];

    *stall = 0;
    if (fu_devs[d].hubi >= 0) hubproto = fu_hub_proto(fu_devs[d].hubi);
    if (rq == RQ_SET_FEATURE && rt == RT_H2D_STD_DEV && wv == 2u) fu_vio("SET_FEATURE(TEST_MODE) to a device");
    if (rq == 12u) fu_vio("SET_AND_TEST (bRequest 12)");
    if (rt == RT_D2H_STD_DEV && rq == RQ_GET_DESCRIPTOR) {
        cur_id2 = fu_devs[d].ident2;
        if (kind == DK_XPAD) fx_cur = &fx[fx_spec_of(d)];                 /* R0576 */
        if ((wv >> 8) == DT_DEVICE) { n = put_dev(tmp, kind, hubproto, cur_id2); memcpy(buf, tmp, n); *len = n; return 1; }
        if ((wv >> 8) == DT_CONFIG) {
            memset(tmp, 0, sizeof tmp);
            n = put_cfg(tmp, kind, fu_devs[d].hubi >= 0 ? fu_hub_bint(fu_devs[d].hubi) : 10);
            if (n > sizeof tmp) n = sizeof tmp;
            memcpy(buf, tmp, n);
            *len = n;
            return 1;
        }
        *stall = 1;
        return 1;
    }
    if (rt == RT_H2D_STD_DEV && rq == RQ_SET_CONFIGURATION) { fu_devs[d].cfg = (int)wv; *len = 0u; return 1; }
    if (rt == RT_H2D_STD_EP && rq == RQ_CLEAR_FEATURE && wv == FS_ENDPOINT_HALT) {
        fu_devs[d].toggle[wi & 0xFu] = 0;              /* the device's toggle reset (C-1) */
        *len = 0u;
        return 1;
    }
    if (rt == RT_D2H_STD_IF && rq == RQ_GET_DESCRIPTOR && (wv >> 8) == DT_HID_REPORT) {
        if (kind >= 0 && kind < 32) rd_req[kind]++;      /* N45, K93: the requests counted per kind */
        if (fu_sc->rd_stall_kind == kind) { *stall = 1; return 1; }   /* N11, N29: the report descriptor STALLs */
        if (kind == DK_PRO && fu_devs[d].pending_drop == -1) {
            fu_devs[d].pending_drop = (int)fu_now_ms() + 2;   /* variant D: off the bus 2 ms after the request, unanswered */
            return 0;
        }
        cur_id2 = fu_devs[d].ident2;
        if (kind == DK_XPAD) {                                          /* R0576: the typed descriptor; a STALL or a departure as the table says */
            fx_cur = &fx[fx_spec_of(d)];
            if ((int)wi >= fx_cur->nif || fx_cur->ifs[wi].rd_stall) { *stall = 1; return 1; }
            if (fx_cur->ifs[wi].drop_at_rd && fu_devs[d].pending_drop == 0) {
                fu_devs[d].pending_drop = (int)fu_now_ms() + 2;      /* off the bus 2 ms after the request, unanswered (DK_PRO variant D's model) */
                return 0;
            }
            n = (uint32_t)fx_cur->ifs[wi].len;
            for (i = 0u; i < n; i++) buf[i] = fx_cur->ifs[wi].desc[i];
            *len = n;
            return 1;
        }
        n = (uint32_t)rdlen_of(kind, (int)wi);
        for (i = 0u; i < n; i++) buf[i] = (uint8_t)(i * 7u + wi);
        *len = n;
        return 1;
    }
    *stall = 1;
    return 1;
}

/* ---- R0573 (T-KBD): the boot keyboard's class requests and its scripted reports ------------------------------------------------ */
static int is_kbd(int kind) { return kind == DK_KBD || kind == DK_KBD3 || kind == DK_KBD2 || kind == DK_MIXKP || kind == DK_MIXPK; }
static int is_mouse(int kind) { return kind == DK_MOUSE || kind == DK_MOUSE8 || kind == DK_MOUSE2 || kind == DK_MIXKP || kind == DK_MIXPK; }
static int is_scripted(int kind) { return is_kbd(kind) || is_mouse(kind) || kind == DK_PRO || kind == DK_XPAD; }   /* R0576: DK_XPAD too */   /* R0574: the mouse and the pad send only the scripted reports too */
int fk_is_kbd_dev(int d) { return is_scripted(fu_devs[d].kind); }
static fk_req_t classlog[256]; static int classkind[256], nclass;
int fk_nclass(void) { return nclass; }
const fk_req_t *fk_class(int i) { return &classlog[i]; }
int fk_class_kind(int i) { return classkind[i]; }
static fk_req_t reqlog[512];
static int nreq, attempts[3], fails[3];
static fk_rep_t rq[FU_MAXDEV][4][32];       /* [device][endpoint][queue] */
static int rq_h[FU_MAXDEV][4], rq_n[FU_MAXDEV][4];
int fk_nreq(void) { return nreq; }
const fk_req_t *fk_req(int i) { return &reqlog[i]; }
void fk_reset(void)
{
    memset(reqlog, 0, sizeof reqlog); nreq = 0; nclass = 0;
    memset(attempts, 0, sizeof attempts); memset(fails, 0, sizeof fails);
    memset(rq_h, 0, sizeof rq_h); memset(rq_n, 0, sizeof rq_n);
}
int fk_specdev(int spec);
void fk_report(int sp, int ep, const uint8_t *b, int len)
{
    int d = fk_specdev(sp);
    fk_rep_t *r;
    if (d < 0 || ep < 1 || ep > 3 || rq_n[d][ep] - rq_h[d][ep] >= 32) { fu_vio("fk_report: no room or bad endpoint"); return; }
    r = &rq[d][ep][rq_n[d][ep]++ % 32];
    memset(r->bytes, 0, 64);
    memcpy(r->bytes, b, (size_t)(len > 64 ? 64 : len));
    r->len = len;
}
int fk_pending(int sp, int ep) { int d = fk_specdev(sp); return rq_n[d][ep] - rq_h[d][ep]; }

/* a keyboard's class request (SET_IDLE, SET_PROTOCOL, SET_REPORT to an interface): 1 handled; *outcome FK_*, *stage the stage that fails */
int fk_dev_class(int d, fk_req_t *q, int *outcome, int *stage)
{
    int k = q->rq == 0x0Au ? 0 : q->rq == 0x0Bu ? 1 : q->rq == 0x09u ? 2 : -1, fail;

    if (q->rt == 0x21u && nclass < 256) { classlog[nclass] = *q; classkind[nclass] = fu_devs[d].kind; classlog[nclass].ms = fu_now_ms(); nclass++; }   /* R0574: every class request of any kind */
    if (!(is_kbd(fu_devs[d].kind) || is_mouse(fu_devs[d].kind)) || q->rt != 0x21u || k < 0) return 0;
    attempts[k]++;
    q->attempt = attempts[k];
    fail = (fu_sc->kreq_mouse ? is_mouse(fu_devs[d].kind) : is_kbd(fu_devs[d].kind)) && fu_sc->kreq_mode[k] != FK_OK && (!fu_sc->kreq_if_set || (int)q->wi == fu_sc->kreq_if)
           && (fu_sc->kreq_n[k] == 0 || fails[k] < fu_sc->kreq_n[k]);
    *outcome = fail ? fu_sc->kreq_mode[k] : FK_OK;
    if (fail) fails[k]++;
    *stage = fu_sc->kreq_stage[k] ? fu_sc->kreq_stage[k] : 2;
    if (*stage == 1 && q->wl == 0u) *stage = 2;
    q->outcome = *outcome;
    q->ms = fu_now_ms();
    if (nreq < 512) reqlog[nreq++] = *q;
    return 1;
}

static int tt_failed_once;
void fu_dev_reset_once(void) { tt_failed_once = 0; }
int fu_dev_control(int d, uint32_t s0, uint32_t s1, uint8_t *buf, uint32_t *len, int *stall)
{
    /* N29: the first GET_DESCRIPTOR(configuration) of this kind fails at its IN data stage, through the TT (the caller marks the TT busy) */
    if (fu_sc->tt_fail_kind == fu_devs[d].kind && !tt_failed_once && (s0 & 0xFFFFu) == ((uint32_t)RQ_GET_DESCRIPTOR << 8 | RT_D2H_STD_DEV)
        && (s0 >> 24) == DT_CONFIG) {
        tt_failed_once = 1;
        return -1;
    }
    return fu_dev_std(d, s0, s1, buf, len, stall);
}

/* reports: the keyboard every 500 ms (idle), the mouse every 200 ms, the joystick every 300 ms [the fake's own rates] */
int fu_dev_report(int d, int ep, uint8_t *buf, uint32_t mps, uint32_t *len)
{
    uint64_t ms = fu_now_ms();
    int period = fu_devs[d].kind == DK_MOUSE ? 200 : fu_devs[d].kind == DK_PRO ? 300 : 500;
    uint32_t i;

    if (fu_devs[d].cfg == 0) return 0;
    if (fu_sc->ep_err_kind == fu_devs[d].kind && fu_sc->ep_err_ep == ep && fu_devs[d].int_errs < fu_sc->ep_err_n && ms >= (uint64_t)fu_sc->ep_err_ms) {
        fu_devs[d].int_errs++;                        /* R0574 N-4: a Transaction Error on THIS endpoint only, the device left at DATA1 (only ClearFeature(ENDPOINT_HALT) brings it back) */
        fu_devs[d].toggle[ep] = 1;
        return -1;
    }
    if (is_scripted(fu_devs[d].kind)) {                /* R0573: only the scripted reports; the device NAKs (keeps its report) until a TD is armed (R0574: the mouse and the pad too) */
        fk_rep_t *r;
        if (ep == 1 && fu_sc->int_miss_kind == fu_devs[d].kind && fu_sc->int_miss_ms != 0 && !fu_devs[d].missed_done && ms >= (uint64_t)fu_sc->int_miss_ms) {
            fu_devs[d].missed_done = 1;               /* R0574 Gate 3 (Q46): a Missed Service Error, the toggle untouched (the TD was skipped, not run) */
            return -2;
        }
        if (ep == 1 && fu_sc->int_err_kind == fu_devs[d].kind && fu_sc->int_err_ms != 0 && fu_devs[d].int_errs < fu_sc->int_err_n && ms >= (uint64_t)fu_sc->int_err_ms) {
            fu_devs[d].int_errs++;                    /* a Transaction Error on this interrupt IN, the device left at DATA1 (as R0568's model) */
            fu_devs[d].toggle[ep] = 1;
            return -1;
        }
        if (ep < 1 || ep > 3 || rq_h[d][ep] >= rq_n[d][ep]) return 0;
        if (fu_devs[d].host_reset[ep]) {
            fu_devs[d].host_reset[ep] = 0;
            if (fu_devs[d].toggle[ep] != 0) { fu_vio("a toggle mismatch (device %d ep %d)", d, ep); fu_devs[d].toggle[ep] = 0; return 0; }
        }
        r = &rq[d][ep][rq_h[d][ep]++ % 32];
        fu_devs[d].toggle[ep] ^= 1;
        memcpy(buf, r->bytes, 64);
        *len = (uint32_t)r->len < mps ? (uint32_t)r->len : mps;
        return 1;
    }
    if (fu_devs[d].kind == DK_RECV) {                  /* F4: per endpoint - if0 at every Interval (F.3), the keys' interface every 250 ms,
                                                        * the others NAK; the NAK variant NAKs every IN [the fake's own rates] */
        int keys = fu_dev_spec_keys(d), per;
        if (fu_dev_spec_nak(d)) return 0;
        per = ep == 1 ? 1 : (ep == keys ? 250 : 0);
        if (per == 0) return 0;
        if (fu_devs[d].next_ep_ms[ep] == 0) fu_devs[d].next_ep_ms[ep] = (int)ms + per;
        if (ms < (uint64_t)fu_devs[d].next_ep_ms[ep]) return 0;
        fu_devs[d].next_ep_ms[ep] = (int)ms + per;
        fu_devs[d].toggle[ep] ^= 1;
        for (i = 0u; i < mps && i < 8u; i++) buf[i] = (uint8_t)(ms + i);
        *len = mps < 8u ? mps : 8u;
        return 1;
    }
    if (fu_devs[d].next_report_ms == 0) fu_devs[d].next_report_ms = (int)ms + period;
    if (ms < (uint64_t)fu_devs[d].next_report_ms) return 0;
    fu_devs[d].next_report_ms = (int)ms + period;
    if (fu_sc->int_err_kind == fu_devs[d].kind && fu_devs[d].int_errs < fu_sc->int_err_n && ms >= (uint64_t)fu_sc->int_err_ms) {
        fu_devs[d].int_errs++;                        /* N12, N30: a Transaction Error on this interrupt IN, the device left at DATA1 (the
                                                       * fake's own convention, spec 11.1 C-1: only a ClearFeature(ENDPOINT_HALT) brings it back
                                                       * to DATA0, beside the host's Reset Endpoint) [Gate 3 fix, found by K44 surviving: the
                                                       * toggle used to flip, so a mismatch depended on the count of reports before the error] */
        fu_devs[d].toggle[ep] = 1;
        return -1;
    }
    if (fu_devs[d].host_reset[ep]) {                  /* the host's toggle reset by Reset Endpoint (TSP 0) */
        fu_devs[d].host_reset[ep] = 0;
        if (fu_devs[d].toggle[ep] != 0) { fu_vio("a toggle mismatch (device %d ep %d)", d, ep); fu_devs[d].toggle[ep] = 0; return 0; }
    }
    fu_devs[d].toggle[ep] ^= 1;
    for (i = 0u; i < mps && i < 8u; i++) buf[i] = (uint8_t)(ms + i);
    *len = mps < 8u ? mps : 8u;
    return 1;
}

void fu_dev_tick(void)
{
    int d;
    for (d = 0; d < FU_MAXDEV; d++) {
        if (fu_devs[d].used && fu_devs[d].kind == DK_PRO && fu_devs[d].pending_drop == 0 && fu_devs[d].gone_at == 0u) {
            /* armed per scenario by test_usbh_enum.c (pending_drop = -1 for variant D) */
        }
    }
}
