/*
 * test_usbp_seq.c - R0567 Gate 3, T-SEQ (spec 11; AT-5). Model in force: Opus 5.5.
 *
 * usb_probe.c and pcie_rpi4.c, built with -DUSBP_HOST_FAKE, run against fake_xhc.c in every scenario spec 11 names. For each:
 *   (1) the scenario's DESIGNED outcome, asserted independently of any golden file: the lines it must print, the lines it must not,
 *       and the fake's own counters (no XB access, no DCBAAP write, no USBSTS/USBCMD read after the FAIL, the mailbox messages);
 *   (2) no protocol violation recorded by the fake (fake_xhc.h);
 *   (3) the end-of-scenario rule: R/S = 0 and the device's Command = 0 in every scenario that reached S8's Command write; from
 *       revision 5 (ADR-0089 Amendment A1, A1.11 (a)): R/S = 0 if S8 was reached, and Command = 0, at the end of every scenario that
 *       sent a notify, unless the link is down at the end (fake_xhc.c, fake_end_check);
 *   (4) the transcript equals golden/<name>.txt byte for byte (generated once at Gate 3 with --write, the nominal one reviewed by hand
 *       against spec 7, then pinned: run_usbp_seq.sh checks golden/SHA256SUMS before this program reads them).
 * Usage: test_usbp_seq <golden-dir> [--write] [--only <name>]
 */
#include "fake_xhc.h"
#include "usb_probe.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *name;
    void (*set)(fake_script_t *);
    const char *must[12];
    const char *mustnot[4];
    int no_xb;              /* no XB access at all */
    int no_dcbaap;          /* DCBAAP never written */
    int no_reads_after_fail;/* no USBSTS or USBCMD read after the FAIL line */
} scen_t;

static void base(fake_script_t *s)
{
    memset(s, 0, sizeof *s);
    s->fw_form = 'A';
    s->w50_pre = 0x00000000u;
    s->w50_post = 0x000138C3u;
    s->bar_type = 2;
    s->psc_events = 1;   /* revision 5 (A1.9): one type 34 event for port 1 (code 1) after Run, as C2's L19 */
}
#define SET(n, body) static void n(fake_script_t *s) { base(s); body; }
SET(s_nominal, (void)0)
SET(s_dma, s->dma_bad = 1)
SET(s_rcdiff, s->rc_stuck_off = 0x04DCu; s->rc_stuck_bits = 0xC00u)
SET(s_endpoint, s->endpoint = 1)
SET(s_linknever, s->link_delay_us = -1)
SET(s_link150, s->link_delay_us = 150000)
SET(s_link900, s->link_delay_us = 900000)
SET(s_mdio, s->mdio_timeout = 1)
SET(s_id300, s->id_delay_us = 300000)
SET(s_idnever, s->id_delay_us = -1)
SET(s_lostnotify, s->link_lost_after_notify = 1)
SET(s_bounce, s->link_bounce = 1)
SET(s_handler, s->handler_base_limit = 1)
SET(s_unrec, s->unrecognised_a = 1; s->fw_form = 'B')
SET(s_noevid_a, s->fw_form = 'B')
SET(s_noevid_b, s->fw_form = 0)
SET(s_silent, s->sts_ones = 1)
SET(s_pre, s->fw_preloaded = 1; s->w50_pre = 0x000138C0u; s->w50_still = 1)
SET(s_xbones, s->cap0 = 0xFFFFFFFFu)
SET(s_cnrstuck, s->cnr_stuck = 1)
SET(s_hcrststuck, s->hcrst_stuck = 1)
SET(s_hcrstcnr, s->hcrst_cnr_stuck = 1)
SET(s_lost_s8, s->link_lost_at_cmd = 1)
SET(s_ones_a, s->ones_after_a = 1)
SET(s_disable_ones, s->noop_ignore = 1; s->sts_ones_after_stop = 1)
SET(s_bar32, s->bar_type = 0)
SET(s_bartype1, s->bar_type = 1)
SET(s_bar128, s->bar_size = 0x08000000u)
SET(s_bar4g, s->bar_4g = 1)
SET(s_caplen10, s->cap0 = 0x01000010u)
SET(s_pagesize, s->pagesize_zero = 1)
SET(s_spb129, s->hcs2 = 0x088000F1u)
SET(s_slots0, s->hcs1 = 0x05000100u)
SET(s_dboff, s->dboff = 0x10000u)
SET(s_xecp33, s->xecp_chain = 33; s->rtsoff = 0x1000u; s->dboff = 0x2000u)   /* the chain at 0x500..0x70F: the runtime and doorbell registers moved clear of it */
SET(s_hch0, s->hch0_before_reset = 1)
SET(s_runstuck, s->run_stuck = 1)
SET(s_psc, s->psc_events = 3)
SET(s_wrap, s->psc_events = 70)
SET(s_torn, s->torn_once = 1)
SET(s_readback, s->dram_corrupt = 1)
SET(s_nooptime, s->noop_ignore = 1)
SET(s_noop5, s->noop_code = 5u)
SET(s_enslot9, s->enslot_code = 9u)
SET(s_stoptime, s->stop_stuck = 1)
SET(s_isr_run, s->isr_at_run = 1)
SET(s_isr_l0, s->isr_at_l0 = 1)
SET(s_swinit0, s->swinit0_zero = 1)          /* revision 5: the handover with SW_INIT_1 = 0 (no branch on L2's value, A1.1) */
SET(s_bridge_stuck, s->bridge_stuck = 1)     /* revision 5: S1's release does not take (A1.3) */
SET(s_isr_mbox, s->isr_at_mbox = 1)          /* revision 5: an SError pending by L1 (A1.7) */
SET(s_isr_swinit, s->isr_at_swinit = 1)      /* revision 5: an SError pending by L2 (A1.7) */

