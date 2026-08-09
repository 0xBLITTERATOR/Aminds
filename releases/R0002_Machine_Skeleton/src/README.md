# R0002 — Source Contribution

R0002 adds the Machine Skeleton: `include/aminds/` (public headers) and
`src/machine/` (implementation) at the repository root — `am_status.h`,
`am_cpu`, `am_memory`, `am_timing`, `am_chipset`, and the `am_machine`
coordinator. See `../specs/machine_skeleton_architecture.md` for the
full architecture and rationale.

No historical Amiga behavior is implemented. Every subsystem is an
architectural placeholder, as established by ADR-0003.
