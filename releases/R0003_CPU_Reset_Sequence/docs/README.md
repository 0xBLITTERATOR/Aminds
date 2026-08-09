# R0003 — Release-Specific Documentation

R0003 does not introduce documentation beyond what already lives at
the repository root: ADR-0005 (`docs/adr/0005-cpu-memory-interaction.md`).
Kept empty here, aside from this note and the two corrections below,
for the same reason R0001's and R0002's equivalent folders were —
avoiding a second copy of the same source of truth.

## Corrections to the historical record

Per Manifest Sec 11.3 (Repository Evolution Model), frozen Releases
represent validated history and must remain reproducible — R0002's own
documents are **not** edited to make these corrections. They are
recorded here instead, satisfying Documentation Consistency (Sec 30.9)
and Traceability (Sec 30.8) going forward.

1. **R0002's description of "R0003".** R0002's
   `specs/machine_skeleton_architecture.md` and
   `specs/execution_lifecycle.md`, and R0002's own Release Document
   "Next Release" field, describe "R0003" as Raspberry Pi 4 Platform
   Bring-Up. This was never a commitment — R0002's own Release
   Document explicitly says "R0003's own Research and Release Planning
   determine its full scope; this document does not prescribe it." The
   actual R0003 is this Release, `R0003_CPU_Reset_Sequence`, belonging
   to the CPU Architecture milestone per the Strategic Roadmap's
   milestone order. Raspberry Pi 4 Platform Bring-Up is deferred to a
   later Release, once the ordered reference hardware arrives.
2. **Naming: `am_mem_` vs `am_memory_`.** R0001's
   `specs/coding_standard.md` illustrates the module-prefix convention
   with an example function, `am_mem_read8()`, that was never
   implemented. R0002 established the real prefix in shipped code as
   `am_memory_` (`am_memory_init`, `am_memory_reset`). R0003's new
   `am_memory_read32`/`am_memory_write32` keep the `am_memory_` prefix
   already in use, since consistency with existing, shipped code takes
   priority over an unused illustrative example (Manifest Sec 6.5,
   Smallest Correct Change).
