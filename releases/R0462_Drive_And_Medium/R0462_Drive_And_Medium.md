# R0462 — The drive and the medium: giving DF0 a diskette

**OPENED 2026-09-12**, by Francesco's instruction, as the release that
ADR-0055 D4 and R0452 have been calling **"release 2"** since
2026-09-10: *"a drive with a diskette and the ADF layer … it is the
configuration that boots Workbench."*

**Gate 0 is where this release actually starts.** What follows is the
survey that justified opening it, not its research record.

## Which milestone owns it — answered 2026-09-13

**Platform Input**, added to the Roadmap (v1.5) on Francesco's
instruction, whose scope names *"i lettori floppy (questi ultimi
virtuali via file adf)"* explicitly. This release is the drive and the
medium; R0463 is how the medium reaches the board.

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

## Gate 0 — complete, 2026-09-13 (`docs/research_gate0.md`)

**Almost everything this release needs is specified by primary sources
the project already admits.** The AHRM (Table 8-5 and the disk chapter)
gives the drive, its mechanics and the `CHNG*` latch; the ROM Kernel
Reference Manual: Devices, Appendix C, gives the sector layout, the
`$4489` sync, the odd/even MFM encoding and — together with
`trackdisk.h` — the geometry. Unlike R0463, **no new source family is
needed for the main body of the work.**

A desk check on the real `Wb13_1.adf`, read in place and never copied,
confirmed the RKRM's boot-block rule on real Commodore data: `DOS\0`, and
an end-around-carry sum of exactly `0xFFFFFFFF`.

**One gap blocks the release: the algorithm of the sector header and data
checksums (G1)** — named by Appendix C, defined nowhere consulted, and
checked by trackdisk (`TDERR_BadHdrSum`, `TDERR_BadSecSum`). Three lesser
gaps are carried as hypotheses: rotation speed and gap length (G2), MFM
clock bits at block boundaries (G3), the ADF container beyond block 0
(G4). **Where G1 may be sourced is Francesco's decision**; the record
recommends extending the WinUAE/vAmiga ruling to disk-format questions,
confirmed by Kickstart 1.3 actually accepting a synthesised track.

## Status (2026-09-15)

- **ADR-0061, draft revision 8 (2026-09-16):** Gate 2 attempts 1–5 (blind,
  Opus) returned FAIL, attempt 6 **PASS WITH CONDITIONS** with its conditions
  applied (`docs/gate2_review_attempt{1,2,3,4,5,6}.md` and the matching dispositions). **RATIFIED by Francesco 2026-09-16** ("Ratifico ADR-0061 rev 8"). **Gate 1 CLOSED 2026-09-16** (`specs/drive_and_medium.md`: the two new headers and the drive translation unit, the entries and their signatures, the pins and sense lines, the field-by-entry reset mapping, rotation and the index, synthesis and the cyclic decoder, writes-quiet, and the validation plan including the Gate 4 measurement configuration). **Next: Gate 3** (Opus, rule 13), integrated after R0464. ADR-0031 Amendment A1
  (R0464), which this release depends on, was ratified 2026-09-16.
- **The controller FIFO was split out** into its own release, **R0464**,
  under §28.3. It owns ADR-0031 Amendment A1 (proposed), and R0462 depends
  on it.
- **ADR-0061 revision 3** (draft) answers every finding
  (`docs/gate2_attempt1_disposition.md`):
  - drive state moves to `am_drive_t` on `am_bus_t`, with a reset mapping
    from the AHRM's DRESB;
  - a medium is decoded at every end of a write;
  - the written span has a track identity;
  - the write tests use ADR-0059's startup-sequence method.
- **Next:** ADR-0061's Gate 2 attempt 2, after A1's own Gate 2.

## The architectural decision — MADE, 2026-09-12

**How does the ADF reach the machine? Francesco's answer: "una
directory nella SD della rpi4."**

He chose a **real storage path in the HAL** over embedding the image at
configure time as the Kickstart ROM is. Configure-time embedding is
therefore **off the table for good**, and not as a first step either:
it is exactly the intermediate configuration his standing instruction
forbids, and he has now rejected it explicitly for this subsystem.

**Consequences, stated plainly:**

- It creates a **new HAL subsystem** — the SD card and enough of a
  filesystem to list a directory and read a file. The HAL has none
  today. That is **R0463**, opened the same day as a release of its own
  under §28.3.
- It makes **disk swapping a real behaviour**, not a hypothetical. That
  is a gain, not a cost: it puts the faithful `CHNG*` **latch**
  semantics within reach — *"remains low until a disk is inserted AND a
  step pulse is received"* — instead of the constant ADR-0055 ships
  today, and it retires conventions C-DK1 and C-DK2 rather than
  extending them.
- It made **writing** a question, and Francesco closed it the same day:
  *"la persistenza è un requisito non negoziabile."* R0463 writes the
  image back in place at a stop point (ADR-0059 revision 4). **This
  release therefore owes R0463 six things** (ADR-0059 D10,
  `0059:553-563`): the medium's storage for the image's 901,120 bytes, an
  insert call usable between reset and the first step, a writes-quiet query,
  a change indicator since a given mark, an eject/insert interface, and the
  decoder of the guest's written MFM.
  *(Corrected 2026-09-13: this bullet said R0463 "opens read-only", which
  stopped being true on 2026-09-12 — Gate 2 attempt 2 on R0463, C-12.)*

**This release is not blocked by R0463.** Seven of its eight gaps are
host-testable and indifferent to where the bytes come from; only target
validation needs the card. The two run as a concurrent pair with a
serialized integration.

## Objective

Kickstart 1.3, from cold reset, loads and runs Workbench 1.3 from a
disk image, on the Raspberry Pi 4, validated by Francesco.

Everything else this release does is in service of that sentence.
