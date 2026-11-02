/*
 * test_cores_layout.c - R0541 T-LAYOUT, ownership and lines (specs/denise_core1_host.md 3.2; ADR-0080 D3.1, D3.3, D4.2 (N6), RATIFIED by
 * Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."). Linked with aminds_machine_cores (AM_CORES, a PUBLIC definition).
 *
 * Walks am_machine_t with offsetof/sizeof and builds an owner map of every byte a member occupies from `drive` to the first entry of
 * `den_closed`: core 0 (the bus side: drive, cell R, cell P, the shared object's pointers and hook, the record pool, den_closed), core 1
 * (Denise's private image, cell D, the row ring), shared-under-lock (cell A). Asserts (1) each cell starts on a multiple of 128 and
 * occupies whole multiples of 128; (2) NO 64-byte line holds words of two owners (padding has no owner; the pool's and the ring's slot
 * boundaries are inside one owner's array, N6); (3) _Alignof(am_machine_t) == _Alignof(am_denise_t) == 128; (4) the record and row sizes
 * and the digest's offset are unchanged; (5) the worker's translation units include no am_bus.h and name no am_bus_t member (CS3's
 * runtime twin, reading the sources); (6) cell P is 128 bytes and no other member of am_cores_t is in pub's 64-byte line.
 */
#include <stddef.h>
#include "cores_harness.h"

enum { O_NONE = 0, O_CORE0 = 1, O_CORE1 = 2, O_SHARED = 3 };
static unsigned char OWN[8u << 20];
static size_t LO, HI;
static const char *ownname(int o) { return o == O_CORE0 ? "core 0" : o == O_CORE1 ? "core 1" : o == O_SHARED ? "shared-under-lock" : "-"; }
static int mark(size_t off, size_t n, int o, const char *what)
{
    size_t i;
    if (off < LO || off + n > HI) { printf("  [FAIL] %s [%zu, %zu) is outside the walked range\n", what, off, off + n); return 0; }
    for (i = off; i < off + n; i++) {
        if (OWN[i - LO] != O_NONE && OWN[i - LO] != o) { printf("  [FAIL] byte %zu marked twice (%s)\n", i, what); return 0; }
        OWN[i - LO] = (unsigned char)o;
    }
    return 1;
}
#define MOFF(m) offsetof(am_machine_t, m)
#define DOFF(m) (offsetof(am_machine_t, denise) + offsetof(am_denise_t, m))
#define DSZ(m)  sizeof(((am_denise_t *)0)->m)
#define COFF(m) (offsetof(am_machine_t, cores) + offsetof(am_cores_t, m))
#define CSZ(m)  sizeof(((am_cores_t *)0)->m)

static int scan_source(const char *path, int *has_bus_h, int *names_bus_member)
{
    static char buf[1 << 20];
    static const char *const members[] = { "den_serial", "den_open", "den_recs", "den_cores", "wrap_pending", "pres", "paula_ring_r",
                                           "step_close_k", "den_closed", "fields_closed", "stall", "wait_active", NULL };
    FILE *f = fopen(path, "rb"); size_t n; unsigned i;
    if (!f) return 0;
    n = fread(buf, 1, sizeof buf - 1u, f); fclose(f); buf[n] = 0;
    {   /* comments become spaces: the rule is about code */
        size_t k = 0;
        while (k < n) {
            if (buf[k] == '/' && buf[k + 1] == '*') { while (k < n && !(buf[k] == '*' && buf[k + 1] == '/')) buf[k++] = ' '; if (k < n) { buf[k++] = ' '; buf[k++] = ' '; } }
            else if (buf[k] == '/' && buf[k + 1] == '/') { while (k < n && buf[k] != '\n') buf[k++] = ' '; }
            else k++;
        }
    }
    *has_bus_h = strstr(buf, "am_bus.h") != NULL;
    *names_bus_member = strstr(buf, "bus->") != NULL || strstr(buf, "am_bus_t") != NULL;
    for (i = 0; members[i]; i++) {
        char pat[64];
        snprintf(pat, sizeof pat, "->%s", members[i]); if (strstr(buf, pat)) { *names_bus_member = 1; printf("    %s names %s\n", path, pat); }
    }
    return 1;
}

