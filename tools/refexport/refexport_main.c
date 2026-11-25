/* refexport_main.c - command line of the exporter (R0508). */
#include "refexport.h"
#include <stdlib.h>
#include <string.h>
/* R0522 (ADR-0070 D6): the build identity - the commit and a dirty flag,
 * generated AT BUILD TIME by tools/build_identity.cmake (a custom target run
 * on every build), printed by --version and compared by tools/board_compare.sh
 * with the identity the board's hash image prints in its banner. */
#include "am_build_identity.h"
static void usage(void) {
    fprintf(stderr, "usage: refexport --version\n       refexport --rom ROM [--adf ADF] --fields N [--title T] [--script S] [--stages F] [--barriers F [--barrier-groups] (new machine only)]\n"
                    "                 [--frames DIR --every N] [--audio FILE] [--commit HASH] [--out MANIFEST] [--profile FILE] [--rows FILE]\n"); }
#ifdef RX_CORES
#include "rx_cores.h"
#endif
int main(int argc, char **argv) {
    rx_options_t o; FILE *out = stdout; int i; const char *outp = NULL; memset(&o, 0, sizeof o);
    for (i = 1; i < argc; i++) if (!strcmp(argv[i], "--version")) { printf("refexport id=%s\n", AM_BUILD_ID); return 0; }   /* R0522 */
    for (i = 1; i < argc; i++) {
        const char *a = argv[i]; const char *v = (i + 1 < argc) ? argv[i + 1] : NULL;
        if (!strcmp(a, "--barrier-groups")) { o.barrier_groups = 1; continue; }   /* R0521: a flag, no value */
#ifdef AM_EXT_DRIVES
        if (!strcmp(a, "--machine-profile") && v) { o.machine_profile = v; i++; continue; }   /* R0570 (ADR-0091 D8.1): refexport_xd only */
        if (!strncmp(a, "--adf-df", 8) && a[8] >= '1' && a[8] <= '3' && a[9] == 0 && v) { o.adf_df[a[8] - '1'] = v; i++; continue; }   /* R0571 (spec 8.1) */
#endif
#ifdef RX_CORES
        if (!strcmp(a, "--cores-delay-seed") && v) { rx_cores_set_delay_seed(strtoull(v, 0, 10)); i++; continue; }   /* R0541 (ADR-0080 D10.6 (c)) */
#endif
        if (!strcmp(a, "--rom") && v) o.rom_path = v; else if (!strcmp(a, "--adf") && v) o.adf_path = v;
        else if (!strcmp(a, "--fields") && v) o.fields = (uint32_t)strtoul(v, 0, 10); else if (!strcmp(a, "--title") && v) o.title = v;
        else if (!strcmp(a, "--script") && v) o.script_path = v; else if (!strcmp(a, "--stages") && v) o.stages_path = v;
        else if (!strcmp(a, "--frames") && v) o.frames_dir = v; else if (!strcmp(a, "--every") && v) o.frames_every = (unsigned)strtoul(v, 0, 10);
        else if (!strcmp(a, "--audio") && v) o.audio_path = v; else if (!strcmp(a, "--commit") && v) o.machine_commit = v;
        else if (!strcmp(a, "--out") && v) outp = v; else if (!strcmp(a, "--profile") && v) o.profile_path = v; else if (!strcmp(a, "--rows") && v) o.rows_path = v; else if (!strcmp(a, "--barriers") && v) o.barriers_path = v; else { usage(); return 2; }
        i++;
    }
    if (o.fields == 0) { usage(); return 2; }
    if (outp) { out = fopen(outp, "w"); if (!out) { perror(outp); return 2; } }
    { int r = rx_run(&o, out, stderr); if (out != stdout) fclose(out); return r; }
}
