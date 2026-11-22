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

**[HISTORICAL_BOOT_MILESTONE_STATE.md](./HISTORICAL_BOOT_MILESTONE_STATE.md)**
is the active state file. It records:
- the release ledger of the current milestone;
- the live register (open hypotheses, conventions and residuals, each
  with an owner and a trigger);
- the exact point to resume from.

It is updated at every step, so it does not go stale. `CLAUDE.md`'s
"Start here, every session" item 1 names the same file, so a reader
arriving from either document lands in one place. Every release has its
own folder under [`releases/`](./releases/); the decision records are
under [`docs/adr/`](./docs/adr/).

In broad strokes, as of the Historical Boot milestone (opened
2026-09-10, Roadmap v1.4):

- **Frozen milestones.** The **MC68000 CPU** model, the **memory
  system** (arbitrated chip and slow windows, the overlay) and the
  **deterministic machine timing** (the colour-clock bus, DMA
  arbitration, the interrupt path) are complete and frozen. Their
  milestones are closed-history state files.
- **The OCS custom chipset** is reconstructed engine by engine, in the
  Roadmap's order: CIA A/B, Agnus, Copper, Paula, Blitter, Denise. The
  Custom Chipset milestone closed on 2026-09-10 with every component
  shipped and target-validated
  ([`CUSTOM_CHIPSET_MILESTONE_STATE.md`](./CUSTOM_CHIPSET_MILESTONE_STATE.md),
  closed history).
- **Platform Output** shipped inside that milestone, on the Raspberry Pi
  4: the VideoCore framebuffer, audio through the 3.5 mm jack, keyboard
  input, and the real-time governor that holds real Amiga speed.
- **Historical Boot** (the current milestone): the original Kickstart
  1.3 ROM boots on the host model to its "insert Workbench" hand screen.
  The cold start on the Pi itself waits on the owner's target session.
  The open releases, and what each is waiting for, are in the state
  file's ledger.

*(This section points at the state file instead of naming a "current
release", by the rule R0400 set: a pointer edited by hand every release
is wrong most of the time. R0455 corrected it after it had kept naming a
closed state file.)*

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
