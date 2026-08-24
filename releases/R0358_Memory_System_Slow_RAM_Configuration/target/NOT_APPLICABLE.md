# Bare-Metal Target Validation — Not Applicable

Host-side machine-model configuration; no HAL or bootstrap changes.
The target-stack constraint tightens with the struct (~1.25 MiB:
static/.bss only on the 16 KiB target stack - ADR-0016 C10, restated).
Bare-Metal Target Validation on physical hardware remains Francesco's
alone.
