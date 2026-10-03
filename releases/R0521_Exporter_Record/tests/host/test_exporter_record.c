/*
 * test_exporter_record.c - R0521's exporter-side suite (ADR-0069 D5, D8, D9,
 * D10; specs/complete_hash.md Sec 2, Sec 3, Sec 4). It drives the two exporter
 * builds and the Oracle as programmes (R0520's T8 pattern: the two machine
 * libraries define the same symbols), and parses the script grammar through
 * the new-machine exporter's core.
 *
 *   T6  the publications: a keyboard STATUS event (a no-op in the model) makes
 *       two runs differ at exactly one barrier - the first barrier of the
 *       boundary that processed it - and only in group 7; a key make differs
 *       first there, in group 7 only; a disk insert is recorded by medium_id,
 *       so the same medium from two paths gives identical barrier files, and
 *       a medium one byte different first differs at the insert's boundary,
 *       in groups 5 and 7 only.
 *   T9  the grammar: key reset, key status 0|1, pad status N parse (frame-only
 *       and frame:line) and are applied by both builds; out-of-range values
 *       are refused; "F:L disk eject" parses and is applied at its line.
 *   T10 the Reference exporter against the new exporter on one script with a
 *       key reset, key status and pad status events and a SKIPPED-late in the
 *       pass that takes /KBRST: identical E, F and END lines; /KBRST taken at
 *       the next field-closing boundary (the barrier stamps rewind right after
 *       the record of field 5's last line; the E line after it carries a
 *       colour clock counted from the reset).
 *   T11 AMBAR2: the header and the records round-trip with and without groups,
 *       the hash is the chain of the groups; `oracle barriers` passes identical
 *       files, names the first differing group, refuses a mixed pair and two
 *       AMBAR2 files of different record size; --project-group0 writes AMBAR1
 *       whose hash column is group 0.
 */
#define _POSIX_C_SOURCE 200809L
#include "refexport.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

static int g_fail = 0, g_n = 0;
#define CHECK(c, msg) do { g_n++; if (c) printf("  [PASS] %s\n", msg); else { printf("  [FAIL] %s\n", msg); g_fail++; } } while (0)
#define BASIS 0xcbf29ce484222325ull

static uint64_t fnv(uint64_t h, const void *p, size_t n)
{
    const unsigned char *b = (const unsigned char *)p; size_t i;
    for (i = 0; i < n; i++) { h ^= b[i]; h *= 0x100000001b3ull; }
    return h;
}
static uint64_t le(const unsigned char *b, unsigned n) { uint64_t v = 0; unsigned k; for (k = n; k > 0; k--) v = (v << 8) | b[k - 1]; return v; }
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
static char *lines_with(const char *text, const char *pfx, unsigned *count)
{
    size_t cap = strlen(text) + 1u, o = 0; char *out = malloc(cap); const char *p = text;
    *count = 0;
    if (!out) return NULL;
    while (*p) {
        const char *e = strchr(p, '\n'); size_t len = e ? (size_t)(e - p) + 1u : strlen(p);
        if (strncmp(p, pfx, strlen(pfx)) == 0) { memcpy(out + o, p, len); o += len; (*count)++; }
        p += len;
    }
    out[o] = 0;
    return out;
}
static void tmpname(char *buf, size_t n, const char *tag)
{
    int fd; snprintf(buf, n, "/tmp/r0521_%s_XXXXXX", tag);
    fd = mkstemp(buf); if (fd >= 0) close(fd);
}
static int run(const char *exe, const char *args)
{
    char cmd[4096]; snprintf(cmd, sizeof cmd, "%s %s > /dev/null 2>&1", exe, args);
    return system(cmd);
}
static int run_out(const char *exe, const char *args, char *out, size_t cap)
{
    char cmd[4096]; FILE *p; size_t n; int rc;
    snprintf(cmd, sizeof cmd, "%s %s 2>&1", exe, args);
    p = popen(cmd, "r"); if (!p) return -1;
    n = fread(out, 1, cap - 1u, p); out[n] = 0;
    rc = pclose(p);
    return WIFEXITED(rc) ? WEXITSTATUS(rc) : -1;
}
static void write_text(const char *path, const char *text) { FILE *f = fopen(path, "w"); if (f) { fputs(text, f); fclose(f); } }
static void write_medium(const char *path, unsigned flip)
{
    FILE *f = fopen(path, "wb"); unsigned i;
    if (!f) return;
    for (i = 0; i < 901120u; i++) { unsigned v = (i * 131u + 7u) & 0xFFu; if (flip && i == 4096u) v ^= 1u; fputc((int)v, f); }
    fclose(f);
}

