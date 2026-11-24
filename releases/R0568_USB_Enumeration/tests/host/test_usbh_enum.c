/*
 * test_usbh_enum.c - R0568 Gate 3, T-ENUM (spec revision 5, 11.2, 11.3): the four worker units, built -DUSBH_HOST_FAKE, against the
 * fake (fake_xhc_u.c, fake_hub_u.c, fake_dev_u.c); each scenario's transcript (the record lines core 0 would print, formatted by
 * usb_boot.c's usb0_format_rec) compared with its pinned golden (golden/<name>.txt) and no violation. Model in force: Opus 5.5.
 * Usage: test_usbh_enum <golden dir> [--gen] [scenario]   (--gen writes the goldens; they are reviewed by hand before pinning)
 */
#include "fake_u.h"
#include "usb_host.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static char tx[1u << 20];

#define NOMINAL_DEVS(sc) do { \
    (sc).ndev = 3; \
    (sc).dev[0] = (fu_devspec_t){ DK_KBD, 0, 1, 300, 0, 0, 0, 0 }; \
    (sc).dev[1] = (fu_devspec_t){ DK_MOUSE, 0, 2, 300, 0, 0, 0, 0 }; \
    (sc).dev[2] = (fu_devspec_t){ DK_PRO, 0, 3, 300, 0, 0, 0, 0 }; \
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
        s->dev[2].detach_ms = 40000; s->ndev = 4; s->dev[3] = (fu_devspec_t){ DK_PRO, 0, 4, 50000, 0, 0, 0, 0 }; s->run_ms = 56000; return 1;
    }
    if (!strcmp(name, "N4")) {   /* an external FS hub on port 4, a LS mouse on its port 2: route 0x00024, the TT the internal hub's */
        s->ndev = 5; s->dev[3] = (fu_devspec_t){ DK_HUB_FS, 0, 4, 300, 0, 0, 0, 0 }; s->dev[4] = (fu_devspec_t){ DK_MOUSE, 1, 2, 1500, 0, 0, 0, 0 };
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
    if (!strcmp(name, "N14")) { s->ndev = 4; s->dev[3] = (fu_devspec_t){ DK_MPS7, 0, 4, 300, 0, 0, 0, 0 }; return 1; }
    if (!strcmp(name, "N15")) {
        s->dev[0] = (fu_devspec_t){ DK_KBD3, 0, 1, 300, 0, 0, 0, 0 }; s->dev[1] = (fu_devspec_t){ DK_IAD, 0, 2, 300, 0, 0, 0, 0 };
        s->dev[2] = (fu_devspec_t){ DK_SHORT, 0, 3, 300, 0, 0, 0, 0 }; s->ndev = 4; s->dev[3] = (fu_devspec_t){ DK_CFG3000, 0, 4, 300, 0, 0, 0, 0 };
        return 1;
    }
    if (!strcmp(name, "N16deep")) {   /* six hubs in a chain: the internal one, then five FS hubs; the sixth is not enumerated */
        int k;
        s->ndev = 5;
        s->dev[0] = (fu_devspec_t){ DK_HUB_FS, 0, 4, 300, 0, 0, 0, 0 };
        for (k = 1; k < 5; k++) s->dev[k] = (fu_devspec_t){ DK_HUB_FS, k, 1, 300 + 600 * k, 0, 0, 0, 0 };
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
    if (!strcmp(name, "N32")) { s->ndev = 2; s->dev[0] = (fu_devspec_t){ DK_MOUSE, 0, 2, 300, 0, 0, 0, 0 }; s->dev[1] = (fu_devspec_t){ DK_PRO, 0, 3, 300, 0, 0, 0, 0 }; return 1; }
    if (!strcmp(name, "N1wake")) { s->wake_ticks = 1000; return 1; }          /* K23: spurious wakes, the 64 us floor holds the pace */
    if (!strcmp(name, "N19dq")) { s->int_err_idx = 126; s->run_ms = 30000; return 1; }   /* K14: N12's error at the wrap (spec 12) */
    return 0;
}

static const char *const ALL[] = {
    "N1", "N2", "N25", "N23caplen", "N23cnr", "N23hch", "N23hcrst", "N23pagesize", "N23slots", "N23spb", "N23xecp", "N23usb2",
    "N23mem", "N23run", "N33a", "N33b", "N33c", "N33d", "N33e", "N33f", "N33g", "N33h", "N33i", "N33j", "N33k", "N33l", "N33m",
    "N33n", "N33o", "N34", "N34psic0", "N35",
    "N3", "N4", "N5ff", "N5x10", "N6", "N7", "N7ppc0", "N8", "N9", "N10", "N11hub", "N11retry", "N11rd", "N12", "N13once", "N13twice",
    "N13root", "N13hubdis", "N13ped", "N14", "N15", "N16deep", "N16p15", "N17", "N18", "N19", "N20", "N21", "N22", "N24ones", "N24hse",
    "N24cmd", "N24guard", "N24race", "N26", "N28", "N29", "N29stall", "N30", "N31", "N32", "N1wake", "N19dq", NULL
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
    if (f == NULL) { printf("[FAIL] %s: no golden %s\n", name, path); return 0; }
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
    if (ok) printf("[PASS] %s\n", name);
    free(want);
    return ok;
}

int main(int argc, char **argv)
{
    int gen = 0, i, fails = 0, total = 0;
    const char *only = NULL;

    if (argc < 2) { fprintf(stderr, "usage: %s <golden dir> [--gen] [scenario]\n", argv[0]); return 2; }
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
