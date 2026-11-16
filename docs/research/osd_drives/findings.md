# Research: external drives DF1–DF3 (for a floppy OSD with up to four drives)

Exploratory research (Roadmap §6): no Gate, no `src/` change. Written 2026-11-16 by the main session from the research agent's report. The evidence is in this folder (`sources_ground_truth.txt`, `governance_extracts.txt`, `experiment_results.txt`, `scratch/`; commit `5873ec17`). Every host figure comes from Kickstart 1.3 running on a patched scratch copy of the model. It is evidence about the model and the ROM, not about the hardware.

## Ground truth (AHRM; quotations in `sources_ground_truth.txt`)

- **How many drives.** The A500 takes up to three external drives: "up to three additional disk drives" (node0003); "A maximum of 3 external devices" (node0112). Only the first external drive in the chain gets power from the system (node0112).
- **Select lines.** CIA-B PB3–PB6 are SEL0*–SEL3* (node0117, node014A, node018F).
- **Motor.** Each drive latches the motor line on the falling edge of its own select (node018F PB7; node01AA).
- **Sense lines.** They are shared: "A selected drive pulls this signal low" (node01AA), with 1 kΩ pull-ups (node01A9). What two drives selected at once read is inference only; no node says it.
- **Identification.** 32 select/read-RDY*/deselect cycles (node0111, node01AB):
  - "$0000 0000 - no drive present", "$FFFF FFFF - Amiga standard";
  - the serial data is active low;
  - a standard drive therefore needs no shift register: with the motor off, RDY* is low;
  - whether the internal drive answers is still unsourced (C-DK2).
- **The RKRM `resources/disk.h`** (ADCD 2.1, a V37 edition, not 1.3) gives `DRT_AMIGA` 0x00000000 and `DRT_EMPTY` 0xFFFFFFFF, the raw RDY* bits. They agree with the inversion in node0111.
- **PBON drives PB6 = SEL3*** (node0135). That falsifies row P7 of ADR-0061 A1's closure table ("PB6 only (SEL3*, never read) | irrelevant", `docs/adr/0061-drive-and-medium.md:1158`) as soon as there is a DF3.

## Kickstart 1.3 on the host model

- In every configuration the ROM runs one identification burst per external line at field 104, 34 selects each. It never identifies DF0.
- A drive that does not answer the identification is never selected again, and everything stays byte-identical to having no drive.
- A drive that answers the standard identification is mounted:
  - empty, it is polled and stepped (the change latch);
  - with a diskette, it is polled every 25 fields like DF0, and Workbench shows its volume.
- Each mounted drive costs 19,112 bytes of chip RAM plus about 4,032 bytes of other RAM.

  | configuration | free memory (bytes) |
  |---|---|
  | no external drive | 887,200 |
  | DF1 empty | 864,056 |
  | DF1–DF3 empty | 817,832 |

## The model change, in outline

- **Machine.** Four `am_drive_t` (+38,608 bytes) and four bus wirings. The pins must also return PB4–PB6, and each sense line becomes the AND of the selected drives (`am_chipset.c:3463`). Insert, eject, medium identity and the taps take a drive number. Hash groups 0 and 5 need the same coverage for every drive.
- **HAL.** About 2.7 MB of medium, mirror and card image per drive.
- **ADR clauses amended.**
  - ADR-0055: D1 (Francesco's configuration), (iii), D2 row 2, D3, SRC-DK1.
  - ADR-0061: D3.1, D3.4, D3.5, D3.6, D4.4, A1 P7, D6.
  - ADR-0069 (the hash groups).
  - ADR-0063 D2(e).
  - ADR-0059, ADR-0070 (the `disk insert` grammar has no drive number), ADR-0071.
- **Cost on the bus process.** Host wall time, *State of the Art*, 3,000 fields, three runs.

  | build | change |
  |---|---|
  | one compare per drive | +2.8 % |
  | one shared "earliest boundary" compare | +0.3 % |
  | shared compare, DF1–DF3 attached | −0.1 % |

  Idle drives cost nothing measurable only with the shared compare. These are host figures; the board was not measured.

## The Oracle and the governance question (Francesco's decision)

With one standard external drive attached, the new machine **fails the Oracle against today's Reference**:
- *Workbench 1.3*: 3,056 fields differ (the free-memory digits);
- *State of the Art* and *Capricorn One*: the frames differ by one row, in field 105, where the boot colour changes; audio is identical.

With nothing attached, the extension is byte-inert on all three goldens.

The texts:
- Manifest v2.2 §2.3.1: the Reference is touched "only to correct a behaviour shown wrong against the Authorized Technical Ground Truth … never to follow the new machine";
- Roadmap v2.1 :278: the Reference changes "only through a release correcting a behaviour proved wrong against ground truth";
- Manifest §2.3: "Future machines must be introduced as explicit machine profiles";
- §2.4 lists "connected devices" in a profile;
- Roadmap v2.1 :652-656: Platform Input explicitly excluded external drives.

Adding drives is an **extension, not a correction**.

The options:
- **A. An OSD for DF0 only first.** No machine change, no governance question.
- **B. External drives as a machine profile of the new machine.** The Oracle runs stay in the DF0 profile. A configuration with external drives has no reference: board-against-host still checks determinism, but nothing measures correctness.
- **C. Extend the Reference as well** (base plus patch, inert unless configured). This needs a Manifest or Roadmap ruling that creates a "Reference extension" kind of release.
- **D. Relax the Oracle for external drives.** Excluded by §17.8.

## Swaps across four drives (ADR-0071)

- The interval rule carries over per drive.
- The swap unit (D11) and the refusal (D6) become per drive, unless the rule is "one swap at a time".
- Log lines and the exporter's grammar take a drive number.
- New rule: the same image may never be in two drives at once (two writers).

## Source gaps

- The real polling rate.
- What an external drive's identification stream does after bit 32.
- What two drives selected at once read.
- Whether DRESB clears an external drive's change latch.
- A 1.3-era statement of the drive types.
- The cost on the board.
