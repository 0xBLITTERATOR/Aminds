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
