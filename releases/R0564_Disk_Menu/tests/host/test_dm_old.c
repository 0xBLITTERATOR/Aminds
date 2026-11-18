/*
 * test_dm_old.c - R0564 T-OLD (ADR-0086 Acceptance 2, D1.2, Context 6; spec 10.2): what an OLD Pi image does with a HOST packet from
 * the new firmware, on the BASE BRIDGE PINNED by hash (ref/: verbatim copies of src/hal/am_input_bridge.c, include/aminds/
 * am_input_bridge.h and include/aminds/am_packet.h at a2b1e900), the probe of docs/gate0/old_bridge_host_probe.c (revision 2's
 * criterion: only the gap's own recovery events are excluded). Built with -I ref before -I include, so the bridge and its two headers
 * are the base's, and linked against ref/am_input_bridge.c.
 *
 * Start-up: the three copies' sha256 must be the ADR's (Acceptance 2), else FAIL. Then, with the NEW header's MENU code (read from
 * include/aminds/am_packet.h's text, since the compile sees the base header): D1.2's rule for it, 0 phantoms and 0 losses for it and for
 * 0x11, 0x7F, 0x80, 0xFF, and at least one phantom for each of 0x01..0x0F (Context 6's rule checked against the probe). The all-256 run
 * (44 s) is Gate 4's record (docs/gate0/old_bridge_host_probe_out.txt).
 */
#define DM_WITH_SHA256 1
#include <stdlib.h>
#include "aminds/am_input_bridge.h"   /* -I ref first: the BASE bridge's header */
#include "dm_test.h"

#ifndef DM_SRC_ROOT
#error "DM_SRC_ROOT must name the repository root"
#endif
#define REF DM_SRC_ROOT "/releases/R0564_Disk_Menu/tests/host/ref/"

#define MAXEV 64
typedef struct { unsigned n; unsigned ev[MAXEV]; } rec_t;   /* (family<<16)|(kind<<8)|arg */
static void on_ev(void *c, am_kbd_event_t e) { rec_t *r = c; if (r->n < MAXEV) r->ev[r->n++] = (1u << 16) | ((unsigned)e.kind << 8) | e.code; }
static void on_rs(void *c) { rec_t *r = c; if (r->n < MAXEV) r->ev[r->n++] = (2u << 16); }
static void on_pt(void *c, am_pointing_event_t e) { rec_t *r = c; if (r->n < MAXEV) r->ev[r->n++] = (3u << 16) | ((unsigned)e.kind << 8) | e.arg; }

static void frame(am_input_bridge_t *b, uint8_t seq, uint8_t type, uint8_t arg)
{
    uint8_t f[AM_PKT_LEN]; unsigned i;
    f[0] = 0xA1u; f[1] = seq; f[2] = type; f[3] = arg; f[4] = (uint8_t)(f[0] ^ f[1] ^ f[2] ^ f[3]);
    for (i = 0; i < AM_PKT_LEN; i++) am_input_bridge_byte(b, f[i]);
}
static int has(const rec_t *r, unsigned e) { unsigned i; for (i = 0; i < r->n; i++) if (r->ev[i] == e) return 1; return 0; }
static void run(rec_t *r, int host, uint8_t seq, uint8_t type, uint8_t harg, uint8_t t2, uint8_t a2)
{
    am_input_bridge_t b;
    memset(r, 0, sizeof *r);
    am_input_bridge_init(&b, on_ev, on_rs, on_pt, r);     /* the BASE signature: three sinks */
    frame(&b, (uint8_t)(seq - 2u), AM_PKT_MAKE, 0x20u);    /* a key held across the F12 press */
    frame(&b, (uint8_t)(seq - 1u), AM_PKT_PTR_BTN, 0x00u);
    if (host) frame(&b, seq, type, harg);
    frame(&b, (uint8_t)(seq + (host ? 1u : 0u)), t2, a2);
    frame(&b, (uint8_t)(seq + (host ? 2u : 1u)), AM_PKT_MAKE, 0x21u);
    frame(&b, (uint8_t)(seq + (host ? 3u : 2u)), AM_PKT_BREAK, 0x21u);
}

/* phantoms and losses over the probe's domain for one (type, ARG) */
static void probe(uint8_t type, uint8_t harg, unsigned long *ph, unsigned long *lo)
{
    unsigned seq, t2, a2, i;
    *ph = 0; *lo = 0;
    for (seq = 0; seq < 256; seq++) {
        for (t2 = 1; t2 <= AM_PKT_DEV_STATUS; t2++) for (a2 = 0; a2 < 256; a2++) {
            rec_t ref, out; int p = 0, l = 0;
            run(&ref, 0, (uint8_t)seq, type, 0, (uint8_t)t2, (uint8_t)a2);
            run(&out, 1, (uint8_t)seq, type, harg, (uint8_t)t2, (uint8_t)a2);
            for (i = 0; i < out.n; i++) {
                unsigned e = out.ev[i];
                if (has(&ref, e)) continue;
                if (e == ((1u << 16) | ((unsigned)AM_KBD_EV_BREAK << 8) | 0x20u)) continue;   /* the gap's release-all: raw 0x20 only */
                if (e == ((3u << 16) | (AM_PTR_EV_BTN << 8)) || e == ((3u << 16) | (AM_PTR_EV_SW << 8))) continue;   /* clear_pointing */
                p = 1;
            }
            for (i = 0; i < ref.n; i++) if (!has(&out, ref.ev[i])) l = 1;
            *ph += (unsigned long)p; *lo += (unsigned long)l;
        }
    }
}

