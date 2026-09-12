# R0463 — Gate 0, first finding: the corpus does not contain the interface

**Model and effort in force:** Opus 5, the session's own model, read from
the settings actually in force (`.claude/settings.json` carries a
`permissions` block and no model pin; `~/.claude/settings.json` carries
no `effortLevel` key). No subagent was invoked. Stated at the top per
the no-silent-escalation discipline.

**This record is not yet a complete Gate 0.** It reports one finding,
established first because it determines whether the rest of Gate 0 is
even possible.

## The finding

**The BCM2711 ARM Peripherals datasheet — the host-platform half of
§4.3.1's Authorized Technical Ground Truth — names four SD/eMMC
peripherals and documents the register interface of none of them.**

The complete evidence is
`sources/bcm2711_sd_emmc_absence.txt`: every chapter title, and every
occurrence of every relevant token with its context, from the whole
extracted text of the document.

| what was searched | occurrences in the whole document |
|---|---|
| `SD` (word-bounded) | **1** — "13 SD HOST", a row of the DREQ table |
| `e.MMC` | **1** — "11 e.MMC", the same table |
| `EMMC` / `EMMC2` | **2** — "62 EMMC & EMMC2", the interrupt table |
| `SDHCI` | **0** |
| `SDIO` | **0** |
| `Secure Digital` | **0** |
| `Arasan` | **0** |
| `filesystem` | **0** |
| `FAT` | **0** |

The document has **thirteen chapters** — Introduction, Auxiliaries,
BSC, DMA Controller, GPIO, Interrupts, PCM/I²S, PWM, SPI, System Timer,
UART, Timer, ARM Mailboxes — and **not one of them** is an SD, eMMC or
mass-media chapter.

So the datasheet tells us these peripherals **exist**, that two of them
have DMA DREQ lines and that they share a VideoCore interrupt. It gives
no base address, no register map, no command interface, no
initialisation sequence and no clock control for any of them.

This is stated the way A-v requires: not "the sources are silent", but
*this document, this hash, these tokens, these counts, these contexts,
searched over the complete extracted text.*

## Why this stops the release rather than slowing it

Every other driver this project has written — the framebuffer mailbox,
the PWM audio device, the DMA-Lite channel, the PL011 UART — was built
from a register map in that datasheet, and its Gate 0 could cite chapter
and page. **For the SD card there is no such chapter to cite.** Writing
the driver anyway would mean sourcing its registers from somewhere the
Manifest has not admitted, which §6.4 forbids: uncertain hardware
behaviour is investigated against the Authorized Technical Ground Truth,
never guessed.

The honest candidates, none of them currently admitted:

- **The SD Host Controller Simplified Specification** (SD Association).
  If the Pi 4's EMMC2 is an SDHCI-conformant controller — which Gate 0
  must establish, not assume — then its register map *is* that standard,
  and this is the correct primary source for it.
- **The SD Physical Layer Simplified Specification** (SD Association),
  for the card side: the command set and the initialisation handshake.
- **The BCM2835 ARM Peripherals datasheet**, which does carry an
  External Mass Media Controller chapter and which this document says
  it is "based in large part on". It is a **different chip**, so it can
  only ever be a secondary cross-check for BCM2711 — the same class as
  WinUAE and vAmiga for the chipset, and it must carry the same
  reliability note.
- Linux, U-Boot or the Raspberry Pi firmware sources — secondary at
  best, and never code donors (the Emu68 and WinUAE policies already
  fix those terms).

## The decision this produces, and whose it is

**Admitting the SD Association specifications to §4.3.1 is Francesco's,
not this session's.** §4.3.1 lists the Authorized Technical Ground
Truth; the host-platform family (ARM ARM DDI 0487, BCM2711) was itself
added by an explicit decision on 2026-08-25. Adding a third family is
the same kind of act, and §6.3 reserves it.

It will be brought to him as an ADR with the alternatives weighed — not
as a request to rubber-stamp a source so the work can start. In
particular the ADR must answer, from evidence rather than reputation,
whether EMMC2 really is SDHCI-conformant on this chip: if it is not,
the standard is the wrong source and admitting it would be worse than
useless.

