/* scratch: the lines closed by each step of State of the Art (serial schedule), histogram and per-field maximum */
#define _GNU_SOURCE
#include <stdio.h>
#include "cores_harness.h"
static am_machine_t M; static am_present_log_t LOG; static am_disk_medium_t MED; static hx_rec_t REC;
int main(int argc, char **argv)
{
    uint64_t fields = argc > 1 ? strtoull(argv[1], 0, 10) : 3100, steps = 0, last_f = 0, fmax = 0, i;
    static uint64_t hist[2048]; static uint64_t fmaxh[2048]; uint64_t nf = 0;
    static const unsigned th[8] = {16, 32, 64, 96, 128, 160, 192, 229};
    hx_rec_init(&REC, 0);
    if (!hx_load_rom() || !hx_load_adf(0, &MED) || !hx_boot(&M, hx_rom, hx_rom_len, &MED) || !hx_attach(&M, &REC, &LOG)) return 1;
    while (M.bus.fields_closed < fields) {
        uint64_t k;
        if (am_machine_step(&M) != AM_OK) return 2;
        hx_after_step(&REC);
        k = M.bus.step_close_k; if (k > 2047) k = 2047;
        hist[k]++; if (k > fmax) fmax = k;
        if (M.bus.fields_closed != last_f) { fmaxh[fmax]++; nf++; fmax = 0; last_f = M.bus.fields_closed; }
        steps++;
    }
    printf("fields %llu steps %llu\n", (unsigned long long)M.bus.fields_closed, (unsigned long long)steps);
    for (i = 0; i < 2048; i++) if (hist[i] && i >= 1) printf("step of %llu lines: %llu\n", (unsigned long long)i, (unsigned long long)hist[i]);
    { int t; for (t = 7; t >= 0; t--) { uint64_t j, c = 0; for (j = th[t]; j < 2048; j++) c += fmaxh[j]; printf("fields whose longest step is >= %u lines: %llu of %llu\n", th[t], (unsigned long long)c, (unsigned long long)nf); } }
    return 0;
}
