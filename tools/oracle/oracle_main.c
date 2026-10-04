/* oracle_main.c - command line (R0513): oracle frames --ref ROWS --new ROWS [--events FILE] [--drift N] [--fields N] */
#include "oracle.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_input_record.h"   /* R0522 (ADR-0070 D6): the [BH] fold and FNV-1a */
/* ---- R0521 (ADR-0069 D8): AMBAR1 / AMBAR2 ------------------------------ */
typedef struct { FILE *f; int v2; uint32_t version, groups, rsize, flags; } ob_file_t;
static uint64_t ob_le(const unsigned char *b, unsigned n) { uint64_t v = 0; unsigned k; for (k = n; k > 0; k--) v = (v << 8) | b[k - 1]; return v; }
/* opens and validates the magic (and AMBAR2's header record); 0 on success */
static int ob_open(ob_file_t *o, const char *path)
{
    unsigned char m[8], hd[24];
    memset(o, 0, sizeof *o);
    o->f = fopen(path, "rb");
    if (!o->f) { fprintf(stderr, "oracle barriers: cannot open %s\n", path); return -1; }
    if (fread(m, 1, 8, o->f) != 8) { fprintf(stderr, "oracle barriers: %s: not AMBAR1 or AMBAR2\n", path); return -1; }
    if (!memcmp(m, "AMBAR1\0\0", 8)) { o->rsize = 24; return 0; }
    if (memcmp(m, "AMBAR2\0\0", 8)) { fprintf(stderr, "oracle barriers: %s: not AMBAR1 or AMBAR2\n", path); return -1; }
    if (fread(hd, 1, 24, o->f) != 24) { fprintf(stderr, "oracle barriers: %s: AMBAR2 without its header record\n", path); return -1; }
    o->v2 = 1; o->version = (uint32_t)ob_le(hd, 4); o->groups = (uint32_t)ob_le(hd + 4, 4); o->rsize = (uint32_t)ob_le(hd + 8, 4); o->flags = (uint32_t)ob_le(hd + 12, 4);
    if (o->version != 1u || o->groups != 8u || !((o->rsize == 24u && (o->flags & 1u) == 0u) || (o->rsize == 88u && (o->flags & 1u) == 1u))
        || (o->flags & ~1u) != 0u || ob_le(hd + 16, 8) != 0u) {
        fprintf(stderr, "oracle barriers: %s: AMBAR2 header not understood (version %u, groups %u, record size %u, flags %u)\n", path,
                (unsigned)o->version, (unsigned)o->groups, (unsigned)o->rsize, (unsigned)o->flags);
        return -1;
    }
    return 0;
}
static int ob_compare(const char *ap, const char *bp)
{
    ob_file_t a, b; unsigned char ra[88], rb[88]; unsigned long long n = 0; int rc = 2;
    memset(&a, 0, sizeof a); memset(&b, 0, sizeof b);
    if (ob_open(&a, ap) != 0 || ob_open(&b, bp) != 0) goto done;
    if (a.v2 != b.v2) { fprintf(stderr, "oracle barriers: a mixed pair (AMBAR1 against AMBAR2) is refused\n"); goto done; }
    if (a.v2 && (a.version != b.version || a.groups != b.groups || a.rsize != b.rsize)) {
        fprintf(stderr, "oracle barriers: the two AMBAR2 files differ in version, group count or record size (%u/%u/%u against %u/%u/%u) - refused\n",
                (unsigned)a.version, (unsigned)a.groups, (unsigned)a.rsize, (unsigned)b.version, (unsigned)b.groups, (unsigned)b.rsize);
        goto done;
    }
    for (;;) { size_t na = fread(ra, 1, a.rsize, a.f), nb = fread(rb, 1, b.rsize, b.f);
        if (na == 0 && nb == 0) { printf("BARRIERS PASS identical at %llu barriers\n", n); rc = 0; goto done; }
        if (na != a.rsize || nb != b.rsize) { printf("BARRIERS FAIL streams differ in length after %llu barriers\n", n); rc = 1; goto done; }
        if (memcmp(ra, rb, a.rsize) != 0) {
            uint32_t fr = (uint32_t)ob_le(ra, 4); uint16_t vp = (uint16_t)ob_le(ra + 4, 2); uint64_t li = ob_le(ra + 8, 8), xa = ob_le(ra + 16, 8), xb = ob_le(rb + 16, 8);
            if (!a.v2) { memcpy(&fr, ra, 4); memcpy(&vp, ra + 4, 2); memcpy(&li, ra + 8, 8); memcpy(&xa, ra + 16, 8); memcpy(&xb, rb + 16, 8); }   /* AMBAR1: native order */
            printf("BARRIERS FAIL first difference at barrier %llu: frame %u vpos %u line %llu hash %016llx vs %016llx", n, (unsigned)fr, (unsigned)vp, (unsigned long long)li, (unsigned long long)xa, (unsigned long long)xb);
            if (a.rsize == 88u) { unsigned g; for (g = 0; g < 8u; g++) if (memcmp(ra + 24 + 8u * g, rb + 24 + 8u * g, 8) != 0) break;
                if (g < 8u) printf(": first differing group %u (%016llx vs %016llx)", g, (unsigned long long)ob_le(ra + 24 + 8u * g, 8), (unsigned long long)ob_le(rb + 24 + 8u * g, 8));
                else printf(": no group differs"); }
            printf("\n"); rc = 1; goto done; }
        n++; }
done:
    if (a.f) fclose(a.f);
    if (b.f) fclose(b.f);
    return rc;
}
static int ob_project(const char *in, const char *outp)
{
    ob_file_t a; FILE *o = NULL; unsigned char r[88]; unsigned long long n = 0; int rc = 2;
    if (ob_open(&a, in) != 0) goto done;
    if (!a.v2 || a.rsize != 88u) { fprintf(stderr, "oracle barriers: --project-group0 needs an AMBAR2 file with groups\n"); goto done; }
    o = fopen(outp, "wb");
    if (!o) { fprintf(stderr, "oracle barriers: cannot write %s\n", outp); goto done; }
    fwrite("AMBAR1\0\0", 1, 8, o);
    for (;;) { size_t na = fread(r, 1, 88, a.f); uint32_t fr; uint16_t vp, z = 0; uint64_t li, g0; unsigned char w[24];
        if (na == 0) break;
        if (na != 88) { fprintf(stderr, "oracle barriers: %s: a truncated record after %llu\n", in, n); goto done; }
        fr = (uint32_t)ob_le(r, 4); vp = (uint16_t)ob_le(r + 4, 2); li = ob_le(r + 8, 8); g0 = ob_le(r + 24, 8);
        memcpy(w, &fr, 4); memcpy(w + 4, &vp, 2); memcpy(w + 6, &z, 2); memcpy(w + 8, &li, 8); memcpy(w + 16, &g0, 8);   /* AMBAR1's native layout */
        fwrite(w, 1, 24, o); n++; }
    printf("PROJECTED %llu barriers: group 0 as the hash column\n", n); rc = 0;
done:
    if (o && fclose(o) != 0) rc = 2;
    if (a.f) fclose(a.f);
    return rc;
}
/* R0522 (ADR-0070 D4, D6): --fold-fields IN - the board's [BH] partition of a
 * barrier stream: a field is a maximal run of consecutive barriers whose
 * record stamp has the same frame; one line per partition, "<index> <frame>
 * <first serial> <barriers> <fold>", the fold the shared unit's
 * am_inrec_bh_fold over the barrier hashes from the offset basis. Every
 * partition is printed, the last one too, which the stream may have cut: a
 * reader counting complete partitions counts all but the last. */