int main(void)
{
    size_t i, bad = 0, lines = 0;
    printf("=== R0541 T-LAYOUT: ownership and lines (library: %s) ===\n", R0541_LIB_FLAGS);
    LO = MOFF(drive); HI = MOFF(den_closed) + sizeof(am_den_closed_t);
    HX_CHECK(HI - LO <= sizeof OWN, "the walked range [drive, den_closed[0]] is %zu bytes", HI - LO);
    /* (3), (4) */
    HX_CHECK(_Alignof(am_machine_t) == 128u && _Alignof(am_denise_t) == 128u, "(3) _Alignof(am_machine_t) == _Alignof(am_denise_t) == 128");
    HX_CHECK(sizeof(am_den_record_t) == 6680u && sizeof(am_den_row_t) == 3680u && offsetof(am_den_record_t, digest) == 32u,
             "(4) sizeof(am_den_record_t) 6680, sizeof(am_den_row_t) 3680, offsetof(digest) 32 (the marks sit in padding)");
    printf("    sizeof(am_machine_t) = %zu; drive @%zu (+%zu), denise @%zu (+%zu), cores @%zu (+%zu), den_rec @%zu (+%zu), den_closed @%zu\n",
           sizeof(am_machine_t), MOFF(drive), sizeof(am_drive_t), MOFF(denise), sizeof(am_denise_t), MOFF(cores), sizeof(am_cores_t),
           MOFF(den_rec), sizeof(((am_machine_t *)0)->den_rec), MOFF(den_closed));
    /* (1) the cells */
    HX_CHECK(MOFF(denise) % 128u == 0u && DOFF(replayed_serial) % 128u == 0u && DOFF(ring_r) % 128u == 0u && DOFF(lock) % 128u == 0u &&
             DOFF(ring) % 128u == 0u && MOFF(cores) % 128u == 0u && COFF(P) % 128u == 0u && MOFF(den_rec) % 128u == 0u,
             "(1) Denise, cells D, R, A, the ring, the shared object (cell P) and the pool start on multiples of 128");
    HX_CHECK(DOFF(ring_r) - DOFF(replayed_serial) == 128u && DOFF(lock) - DOFF(ring_r) == 128u && DOFF(ring) - DOFF(lock) == 384u &&
             DSZ(ring) % 128u == 0u && sizeof(am_denise_t) % 128u == 0u && CSZ(P) == 128u && sizeof(am_cores_t) % 128u == 0u &&
             DOFF(replayed_serial) - MOFF(denise) == ((DOFF(cont_n) + DSZ(cont_n) - MOFF(denise) + 127u) & ~(size_t)127u),
             "(1) cell D 128 B, cell R 128 B, cell A 3 x 128 B, the ring and am_denise_t whole multiples of 128; the private image padded to a multiple of 128");
    /* the owner map */
    memset(OWN, 0, sizeof OWN);
    mark(MOFF(drive), sizeof(am_drive_t), O_CORE0, "drive");
    mark(MOFF(denise), DOFF(cont_n) + DSZ(cont_n) - MOFF(denise), O_CORE1, "Denise's private image");
    /* R0551 / ADR-0037 A1 (D7-A1; specs/scroll_delayed_load.md, mutant M-HIST): the pending-load state that replaced den_hist in place is
     * written by core 1 on every replayed clock, so it is marked core 1's BY NAME - the range above covers it only while it stays inside
     * the private image, and a den_dl declared in cell R, cell A or the ring would otherwise go unmarked (padding) and pass (2) */
    mark(DOFF(den_dl), DSZ(den_dl), O_CORE1, "den_dl, the pending-load state (R0551)");
    mark(DOFF(replayed_serial), DSZ(replayed_serial), O_CORE1, "cell D replayed_serial");
    mark(DOFF(ring_w), DSZ(ring_w), O_CORE1, "cell D ring_w");
    mark(DOFF(ring_overflow), DSZ(ring_overflow), O_CORE1, "cell D ring_overflow");
    mark(DOFF(ring_r), DSZ(ring_r), O_CORE0, "cell R ring_r");
    mark(DOFF(lock), DOFF(last_serial) + DSZ(last_serial) - DOFF(lock), O_SHARED, "cell A");
    mark(DOFF(ring), DSZ(ring), O_CORE1, "the row ring");
    mark(COFF(P.pub), CSZ(P.pub), O_CORE0, "cell P pub");
    mark(COFF(den), offsetof(am_cores_t, clock) + CSZ(clock) - offsetof(am_cores_t, den), O_CORE0, "the shared object's pointers, started, the hook");
    mark(MOFF(den_rec), sizeof(((am_machine_t *)0)->den_rec), O_CORE0, "the record pool (core 0 writes a slot while open)");
    mark(MOFF(den_closed), sizeof(am_den_closed_t), O_CORE0, "den_closed[0]");
    for (i = LO & ~(size_t)63u; i < HI; i += 64u) {
        size_t b; int o = O_NONE, two = 0, o2 = O_NONE;
        for (b = i; b < i + 64u; b++) {
            int x = (b >= LO && b < HI) ? OWN[b - LO] : O_NONE;
            if (x == O_NONE) continue;
            if (o == O_NONE) o = x; else if (x != o) { two = 1; o2 = x; }
        }
        lines++;
        if (two) { if (bad < 8u) printf("    line @%zu holds words of %s and %s\n", i, ownname(o), ownname(o2)); bad++; }
    }
    HX_CHECK(bad == 0u, "(2) none of the %zu 64-byte lines from drive to den_closed[0] holds words of two owners", lines);
    /* (6) */
    {
        size_t lp = COFF(P.pub) & ~(size_t)63u, n = 0;
        for (i = lp; i < lp + 64u; i++) if (OWN[i - LO] != O_NONE) n++;
        HX_CHECK(CSZ(P) == 128u && n == CSZ(P.pub) && COFF(den) >= lp + 64u, "(6) cell P is 128 B and pub is alone in its 64-byte line (%zu owned bytes in it)", n);
    }
    /* (5) */
    {
        int hb = 1, nm = 1, ok1, ok2, hb2 = 1, nm2 = 1;
        ok1 = scan_source(R0541_SRC "/src/machine/am_cores.c", &hb, &nm);
        ok2 = scan_source(R0541_SRC "/src/machine/am_denise.c", &hb2, &nm2);
        HX_CHECK(ok1 && ok2 && !hb && !nm && !hb2 && !nm2, "(5) am_cores.c and am_denise.c include no am_bus.h and name no am_bus_t member");
    }
    return hx_finish("T-LAYOUT");
}
