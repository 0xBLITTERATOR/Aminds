<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/brand/aminds-logo-orizzontale-su-scuro.svg">
    <img alt="Aminds" src="docs/brand/aminds-logo-orizzontale-su-chiaro.svg" width="420">
  </picture>
</p>

# Aminds

Aminds is an Amiga 500 (PAL, OCS) rebuilt from its documented behaviour.
It runs **bare-metal on the Raspberry Pi 4**, with no operating system
underneath. It is not a black-box emulator: every behaviour traces to the
Amiga Hardware Reference Manual, the ROM Kernel manuals or the MC68000
manual. The machine is measured, picture and sound, against a cycle-exact
reference model, and the two must match exactly.

**Aminds 1.0** was accepted on 2026-12-15. It runs *Workbench 1.3*,
*State of the Art*, *Capricorn One*, *Spooky Town* and *Eon* in real
time on the board; games are being added title by title. The details are on the
[Aminds 1.0 page](./docs/aminds_1_0.md).

## Running it on a Raspberry Pi 4

You need your own Kickstart ROM and your own diskettes. Aminds does not
contain or distribute any Amiga system software.

### What you need

- A **Raspberry Pi 4 Model B**. The tested board is a Rev. 1.5 with
  1 GB, running its CPU at 1.8 GHz, which the `config.txt` below asks for
  (`arm_boost=1`). Real time is proven only at that speed: on a Pi 4 that
  stays at 1.5 GHz, *Spooky Town* fell behind.
- A **microSD card** formatted **FAT32**.
- An **HDMI** TV or monitor.
- A **USB keyboard**, and optionally a USB mouse and a USB joystick or
  gamepad, plugged into the Pi's own USB ports.
- A **Kickstart 1.3 ROM, revision 34.5, for the Amiga 500**: 262,144 bytes.
  It must be your own legally obtained copy. Aminds checks it at power-on and
  accepts only this ROM (sha256 `ee05862d8102a08436ac4056da7d549db31625c7d47b24dfb7b3c9a5c113ca53`).
- Your **Workbench 1.3** diskette as an ADF file, plus any other ADFs you
  want to run.

### Preparing the card

