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
    (sc).dev[0] = (fu_devspec_t){ DK_KBD, 0, 1, 300, 0, 0, 0 }; \
    (sc).dev[1] = (fu_devspec_t){ DK_MOUSE, 0, 2, 300, 0, 0, 0 }; \
    (sc).dev[2] = (fu_devspec_t){ DK_PRO, 0, 3, 300, 0, 0, 0 }; \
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
     * has one, with a 12 Mb/s dword: DEAD psic as the spec expects. Gate 3 finding G3-F2 (docs/gate3_record.txt). */
    if (!strcmp(name, "N33o")) { s->psic = 2; s->psi[0] = 0u; s->psi[1] = 0x000C0026u; s->psi[2] = 0x01E00023u; return 1; }
    /* N34 the root-port speed check (A1.3.4) */
    if (!strcmp(name, "N34")) { s->root_speed = 1; return 1; }
    if (!strcmp(name, "N34psic0")) { s->root_speed = 1; s->psic = 0; s->no_hub = 1; s->root_dev_kind = DK_PRO; s->ndev = 0; return 1; }
    /* N35 the convention refused (B2's lsfs_refuse) */
    if (!strcmp(name, "N35")) { s->lsfs_refuse = 1; return 1; }
    return 0;
}

static const char *const ALL[] = {
    "N1", "N2", "N25", "N23caplen", "N23cnr", "N23hch", "N23hcrst", "N23pagesize", "N23slots", "N23spb", "N23xecp", "N23usb2",
    "N23mem", "N23run", "N33a", "N33b", "N33c", "N33d", "N33e", "N33f", "N33g", "N33h", "N33i", "N33j", "N33k", "N33l", "N33m",
    "N33n", "N33o", "N34", "N34psic0", "N35", NULL
};

static int tree_expected(const char *n)
{
    return !strcmp(n, "N1") || !strcmp(n, "N2") || !strcmp(n, "N33c") || !strcmp(n, "N33g") || !strcmp(n, "N33j") || !strcmp(n, "N33n");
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
