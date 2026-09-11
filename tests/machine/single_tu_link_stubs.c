/*
 * single_tu_link_stubs.c - link stubs for the SINGLE-TRANSLATION-UNIT
 * harnesses that compile src/machine/am_chipset.c into themselves
 * (#include "am_chipset.c") and link WITHOUT aminds_machine:
 *
 *   releases/R0443_Denise_Collision_LUT/tests/host/test_collision_lut.c
 *   releases/R0445_Denise_Pipeline_Hoists/tests/host/test_denise_hoists.c
 *
 * Both stub, inside their own files, the sibling symbols am_chipset.c
 * referenced when they were frozen (am_cia_init/reset/e_tick/tod_tick, two
 * memory accessors, am_timing_field_is_long). R0452 (ADR-0055 D3) adds two
 * more references from am_chipset.c - am_chipset_disk_sense reads CIA-B's
 * PB3 through am_cia_port_b_pin and writes CIA-A through
 * am_cia_port_a_input_bits - and a frozen release's files are not edited
 * (Manifest Sec 36.2/11.3 - R0455 corrected "11.2": frozen releases are validated history and must
 * stay reproducible). So the two new stubs live HERE, in a live file, and
 * CMakeLists.txt adds this file to those two executables' sources. The
 * frozen test files stay byte-identical.
 *
 * THEY TRAP INSTEAD OF RETURNING, deliberately and unlike the frozen
 * files' benign ones: neither harness can reach am_chipset_disk_sense (its
 * one caller is am_memory.c, which is not in either TU), and a stub that
 * silently returned would turn that premise into an assumption. If a
 * future change makes one of these harnesses reach the disk derivation,
 * it fails loudly here rather than measuring a CIA that does nothing.
 *
 * Any future release that adds another cross-module reference from
 * am_chipset.c extends this file, for the same reason.
 */
#include "aminds/am_cia.h"
#include <stdio.h>
#include <stdlib.h>

int am_cia_port_b_pin(const am_cia_t *cia, uint8_t bit)
{
    (void)cia;
    (void)bit;
    fprintf(stderr, "single_tu_link_stubs: am_cia_port_b_pin reached - this "
                    "single-TU harness was assumed never to run the disk sense "
                    "derivation (R0452)\n");
    abort();
}

am_status_t am_cia_port_a_input_bits(am_cia_t *cia, uint8_t mask, uint8_t value)
{
    (void)cia;
    (void)mask;
    (void)value;
    fprintf(stderr, "single_tu_link_stubs: am_cia_port_a_input_bits reached - "
                    "this single-TU harness was assumed never to run the disk "
                    "sense derivation (R0452)\n");
    abort();
}
