# Aminds

A virtual Amiga platform for the ARM64 bare-metal platform family, with
Raspberry Pi 4 as the reference implementation. See the
[Development Manifest](./Aminds_Development_Manifest_v1.3.md) for the
project's guiding principles and the
[Strategic Roadmap](./Aminds_Strategic_Roadmap_v1.3.md) for where the
project is going.

**Where the project actually is:**
[CORRECTNESS_CAMPAIGN_STATE.md](./CORRECTNESS_CAMPAIGN_STATE.md) — the
active state file. It names the last frozen release, what is open, and
the exact next action.

*This line replaced a hand-maintained "Current Release" pointer that had
been stale by 396 releases (R0400). A pointer that must be edited every
release will be wrong most of the time; a pointer to the file that is
updated at every freeze anyway cannot go stale. `CLAUDE.md`'s
"Start here, every session" item 1 names the same file, so a reader
arriving from either document lands in one place.*

## Quick start

New to the project, or to C/CMake? Start here:
[docs/guides/build-and-verify.md](./docs/guides/build-and-verify.md)

Want to write and run your own MC68000 programs on the machine?
[docs/guides/running-68000-programs.md](./docs/guides/running-68000-programs.md)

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
legal boundary already fixed by the Manifest: Aminds will never
distribute copyrighted Amiga system software, regardless of which
license is eventually chosen for its own code.