## What Gate 0 still owes

1. Whether the VideoCore mailbox offers any storage or file service that
   would make a driver unnecessary — checked against the firmware
   property-interface documentation, and recorded either way.
2. Which controller is wired to the Pi 4's card slot, and what state the
   firmware leaves it in when the kernel takes over. The second half is
   a hardware VERIFY.
3. How much filesystem is actually needed (§6.5): a directory listing
   and whole-file reads may be far less than a FAT implementation.
4. The read-only / read-write question, with the cost of a write path
   that can corrupt the boot card.

**Item 1 comes next**, because like this finding it can remove work
rather than add it.

## A handling constraint, by analogy and from the same day

`~/Amiga_Floppy/Wb13_1.adf` exists — 901,120 bytes, exactly a standard
Amiga DD image (11 × 2 × 80 × 512). It is Commodore software and it is
treated exactly as the Kickstart ROM is: **never committed, never copied
into the repository tree, never pushed inside a built image.** This
release moves it to an SD card; it does not bring it into git.

---

# Gate 0, second finding: no file service — but the two hardest pieces are already reachable

Source: `releases/R0440_Display_DMA_Line_Copy/docs/sources/firmware_mailbox_property_interface.md`,
the complete firmware property-interface document the project already
committed at R0440 and already exercises (framebuffer, health). 1,115
lines, searched in full.

## (a) There is no storage or file service. Recorded, not presumed.

The document's **complete service list**, every heading in it: VideoCore
revision; board model / revision / MAC / serial; ARM and VC memory;
clocks; command line; DMA channels; power get/set/timing; clock
get/set/state/measured/max/min; turbo; voltage; temperature; memory
allocate / lock / unlock / release; execute code; Dispmanx resource
handle; EDID block; and the frame-buffer family (allocate, release,
blank, physical/virtual size, depth, pixel order, alpha, pitch, virtual
offset, overscan, palette, cursor, gamma).

Token counts over the whole document:

| token | occurrences |
|---|---|
| `file`, `filesystem`, `FAT`, `directory`, `storage`, `disk`, `sector`, `partition`, `load`, `block device` | **0 each** |
| `SD` | 1 |
| `eMMC` / `EMMC` | 2 |

**So the driver cannot be avoided.** That was the question worth asking
first, and the answer is no. But the three hits are not noise:

## (b) The mailbox *does* own the SD card's power and the EMMC clock

- **Power device ID `0x00000000` = "SD Card"** — get and set power
  state, with a documented "device does not exist" bit.
- **Clock ID `0x00000001` = EMMC**, inside the get/set clock-rate
  family, and the document states what those IDs mean: *"All clocks are
  the **base clocks** for those peripherals, e.g. 3MHz for UART,
  50/100MHz for EMMC, not the dividers applied using the peripheral."*
  `Get clock rate measured` exists beside `Get clock rate`, so the
  actual rate can be **read back** rather than assumed — the kind of
  observable this project prefers.

This matters more than it looks. Bringing up an SD controller from cold
usually founders on exactly two things — getting the peripheral powered
and getting its base clock to a known rate — and on this platform both
sit behind a **documented interface that this codebase already drives**
(`am_fb_rpi4.c`'s mailbox path, and the health query `main.c` calls
every 5 s). Whatever source ends up supplying the register map, it does
not have to supply the clock tree or the power rail.

## (c) The caveat that must not be lost

The Pi 4 has **both** an EMMC and an EMMC2 (the datasheet's interrupt
table says so: "62 EMMC & EMMC2"). This document names clock ID 1 simply
**"EMMC"** and does not say which controller that is, nor which one is
wired to the card slot. **That is not settled here and must not be
assumed** — it is Gate 0's outstanding item 2, and its second half is a
hardware VERIFY.

## What the two findings together mean for the ADR

The source question Francesco will be asked is now **narrower and
cheaper than it looked an hour ago**: not "admit a specification family
to build a whole SD stack", but "admit what is needed for the host
controller's register map and the card command set, given that power
and clock are already covered by an admitted, exercised interface".