/* an AMBAR2 file, parsed */
typedef struct { int ok; uint32_t version, groups, rsize, flags; unsigned n; unsigned char *rec; } ambar2_t;
static ambar2_t read_ambar2(const char *path)
{
    ambar2_t a; size_t sz = 0; unsigned char *b = (unsigned char *)slurp(path, &sz);
    memset(&a, 0, sizeof a);
    if (!b || sz < 32u || memcmp(b, "AMBAR2\0\0", 8) != 0) { free(b); return a; }
    a.version = (uint32_t)le(b + 8, 4); a.groups = (uint32_t)le(b + 12, 4); a.rsize = (uint32_t)le(b + 16, 4); a.flags = (uint32_t)le(b + 20, 4);
    if (le(b + 24, 8) != 0u || a.rsize == 0u || (sz - 32u) % a.rsize != 0u) { free(b); return a; }
    a.n = (unsigned)((sz - 32u) / a.rsize);
    a.rec = malloc(sz - 32u + 1u); memcpy(a.rec, b + 32, sz - 32u);
    a.ok = 1; free(b);
    return a;
}
/* the first record at which two group files differ; -1 when identical */
static long first_diff(const ambar2_t *x, const ambar2_t *y)
{
    unsigned q;
    if (x->rsize != y->rsize) return -2;
    for (q = 0; q < x->n && q < y->n; q++) if (memcmp(x->rec + (size_t)q * x->rsize, y->rec + (size_t)q * y->rsize, x->rsize) != 0) return (long)q;
    return x->n == y->n ? -1 : (long)q;
}
static unsigned groups_differing(const ambar2_t *x, const ambar2_t *y, unsigned q)
{
    unsigned g, mask = 0;
    for (g = 0; g < 8u; g++) if (memcmp(x->rec + (size_t)q * 88u + 24u + 8u * g, y->rec + (size_t)q * 88u + 24u + 8u * g, 8) != 0) mask |= 1u << g;
    return mask;
}
static unsigned records_differing(const ambar2_t *x, const ambar2_t *y)
{
    unsigned q, n = 0;
    for (q = 0; q < x->n && q < y->n; q++) if (memcmp(x->rec + (size_t)q * x->rsize, y->rec + (size_t)q * y->rsize, x->rsize) != 0) n++;
    return n + (x->n > y->n ? x->n - y->n : y->n - x->n);
}

