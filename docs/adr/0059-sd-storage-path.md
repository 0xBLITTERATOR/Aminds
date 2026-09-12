# ADR-0059 — The SD storage path: admitting three specifications, and reading a disk image once

- **Status:** **PROPOSED 2026-09-12, revision 1. AWAITING FRANCESCO.**
  Its D1 is a **§4.3.1 act** and therefore his alone (§6.3). The Gate 2
  history moves to `releases/R0463_SD_Storage_Path/docs/adr_history.md`
  at Gate 5.
- **Date:** 2026-09-12
- **Release:** R0463 (`releases/R0463_SD_Storage_Path/`), with the Gate 0
  record at `docs/research_gate0.md` and its evidence under
  `docs/sources/`.
- **Amends:** nothing in `src/machine/`. One ratified passage is
  *touched by implication and named here so it is not amended by
  accident*: **ADR-0055 D2's `WPRO*` row** — see D5, which is R0462's
  to carry, not this release's.

## Context

Francesco decided on 2026-09-12 that Amiga disk images reach the machine
from **a directory on the Raspberry Pi 4's SD card**, rather than being
embedded at configure time as the Kickstart ROM is. The HAL has no
storage of any kind: no SD, no filesystem, no file API. This ADR is what
that decision requires.

Gate 0 established four things before any design was written, and two of
them removed work rather than adding it.

1. **The BCM2711 datasheet does not document the SD interface.** The
   token `SD` occurs **once** in the whole document — a row of the DREQ
   table — `e.MMC` once, `EMMC`/`EMMC2` twice in the interrupt table,
   and `SDHCI`, `SDIO`, `Secure Digital`, `Arasan`, `filesystem` and
   `FAT` **zero times each**. Thirteen chapters, none of them a
   mass-media chapter. Evidence:
   `sources/bcm2711_sd_emmc_absence.txt`.
2. **The firmware mailbox has no file service** — its complete tag list
   is enumerated in the Gate 0 record — **but it owns the two hardest
   pieces anyway**: power device ID `0x00000000` ("SD Card") and clock
   ID `0x0000000c` (**EMMC2**, distinct from `0x01` EMMC), with
   `Get clock rate measured` to read the result back. Both sit behind an
   interface this codebase already drives.
3. **The controller is EMMC2 at ARM physical `0xFE340000`**, a
   256-byte register window, GIC SPI 126 — and Broadcom's own
   maintainers enumerate `brcm,bcm2711-emmc2` in a binding titled
   *"Broadcom IPROC SDHCI controller"*. Evidence:
   `sources/rpi_devicetree_emmc2.txt`, two vendor artifacts pinned to
   commits. **They are description artifacts, not specifications:
   secondary and hypothesis-grade**, the class the WinUAE/vAmiga policy
   defines.
4. **A whole Amiga DD image is 901,120 bytes** — under a megabyte, on a
   board with gigabytes the machine model never uses.

## Decisions

### D1 — Admit three specifications to §4.3.1's host-platform group

**This decision is Francesco's and nothing else in this ADR can proceed
without it.**

§4.3.1 requires that *"additional information sources may be considered
only when their reliability is evaluated."* The evaluation, per source:

| document | publisher | what it is authoritative for | reliability |
|---|---|---|---|
| **SD Host Controller Simplified Specification** | SD Association | the register block at `0xFE340000` | The SDA defines the standard the controller implements. Its authority here is **conditional** on EMMC2 being SDHCI-conformant, which is established only to the standard of *secondary* evidence (finding 3). **That conditionality is the source's chief weakness and is recorded, not glossed**: the first target boot either confirms it or refutes D1's premise. |
| **SD Physical Layer Simplified Specification** | SD Association | the card's command set and initialisation | The SDA defines the card itself; this is the card's own specification, not a description of it. Unconditional within its scope. |
| **the FAT specification** | Microsoft | the on-card layout: MBR, BPB, FAT, directory entries, long names | **A data-format specification, not a hardware description.** Its authority is confined to what is written on the card and carries none over any register. Noted because §4.3.1's existing boundary sentence is about hardware sources and this one is not. |

