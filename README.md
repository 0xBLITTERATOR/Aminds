# Aminds

A virtual Amiga platform for the ARM64 bare-metal family, with the
Raspberry Pi 4 as the reference implementation. The goal is to preserve
the original computer experience through **accurate hardware
reconstruction** — an Amiga 500 rebuilt from its documented behaviour,
not a black-box emulator — running directly on the metal, with no host
operating system underneath.

See the [Development Manifest](./Aminds_Development_Manifest_v1.3.md) for
the project's guiding principles and the
[Strategic Roadmap](./Aminds_Strategic_Roadmap_v1.4.md) for where it is
going.

## Scope

The current Roadmap (§12) reconstructs the **Amiga 500 OCS** architecture
on the **Raspberry Pi 4 only**. ECS, AGA, the Amiga 1200/4000, RTG, PPC
and other ARM64 boards are explicitly out of scope until a future Roadmap
revision opens them. The reference machine is 512 KB chip RAM + 512 KB
trapdoor slow RAM, no Fast RAM, targeting Kickstart 1.3 — the
configuration with the widest OCS software compatibility (the reasoning
is in the Manifest and the machine-configuration record).

## Where the project actually is

**[CUSTOM_CHIPSET_MILESTONE_STATE.md](./CUSTOM_CHIPSET_MILESTONE_STATE.md)**
— the active state file. It names the last frozen release, what is open,
and the exact next action, and it is updated at every freeze, so it does
not go stale. `CLAUDE.md`'s "Start here, every session" item 1 names the
same file; a reader arriving from either document lands in one place.

In broad strokes, as of the Custom Chipset milestone:

- The **MC68000 CPU** model, the **memory system** (arbitrated chip/slow
  windows, the overlay), and the **deterministic machine timing** (the
  colour-clock bus, DMA arbitration, the interrupt path) are complete
  and frozen — their milestones closed as closed-history state files
  (`CPU_MILESTONE_STATE.md`, `MEMORY_SYSTEM_MILESTONE_STATE.md`,
  `MACHINE_TIMING_MILESTONE_STATE.md`).
- The **OCS custom chipset** is reconstructed engine by engine — Agnus's
  beam and DMA, the Copper, the bitplane fetch and Denise's display
  pipeline (playfields, sprites, collisions, HAM), Paula's audio, disk
  and UART, the CIAs, the blitter.
- **Bare-metal Raspberry Pi 4 bring-up** has reached Platform Output: the
  VideoCore framebuffer path is hardware-validated on the board, and
  Paula's audio has been heard through the 3.5 mm jack. Work in progress
  moves the framebuffer copy off the CPU core (DMA) and measures whether
  the machine holds real Amiga speed with output attached.

*(This section replaced a hand-maintained "Current Release" pointer that
had gone stale by 396 releases — a pointer edited every release is wrong
most of the time; a pointer to the file that is updated at every freeze
cannot be.)*

## Quick start

New to the project, or to C/CMake? Start here:
[docs/guides/build-and-verify.md](./docs/guides/build-and-verify.md)

Want to write and run your own MC68000 programs on the machine?
[docs/guides/running-68000-programs.md](./docs/guides/running-68000-programs.md)

Already comfortable with CMake — configure, build, and run the host
verification suite:

    cmake -S . -B build
    cmake --build build
    cmake --build build --target verify

`verify` is the authoritative gate: it builds and runs every test suite
(tens of thousands of assertions) and the repository's structural checks.
The bare-metal Raspberry Pi 4 image is a separate, cross-compiled build —
see [src/hal/rpi4/](./src/hal/rpi4/) and the build guide.

## How the project is built

Aminds is developed under a strict, spec-driven process (Manifest §4–§7),
and the discipline is visible in the repository:

- **Architecture before implementation.** Every significant decision is
  an [Architecture Decision Record](./docs/adr); no code precedes an
  approved specification.
- **No fabricated knowledge.** Uncertain hardware behaviour is
  investigated against the authorized ground truth — the Amiga Hardware
  Reference Manual, the ROM Kernel manuals, the MC68000 manual, and the
  BCM2711 datasheet — never guessed.
- **One folder per release** (`releases/RXXXX_.../`), each carrying its
  release document, specifications, tests and validation evidence.
  Release identifiers are sequential and permanent, and the project is
  well past its four-hundredth.
- **Gated releases** (Gate 0 research → 5 freeze) with independent,
  blind architecture reviews of every new-mechanism ADR before it is
  ratified.

## Repository structure

See
[releases/R0001_Project_Foundation/specs/repository_layout.md](./releases/R0001_Project_Foundation/specs/repository_layout.md)
for the full, authoritative layout and the reasoning behind it.

## License

Not yet defined. See the Manifest, §1.9.1, and [docs/adr](./docs/adr) for
how this decision will be recorded once made. This does not affect the
legal boundary already fixed by the Manifest: **Aminds will never
distribute copyrighted Amiga system software**, regardless of which
license is eventually chosen for its own code.