/* the value of `#define NAME 0x..u` in a header's text, or -1 */
static long header_define(const char *path, const char *name)
{
    char line[512];
    long v = -1;
    FILE *f = fopen(path, "r");
    size_t n = strlen(name);
    if (f == NULL) return -1;
    while (fgets(line, sizeof line, f)) {
        char *p = strstr(line, "#define ");
        if (p != NULL && strncmp(p + 8, name, n) == 0 && (p[8 + n] == ' ' || p[8 + n] == '\t')) { v = strtol(p + 8 + n, NULL, 0); break; }
    }
    fclose(f);
    return v;
}

int main(void)
{
    unsigned long ph, lo;
    unsigned a;
    long menu, v_old = AM_PKT_DEV_STATUS;
    const uint8_t T = 0x0Au;   /* the new type (ADR-0086 D1.2), above the base's bound */
    static const uint8_t clean[] = { 0x11u, 0x7Fu, 0x80u, 0xFFu };

    SECTION("start-up: the pinned base bridge (ADR-0086 Acceptance 2)");
    CHECK(dm_file_sha256_is(REF "am_input_bridge.c", "0a8c3ba263f6fbccaa380fd826a115c00136fe555661cf4dd64a1240506df139"), "ref/am_input_bridge.c pinned");
    CHECK(dm_file_sha256_is(REF "aminds/am_input_bridge.h", "57b265f722932088e6543a8eddb2a1346e17a4c1a0da52982c7bd57eeddffc0c"), "ref/aminds/am_input_bridge.h pinned");
    CHECK(dm_file_sha256_is(REF "aminds/am_packet.h", "56823cb3351370ef313f90ab7ee42796233db605ca5f3e0aa6e019b3fffc2367"), "ref/aminds/am_packet.h pinned");
    if (dm_fail != 0u) return dm_done("T-OLD");
    CHECK(v_old == 0x09 && T > v_old, "the base header's last type is DEV_STATUS 0x09 (got 0x%02lx), so 0x0A is invalid there", v_old);

    SECTION("the new MENU code and ADR-0086 D1.2's rule");
    menu = header_define(DM_SRC_ROOT "/include/aminds/am_packet.h", "AM_PKT_HOST_MENU");
    CHECK(menu == 0x10, "AM_PKT_HOST_MENU read from the new header is 0x10 (got 0x%02lx)", menu);
    CHECK(header_define(DM_SRC_ROOT "/include/aminds/am_packet.h", "AM_PKT_HOST_MENU") >= 0, "the new header defines AM_PKT_HOST_MENU");
    if (menu >= 0) {
        uint8_t A = (uint8_t)menu, chk = (uint8_t)(((T ^ A) + 1u) & 0xFFu);
        CHECK(!(A <= 0x0Fu), "MENU 0x%02x is outside 0x00..0x0F (never assigned, Context 6)", A);
        CHECK(!(A >= 1u && A <= (uint8_t)v_old), "MENU is not in 0x01..V");
        CHECK(!(chk >= 1u && chk <= (uint8_t)v_old), "((T ^ MENU) + 1) mod 256 = 0x%02x is not in 0x01..V", chk);
        CHECK(T != 0xA1u, "the type is not the frame marker");
    }

    SECTION("the probe on the base bridge: the MENU code and four other clean codes");
    if (menu >= 0) {
        probe(T, (uint8_t)menu, &ph, &lo);
        printf("  HOST ARG 0x%02lx: %lu phantom run(s), %lu loss run(s) over 589,824 runs\n", menu, ph, lo);
        CHECK(ph == 0 && lo == 0, "MENU 0x%02lx: 0 phantoms and 0 losses (got %lu, %lu)", menu, ph, lo);
    }
    for (a = 0; a < sizeof clean; a++) {
        probe(T, clean[a], &ph, &lo);
        CHECK(ph == 0 && lo == 0, "ARG 0x%02x: 0 phantoms and 0 losses (got %lu, %lu)", clean[a], ph, lo);
    }
    SECTION("the probe on the base bridge: every code 0x01..0x0F gives a phantom (Context 6's rule)");
    for (a = 0x01u; a <= 0x0Fu; a++) {
        probe(T, (uint8_t)a, &ph, &lo);
        printf("  HOST ARG 0x%02x: %lu phantom run(s), %lu loss run(s)\n", a, ph, lo);
        CHECK(ph > 0, "ARG 0x%02x gives at least one phantom (got %lu)", a, ph);
    }
    return dm_done("T-OLD");
}