**The boundary sentence extends unchanged.** §4.3.1 already says a
host-platform source *"is authoritative for host-platform questions
only — … peripheral register behavior"* and *"carries NO authority over
Amiga or MC68000 behavior"*. All three above take exactly that
position. None of them says anything about an Amiga, and no Amiga source
says anything about them.

**The practical consequence Francesco should know before ratifying:**
the SD Association's simplified specifications are free but are
downloaded under a click-through licence. **That acceptance is his**, or
is done on his explicit instruction — this project does not circumvent
access controls, and a licence click-through is an access control.
Nothing in this release proceeds on a document obtained around it.

**What is NOT admitted, deliberately.** No source for the clock tree or
the power rail: Gate 0 removed the need. No Linux, U-Boot or firmware
source as anything but the secondary description artifacts already
cited, at pinned commits, never as code donors — the terms the Emu68
and WinUAE/vAmiga policies already fix.

### D2 — The controller, named once

EMMC2, ARM physical base **`0xFE340000`**, a 256-byte register window,
driven at NS-EL1 with the MMU on and the region mapped Device-nGnRnE
like every other peripheral this HAL touches. Power and base clock are
set through the **mailbox** (power device `0x00000000`, clock
`0x0000000c`), never by poking a clock manager this project has no
source for.

The base address is spelled **once**, in the driver's own header, with
the derivation attached: the vendor device tree gives the legacy bus
address `0x7e340000`, and the `emmc2bus` node's own
`ranges = <0x0 0x7e000000  0x0 0xfe000000  0x01800000>` maps it — the
same 0x7e→0xfe mapping R0440's committed extract of §1.2.3 already
establishes for this project.

### D3 — The image is read ONCE, in full, before the machine runs

The whole disk image is read into RAM at the stage's start, and **the
card is never touched again while the machine is running.**

This is the decision that makes the release safe, and what it removes is
the point:

- **no card access inside real time** — the governor paces fields at
  50 Hz and the audio drain runs inside every wait; an unpredictable
  millisecond mid-frame would fight both;
- no re-entrancy with the audio drain or the mailbox wait hook;
- **no error path during emulation** — a card that fails, fails at
  start-up, where the stage can print and decline;
- **no block cache, no track read-ahead, no lazy loading** — three
  layers every disk emulator normally carries, all unnecessary at
  901,120 bytes.

### D4 — Exactly this much filesystem, and no more (§6.5)

Implemented: read LBA 0, parse the MBR partition table, find the FAT
partition; parse its BPB; **walk the FAT cluster chain**; read the named
directory; read a file's clusters into a buffer. **Long file names are
included** — `Wb13_1.adf` fits 8.3, but a listing that silently omitted
`Workbench 1.3.adf` would be a defect disguised as a limitation.

Not implemented, and absent rather than stubbed: writing, allocation,
free-cluster search, directory creation, timestamps, deletion, any VFS.

**The cluster chain is walked, not assumed contiguous.** A freshly
copied file on an empty card usually is contiguous, and relying on that
is exactly the hidden assumption §7.2 forbids for the sake of a few
lines.

### D5 — Read-only, and therefore `WPRO*` asserted

This release **reads and does not write**. Booting Workbench needs no
write path, and a FAT write path can corrupt the very card that holds
`kernel8.img`.

**But read-only must not mean that writes vanish.** Workbench writes —
icons, preferences, `.info` files. A machine that accepts the guest's
writes and discards them **lies to the software running on it**, which
is the opposite of what §1.5 preserves.

**The faithful answer is already in the machine, unused.** ADR-0055 D2
ships `PA3 WPRO*` at **1** (not protected) on the strength of node01AA:
*"A selected drive pulls this signal low whenever it has a
write-protected diskette installed."* A read-only medium **is** a
write-protected diskette. So `WPRO*` must be asserted whenever one is
mounted, and Workbench then behaves exactly as it did with the tab
open — a state every Amiga user knew.

**This is R0462's to implement**, because `WPRO*` is a machine-model
line and ADR-0055 D2 is the ratified text that changes. It is decided
here only in the sense that R0463's read-only choice is what makes it
necessary; R0462 carries the amendment.

### D6 — The directory, Francesco's convention

Proposed: **`/aminds/disks/`** on the card's FAT boot partition — the
partition the firmware already reads, so he can drop files onto it from
any computer without a second partition or a second card.

