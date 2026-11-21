/*
 * eon_script_check.c - R0563 (ADR-0023 Amendment A2; spec_rev2 section 8): Eon's host check, the research's measure (research-eon-wolf
 * 4f2046a4, tools/research/eon_wolf_regs.c --bp C05FD4 --peek C08764, reduced to that use). Boots Kickstart 1.3 and Eon's disk A on a
 * machine (am_machine_step; no sink) and prints, for every execution of the demo's script interpreter op 3 at $C05FD4 (a scene switch), the
 * field, the due time in d2 and the music counter at $C08764: late = counter - due. With --cadence F0 F1 it also prints, for each field in
 * [F0, F1), how many times the main loop's head $C033A2 was reached (EW section 4: under H-7 every other field, under CC-41 every field).
 * Built against each tree (aminds_machine and aminds_reference), by eon_script_check.sh. The ROM and the ADF are read in place, never
 * copied; nothing they contain is printed.
 *   usage: eon_script_check <rom> <adf A> <fields> [--cadence F0 F1]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"

static am_machine_t m;
static am_disk_medium_t med;
static uint8_t rom[262144];

static int load(const char *p, void *buf, size_t n)
{
    FILE *f = fopen(p, "rb");
    size_t got;

    if (!f) { perror(p); return -1; }
    got = fread(buf, 1, n, f);
    fclose(f);
    return got == n ? 0 : -1;
}

static uint32_t peek32(uint32_t a)
{
    uint16_t hi = 0, lo = 0;

    (void)am_memory_storage_read16(&m.memory, a, &hi);
    (void)am_memory_storage_read16(&m.memory, a + 2u, &lo);
    return ((uint32_t)hi << 16) | lo;
}

int main(int argc, char **argv)
{
    uint32_t fields, c0 = 1u, c1 = 0u, last_f = 0xFFFFFFFFu, hits = 0u;

    if (argc < 4) { fprintf(stderr, "usage: eon_script_check <rom> <adf A> <fields> [--cadence F0 F1]\n"); return 2; }
    if (load(argv[1], rom, sizeof rom) || load(argv[2], med.bytes, sizeof med.bytes)) return 2;
    fields = (uint32_t)strtoul(argv[3], 0, 10);
    if (argc >= 7 && strcmp(argv[4], "--cadence") == 0) { c0 = (uint32_t)strtoul(argv[5], 0, 10); c1 = (uint32_t)strtoul(argv[6], 0, 10); }
    if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, rom, sizeof rom) != AM_OK || am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &med) != AM_OK) return 3;
    while (m.timing.frame < fields) {
        uint32_t fr = m.timing.frame, pc = m.cpu.pc;

        if (pc == 0xC05FD4u) {
            int32_t due = (int32_t)m.cpu.d[2], now = (int32_t)peek32(0xC08764u);
            printf("SWITCH field %u due %d now %d late %d\n", fr, due, now, now - due);
        }
        if (fr >= c0 && fr < c1) {
            if (fr != last_f) {
                if (last_f != 0xFFFFFFFFu) printf("CADENCE field %u main-loop-heads %u\n", last_f, hits);
                last_f = fr; hits = 0u;
            }
            if (pc == 0xC033A2u) hits++;
        }
        if (am_machine_step(&m) != AM_OK) { printf("STEP FAILED at field %u\n", fr); return 4; }
    }
    if (last_f != 0xFFFFFFFFu) printf("CADENCE field %u main-loop-heads %u\n", last_f, hits);
    printf("END fields %u cck %llu\n", fields, (unsigned long long)m.timing.cck);
    return 0;
}
