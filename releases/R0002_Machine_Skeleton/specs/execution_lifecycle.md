# Technical Specification — Execution Lifecycle
Release: R0002_Machine_Skeleton

## Objective
Define the minimum coherent machine lifecycle established by this
Release, and what it deliberately does not yet define.

## Lifecycle

```
am_machine_init      →  am_machine_reset  →  am_machine_step (repeated)  →  am_machine_shutdown
                              ↑___________________________|
                         (reset may be called again at any point
                          after init, any number of times)
```

- **`am_machine_init`** — must be called exactly once, on zero-initialized
  storage (see the precondition documented in `am_machine.h` and
  ADR-0003's Consequences). Brings every subsystem to a deterministic
  default state.
- **`am_machine_reset`** — cascades reset to every subsystem. Idempotent:
  calling it any number of times in a row produces identical state.
- **`am_machine_step`** — advances a placeholder step counter with no
  historical meaning. It is not one CPU instruction and not one
  historical bus cycle — see ADR-0003. Its real definition is
  intentionally deferred to the Machine Timing milestone.
- **`am_machine_shutdown`** — marks the machine as no longer usable until
  reinitialized. Symmetric with `am_machine_init`.

## What this Release deliberately does not define
- What one `am_machine_step` call corresponds to in Amiga time.
- Any relationship between `am_machine_step` and real elapsed wall-clock
  time.
- Any pausing, breakpointing, or debugging control beyond the four
  functions above (Manifest Sec 23, Debugging/Observability, is out of
  scope for this Release).
