/* R0549 Gate 3 scratch: run the Reference to field N on the Workbench 1.3 diskette and print Exec's free memory
 * (ExecBase->MemList, every MemHeader's free chunks), the same posture as tools/refexport (ROM, reset, ADF,
 * keyboard and pointing models bound, a display sink counting fields). Built against either Reference library. */
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_kbd_model.h"
#include "aminds/am_pointing_model.h"
#include "aminds/am_disk_medium.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static am_machine_t m; static am_disk_medium_t med; static unsigned char rom[524288];
static am_kbd_model_t kbd; static am_pointing_model_t ptr;
static volatile unsigned fields;
static void on_line(void *c, const am_display_line_t *l) { (void)c; (void)l; }
static void on_frame(void *c) { (void)c; fields++; }
static uint32_t r32(uint32_t a) { uint32_t v = 0; am_memory_storage_read32(&m.memory, a, &v); return v; }
static uint16_t r16(uint32_t a) { uint16_t v = 0; am_memory_storage_read16(&m.memory, a, &v); return v; }
int main(int argc, char **argv) {
    FILE *f; size_t n; unsigned target = (unsigned)atoi(argv[3]); am_display_sink_t ds;
    f = fopen(argv[1], "rb"); n = fread(rom, 1, sizeof rom, f); fclose(f);
    if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, rom, (uint32_t)n) != AM_OK) return 3;
    if (am_machine_reset(&m) != AM_OK) return 3;
    f = fopen(argv[2], "rb"); n = fread(med.bytes, 1, sizeof med.bytes, f); fclose(f);
    if (am_machine_disk_insert(&m, &med) != AM_OK) return 3;
    am_kbd_model_init(&kbd); am_kbd_bind(&kbd, &m.chipset.cia_a);
    am_pointing_model_init(&ptr); am_pointing_bind(&ptr, &m.chipset, AM_PTR_PORT, AM_SW_PORT);
    ds.on_line = on_line; ds.on_frame = on_frame; ds.ctx = 0; (void)am_machine_attach_display_sink(&m, &ds);
    while (fields < target) if (am_machine_step(&m) != AM_OK) { printf("step failed\n"); return 4; }
    {
        uint32_t eb = r32(4), mh, total = 0;
        printf("field %u ExecBase %06x\n", fields, eb);
        for (mh = r32(eb + 322); r32(mh) != 0; mh = r32(mh)) {
            uint32_t c, free_ = r32(mh + 28);
            printf("MemHeader %06x attr %04x lower %06x upper %06x free %u\n", mh, r16(mh + 14), r32(mh + 20), r32(mh + 24), free_);
            total += free_;
            for (c = r32(mh + 16); c != 0; c = r32(c)) printf("  chunk %06x %u\n", c, r32(c + 4));
        }
        printf("TOTAL free %u\n", total);
        { uint32_t a; { uint32_t port = 0xC09540u, t = r32(port + 16), pn = r32(port + 10), tn = t ? r32(t + 10) : 0; char b1[64] = {0}, b2[64] = {0}; int i; for (i = 0; i < 40 && pn; i++) { uint16_t w = r16((pn + i) & ~1u); b1[i] = (char)((pn + i) & 1 ? w & 0xFF : w >> 8); if (!b1[i]) break; } for (i = 0; i < 40 && tn; i++) { uint16_t w = r16((tn + i) & ~1u); b2[i] = (char)((tn + i) & 1 ? w & 0xFF : w >> 8); if (!b2[i]) break; } printf("port c09540 type %u flags %u sigtask %06x portname '%s' taskname '%s' msglist head %06x\n", r16(port + 8) >> 8, r16(port + 14) >> 8, t, b1, b2, r32(port + 20)); }
        { uint32_t w = 0xC0C640u, tp = r32(w + 32); char b[64] = {0}; int i; for (i = 0; i < 60 && tp; i++) { uint16_t x = r16((tp + i) & ~1u); b[i] = (char)((tp + i) & 1 ? x & 0xFF : x >> 8); if (!b[i]) break; } printf("window c0c640 title '%s' flags %08x idcmpflags %08x userport %06x\n", b, r32(w + 24), r32(w + 82), r32(w + 86)); }
        printf("dump c012f8:"); for (a = 0xC012F8u; a < 0xC01330u; a += 2) printf(" %04x", r16(a)); printf("\n"); }
    }
    return 0;
}
