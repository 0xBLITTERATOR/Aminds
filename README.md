<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/brand/aminds-logo-orizzontale-su-scuro.svg">
    <img alt="Aminds" src="docs/brand/aminds-logo-orizzontale-su-chiaro.svg" width="420">
  </picture>
</p>

# Aminds

A virtual Amiga platform for the ARM64 bare-metal family, with the
Raspberry Pi 4 as the reference implementation. The goal is to preserve
the original computer experience through **accurate hardware
reconstruction** — an Amiga 500 rebuilt from its documented behaviour,
not a black-box emulator — running directly on the metal, with no host
operating system underneath.

See the [Development Manifest](./Aminds_Development_Manifest_v2.2.md)
(v2.2, ratified 2026-11-09) for the project's guiding principles and the
[Strategic Roadmap](./Aminds_Strategic_Roadmap_v2.3.md) (v2.3, approved
2026-11-22) for where it is going. Earlier versions of both are kept in
the repository as history.

## Scope

The current Roadmap (§12) reconstructs the **Amiga 500 OCS** architecture
on the **Raspberry Pi 4 only**. ECS, AGA, the Amiga 1200/4000, RTG, PPC
and other ARM64 boards are explicitly out of scope until a future Roadmap
revision opens them. The reference machine is 512 KB chip RAM + 512 KB
trapdoor slow RAM, no Fast RAM, targeting Kickstart 1.3 — the
configuration with the widest OCS software compatibility (the reasoning
is in the Manifest and the machine-configuration record).

## Where the project actually is

The active state files are named in [`CLAUDE.md`](./CLAUDE.md), "Start
here, every session", item 1. Today there are two, side by side:

- **[SIMD_PATHS_MILESTONE_STATE.md](./SIMD_PATHS_MILESTONE_STATE.md)**:
  the SIMD Paths milestone, which also carries the corrections that make
  games and demos run (the release ledger, the live register, the exact
  point to resume from);
- **[NATIVE_USB_INPUT_MILESTONE_STATE.md](./NATIVE_USB_INPUT_MILESTONE_STATE.md)**:
  keyboard, mouse and joystick read through the Pi 4's own USB ports.

Each records the release ledger of its milestone, the live register (open
hypotheses, conventions and residuals, each with an owner and a trigger)
and the exact point to resume from. Every release has its own folder
under [`releases/`](./releases/); the decision records are under
[`docs/adr/`](./docs/adr/).

In broad strokes, as of Roadmap v2.3:

- **The cycle-exact machine is complete and frozen.** The MC68000, the
  memory system, the colour-clock timing, the whole OCS custom chipset
  (CIA A/B, Agnus, Copper, Paula, Blitter, Denise), the Kickstart 1.3
  boot, the platform output (framebuffer, audio) and input (keyboard,
  mouse, joystick, floppy drives as ADF files) were built milestone by
  milestone and kept whole as the **Frozen Reference**.
- **The machine runs at the scanline, across the Pi's cores**
  (Manifest v2.0 to v2.2). One bus process runs the Reference's
  colour-clock loop inside each line, on core 0; Denise runs on core 1,
  up to a bounded number of lines behind, and the presentation flip on
  core 2. Core 3 is reserved for native USB.
- **Exactness is measured, not argued.** The **Perceptual Oracle**
  compares the shipped machine with the Frozen Reference, picture and
  sound, at ε = 0, on the host and on the board. When a title shows a
  defect that both share, the Reference itself is corrected, by a
  recorded base-plus-patch procedure under `reference/corrections/`.
- **What it runs.** *Workbench 1.3*, demos such as *State of the Art*,
  *Capricorn One*, *Spooky Town* and *Eon* in real time, and a growing
  list of games. An F12 menu picks the diskette in DF0 from the SD card
  while the machine runs.
- **What comes next.** SIMD Paths continues; Native USB Input replaces the
  RP2040 keyboard bridge with the Pi's own USB ports. The open releases,
  and what each is waiting for, are in the state files' ledgers.

*(This section points at the state files instead of naming a "current
release", by the rule R0400 set: a pointer edited by hand every release
is wrong most of the time. R0455 corrected it after it had kept naming a
closed state file; on 2026-11-22 it was brought up to Manifest v2.2 and
Roadmap v2.3, after it had kept naming v1.3, v1.4 and the Historical Boot
milestone.)*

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
  well past its five-hundredth.
- **Gated releases** (Gate 0 research → 5 freeze) with independent,
  blind architecture reviews of every new-mechanism ADR before it is
  ratified.
- **The board is the owner's.** Validation on the physical Raspberry Pi 4
  is performed by the project's owner alone, and sittings are kept to
  what the host cannot decide.

## Logo

The logo and its rules are in [`docs/brand/`](./docs/brand/).

## Repository structure

See
[releases/R0001_Project_Foundation/specs/repository_layout.md](./releases/R0001_Project_Foundation/specs/repository_layout.md)
for the full, authoritative layout and the reasoning behind it.

## License

Aminds is free software, released under the **GNU General Public License,
version 3 only** (`GPL-3.0-only`). Copyright (C) 2026 0xBLITTERATOR. The
licence text is in [LICENSE](./LICENSE); the notice, and the two pieces of
third-party code that keep their own compatible licences (FatFs, MCL68), are
in [NOTICE](./NOTICE). The decision is recorded in the Manifest, §1.9.1, and
in [ADR-0096](./docs/adr/0096-project-licence-gpl-3-only.md).

The licence does not change the legal boundary fixed by the Manifest:
**Aminds never distributes copyrighted Amiga system software.** Kickstart
ROMs and diskettes are the user's own, and a built image containing a
Kickstart ROM is never handed out.
