/*
 * test_usbh_enum.c - R0568 Gate 3, T-ENUM (spec revision 5, 11.2, 11.3): the four worker units, built -DUSBH_HOST_FAKE, against the
 * fake (fake_xhc_u.c, fake_hub_u.c, fake_dev_u.c); each scenario's transcript (the record lines core 0 would print, formatted by
 * usb_boot.c's usb0_format_rec) compared with its pinned golden (golden/<name>.txt) and no violation. Model in force: Opus 5.5.
 * Usage: test_usbh_enum <golden dir> [--gen] [scenario]   (--gen writes the goldens; they are reviewed by hand before pinning)
 *        test_usbh_enum --extra <dir>                     (writes F5's transcript, T-READ2 (p3)'s input; never a T-ENUM golden: B9, C-2)
 * Revision 6 (ADR-0090 A2, B6): N36-N49 (and N38u), each with, beside its golden, its OWN assertions (check6 below: what the scenario
 * exists for, written before the code, so each fails on revision 5's units whatever its golden says).
 */
#include "fake_u.h"
#include "usb_host.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <regex.h>

static char tx[1u << 20];

#define NOMINAL_DEVS(sc) do { \
    (sc).ndev = 3; \
    (sc).dev[0] = (fu_devspec_t){ DK_KBD, 0, 1, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; \
    (sc).dev[1] = (fu_devspec_t){ DK_MOUSE, 0, 2, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; \
    (sc).dev[2] = (fu_devspec_t){ DK_PRO, 0, 3, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; \
} while (0)

static void base(fu_scenario_t *s, const char *name)
{
    memset(s, 0, sizeof *s);
    s->name = name;
    s->psic = 1;
    s->psi[0] = 0x01E00023u;              /* A27: PSIV 3, PLT 0, PFD 0, PSIE 2, PSIM 480 */
    s->psi[1] = 0x00000000u;              /* 14h */
    s->next_dw = 8;
    s->ppc = 1;
    s->run_ms = 6000;
    NOMINAL_DEVS(*s);
}

static int make(const char *name, fu_scenario_t *s)
{
    base(s, name);
    if (!strcmp(name, "N1")) return 1;
    if (!strcmp(name, "N2")) { s->dev[2].pro_variant_d = 1; s->dev[2].reconnect_ms = 1000; s->run_ms = 8000; return 1; }
    if (!strcmp(name, "N25")) { s->start2 = 1; return 1; }
    /* N23 start failures */
    if (!strcmp(name, "N23caplen")) { s->cap0 = 0xFFFFFFFFu; return 1; }
    if (!strcmp(name, "N23cnr")) { s->cnr_stuck = 1; return 1; }
    if (!strcmp(name, "N23hch")) { s->hch0 = 1; s->hch_stuck = 1; return 1; }
    if (!strcmp(name, "N23hcrst")) { s->hcrst_stuck = 1; return 1; }
    if (!strcmp(name, "N23pagesize")) { s->pagesize_bad = 1; return 1; }
    if (!strcmp(name, "N23slots")) { s->slots4 = 1; return 1; }
    if (!strcmp(name, "N23spb")) { s->spb129 = 1; return 1; }
    if (!strcmp(name, "N23xecp")) { s->xecp33 = 1; return 1; }
    if (!strcmp(name, "N23usb2")) { s->no_usb2 = 1; return 1; }
    if (!strcmp(name, "N23mem")) { s->mem_bad = 1; return 1; }
    if (!strcmp(name, "N23run")) { s->run_stuck = 1; return 1; }
    /* N33 the PSI at start (A1.3; his N-9 b; C-7 fix (a)) */
    if (!strcmp(name, "N33a")) { s->psic = 2; s->psi[0] = 0x00050034u; s->psi[1] = 0x000A0035u; s->psi[2] = 0u; return 1; }
    if (!strcmp(name, "N33b")) { s->psi[0] = 0x01E000A3u; s->psi[1] = 0u; return 1; }
    if (!strcmp(name, "N33c")) { s->psi[0] = 0u; s->psi[1] = 0x01E00023u; return 1; }
    if (!strcmp(name, "N33d")) { s->psic = 3; s->psi[0] = 0x05DC0015u; s->psi[1] = 0x000C0026u; s->psi[2] = 0x01E00023u; s->psi[3] = 0u; return 1; }
    if (!strcmp(name, "N33e")) { s->psic = 9; return 1; }
    if (!strcmp(name, "N33f")) { s->psic = 2; s->psi[0] = 0x01E00023u; s->psi[1] = 0x01E00024u; s->psi[2] = 0u; return 1; }
    if (!strcmp(name, "N33g")) { s->psic = 0; return 1; }
    if (!strcmp(name, "N33h")) { s->psi[0] = 0x01E00021u; return 1; }
    if (!strcmp(name, "N33i")) { s->psic = 2; s->psi[0] = 0x01E00023u; s->psi[1] = 0x00050032u; s->psi[2] = 0u; return 1; }
    if (!strcmp(name, "N33j")) { s->next_dw = 0; return 1; }
    if (!strcmp(name, "N33k")) { s->psi[0] = 0u; s->psi[1] = 0u; return 1; }
    if (!strcmp(name, "N33l")) { s->next_dw = 0; s->psi[0] = 0u; s->psi[1] = 0x01E00023u; s->fail_14h_read = 1; return 1; }
    if (!strcmp(name, "N33m")) { s->psi[0] = 0u; s->psi[1] = 0x01E00021u; return 1; }
    if (!strcmp(name, "N33n")) { s->psi[0] = 0x00050031u; s->psi[1] = 0x01E00023u; return 1; }
    /* N33 (o): the spec's literal vector (14h = 0x01E00023, 18h = 0x000C0026) puts the HS dword INSIDE the PSIC-2 set from 10h, so
     * A1.3.2's rule selects it at 10h (RUN, at=10) and the case cannot reach its stated purpose ("guard (iii) on the 14h reading",
     * K76); the two dwords are placed so that the 10h set {0, 0x000C0026} has no HS and the 14h reading {0x000C0026, 0x01E00023}
     * has one, with a 12 Mb/s dword: DEAD psic as the spec expects. Gate 3 finding G3-F2 (docs/gate3_record.md). */
    if (!strcmp(name, "N33o")) { s->psic = 2; s->psi[0] = 0u; s->psi[1] = 0x000C0026u; s->psi[2] = 0x01E00023u; return 1; }
    /* N34 the root-port speed check (A1.3.4) */
    if (!strcmp(name, "N34")) { s->root_speed = 1; return 1; }
    if (!strcmp(name, "N34psic0")) { s->root_speed = 1; s->psic = 0; s->no_hub = 1; s->root_dev_kind = DK_PRO; s->ndev = 0; return 1; }
    /* N35 the convention refused (B2's lsfs_refuse) */
    if (!strcmp(name, "N35")) { s->lsfs_refuse = 1; return 1; }
    /* ---- Gate 3's second batch: N3-N32 (spec 11.3), each a mechanism of the fake (fake_u.h) ---- */
    if (!strcmp(name, "N3")) {   /* hot-plug: the joystick out at 40 s, in again on port 4 at 50 s */
        s->dev[2].detach_ms = 40000; s->ndev = 4; s->dev[3] = (fu_devspec_t){ DK_PRO, 0, 4, 50000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; s->run_ms = 56000; return 1;
    }
    if (!strcmp(name, "N4")) {   /* an external FS hub on port 4, a LS mouse on its port 2: route 0x00024, the TT the internal hub's */
        s->ndev = 5; s->dev[3] = (fu_devspec_t){ DK_HUB_FS, 0, 4, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; s->dev[4] = (fu_devspec_t){ DK_MOUSE, 1, 2, 1500, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
        s->run_ms = 7000; return 1;
    }
    if (!strcmp(name, "N5ff")) { s->hub_bint = 0xFF; return 1; }
    if (!strcmp(name, "N5x10")) { s->hub_bint = 0x10; return 1; }
    if (!strcmp(name, "N6")) { s->hub_proto = 2; return 1; }
    if (!strcmp(name, "N7")) { s->pp0 = 1; return 1; }
    if (!strcmp(name, "N7ppc0")) { s->ppc = 0; return 1; }
    if (!strcmp(name, "N8")) { s->w50 = 0x000137AD; return 1; }
    if (!strcmp(name, "N9")) { s->dev[0].detach_ms = 428; return 1; }          /* the keyboard leaves after its E7 (addressed at 427) */
    if (!strcmp(name, "N10")) { s->dev[0].detach_ms = 350; s->dev[0].reconnect_ms = 100; return 1; }   /* out 50 ms after its connect */
    if (!strcmp(name, "N11hub")) { s->hub_stall_once = 2; return 1; }         /* a hub class request STALLs twice: the hub abandoned */
    if (!strcmp(name, "N11retry")) { s->hub_stall_once = 1; return 1; }       /* once: the retry succeeds */
    if (!strcmp(name, "N11rd")) { s->rd_stall_kind = DK_MOUSE; return 1; }    /* GET_DESCRIPTOR(report) STALLs: rd=stall, kept */
    if (!strcmp(name, "N12")) { s->int_err_kind = DK_MOUSE; s->int_err_n = 4; s->int_err_ms = 2000; return 1; }   /* four in 10 s: disarmed */
    if (!strcmp(name, "N13once")) { s->addr_fail = 1; return 1; }
    if (!strcmp(name, "N13twice")) { s->addr_fail = 2; return 1; }           /* the keyboard abandoned, its hub port disabled first */
    if (!strcmp(name, "N13root")) { s->addr_fail = 2; s->no_hub = 1; s->root_dev_kind = DK_PRO; s->ndev = 0; return 1; }   /* PED written 1 */
    if (!strcmp(name, "N13hubdis")) { s->addr_fail = 2; s->hub_disable_stall = 2; return 1; }   /* the disable STALLs: hub and subtree */
    if (!strcmp(name, "N13ped")) { s->addr_fail = 2; s->no_hub = 1; s->root_dev_kind = DK_PRO; s->ndev = 0; s->ped_stuck = 1; return 1; }
    if (!strcmp(name, "N14")) { s->ndev = 4; s->dev[3] = (fu_devspec_t){ DK_MPS7, 0, 4, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; return 1; }
    if (!strcmp(name, "N15")) {
        s->dev[0] = (fu_devspec_t){ DK_HID5, 0, 1, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; s->dev[1] = (fu_devspec_t){ DK_IAD, 0, 2, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
        s->dev[2] = (fu_devspec_t){ DK_SHORT, 0, 3, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; s->ndev = 4; s->dev[3] = (fu_devspec_t){ DK_CFG3000, 0, 4, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
        return 1;
    }
    if (!strcmp(name, "N16deep")) {   /* six hubs in a chain: the internal one, then five FS hubs; the sixth is not enumerated */
        int k;
        s->ndev = 5;
        s->dev[0] = (fu_devspec_t){ DK_HUB_FS, 0, 4, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
        for (k = 1; k < 5; k++) s->dev[k] = (fu_devspec_t){ DK_HUB_FS, k, 1, 300 + 600 * k, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
        s->run_ms = 9000; return 1;
    }
    if (!strcmp(name, "N16p15")) { s->hub_ports = 15; return 1; }
    if (!strcmp(name, "N17")) { s->oc_ms = 3000; s->oc_port = 2; return 1; }
    if (!strcmp(name, "N18")) { s->erf_burst_ms = 3000; return 1; }
    if (!strcmp(name, "N19")) {       /* 300 mouse reports (the transfer ring wraps twice), the event ring wraps, the joystick plugged
                                       * and unplugged until the command ring wraps */
        s->dev[2].cycle_ms = 700; s->dev[2].detach_ms = 1500; s->run_ms = 64000; return 1;
    }
    if (!strcmp(name, "N20")) { s->late_ev = 1; s->dev[2].detach_ms = 3000; return 1; }
    if (!strcmp(name, "N21")) { s->hub_detach_ms = 3000; s->hub_reattach_ms = 4000; s->run_ms = 9000; return 1; }
    if (!strcmp(name, "N22")) { s->ss_ms = 3000; return 1; }
    if (!strcmp(name, "N24ones")) { s->ones_after_ms = 3000; return 1; }
    if (!strcmp(name, "N24hse")) { s->hse_at_ms = 3000; return 1; }
    if (!strcmp(name, "N24cmd")) { s->cmd_ignore_at_ms = 350; s->crr_stuck = 1; s->run_ms = 9000; return 1; }
    if (!strcmp(name, "N24guard")) { s->plant_guard_ms = 3000; return 1; }
    if (!strcmp(name, "N24race")) { s->cmd_ignore_at_ms = 350; s->abort_race = 1; s->run_ms = 9000; return 1; }
    if (!strcmp(name, "N26")) { s->no_drain = 1; s->dev[2].cycle_ms = 700; s->dev[2].detach_ms = 1500; s->run_ms = 64000; return 1; }
    if (!strcmp(name, "N28")) { s->torn = 1; return 1; }
    if (!strcmp(name, "N29")) { s->tt_fail_kind = DK_KBD; return 1; }
    if (!strcmp(name, "N29stall")) { s->rd_stall_kind = DK_KBD; return 1; }
    if (!strcmp(name, "N30")) { s->int_err_kind = DK_KBD; s->int_err_n = 1; s->int_err_ms = 2000; return 1; }
    if (!strcmp(name, "N31")) { s->hub_cfg_fail = 1; return 1; }
    if (!strcmp(name, "N32")) { s->ndev = 2; s->dev[0] = (fu_devspec_t){ DK_MOUSE, 0, 2, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; s->dev[1] = (fu_devspec_t){ DK_PRO, 0, 3, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; return 1; }
    if (!strcmp(name, "N1wake")) { s->wake_ticks = 1000; return 1; }          /* K23: spurious wakes, the 64 us floor holds the pace */
    if (!strcmp(name, "N19dq")) { s->int_err_idx = 126; s->run_ms = 30000; return 1; }   /* K14: N12's error at the wrap (spec 12) */
    /* ---- revision 6 (ADR-0090 A2, B6): N36-N49 ---- */
    if (!strcmp(name, "N36")) {        /* S2's joystick on hub port 4: unanswered report request -> STALL (F1), the folded change (F2) read
                                        * about 237 ms after the STALL (S2's #28 -> #35) at E15's wait's port read */
        s->dev[2] = (fu_devspec_t){ DK_PRO, 0, 4, 300, 0, 1, 0, 0, 0, 237, 0, 0, 0, 0 }; s->run_ms = 8000; return 1;
    }
    if (!strcmp(name, "N37")) { s->dev[1].fold_at_ms = 3000; s->dev[1].fold_ms = 100; return 1; }   /* the LS mouse, folded, configured */
    if (!strcmp(name, "N38") || !strcmp(name, "N38u")) {   /* the receiver (F4) on port 1, keys on if2 (N38) or every IN NAKed (N38u) */
        s->dev[0] = (fu_devspec_t){ DK_RECV, 0, 1, 300, 0, 0, 0, 0, 0, 0, 0, 3, !strcmp(name, "N38u"), 0 };
        s->run_ms = !strcmp(name, "N38u") ? 190000 : 130000; return 1;   /* N38u: three snapshots, two at t >= 120 s (H35, T-READ2 (o)) */
    }
    if (!strcmp(name, "N39")) { s->dev[2].detach_ms = 3000; s->dev[2].reconnect_ms = 600; return 1; }   /* two changes, not folded */
    if (!strcmp(name, "N40")) { s->ndev = 4; s->dev[3] = (fu_devspec_t){ DK_HID5, 0, 4, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; return 1; }
    if (!strcmp(name, "N41")) {        /* a root-port FS device (no TT) whose report descriptor genuinely STALLs */
        s->root_speed = 1; s->psic = 0; s->no_hub = 1; s->root_dev_kind = DK_PRO; s->ndev = 0; s->rd_stall_kind = DK_PRO; return 1;
    }
    if (!strcmp(name, "N42")) { s->rd_stall_kind = DK_PRO; return 1; }   /* a genuine STALL behind the TT: the 1 s wait, the device kept */
    if (!strcmp(name, "N43")) {        /* a folded change on port 3 while a J_ENUM of port 4 waits 1 s under U7 (a genuine STALL behind the
                                        * TT): port 3's removal runs after its 100 ms debounce, so its J_ENUM comes from the slot's free */
        s->dev[1] = (fu_devspec_t){ DK_MOUSE, 0, 3, 300, 0, 0, 0, 0, 3080, 20, 0, 0, 0, 0 };
        s->dev[2] = (fu_devspec_t){ DK_PRO, 0, 4, 3000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; s->rd_stall_kind = DK_PRO; s->run_ms = 8000; return 1;
    }
    if (!strcmp(name, "N44") || !strcmp(name, "N48")) {   /* a root-port FS device folded while configured (N48: twice, the second
                                                           * raised while the first removal is the running job) */
        s->root_speed = 1; s->psic = 0; s->no_hub = 1; s->root_dev_kind = DK_PRO; s->ndev = 0;
        s->root_fold_at_ms = 3000; s->root_fold_ms = 50; s->root_fold2_on_stop = !strcmp(name, "N48"); return 1;
    }
    if (!strcmp(name, "N45")) {        /* the late drop: the folded change read 1,200 ms after the request, past the 1 s bound; the joystick
                                        * drops at every attach, as S2's did */
        s->dev[2] = (fu_devspec_t){ DK_PRO, 0, 4, 300, 0, 1, 0, 0, 0, 1196, 1, 0, 0, 0 }; s->run_ms = 12000; return 1;
    }
    if (!strcmp(name, "N46")) { s->ndev = 4; s->dev[3] = (fu_devspec_t){ DK_HIDBIG, 0, 4, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; return 1; }
    if (!strcmp(name, "N47")) { s->cconn_reset_kind = DK_MOUSE; return 1; }   /* C_PORT_CONNECTION raised at the mouse's reset */
    if (!strcmp(name, "N49")) {        /* an FS device abandoned at E6 on a hub port, then a folded change on it */
        s->ndev = 1; s->dev[0] = (fu_devspec_t){ DK_PRO, 0, 3, 300, 0, 0, 0, 0, 3000, 50, 0, 0, 0, 0 }; s->addr_fail = 2; return 1;
    }
    if (!strcmp(name, "F5p3")) {       /* F5 [CONV]: T-READ2 (p3)'s input only - S2's topology, FS periodic TDs behind the TT never completed */
        s->dev[0] = (fu_devspec_t){ DK_MOUSE, 0, 1, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
        s->dev[1] = (fu_devspec_t){ DK_RECV, 0, 3, 300, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0 };
        s->dev[2] = (fu_devspec_t){ DK_PRO, 0, 4, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
        s->fs_periodic_dead = 1; s->run_ms = 190000; return 1;   /* two snapshots at t >= 120 s (H35) */
    }
    return 0;
}

/* ---- revision 6's own assertions (B6) --------------------------------------------------------------------------------------- */
static int nmatch(const char *tx, const char *re)       /* lines of tx matching the extended regex re */
{
    regex_t r;
    const char *p = tx;
    char line[512];
    int n = 0;
    if (regcomp(&r, re, REG_EXTENDED | REG_NOSUB) != 0) { printf("[FAIL] bad regex %s\n", re); return -1; }
    while (*p) {
        const char *e = strchr(p, '\n');
        size_t k = e ? (size_t)(e - p) : strlen(p);
        if (k >= sizeof line) k = sizeof line - 1;
        memcpy(line, p, k); line[k] = '\0';
        if (regexec(&r, line, 0, NULL, 0) == 0) n++;
        p += e ? (size_t)(e - p) + 1u : k;
    }
    regfree(&r);
    return n;
}

static long first_t(const char *tx, const char *re)     /* the t= of the first line matching re, -1 none */
{
    regex_t r;
    const char *p = tx;
    char line[512];
    if (regcomp(&r, re, REG_EXTENDED | REG_NOSUB) != 0) return -1;
    while (*p) {
        const char *e = strchr(p, '\n'), *t;
        size_t k = e ? (size_t)(e - p) : strlen(p);
        if (k >= sizeof line) k = sizeof line - 1;
        memcpy(line, p, k); line[k] = '\0';
        if (regexec(&r, line, 0, NULL, 0) == 0 && (t = strstr(line, " t=")) != NULL) { regfree(&r); return atol(t + 3); }
        p += e ? (size_t)(e - p) + 1u : k;
    }
    regfree(&r);
    return -1;
}

static long last_t(const char *tx, const char *re)      /* the t= of the last line matching re, -1 none */
{
    regex_t r;
    const char *p = tx;
    char line[512];
    long v = -1;
    if (regcomp(&r, re, REG_EXTENDED | REG_NOSUB) != 0) return -1;
    while (*p) {
        const char *e = strchr(p, '\n'), *t;
        size_t k = e ? (size_t)(e - p) : strlen(p);
        if (k >= sizeof line) k = sizeof line - 1;
        memcpy(line, p, k); line[k] = '\0';
        if (regexec(&r, line, 0, NULL, 0) == 0 && (t = strstr(line, " t=")) != NULL) v = atol(t + 3);
        p += e ? (size_t)(e - p) + 1u : k;
    }
    regfree(&r);
    return v;
}

static int c6_ok;
static void want(const char *name, const char *what, int cond)
{
    if (!cond) { printf("[FAIL] %s: %s\n", name, what); c6_ok = 0; }
}
#define CNT(re) nmatch(tx, re)

static uint32_t vid_xfer(uint32_t vid)                  /* the reports of the live slot of this VID */
{
    uint32_t k;
    for (k = 0u; k < USBH_SLOTS; k++) if (usbh_state.s[k].used && usbh_state.s[k].vid == vid) return usbh_state.s[k].xfer;
    return 0u;
}

static int check6(const char *n)
{
    c6_ok = 1;
    if (!strcmp(n, "N36")) {
        want(n, "rd=dropped cc=6 (rule 2 behind the TT, rule 1 at E15's wait)", CNT("hid .* rd=dropped cc=6 ") == 1);
        want(n, "its gone reason=detach", CNT("gone .* reason=detach ") == 1);
        want(n, "a reset of port 4 after it and its re-enumeration with rd=skip", CNT("port .* hub=0\\.4 ev=reset ") == 2 && CNT("rd=skip") == 1);
        want(n, "no cc 36 (the pipe never armed on the departing device)", CNT(" cc=36 ") == 0);
        want(n, "the joystick's reports counted after", vid_xfer(0x0079u) > 0u);
        want(n, "the folded change read about 237 ms after the STALL",
             last_t(tx, "port .* hub=0\\.4 ev=connect .* st=0x0101 ch=0x0001") - first_t(tx, "addr .* port=hub=0\\.4") >= 237);
    } else if (!strcmp(n, "N37")) {
        want(n, "gone reason=detach", CNT("gone .* reason=detach ") == 1);
        want(n, "a reset of its port, a new addr and dev record", CNT("port .* hub=0\\.2 ev=reset ") == 2 && CNT("addr .* port=hub=0\\.2") == 2
             && CNT("dev .* vid=0x1209 pid=0x0002 ") == 2);
        want(n, "reports counted after", vid_xfer(0x1209u) > 0u);
    } else if (!strcmp(n, "N38")) {
        want(n, "three HID interfaces armed, rings A-C", CNT("if .* if=0 cls=3/1/1 ep=0x81 .* ring=A ") == 1 && CNT("if .* if=1 cls=3/0/0 ep=0x82 mps=16 .* ring=B ")
             == 1 && CNT("if .* if=2 cls=3/0/0 ep=0x83 .* ring=C ") == 1);
        want(n, "no ifx record (every interface armed)", CNT("^\\[USBH\\] ifx ") == 0);
        want(n, "two epst snapshots", CNT("^\\[USBH\\] epst t=600[0-9][0-9] ") > 0 && CNT("^\\[USBH\\] epst t=1200[0-9][0-9] ") > 0);
        want(n, "reports on DCI 3 (if0, F.3) and DCI 7 (if2, the keys)", CNT("epst t=1200[0-9][0-9] slot=1 dci=3 st=1 enq=[0-9]+ n=[1-9]") == 1
             && CNT("epst t=1200[0-9][0-9] slot=1 dci=7 st=1 enq=[0-9]+ n=[1-9]") == 1);
    } else if (!strcmp(n, "N38u")) {
        want(n, "epst on all three pipes: st=1, n=0, enq one past its arming, at both snapshots",
             CNT("epst t=(600|1200)[0-9][0-9] slot=1 dci=(3|5|7) st=1 enq=1 n=0 cc=0 ") == 6);
        want(n, "no report from the receiver", CNT("gone ") == 0);
    } else if (!strcmp(n, "N39")) {
        want(n, "cc 36 on its interrupt IN (F3)", CNT("err .* step=X cc=36 ") >= 1);
        want(n, "the disconnect's removal, then the re-enumeration", CNT("gone .* reason=detach ") == 1 && CNT("addr .* port=hub=0\\.3") == 2);
    } else if (!strcmp(n, "N40")) {
        want(n, "four armed (rings A-D), note ifmax n=5, an ifx for the fifth", CNT("if .* ring=D ") == 1 && CNT("note .* what=ifmax n=5 ") == 1
             && CNT("ifx .* if=4 cls=3/0/0 neps=1 ep=0x85 ") == 1);
    } else if (!strcmp(n, "N41")) {
        long a = first_t(tx, "^\\[USBH\\] addr "), h = first_t(tx, "rd=stall cc=6");
        want(n, "rd=stall cc=6 at once (no TT: no 1 s wait)", h >= 0 && a >= 0 && h - a < 500);
        want(n, "reports counted", vid_xfer(0x0079u) > 0u);
    } else if (!strcmp(n, "N42")) {
        long a = first_t(tx, "addr .* port=hub=0\\.3"), h = first_t(tx, "rd=stall cc=6");
        want(n, "rd=stall cc=6 after the 1 s wait (behind the TT), the device kept", h >= 0 && a >= 0 && h - a >= 1000 && CNT("gone ") == 0);
        want(n, "reports counted", vid_xfer(0x0079u) > 0u);
    } else if (!strcmp(n, "N43")) {
        long g = first_t(tx, "gone .* reason=detach "), f = last_t(tx, "port .* hub=0\\.3 ev=connect .* st=0x0[13]01 ch=0x0001");
        want(n, "port 3's removal after its 100 ms debounce (behind port 4's 1 s wait)", g >= 0 && f >= 0 && g - f > 100);
        want(n, "the re-attached device enumerated", CNT("addr .* port=hub=0\\.3") == 2);
    } else if (!strcmp(n, "N44")) {
        want(n, "gone reason=detach, a port reset, a new addr and dev record", CNT("gone .* reason=detach ") == 1 && CNT("port .* root=1 ev=reset ") == 2
             && CNT("addr .* port=root=1") == 2 && CNT("^\\[USBH\\] dev ") == 2);
    } else if (!strcmp(n, "N45")) {
        want(n, "rd=stall cc=6, cc 36 and its resets, the rule-1 detach, the re-enumeration with rd=skip", CNT("rd=stall cc=6") == 1
             && CNT("err .* cc=36 ") >= 1 && CNT("gone .* reason=detach ") == 1 && CNT("rd=skip") == 1);
        want(n, "one report-descriptor request in all (the folded re-attach skips it: the late drop)", fu_rd_requests(DK_PRO) == 1);
        want(n, "reports counted", vid_xfer(0x0079u) > 0u);
    } else if (!strcmp(n, "N46")) {
        want(n, "note mpsmax n=1024, its ifx record, the other HID interface armed", CNT("note .* what=mpsmax n=1024 ") == 1
             && CNT("ifx .* if=0 cls=3/0/0 neps=1 ep=0x81 attr=0x03 mps=1024 bint=4 ") == 1 && CNT("if .* if=1 cls=3/0/0 ep=0x82 mps=64 ") == 1);
    } else if (!strcmp(n, "N47")) {
        want(n, "note cconn, the child kept, no gone record", CNT("note .* what=cconn n=2 ") == 1 && CNT("gone ") == 0);
    } else if (!strcmp(n, "N48")) {
        want(n, "one gone record, one re-enumeration", CNT("gone ") == 1 && CNT("addr .* port=root=1") == 2);
    } else if (!strcmp(n, "N49")) {
        want(n, "one gone reason=abandon, no enumeration of the port until its next change", CNT("gone .* reason=abandon ") == 1
             && CNT("gone ") == 1 && CNT("port .* hub=0\\.3 ev=reset ") == 2);
        want(n, "the folded attach enumerates it once", CNT("^\\[USBH\\] dev .* vid=0x0079 ") == 1);
    }
    return c6_ok;
}

static const char *const ALL[] = {
    "N1", "N2", "N25", "N23caplen", "N23cnr", "N23hch", "N23hcrst", "N23pagesize", "N23slots", "N23spb", "N23xecp", "N23usb2",
    "N23mem", "N23run", "N33a", "N33b", "N33c", "N33d", "N33e", "N33f", "N33g", "N33h", "N33i", "N33j", "N33k", "N33l", "N33m",
    "N33n", "N33o", "N34", "N34psic0", "N35",
    "N3", "N4", "N5ff", "N5x10", "N6", "N7", "N7ppc0", "N8", "N9", "N10", "N11hub", "N11retry", "N11rd", "N12", "N13once", "N13twice",
    "N13root", "N13hubdis", "N13ped", "N14", "N15", "N16deep", "N16p15", "N17", "N18", "N19", "N20", "N21", "N22", "N24ones", "N24hse",
    "N24cmd", "N24guard", "N24race", "N26", "N28", "N29", "N29stall", "N30", "N31", "N32", "N1wake", "N19dq",
    "N36", "N37", "N38", "N38u", "N39", "N40", "N41", "N42", "N43", "N44", "N45", "N46", "N47", "N48", "N49", NULL
};

static int tree_expected(const char *n)
{
    static const char *const T[] = { "N1", "N2", "N33c", "N33g", "N33j", "N33n", "N5ff", "N5x10", "N6", "N7", "N7ppc0", "N8", "N11retry",
                                     "N11rd", "N13once", "N18", "N22", "N24guard", "N24race", "N28", "N29", "N29stall", "N30", "N1wake", NULL };
    int i;
    for (i = 0; T[i]; i++) if (!strcmp(n, T[i])) return 1;
    return 0;
}

static int run_one(const char *dir, const char *name, int gen)
{
    fu_scenario_t sc;
    char path[512], *want;
    FILE *f;
    long n;
    int ok = 1;

    if (!make(name, &sc)) { printf("[FAIL] %s: unknown scenario\n", name); return 0; }
    fu_run(&sc, tx, sizeof tx);
    snprintf(path, sizeof path, "%s/%s.txt", dir, name);
    if (gen) {
        f = fopen(path, "w");
        if (f == NULL) { printf("[FAIL] %s: cannot write %s\n", name, path); return 0; }
        fputs(tx, f);
        fclose(f);
        printf("[GEN ] %s (%zu bytes)%s%s\n", name, strlen(tx), fu_violations()[0] ? " VIOLATIONS: " : "", fu_violations());
        return fu_violations()[0] == '\0';
    }
    f = fopen(path, "r");
    if (f == NULL) { printf("[FAIL] %s: no golden %s\n", name, path); ok = 0; want = calloc(1u, 1u); goto checks; }
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    want = calloc((size_t)n + 1u, 1u);
    if (fread(want, 1u, (size_t)n, f) != (size_t)n) { fclose(f); free(want); printf("[FAIL] %s: read\n", name); return 0; }
    fclose(f);
    if (strcmp(want, tx) != 0) {
        const char *a = want, *b = tx;
        while (*a && *a == *b) { a++; b++; }
        while (a > want && a[-1] != '\n') { a--; b--; }
        printf("[FAIL] %s: transcript differs from its golden at:\n  want: %.160s\n  got:  %.160s\n", name, a, b);
        ok = 0;
    }
checks:
    if (fu_violations()[0] != '\0') { printf("[FAIL] %s: violations:\n%s", name, fu_violations()); ok = 0; }
    if (tree_expected(name)) {                       /* "reports counted for the three" (N1): every device slot's count > 0 */
        uint32_t k, ndev = 0u;
        for (k = 0u; k < USBH_SLOTS; k++) {
            if (usbh_state.s[k].used && !usbh_state.s[k].is_hub) {
                ndev++;
                if (usbh_state.s[k].xfer == 0u) { printf("[FAIL] %s: slot %u counted no report\n", name, k); ok = 0; }
            }
        }
        if (ndev != 3u || usbh_state.nhub != 1u) { printf("[FAIL] %s: the tree holds %u devices, %u hubs\n", name, ndev, usbh_state.nhub); ok = 0; }
    }
    /* K23, K24: the pace and the idle polls (spec 12; the 64 us floor, USBSTS once a second) */
    if (!strcmp(name, "N1") || !strcmp(name, "N1wake")) {
        if (fu_polls_per_s() > 15625u) { printf("[FAIL] %s: %llu polls per fake second (above 15,625)\n", name, (unsigned long long)fu_polls_per_s()); ok = 0; }
        if (fu_idle_mmio() > 4u) { printf("[FAIL] %s: %llu MMIO reads in idle polls from 4 s on (want the once-a-second USBSTS only)\n", name, (unsigned long long)fu_idle_mmio()); ok = 0; }
    }
    if (!strcmp(name, "N26") && usbh_state.lost_seen == 0u) { printf("[FAIL] N26: the ring never filled (lost 0)\n"); ok = 0; }
    if ((!strcmp(name, "N29") || !strcmp(name, "N29stall")) && fu_ctt_count() == 0) { printf("[FAIL] %s: no ClearTTBuffer sent (C-4, C2-7)\n", name); ok = 0; }
    if (!strcmp(name, "N28") && !fu_torn_done()) { printf("[FAIL] N28: the torn event was never read across its write\n"); ok = 0; }
    if (!strcmp(name, "N20") && usbh_state.late == 0u) { printf("[FAIL] N20: no late event counted\n"); ok = 0; }
    if (!strcmp(name, "N8") && usbh_state.ttq != 0u) { printf("[FAIL] N8: %u TT-quirk waits reached the bound\n", usbh_state.ttq); ok = 0; }
    if (!check6(name)) ok = 0;
    if (ok) printf("[PASS] %s\n", name);
    free(want);
    return ok;
}

int main(int argc, char **argv)
{
    int gen = 0, i, fails = 0, total = 0;
    const char *only = NULL;

    if (argc < 2) { fprintf(stderr, "usage: %s <golden dir> [--gen] [scenario]\n", argv[0]); return 2; }
    if (!strcmp(argv[1], "--extra") && argc == 3) {     /* F5's transcript for T-READ2 (p3): not a golden, not a killer (B9, C-2) */
        fu_scenario_t sc; char path[512]; FILE *f;
        make("F5p3", &sc); fu_run(&sc, tx, sizeof tx);
        snprintf(path, sizeof path, "%s/F5p3.txt", argv[2]);
        if ((f = fopen(path, "w")) == NULL) return 1;
        fputs(tx, f); fclose(f);
        printf("[GEN ] F5p3 (%zu bytes)%s%s\n", strlen(tx), fu_violations()[0] ? " VIOLATIONS: " : "", fu_violations());
        return fu_violations()[0] == '\0' ? 0 : 1;
    }
    for (i = 2; i < argc; i++) {
        if (!strcmp(argv[i], "--gen")) gen = 1;
        else only = argv[i];
    }
    for (i = 0; ALL[i] != NULL; i++) {
        if (only != NULL && strcmp(only, ALL[i]) != 0) continue;
        total++;
        if (!run_one(argv[1], ALL[i], gen)) fails++;
    }
    printf("T-ENUM: %d of %d scenarios %s\n", total - fails, total, gen ? "generated" : "passed");
    return fails == 0 ? 0 : 1;
}
