# Technical Specification — Coding Standard
Release: R0001_Project_Foundation

## Objective
Define how AMinds C code is written, so that code produced by the AI
Engineering Partner across many sessions — and reviewed by a human owner
without a professional programming background — stays consistent and
readable.

## Language
C17 (see ADR-0001). No compiler-specific extensions
(`-std=c17`, not `-std=gnu17`).

## Naming
- Files and functions: `snake_case`.
- Every public function is prefixed by its owning module, e.g.
  `am_cpu_reset()`, `am_mem_read8()`, `am_hal_display_submit_frame()`.
  This makes it possible to tell which architectural component (Manifest
  Part IV) a piece of code belongs to just by reading its name —
  important when the human reviewer cannot rely on deep C experience to
  infer it from context.
- Types: `am_<module>_t`, e.g. `am_cpu_state_t`.
- Constants and macros: `AM_UPPER_SNAKE_CASE`.

## Formatting
- 4-space indentation, no tabs.
- Braces on the same line as the statement that opens them (`if (x) {`).
- Maximum line length: 100 characters.
- A `.clang-format` file will be added in R0002 once real source exists,
  so formatting can be enforced automatically instead of by convention
  alone.

## Error handling
- No exceptions (not available in C). Functions that can fail return an
  `am_status_t` (defined once source exists), never a bare `int` used as
  an implicit boolean.
- No silent failure: every non-void return value that indicates an error
  must be checked at the call site, or explicitly discarded with a
  comment explaining why it is safe to ignore.

## Memory
- No dynamic allocation (`malloc`/`free`) in code that models machine
  behavior. This is a direct consequence of Manifest §4.4 (Determinism)
  and §1.6.1 (no dependency on a general-purpose runtime): dynamic
  allocation is a source of both non-determinism and hard-to-diagnose
  bugs on bare metal, which is exactly the situation the Roadmap (§3)
  flags as highest-risk for this team. Fixed-size, statically allocated
  structures are preferred throughout.
- This rule applies from R0002 onward, once there is machine-modeling
  code to apply it to. R0001 has none.

## Documentation comments
- Every public function has a comment stating: what it does, its
  parameters, what it returns, and — where relevant — which Manifest
  section or Technical Specification defines the behavior it implements.
  This is what makes Manifest §30.8 (Traceability Model) checkable in
  practice, function by function.

## Why this document exists now, with no source code yet
Fixing these conventions in R0001, before any emulator code exists,
means every AI-generated file from R0002 onward is written the same way
from its very first line — rather than requiring a retrofit once the
CPU, memory and chipset modules already disagree with each other in
style.
