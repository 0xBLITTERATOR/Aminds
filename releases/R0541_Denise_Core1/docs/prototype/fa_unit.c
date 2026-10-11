/* R0541 Gate 1 - F-A demonstration (NON-NORMATIVE scratch; the committed form is T-FA in R0541's tests).
 * Claim (Gate 0 F-A): on a schedule where Denise's replay of a field's last line happens after the wrap clock, the log's
 * end-of-field marker (evaluated from the timing AT THE APPEND, am_bus.c bus_pres_push_row) is not set, so on_frame is not called
 * by the drain. Control: the serial (host) schedule on the same program calls on_frame once per field.
 * Driver "cores-like": the test-only deferred schedule (am_bus_den_defer) with the log attached by hand (the machine refuses the
 * combination, R-PRES-DEFER) and, at the end of every step, the wait for every closed record + the drain: what a cores schedule
 * does at a barrier, with the replay done by the caller's thread. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_present.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_audio_sink.h"
#include "synth_rom.h"

#ifndef FIELDS
#define FIELDS 12u
#endif
static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static am_den_record_t POOL[1024];
typedef struct { uint64_t n_line, n_frame, chain; uint64_t step; uint64_t fr_step[64]; unsigned nfs; uint64_t fr_fc[64]; } rec_t;
static rec_t R;
static uint64_t fnv(uint64_t h, uint64_t v) { h ^= v; h *= 1099511628211ull; return h; }
static void on_line(void *c, const am_display_line_t *l)
{ rec_t *r = c; unsigned i; uint64_t h = r->chain; h = fnv(h, l->vpos); h = fnv(h, l->units); h = fnv(h, l->frame); h = fnv(h, l->flags);
  for (i = 0; i < l->units; i++) h = fnv(h, l->colour[i]); r->chain = h; r->n_line++; }
static void on_frame(void *c)
{ rec_t *r = c; r->n_frame++; if (r->nfs < 64) { r->fr_step[r->nfs] = r->step; r->fr_fc[r->nfs] = M.bus.fields_closed; r->nfs++; } }
static void on_sample(void *c, int16_t l, int16_t rr) { (void)c; (void)l; (void)rr; }
static am_display_sink_t DS; static am_audio_sink_t AS;

int main(int argc, char **argv)
{
    int cores_like = argc > 1 && strcmp(argv[1], "cores") == 0;
    int run_b = !(argc > 2 && strcmp(argv[2], "parked") == 0);
    uint64_t steps = 0, wrap_steps = 0, last_fc = 0;
    if (run_b) rom_run_b(ROM); else rom_parked(ROM);
    memset(&M, 0, sizeof M);
    if (am_machine_init(&M) != AM_OK || am_memory_load_rom(&M.memory, ROM, sizeof ROM) != AM_OK || am_machine_reset(&M) != AM_OK) { puts("setup failed"); return 2; }
    DS.on_line = on_line; DS.on_frame = on_frame; DS.ctx = &R; AS.on_sample = on_sample; AS.ctx = &R;
    if (am_machine_attach_display_sink(&M, &DS) != AM_OK || am_machine_attach_audio_sink(&M, &AS) != AM_OK) { puts("sinks failed"); return 2; }
    if (!cores_like) {
        if (am_machine_present_start(&M, &LOG) != AM_OK) { puts("present_start failed"); return 2; }
    } else {
        if (am_bus_den_defer(&M.bus, POOL, 1024u) != AM_OK) { puts("den_defer failed"); return 2; }
        memset(&LOG, 0, sizeof LOG); M.bus.pres = &LOG;       /* white-box: the refusal of R-PRES-DEFER bypassed on purpose */
    }
    while (M.bus.fields_closed < FIELDS && steps < 20000000ull) {
        R.step = steps;
        if (am_machine_step(&M) != AM_OK) { printf("step %llu failed\n", (unsigned long long)steps); return 2; }
        if (cores_like) {
#ifdef WRAP_ONLY
            { extern uint64_t proto_wrap_serial; static uint64_t seen_w; if (proto_wrap_serial != seen_w) { seen_w = proto_wrap_serial; am_bus_den_wait(&M.bus, proto_wrap_serial); } }
#else
            am_bus_den_wait(&M.bus, M.bus.den_serial - 1u);
#endif
            am_bus_present(&M.bus);
        }
        if (M.bus.fields_closed != last_fc) { wrap_steps += (M.bus.fields_closed - last_fc); last_fc = M.bus.fields_closed; }
        steps++;
    }
    /* flush what is still pending, as the next boundary would */
    if (cores_like) { am_bus_den_wait(&M.bus, M.bus.den_serial - 1u); am_bus_present(&M.bus); }
    printf("mode=%s rom=%s fields_closed=%llu steps=%llu on_line=%llu on_frame=%llu rowchain=%016llx\n", cores_like ? "cores-like" : "serial-logged", run_b ? "run_b" : "parked",
           (unsigned long long)M.bus.fields_closed, (unsigned long long)steps, (unsigned long long)R.n_line, (unsigned long long)R.n_frame, (unsigned long long)R.chain);
    { unsigned i; printf("on_frame fired at steps:"); for (i = 0; i < R.nfs && i < 16; i++) printf(" %llu(fc=%llu)", (unsigned long long)R.fr_step[i], (unsigned long long)R.fr_fc[i]); printf("\n"); }
    return 0;
}
