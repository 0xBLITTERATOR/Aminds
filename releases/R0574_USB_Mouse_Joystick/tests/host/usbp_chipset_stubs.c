/*
 * usbp_chipset_stubs.c - R0574 Gate 3, T-PTR: the six chipset functions src/machine/am_pointing_model.c calls when it PRESENTS a field. T-PTR posts events into the real model
 * (am_pointing_post: the detach and gap rules) and never presents, so the model's binding is a dummy pointer and these are never called; they exist so that the model links without the
 * chipset (the model's own tests, tests/machine/test_pointing_model.c, link the chipset). A call is a defect of the test: it aborts.
 */
#include "aminds/am_chipset.h"
#include <stdlib.h>

am_status_t am_chipset_custom_read(const am_chipset_t *chipset, uint8_t reg, uint16_t *out) { (void)chipset; (void)reg; (void)out; abort(); }
am_status_t am_chipset_pot_target(am_chipset_t *chipset, uint8_t index, uint16_t target) { (void)chipset; (void)index; (void)target; abort(); }
am_status_t am_chipset_pot_pins(am_chipset_t *chipset, uint8_t levels) { (void)chipset; (void)levels; abort(); }
am_status_t am_chipset_joy_pins(am_chipset_t *chipset, uint8_t port, uint8_t d0, uint8_t q0, uint8_t d1, uint8_t q1) { (void)chipset; (void)port; (void)d0; (void)q0; (void)d1; (void)q1; abort(); }
am_status_t am_chipset_fire_pins(am_chipset_t *chipset, uint8_t value) { (void)chipset; (void)value; abort(); }
