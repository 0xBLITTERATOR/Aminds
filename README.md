# AMinds

A virtual Amiga platform for the ARM64 bare-metal platform family, with
Raspberry Pi 5 as the reference implementation. See the
[Development Manifest](./AMinds_Development_Manifest_v1.1.md) for the
project's guiding principles and the
[Strategic Roadmap](./AMinds_Strategic_Roadmap_v1.1.md) for where the
project is going.

**Current Release:** [R0001 — Project Foundation](./releases/R0001_Project_Foundation/R0001_Project_Foundation.md)
(Status: PLANNED — see that document for Gate tracking)

## Quick start

New to the project, or to C/CMake? Start here:
[docs/guides/build-and-verify.md](./docs/guides/build-and-verify.md)

Already comfortable with CMake:

    cmake -S . -B build
    cmake --build build
    ./build/amcheck

## Repository structure

See [releases/R0001_Project_Foundation/specs/repository_layout.md](./releases/R0001_Project_Foundation/specs/repository_layout.md)
for the full, authoritative layout and the reasoning behind it.

## License

Not yet defined. See the Manifest, §1.9.1, and [docs/adr](./docs/adr) for
how this decision will be recorded once made. This does not affect the
legal boundary already fixed by the Manifest: AMinds will never
distribute copyrighted Amiga system software, regardless of which
license is eventually chosen for its own code.