static int ob_fold_fields(const char *in)
{
    ob_file_t a; unsigned char r[88]; unsigned long long idx = 0, n = 0, bars = 0; uint32_t pfr = 0; uint64_t first = 0, fold = 0; int open = 0, rc = 2;
    if (ob_open(&a, in) != 0) goto done;
    for (;;) { size_t na = fread(r, 1, a.rsize, a.f); uint32_t fr; uint64_t li, h;
        if (na == 0) break;
        if (na != a.rsize) { fprintf(stderr, "oracle barriers: %s: a truncated record after %llu\n", in, n); goto done; }
        if (a.v2) { fr = (uint32_t)ob_le(r, 4); li = ob_le(r + 8, 8); h = ob_le(r + 16, 8); }
        else { memcpy(&fr, r, 4); memcpy(&li, r + 8, 8); memcpy(&h, r + 16, 8); }   /* AMBAR1: native order */
        if (open && fr != pfr) { printf("%llu %u %llu %llu %016llx\n", idx++, (unsigned)pfr, (unsigned long long)first, bars, (unsigned long long)fold); open = 0; }
        if (!open) { open = 1; pfr = fr; first = li; bars = 0; fold = AM_INREC_FNV_INIT; }
        fold = am_inrec_bh_fold(fold, h); bars++; n++; }
    if (open) printf("%llu %u %llu %llu %016llx\n", idx, (unsigned)pfr, (unsigned long long)first, bars, (unsigned long long)fold);
    rc = 0;
done:
    if (a.f) fclose(a.f);
    return rc;
}

