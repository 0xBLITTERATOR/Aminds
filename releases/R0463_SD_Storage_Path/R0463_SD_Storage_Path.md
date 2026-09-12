# R0463 — The SD storage path: the HAL learns to read files

**OPENED 2026-09-12**, by Francesco's decision of the same day. Asked
how a disk image should reach the machine — embedded at configure time
like the Kickstart ROM, or through a real storage path — he answered:
**"una directory nella SD della rpi4."**

It is opened as a **release of its own**, not folded into R0462, under
Manifest §28.3: it is a new HAL subsystem with its own acceptance, its
own hardware VERIFY and its own failure modes, and R0462 was opened for
a different objective (the drive and the medium layer). Bundling them
would hide a driver inside a chipset release.

## Which milestone owns it — answered 2026-09-13

**Platform Input**, added to the Roadmap (v1.5) on Francesco's
instruction the day after this release opened, precisely because
neither R0462 nor R0463 had a home: Platform Output's objective is
*"make the reconstructed machine seen and heard"*, and storage is
neither. The new milestone's scope is his: *"la gestione della
tastiera, del mouse, del joystick e dei lettori floppy (questi ultimi
virtuali via file adf)."* This release is how the ADF files reach the
machine.

This closes the Gate 2 attempt-1 condition C-14, which asked the
question and was right to.

## Why it exists

`src/hal/` today holds the framebuffer, the PWM audio device, UART0,
the keyboard bridge, the MMU and boot. **There is no storage of any
kind: no SD, no eMMC, no filesystem, no file API.** Every byte the
machine has ever consumed was compiled in — the guest programs as
generated headers, and the Kickstart ROM read at *configure* time and
embedded. A repository-wide search finds no `emmc`, `sdhci` or SD-host
reference in `src/` or in any ADR. This is greenfield.

Francesco's decision makes that a dependency of the whole disk track:
disk images live in a directory on the Pi 4's SD card, so the ARM must
read that card itself.

## What it must decide, and has not yet

Gate 0 answers these against the **BCM2711 datasheet**, which §4.3.1
already admits as host-platform ground truth and of which this project
already commits extracts (R0440's chapter 4, R0454's chapter 8 and
§5.3). Nothing below is asserted here:

1. **Which controller.** The BCM2711 exposes more than one SD/eMMC
   interface and the firmware used one of them to load `kernel8.img`.
   Which one is wired to the card slot on a Pi 4, and what state does
   the firmware leave it in when the kernel takes over? **This is the
   central question**, and the second half of it is a hardware VERIFY,
   not a datasheet reading: taking over a controller another agent has
   already initialised is where this class of driver usually fails.
2. **Whether a shortcut exists.** The VideoCore mailbox property
   interface is already in use for the framebuffer and for health. Does
   it offer any storage or file service that would make a driver
   unnecessary? Gate 0 must check rather than assume — if one exists it
   changes the whole release, and if none exists that absence must be
   recorded rather than presumed.
3. **Read only, or read and write.** Read is enough to *boot*
   Workbench. But Workbench **writes** to disk, and a FAT write path is
   a categorically harder and more dangerous thing than a read path —
   it can corrupt the card the machine boots from. The release opens
   **read-only**, which is the defensible default, and brings the write
   question to Francesco with its cost rather than deciding it quietly.
4. **How much filesystem.** The boot partition is FAT; a directory
   listing plus whole-file reads may be all that is needed. The
   smallest correct scope (§6.5) is likely far less than a general
   filesystem, and Gate 0 must say exactly how much less.
5. **Where the directory is and what it is called** — a convention
   Francesco owns, because he is the one who will put files in it.

## What it does NOT do

It does not model anything. This is platform machinery behind the HAL
boundary (ADR-0008): the machine model neither knows nor cares that a
filesystem exists. No file in `src/machine/` changes.

## Dependency, and why the two releases can run together

**R0462 (the drive and the medium) does not wait for this one to make
progress.** Its survey established that seven of its eight gaps — the
MFM layer, the drive mechanism, the sense-line semantics, the pacing
clock, the index pulse, the write path and the medium container itself
— are host-testable and indifferent to where the bytes came from. R0462
can reach its own host-green Gate 3 with an ADF supplied by a test
harness.

What R0462 cannot do without R0463 is its **target validation**. The
two are therefore a concurrent pair with a serialized integration, the
shape `CONCURRENT_RELEASE_PROTOCOL.md` exists for: R0463 ships the
bytes, R0462 ships the drive, and the sitting that proves either proves
both.

## Objective

The Pi 4, from bare metal, lists a directory on its own SD card and
reads a file out of it into memory — validated on the board by
Francesco, with the file's hash checked against the host's.

That is all. The disk image is R0462's business; this release only has
to deliver bytes.
