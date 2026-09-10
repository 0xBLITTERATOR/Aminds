/*
 * pb3_watch.c - R0452 Gate 4 instrument for acceptance 3 (ADR-0055;
 * R0449 Gate 2 attempt 3, C-4 (a)): does any existing guest drive CIA-B
 * PB3 (SEL0*) low, and does any guest ever READ CIA-A PRA with DF0
 * selected - the only case in which ADR-0055's derivation changes what a
 * program sees?
 *
 * Not part of `verify` and not in the build: an evidence instrument, run
 * by hand, whose output is committed beside it (pb3_watch.log). It loads a
 * guest exactly as tests/execution/am68k_timed_check.c does (the image at
 * $000FFC, the entry at $001000, SSP $078000, vectors through
 * am_memory_load_rom, overlay dropped) and steps the machine until the
 * guest executes STOP or the colour-clock cap is reached. After EVERY
 * instruction it samples:
 *
 *   - CIA-B PB3's PIN (am_cia_port_b_pin, the same entry the derivation
 *     reads) - a count of instructions after which it was 0;
 *   - CIA-B DDRB bit 3 and PRB bit 3 - whether either ever changed from
 *     its reset value (DDRB = $00, PRB = $00);
 *   - CIA-A port_a_input & $3C - which becomes $38 ONLY when a guest read
 *     of CIA-A PRA ran the derivation with DF0 selected; a count of
 *     instructions after which it was not $3C.
 *
 * Instruction granularity cannot miss a PB3 edge that persists to an
 * instruction boundary (every PRB/DDRB write is its own instruction), and
 * the port_a_input observable records the READ itself, so the second
 * count is the direct measure of "the derivation changed a guest-visible
 * value".
 *
 * Build: gcc -O2 -I include -o pb3_watch \
 *          releases/R0452_Disk_Sense_Lines/tests/host/pb3_watch.c \
 *          <build>/libaminds_machine.a -lm
 * Run:   pb3_watch <guest.bin> <cck-cap>
 */
#include "aminds/am_machine.h"
#include "aminds/am_cia.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define BOOT_SSP       0x00078000u
#define LOAD_ADDRESS   0x00000FFCu
#define ENTRY_ADDRESS  0x00001000u

static am_machine_t g_m;

int main(int argc, char **argv)
{
    am_machine_t *m = &g_m;
    unsigned char v[8];
    FILE *f;
    int byte;
    uint32_t address = LOAD_ADDRESS;
    unsigned long long cap;
    unsigned long long steps = 0ull;
    unsigned long long pb3_low = 0ull;
    unsigned long long df0_answer = 0ull;
    int ddrb3_ever = 0;
    int prb3_ever = 0;
    uint8_t ddrb_first = 0u;
    uint8_t prb_first = 0u;
    int first_seen = 0;

    if (argc != 3) {
        fprintf(stderr, "usage: %s <guest.bin> <cck-cap>\n", argv[0]);
        return 4;
    }
    cap = strtoull(argv[2], NULL, 10);
    if (am_machine_init(m) != AM_OK) {
        return 4;
    }
    f = fopen(argv[1], "rb");
    if (f == NULL) {
        fprintf(stderr, "cannot open %s\n", argv[1]);
        return 4;
    }
    while ((byte = fgetc(f)) != EOF) {
        if (am_memory_storage_write8(&m->memory, address++, (uint8_t)byte) != AM_OK) {
            fclose(f);
            return 4;
        }
    }
    fclose(f);
    v[0] = (unsigned char)(BOOT_SSP >> 24);
    v[1] = (unsigned char)((BOOT_SSP >> 16) & 0xFFu);
    v[2] = (unsigned char)((BOOT_SSP >> 8) & 0xFFu);
    v[3] = (unsigned char)(BOOT_SSP & 0xFFu);
    v[4] = (unsigned char)(ENTRY_ADDRESS >> 24);
    v[5] = (unsigned char)((ENTRY_ADDRESS >> 16) & 0xFFu);
    v[6] = (unsigned char)((ENTRY_ADDRESS >> 8) & 0xFFu);
    v[7] = (unsigned char)(ENTRY_ADDRESS & 0xFFu);
    if (am_memory_load_rom(&m->memory, v, 8u) != AM_OK
            || am_machine_reset(m) != AM_OK
            || am_memory_set_overlay(&m->memory, 0) != AM_OK) {
        return 4;
    }

    while (!m->cpu.stopped && m->timing.cck < cap) {
        if (am_machine_step(m) != AM_OK) {
            printf("step %llu failed at pc=%06X\n", steps, (unsigned)m->cpu.pc);
            return 2;
        }
        steps++;
        if (am_cia_port_b_pin(&m->chipset.cia_b, 3u) == 0) {
            pb3_low++;
        }
        if ((m->chipset.cia_b.ddrb & 0x08u) != 0u) {
            ddrb3_ever = 1;
        }
        if ((m->chipset.cia_b.prb & 0x08u) != 0u) {
            prb3_ever = 1;
        }
        if (!first_seen && (m->chipset.cia_b.ddrb != 0u || m->chipset.cia_b.prb != 0u)) {
            first_seen = 1;
            ddrb_first = m->chipset.cia_b.ddrb;
            prb_first = m->chipset.cia_b.prb;
        }
        if ((m->chipset.cia_a.port_a_input & 0x3Cu) != 0x3Cu) {
            df0_answer++;
        }
    }

    printf("guest=%s cap_cck=%llu\n", argv[1], cap);
    printf("  end: %s at cck=%llu after %llu instructions (pc=%06X)\n",
           m->cpu.stopped ? "STOP" : "cap", (unsigned long long)m->timing.cck,
           steps, (unsigned)m->cpu.pc);
    printf("  CIA-B DDRB bit 3 ever set: %s; PRB bit 3 ever set: %s; "
           "any CIA-B DDRB/PRB change from reset: %s",
           ddrb3_ever ? "YES" : "no", prb3_ever ? "YES" : "no",
           first_seen ? "YES" : "no");
    if (first_seen) {
        printf(" (first: DDRB=%02X PRB=%02X)", ddrb_first, prb_first);
    }
    printf("\n");
    printf("  instructions after which PB3's pin read 0 (SEL0* asserted): %llu\n", pb3_low);
    printf("  instructions after which CIA-A port_a_input & $3C != $3C "
           "(a PRA read with DF0 selected): %llu\n", df0_answer);
    printf("  final: CIA-B ddrb=%02X prb=%02X, PB3 pin=%d; CIA-A port_a_input=%02X\n",
           m->chipset.cia_b.ddrb, m->chipset.cia_b.prb,
           am_cia_port_b_pin(&m->chipset.cia_b, 3u), m->chipset.cia_a.port_a_input);
    printf("  verdict: %s\n", (pb3_low == 0ull && df0_answer == 0ull)
           ? "PB3 never low, no DF0-selected PRA read - the derivation is invisible to this guest"
           : "PB3 DRIVEN LOW or a DF0-selected read OCCURRED - ADR-0055 changes this guest");
    return 0;
}
