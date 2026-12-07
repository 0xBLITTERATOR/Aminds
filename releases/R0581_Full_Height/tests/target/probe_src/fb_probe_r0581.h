/*
 * fb_probe_r0581.h - R0581 Gate 0 (his answer 2 a, releases/R0581_Full_Height/docs/gate0/risposte.md): THE PROBE BOOT. Research only: compiled only
 * with -DAMINDS_FB_PROBE=ON, never in a shipped image. Specification: releases/R0581_Full_Height/docs/gate0/probe_spec.txt.
 * Not in src/: copied into a clone's src/hal/rpi4/ by releases/R0581_Full_Height/tests/target/build_r0581_probe.sh (probe_spec.txt 2).
 */
#ifndef AMINDS_HAL_RPI4_FB_PROBE_R0581_H
#define AMINDS_HAL_RPI4_FB_PROBE_R0581_H

#include <stdint.h>
#include "am_fb_rpi4.h"

/* The seven requests of probe_spec.txt 3, each made by am_fb_rpi4_init itself, each followed by the echo test; the lines of probe_spec.txt 4
 * through puts / putu (decimal) / puthex (8 hex digits). Returns after "[R0581P] end"; the caller halts. */
void fb_probe_r0581_run(am_fb_rpi4_t *fb, void (*puts)(const char *), void (*putu)(uint32_t), void (*puthex)(uint32_t));

#endif
