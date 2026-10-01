/* oracle_main.c - command line (R0513): oracle frames --ref ROWS --new ROWS [--events FILE] [--drift N] [--fields N] */
#include "oracle.h"
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv) {
    const char *ref = NULL, *neu = NULL, *ev = NULL; int32_t drift = 0; uint32_t fields = 0xFFFFFFFFu; int i; ao_frames_report_t rep;
    if (argc < 2 || strcmp(argv[1], "frames") != 0) { fprintf(stderr, "usage: oracle frames --ref ROWS --new ROWS [--events FILE] [--drift N] [--fields N]\n"); return 2; }
    for (i = 2; i < argc; i++) { const char *a = argv[i]; const char *v = (i + 1 < argc) ? argv[i + 1] : NULL;
        if (!strcmp(a, "--ref") && v) ref = v; else if (!strcmp(a, "--new") && v) neu = v; else if (!strcmp(a, "--events") && v) ev = v;
        else if (!strcmp(a, "--drift") && v) drift = (int32_t)strtol(v, 0, 10); else if (!strcmp(a, "--fields") && v) fields = (uint32_t)strtoul(v, 0, 10);
        else { fprintf(stderr, "oracle: bad argument %s\n", a); return 2; } i++; }
    if (!ref || !neu) { fprintf(stderr, "oracle: --ref and --new required\n"); return 2; }
    return ao_frames_run(ref, neu, ev, drift, fields, stdout, &rep);
}
