# ADR-0059 — The SD storage path: the sources it needs, and a disk image read once and written back in place

- **Status:** **PROPOSED 2026-09-13, revision 3. AWAITING FRANCESCO.**
  Revision 3 answers Gate 2 attempt 1 (blind, Opus; FAIL, five blocking
  findings); `releases/R0463_SD_Storage_Path/docs/gate2_attempt1_disposition.md`
  maps every finding to its repair. Three parts are his alone: **D1**
  (a §4.3.1 act), **D9** (a new HAL boundary, §6.3) and the choice
  inside **D1.5**. The review history moves to the release's
  `docs/adr_history.md` at Gate 5.
- **Date:** 2026-09-13
- **Release:** R0463, milestone **Platform Input** (Roadmap v1.5). Gate 0
  record `releases/R0463_SD_Storage_Path/docs/research_gate0.md`,
  evidence under its `docs/sources/`.
- **Amends:** nothing. `src/machine/` is untouched, and ADR-0055 D2 —
  including its `WPRO*` row — is left exactly as ratified.

## Context

Francesco decided on 2026-09-12 that Amiga disk images reach the machine
from **a directory on the Raspberry Pi 4's SD card**, and that **the
guest's writes must survive a power cycle** — *"la persistenza è un
requisito non negoziabile."* The HAL has no storage of any kind today.

What Gate 0 established, with its evidence class stated each time:

1. **The BCM2711 datasheet documents no SD interface.** Thirteen
   chapters, none of them a mass-media chapter; the SD, eMMC and EMMC2
   names it carries are DREQ-table and interrupt-table rows and GPIO
   alternate functions, and it gives no register map for any SD
   controller (`sources/bcm2711_sd_emmc_absence.txt`,
   `sources/bcm2711_sd_alias_resweep.txt`). *Primary source, searched in
   full.*