The path is spelled once, and a missing directory is a clear printed
message at start-up, never a silent empty listing. **This is a
convention, not a derivation: it is his to change, and changing it
costs one line.**

### D7 — The VERIFY items, Francesco's (§34.5)

1. **What state the firmware leaves EMMC2 in.** It loaded `kernel8.img`
   through this controller and the vendor device tree says the firmware
   *edits this node's DMA ranges at boot*. No document can answer it;
   only a boot can. **This is the item most likely to cost a sitting**,
   and it is named first for that reason.
2. Whether the mailbox power and clock calls behave as documented on
   this board, read back with `Get clock rate measured`.
3. Whether the card is readable at the rate the whole-image read
   assumes, and how long 901,120 bytes actually takes.

### D8 — Acceptance, pre-declared

On the host: the FAT layer against a synthetic image with a
deliberately **fragmented** file, an 8.3 name and a long name, and a
directory that does not exist.

On the board, one boot: the Pi lists `/aminds/disks/` and reads
`Wb13_1.adf` into RAM, printing the entry count, the byte count, the
elapsed time and the **SHA-256 of the loaded bytes** — which must equal
the hash computed on the host from the same file. Hash equality is the
whole acceptance: it proves the partition, the chain walk and every
byte at once.

## Alternatives considered and rejected

- **(A) Embed the image at configure time, as the ROM is.** Rejected by
  Francesco explicitly on 2026-09-12. It is also the intermediate
  configuration his standing instruction forbids: Historical Validation
  needs many disks, and a build-time disk cannot be swapped.
- **(B) Ask the firmware to load the file.** Rejected on evidence: the
  mailbox's complete tag list contains no storage or file service. The
  absence is recorded in the Gate 0 record rather than presumed.
- **(C) Drive the legacy SDHOST controller instead of EMMC2.**
  Rejected: the vendor device tree wires EMMC2 to this board's card
  slot, and the mailbox has a clock ID for it specifically. SDHOST would
  add a second unknown for no gain.
- **(D) Read the image lazily, track by track.** Rejected under D3: it
  buys nothing at this size and puts card latency inside a 50 Hz
  deadline.
- **(E) Assume files are contiguous and skip the FAT chain.** Rejected
  under §7.2 — a hidden assumption bought for a few lines, which fails
  silently and only on a fragmented card.
- **(F) Implement writing now.** Rejected under §6.5 and safety: the
  card holds `kernel8.img`. D5's `WPRO*` makes read-only honest rather
  than merely limited, which is what removes the pressure.

## Consequences

- The HAL gains its first storage subsystem, behind the ADR-0008
  boundary. `src/machine/` is untouched — the model neither knows nor
  cares that a filesystem exists.
- **D1's premise is conditional and the first boot tests it.** If EMMC2
  turns out not to be SDHCI-conformant in some respect that matters,
  the SD Host Controller specification is the wrong source for that
  respect, and the release returns here rather than papering over it.
- R0462 is unblocked on the host immediately and depends on this release
  only for target validation — a concurrent pair with a serialized
  integration.
- Disk **swapping** becomes reachable, which puts the faithful `CHNG*`
  latch within reach and retires conventions C-DK1 and C-DK2 instead of
  extending them. That is R0462's gain, created by this decision.

## Register (Gate 5)

- **The SDHCI conformance premise** — secondary evidence only. Owner:
  R0463. Trigger: any register in the standard block that does not
  behave as the specification says on the first boot.
- **`WPRO*` asserted for a read-only medium** — amends ADR-0055 D2.
  Owner: **R0462**. Trigger: this ADR's ratification.
- **The write path**, absent by decision. Owner: Platform Output.
  Trigger: Francesco wanting Workbench's writes to persist — at which
  point the safety question (the card holds `kernel8.img`) is the first
  thing the release must answer, not the last.
- **`/aminds/disks/`** — a convention. Owner: Francesco.

## The decision this ADR asks for

**D1: may the SD Host Controller Simplified Specification, the SD
Physical Layer Simplified Specification and the FAT specification join
§4.3.1's host-platform group, on the terms and with the reliability
evaluation stated above — including that the SDA licence acceptance is
yours?**

Everything else here follows from Gate 0 and is ordinary release
engineering. That one question is not.