Gate 0 continues with item 2 — which controller, and what the firmware
leaves behind — since that determines whether the SDHCI standard is
even the right document to ask for.

---

# Gate 0, third finding: it is EMMC2, it is at `0xFE340000`, and Broadcom's own maintainers call it SDHCI

Evidence: `sources/rpi_devicetree_emmc2.txt` — the two vendor artifacts
quoted verbatim, each pinned to a commit.

**Evidence class, stated before the content.** These are a device tree
and a binding schema from the Raspberry Pi Linux fork: **vendor
description artifacts, not specifications, and not §4.3.1 ground
truth.** They are secondary and hypothesis-grade, precisely the class
the WinUAE/vAmiga policy defines — they may say *"the vendor describes
the hardware this way"*, never *"the hardware does this"*. Pinned
commits, never a branch; never copied from.

## What they say

- **The controller.** `emmc2: mmc@7e340000`, `reg = <0x0 0x7e340000
  0x100>`, `interrupts = <GIC_SPI 126 …>`, `clocks = <&clocks
  BCM2711_CLOCK_EMMC2>`. The enclosing `emmc2bus` carries
  `ranges = <0x0 0x7e000000  0x0 0xfe000000  0x01800000>`, so the legacy
  bus address `0x7e340000` is **ARM physical `0xFE340000`** — the same
  0x7e→0xfe mapping R0440's committed extract of §1.2.3 already
  establishes for this project.
- **Its class.** `brcm,bcm2711-emmc2` is enumerated in the binding
  titled **"Broadcom IPROC SDHCI controller"**
  (`brcm,iproc-sdhci.yaml`), maintained by Broadcom's own engineers,
  alongside `brcm,sdhci-iproc` and `brcm,bcm2835-sdhci`.
- **Its size.** The register window is `0x100` — **256 bytes, the size
  of the SDHCI standard register block.** Consistent, not conclusive.
- **The firmware edits it.** The comment says emmc2 was moved onto its
  own bus *"so as for RPi4's firmware to update"* the DMA ranges. The
  firmware is an active participant in this peripheral's configuration,
  which sharpens rather than answers the outstanding VERIFY.

## What this settles, and what it does not

**Settled, to the standard of secondary evidence: the SD Host
Controller Simplified Specification is the right document to ask
Francesco for.** That was the precondition this record set for the ADR
— *"whether EMMC2 really is SDHCI-conformant on this chip, from
evidence rather than reputation"* — and three independent
vendor-published facts now point the same way: the binding's title, the
enumeration beside other SDHCI parts, and the 256-byte window.

**The caveat raised in the second finding dissolves, by reading further
in the same document.** The mailbox clock list does not stop at ID 1: it
runs to `0x0000000c: EMMC2`, a **distinct** clock ID from `0x1: EMMC`.
So the mailbox covers *this* controller's base clock specifically, and
the earlier worry — that clock ID 1 might belong to the other
controller — is answered by the source rather than assumed away. Power
device ID `0x00000000` ("SD Card") remains as found.

**Not settled, and still a hardware VERIFY:** what state the firmware
leaves EMMC2 in when the kernel takes over. It loaded `kernel8.img`
through this very controller and it edits the node's DMA ranges at boot.
No document can answer that; only a boot can.

## Gate 0's remaining items

3. How much filesystem is actually needed (§6.5).
4. Read-only versus read-write, with the cost of a write path that can
   corrupt the boot card.

Both are answerable at the desk, and both are inputs to the same ADR.

---

# Gate 0, item 3: how much filesystem — and the simplification that removes most of the risk

## The shape the medium actually demands

`~/Amiga_Floppy/Wb13_1.adf` is **901,120 bytes** — 11 sectors × 2 sides
× 80 cylinders × 512. A whole Amiga DD image is **under a megabyte**,
on a board with gigabytes of RAM that the machine model does not use.

**So the image is read ONCE, in full, into RAM, at the stage's start —
and the card is never touched again while the machine runs.**

That one decision removes most of this release's risk, and it is worth
naming what it removes:

- **No card access inside real time.** The governor paces fields to
  50 Hz and the audio drain runs inside every wait; a card read taking
  an unpredictable millisecond in the middle of a frame would fight
  both. Reading before the machine starts means the filesystem code
  never runs while a deadline exists.
