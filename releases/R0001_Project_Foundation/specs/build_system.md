# Technical Specification — Build System
Release: R0001_Project_Foundation

## Objective
Define how Aminds is built on the development host today, and how the
system is structured so ARM64 bare-metal cross-compilation (introduced
in R0002) can be added without restructuring the build.

## Decision
CMake (minimum version 3.20) is the build system, as decided in
[ADR-0001](../../../docs/adr/0001-implementation-language-and-build-system.md).

## Structure
- A single root `CMakeLists.txt` defines the project.
- `CMAKE_C_STANDARD` is fixed at 17. `CMAKE_C_EXTENSIONS` is off, so the
  code only relies on standard C — this matters once cross-compiling to
  a bare-metal target with no operating system underneath it.
- Warnings are treated as errors (`-Wall -Wextra -Werror`) from R0001
  onward. This is deliberate: for a project where the human owner cannot
  independently judge subtle C bugs, the compiler is the first line of
  defense, and it is easier to keep this strict from the start than to
  retrofit it once warnings have accumulated.
- Every build target added by a future Release must build cleanly under
  these flags before that Release can pass Gate 4.

## Cross-compilation (not yet active in R0001)
Starting with R0002, ARM64 bare-metal builds will be added through a
CMake *toolchain file* (`cmake/toolchains/aarch64-baremetal.cmake`),
invoked as `cmake --toolchain <file>`. This keeps the host build (used
for Host-Side Automated Validation) and the target build (used for
Bare-Metal Target Validation) as two configurations of the *same*
`CMakeLists.txt`, rather than two diverging build systems — directly
supporting the Manifest's Dual-Layer Validation Strategy (§34.3).

## Verification target
`cmake --build . --target verify` runs `tests/verify_repository.sh`,
which performs this Release's Host-Side Automated Validation (repository
integrity + deterministic build). See that script for what it checks.

## Determinism requirement
The build must produce the same result on a clean checkout, with no
manual steps beyond installing a C compiler and CMake. This is what
R0001's acceptance criteria call "deterministic build," and is a direct
application of Manifest §4.4 (Determinism and Reproducibility) to the
build process itself.