static const scen_t SC[] = {
    { "nominal", s_nominal, { "[USBP] RESULT PASS isr_a=0 isr_base=0", "[USBP] noop code=1 slot=0", "[USBP] enslot code=1 slot=1",
      "[USBP] disable rs=0 why=none hch=1 cmd=0x00000000/", "[USBP] mem readback", "diff=none", "[USBP] end",
      "[USBP] > S0 rd swinit\n[USBP] rc pre swinit=0x00000003 t_us=1 isr_a=0\n[USBP] > S1 reset\n",
      "\n[USBP] > S1 rd rev\n[USBP] > S1 rd status\n[USBP] > S1 rd hdbg\n[USBP] > S1 rd miscctl\n[USBP] > S1 rd id\n[USBP] > S1 rd class\n[USBP] > S1 rd hdr\n[USBP] rc released ",
      "cmd=0x00000006/0x00100006 diff=none\n", "[USBP] xhci form=A cmd0=0x00000000/0x00100000 ", "cmd=0x00100146 w50=" },
      { "notify form=B", "FAIL" }, 0, 0, 0 },
    { "dma_window", s_dma, { "[USBP] FAIL S0 reason=dma window", "[USBP] RESULT FAIL step=S0 reason=dma window" }, { "[USBP] board", "disable" }, 1, 1, 0 },
    { "rc_readback_differs", s_rcdiff, { "linkcap=0x00000000/0x00000c00", "diff=linkcap", "RESULT PASS" }, { "FAIL" }, 0, 0, 0 },
    { "endpoint", s_endpoint, { "mode=ep", "[USBP] FAIL S2 reason=endpoint" }, { "> S3", "disable" }, 1, 1, 0 },
    { "link_never_up", s_linknever, { "[USBP] link up=0 t_us=110", "[USBP] FAIL S3 reason=link down t_us=110" }, { "> S4", "disable" }, 1, 1, 0 },
    { "link_up_150ms", s_link150, { "[USBP] link up=1 t_us=150", "RESULT PASS" }, { "FAIL" }, 0, 0, 0 },
    { "link_up_900ms", s_link900, { "[USBP] link up=1 t_us=90", "RESULT PASS" }, { "FAIL" }, 0, 0, 0 },
    { "mdio_timeout", s_mdio, { "[USBP] ssc set=err ssc=0 pll=0", "RESULT PASS" }, { "FAIL" }, 0, 0, 0 },
    { "id_at_300ms", s_id300, { "[USBP] vl805 pre id=0x34831106 t_us=29", "RESULT PASS" }, { "FAIL" }, 0, 0, 0 },
    { "id_never", s_idnever, { "[USBP] vl805 pre id=0xffffffff", "[USBP] FAIL S6 reason=no device" }, { "notify", "disable" }, 1, 1, 0 },
    { "link_lost_after_notify", s_lostnotify, { "link=down", "id=none cmd=none w50=none evidence=none", "[USBP] FAIL S7 reason=link lost",
      "[USBP] disable rs=skipped why=link hch=skipped cmd=link-lost" }, { "rc post" }, 1, 1, 0 },
    { "link_bounce", s_bounce, { "link=bounced t_down_us=", "RESULT PASS" }, { "t_up_us=none", "FAIL" }, 0, 0, 0 },
    { "handler_base_limit", s_handler, { "[USBP] rc post form=A", "diff=bl\n", "RESULT PASS" }, { "FAIL" }, 0, 0, 0 },
    { "a_unrecognised", s_unrec, { "notify form=A req=0 code=0x80000000 tag=0x00000000", "notify form=B req=4 reason=unrecognised", "[USBP] xhci form=B",
      "RESULT PASS" }, { "FAIL" }, 0, 0, 0 },
    { "a_no_evidence", s_noevid_a, { "recognised=1", "notify form=B req=4 reason=no-evidence", "[USBP] xhci form=B", "alive=1", "RESULT PASS" }, { "FAIL" }, 0, 0, 0 },
    { "no_evidence_after_b", s_noevid_b, { "reason=no-evidence", "[USBP] FAIL S7 reason=no firmware evidence",
      "[USBP] disable rs=skipped why=caplen hch=skipped cmd=0x00000000/0x00100000" }, { "> S8" }, 1, 1, 0 },
    { "controller_silent", s_silent, { "cnr_us=timeout alive=0", "[USBP] FAIL S8 reason=controller silent", "[USBP] disable rs=skipped why=unreadable hch=skipped cmd=0x00000000/" },
      { "> S9" }, 0, 1, 0 },
    { "evidence_pre_existing", s_pre, { "w50=0x000138c0 w60=0x00002030 pre=1", "evidence=1 pre=1", "RESULT PASS" }, { "FAIL", "notify form=B" }, 0, 0, 0 },
    { "xb_all_ones", s_xbones, { "caplen=0xff hciver=0xffff cnr_us=notpolled alive=0", "[USBP] FAIL S8 reason=controller silent",
      "[USBP] disable rs=skipped why=caplen hch=skipped cmd=0x00000000/" }, { "> S9" }, 0, 1, 1 },
    { "cnr_stuck", s_cnrstuck, { "cnr_us=timeout alive=0", "[USBP] FAIL S8 reason=controller silent", "[USBP] disable rs=skipped why=cnr hch=skipped cmd=0x00000000/" },
      { "> S9" }, 0, 1, 0 },
    { "hcrst_stuck", s_hcrststuck, { "[USBP] FAIL S10 reason=reset", "[USBP] disable rs=skipped why=hcrst hch=skipped cmd=0x00000000/" }, { "[USBP] hcrst t_us" }, 0, 1, 0 },
    { "hcrst_cnr_stuck", s_hcrstcnr, { "[USBP] FAIL S10 reason=reset", "[USBP] disable rs=skipped why=cnr hch=skipped cmd=0x00000000/" }, { "[USBP] hcrst t_us" }, 0, 1, 0 },
    { "link_lost_after_s8", s_lost_s8, { "[USBP] FAIL S8 reason=link lost", "[USBP] disable rs=skipped why=link hch=skipped cmd=link-lost" }, { "> S8 xhci" }, 1, 1, 1 },
    { "notify_a_all_ones", s_ones_a, { "id=0xffffffff", "w50=0xffffffff evidence=0", "notify form=B req=4 reason=no-evidence", "RESULT PASS" }, { "FAIL" }, 0, 0, 0 },
    { "disable_usbsts_unreadable", s_disable_ones, { "[USBP] FAIL S12 reason=noop timeout", "[USBP] disable rs=0 why=none hch=unreadable cmd=0x00000000/" },
      { "hch=1" }, 0, 0, 0 },
    { "bar_32bit", s_bar32, { "bar1=0x00000000/0x00000000", "RESULT PASS" }, { "FAIL" }, 0, 0, 0 },
    { "bar_type1", s_bartype1, { "[USBP] FAIL S8 reason=bar type", "[USBP] disable rs=skipped why=caplen hch=skipped cmd=0x00000000/0x00100000" },
      { "cmd0=", "> S8 xhci" }, 1, 1, 0 },
    { "bar_128mb", s_bar128, { "[USBP] FAIL S8 reason=bar size", "[USBP] disable rs=skipped why=caplen hch=skipped cmd=0x00000000/0x00100000" },
      { "cmd0=", "> S8 xhci" }, 1, 1, 0 },
    { "bar_4gb", s_bar4g, { "[USBP] FAIL S8 reason=bar size", "[USBP] disable rs=skipped why=caplen hch=skipped cmd=0x00000000/0x00100000" },
      { "cmd0=", "> S8 xhci" }, 1, 1, 0 },
    { "caplen_0x10", s_caplen10, { "caplen=0x10 hciver=0x0100 cnr_us=notpolled alive=0", "[USBP] disable rs=skipped why=caplen" }, { "> S9" }, 0, 1, 1 },
    { "pagesize_bit0", s_pagesize, { "pagesize=0x00000000", "[USBP] FAIL S9 reason=pagesize", "[USBP] disable rs=0 why=none" }, { "> S9 xcap" }, 0, 1, 0 },
    { "scratchpad_129", s_spb129, { "spb=129", "[USBP] FAIL S9 reason=scratchpad" }, { "> S9 xcap" }, 0, 1, 0 },
    { "slots_0", s_slots0, { "slots=0", "[USBP] FAIL S9 reason=slots" }, { "> S9 xcap" }, 0, 1, 0 },
    { "dboff_past_bar", s_dboff, { "dboff=0x00010000", "[USBP] FAIL S9 reason=offsets" }, { "> S9 xcap" }, 0, 1, 0 },
    { "xecp_33", s_xecp33, { "[USBP] xcap n=32 id=1", "[USBP] xcap end n=32 slottype_used=0", "RESULT PASS" }, { "xcap n=33" }, 0, 0, 0 },
    { "hch0_before_reset", s_hch0, { "usbcmd=0x00000001 usbsts=0x00000000", "[USBP] hcrst t_us=", "RESULT PASS" }, { "FAIL" }, 0, 0, 0 },
    { "run_stuck", s_runstuck, { "[USBP] FAIL S11 reason=run", "[USBP] disable rs=0 why=none hch=1" }, { "[USBP] run t_us" }, 0, 0, 0 },
    { "psc_before_cce", s_psc, { "[USBP] ev idx=0 type=34 d0=0x01000000", "[USBP] ev idx=3 type=33", "[USBP] noop code=1", "RESULT PASS" }, { "FAIL" }, 0, 0, 0 },
    { "event_ring_wrap", s_wrap, { "[USBP] ev idx=63 type=34", "[USBP] ev idx=5 type=34 d0=0x01000000 d1=0x00000000 d2=0x01000000 d3=0x00008800", "[USBP] ev idx=6 type=33",
      "[USBP] noop code=1", "RESULT PASS" }, { "FAIL" }, 0, 0, 0 },
    { "torn_event", s_torn, { "[USBP] noop code=1", "RESULT PASS" }, { "FAIL", "deadbeef" }, 0, 0, 0 },
    { "mem_readback_differs", s_readback, { "erst0=0x00204000/0x00000000/0x00000041/0x00000000", "diff=erst0", "[USBP] FAIL S11 reason=mem readback",
      "[USBP] disable rs=0 why=none hch=1" }, { "> S11 run" }, 0, 1, 0 },
    { "noop_timeout", s_nooptime, { "[USBP] FAIL S12 reason=noop timeout t_us=10", "[USBP] disable rs=0 why=none hch=1" }, { "[USBP] noop code" }, 0, 0, 0 },
    { "noop_code_5", s_noop5, { "[USBP] noop code=5 slot=0", "[USBP] FAIL S12 reason=noop code" }, { "> S12 enslot" }, 0, 0, 0 },
    { "enslot_code_9", s_enslot9, { "[USBP] enslot code=9 slot=0", "[USBP] FAIL S12 reason=enslot code" }, { "> S13" }, 0, 0, 0 },
    { "stop_timeout", s_stoptime, { "[USBP] stop t_us=timeout", "[USBP] disable rs=0 why=none hch=timeout", "RESULT PASS" }, { "FAIL" }, 0, 0, 0 },
    { "serror_at_s11", s_isr_run, { "[USBP] run t_us=", "isr_a=1\n", "[USBP] RESULT FAIL step=S11 reason=serror isr_a=1 isr_base=0" }, { "[USBP] FAIL" }, 0, 0, 0 },
    { "serror_at_l0", s_isr_l0, { "isr_a=1\n", "[USBP] RESULT PASS isr_a=1 isr_base=1" }, { "FAIL" }, 0, 0, 0 },
    /* revision 5 (ADR-0089 Amendment A1, A1.9) */
    { "handover_swinit0", s_swinit0, { "[USBP] rc pre swinit=0x00000000 t_us=1 isr_a=0\n", "[USBP] rc released ", "[USBP] RESULT PASS isr_a=0 isr_base=0" },
      { "FAIL" }, 0, 0, 0 },
    { "bridge_reset_stuck", s_bridge_stuck, { "[USBP] rc reset swinit=0x00000003 hdbg=none ok=0 isr_a=0\n[USBP] FAIL S1 reason=bridge reset t_us=",
      "[USBP] RESULT FAIL step=S1 reason=bridge reset isr_a=0 isr_base=0\n[USBP] end\n" }, { "disable", "> S1 rd", "> S2" }, 1, 1, 0 },
    { "serror_at_mailbox", s_isr_mbox, { "cntfrq=1000000 isr_a=0\n", "rev_tag=0x80000004 isr_a=1\n", "[USBP] RESULT FAIL step=S0 reason=serror isr_a=1 isr_base=0" },
      { "[USBP] FAIL" }, 0, 0, 0 },
    { "serror_at_swinit", s_isr_swinit, { "rev_tag=0x80000004 isr_a=0\n", "[USBP] rc pre swinit=0x00000003 t_us=1 isr_a=1\n",
      "[USBP] RESULT FAIL step=S0 reason=serror isr_a=1 isr_base=0" }, { "[USBP] FAIL" }, 0, 0, 0 },
};
#define NSC (sizeof SC / sizeof SC[0])