2. **No firmware file service is described in any source obtained.**
   Neither the committed mailbox document (which is provably incomplete —
   it lacks `GET_THROTTLED`, which this project's code sends) nor the
   vendor kernel's 118-tag enumeration names one. The firmware's boot-time
   loader (`ramfsfile`, `initramfs`) loads a file but describes no way to
   write it back. *Primary for the mailbox document as far as it goes;
   vendor artifacts otherwise.*
3. **The mailbox does carry the EMMC2 base clock** — clock ID
   `0x0000000c` "EMMC2", distinct from `0x00000001` "EMMC" — with
   `Get clock rate measured` to read it back, and a power device
   `0x00000000` "SD Card" whose relation to this controller is **not**
   shown. *Committed mailbox document.*
4. **The controller is EMMC2**, legacy address `0x7E340000`, a 256-byte
   window, and the vendor classifies it as an SDHCI controller — and **its
   driver applies access rules to it that plain SDHCI does not have**
   (32-bit writes only; back-to-back writes to one register can be lost,
   which the driver's comment describes as a clock-domain-crossing
   problem). The Pi 4 board
   powers the card from its GPIO expander, leaves both supplies on at
   boot, and has no card-detect. *Vendor description artifacts:
   secondary, hypothesis-grade.*
5. **A whole Amiga DD image is 901,120 bytes.**

§4.3.1 governs what may be built on these:

> *"Behavioral assumptions not supported by primary documentation or
> physical hardware trace validation must be explicitly marked as
> hypotheses."*
>
> *"Unvalidated assumptions cannot become architectural dependencies
> until confirmed."*

Two hypotheses therefore run through this ADR and are named where they
are used: **HYP-SD1** (EMMC2's register layout is SDHCI's, with the
vendor-described access constraints) and **HYP-SD2** (the card's MBR
partition-table layout, which no document obtained specifies). The
decisions below are written against them; **neither becomes an
architectural dependency until D8's first boot confirms it.**

## Decisions

### D1 — The sources, and what Francesco is asked to admit

**Nothing below the driver's register access, the card commands or the
on-card layout can be written without D1.** §4.3.1: *"Additional
information sources may be considered only when their reliability is
evaluated."* The evaluation, per item:

**D1.1 — SD Host Controller Simplified Specification** (SD Association).
*For:* EMMC2's register layout. *Reliability:* the SDA defines the
standard; but its authority here is **conditional on HYP-SD1**, which
rests on secondary evidence, and the vendor driver already treats EMMC2
differently from the standard in *how* registers may be written. So the
specification is admitted for register **layout and meaning**; access
width and write spacing are governed by HYP-SD1 until the board confirms
them. *"Simplified"* means an abridged edition: whether it contains
everything this driver needs cannot be known until it is obtained, and if
a needed section is missing the release returns here rather than filling
the gap from a vendor driver.

**D1.2 — SD Physical Layer Simplified Specification** (SD Association).
*For:* the card's command set and initialisation. *Reliability:* the
card's own specification, which every card this board will see claims to
follow. *Failure modes:* the same abridgement; and a real card may
deviate from it — a deviation the first boot would show as a failed
command, which the driver must report rather than retry around.

**D1.3 — Microsoft Extensible Firmware Initiative FAT32 File System
Specification, *FAT: General Overview of On-Disk Format*, Version 1.03,
December 6, 2000** (Microsoft Corporation; legal agreement updated March
30, 2011). Identity, coverage and agreement text:
`sources/microsoft_fat32_spec_identity_and_agreement.txt`.
*For:* the BPB, the FAT, directory entries and long-name entries.
*Reliability:* the format's owner's own specification, and a data-format
document rather than a hardware description — its authority is confined
to what is written on the card. **It does not cover the MBR** (zero
occurrences of "MBR" or "Master Boot Record"); see D1.5.
**Its terms are Francesco's to accept, and the session has already
touched them:** the document is distributed under a Microsoft Agreement
that states *"BY DOWNLOADING, COPYING OR OTHERWISE USING THE
SPECIFICATION, YOU AGREE TO BE BOUND BY THE TERMS OF THIS AGREEMENT."*
It was served from `download.microsoft.com` with no access gate, and
**this session downloaded it on 2026-09-13** while gathering evidence.
That is disclosed here rather than discovered later. The agreement grants
a royalty-free licence to reproduce the specification for creating
compliant products and a covenant not to sue over compliant
implementations, **subject to limitations in its Sections 1(c)–(f)**,
which are reproduced in the evidence file and must be read before
accepting. The document itself is not committed.

**D1.4 — Vendor-published description artifacts** (the Raspberry Pi
Linux device trees, binding schemas, drivers and firmware tag header; the
Raspberry Pi `config.txt` documentation). *For:* addresses, supplies,
access quirks and firmware behaviour **as hypotheses only**.
*Reliability:* maintained by the vendor alongside its own firmware and
exercised by its own kernel on this board — which is why they are worth
reading; but they describe how Linux drives the hardware, they can lag or
lead a hardware revision, and none is a specification. *Terms:* pinned
commits, never a branch; quoted, never copied; never code donors — the
Emu68 and WinUAE/vAmiga terms, now stated for this class explicitly
instead of borrowed. Revision 2 used this class without asking; that was
Gate 2's B-4, and this is its repair.

**D1.5 — The MBR: a choice for Francesco.** No document obtained
specifies the partition table the card's boot partition sits in. The
natural source, the UEFI specification's legacy-MBR section, **returned
HTTP 403 to the session's automated fetch and was not circumvented.**

- **(i) Admit it.** Francesco obtains the UEFI specification in the
  ordinary way and its legacy-MBR section joins D1.
- **(ii) Treat the layout as HYP-SD2, confirmed by observation** — which
  §4.3.1 admits. On the host, the parse is checked against the host
  operating system's own reading of the same card image; on the board,
  D8's SHA-256 equality **cannot pass on a wrong partition parse**, so
  the hypothesis is confirmed or refuted by the first boot.

**Recommendation: (ii).** The table is sixteen bytes of well-known
layout, the confirmation is decisive rather than circumstantial, and (i)
adds a fifth document for no additional certainty. (i) is the more
conservative reading of §4.3.1 and is his to prefer.

**What is deliberately not admitted:** any source for the clock tree or
the power rails. The EMMC2 clock is set through the mailbox (D2); card
power is not switched at all (D2).

**The boundary sentence extends unchanged.** §4.3.1 already makes a
host-platform source authoritative *"for host-platform questions only"*
with *"NO authority over Amiga or MC68000 behavior"*. Every item above
takes exactly that position.

**Licence acceptance for D1.1 and D1.2 is also Francesco's.** The SD
Association's simplified specifications are free but gated by a
click-through agreement; this session has **not** downloaded them, and
nothing proceeds on a copy obtained around that gate.

### D2 — The controller, named once, and what the driver will and will not touch

- **Address.** EMMC2 at ARM physical **`0xFE340000`**. The derivation,
  spelled once in the driver's header: legacy `0x7E340000` from the
  vendor device tree, mapped by the datasheet's §1.2.4 — *"visible to the
  ARM at 0x0_FEnn_nnnn if Low Peripheral mode is enabled"*
  (`releases/R0440_Display_DMA_Line_Copy/docs/sources/bcm2711_1.2.4_legacy_master_addresses.txt`).
  **Low Peripheral mode is in force on this configuration** by validated
  observation — every shipped driver addresses the SoC at
  `PERIPHERAL_BASE 0xFE000000` and has worked on the board — and by the
  vendor documentation that high mode is set *"automatically if a
  suitable DTB is loaded"*, while this project's `config.txt` loads none.
  The window already lies in the MMU's device region
  (`0xFE340000 ≥ MMU_DEVICE_BASE 0xFE000000`, `src/hal/rpi4/mmu.h:47`):
  no translation-table change.
- **Register access (HYP-SD1).** Layout and meaning per D1.1. Access as
  the vendor driver describes it until the board confirms otherwise:
  **32-bit writes only**; BLOCK_SIZE, BLOCK_COUNT and TRANSFER_MODE held
  in shadow and written together with COMMAND, because back-to-back writes
  to one register within two SD clock cycles can be lost; a
  four-clock-period pause after writes while the clock is at or below
  400 kHz; a 200 kHz minimum clock. **3.3 V signalling only** is this
  ADR's own choice, not a vendor description: the board's I/O regulator can
  also supply 1.8 V, and UHS signalling is outside §6.5's scope here.
- **Memory barriers.** Datasheet §1.3's rule applies to switching between
  peripherals: EMMC2 service code is bracketed with `dsb sy` at entry and
  exit, as `am_fb_rpi4.c` and `am_audio_rpi4.c` already do.
- **Clock** through the mailbox, clock ID `0x0000000c`, read back with
  `Get clock rate measured`.
- **Power is not switched.** The board description shows the card
  supplied from GPIO-expander lines with both regulators on at boot, and
  the firmware has just read `kernel8.img` from this card. How mailbox
  power device `0x00000000` relates to those supplies is not shown, so
  the driver **reads its state back as a diagnostic and never sets it**.
  Nothing in the design depends on switching power.
- **No card-detect** (the board has none), **no interrupt** (the driver
  polls). For the record, the two sources agree on the line: GIC SPI 126
  is INTID 158, which is VC peripheral IRQ 62 in the datasheet's SPI
  96–159 range. The number does not enter the driver.
- **Transfer mode: PIO**, through the host controller's buffer data
  register. No ADMA and no DMA, so the image buffer is CPU-only memory and
  needs no cache-coherence treatment. D7.5 measures whether PIO is fast
  enough; it only ever runs at a stop point (D3).
- **The mailbox is not shared concurrently.** Its one message buffer
  belongs to `am_fb_rpi4.c` (every `g_mbox` reference is in that file),
  and `src/hal/rpi4/main.c:570-578` already fixes the rule that no two
  mailbox transactions overlap. The storage driver's queries are added to
  that file as exported functions, exactly as the health and DMA-mask
  queries were, and are called strictly in sequence.

### D3 — The card is touched only while the machine is stopped

**Load.** The whole image is read into RAM **before the machine starts**
— in the Kickstart stage, before the framebuffer and audio devices are
initialised (`src/hal/rpi4/main.c:1721`), so no audio FIFO is live and no
field deadline exists during the read.

**Every later card access happens at a stop point.** A stop point is an
instant at which the machine is paused: no colour clocks advance, the
card is read or written, and the machine resumes. There are exactly two
reasons to stop — **a write-back** (D5) and **a disk swap** — and both
use the same mechanism. During a stop point:

- the audio drain keeps running inside the storage driver's wait loop at
  a bound Gate 1 derives, on the precedent of `am_fb_rpi4.c`'s mailbox
  wait (the hook every 1,024 polls), so the FIFO is fed with the ring's
  remaining contents and then with silence rather than starved into gaps;
- when the machine resumes, **the real-time governor is re-primed**, not
  asked to catch up — Amiga time simply did not pass while it was
  stopped.

**This is a Platform Input convention, C-SW1, and it is recorded as
one:** the reconstructed machine's time stops while the host touches the
card. A real Amiga's time did not stop when a disk was inserted; software
that measures insertion time would see the difference. The convention is
owned, triggered and registered below — it is not presented as machine
behaviour.

**The image buffer.** One static buffer of exactly 901,120 bytes in the
Pi 4 storage driver's `.bss` (no heap, ADR-0016 C10). Today's images have
about 1.52 MiB of `.bss`; the addition leaves `_stack_top` far inside the
`0x10000000` bound `tools/check_rpi4_boot_image.sh:98-99` enforces. Only
DD images are accepted; any other size is refused with a printed message.

### D4 — Exactly this much filesystem, and no more (§6.5)

- **MBR** — read LBA 0 and find the FAT partition (HYP-SD2, D1.5).
- **FAT32 only.** The FAT type is determined by the specification's own
  rule; a FAT12 or FAT16 volume is **refused with a printed message**,
  never half-supported.
- **BPB**, **the cluster chain walked** (never assumed contiguous — §7.2),
  **the named directory read**, **long file names included**, **a file's
  clusters read into the buffer**.
- **Absent, not stubbed:** allocation, free-cluster search, directory
  creation, timestamps, deletion, any VFS.

### D5 — Writes are applied in RAM and written back in place

Persistence is a requirement, so both halves ship together.

1. **In RAM.** The guest's writes are decoded (R0462's MFM decoder) and
   applied to the image held in memory. The card is never written as the
   guest writes.