int main(void)
{
    char sp[256], sp2[256], ap[256], ap2[256], ap3[256], m1[256], m2[256], b1[256], b2[256], b3[256], b4[256], pj[256], args[2048], out[8192];
    printf("R0521 - the exporter's record, its grammar and /KBRST\n");
    tmpname(sp, sizeof sp, "script"); tmpname(sp2, sizeof sp2, "script2"); tmpname(ap, sizeof ap, "adf"); tmpname(ap2, sizeof ap2, "adfcopy"); tmpname(ap3, sizeof ap3, "adfflip");
    tmpname(m1, sizeof m1, "m1"); tmpname(m2, sizeof m2, "m2"); tmpname(b1, sizeof b1, "b1"); tmpname(b2, sizeof b2, "b2"); tmpname(b3, sizeof b3, "b3"); tmpname(b4, sizeof b4, "b4"); tmpname(pj, sizeof pj, "proj");
    write_medium(ap, 0); write_medium(ap2, 0); write_medium(ap3, 1);   /* synthetic media: a pattern, no disk content */

    printf("T9 the grammar\n");
    {
        rx_event_t ev;
        CHECK(rx_parse_event("5 key reset\n", &ev) == 1 && ev.kind == RX_EV_KEY_RESET && ev.frame == 5u && ev.line == 0u, "key reset at a field");
        CHECK(rx_parse_event("5:10 key reset\n", &ev) == 1 && ev.kind == RX_EV_KEY_RESET && ev.line == 10u, "key reset at field:line");
        CHECK(rx_parse_event("6 key status 1\n", &ev) == 1 && ev.kind == RX_EV_KEY_STATUS && ev.arg == 1, "key status 1");
        CHECK(rx_parse_event("6:20 key status 0\n", &ev) == 1 && ev.kind == RX_EV_KEY_STATUS && ev.arg == 0 && ev.line == 20u, "key status 0 at field:line");
        CHECK(rx_parse_event("7 pad status 3\n", &ev) == 1 && ev.kind == RX_EV_PAD_STATUS && ev.arg == 3, "pad status 3 (attached, switch device)");
        CHECK(rx_parse_event("7:30 pad status 0x2\n", &ev) == 1 && ev.kind == RX_EV_PAD_STATUS && ev.arg == 2 && ev.line == 30u, "pad status 0x2 at field:line (detached switch device)");
        CHECK(rx_parse_event("6 key status 2\n", &ev) == -1 && rx_parse_event("7 pad status 256\n", &ev) == -1 && rx_parse_event("7 pad status x\n", &ev) == -1 && rx_parse_event("5 key reset now\n", &ev) == -1,
              "out-of-range or malformed arguments are refused");
        CHECK(rx_parse_event("8:100 disk eject\n", &ev) == 1 && ev.kind == RX_EV_DISK_EJECT && ev.frame == 8u && ev.line == 100u, "*** F:L disk eject parses (R-0068-EJECT)");
        CHECK(rx_parse_event("8 disk eject\n", &ev) == 1 && ev.kind == RX_EV_DISK_EJECT && ev.line == 0u, "and the frame-only form still does");
        CHECK(rx_parse_event("12:100 key break 35\n", &ev) == 1 && ev.kind == RX_EV_KEY_BREAK && ev.arg == 0x35 && rx_parse_event("7 key tap 0x35\n", &ev) == -1, "the existing forms are unchanged");
        snprintf(out, sizeof out, "1:5 disk insert %s\n2 key status 1\n2:10 key status 0\n3:20 pad status 1\n3:30 pad status 3\n4:40 key reset\n6:100 disk eject\n", ap);
        write_text(sp, out);
        snprintf(args, sizeof args, "--fields 8 --title t9 --script %s --out %s", sp, m1); run(R0521_REFEXPORT_REF, args);
        snprintf(args, sizeof args, "--fields 8 --title t9 --script %s --out %s", sp, m2); run(R0521_REFEXPORT_NEW, args);
        {
            size_t n1 = 0, n2 = 0; char *t1 = slurp(m1, &n1), *t2 = slurp(m2, &n2); unsigned c1 = 0, c2 = 0; char *e1 = t1 ? lines_with(t1, "E ", &c1) : NULL, *e2 = t2 ? lines_with(t2, "E ", &c2) : NULL;
            CHECK(e1 && e2 && c1 == 7u && c2 == 7u && !strstr(e1, "REFUSED") && !strstr(e2, "REFUSED") && !strcmp(e1, e2),
                  "*** both builds apply all seven (insert, two key status, two pad status, key reset, F:L eject), with identical E lines");
            CHECK(e1 && strstr(e1, "E 6 100 ") != NULL, "*** the F:L eject applied at its declared line (E 6 100)");
            free(t1); free(t2); free(e1); free(e2);
        }
    }

    printf("T10 /KBRST: the Reference exporter against the new exporter\n");
    {
        size_t n1 = 0, n2 = 0; char *t1, *t2; unsigned ce1 = 0, ce2 = 0, cf1 = 0, cf2 = 0, cd1 = 0, cd2 = 0;
        write_text(sp, "# R0521 T10\n"
                       "2:0 key make 45\n"
                       "5:10 key reset\n"
                       "5:400 key make 20\n"       /* line 400 never comes: SKIPPED-late at field 6's first pass */
                       "6:0 key status 1\n"
                       "6:0 pad status 1\n"
                       "6:0 pad status 3\n"
                       "8:20 key make 45\n"
                       "9:30 mouse dx 2\n");
        snprintf(args, sizeof args, "--fields 12 --title t10 --script %s --out %s", sp, m1); run(R0521_REFEXPORT_REF, args);
        snprintf(args, sizeof args, "--fields 12 --title t10 --script %s --out %s --barriers %s", sp, m2, b1); run(R0521_REFEXPORT_NEW, args);
        t1 = slurp(m1, &n1); t2 = slurp(m2, &n2);
        CHECK(t1 && t2, "both exporters ran the script (no ROM)");
        if (t1 && t2) {
            char *e1 = lines_with(t1, "E ", &ce1), *e2 = lines_with(t2, "E ", &ce2), *f1 = lines_with(t1, "F ", &cf1), *f2 = lines_with(t2, "F ", &cf2), *d1 = lines_with(t1, "END ", &cd1), *d2 = lines_with(t2, "END ", &cd2);
            char *p; unsigned long long cck = 0; unsigned f = 0, l = 0;
            CHECK(ce1 == 8u && ce2 == 8u && !strcmp(e1, e2), "*** identical E lines, in order (8: the make, the reset, the SKIPPED-late, the STATUS and the two DEV_STATUS, the make after the reset, the dx)");
            CHECK(strstr(e1, "E 5 - - SKIPPED-late") != NULL && !strstr(e1, "REFUSED"), "the SKIPPED-late line came in the pass that takes /KBRST; nothing refused");
            CHECK(cf1 == 12u && cf2 == 12u && !strcmp(f1, f2), "*** identical F lines for all 12 fields");
            CHECK(cd1 == 1u && cd2 == 1u && !strcmp(d1, d2), "*** and the identical END line");
            p = strstr(e1, "E 8 20 ");
            if (p) sscanf(p, "E %u %u %llu", &f, &l, &cck);
            CHECK(p && cck < 3ull * 71051ull, "*** /KBRST was taken: the E line at field 8 carries a colour clock counted from a reset at the end of field 5 (< 3 fields' worth)");
            free(e1); free(e2); free(f1); free(f2); free(d1); free(d2);
        }
        free(t1); free(t2);
        {
            ambar2_t a = read_ambar2(b1); unsigned q, at = 0, rewinds = 0; uint32_t pf = 0, pv = 0, prf = 0, prv = 0;
            for (q = 0; a.ok && q < a.n; q++) {
                uint32_t fr = (uint32_t)le(a.rec + (size_t)q * a.rsize, 4); uint16_t vp = (uint16_t)le(a.rec + (size_t)q * a.rsize + 4, 2);
                if (q > 0 && fr < prf) { rewinds++; if (rewinds == 1u) { at = q; pf = prf; pv = prv; } }
                prf = fr; prv = vp;
            }
            printf("       the barrier stamps rewind once, after the record of frame %u line %u\n", (unsigned)pf, (unsigned)pv);
            CHECK(a.ok && rewinds == 1u && pf == 5u && pv >= 311u && le(a.rec + (size_t)at * a.rsize, 4) == 0u,
                  "*** the machine reset came at the field-closing boundary after the key reset: the first stamp of frame 0 follows the record of field 5's last line");
            free(a.rec);
        }
    }

    printf("T6 the models and the publications in group 7\n");
    {
        ambar2_t x, y; long d; unsigned mask;
        write_text(sp, "# R0521 T6: no event\n");
        write_text(sp2, "3:50 key status 1\n");
        snprintf(args, sizeof args, "--fields 6 --title t6 --script %s --out %s --barriers %s --barrier-groups", sp, m1, b1); run(R0521_REFEXPORT_NEW, args);
        snprintf(args, sizeof args, "--fields 6 --title t6 --script %s --out %s --barriers %s --barrier-groups", sp2, m2, b2); run(R0521_REFEXPORT_NEW, args);
        x = read_ambar2(b1); y = read_ambar2(b2);
        d = (x.ok && y.ok) ? first_diff(&x, &y) : -3;
        mask = d >= 0 ? groups_differing(&x, &y, (unsigned)d) : 0u;
        printf("       key status: first difference at barrier %ld (frame %u line %u), groups 0x%02x, %u record(s) differ\n", d,
               d >= 0 ? (unsigned)le(x.rec + (size_t)d * 88u, 4) : 0u, d >= 0 ? (unsigned)le(x.rec + (size_t)d * 88u + 4, 2) : 0u, mask, (x.ok && y.ok) ? records_differing(&x, &y) : 0u);
        CHECK(d >= 0 && mask == 0x80u && records_differing(&x, &y) == 1u && le(x.rec + (size_t)d * 88u, 4) == 3u,
              "*** a keyboard STATUS (a no-op in the model): the runs differ at one barrier only, in group 7 only - the publication, folded into the first barrier of the boundary that processed it (field 3)");
        free(x.rec); free(y.rec);
        write_text(sp2, "3:50 key make 45\n");
        snprintf(args, sizeof args, "--fields 6 --title t6 --script %s --out %s --barriers %s --barrier-groups", sp2, m2, b2); run(R0521_REFEXPORT_NEW, args);
        x = read_ambar2(b1); y = read_ambar2(b2);
        d = (x.ok && y.ok) ? first_diff(&x, &y) : -3;
        mask = d >= 0 ? groups_differing(&x, &y, (unsigned)d) : 0u;
        CHECK(d >= 0 && mask == 0x80u && le(x.rec + (size_t)d * 88u, 4) == 3u, "*** a key make: the first difference is at that boundary's first barrier, in group 7 only (the publication and the model's queue)");
        free(x.rec); free(y.rec);
        snprintf(args, sizeof args, "barriers --a %s --b %s", b1, b2);
        CHECK(run_out(R0521_ORACLE, args, out, sizeof out) == 1 && strstr(out, "first differing group 7") != NULL, "*** oracle barriers names the first differing group (7)");
        /* a disk insert by medium_id */
        snprintf(out, sizeof out, "2:40 disk insert %s\n", ap); write_text(sp, out);
        snprintf(out, sizeof out, "2:40 disk insert %s\n", ap2); write_text(sp2, out);
        snprintf(args, sizeof args, "--fields 5 --title t6d --script %s --out %s --barriers %s --barrier-groups", sp, m1, b1); run(R0521_REFEXPORT_NEW, args);
        snprintf(args, sizeof args, "--fields 5 --title t6d --script %s --out %s --barriers %s --barrier-groups", sp2, m2, b2); run(R0521_REFEXPORT_NEW, args);
        {
            size_t n1 = 0, n2 = 0; char *f1 = slurp(b1, &n1), *f2 = slurp(b2, &n2);
            CHECK(f1 && f2 && n1 == n2 && n1 > 32u && memcmp(f1, f2, n1) == 0, "*** the same medium inserted from two different paths: byte-identical barrier files (the insert is recorded by medium_id, never by its path)");
            free(f1); free(f2);
        }
        snprintf(out, sizeof out, "2:40 disk insert %s\n", ap3); write_text(sp2, out);
        snprintf(args, sizeof args, "--fields 5 --title t6d --script %s --out %s --barriers %s --barrier-groups", sp2, m2, b2); run(R0521_REFEXPORT_NEW, args);
        x = read_ambar2(b1); y = read_ambar2(b2);
        d = (x.ok && y.ok) ? first_diff(&x, &y) : -3;
        mask = d >= 0 ? groups_differing(&x, &y, (unsigned)d) : 0u;
        CHECK(d >= 0 && mask == 0xA0u && le(x.rec + (size_t)d * 88u, 4) == 2u, "*** a medium one byte different: the first difference is at the insert's boundary, in group 5 (identity) and group 7 (the publication) only");
        free(x.rec); free(y.rec);
    }

    printf("T11 AMBAR2 and oracle barriers\n");
    {
        ambar2_t a, g; unsigned q, same = 0, chain = 0; size_t nm = 0; char *mt; unsigned long long nb = 0, wr = 0;
        write_text(sp, "1:10 key make 45\n2:20 mouse dx 3\n");
        snprintf(args, sizeof args, "--fields 6 --title t11 --script %s --out %s --barriers %s", sp, m1, b1); run(R0521_REFEXPORT_NEW, args);
        snprintf(args, sizeof args, "--fields 6 --title t11 --script %s --out %s --barriers %s --barrier-groups", sp, m2, b2); run(R0521_REFEXPORT_NEW, args);
        a = read_ambar2(b1); g = read_ambar2(b2);
        mt = slurp(m1, &nm); if (mt && strstr(mt, "\nbarriers ")) sscanf(strstr(mt, "\nbarriers ") + 1, "barriers %llu writes %llu", &nb, &wr);
        CHECK(a.ok && a.version == 1u && a.groups == 8u && a.rsize == 24u && a.flags == 0u, "the default form: AMBAR2, a header record of version 1, 8 groups, 24-byte records, no group flag");
        CHECK(g.ok && g.version == 1u && g.groups == 8u && g.rsize == 88u && g.flags == 1u, "--barrier-groups: 88-byte records, the group flag set");
        CHECK(a.ok && g.ok && a.n == g.n && a.n == nb && nb >= 6u * 312u, "*** both carry one record per barrier the manifest's footer counts");
        for (q = 0; a.ok && g.ok && q < a.n && q < g.n; q++) {
            uint64_t h = BASIS; unsigned k;
            if (memcmp(a.rec + (size_t)q * 24u, g.rec + (size_t)q * 88u, 24) == 0) same++;
            for (k = 0; k < 8u; k++) h = fnv(h, g.rec + (size_t)q * 88u + 24u + 8u * k, 8);
            if (h == le(g.rec + (size_t)q * 88u + 16u, 8)) chain++;
        }
        CHECK(a.ok && same == a.n, "*** with and without groups, the same (frame, vpos, serial, hash) records");
        CHECK(g.ok && chain == g.n, "*** every record's hash is FNV-1a 64 over its eight group hashes, read back as little-endian words");
        {
            size_t sz = 0; char *raw = slurp(b1, &sz);
            CHECK(raw && (sz - 8u) % 24u == 0u, "the default form keeps (size - 8) % 24 == 0, so the frozen checks' arithmetic holds");
            free(raw);
        }
        snprintf(args, sizeof args, "barriers --a %s --b %s", b2, b2);
        CHECK(run_out(R0521_ORACLE, args, out, sizeof out) == 0 && strstr(out, "BARRIERS PASS") != NULL, "oracle barriers: identical AMBAR2 files pass");
        snprintf(args, sizeof args, "barriers --a %s --b %s", b1, b2);
        CHECK(run_out(R0521_ORACLE, args, out, sizeof out) == 2 && strstr(out, "record size") != NULL, "*** two AMBAR2 files of different record size are refused");
        snprintf(args, sizeof args, "barriers --project-group0 %s %s", b2, pj);
        CHECK(run_out(R0521_ORACLE, args, out, sizeof out) == 0, "--project-group0 runs");
        {
            size_t sz = 0; unsigned char *p = (unsigned char *)slurp(pj, &sz); unsigned ok = 0;
            if (p && sz >= 8u && memcmp(p, "AMBAR1\0\0", 8) == 0 && (sz - 8u) % 24u == 0u && (sz - 8u) / 24u == g.n) {
                for (q = 0; q < g.n; q++) {
                    const unsigned char *r = p + 8u + (size_t)q * 24u, *s = g.rec + (size_t)q * 88u;
                    uint32_t fr; uint16_t vp; uint64_t li, h;
                    memcpy(&fr, r, 4); memcpy(&vp, r + 4, 2); memcpy(&li, r + 8, 8); memcpy(&h, r + 16, 8);
                    if (fr == (uint32_t)le(s, 4) && vp == (uint16_t)le(s + 4, 2) && li == le(s + 8, 8) && h == le(s + 24, 8)) ok++;
                }
            }
            CHECK(ok == g.n && g.n > 0u, "*** the projection is AMBAR1 (its magic and native records) whose hash column is group 0, record for record");
            free(p);
        }
        snprintf(args, sizeof args, "barriers --a %s --b %s", pj, pj);
        CHECK(run_out(R0521_ORACLE, args, out, sizeof out) == 0 && strstr(out, "BARRIERS PASS") != NULL, "AMBAR1 is still read: the projection against itself passes");
        snprintf(args, sizeof args, "barriers --a %s --b %s", pj, b2);
        CHECK(run_out(R0521_ORACLE, args, out, sizeof out) == 2 && strstr(out, "mixed pair") != NULL, "*** a mixed pair (AMBAR1 against AMBAR2) is refused");
        snprintf(args, sizeof args, "barriers --project-group0 %s %s", b1, b4);
        CHECK(run_out(R0521_ORACLE, args, out, sizeof out) == 2, "the projection refuses an AMBAR2 file without groups");
        free(a.rec); free(g.rec); free(mt);
        CHECK(run(R0521_REFEXPORT_REF, "--fields 2 --barrier-groups") != 0 && run(R0521_REFEXPORT_NEW, "--fields 2 --barrier-groups") != 0,
              "--barrier-groups is refused by the Reference build, and without --barriers by the new one");
        (void)b3;
    }

    unlink(sp); unlink(sp2); unlink(ap); unlink(ap2); unlink(ap3); unlink(m1); unlink(m2); unlink(b1); unlink(b2); unlink(b3); unlink(b4); unlink(pj);
    printf("%d checks, %d failures\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
