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

## Status (2026-09-13)

**Gate 0 answered, and amended by five Gate 2 passes.**

- **Attempts 1–3 FAILed**, on five, four and four blocking findings.
- **Francesco then separated the source decisions** into **ADR-0060**,
  ratified 2026-09-13: the SD Association specifications admitted, FatFs as
  the filesystem, vendor artifacts as secondary evidence.
- **Attempt 4 FAILed** on two local blockers.
- **Attempt 5 returned PASS WITH CONDITIONS.** It ran blind, on Fable, a
  rule-14 deviation.
- **ADR-0059 revision 7 applies every condition**, and was **ratified by
  Francesco on 2026-09-15**.
- **Gate 1 CLOSED 2026-09-15.** The specification is
  `specs/sd_storage_path.md`, with the controller sequence from Part A2 §3,
  card identification from the Physical Layer §4.2, the timeouts, the
  divider rule, the load and quiet interval, SHA-256 from FIPS 180-4, and
  the validation criteria. Its new conventions (CONV-SD4 to CONV-SD8) and
  interpretation I-SD1 are registered. Gate 3 (Opus) is next, and needs
  dosfstools and mtools installed on the development host.

**Both SD Association specifications are received and pinned** (Physical
Layer 9.10 and Host Controller Part A2 4.20), so ADR-0060 S1's condition on
Gate 1 is met. Gate 1 follows ratification. **This document was amended
before Gate 1, as §11.1 requires** (Gate 2 attempt 2, C-12): until
today it still described a read-only release whose objective ended at
reading a file, although Francesco made persistence non-negotiable on
2026-09-12.

## What Gate 0 settled, in one paragraph each

1. **Which controller.** EMMC2, at ARM physical `0xFE340000`, by vendor
   description (a hypothesis, HYP-SD3). What the firmware leaves it in
   remains a VERIFY answered by the first boot.
2. **Whether a shortcut exists.** No source obtained describes a firmware
   file service, and the boot-time loader cannot write back.
3. **Read only, or read and write.** **Read and write**: persistence is a
   requirement. Writes are applied to the medium and written back in
   place, without allocation, at a stop point.
4. **How much filesystem.** FatFs R0.16 with patch 2 (ADR-0060), FAT32
   only, one directory, long names, whole-file load and same-size in-place
   write-back behind Aminds' own seam guard. Aminds writes no FAT code.
5. **The directory.** `/aminds/disks/`, Francesco's convention.

## Scope

- The EMMC2 PIO driver, with its as-found diagnostics.
- FatFs vendored in `third_party/fatfs/` on ADR-0060 S3's terms, its
  `disk_*` seam, and the in-place, guarded write-back.
- **The stop point**: every card access happens while the machine's time
  is held, the audio device holds its last sample and the wait hooks keep
  running; the load runs before the stage's prime, the write-back only
  after the t = 60 s D8 run end, and resume re-primes the governor only
  (convention C-SW1).
- **The storage code in `src/hal/rpi4/`** (an EMMC2 block driver and the
  storage file), host-tested where pure, and the repository checks that
  keep it and FatFs out of `src/machine/`.

## What it does NOT do

- It does not model anything: `src/machine/` is untouched.
- **It does not implement swap.** It provides the stop point a swap will
  use; the user's swap command belongs to a Platform Input input release,
  and the medium's eject/insert interface to R0462.
- It does not own the image's bytes: the medium does (R0462).
- No FAT12/16, no non-DD images, no 1.8 V signalling, no power
  switching, no interrupts, no allocation, no file creation, no FAT
  writes. (FatFs rewrites the file's own directory entry on sync; that is
  the one directory write, ADR-0059 D5.)

## Dependency, and why the two releases can run together

**R0462 (the drive and the medium) does not wait for this one to make
progress.** Its survey established that seven of its eight gaps — the
MFM layer, the drive mechanism, the sense-line semantics, the pacing
clock, the index pulse, the write path and the medium container itself
— are host-testable and indifferent to where the bytes came from. R0462
can reach its own host-green Gate 3 with an ADF supplied by a test
harness.

What R0462 cannot do without R0463 is its **target validation**, and
R0463's own board acceptance loads into R0462's medium. The two are
therefore a concurrent pair with a serialized integration, the shape
`CONCURRENT_RELEASE_PROTOCOL.md` exists for: **R0463's board boots are
serialised after R0462's Gate 3** (Gate 2 attempt 3, C-4); R0463 ships
the bytes, R0462 ships the drive, and the sitting that proves either
proves both.

## Objective

The Pi 4, from bare metal, loads a disk image from `/aminds/disks/` on
its own SD card into the machine's medium, and writes the guest's changes
back to the same file so that they survive a power cycle — validated by
Francesco in **two boots**: the first proving every byte of the load
against the host's hash, the second proving persistence across a
power cycle.

The drive and the medium that make those bytes a diskette are R0462's.