2. **Written back** at a stop point (D3), to the same file, in place.

**`WPRO*` stays as ADR-0055 D2 ratified it**: a persistent medium is not
write-protected, and the machine does not have to lie to the software
about writes it would otherwise discard. Revision 1's proposal to assert
`WPRO*` is withdrawn, and ADR-0055 is not amended.

**Why the write-back is safe enough to ship now.** A DD image never
changes size, so writing it back needs **no allocation**: the cluster
chain captured at load is overwritten in place. The FAT is never
modified; the directory entry is never modified; nothing outside that
file's own data clusters is written. A defect in this path can damage
that image — it cannot reach `kernel8.img`, whose clusters are not in the
chain.

**Four guards, checked before the first byte:** the target LBAs are the
chain captured at load, compared rather than re-derived; every target LBA
lies outside the reserved sectors, both FATs and the directory region, or
the write-back aborts loudly; the directory entry still reports the size
that was loaded; no write-back begins while a guest write is in flight.

**When.** At a stop point taken once the guest's disk-write activity has
been quiet for an interval Gate 1 derives, with a printed line on
completion so Francesco can see the disk is safe to remove. Bare metal has
no power-off event; Gate 1 also owes what an unplug before that line
costs.

**Residual, disclosed.** Power lost *during* a write-back leaves that one
image part old and part new. The standard cure — temporary file and
rename — needs allocation and a directory write, which is exactly what
keeps `kernel8.img` unreachable, so it is not taken. The mitigation is a
convention: **the directory holds working copies; masters live
elsewhere.**

