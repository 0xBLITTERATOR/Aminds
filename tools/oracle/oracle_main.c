/* oracle_main.c - command line (R0513): oracle frames --ref ROWS --new ROWS [--events FILE] [--drift N] [--fields N] */
#include "oracle.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv) {
    const char *ref = NULL, *neu = NULL, *ev = NULL; int32_t drift = 0; uint32_t fields = 0xFFFFFFFFu; int i; ao_frames_report_t rep;
    if (argc >= 2 && !strcmp(argv[1], "barriers")) {
        /* R0517 (ADR-0063 D5): two AMBAR1 streams, identical at every barrier or
         * the first difference named. Exit 0 = identical, 1 = differ, 2 = usage/IO. */
        const char *ap = NULL, *bp = NULL; FILE *fa, *fb; unsigned char ra[24], rb[24], ha[8], hb[8]; unsigned long long n = 0;
        for (i = 2; i < argc; i++) { const char *a = argv[i]; const char *v = (i + 1 < argc) ? argv[i + 1] : NULL;
            if (!strcmp(a, "--a") && v) ap = v; else if (!strcmp(a, "--b") && v) bp = v; else { fprintf(stderr, "oracle barriers: bad argument %s\n", a); return 2; } i++; }
        if (!ap || !bp) { fprintf(stderr, "usage: oracle barriers --a AMBAR1 --b AMBAR1\n"); return 2; }
        fa = fopen(ap, "rb"); fb = fopen(bp, "rb"); if (!fa || !fb) { fprintf(stderr, "oracle barriers: cannot open\n"); return 2; }
        if (fread(ha, 1, 8, fa) != 8 || fread(hb, 1, 8, fb) != 8 || memcmp(ha, "AMBAR1\0\0", 8) || memcmp(hb, "AMBAR1\0\0", 8)) { fprintf(stderr, "oracle barriers: not AMBAR1\n"); return 2; }
        for (;;) { size_t na = fread(ra, 1, 24, fa), nb = fread(rb, 1, 24, fb);
            if (na == 0 && nb == 0) { printf("BARRIERS PASS identical at %llu barriers\n", n); return 0; }
            if (na != 24 || nb != 24) { printf("BARRIERS FAIL streams differ in length after %llu barriers\n", n); return 1; }
            if (memcmp(ra, rb, 24) != 0) { uint32_t fr; uint16_t vp; uint64_t li, xa, xb; memcpy(&fr, ra, 4); memcpy(&vp, ra + 4, 2); memcpy(&li, ra + 8, 8); memcpy(&xa, ra + 16, 8); memcpy(&xb, rb + 16, 8);
                printf("BARRIERS FAIL first difference at barrier %llu: frame %u vpos %u line %llu hash %016llx vs %016llx\n", n, (unsigned)fr, (unsigned)vp, (unsigned long long)li, (unsigned long long)xa, (unsigned long long)xb); return 1; }
            n++; }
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
