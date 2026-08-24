# R0357 — Test Strategy

test_memory_map.c group 10 (three functions): decode/scope (redirect,
F-M2 write silence, U10 both ways, memfault-above-the-decode, H-M6
boundaries at $03FFFE/$040000, reset asserts); the RESET instruction
(C9 exemption asserted as the new visible truth; user-mode RESET does
not touch the overlay - U9 from the reachable side); the machine-level
historical sequence (vectors FROM the image, dismissal restores chip,
and the class probe: overlay-redirected reads cost 2 CCK from an odd
slot, the same address with the overlay off costs 3 - the class
follows the DECODE).

Composed-suite migration: machine_reset_dismissing_overlay wrappers in
test_machine_timed_bus/boundary_poll, the seed-helper pair in
test_timing_master_clock, the image in test_cpu_reset's cascade test;
state-equality helpers in four suites now compare the overlay field.
