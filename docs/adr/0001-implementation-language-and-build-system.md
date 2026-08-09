# ADR-0001: Implementation Language and Build System

**Status:** Accepted
**Release:** R0001_Project_Foundation
**Date:** 2026-08-06

## Context
The Manifest and Roadmap are language-agnostic by design, but R0001
cannot produce a working build system without choosing one. This
decision is made under an explicit constraint from Roadmap §3: the
project's human owner has no professional software development or
embedded systems background, and relies on an AI Engineering Partner for
implementation detail.

## Alternatives Considered
- **Rust (`no_std`)** — strong memory-safety guarantees, modern
  tooling. Rejected for now: the borrow checker adds a second steep
  learning curve on top of bare-metal ARM64 concepts the human owner is
  already learning for the first time, and bare-metal ARM64 Rust
  documentation is sparser than C's.
- **C++** — closer to C, some safety improvements (RAII, stronger
  typing). Rejected: its feature surface is large enough that "the AI
  wrote idiomatic modern C++" and "the human owner can follow what
  happened" pull in different directions more than with plain C.
- **Zig** — bare-metal friendly, simpler than C++. Rejected: far less
  mature ecosystem and documentation for ARM64 bare-metal work, which
  matters when troubleshooting has to be self-service.
- **C (C17)** — chosen. See Decision.

For the build system, the realistic alternatives were CMake, Meson and
hand-written Makefiles. Meson and Makefiles were rejected mainly for
weaker built-in cross-compilation toolchain-file support and (for
Makefiles) worse error messages for a non-expert to interpret.

## Decision
Aminds is implemented in **C17**, built with **CMake** (minimum version
3.20).

C was chosen because it has the most mature documentation and tutorial
ecosystem for bare-metal ARM64 development, imposes the smallest number
of new concepts on top of the embedded concepts the human owner already
has to learn, and produces code an AI Engineering Partner can explain
line-by-line without invoking language features that themselves need
explaining first.

CMake was chosen because a single `CMakeLists.txt` can target both the
development host (for Host-Side Automated Validation) and, from R0002
onward, ARM64 bare-metal cross-compilation (for Bare-Metal Target
Validation) via toolchain files, without maintaining two separate build
systems.

## Consequences
- The project owner does not get memory-safety guarantees "for free."
  The Coding Standard (sibling spec `coding_standard.md`) compensates
  with stricter conventions (no dynamic allocation in machine-modeling
  code, warnings-as-errors) and the AI Engineering Partner carries extra
  responsibility for surfacing memory-safety concerns explicitly, since
  the human reviewer cannot be expected to catch them independently.
- Every future Release's source code is C17, unless a future ADR
  supersedes this one.

## Future Implications
If a future Release finds a genuine need for C++ or Rust in an isolated
component (e.g. host-side tooling that never runs on target hardware),
that would be a new ADR, not a silent deviation — and would need to
explain why the constraint that motivated this decision no longer
applies there.
