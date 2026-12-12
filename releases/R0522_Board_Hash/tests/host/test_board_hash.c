/*
 * test_board_hash.c - R0522's unit suite (ADR-0070 D9: T1, T2, T5, T7;
 * specs/board_hash.md Sec 5).
 *
 * T1 the input port's record sink: one record per call of the three event
 *    entry points, the pops and the recovery's events in order, each with its
 *    result (0 true or void, 1 false - checked against a twin pair of models
 *    given the same calls directly); nothing for the tick, the hook, the
 *    machine reset or the keyboard model's reset; a NULL sink changes nothing.
 * T2 the [BH] fold: the shared unit's am_inrec_bh_fold against an
 *    independent FNV-1a over each hash's 8 little-endian bytes, and against
 *    `oracle barriers --fold-fields` over a real AMBAR2 stream, a synthetic
 *    AMBAR2 whose frames rewind (a /KBRST) and an AMBAR1 file; `oracle fnv`
 *    against the drive's medium_id.
 * T5 the [BI] formatter round trip: every kind over its full argument range
 *    (key codes 0x00-0x7F in hex, STATUS 0 and 1, signed dx/dy -128..127, the
 *    BTN, SW and DEV_STATUS bytes 0..255, the key reset) formats, parses back
 *    through the exporter's rx_parse_event to the same field, line and event,
 *    and that event is the record again; a record outside D3's domain prints
 *    "unsupported"; the [BH] line's check and the line digest.
 * T7 the publication fold: (a) am_inrec_fold against an independent
 *    re-implementation of R0521's layout (rendering R2) over every kind, an
 *    insert, an eject and a refused result; (b) the exporter's AMBAR2 for the
 *    fixed eleven-kind script byte-identical to the one R0521's exporter
 *    wrote before the fold moved (docs/t7b_reference.txt).
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include "refexport.h"
#include "aminds/am_machine.h"
#include "aminds/am_kbd_model.h"
#include "aminds/am_pointing_model.h"
#include "aminds/am_input_port.h"
#include "aminds/am_input_record.h"

static int g_fail = 0, g_n = 0;
#define CHECK(c, msg) do { g_n++; if (c) printf("  [PASS] %s\n", msg); else { printf("  [FAIL] %s\n", msg); g_fail++; } } while (0)
#define BASIS 0xcbf29ce484222325ull

/* an independent FNV-1a 64 */
static uint64_t fnv(uint64_t h, const void *p, size_t n)
{
    const unsigned char *b = (const unsigned char *)p; size_t i;
    for (i = 0; i < n; i++) { h ^= b[i]; h *= 0x100000001b3ull; }
    return h;
}

/* ---- T7(a): R0521's rendering R2, re-implemented byte by byte ---- */
static uint64_t r2(uint64_t h, uint32_t kind, uint32_t a, uint32_t b, uint32_t result)
{
    unsigned char buf[32]; size_t n = 0; unsigned i;
#define LE(v, w) do { for (i = 0; i < (w); i++) buf[n++] = (unsigned char)((uint64_t)(v) >> (8u * i)); } while (0)
    LE(kind, 4u);
    if (kind == 0u || kind == 1u || kind == 9u) LE(a & 0xFFu, 1u);                 /* make, break, status: the code */
    else if (kind == 2u || kind == 3u || kind == 4u || kind == 5u || kind == 10u) { LE(a, 4u); LE(b & 0xFFu, 1u); }   /* pointing kind, argument */
    else if (kind == 6u) LE(((uint64_t)b << 32) | a, 8u);                          /* insert: medium_id */
    LE(result, 4u);
#undef LE
    return fnv(h, buf, n);
}

