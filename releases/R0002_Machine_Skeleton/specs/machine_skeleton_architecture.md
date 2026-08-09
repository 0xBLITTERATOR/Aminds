# Technical Specification — Machine Skeleton Architecture
Release: R0002_Machine_Skeleton

## Objective
Define the structural decomposition of the Aminds Virtual Machine
established by this Release, and the new repository locations it
introduces.

## Decomposition
See [ADR-0003](../../../docs/adr/0003-machine-skeleton-decomposition.md)
for the full rationale. In summary:

```
am_machine_t
    ├── am_cpu_t       (placeholder — CPU Architecture milestone fills this in)
    ├── am_memory_t    (placeholder — Memory System milestone fills this in)
    ├── am_timing_t    (placeholder — Machine Timing milestone fills this in)
    └── am_chipset_t   (placeholder — Custom Chipset milestone fills this in)
```

Each subsystem is the sole owner of its own state (Manifest Sec 15.6).
No subsystem reads or modifies another subsystem's fields — there is no
communication path between subsystems in this Release at all (see
[ADR-0004](../../../docs/adr/0004-deferred-machine-bus.md)).

## New repository locations introduced by this Release

```
include/aminds/       Public headers for every machine module
    am_status.h          shared status/error type
    am_cpu.h
    am_memory.h
    am_timing.h
    am_chipset.h
    am_machine.h
src/machine/           Implementations of the above
tests/machine/          Host-Side test program for this Release
```

These extend, and do not replace, the repository layout fixed by R0001
(`releases/R0001_Project_Foundation/specs/repository_layout.md`).
`include/` is new in R0002: R0001 had no public headers to separate from
implementation.

## Platform independence

`am_machine_t` and every subsystem it owns have no dependency on any
physical platform, HAL, or I/O — not even a stub one. This is
deliberate: R0003's future Raspberry Pi 4 bring-up can wrap this machine
with real hardware I/O (calling `am_machine_init`, `am_machine_reset`,
`am_machine_step` from a platform-specific loop) without any change to
this code. The boundary is an absence of dependency, not a new interface
to design now.

## Allocation

No dynamic allocation. Every function takes a pointer to caller-owned
storage. Enforced automatically by
`tests/check_no_dynamic_allocation.sh`, not only by convention — see
`validation_strategy.md`.
