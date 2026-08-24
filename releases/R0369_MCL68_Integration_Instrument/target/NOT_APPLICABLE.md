# R0369 — Bare-Metal Target Validation: Not Applicable

This release adds a host-side test instrument and changes no behaviour.

Worth recording for a future milestone, though: unlike the reference
vectors, which need a 16 MiB flat array and a 138 MB external corpus,
MCL68 is a 62 KB 68000 program. It is the first validation instrument
in this project that has a plausible target-side form at all.

That remains an observation, not a plan, and in any case **Bare-Metal
Target Validation on physical Raspberry Pi 4 hardware is performed by
Francesco alone.**
