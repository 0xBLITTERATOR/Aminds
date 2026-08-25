# R0374 — Documentation

- `gate0_arm_ground_truth.md` — the ARM architectural claim R0374's
  shape rests on, verified against an Arm-published source before any
  design work, plus the §4.3.1 proposal Francesco approved.

## No new ADR

ADR-0008 already drew the bare-metal HAL boundary. R0374 is **its first
real caller, not its revision**: the machine model crosses into
`src/hal/rpi4/`'s build for the first time, and the boundary holds
without amendment — `git diff` on `src/machine/` and `include/aminds/`
is empty.

Manifest §4.3.1 was amended, on Francesco's explicit approval, to
recognise host-platform ground truth. That is a Manifest change, not an
ADR.