/* ---- T1 ---- */
static am_machine_t g_m, g_m2;
static am_kbd_model_t g_k, g_k2;
static am_pointing_model_t g_p, g_p2;
static am_input_port_t g_port;
#define MAXR 9000
static am_input_record_t g_rec[MAXR]; static unsigned g_nrec;
static void sink(void *ctx, const am_input_record_t *r) { (void)ctx; if (g_nrec < MAXR) g_rec[g_nrec] = *r; g_nrec++; }
static am_kbd_event_t ke(int kind, uint8_t code) { am_kbd_event_t e; e.kind = (am_kbd_ev_kind_t)kind; e.code = code; return e; }
static am_pointing_event_t pe(int kind, uint8_t arg) { am_pointing_event_t e; e.kind = (am_pointing_ev_kind_t)kind; e.arg = arg; return e; }
static int setup_t1(void)
{
    memset(&g_m, 0, sizeof g_m); memset(&g_m2, 0, sizeof g_m2);
    if (am_machine_init(&g_m) != AM_OK || am_machine_reset(&g_m) != AM_OK) return 0;
    if (am_machine_init(&g_m2) != AM_OK || am_machine_reset(&g_m2) != AM_OK) return 0;
    am_kbd_model_init(&g_k); am_kbd_bind(&g_k, &g_m.chipset.cia_a);
    am_kbd_model_init(&g_k2); am_kbd_bind(&g_k2, &g_m2.chipset.cia_a);
    am_pointing_model_init(&g_p); am_pointing_bind(&g_p, &g_m.chipset, AM_PTR_PORT, AM_SW_PORT);
    am_pointing_model_init(&g_p2); am_pointing_bind(&g_p2, &g_m2.chipset, AM_PTR_PORT, AM_SW_PORT);
    am_input_port_init(&g_port, &g_k, &g_p);
    g_port.record = sink; g_port.record_ctx = NULL;
    g_nrec = 0;
    return 1;
}
/* the twin: the same call made directly; returns the expected record */
static am_input_record_t twin_key(int kind, uint8_t code)
{
    am_input_record_t r; bool ok = am_kbd_post_event(&g_k2, ke(kind, code));
    r.kind = kind == AM_KBD_EV_MAKE ? AM_INREC_KEY_MAKE : kind == AM_KBD_EV_BREAK ? AM_INREC_KEY_BREAK : AM_INREC_KEY_STATUS;
    r.a = code; r.b = 0; r.result = ok ? 0u : 1u; return r;
}
static am_input_record_t twin_ptr(int kind, uint8_t arg)
{
    static const uint32_t map[5] = { AM_INREC_MOUSE_DX, AM_INREC_MOUSE_DY, AM_INREC_MOUSE_BTN, AM_INREC_JOY, AM_INREC_PAD_STATUS };
    am_input_record_t r; bool ok = am_pointing_post(&g_p2, pe(kind, arg));
    r.kind = map[kind]; r.a = (uint32_t)kind; r.b = arg; r.result = ok ? 0u : 1u; return r;
}
static am_input_record_t twin_reset(void) { am_input_record_t r; am_kbd_post_reset(&g_k2); r.kind = AM_INREC_KEY_RESET; r.a = r.b = 0; r.result = 0; return r; }
static int rec_eq(const am_input_record_t *x, const am_input_record_t *y) { return x->kind == y->kind && x->a == y->a && x->b == y->b && x->result == y->result; }

static char g_tmp[512];
static int run(const char *cmd) { int st = system(cmd); return WIFEXITED(st) ? WEXITSTATUS(st) : -1; }
static char *slurp(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb"); char *b; long sz;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); sz = ftell(f); fseek(f, 0, SEEK_SET);
    b = malloc((size_t)sz + 1u);
    if (!b || fread(b, 1, (size_t)sz, f) != (size_t)sz) { fclose(f); free(b); return NULL; }
    fclose(f); b[sz] = 0; *n = (size_t)sz;
    return b;
}
static uint64_t rd_le(const unsigned char *b, unsigned n) { uint64_t v = 0; unsigned k; for (k = n; k > 0; k--) v = (v << 8) | b[k - 1]; return v; }

/* T2: the partition and folds of a barrier stream, computed here */
static int t2_expect(const char *path, char *out, size_t outn)
{
    size_t len, i, rs, off; unsigned char *b = (unsigned char *)slurp(path, &len); unsigned long idx = 0, bars = 0; uint32_t pf = 0; uint64_t first = 0, fold = 0; int open = 0, v2; size_t k = 0;
    if (!b) return 0;
    v2 = !memcmp(b, "AMBAR2\0\0", 8);
    rs = v2 ? (size_t)rd_le(b + 16, 4) : 24u; off = v2 ? 32u : 8u;
    out[0] = 0;
    for (i = off; i + rs <= len; i += rs) {
        uint32_t fr; uint64_t li, h; unsigned char le[8]; unsigned q;
        if (v2) { fr = (uint32_t)rd_le(b + i, 4); li = rd_le(b + i + 8, 8); h = rd_le(b + i + 16, 8); }
        else { memcpy(&fr, b + i, 4); memcpy(&li, b + i + 8, 8); memcpy(&h, b + i + 16, 8); }
        if (open && fr != pf) { k += (size_t)snprintf(out + k, outn - k, "%lu %u %llu %lu %016llx\n", idx++, (unsigned)pf, (unsigned long long)first, bars, (unsigned long long)fold); open = 0; }
        if (!open) { open = 1; pf = fr; first = li; bars = 0; fold = BASIS; }
        for (q = 0; q < 8u; q++) le[q] = (unsigned char)(h >> (8u * q));
        fold = fnv(fold, le, 8); bars++;
        if (k + 128u > outn) { free(b); return 0; }
    }
    if (open) k += (size_t)snprintf(out + k, outn - k, "%lu %u %llu %lu %016llx\n", idx, (unsigned)pf, (unsigned long long)first, bars, (unsigned long long)fold);
    free(b);
    return 1;
}
static int capture(const char *cmd, char *out, size_t outn)
{
    FILE *p = popen(cmd, "r"); size_t k = 0; int st;
    if (!p) return -1;
    while (k + 1 < outn && fgets(out + k, (int)(outn - k), p)) k += strlen(out + k);
    out[k] = 0; st = pclose(p);
    return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}
