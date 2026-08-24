# Bare-Metal Target Validation — Not Applicable

R0355 is host-side machine-model work. No HAL or bootstrap code
changes. The one target-relevant consequence is recorded as a design
constraint, not code: am_memory_t is now ~768 KiB, and the bare-metal
target's 16 KiB stack (link.ld) means machine instances on target live
in static storage or .bss ONLY (ADR-0016 B2/C10). Bare-Metal Target
Validation on physical hardware remains Francesco's alone, and nothing
here reaches that step.
