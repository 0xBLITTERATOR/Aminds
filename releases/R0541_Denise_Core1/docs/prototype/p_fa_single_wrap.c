/* Gate 2 scratch: P-FA's driver plus an emulation of refexport's F line (refexport.c:142-169, :519-528):
 * frame_hash/frame_lines accumulate in on_line; on_frame only sets field_done; the F line is emitted AFTER the step. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_present.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_audio_sink.h"
#include "synth_rom.h"
static void setr(asm_t*a,uint16_t reg,uint16_t v){w16(a,0x3D7C);w16(a,v);w16(a,reg);}
static void setlr(asm_t*a,uint16_t reg,uint32_t v){w16(a,0x2D7C);w32(a,v);w16(a,reg);}
static void rom_blit4(asm_t *a, uint16_t con0, uint16_t bltsize){
    setr(a,0x0096,0x8640); setr(a,0x0040,con0); setr(a,0x0042,0); setr(a,0x0044,0xFFFF); setr(a,0x0046,0xFFFF);
    setr(a,0x0060,0); setr(a,0x0062,0); setr(a,0x0064,0); setr(a,0x0066,0);
    setlr(a,0x0048,0x00050000u); setlr(a,0x004C,0x00030000u); setlr(a,0x0050,0x00010000u); setlr(a,0x0054,0x00020000u);
    setr(a,0x0058,bltsize); w16(a,0x33C0); w32(a,0x00030000u); }
#ifndef FIELDS
#define FIELDS 12u
#endif
static am_machine_t M; static am_present_log_t LOG; static unsigned char ROM[262144]; static am_den_record_t POOL[1024];
static uint64_t fh = 1469598103934665603ull; static unsigned fl, fd, nf; static uint64_t total = 1469598103934665603ull;
static uint64_t fnvb(uint64_t h, const void *p, size_t n) { const unsigned char *b = p; while (n--) { h ^= *b++; h *= 1099511628211ull; } return h; }
static void on_line(void *c, const am_display_line_t *l) { uint16_t v = l->vpos, u = l->units; (void)c;
  fh = fnvb(fh, &v, 2); fh = fnvb(fh, &u, 2); fh = fnvb(fh, l->colour, (size_t)u * 2u); fl++; }
static void on_frame(void *c) { (void)c; fd = 1; }
static void on_sample(void *c, int16_t l, int16_t r) { (void)c; (void)l; (void)r; }
static am_display_sink_t DS; static am_audio_sink_t AS;
int main(int argc, char **argv)
{
    int cores_like = argc > 1 && strcmp(argv[1], "cores") == 0;
    int run_b = !(argc > 2 && strcmp(argv[2], "parked") == 0);
    uint64_t steps = 0;
    if (getenv("BLT")) { asm_t a; rom_init(&a,ROM); rom_delay(&a,(uint32_t)atoi(getenv("DLY"))); rom_blit4(&a,0x0FCA,(uint16_t)atoi(getenv("BLT"))); rom_park(&a); } else if (run_b) rom_run_b(ROM); else rom_parked(ROM);
    memset(&M, 0, sizeof M);
    if (am_machine_init(&M) != AM_OK || am_memory_load_rom(&M.memory, ROM, sizeof ROM) != AM_OK || am_machine_reset(&M) != AM_OK) { puts("setup failed"); return 2; }
    DS.on_line = on_line; DS.on_frame = on_frame; DS.ctx = 0; AS.on_sample = on_sample; AS.ctx = 0;
    if (am_machine_attach_display_sink(&M, &DS) != AM_OK || am_machine_attach_audio_sink(&M, &AS) != AM_OK) { puts("sinks failed"); return 2; }
    if (!cores_like) { if (am_machine_present_start(&M, &LOG) != AM_OK) { puts("present_start failed"); return 2; } }
    else { if (am_bus_den_defer(&M.bus, POOL, 1024u) != AM_OK) { puts("den_defer failed"); return 2; } memset(&LOG, 0, sizeof LOG); M.bus.pres = &LOG; }
    while (M.bus.fields_closed < FIELDS && steps < 20000000ull) {
        if (am_machine_step(&M) != AM_OK) { printf("step %llu failed\n", (unsigned long long)steps); return 2; }
        if (cores_like) {
#if defined(WRAP_ALL)
            { extern uint64_t proto_wrap_serial; static uint64_t seen_w; if (proto_wrap_serial != seen_w) { seen_w = proto_wrap_serial; am_bus_den_wait(&M.bus, M.bus.den_serial - 1u); } }
#elif defined(WRAP_ONLY)
            { extern uint64_t proto_wrap_serial; static uint64_t seen_w; if (proto_wrap_serial != seen_w) { seen_w = proto_wrap_serial; am_bus_den_wait(&M.bus, proto_wrap_serial); } }
#else
            am_bus_den_wait(&M.bus, M.bus.den_serial - 1u);
#endif
            am_bus_present(&M.bus);
        }
        if (fd) { fd = 0; printf("F %u step=%llu hash=%016llx lines=%u\n", nf, (unsigned long long)steps, (unsigned long long)fh, fl);
                  total = fnvb(total, &fh, 8); total = fnvb(total, &fl, 4); fh = 1469598103934665603ull; fl = 0; nf++; }
        steps++;
    }
    printf("mode=%s%s rom=%s F_lines=%u total=%016llx\n", cores_like ? "cores-like" : "serial-logged",
#ifdef WRAP_ONLY
      cores_like ? "(wrap-only)" : "",
#else
      "",
#endif
      run_b ? "run_b" : "parked", nf, (unsigned long long)total);
    return 0;
}
