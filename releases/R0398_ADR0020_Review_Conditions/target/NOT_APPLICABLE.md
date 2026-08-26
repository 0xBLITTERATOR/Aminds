# R0398 — Bare-Metal Target Validation: Not Applicable

**But this release DOES touch the HAL** - two comments in
`src/hal/rpi4/` stated a wrong `am_machine_t` size, and both are
corrected and now static-asserted.

Saying so is the point of new spec S-11: R0394 claimed "No HAL change"
because it changed no HAL code, while making two HAL comments wrong in
the same release.

**The bare-metal image was built** to confirm the assertions hold on the
target toolchain: `kernel8.img` produced, no new warnings.

**Bare-Metal Target Validation on physical Raspberry Pi 4 hardware
remains performed by Francesco alone.** Nothing here was run on
hardware.
