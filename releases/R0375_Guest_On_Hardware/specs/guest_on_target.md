# Specification — Running a Frozen Guest on the Target

## S-1 — The guest is embedded, never rebuilt

The binary is committed at `tests/execution/frozen/rulez68k.bin` with
its SHA-256 beside it, and embedded into `guest_image.h` by
`tools/embed_guest.py`. The header is **generated, never hand-edited**.

Two build-time checks are normative: the header must carry the frozen
binary's hash, and the frozen binary must match its recorded hash. A
guest recompiled for the occasion tests a different program.

## S-2 — Both halves of the harness cross the boundary

The `TRAP #15` hostcall service and **the measuring half** — reading
`timing.cck` at each line and reporting per-interval figures — both live
in `src/hal/rpi4/`, never in `src/machine/` (Manifest §15.7).

Porting only the hostcall would leave the target printing text with no
way to check *when* it appeared, which is the entire success criterion.

## S-3 — The output format is diffable by construction

The target's per-line format is byte-identical to the host harness's.
The golden holds the deterministic block only; the wall-clock line is
excluded because it is a property of the machine running, not of the
model.

The comparison is a committed `diff`, with the `sed` that strips the
UART's carriage returns specified. **A validation whose criterion is
"the lines look right" is not a validation.**

## S-4 — Equality, not approximation

The model's clock is host-independent by construction. The twenty CCK
readings, the twenty intervals, the instruction count and the colour
clock total are **equal** between host and target. Anything else is a
defect, and the tolerance the harness applies is R0362's own, not a
concession to the platform.

## S-5 — A measurement is published with its configuration and its bound

R0363's rule applies unchanged: the ratio is printed with the build
configuration on the same line.

Additionally, and because a solo validator cannot tell a slow run from a
hung one at the terminal: **an expected duration and an upper bound must
be stated in the validation procedure**, together with a progress signal.
Here the first guest line is the proof of life and the interval between
lines is the pace.
