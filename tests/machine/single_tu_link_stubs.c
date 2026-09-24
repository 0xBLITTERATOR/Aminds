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

/*
 * R0498 (ADR-0045 Amendment A1): am_chipset_audio_filter reads CIA-A's
 * PA1 - the /LED bit node00EE names as the filter's bypass control
 * (convention C-AU1) - through am_cia_port_a_pin. Neither harness can
 * reach it: the filter's one caller is am_bus.c's 64-colour-clock
 * cadence, and am_bus.c is in neither translation unit. Trapping rather
 * than returning keeps that a premise and not an assumption, exactly as
 * the two R0452 stubs below do.
 */
int am_cia_port_a_pin(const am_cia_t *cia, uint8_t bit)
{
    (void)cia;
    (void)bit;
    fprintf(stderr, "single_tu_link_stubs: am_cia_port_a_pin reached - this "
                    "single-TU harness was assumed never to run the audio "
                    "output filter's /LED switch (R0498)\n");
    exit(1);
}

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

/*
 * R0462 (ADR-0061 D4.5) - THE THIRD STUB, added for the reason this
 * file's own closing sentence anticipated: am_chipset.c gained another
 * cross-module reference. am_chipset_disk_index raises CIA-B's FLAG bit
 * through am_cia_flag_input, and its one caller is the drive, which is
 * in neither of these two single-TU harnesses.
 *
 * IT TRAPS, like the other two and for their reason: a Denise harness
 * that reached the disk index would be measuring something nobody
 * intended, and a stub that returned quietly would hide it.
 */
am_status_t am_cia_flag_input(am_cia_t *cia)
{
    (void)cia;
    fprintf(stderr, "single_tu_link_stubs: am_cia_flag_input reached - this "
                    "single-TU harness was assumed never to pulse the disk "
                    "index (R0462)\n");
    abort();
}
