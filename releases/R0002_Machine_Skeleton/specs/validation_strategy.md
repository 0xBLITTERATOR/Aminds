# Technical Specification — Validation Strategy
Release: R0002_Machine_Skeleton

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_machine_skeleton.c` — a dependency-free test program
(no external test framework, consistent with minimizing new concepts for
the project owner per Roadmap Sec 3) verifying:

- initialization is deterministic (two independently initialized
  machines are byte-for-byte identical);
- double-initialization without an intervening reset is rejected;
- reset is idempotent;
- `am_machine_step` advances its placeholder counter deterministically;
- each subsystem is independently initialized (no shared/global state);
- every lifecycle function correctly rejects use before initialization;
- shutdown followed by re-initialization works.

Run via `cmake --build build --target verify`, alongside R0001's
existing repository checks (extended, not replaced).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` greps `src/machine/` for
`malloc`/`calloc`/`realloc`/`free` and fails the build if any is found.
This exists because the no-dynamic-allocation rule
(`coding_standard.md`, R0001) cannot be reliably verified by the project
owner reading C code unaided (Roadmap Sec 3) — it is enforced by tooling
instead.

## Bare-Metal Target Validation

Not applicable to this Release. See
`../target/NOT_APPLICABLE.md`. Resumes with R0003.

## Regression against R0001

R0001's own `tests/verify_repository.sh` and the `amcheck` placeholder
program are unchanged and continue to pass — this Release only adds
targets to `CMakeLists.txt`, it does not modify any R0001 deliverable.