- **No re-entrancy with the audio drain or the mailbox wait hook.**
- **No error path during emulation.** A card that fails, fails at
  start-up, where a clear message can be printed and the stage can
  decline to run — not halfway through a boot.
- **No caching layer, no track-level read-ahead, no block cache.** All
  three are standard in disk emulators and all three become unnecessary.

## What must therefore be implemented, and what must not

Needed, and no more (§6.5):

1. Read LBA 0, parse the MBR partition table, find the FAT partition.
2. Parse its BPB: bytes per sector, sectors per cluster, reserved
   sectors, number of FATs, sectors per FAT, root cluster.
3. Walk the FAT cluster chain — **not** assume the file is contiguous.
   A freshly copied file on an empty card usually is, and relying on
   that is exactly the hidden assumption §7.2 forbids; walking the
   chain is barely more code than not walking it.
4. Read directory entries: the named directory under the root, then its
   files.
5. Read one file's clusters into a buffer.

Not needed, and deliberately absent: writing, allocation, free-cluster
search, directory creation, timestamps, deletion, FAT12/FAT16 unless
the card demands it, and any general VFS.

**One genuine scope question inside item 3: long file names.**
`Wb13_1.adf` fits 8.3 as `WB13_1.ADF`, so the target medium needs
nothing. But `Workbench 1.3.adf` does not, and a directory listing that
silently omits files Francesco can see on his own computer would be a
defect disguised as a limitation. LFN parsing is read-only and modest.
**Recommendation: include it**, and say so in the ADR rather than
discovering it at the first surprise.

# Gate 0, item 4: read-only — and the fidelity point that makes it honest

**Recommendation: this release reads, and does not write.** Booting
Workbench needs no write path, and a FAT write path can corrupt the
very card the machine boots from — the card holding the disk images is
the card holding `kernel8.img`.

But "read-only" must not mean "writes vanish". Workbench *does* write:
icons, preferences, `.info` files. If the guest's writes are accepted
and silently discarded, **the machine lies to the software running on
it**, which is the opposite of what §1.5 preserves.

**The faithful answer already exists in the machine, unused.**
ADR-0055's sense table ships `PA3 WPRO*` at **1** — not
write-protected — on the strength of node01AA: *"A selected drive pulls
this signal low whenever it has a write-protected diskette installed."*

So: **a read-only medium must assert WPRO\*.** The guest then learns,
through the register the real hardware used, that the diskette cannot
be written; Workbench behaves exactly as it did with the write-protect
tab open, which is a state every Amiga user knew. Nothing is
discarded, nothing is faked, and the write path can arrive later
without any behaviour having been invented in the meantime.

**This is R0462's decision to implement, not R0463's** — WPRO* is a
machine-model line, and ADR-0055 D2 is the ratified text that would be
amended. It is recorded here because Gate 0 found it, and it is the
kind of coupling that is lost if it is not written down at the moment
it is noticed.

# The source question, now complete

Three bodies of knowledge are needed and **none of them is in §4.3.1**:

| what | for | candidate source |
|---|---|---|
| the host controller's register block | EMMC2 at `0xFE340000` | **SD Host Controller Simplified Specification** (SD Association) |
| the card's command set and initialisation | CMD0/CMD8/ACMD41/CMD17… | **SD Physical Layer Simplified Specification** (SD Association) |
| the on-card layout | MBR, FAT32, directory entries, LFN | **the FAT specification** — Microsoft's published document |

Two of the three are SD Association documents; the third is a separate
publisher. That is the decision to bring to Francesco, and it is a
§4.3.1 act of the same kind as the 2026-08-25 addition of the
host-platform family.

**What the project does NOT need to admit**, because Gate 0 removed
it: any source for the clock tree or the power rail — the mailbox
covers both through an interface already admitted and already driven.

## Gate 0 is complete except for what only a boot can answer

The one open item is the hardware VERIFY: what state the firmware
leaves EMMC2 in, having loaded `kernel8.img` through it and having
edited its DMA ranges. That belongs to Gate 4, not here.
