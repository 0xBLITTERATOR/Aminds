# R0324 — Bare-Metal Target Validation: Not Applicable

R0324 introduces `am_cpu_request_autovector_interrupt` as a pure
CPU-internal primitive: it touches no HAL boundary (Sec 14.4, zero
diff on `src/hal/**`, verified), no Machine layer (zero diff on
`am_machine.*`), and is reachable only from host-side test code — it
is wired into no execution loop and has no observable effect on
physical Raspberry Pi 4 hardware beyond what is already exercised by
the existing `am_cpu_raise_exception` primitive it composes.

There is nothing to validate on physical hardware for this Release.

This folder exists only to keep the Standard Release Directory
Structure (Manifest Sec 30.2) consistent across every Release.
