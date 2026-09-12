# R0462 — The drive and the medium: giving DF0 a diskette

**OPENED 2026-09-12**, by Francesco's instruction, as the release that
ADR-0055 D4 and R0452 have been calling **"release 2"** since
2026-09-10: *"a drive with a diskette and the ADF layer … it is the
configuration that boots Workbench."*

**Gate 0 is where this release actually starts.** What follows is the
survey that justified opening it, not its research record.

## The scope question, answered before it was asked

Opening this release does **not** need a Roadmap revision, and the
session initially told Francesco it would — a mistake, corrected here.

- Roadmap **§12** limits scope to *"the historical reconstruction of the
  original Amiga 500 OCS architecture"* and names its exclusions
  exhaustively: ECS, AGA, A1200, A4000, RTG, PPC. **The internal floppy
  drive is part of the original A500 OCS architecture** and is excluded
  by nothing.
- Roadmap **§14** makes it a *completion criterion*: *"original system
  software executes correctly."* Without a medium that cannot happen.
  The disk is not merely permitted, it is **required**.
- What no Roadmap milestone does is *name* it — and milestone order is
  the non-normative half of that document. The work is already docketed
  inside ADR-0055.

## What already exists — more than expected

The Paula-side controller is **complete and validated**, built by two
releases and governed by two ratified ADRs:

- **R0416 / ADR-0031** — all seven registers (DSKPTH/L, DSKLEN, DSKDAT,
  DSKDATR, DSKSYNC, DSKBYTR), the real double-write arming interlock,
  **read and write** DMA on the three fixed slots `$07/$09/$0B`,
  WORDSYNC with the sync-marker and resync rules, DSKBLK and DSKSYN,
  suspend-on-DMACON-clear, and the non-const storage fold that made the
  disk the model's first memory-**writing** DMA channel.
- **R0452 / ADR-0055** — the four CIA-A sense lines derived from CIA-B
  PB3's pin before every PRA read, and the ratified machine
  configuration: **DF0 present and empty, no external drives.**

That configuration is exactly why Kickstart reaches the hand: with
CHNG\* low the trackdisk probe concludes "no diskette" and the strap
draws the insert-disk screen. **The machine is not stuck — it is
correctly waiting.**

## What is missing — stated without optimism

Eight gaps, none of which exists in any form today:

1. **A medium container and loader.** No ADF reader. `ADF` appears in
   the repository only in prose — zero code contexts.
2. **An MFM layer.** No encoder, no decoder, no sync/gap/sector-header/
   data-checksum structure, no 11-sectors-per-track geometry. The
   model's entire disk data path is one `uint16_t dsk_dat`.
3. **A drive mechanism.** Motor (PB7), step (PB0), direction (PB1),
   side (PB2) and head position are all unconsumed: **nothing listens
   to CIA-B PRB except PB3.**
4. **Real sense-line semantics.** `am_chipset_disk_sense` returns
   `$38`/`$3C` and nothing else. CHNG\* is not a latch and never resets
   on step-with-disk; TK0\* never asserts (convention C-DK1); RDY\*
   never asserts (C-DK2); WPRO\* never asserts. **Any trackdisk path
   that seeks would step for ever** — ADR-0055 says so in as many words.
5. **A word-pacing clock.** Nothing in `src/` calls
   `am_chipset_disk_input`; without a caller a read DMA waits
   indefinitely and DSKBLK never fires. The ≈ 32 µs/word rate is
   declared unmodelled (ADR-0031 D8); the three slots per line are an
   allocation ceiling, not a rate.
6. **The index pulse.** CIA-B FLAG has no driver anywhere; the ICR bit
   is unreachable from `src/`. Deferred three times (ADR-0022 D5,
   ADR-0031 D9, ADR-0055 D4).
7. **A write/format path.** `am_chipset_disk_output` has no consumer;
   nothing can persist to an image. ADKCON's PRECOMP/MFMPREC are stored
   and never read.
8. **No storage path in the HAL at all.** `src/hal/` has framebuffer,
   audio, UART, keyboard, MMU and boot — and **no SD, no FAT, no file
   API**. Even the Kickstart ROM is read at configure time and embedded.

## The finding that sizes the work honestly

R0449's Gate 0 ran the experiment that matters, and it is a **negative
result**: idle sense levels plus a hand-fed read DMA of `$4489` then
zeros. The read *completed* — DSKBLK ×4, DSKSYN ×4, DSKLEN reset — and
**the system still parked in exec's idle STOP with no strap drawing**.

**A syntactically valid word stream is not enough. trackdisk takes its
retry/timeout path on a sectorless track.** Whatever this release
builds must produce *structurally correct MFM sectors*, with headers
and checksums, not merely words at the right times. That single
experiment is worth more than any estimate.

## The one architectural decision this release must put to Francesco

**How does the ADF reach the machine?** It is a HAL-boundary question
(§6.3), so it is his, and Gate 0 will bring it with evidence rather
than a guess. The two shapes:

- **(a) Embedded at configure time**, exactly as the Kickstart ROM
  already is. No new HAL, and the precedent is proven — but the disk is
  then fixed at build time: no swapping, no eject, no persisted writes.
  Historical Validation needs many disks, so this risks being an
  intermediate configuration, which Francesco's standing instruction is
  to avoid building.
- **(b) A real storage path in the HAL** — SD/eMMC and a filesystem on
  bare metal. It is what an appliance actually needs and what
  Historical Validation will require anyway, and it is a substantial
  subsystem of its own: plausibly its own release before this one.

Note that gaps 1–7 are **entirely host-testable and independent of this
choice**: the MFM layer, the drive mechanism, the sense-line semantics
and the pacing clock neither know nor care where the bytes came from.
Gate 0's first job is to confirm that independence and, if it holds,
this release can proceed on it while the medium's delivery is decided.

## Objective

Kickstart 1.3, from cold reset, loads and runs Workbench 1.3 from a
disk image, on the Raspberry Pi 4, validated by Francesco.

Everything else this release does is in service of that sentence.
