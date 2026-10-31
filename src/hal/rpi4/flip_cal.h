/*
 * flip_cal.h - R0546 (ADR-0084 D9, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"; specs/flip_core.md
 * 9.1, 9.2): THE CALIBRATION IMAGE'S CORE-0 PROGRAM. Compiled only into the image built with AMINDS_FLIP_CAL (no Kickstart ROM, no machine run,
 * no Denise worker). kernel_main calls flip_cal_run once the framebuffer is initialised (the short path); it never returns.
 */
#ifndef AMINDS_HAL_RPI4_FLIP_CAL_H
#define AMINDS_HAL_RPI4_FLIP_CAL_H

#include "am_fb_rpi4.h"

/* prints the grant, draws the patterns of SPEC 9.1 into the granted buffers (at most six), configures ctl (mode CAL), closes core 0's mailbox,
 * starts the worker and then prints, from the stat cell, the anchor, step 0's echoes, one line per Phase A step and the table after step 20, for
 * ever (power-off ends it). It touches no mailbox. */
void flip_cal_run(am_fb_rpi4_t *fb);

#endif /* AMINDS_HAL_RPI4_FLIP_CAL_H */