static int run_one(const scen_t *c, const char *dir, int write)
{
    fake_script_t s;
    char path[512], why[128];
    const char *tx, *v;
    int bad = 0;
    size_t i;

    c->set(&s);
    fake_reset(&s);
    usb_probe_run();
    tx = fake_transcript();
    v = fake_violations();
#define F(...) do { printf("  [FAIL] %s: ", c->name); printf(__VA_ARGS__); printf("\n"); bad = 1; } while (0)
    for (i = 0; i < 12 && c->must[i]; i++) if (!strstr(tx, c->must[i])) F("the line '%s' is not printed", c->must[i]);
    for (i = 0; i < 4 && c->mustnot[i]; i++) if (strstr(tx, c->mustnot[i])) F("'%s' is printed and must not be", c->mustnot[i]);
    if (strncmp(tx, "[USBP] start r0567 rc=0x00000000fd500000 xb=0x0000000600000000 dma=0x0000000000200000 dma_len=544768 cntfrq=1000000 isr_a=", 113) != 0)
        F("the transcript does not open with L0");
    if (!strstr(tx, "\n[USBP] end\n") || strcmp(tx + strlen(tx) - 11, "[USBP] end\n") != 0) F("the transcript does not end with [USBP] end");
    if (v[0]) F("protocol violations: %s", v);
    if (!fake_end_check(why, sizeof why)) F("the end-of-scenario rule: %s", why);
    if (c->no_xb && fake_xb_accesses() != 0) F("%d XB accesses where none may be made", fake_xb_accesses());
    if (c->no_dcbaap && fake_dcbaap_written()) F("DCBAAP was written");
    if (c->no_reads_after_fail && (fake_usbsts_reads_after_fail() || fake_usbcmd_reads_after_fail()))
        F("USBSTS read %d and USBCMD read %d times after the FAIL", fake_usbsts_reads_after_fail(), fake_usbcmd_reads_after_fail());
    if (strcmp(c->name, "hcrst_cnr_stuck") == 0 && fake_usbcmd_reads_after_fail() != 0) F("USBCMD read after the FAIL with CNR = 1 (C-16)");
    if (strcmp(c->name, "nominal") == 0) {   /* every message of the probe goes through usbp_prop, and the fake sees each (spec 5.2) */
        if (fake_mbox_count() != 3u || fake_mbox_tag(0) != 0x00000001u || fake_mbox_tag(1) != 0x00010002u || fake_mbox_tag(2) != 0x00030058u
            || fake_mbox_req(2) != 0u)
            F("the mailbox messages are not {0x1, 0x10002, 0x30058 req 0} (%u messages)", fake_mbox_count());
    }
    snprintf(path, sizeof path, "%s/%s.txt", dir, c->name);
    if (write) {
        FILE *f = fopen(path, "w");
        if (!f) { F("cannot write %s", path); return 1; }
        fputs(tx, f);
        fclose(f);
    } else {
        FILE *f = fopen(path, "r");
        static char g[1u << 21];
        size_t n;
        if (!f) { F("no golden %s", path); return 1; }
        n = fread(g, 1, sizeof g - 1, f);
        g[n] = '\0';
        fclose(f);
        if (strcmp(g, tx) != 0) {
            size_t k = 0;
            while (g[k] && g[k] == tx[k]) k++;
            F("the transcript differs from the golden at byte %zu", k);
        }
    }
    if (!bad) printf("  [PASS] %s\n", c->name);
    return bad;
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : ".", *only = NULL;
    int write = 0, bad = 0, n = 0;
    size_t i;

    for (int a = 2; a < argc; a++) {
        if (strcmp(argv[a], "--write") == 0) write = 1;
        else if (strcmp(argv[a], "--only") == 0 && a + 1 < argc) only = argv[++a];
    }
    printf("=== R0567 T-SEQ: the probe's sequence against the scripted, non-coherent fake controller (spec 11) ===\n");
    for (i = 0; i < NSC; i++) {
        if (only && strcmp(only, SC[i].name) != 0) continue;
        bad += run_one(&SC[i], dir, write);
        n++;
    }
    printf("T-SEQ: %d scenario(s), %d failed%s\n", n, bad, write ? " (golden files written)" : "");
    return bad ? 1 : 0;
}