### D6 — The directory

**`/aminds/disks/`** on the card's FAT boot partition, spelled once; a
missing directory is a printed message, never a silent empty list. A
convention, Francesco's, with a trigger: his asking for another path, or
a card layout on which the boot partition cannot hold it.

### D7 — The VERIFY items (§34.5, Francesco's)

1. **What state the firmware leaves EMMC2 in**, having read `kernel8.img`
   through it and edited its DMA ranges (the vendor device tree says so).
   The item most likely to cost a sitting, so the first boot is built to
   answer it even if everything after it fails (D8).
2. The mailbox read-backs: power device `0x00000000` state, clock
   `0x0000000c` rate and measured rate.
3. **HYP-SD1** — the access constraints, as observed.
4. **HYP-SD2** — the partition parse, confirmed by D8's hash.
5. How long PIO takes to read, and later to write back, 901,120 bytes.

### D8 — Acceptance, pre-declared

**On the host:** a synthetic FAT32 card image with a deliberately
fragmented file, an 8.3 name, a long name and a missing directory; a
FAT16 image that must be refused; the MBR parse compared with the host
operating system's reading of the same image.

**On the board — two boots, and only the pair is the acceptance:**

- **Boot 1 — the read.** The image announces its own name (standing rule).
  **Before touching the controller** it prints EMMC2's registers as found
  and the D7.2 mailbox read-backs, so a boot that fails later has still
  answered D7.1. Then it lists `/aminds/disks/`, reads `Wb13_1.adf`, and
  prints the entry count, byte count, elapsed time and **SHA-256 of the
  loaded bytes**, which must equal the host's hash of the same file.
- **Boot 2 — the persistence.** A known pattern written into a known
  sector of the RAM image, written back at a stop point; **the board is
  power-cycled**; the file is re-read and the pattern found, with the new
  SHA-256 printed for the host to confirm. Only a power cycle proves
  persistence.

### D9 — The HAL storage interface

A **board-agnostic declaration under `src/hal/`** — not
`include/aminds/`, because the machine model must never see it (§14.3):
list a directory; load a whole file into a caller-owned buffer; write a
whole file back in place, same size, no allocation. Two implementations:
the Pi 4 driver under `src/hal/rpi4/`, and a host implementation over a
regular file, which is what lets R0462's drive layer be tested without a
board. It follows the pattern of the display and audio sinks and the
input bridge (ADR-0044, ADR-0046, ADR-0034). **A new HAL boundary, and
therefore Francesco's to ratify (§6.3).**