static void le_put(unsigned char *b, uint64_t v, unsigned n) { unsigned i; for (i = 0; i < n; i++) b[i] = (unsigned char)(v >> (8u * i)); }

int main(void)
{
    static char exp_[1 << 20], got[1 << 20];
    char cmd[4096], path[700], path2[700], msg[512];
    unsigned i;

    snprintf(g_tmp, sizeof g_tmp, "/tmp/r0522_hash_XXXXXX");
    if (!mkdtemp(g_tmp)) { printf("cannot make a scratch directory\n"); return 1; }
    printf("R0522 test_board_hash - T1, T2, T5, T7 (ADR-0070 D9)\n");

    /* ================= T1 ================= */
    printf("T1 the input port's record sink\n");
    {
        am_input_record_t want[MAXR]; unsigned nw = 0, ok = 1, k;
        CHECK(setup_t1(), "two machines, two pairs of models, the port with its sink");
        /* every kind through the pop loop */
        (void)am_input_port_push_key(&g_port, ke(AM_KBD_EV_STATUS, 1)); want[nw++] = twin_key(AM_KBD_EV_STATUS, 1);
        (void)am_input_port_push_key(&g_port, ke(AM_KBD_EV_MAKE, 0x45)); want[nw++] = twin_key(AM_KBD_EV_MAKE, 0x45);
        (void)am_input_port_push_key(&g_port, ke(AM_KBD_EV_BREAK, 0x45)); want[nw++] = twin_key(AM_KBD_EV_BREAK, 0x45);
        (void)am_input_port_push_pointing(&g_port, pe(AM_PTR_EV_DX, 0x80)); want[nw++] = twin_ptr(AM_PTR_EV_DX, 0x80);
        (void)am_input_port_push_pointing(&g_port, pe(AM_PTR_EV_DY, 0x7F)); want[nw++] = twin_ptr(AM_PTR_EV_DY, 0x7F);
        (void)am_input_port_push_pointing(&g_port, pe(AM_PTR_EV_BTN, 1)); want[nw++] = twin_ptr(AM_PTR_EV_BTN, 1);
        (void)am_input_port_push_pointing(&g_port, pe(AM_PTR_EV_SW, 0x11)); want[nw++] = twin_ptr(AM_PTR_EV_SW, 0x11);
        (void)am_input_port_push_pointing(&g_port, pe(AM_PTR_EV_DEV_STATUS, 3)); want[nw++] = twin_ptr(AM_PTR_EV_DEV_STATUS, 3);
        (void)am_input_port_push_reset(&g_port); want[nw++] = twin_reset();
        /* the type-ahead overflow: twelve makes, the model refuses the tail */
        for (i = 0; i < 12u; i++) { (void)am_input_port_push_key(&g_port, ke(AM_KBD_EV_MAKE, (uint8_t)(0x20 + i))); want[nw++] = twin_key(AM_KBD_EV_MAKE, (uint8_t)(0x20 + i)); }
        CHECK(am_input_port_boundary(&g_port, &g_m, 0, 0u) == AM_OK, "a line boundary (no field closed)");
        for (k = 0; k < nw; k++) if (k >= g_nrec || !rec_eq(&g_rec[k], &want[k])) ok = 0;
        snprintf(msg, sizeof msg, "*** one record per entry-point call, in pop order, every kind, results as the twin models returned them (%u records, %u expected)", g_nrec, nw);
        CHECK(ok && g_nrec == nw, msg);
        { unsigned refused = 0; for (k = 0; k < nw; k++) refused += want[k].result; snprintf(msg, sizeof msg, "the type-ahead overflow refused %u make(s), recorded with result 1; the key reset (void) with 0", refused); CHECK(refused >= 1u && g_rec[8].kind == AM_INREC_KEY_RESET && g_rec[8].result == 0u, msg); }
        /* the field-closing boundary with nothing queued: tick, hook, /KBRST (the
         * RESET asserted it), the machine reset, the model reset - no record */
        g_nrec = 0;
        CHECK(am_kbd_reset_asserted(&g_k), "the RESET asserted /KBRST");
        CHECK(am_input_port_boundary(&g_port, &g_m, 1, 19967u) == AM_OK && !am_kbd_reset_asserted(&g_k), "a field-closing boundary took /KBRST: the machine reset and the model reset ran");
        CHECK(g_nrec == 0u, "*** nothing recorded for the tick, the pointing hook, am_machine_reset or am_kbd_model_reset");
        /* keep the twin in step with the model reset and tick */
        am_kbd_model_tick(&g_k2, 19967u); am_pointing_model_field(&g_p2); (void)am_machine_reset(&g_m2); am_kbd_model_reset(&g_k2);
        /* the refusal and the recovery: a MAKE accepted, the queue filled, then a
         * DEV_STATUS, a RESET, a BTN refused */
        g_nrec = 0; nw = 0; ok = 1;
        (void)am_input_port_push_key(&g_port, ke(AM_KBD_EV_MAKE, 0x10)); want[nw++] = twin_key(AM_KBD_EV_MAKE, 0x10);
        for (i = 1; i < AM_INPUT_PORT_CAP; i++) { (void)am_input_port_push_pointing(&g_port, pe(AM_PTR_EV_DX, 1)); want[nw++] = twin_ptr(AM_PTR_EV_DX, 1); }
        CHECK(!am_input_port_push_pointing(&g_port, pe(AM_PTR_EV_DEV_STATUS, 2)) && !am_input_port_push_reset(&g_port) && !am_input_port_push_pointing(&g_port, pe(AM_PTR_EV_BTN, 1)),
              "the queue full: a DEV_STATUS, a RESET and a BTN refused");
        /* the recovery: a BREAK for every key still in `down`, in ascending
         * code order - 0x10 and the twelve makes 0x20..0x2B of the first part,
         * which the port accepted and no BREAK followed */
        want[nw++] = twin_key(AM_KBD_EV_BREAK, 0x10);
        for (i = 0; i < 12u; i++) want[nw++] = twin_key(AM_KBD_EV_BREAK, (uint8_t)(0x20 + i));
        want[nw++] = twin_ptr(AM_PTR_EV_BTN, 0);              /* BTN 0, SW 0 */
        want[nw++] = twin_ptr(AM_PTR_EV_SW, 0);
        want[nw++] = twin_ptr(AM_PTR_EV_DEV_STATUS, 2);       /* the remembered DEV_STATUS */
        want[nw++] = twin_reset();                            /* the refused RESET */
        CHECK(am_input_port_boundary(&g_port, &g_m, 0, 0u) == AM_OK, "the boundary that pops 4,096 and recovers");
        for (k = 0; k < nw; k++) if (k >= g_nrec || !rec_eq(&g_rec[k], &want[k])) { ok = 0; break; }
        snprintf(msg, sizeof msg, "*** the pops then the recovery's synthesized events, in order, with their results: %u records (%u expected), then BREAK 0x10 and 0x20..0x2B (every key down, ascending), BTN 0, SW 0, DEV_STATUS 2, RESET", g_nrec, nw);
        CHECK(ok && g_nrec == nw, msg);
        /* a NULL sink changes nothing: two ports, one with no sink, same model state */
        {
            static am_input_port_t p2; uint64_t h1, h2;
            CHECK(setup_t1(), "a fresh pair");
            am_input_port_init(&p2, &g_k2, &g_p2);
            for (i = 0; i < 20u; i++) { (void)am_input_port_push_key(&g_port, ke(AM_KBD_EV_MAKE, (uint8_t)i)); (void)am_input_port_push_key(&p2, ke(AM_KBD_EV_MAKE, (uint8_t)i)); }
            (void)am_input_port_push_pointing(&g_port, pe(AM_PTR_EV_SW, 4)); (void)am_input_port_push_pointing(&p2, pe(AM_PTR_EV_SW, 4));
            (void)am_input_port_boundary(&g_port, &g_m, 1, 19967u); (void)am_input_port_boundary(&p2, &g_m2, 1, 19967u);
            h1 = am_pointing_model_hash(&g_p, am_kbd_model_hash(&g_k, BASIS)); h2 = am_pointing_model_hash(&g_p2, am_kbd_model_hash(&g_k2, BASIS));
            CHECK(h1 == h2 && g_nrec == 21u, "a port without a sink leaves the models exactly as a port with one (the sink only observes)");
        }
    }

    /* ================= T7(a) ================= */
    printf("T7(a) the publication fold against R0521's layout, re-implemented\n");
    {
        static const uint32_t ptrk[11] = { 0, 0, 0, 1, 2, 3, 0, 0, 0, 0, 4 };
        uint64_t h1 = BASIS, h2 = BASIS; unsigned kind, cases = 0, bad = 0;
        for (kind = 0; kind <= 10u; kind++) {
            for (i = 0; i < 256u; i += 17u) {
                unsigned res;
                for (res = 0; res <= 1u; res++) {
                    am_input_record_t r; r.kind = kind; r.result = res;
                    r.a = (kind == 2u || kind == 3u || kind == 4u || kind == 5u || kind == 10u) ? ptrk[kind] : (kind == 6u ? 0x12345678u + i : (kind == 0u || kind == 1u || kind == 9u ? i & 0x7Fu : 0u));
                    r.b = (kind == 2u || kind == 3u || kind == 4u || kind == 5u || kind == 10u) ? i : (kind == 6u ? 0x9ABCDEF0u : 0u);
                    if (kind == 6u && res == 1u) { r.a = 0u; r.b = 0u; }   /* a refused insert: no identity (R3) */
                    h1 = am_inrec_fold(h1, &r); h2 = r2(h2, r.kind, r.a, r.b, r.result); cases++;
                    if (am_inrec_fold(BASIS, &r) != r2(BASIS, r.kind, r.a, r.b, r.result)) bad++;
                }
            }
        }
        snprintf(msg, sizeof msg, "*** am_inrec_fold equals R0521's rendering R2 byte for byte over %u records (all eleven kinds, insert and eject, refused results), singly and chained", cases);
        CHECK(bad == 0u && h1 == h2, msg);
        {   /* the result field: 0 for true or void, 1 for false */
            am_input_record_t r = { AM_INREC_KEY_MAKE, 0x45, 0, 0 }; uint64_t a = am_inrec_fold(BASIS, &r); r.result = 1;
            CHECK(a != am_inrec_fold(BASIS, &r) && a == r2(BASIS, 0, 0x45, 0, 0), "the result is folded as a uint32_t: 0 applied, 1 refused");
        }
    }

    /* ================= T7(b) ================= */
    printf("T7(b) the AMBAR2 file of the fixed eleven-kind script, byte-identical to R0521's\n");
    {
        char out[512];
        snprintf(path, sizeof path, "%s/t7b.ambar", g_tmp); snprintf(path2, sizeof path2, "%s/t7b.manifest", g_tmp);
        snprintf(cmd, sizeof cmd, "'%s' --rom '%s' --adf '%s/State of the Art (Spaceballs).adf' --fields 60 --script '%s/releases/R0522_Board_Hash/tests/host/t7b_script.txt' --barriers '%s' --barrier-groups --out '%s' 2>/dev/null",
                 R0522_REFEXPORT_NEW, R0522_ROM, R0522_FLOPPY_DIR, R0522_SOURCE_DIR, path, path2);
        CHECK(run(cmd) == 0, "the exporter ran the T7(b) script (ROM and ADFs read in place)");
        snprintf(cmd, sizeof cmd, "sha256sum '%s' '%s' | cut -c1-64", path, path2);
        capture(cmd, out, sizeof out);
        /* [R0555 / ADR-0085 D2.5 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."): the barrier hash publishes the mask the CLXDAT reads
         * merged, and the title reads none in these 60 fields, so a v2.2 machine's AMBAR2 differs from R0521's (3797d441..., still the v2.1
         * build's at f8cd771b, measured at R0555 Gate 3); the manifest below is unchanged. Amended where it lives. Was: 3797d441....] */
        /* [R0563 / ADR-0023 Amendment A2 (RATIFIED by Francesco 2026-11-18, "ratifico, tutte a (Recommended)"): the barrier hash gains the 68000's
         * sample point (am_bus_t::cpu_req_cck, cpu_req_end, group 1) and the register-write window (seven chipset fields, group 3), written on
         * every instruction, so every barrier stream changes (G2 C-5); the manifest below is unchanged (ef63c0d6...). Re-pinned after the Oracle
         * at epsilon = 0 passed on the three titles, Spooky Town and Eon (Gate 3). Amended where it lives. Was: f3708bed... (R0555's).] */
        /* [R0563 Gate 3 on ADR-0023 Amendment A3 (RATIFIED by Francesco 2026-11-21, "ratifico, tutte a (Recommended)"): group 3 no longer hashes
         * ipl_clock and ipl_poll_cck (D-A3.6), so every barrier record's group 3 and hash move; the stream equals alpha(A2)'s, A2 with only those
         * two fields dropped, byte for byte (C-7; the reviewer's 227aa4b7...); the manifest below is unchanged. Re-pinned after the Oracle at
         * epsilon = 0 passed on the five titles. Amended where it lives. Was: 04f939eb... (A2's).] */
        /* [R0565 (ADR-0011 A1, ADR-0087 D1, ADR-0022 A2; RATIFIED by Francesco 2026-11-22, docs/gate0/risposte.md): group 2 hashes the 68000's
         * cur_opcode and trace_pending and group 4 the CIAs' sdr_out_left and sdr_out_pending, so every barrier record's hash, group 2 and group 4
         * move; groups 0, 1, 3, 5, 6 and 7 are equal to A3's in all 18,720 records (measured at Gate 3); the manifest below is unchanged.
         * Re-pinned after the Oracle at epsilon = 0 passed on the five titles. Amended where it lives. Was: 227aa4b7... (R0563 A3's).] */
        /* [R0586 (ADR-0035 Amendment A1, CC-51; RATIFIED by Francesco 2026-12-12, "a: ratifico (Recommended)"): group 2 hashes the 68000's held
         * words pq_pc, pq_w[2] and pq_valid (spec section 8, change 3), so every barrier record's hash and group 2 move; the other nine slots are
         * equal to R0565's in all 18,720 records (measured at Gate 3); the manifest below is unchanged. Re-pinned after the serial Oracle at
         * epsilon = 0 passed on the five titles. Amended where it lives. Was: 040e5669... (R0565's).] */
        CHECK(!strncmp(out, "fc8deabd85d8e87830dc0454790cf8ef1886b4964dfc6143c37747ef9adb3513", 64), "*** AMBAR2 sha256 fc8deabd... - the R0586 machine's (ADR-0035 A1; R0565's 040e5669..., R0563 A3's 227aa4b7..., A2's 04f939eb..., R0555's v2.2 f3708bed... and R0521's v2.1 3797d441... before it, docs/t7b_reference.txt)");
        CHECK(strlen(out) > 65 && !strncmp(out + 65, "ef63c0d64f8599bb10dee375ed24fdceaca54c0b0071d3cdad2f1cc167aa99ab", 64), "and the manifest's, ef63c0d6...");
        {   /* the Reference build's parser changed too (Decision (e)): same manifest */
            snprintf(cmd, sizeof cmd, "'%s' --rom '%s' --adf '%s/State of the Art (Spaceballs).adf' --fields 60 --script '%s/releases/R0522_Board_Hash/tests/host/t7b_script.txt' --out '%s' 2>/dev/null && sha256sum '%s' | cut -c1-64",
                     R0522_REFEXPORT_REF, R0522_ROM, R0522_FLOPPY_DIR, R0522_SOURCE_DIR, path2, path2);
            capture(cmd, out, sizeof out);
            CHECK(!strncmp(out, "d89a7ae5a122ebc53ebca5ee395723552129e7c0e78f0dc1f22d565a04779507", 64), "the Reference exporter's manifest for the same script unchanged (d89a7ae5...)");
        }
        /* T2 on this real stream, below */
    }

    /* ================= T2 ================= */
    printf("T2 the [BH] fold: the shared unit and oracle barriers --fold-fields\n");
    {
        uint64_t f = BASIS, g = BASIS; unsigned char le[8]; unsigned q; uint64_t h = 0x0123456789abcdefull;
        for (i = 0; i < 100u; i++) { h = h * 6364136223846793005ull + 1442695040888963407ull; f = am_inrec_bh_fold(f, h); for (q = 0; q < 8u; q++) le[q] = (unsigned char)(h >> (8u * q)); g = fnv(g, le, 8); }
        CHECK(f == g, "am_inrec_bh_fold is FNV-1a 64 over each hash's 8 little-endian bytes, from the offset basis");
        CHECK(t2_expect(path, exp_, sizeof exp_), "the T7(b) stream partitioned here (frames rewind at its /KBRST)");
        snprintf(cmd, sizeof cmd, "'%s' barriers --fold-fields '%s'", R0522_ORACLE, path);
        CHECK(capture(cmd, got, sizeof got) == 0 && !strcmp(exp_, got), "*** oracle barriers --fold-fields prints the same partitions and folds (an 88-byte AMBAR2)");
        {   unsigned lines = 0; char *p; for (p = got; *p; p++) lines += (*p == '\n'); snprintf(msg, sizeof msg, "       %u partitions over 60 fields with a /KBRST", lines); printf("%s\n", msg); }
        /* a synthetic AMBAR2 (24-byte records) whose frames rewind: 0 0 1 1 0 0 2 */
        {
            static const uint32_t frs[7] = { 0, 0, 1, 1, 0, 0, 2 }; unsigned char hd[32], rec[24]; FILE *o;
            snprintf(path2, sizeof path2, "%s/syn.ambar", g_tmp); o = fopen(path2, "wb");
            memcpy(hd, "AMBAR2\0\0", 8); le_put(hd + 8, 1, 4); le_put(hd + 12, 8, 4); le_put(hd + 16, 24, 4); le_put(hd + 20, 0, 4); le_put(hd + 24, 0, 8);
            fwrite(hd, 1, 32, o);
            for (i = 0; i < 7u; i++) { le_put(rec, frs[i], 4); le_put(rec + 4, i, 2); le_put(rec + 6, 0, 2); le_put(rec + 8, 100u + i, 8); le_put(rec + 16, 0xA5A5A5A500000000ull | i, 8); fwrite(rec, 1, 24, o); }
            fclose(o);
            t2_expect(path2, exp_, sizeof exp_);
            snprintf(cmd, sizeof cmd, "'%s' barriers --fold-fields '%s'", R0522_ORACLE, path2);
            CHECK(capture(cmd, got, sizeof got) == 0 && !strcmp(exp_, got) && !strncmp(got, "0 0 100 2 ", 10) && strstr(got, "\n2 0 104 2 ") && strstr(got, "\n3 2 106 1 "),
                  "*** a frame that repeats after a rewind starts a new partition, compared by index (0 0 1 1 0 0 2 -> four partitions)");
            /* the same as AMBAR1 (native order) */
            snprintf(path2, sizeof path2, "%s/syn1.ambar", g_tmp); o = fopen(path2, "wb"); fwrite("AMBAR1\0\0", 1, 8, o);
            for (i = 0; i < 7u; i++) { uint32_t fr = frs[i]; uint16_t vp = (uint16_t)i, z = 0; uint64_t li = 100u + i, hh = 0xA5A5A5A500000000ull | i; fwrite(&fr, 4, 1, o); fwrite(&vp, 2, 1, o); fwrite(&z, 2, 1, o); fwrite(&li, 8, 1, o); fwrite(&hh, 8, 1, o); }
            fclose(o);
            snprintf(cmd, sizeof cmd, "'%s' barriers --fold-fields '%s'", R0522_ORACLE, path2);
            CHECK(capture(cmd, got, sizeof got) == 0 && !strcmp(exp_, got), "an AMBAR1 file folds the same");
        }
        /* oracle fnv: the medium identity's function */
        {
            char out[256]; static am_disk_medium_t med; size_t got_n = 0; FILE *fa;
            snprintf(path2, sizeof path2, "%s/Wb13_1.adf", R0522_FLOPPY_DIR);
            fa = fopen(path2, "rb"); if (fa) { got_n = fread(med.bytes, 1, sizeof med.bytes, fa); fclose(fa); }
            memset(&g_m, 0, sizeof g_m);
            if (got_n == AM_DISK_MEDIUM_BYTES && am_machine_init(&g_m) == AM_OK && am_machine_disk_insert(&g_m, &med) == AM_OK) {
                char want[32]; snprintf(want, sizeof want, "%016llx\n", (unsigned long long)am_machine_medium_id(&g_m));
                snprintf(cmd, sizeof cmd, "'%s' fnv '%s'", R0522_ORACLE, path2);
                CHECK(capture(cmd, out, sizeof out) == 0 && !strcmp(out, want), "*** oracle fnv of an ADF equals the drive's medium_id for it (the [BM] check)");
            } else CHECK(0, "Wb13_1.adf read in place and inserted");
        }
    }

    /* ================= T5 ================= */
    printf("T5 the [BI] formatter round trip through rx_parse_event\n");
    {
        unsigned kinds[9] = { AM_INREC_KEY_MAKE, AM_INREC_KEY_BREAK, AM_INREC_KEY_STATUS, AM_INREC_KEY_RESET, AM_INREC_MOUSE_DX, AM_INREC_MOUSE_DY, AM_INREC_MOUSE_BTN, AM_INREC_JOY, AM_INREC_PAD_STATUS };
        unsigned kx, total = 0, bad = 0; char buf[AM_INREC_LINE_MAX], firstbad[300] = "";
        for (kx = 0; kx < 9u; kx++) {
            unsigned kind = kinds[kx], lo = 0, hi = 0, v;
            if (kind == AM_INREC_KEY_MAKE || kind == AM_INREC_KEY_BREAK) hi = 0x7Fu;
            else if (kind == AM_INREC_KEY_STATUS) hi = 1u;
            else if (kind == AM_INREC_KEY_RESET) hi = 0u;
            else hi = 255u;
            for (v = lo; v <= hi; v++) {
                am_input_record_t r, back; rx_event_t ev; uint64_t field = (v * 7919u) % 100000u; uint16_t line = (uint16_t)((v * 31u) % 313u); int n;
                r.kind = kind; r.result = v & 1u;
                if (kind <= AM_INREC_KEY_BREAK || kind == AM_INREC_KEY_STATUS) { r.a = v; r.b = 0; }
                else if (kind == AM_INREC_KEY_RESET) { r.a = 0; r.b = 0; }
                else { r.a = kind == AM_INREC_MOUSE_DX ? AM_PTR_EV_DX : kind == AM_INREC_MOUSE_DY ? AM_PTR_EV_DY : kind == AM_INREC_MOUSE_BTN ? AM_PTR_EV_BTN : kind == AM_INREC_JOY ? AM_PTR_EV_SW : AM_PTR_EV_DEV_STATUS; r.b = v; }
                n = am_inrec_format(buf, sizeof buf, field, line, &r);
                total++;
                if (n <= 5 || strncmp(buf, "[BI] ", 5) || rx_parse_event(buf + 5, &ev) != 1 || ev.frame != field || ev.line != line || (unsigned)ev.kind != kind) { bad++; if (!firstbad[0]) snprintf(firstbad, sizeof firstbad, "%s", buf); continue; }
                /* the event back to the record the exporter folds (refexport.c's rx_pub_fold) */
                back.kind = (uint32_t)ev.kind; back.a = 0; back.b = 0; back.result = r.result;
                switch (ev.kind) {
                case RX_EV_KEY_MAKE: case RX_EV_KEY_BREAK: case RX_EV_KEY_STATUS: back.a = (uint8_t)ev.arg; break;
                case RX_EV_MOUSE_DX: back.a = AM_PTR_EV_DX; back.b = (uint8_t)(int8_t)ev.arg; break;
                case RX_EV_MOUSE_DY: back.a = AM_PTR_EV_DY; back.b = (uint8_t)(int8_t)ev.arg; break;
                case RX_EV_MOUSE_BTN: back.a = AM_PTR_EV_BTN; back.b = (uint8_t)ev.arg; break;
                case RX_EV_JOY: back.a = AM_PTR_EV_SW; back.b = (uint8_t)ev.arg; break;
                case RX_EV_PAD_STATUS: back.a = AM_PTR_EV_DEV_STATUS; back.b = (uint8_t)ev.arg; break;
                default: break;
                }
                if (!rec_eq(&back, &r) || am_inrec_fold(BASIS, &back) != am_inrec_fold(BASIS, &r)) { bad++; if (!firstbad[0]) snprintf(firstbad, sizeof firstbad, "%s (record differs)", buf); }
            }
        }
        snprintf(msg, sizeof msg, "*** %u records (every kind over its full range: key codes 00-7f in hex, STATUS 0/1, dx/dy -128..127, the bytes 0..255, the key reset) format, parse back to the same key and event, and fold the same%s%s", total, bad ? "; first failure: " : "", firstbad);
        CHECK(bad == 0u && total == 128u * 2u + 2u + 1u + 256u * 5u, msg);
        {
            am_input_record_t r = { AM_INREC_MOUSE_DX, AM_PTR_EV_DX, 0x80, 0 };
            am_inrec_format(buf, sizeof buf, 12, 34, &r);
            CHECK(!strcmp(buf, "[BI] 12:34 mouse dx -128"), "dx 0x80 prints as -128");
            r.kind = AM_INREC_KEY_MAKE; r.a = 0x4F; r.b = 0; am_inrec_format(buf, sizeof buf, 0, 1, &r);
            CHECK(!strcmp(buf, "[BI] 0:1 key make 4f"), "a key code prints as two lowercase hex digits");
        }
        {   /* outside D3's domain: "unsupported" */
            am_input_record_t o[6] = { { AM_INREC_KEY_MAKE, 0x80, 0, 0 }, { AM_INREC_KEY_STATUS, 2, 0, 0 }, { AM_INREC_OTHER, 0x10, 0, 0 },
                                       { AM_INREC_DISK_INSERT, 1, 2, 0 }, { AM_INREC_MOUSE_DX, AM_PTR_EV_SW, 1, 0 }, { 11u, 0, 0, 0 } };
            unsigned uns = 0; rx_event_t ev;
            for (i = 0; i < 6u; i++) { am_inrec_format(buf, sizeof buf, 5, 6, &o[i]); if (!strcmp(buf, "[BI] 5:6 unsupported") && rx_parse_event(buf + 5, &ev) == -1) uns++; }
            CHECK(uns == 6u, "*** a record outside D3's domain (code 0x80, STATUS 2, AM_INREC_OTHER, a disk kind, a mismatched pointing kind, an unknown kind) prints \"unsupported\", which the exporter refuses as malformed");
        }
        {   /* [BH]: the check over the line before it; [BK], [BM]; the line digest */
            am_bh_t f; char pre[AM_INREC_LINE_MAX]; char *sp; uint64_t ck;
            f.index = 7; f.frame = 3; f.first_serial = 2186; f.barriers = 312; f.bi_count = 2; f.bi_digest = 0x1122334455667788ull; f.bk_count = 1; f.drops = 0; f.fold = 0xdeadbeefcafef00dull;
            CHECK(am_inrec_bh_format(buf, sizeof buf, &f) > 0 && !strncmp(buf, "[BH] 7 3 2186 312 2 1122334455667788 1 0 deadbeefcafef00d ", 57), "the [BH] line's columns: decimal counts, %016llx digests");
            snprintf(pre, sizeof pre, "%s", buf); sp = strrchr(pre, ' '); *sp = 0;
            ck = fnv(BASIS, pre, strlen(pre));
            snprintf(pre, sizeof pre, "%016llx", (unsigned long long)ck);
            (void)sp;
            CHECK(!strcmp(strrchr(buf, ' ') + 1, pre), "*** <check> is FNV-1a 64 over the line from '[' up to, not including, the space before it");
            CHECK(am_inrec_bh_format(buf, 40, &f) == -1, "a buffer too small is refused, not overrun");
            am_inrec_bk_format(buf, sizeof buf, 12, 0); CHECK(!strcmp(buf, "[BK] 12:0"), "[BK] <field>:<line>");
            am_inrec_bm_format(buf, sizeof buf, 0x6f70cef5124ae25bull, 2345); CHECK(!strcmp(buf, "[BM] medium_id=6f70cef5124ae25b insert_us=2345"), "[BM] medium_id=<16 hex> insert_us=<n>");
            CHECK(am_inrec_line_digest(BASIS, "[BI] 1:2 joy sw 1\r\n") == fnv(BASIS, "[BI] 1:2 joy sw 1", 17) && am_inrec_line_digest(am_inrec_line_digest(BASIS, "[BI] a"), "[BK] b\n") == fnv(BASIS, "[BI] a[BK] b", 12),
                  "the line digest covers '[' up to the line end, chained across lines");
        }
    }

    {   char c[700]; snprintf(c, sizeof c, "rm -rf '%s'", g_tmp); if (system(c) != 0) printf("  (scratch %s not removed)\n", g_tmp); }
    printf("test_board_hash: %d checks, %d failures\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
