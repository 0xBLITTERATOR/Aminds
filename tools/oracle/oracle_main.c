/* oracle_main.c - command line (R0513): oracle frames --ref ROWS --new ROWS [--events FILE] [--drift N] [--fields N] */
#include "oracle.h"
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv) {
    const char *ref = NULL, *neu = NULL, *ev = NULL; int32_t drift = 0; uint32_t fields = 0xFFFFFFFFu; int i; ao_frames_report_t rep;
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
