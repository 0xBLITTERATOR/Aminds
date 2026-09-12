# ADR-0059 — The SD storage path: admitting three specifications, and reading a disk image once

- **Status:** **PROPOSED 2026-09-12, revision 2. AWAITING FRANCESCO.**
  Its D1 is a **§4.3.1 act** and therefore his alone (§6.3). The Gate 2
  history moves to `releases/R0463_SD_Storage_Path/docs/adr_history.md`
  at Gate 5.
- **Date:** 2026-09-12
- **Release:** R0463 (`releases/R0463_SD_Storage_Path/`), with the Gate 0
  record at `docs/research_gate0.md` and its evidence under
  `docs/sources/`.
- **Amends:** nothing. `src/machine/` is untouched, and — as revision 2
  establishes — **ADR-0055 D2's `WPRO*` row is left exactly as
  ratified**, because a persistent medium is not write-protected.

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

### D5 — Writes are applied in RAM and written back in place; persistence is a requirement

Francesco, 2026-09-12: **"la persistenza è un requisito non
negoziabile."** It is therefore not a later phase. A design whose
changes vanish at power-off would be the intermediate configuration his
standing instruction forbids.

**The mechanism has two halves, and only together are they the target
configuration.**

1. **In RAM.** The guest's writes are decoded and applied to the image
   already held in memory (D3). The card is **never** written sector by
   sector as the guest writes: a 50 Hz deadline and a card write must
   not meet.
2. **Written back.** The modified image is written to the same file on
   the card, so the change survives a power cycle.

**`WPRO*` stays as ADR-0055 D2 already ships it — 1, not
protected — and that ADR needs no amendment.** Revision 1 of this
document proposed asserting `WPRO*` for a read-only medium; with
persistence that is simply wrong, and the earlier reasoning is
withdrawn. The principle it rested on survives intact and is in fact
better served: **the machine must not lie to the software running on
it.** Now it does not have to — the write is accepted, applied, and
kept.

**Why the write-back is far safer than "FAT write support" sounds.**

An ADF is **always exactly 901,120 bytes and never changes size**. So
writing it back requires **no allocation of any kind**: the cluster
chain was already walked at load time (D4), and the same clusters are
overwritten in place.

- the FAT itself is **never modified** — no free-cluster search, no
  chain extension, no chain truncation;
- the directory entry is **never modified** — no size change, and the
  timestamp is deliberately left alone;
- nothing outside that one file's own data clusters is ever written.

**The consequence for the danger that motivated read-only:** a bug in
this path corrupts *that ADF*, not the card. `kernel8.img`'s clusters
are not in the chain being written and cannot be reached from it. That
is a categorically smaller blast radius than a general FAT writer, and
it is what makes persistence shippable now rather than someday.

**Four guards, all cheap, all checked before the first byte is
written:**

1. the target LBAs are exactly the chain captured at load, recomputed
   and compared — not re-derived at flush time;
2. every target LBA is asserted to lie **outside** the reserved
   sectors, both FAT copies and the directory region; any that does not
   aborts the flush loudly;
3. the file's directory entry still reports exactly the size that was
   loaded;
4. no flush begins while a guest write is in flight.

**When the flush happens is a real decision and is deferred to Gate 1**,
not glossed here. Bare metal has **no power-off event**: the appliance
is unplugged. The candidate is to flush when the guest's disk-write
activity has been quiet for a bounded interval — the software analogue
of the drive light going out — and to print a line when it completes,
so Francesco can see that the disk is safe to pull. Gate 1 owes the
interval, its derivation, and what happens if the machine is unplugged
first.

**One residual risk, disclosed and bounded.** Power loss *during* a
flush leaves that one ADF part old and part new. The standard remedy —
write a temporary file and rename — needs exactly the allocation and
directory writes this decision excluded, so it is **not** taken; the
risk is accepted, recorded, and confined to a single file. The
mitigation is a convention rather than code: **the directory holds
working copies, and masters live elsewhere.** That is Francesco's to
adopt, and it costs nothing.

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

On the board, **two boots, and the pair is the acceptance**:

- **Boot 1 — the read.** The Pi lists `/aminds/disks/`, reads
  `Wb13_1.adf` into RAM, and prints the entry count, the byte count,
  the elapsed time and the **SHA-256 of the loaded bytes**, which must
  equal the hash computed on the host from the same file. Hash equality
  proves the partition, the chain walk and every byte at once.
- **Boot 2 — the persistence.** The same image, with a known pattern
  written into a known sector of the RAM copy, flushed; then **the
  board is power-cycled**, the file re-read, and the pattern found.
  Printing the new SHA-256 lets the host confirm it independently.
  **Only a power cycle proves persistence** — re-reading without one
  would prove nothing that the RAM copy does not already prove.

The two boots also discharge D7's first VERIFY between them: the second
boot's read happens on a card this machine itself last wrote.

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
- **(F) Ship without persistence and add it later.** Rejected by
  Francesco: *"la persistenza è un requisito non negoziabile."* It is
  also the intermediate configuration his standing instruction forbids.
- **(G) Write through to the card as the guest writes.** Rejected: it
  puts a card write inside the 50 Hz deadline, which is the whole thing
  D3 exists to prevent.
- **(H) Write a temporary file and rename it, for crash safety.**
  Rejected: it requires allocation, a FAT mutation and a directory
  write — precisely the three things D5's in-place rule excludes in
  order to keep `kernel8.img` unreachable. The crash window is
  disclosed instead, and confined to one file.
- **(I) Assert `WPRO*` and stay read-only** (revision 1's D5).
  Superseded: it was the honest answer only while persistence was
  optional, and Workbench would refuse every save.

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
  integration. **Its scope grows with this revision**: persistence
  means the guest's written MFM must be decoded back into sectors, so
  R0462 owes an MFM **decoder** as well as an encoder. That cost is
  real and is recorded against R0462, not hidden in a consequence.
- **Persistence is what makes the disk track finishable.** Historical
  Validation needs software that can save its own state; a machine that
  forgets everything at power-off could not be validated against it.
- Disk **swapping** becomes reachable, which puts the faithful `CHNG*`
  latch within reach and retires conventions C-DK1 and C-DK2 instead of
  extending them. That is R0462's gain, created by this decision.

## Register (Gate 5)

- **The SDHCI conformance premise** — secondary evidence only. Owner:
  R0463. Trigger: any register in the standard block that does not
  behave as the specification says on the first boot.
- **The flush-on-power-loss window** — one ADF can be left part old and
  part new. Owner: R0463. Trigger: an ADF found corrupted after an
  unplug, or Francesco wanting crash safety, which costs the temp-file
  path and its allocation.
- **The flush trigger's interval**, owed by Gate 1. Owner: R0463.
- **The MFM write path in the drive layer** — decoding the guest's
  written words back into sectors. Owner: **R0462**. Trigger: this
  ADR's ratification.
- **`/aminds/disks/`** — a convention. Owner: Francesco.

## The decision this ADR asks for

**D1: may the SD Host Controller Simplified Specification, the SD
Physical Layer Simplified Specification and the FAT specification join
§4.3.1's host-platform group, on the terms and with the reliability
evaluation stated above — including that the SDA licence acceptance is
yours?**

Everything else here follows from Gate 0 and is ordinary release
engineering. That one question is not.