1. Download the **firmware** files `start4.elf` and `fixup4.dat` from the
   `boot/` folder of the official
   [raspberrypi/firmware](https://github.com/raspberrypi/firmware)
   repository and copy them to the root of the card. The tested files
   (October 2026) have these sha256:
   `start4.elf` `560ead37044d849325755d3684ac1f74654b3ce6450604a42df6dd832cda9ede`,
   `fixup4.dat` `d181d5055daebac22513d6904fa9ce21d1e99b852cc391af095ade6f0b45c400`.
2. Download **`kernel8-r0592-shipped.img`** and its **`config.txt`** from
   this repository's [Releases](../../releases) page. Copy both to the root
   of the card, and check them against the `SHA256SUMS` published with
   them.
3. Create the folder **`/aminds/ROM`** and copy your Kickstart into it
   under the exact name **`Kickstart_A500.ROM`**.
4. Create the folder **`/aminds/disks`** and copy your ADF files into it.
   The diskette in DF0 at power-on is **`Wb13_1.adf`**, so give your
   Workbench 1.3 ADF that name.
5. *Optional:* to connect external drives DF1–DF3, create
   **`/aminds/drives.txt`**. For example, to connect DF1 with a diskette
   already inserted:

       external 1
       df1 MYDISK.ADF

   `external` is the number of external drives (0 to 3); each `dfN` line
   names an ADF in `/aminds/disks`, spelled exactly as the file is named.
   Without the file the Amiga has DF0 alone, like a standard A500. If any
   line is wrong, the whole file is ignored and the Amiga also starts with
   DF0 alone (the serial console says why).

The card then looks like this:

    /start4.elf
    /fixup4.dat
    /config.txt
    /kernel8-r0592-shipped.img
    /aminds/ROM/Kickstart_A500.ROM
    /aminds/disks/Wb13_1.adf
    /aminds/disks/...            (your other ADFs)
    /aminds/drives.txt           (optional)

### Using it

Switch the Pi on. The Kickstart boots and Workbench 1.3 loads from DF0.

- **F12** opens the disk menu, which picks the diskette in each drive from
  the ADFs on the card while the Amiga keeps running. **F1–F4** choose the
  tab for DF0–DF3. Each tab shows a drive light: lit while that drive's
  motor runs, as on the A500, and blinking while the Amiga writes to it.
- If the Kickstart cannot be used, the Pi shows the Aminds logo and a
  message instead of starting the Amiga, then stops. The messages are:

  | Message | What to do |
  |---|---|
  | Cannot read the SD card | The card is missing, not FAT32, or does not answer. |
  | Kickstart ROM not found | Put the file `Kickstart_A500.ROM` in the folder `/aminds/ROM`. |
  | Kickstart ROM has the wrong size | The file must be 262144 bytes; the screen shows its actual size. |
  | Kickstart ROM not recognised | The screen lists the ROMs Aminds runs: today only Kickstart 1.3 rev 34.5 A500. |
  | Kickstart ROM could not be read | The card gave a read error: check the card and the file, or copy the file again. |

  After fixing the card, switch the Pi off and on again.

A serial console (PL011 UART0 on GPIO 14/15, 115200 8N1) prints the boot
log. It is useful for reporting problems, but it is not needed to use the
machine.

## Building from source

The host build runs the full verification suite:

    cmake -S . -B build
    cmake --build build
    cmake --build build --target verify

`verify` is the authoritative gate. It builds and runs every test suite,
tens of thousands of assertions, and the repository's structural checks.
New to C or CMake? Start with
[docs/guides/build-and-verify.md](./docs/guides/build-and-verify.md).

The Raspberry Pi 4 image is a separate, cross-compiled build with the Arm
GNU toolchain 15.2.Rel1 (`aarch64-none-elf-gcc`, on the `PATH`). The
published image's configuration is:

    cmake -B build-rpi4 -S src/hal/rpi4 \
          -DCMAKE_TOOLCHAIN_FILE="$PWD/tools/rpi4-baremetal.toolchain.cmake" \
          -DAMINDS_IMAGE_NAME=r0592-f \
          -DAMINDS_KICKSTART_ROM=ON -DAMINDS_DISK_IMAGE=Wb13_1.adf
    cmake --build build-rpi4

The result is `build-rpi4/kernel8.img`. The toolchain file's path must be
absolute. The exact recipe the published image was built with, and its
checks, is
[releases/R0592_Kickstart_From_SD/tests/target/build_r0592_images.sh](./releases/R0592_Kickstart_From_SD/tests/target/build_r0592_images.sh).
No Kickstart is needed to build the image, because the board reads it from
the card.

Want to write and run your own MC68000 programs on the machine? See
[docs/guides/running-68000-programs.md](./docs/guides/running-68000-programs.md).

## How it works

- **The Frozen Reference.** The MC68000, the memory system, the
  colour-clock timing, the OCS custom chips (Agnus, Copper, Blitter, Paula,
  Denise, the two CIAs), the Kickstart boot, the drives and the input were
  built first as a cycle-exact model and then kept whole as the reference.
- **The machine runs at the scanline, across the Pi's four cores.** One bus
  process runs the reference's colour-clock loop inside each line on
  core 0. Denise draws a few lines behind it on core 1, presentation runs
  on core 2, and USB input runs on core 3.
- **Exactness is measured, not argued.** The *Perceptual Oracle* compares
  the machine with the reference, picture and sound, with no tolerance:
  on the PC for every title of the acceptance set, and on the board itself
  for *State of the Art*. When a title shows a defect both share,
  the reference itself is corrected through a recorded procedure.

## How the project is run

The project follows a strict, spec-driven process, and every step leaves a
record in the repository:

- The **[Development Manifest](./Aminds_Development_Manifest_v2.2.md)**
  (v2.2) sets the principles. The
  **[Strategic Roadmap](./Aminds_Strategic_Roadmap_v2.4.md)** (v2.4) sets
  the scope: the Amiga 500 OCS on the Raspberry Pi 4 only.
- Architecture comes before implementation. Every significant decision is
  an [Architecture Decision Record](./docs/adr), and no code is written
  before an approved specification.
- Work moves in numbered releases (`releases/RXXXX_.../`) through six gates,
  from research to freeze. Each release folder holds its specification,
  tests and evidence.
- Uncertain hardware behaviour is investigated against the documentation,
  never guessed.
- Validation on the physical Raspberry Pi 4 is done by the project's owner.
- No milestone is open. Open questions and known limits are kept, each
  with its trigger, in
  [STANDING_REGISTER_STATE.md](./STANDING_REGISTER_STATE.md).

The logo and its rules are in [docs/brand/](./docs/brand/). The full
repository layout is described in
[releases/R0001_Project_Foundation/specs/repository_layout.md](./releases/R0001_Project_Foundation/specs/repository_layout.md).

## License

Aminds is free software, released under the **GNU General Public License,
version 3 only** (`GPL-3.0-only`). Copyright (C) 2026 0xBLITTERATOR. The
licence text is in [LICENSE](./LICENSE). The notice, and the two pieces of
third-party code that keep their own compatible licences (FatFs, MCL68),
are in [NOTICE](./NOTICE). The decision is recorded in the Manifest,
§1.9.1, and in [ADR-0096](./docs/adr/0096-project-licence-gpl-3-only.md).

**Aminds never distributes copyrighted Amiga system software.** Kickstart
ROMs and diskettes are the user's own. The published image contains no
Kickstart: it reads the user's ROM from the SD card. The Raspberry Pi
firmware is not part of Aminds and keeps its own licence; fetch it from
Raspberry Pi's repository.