## Alternatives considered and rejected

- **(A) Embed the image at configure time.** Rejected by Francesco
  (2026-09-12); an intermediate configuration, and not swappable.
- **(B) A runtime firmware file service.** Rejected under §6.4: no source
  obtained describes one — neither the committed mailbox document nor the
  vendor's 118-tag enumeration — and a service described nowhere cannot be
  relied upon, whether or not it exists. The rejection no longer rests on
  either list being complete, because neither is shown to be.
- **(B′) The firmware's boot-time loader (`ramfsfile` / `initramfs`).**
  Rejected on the persistence requirement: its documentation describes
  loading a file into memory and no way to write it back; and on
  swapping, since the file is named in `config.txt`. Whether it even
  applies to a bare-metal `kernel8.img` with no Device Tree is not
  established and does not need to be.
- **(C) The legacy SDHOST controller.** Rejected: the board description
  attaches the card slot to EMMC2 with its supplies, and the mailbox's
  EMMC2 clock ID is specific to it.
- **(D) Lazy, track-by-track reading.** Rejected: card access during a
  run, for nothing at this size.
- **(E) Assuming files are contiguous.** Rejected under §7.2.
- **(F) Persistence later.** Rejected by Francesco.
- **(G) Writing through to the card as the guest writes.** Rejected: card
  access during a run.
- **(H) Temporary file and rename.** Rejected: needs the allocation and
  directory writes that keep `kernel8.img` unreachable.
- **(I) Read-only with `WPRO*` asserted.** Superseded by the persistence
  requirement.
- **(J) Continuing the machine during write-back or swap.** Rejected: it
  would put card access inside a field deadline; C-SW1 is the disclosed
  price of not doing so.
- **(K) Supporting FAT12/FAT16 as well.** Rejected under §6.5 until a
  card needs it.

## Consequences

- The HAL gains its first storage path and its first new boundary since
  the input bridge; `src/machine/` is untouched.
- **HYP-SD1 and HYP-SD2 gate everything built on them.** If the first
  boot refutes either, the release returns to this ADR instead of adapting
  code to an unexplained observation.
- R0462 can build and test its drive layer on the host at once, through
  D9's host implementation; it needs this release only for target
  validation. **Its scope includes an MFM decoder**, which persistence
  requires.
- Disk swapping is reachable through the same stop point, which puts the
  faithful `CHNG*` latch within R0462's reach.

## Register (Gate 5)

| item | class | owner | trigger |
|---|---|---|---|
| **HYP-SD1** — EMMC2 register layout per SDHCI, with the vendor-described access constraints | hypothesis | R0463 | D8 boot 1; any register not behaving as D1.1 and D2 say |
| **HYP-SD2** — the MBR partition-table layout (if D1.5 (ii)) | hypothesis | R0463 | D8 boot 1's hash; any host/board parse disagreement |
| **C-SW1** — the machine's time stops at a stop point (write-back, swap) | Platform Input convention | R0463, with R0462 | software that measures disk insertion or write timing; a pause long enough to be heard or seen |
| **FAT32 only** | convention | R0463 | a card whose boot partition is FAT12/16 |
| **DD images only (901,120 bytes)** | convention | R0462 | Francesco wanting HD or non-standard images |
| **Write-back crash window** — one image part old, part new | residual | R0463 | an image found damaged after an unplug; Francesco wanting crash safety |
| **Write-back quiet interval, and the drain bound during a stop** | owed by Gate 1 | R0463 | Gate 1 |
| **MFM decoder** for guest writes | scope | R0462 | this ADR's ratification |
| **Mailbox power device 0 vs the board's expander supplies** | VERIFY | R0463 | D8 boot 1's read-back |
| **FAT specification agreement, SDA agreements** | licence | Francesco | D1's ratification |
| **`/aminds/disks/`** | convention | Francesco | his asking for another path; a card layout that cannot hold it |

## The decisions this ADR asks for

1. **D1** — may D1.1, D1.2 and D1.3 join §4.3.1's host-platform group,
   and D1.4's vendor-artifact class be admitted as secondary evidence, on
   the terms and evaluations above — **including your acceptance of the
   Microsoft agreement (which this session's download has already
   touched) and the SD Association's**?
2. **D1.5** — the MBR: **(ii)** hypothesis confirmed by observation
   (recommended), or **(i)** admit the UEFI specification's legacy-MBR
   section?
3. **D9** — may the HAL gain the storage boundary described?

Everything else follows from those three and from Gate 0.
