# R0399 — Bare-Metal Target Validation: Not Applicable

No HAL file changed - checked, per the rule R0398 added as spec S-11
after R0394 claimed "No HAL change" while making two HAL comments wrong.

**The bare-metal image was built** to confirm R0398's static assertions
still hold after the struct changed: `kernel8.img` produced, no errors.

**Bare-Metal Target Validation on physical Raspberry Pi 4 hardware is
performed by Francesco alone.** Nothing here was run on hardware.