/* R0522 (ADR-0070 D6): fnv FILE... - each file's FNV-1a 64 as %016llx, one per
 * line in argument order (the medium identity's function: am_drive_insert's
 * medium_id over an ADF's 901,120 bytes). */
static int o_fnv(int argc, char **argv)
{
    int i;
    if (argc < 3) { fprintf(stderr, "usage: oracle fnv FILE [FILE...]\n"); return 2; }
    for (i = 2; i < argc; i++) {
        FILE *f = fopen(argv[i], "rb"); unsigned char b[65536]; size_t k; uint64_t h = AM_INREC_FNV_INIT;
        if (!f) { fprintf(stderr, "oracle fnv: cannot open %s\n", argv[i]); return 2; }
        while ((k = fread(b, 1, sizeof b, f)) > 0) h = am_inrec_fnv(h, b, k);
        if (ferror(f)) { fclose(f); fprintf(stderr, "oracle fnv: cannot read %s\n", argv[i]); return 2; }
        fclose(f);
        printf("%016llx\n", (unsigned long long)h);
    }
    return 0;
}

int main(int argc, char **argv) {
    const char *ref = NULL, *neu = NULL, *ev = NULL; int32_t drift = 0; uint32_t fields = 0xFFFFFFFFu; int i; ao_frames_report_t rep;
    if (argc >= 2 && !strcmp(argv[1], "fnv")) return o_fnv(argc, argv);   /* R0522 (ADR-0070 D6) */
    if (argc >= 2 && !strcmp(argv[1], "barriers")) {
        /* R0517 (ADR-0063 D5): two barrier streams, identical at every barrier or
         * the first difference named. Exit 0 = identical, 1 = differ, 2 = usage/IO.
         * R0521 (ADR-0069 D8): AMBAR1 or AMBAR2 (with or without groups); a mixed
         * pair is refused, and two AMBAR2 files whose version, group count or
         * record size differ; with groups on both sides the first differing
         * group is named. --project-group0 IN OUT writes an AMBAR1-format stream
         * whose hash column is group 0 (ADR-0069 D10's continuity check). */
        const char *ap = NULL, *bp = NULL, *pin = NULL, *pout = NULL, *ff = NULL;
        for (i = 2; i < argc; i++) { const char *a = argv[i]; const char *v = (i + 1 < argc) ? argv[i + 1] : NULL;
            if (!strcmp(a, "--project-group0") && v && i + 2 < argc) { pin = v; pout = argv[i + 2]; i += 2; continue; }
            if (!strcmp(a, "--fold-fields") && v) { ff = v; i++; continue; }   /* R0522 (ADR-0070 D6) */
            if (!strcmp(a, "--a") && v) ap = v; else if (!strcmp(a, "--b") && v) bp = v; else { fprintf(stderr, "oracle barriers: bad argument %s\n", a); return 2; } i++; }
        if (ff) { if (ap || bp || pin) { fprintf(stderr, "oracle barriers: --fold-fields takes no other argument\n"); return 2; } return ob_fold_fields(ff); }
        if (pin) { if (ap || bp) { fprintf(stderr, "oracle barriers: --project-group0 takes no --a/--b\n"); return 2; } return ob_project(pin, pout); }
        if (!ap || !bp) { fprintf(stderr, "usage: oracle barriers --a FILE --b FILE   (AMBAR1 or AMBAR2)\n       oracle barriers --project-group0 AMBAR2_WITH_GROUPS AMBAR1_OUT\n       oracle barriers --fold-fields AMBAR_FILE\n       oracle fnv FILE [FILE...]\n"); return 2; }
        return ob_compare(ap, bp);
    }
    if (argc >= 2 && !strcmp(argv[1], "progress")) {
        const char *mp = NULL, *rr = NULL, *nr = NULL, *evp = NULL; double eps = 0.0; uint32_t q = 0; ao_progress_report_t pr;
        for (i = 2; i < argc; i++) { const char *a = argv[i]; const char *v = (i + 1 < argc) ? argv[i + 1] : NULL;
            if (!strcmp(a, "--manifest") && v) mp = v; else if (!strcmp(a, "--ref") && v) rr = v; else if (!strcmp(a, "--new") && v) nr = v; else if (!strcmp(a, "--events") && v) evp = v;
            else if (!strcmp(a, "--epsilon") && v) eps = atof(v); else if (!strcmp(a, "--quiescent") && v) q = (uint32_t)strtoul(v, 0, 10);
            else { fprintf(stderr, "oracle progress: bad argument %s\n", a); return 2; } i++; }
        if (!mp || !rr || !nr) { fprintf(stderr, "usage: oracle progress --manifest REF_MANIFEST --ref ROWS --new ROWS [--events FILE] [--epsilon E] [--quiescent N]\n"); return 2; }
        return ao_progress_run(mp, rr, nr, evp, eps, q, stdout, &pr);
    }
    if (argc >= 2 && !strcmp(argv[1], "audio")) {
        const char *rp = NULL, *np = NULL, *mp = NULL, *evp = NULL; double tol = 1.0, fl = -60.0; int spec = 1; uint32_t nfl = 0xFFFFFFFFu; ao_audio_report_t ar;
        for (i = 2; i < argc; i++) { const char *a = argv[i]; const char *v = (i + 1 < argc) ? argv[i + 1] : NULL;
            if (!strcmp(a, "--ref") && v) rp = v; else if (!strcmp(a, "--new") && v) np = v; else if (!strcmp(a, "--manifest") && v) mp = v; else if (!strcmp(a, "--events") && v) evp = v;
            else if (!strcmp(a, "--tol-db") && v) tol = atof(v); else if (!strcmp(a, "--floor-dbfs") && v) fl = atof(v); else if (!strcmp(a, "--no-spectral")) { spec = 0; i--; } else if (!strcmp(a, "--fields") && v) nfl = (uint32_t)strtoul(v, 0, 10);
            else { fprintf(stderr, "oracle audio: bad argument %s\n", a); return 2; } i++; }
        if (!rp || !np || !mp) { fprintf(stderr, "usage: oracle audio --ref PCM --new PCM --manifest REF_MANIFEST [--events FILE] [--tol-db 1.0] [--floor-dbfs -60] [--no-spectral] [--fields N]\n"); return 2; }
        return ao_audio_run(rp, np, mp, evp, tol, fl, spec, nfl, stdout, &ar);
    }
    if (argc < 2 || strcmp(argv[1], "frames") != 0) { fprintf(stderr, "usage: oracle frames --ref ROWS --new ROWS [--events FILE] [--drift N] [--fields N]\n       oracle audio --ref PCM --new PCM --manifest M [--events FILE] [--tol-db 1.0]\n"); return 2; }
    for (i = 2; i < argc; i++) { const char *a = argv[i]; const char *v = (i + 1 < argc) ? argv[i + 1] : NULL;
        if (!strcmp(a, "--ref") && v) ref = v; else if (!strcmp(a, "--new") && v) neu = v; else if (!strcmp(a, "--events") && v) ev = v;
        else if (!strcmp(a, "--drift") && v) drift = (int32_t)strtol(v, 0, 10); else if (!strcmp(a, "--fields") && v) fields = (uint32_t)strtoul(v, 0, 10);
        else { fprintf(stderr, "oracle: bad argument %s\n", a); return 2; } i++; }
    if (!ref || !neu) { fprintf(stderr, "oracle: --ref and --new required\n"); return 2; }
    return ao_frames_run(ref, neu, ev, drift, fields, stdout, &rep);
}
