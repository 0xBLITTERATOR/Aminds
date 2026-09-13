# ADR-0059 — The SD storage path: the sources it needs, and a disk image read and written back only while the machine is stopped

- **Status:** **ON HOLD 2026-09-13.** Gate 2 attempt 3 FAILed revision 4
  (`releases/R0463_SD_Storage_Path/docs/gate2_review_attempt3.md`).
  Francesco then ordered the source decisions separated: **D1 is withdrawn
  in favour of ADR-0060, RATIFIED 2026-09-13** (FatFs as the filesystem,
  the SD Association specifications admitted, vendor artifacts as secondary
  evidence); revision 5 is written against those choices. The text below is
  revision 4, unchanged.
- **Previous status:** **PROPOSED 2026-09-13, revision 4. AWAITING FRANCESCO.**
  Revision 4 answers Gate 2 attempt 2 (blind, Opus; FAIL, four blocking
  findings), itself after attempt 1 (FAIL, five). Every finding of both
  is mapped to its repair in
  `releases/R0463_SD_Storage_Path/docs/gate2_attempt1_disposition.md` and
  `gate2_attempt2_disposition.md`. **Four parts are his alone:** the
  route of D1, D1.3's agreement question, the choice in D1.5, and D9's
  boundary. The review history moves to the release's
  `docs/adr_history.md` at Gate 5.
- **Date:** 2026-09-13
- **Release:** R0463, milestone **Platform Input** (Roadmap v1.5). Gate 0
  record `releases/R0463_SD_Storage_Path/docs/research_gate0.md`, evidence
  under its `docs/sources/`.
- **Follows, and does not amend:** **ADR-0008**, whose Decision reserves
  *"`include/aminds/hal/` … as the future home for that interface header
  once a real consumer exists"* — D9 is that consumer and uses that home;
  **ADR-0046 R1** (the audio underrun policy, hold the last sample),
  which D3 relies on as ratified; **ADR-0055 D2**, including its `WPRO*`
  row. **Amends:** nothing, provided D1 takes the route recommended in
  D1.0; the alternative route would amend the Manifest's §4.3.1 list, and
  is named there.

## Context

Francesco decided on 2026-09-12 that Amiga disk images reach the machine
from **a directory on the Raspberry Pi 4's SD card**, and that **the
guest's writes must survive a power cycle** — *"la persistenza è un
requisito non negoziabile."* The HAL has no storage of any kind today.

What Gate 0 established, with the evidence class of each:

1. **The BCM2711 datasheet documents no SD interface** — thirteen
   chapters, none a mass-media chapter; its SD, eMMC and EMMC2 names are
   DREQ-table and interrupt-table rows and GPIO alternate functions
   (`sources/bcm2711_sd_emmc_absence.txt`,
   `sources/bcm2711_sd_alias_resweep.txt`). *Primary, searched in full.*
2. **No firmware file service is described in any source obtained** —
   neither the committed mailbox document (provably incomplete: it lacks
   `GET_THROTTLED`, which this project's code sends) nor the vendor
   kernel's 118-tag enumeration; the boot-time loader (`ramfsfile`,
   `initramfs`) describes loading only. *Primary as far as the mailbox
   document goes; vendor artifacts otherwise.*
3. **The mailbox carries the EMMC2 base clock** (clock ID `0x0000000c`,
   distinct from `0x00000001` EMMC), `Get clock rate measured`, `Get
   firmware revision`, and a power device `0x00000000` "SD Card" whose
   relation to this controller is not shown. *Committed mailbox
   document.*
4. **The vendor describes EMMC2** at legacy `0x7E340000`, a 256-byte
   window, as an SDHCI-class controller whose driver applies access rules
   plain SDHCI does not have; the Pi 4 board powers the card from GPIO
   expander lines (`VDD_SD_IO_SEL` at 4, `SD_PWR_ON` at 6), leaves both
   on at boot, declares `broken-cd`, and marks the controller
   `mmc-ddr-3_3v`. Every vendor file used is byte-identical at one commit,
   `rpi-6.6.y` `bba53a11` (`sources/vendor_corpus_single_commit.txt`).
   *Secondary, hypothesis-grade.*
5. **A whole Amiga DD image is 901,120 bytes.**

§4.3.1 governs what may be built on these:

> *"Behavioral assumptions not supported by primary documentation or
> physical hardware trace validation must be explicitly marked as
> hypotheses."*
>
> *"Unvalidated assumptions cannot become architectural dependencies
> until confirmed."*

**The hypotheses, named once here and at each use:**

| id | hypothesis | confirmed by |
|---|---|---|
| **HYP-SD1** | EMMC2's register **layout and meaning** are SDHCI's (D1.1) | D8 boot 1, for the registers it exercises |
| **HYP-SD2** | the card's MBR partition-table layout (D1.5) | D8 boot 1's hash, for that card; D1.5 (iii)'s check on every card |
| **HYP-SD3** | EMMC2 at legacy `0x7E340000` is the card-slot controller | D8 boot 1's pre-touch dump, then its hash |
| **HYP-SD4** | the card's supplies are on at boot and are not switched through the SoC | D8 boot 1 reading the card at all |
| **HYP-SD5** | the board provides no card-detect | D8 boot 1 not depending on one |

**And one convention, which no boot can confirm:** **CONV-SD1** — the
access workaround (32-bit writes only; BLOCK_SIZE, BLOCK_COUNT and
TRANSFER_MODE shadowed until COMMAND; a four-clock-period pause after
writes at or below 400 kHz; a 200 kHz minimum clock), adopted from one
vendor driver comment. A driver that applies it works whether or not the
defect it avoids exists, so a working boot is an **abstention** on it,
not a confirmation. It is carried as a convention with a trigger
(Register).

None of the five hypotheses becomes an architectural dependency before
D8's first boot confirms it, and the release returns to this ADR if one
is refuted.

## Decisions

### D1 — The sources

#### D1.0 — The route, for Francesco

§4.3.1 offers two routes, and the choice changes what this ADR amends:

- **(R1) Recommended: "additional information sources", reliability
  evaluated.** §4.3.1's own sentence — *"Additional information sources
  may be considered only when their reliability is evaluated"* — admits
  a source without editing the Manifest's normative list. It fits these
  documents, whose authority here is conditional (D1.1) or confined to a
  data format (D1.3). **No amendment.**
- **(R2) Join the normative host-platform list,** as ARM DDI 0487 and the
  BCM2711 datasheet did on 2026-08-25. That is a Manifest text change,
  and this ADR would then amend §4.3.1.

#### D1.1 — SD Host Controller Simplified Specification (SD Association)

*For:* EMMC2's register layout and meaning (HYP-SD1). *Reliability:* the
SDA defines the standard; its authority here is **conditional on
HYP-SD1**, which rests on vendor description, and access width and write
spacing are governed by CONV-SD1, not by this document. *"Simplified"*
means abridged: whether it contains everything this driver needs is
unknown until it is obtained, and a missing section returns the release
here. *Identity:* title and publisher as above; **edition, version and
sha256 are recorded at receipt** — it has not been obtained, because its
download is gated by a click-through agreement whose acceptance is
Francesco's.

#### D1.2 — SD Physical Layer Simplified Specification (SD Association)

*For:* the card's command set and initialisation. *Reliability:* the
card's own specification. *Failure modes:* the same abridgement; and a
card that deviates, which the driver reports as a failed command rather
than retrying around. *Identity:* recorded at receipt, on the same terms
as D1.1.

#### D1.3 — Microsoft's FAT32 File System Specification, and what its agreement actually says

**The document.** *Microsoft Extensible Firmware Initiative FAT32 File
System Specification — FAT: General Overview of On-Disk Format*, Version
1.03, December 6, 2000; agreement updated March 30, 2011; sha256
`b17d66c7…` (`sources/microsoft_fat32_spec_identity_and_agreement.txt`).
It specifies the BPB, the FAT, directory entries and long names; its own
fifteen-section table of contents has no section on partitions, and it
does not specify the MBR.

**What the agreement grants — as written.**

- **1(a)** is a copyright licence *"to reproduce the Specification solely
  for the purposes of creating portions of products which comply with the
  Specification in unmodified form."*
- **1(b)** is a *"covenant not to sue under its Necessary Claims"* —
  patent claims *"which … have an effective filing date on or before
  December 31, 2010"* — for *"portions of products which comply with the
  Specification in unmodified form."*
- **1(e)**, which governs both: *"Each of the license and the covenant not
  to sue described above shall be conditioned on and limited to the sale,
  distribution, or other disposition of such compliant portions of
  products that are usable only by the firmware during the boot process
  and shall not extend to any purpose other than"* purposes tied to
  EFI/UEFI firmware, its emulation, and boot-process installation,
  repair, diagnosis, identification, inventory and manufacture.
- **2(b):** on termination, *"you must destroy all copies of the
  Specification."* **5** regulates export.

**The consequence, stated plainly.** A bare-metal Amiga platform that
reads and writes disk images on a FAT32 partition while it runs is, **on
the face of 1(e)**, outside every purpose the grant lists. Accepting the
agreement would bind the project to its obligations while, on its own
terms, granting it **neither the licence nor the covenant** for Aminds'
purpose. Revision 3 of this ADR said the opposite; that was Gate 2
attempt 2's B-3, and this is its correction.

**What this ADR does not assert:** anything about the patent status of any
FAT or long-name claim, or about what the law requires of this project.
Those are not engineering questions, and the decision may need advice
this session cannot give.

**The session's own act, disclosed again.** This session downloaded the
document on 2026-09-13; its agreement says *"BY DOWNLOADING, COPYING OR
OTHERWISE USING THE SPECIFICATION, YOU AGREE TO BE BOUND BY THE TERMS OF
THIS AGREEMENT."* The download may already count as acceptance under that
sentence. The field-of-use limit of 1(e) is not changed by it. The
document is not committed.

**The options, for Francesco:**

- **(a)** Resolve the agreement question — with whatever advice he judges
  necessary — and use D1.3 as the reference for the on-disk format.
- **(b) Recommended as the engineering path that does not depend on a
  legal determination:** take the FAT32 and long-name layout **at
  hypothesis grade** from the D1.4 vendor class (the kernel's FAT
  filesystem sources, pinned, quoted, never copied — **not yet obtained**),
  confirmed by D8's host tests and by D8 boot 1's hash. This adds a
  hypothesis, **HYP-SD6**, and a Gate 0 item.
- **(c)** Another published specification covering FAT32 and long names,
  if one is identified. None has been obtained. (ECMA-107, which Gate 2
  attempt 2 mentions, is reported there to cover FAT12/16 only; it has not
  been read here.)

#### D1.4 — Vendor-published description artifacts

*For:* addresses, supplies, access quirks, firmware behaviour and — if
D1.3 (b) or D1.5 (iii) is chosen — the on-disk structures, **as
hypotheses only**. *Reliability:* maintained by the vendor beside its own
firmware and exercised by its own kernel on this board; but they describe
how Linux drives the hardware, can lag or lead a hardware revision, and
none is a specification. *Terms:* pinned to one commit (today `bba53a11`,
and the earlier five pins are byte-identical there), quoted, never copied,
never code donors. *Search:* the board file and all ten of its includes
are searched for `emmc2`/`mmc`, with a disposition for each; one include
deeper, `bcm270x-rpi.dtsi`, is recorded as not searched.

#### D1.5 — The MBR: a choice for Francesco

No document obtained specifies the partition table. The options:

- **(i) Admit the UEFI specification's legacy-MBR section.** It returned
  HTTP 403 to the session's automated fetch and was not circumvented.
  It would supply **provenance and generality** — revision 3 understated
  it.
- **(ii) A hypothesis confirmed by observation.** Honest about its limits:
  the constants (entry offset, entry layout, type codes, signature) would
  enter the code with **no documentary source at all**, and the hash
  confirms **one card's** layout, not the accept/refuse rules for the
  next.
- **(iii) Recommended: a hypothesis sourced from the D1.4 class, with a
  check on every card.** The vendor kernel's `msdos_partition.h` gives the
  sixteen-byte entry (eight single-byte fields, then little-endian
  `start_sect` and `nr_sects`) and `msdos.c` places the table at `0x1be`
  with the signature `0x55`, `0xAA` at offset 510. The run-time check: the
  FAT volume's `BPB_HiddSec` — *"Count of hidden sectors preceding the
  partition that contains this FAT volume"* — must equal the chosen
  entry's `start_sect`. A card that passes has two independent structures
  agreeing on where its FAT volume starts; one that fails is refused with
  a message. That turns a one-card observation into a sourced check on
  every card.

**No source is admitted for the clock tree or the power rails**: the
EMMC2 clock is read back through the mailbox (D2), and card power is not
switched (D2).

**The SD Association's documents are not downloaded** by this session;
their click-through acceptance is Francesco's, and nothing proceeds on a
copy obtained around it.

### D2 — The controller, and what the driver will and will not touch

- **Address (HYP-SD3).** ARM physical **`0xFE340000`**, spelled once in
  the driver's header with its derivation: legacy `0x7E340000` from the
  vendor device tree, mapped by the datasheet's §1.2.4 — *"visible to the
  ARM at 0x0_FEnn_nnnn if Low Peripheral mode is enabled"*
  (`releases/R0440_Display_DMA_Line_Copy/docs/sources/bcm2711_1.2.4_legacy_master_addresses.txt`).
  **Low Peripheral mode is in force on this configuration by validated
  observation:** every shipped driver addresses the SoC at
  `PERIPHERAL_BASE 0xFE000000` and has worked on the board. *(Revision 3
  added a second leg from `config.txt` documentation; it is withdrawn —
  that text sits on a page the vendor lists as *"no longer officially
  supported"*, and a `config.txt` that names no `device_tree` does not
  establish that no DTB is loaded.)* The window lies in the MMU's device
  region (`0xFE340000 ≥ MMU_DEVICE_BASE 0xFE000000`, `src/hal/rpi4/mmu.h:47`):
  no translation-table change.
- **Register access:** layout per HYP-SD1; access per CONV-SD1.
- **Memory barriers:** EMMC2 service code bracketed with `dsb sy` per
  datasheet §1.3, as `am_fb_rpi4.c` and `am_audio_rpi4.c` already do.
- **Clock:** the EMMC2 base clock (`0x0000000c`) is **read back, not
  set**, and printed as found. Whether the driver must re-clock a
  controller the firmware left running is part of D7.1's question and is
  decided at Gate 1 from the as-found dump.
- **Power is not switched (HYP-SD4).** Mailbox power device `0x00000000`
  is read back as a diagnostic and never set.
- **No card-detect (HYP-SD5). No interrupt:** the driver polls. For the
  record the two sources agree on the line — GIC SPI 126 is INTID 158,
  VC peripheral IRQ 62 inside the datasheet's SPI 96–159 range (read from
  Figure 7's text layer; non-load-bearing because the driver polls).
- **Signalling: 3.3 V only**, this ADR's choice, consistent with the
  vendor's own `mmc-ddr-3_3v` marking of the controller. A card the
  firmware left in 1.8 V signalling is refused with a printed message
  (D7.2); the driver neither switches voltage nor cycles power.
- **Transfer mode: PIO**, through the host controller's buffer data
  register. No ADMA and no DMA, so every buffer it touches is CPU-only
  memory and needs no cache-coherence treatment.
- **The mailbox is not shared concurrently.** Its one message buffer
  belongs to `am_fb_rpi4.c` (`am_fb_rpi4.c:807`: *"THE ORDERING IS THE
  CALLER'S … g_mbox is this driver's ONE message buffer"*; and
  `src/hal/rpi4/main.c:570-578` for the DMA-mask query). The storage
  driver's queries are exported from that file, as the health and
  DMA-mask queries were, and called strictly in sequence.

### D3 — The card is touched only at a stop point, and the load is one

**The facts of the Kickstart image, first.** The Kickstart stage
(`src/hal/rpi4/main.c:1852`) runs **after** the bring-up stages, which
no preprocessor guard removes from that image: the R0436 stage has
initialised the framebuffer (`:1322`), the R0438 stage has initialised
audio and **installed the audio drain as the mailbox and UART wait hooks**
(`:1529`, `:1533`), which stay installed for every later stage, and the
R0447 LISTEN (`:1721`) and R0459 MUSIC (`:1800`, unless
`AMINDS_NO_MUSIC`) stages have run paced audio. The Kickstart stage then
re-initialises both devices (`:1864`). **Revision 3 said the load could
run before any device existed; on this code that is false**, and this
revision does not claim it.

**Every card access is a stop point — the load included.** A stop point is
an interval in which no colour clocks advance and the card is read or
written, under one discipline:

- **The audio device holds, as ratified.** The DMA engine *"holds the
  last delivered pair when it outruns the producer (ADR-0046 R1, by
  construction)"* (`am_audio_rpi4.c:22-27`). A stop therefore holds the
  last sample; it does not play silence. No new convention is introduced.
- **The wait hooks keep running, on the precedents that actually have
  them.** While the storage driver waits for a controller status bit it
  calls the installed hook on **every poll**, as `mbox_call` does
  (`am_fb_rpi4.c:168-199`). While it moves blocks of data it calls the
  hook **every N blocks**, as `fb_clean_lines` does every 1,024 cache
  lines (`am_fb_rpi4.c:141`, `:148-166`). Gate 1 derives N from ADR-0046
  D5's wait rule. *(Revision 3 attributed the 1,024 cadence to the mailbox
  wait; it belongs to the cache clean.)*
- **Resume re-primes, it does not catch up.** On resume the stage runs
  the same re-prime its own start runs (`ks_on_start`: `gov_prime()` and
  `am_audio_rpi4_reset_counters()`), so the governor re-anchors instead
  of racing to recover lost wall time. The elastic resampler would
  otherwise meet a drained ring and clamp at its ±2 % limit
  (`am_audio_rpi4.c:780-792`); **Gate 1 owes the ring's resume** —
  re-prime to target fill, or a bounded slew — and how a stop inside the
  Kickstart stage's ADR-0056 D8 window is treated (the window restarts at
  resume, or the stop is excluded from it).

**Where the load happens.** Inside the Kickstart stage, before its device
re-initialisation at `:1864`, as a stop point under the discipline above.
One mechanism serves the load, the write-back and — when R0462 provides
it — the swap.

**This is a Platform Input convention, C-SW1, and its reasons are these:**

- **The guest cannot observe a stop.** Its time base is emulated colour
  clocks, and the RTC and auto-config windows *"read as $0000 and ignore
  writes"* (`include/aminds/am_memory.h:18-21`). So C-SW1 is a platform
  presentation choice, not machine behaviour.
- **The departure it really makes** is from Francesco's 2026-09-04 ruling
  that holding real Amiga speed is a fidelity requirement: during a stop
  the host shows a held frame and a held sample for as long as the card
  takes. It is disclosed as that, and bounded (Register).

### D4 — Exactly this much filesystem, and no more (§6.5)

- **MBR** per D1.5.
- **FAT32 only**, the type determined by the on-disk format's own rule; a
  FAT12 or FAT16 volume is refused with a printed message.
- **BPB; the cluster chain walked** (never assumed contiguous — §7.2);
  **the named directory read; long file names; a file's clusters read**
  into the buffer the stage supplies (D9).
- **Absent, not stubbed:** allocation, free-cluster search, directory
  creation, timestamps, deletion, any VFS.

### D5 — Writes are applied to the medium and written back in place

Persistence is a requirement, so both halves ship.

1. **In the medium.** The guest's writes are decoded (R0462) and applied
   to the medium's bytes (D9). The card is never written as the guest
   writes.
2. **Written back** at a stop point, to the same file, in place.

**`WPRO*` stays as ADR-0055 D2 ratified it**: a persistent medium is not
write-protected.

**Why in-place write-back is the safe shape.** A DD image never changes
size, so the write-back needs **no allocation**: the chain captured at
load is overwritten. The FAT is never modified; the directory entry is
never modified.

**The guards, restated for FAT32**, all checked before the first byte:

1. every target cluster is a member of the chain **captured at load**,
   compared rather than re-derived;
2. every cluster number lies inside the volume's valid data-cluster range;
3. every target LBA lies at or above the first data sector and inside the
   partition's bounds;
4. the directory entry still reports the size that was loaded;
5. no write-back begins while a guest write is in flight.

*(Revision 3's guard "outside … the directory region" had no referent on
FAT32: on such a volume *"RootDirSectors is always 0"*, and *"the root
directory can be of variable size and is a cluster chain, just like any
other directory is."*)*

**What the guards do and do not buy.** A defect confined to this path can
damage that image. The claim that it **cannot reach `kernel8.img`** holds
only if the cluster-to-LBA mapping is correct — which is exactly what D8's
host tests and boot-1 hash establish — and is stated with that condition.

**When.** At a stop point taken once the medium reports its writes quiet
(R0462's signal, below) for an interval Gate 1 derives, with a printed
line on completion. Bare metal has no power-off event: **changes are lost
if the board is unplugged before that line** (Register).

**The crash window.** Power lost during a write-back leaves that image part
old and part new. Temporary-file-and-rename would need allocation and a
directory write, so it is not taken. The mitigation is a convention:
**the directory holds working copies; masters live elsewhere.**

### D6 — The directory

**`/aminds/disks/`** on the card's FAT boot partition, spelled once; a
missing directory is a printed message.

### D7 — VERIFY items (§34.5, Francesco's)

1. **The state the firmware leaves EMMC2 in** — answered by boot 1's
   pre-touch register dump even if everything after it fails.
2. **The signalling voltage as found**, before the first card command: the
   host controller's 1.8 V signalling enable per D1.1 once obtained. The
   expander's `VDD_SD_IO_SEL` line is read only if its mailbox numbering
   is sourced; otherwise it is omitted rather than guessed. A card left in
   1.8 V signalling is refused with a declared message.
3. **The firmware revision**, printed at boot 1 through the mailbox's
   `Get firmware revision`, so the vendor artifacts' commit can be related
   to the firmware actually on the card.
4. The mailbox read-backs: power device `0x00000000` state, clock
   `0x0000000c` rate and measured rate.
5. HYP-SD1–SD5, as stated in their table.
6. **The duration of a stop** — the load, and a write-back of 901,120
   bytes — against a bound Gate 1 pre-declares before boot 2.

### D8 — Acceptance, pre-declared

**On the host — the read path:** a synthetic FAT32 card image with a
fragmented file, an 8.3 name, a long name and a missing directory; a FAT16
image that must be refused; a card whose `BPB_HiddSec` disagrees with its
MBR entry, which must be refused (if D1.5 (iii)).

**On the host — the write path**, the highest-consequence code in the
release:

- a write-back over a **fragmented** chain;
- **every sector outside the chain byte-identical** before and after,
  across the whole synthetic card image, a `kernel8.img`-sized file
  included;
- every guard's abort path exercised, including a directory-entry size
  mismatch and an out-of-chain LBA;
- no write-back while a guest write is in flight.

**On the board — two boots, and only the pair is the acceptance:**

- **Boot 1.** The image announces its own name. **Before touching the
  controller** it prints the firmware revision, EMMC2's registers as
  found, the signalling state and the mailbox read-backs. Then it lists
  `/aminds/disks/`, loads `Wb13_1.adf`, and prints the entry count, byte
  count, the stop's duration and the **SHA-256 of the loaded bytes**, which
  must equal the host's hash of the same file.
- **Boot 2.** A known pattern written into a known sector of the medium,
  written back at a stop point; **the board is power-cycled**; the file is
  re-read and the pattern found, with the new SHA-256 printed for the host
  to confirm.

### D9 — The HAL storage interface

**Where it lives.** `include/aminds/hal/am_storage.h` — the directory
**ADR-0008 reserved** for exactly this, *"once a real consumer exists"*.
The implementations are `src/hal/rpi4/` for the board and a host
implementation over a regular file.

**Who may see it.** The HAL stage code only. `src/machine/` never includes
anything under `aminds/hal/`, and that is **enforced by a repository
check** in the style of `tests/check_pmu_confinement.sh`, written at Gate
3, not left to directory naming. *(The display and audio sinks and the
input bridge live in `include/aminds/` because the machine calls them;
storage is not a machine-to-platform boundary, which is why it uses the
reserved HAL directory instead. Revision 3 claimed to follow their
pattern while rejecting their placement; this is the corrected
statement.)*

**What it does.** List a directory; load a whole file **into a buffer the
caller supplies**; write a whole same-size file back **from a buffer the
caller supplies**, in place, with D5's guards. It owns no image bytes. Its
only private storage is a sector-sized working buffer for the partition
table, the BPB, FAT sectors and directory entries.

**Who owns the image's 901,120 bytes: the medium.** They are the
diskette's contents, which the machine mutates; the medium is defined by
R0462. The stage code passes the medium's buffer to D9 for the load and
the write-back. Whether R0462 keeps those bytes inside the machine
structure or as platform-supplied memory the machine points to is R0462's
decision — under ADR-0016 C10's size assertions on `am_machine_t`, which
it must respect.

**What the host implementation serves.** The HAL-side integration tests:
the FAT layer, the write-back guards, the stop point. **Not** R0462's drive
layer, which is machine code and tests against a harness-supplied image
buffer. *(Revision 3 said the opposite.)*

**A new HAL boundary, and therefore Francesco's to ratify (§6.3).**

### D10 — What R0463 depends on other releases for

Stated as dependencies, not as scope this ADR assigns:

- **From R0462:** the medium's storage (D9); a **writes-quiet** query the
  write-back waits on; an **eject/insert** interface for a swap; the
  decoder of the guest's written MFM.
- **From a Platform Input input release (not yet opened):** the user's
  command path for a swap. **R0463 implements the stop point and the
  write-back, and does not implement swap.**

## Alternatives considered and rejected

- **(A) Embed the image at configure time.** Rejected by Francesco
  (2026-09-12).
- **(B) A runtime firmware file service.** Rejected under §6.4: no source
  obtained describes one.
- **(B′) The firmware's boot-time loader (`ramfsfile` / `initramfs`).**
  Rejected on persistence — its documentation describes loading only — and
  on swapping.
- **(C) The legacy SDHOST controller.** Rejected: the board description
  attaches the card to EMMC2; the mailbox's EMMC2 clock is specific to it;
  the `&sdhci` controller is described as *"used to control the SDIO for
  wireless"*.
- **(D) Lazy, track-by-track reading; (G) writing through as the guest
  writes; (J) continuing the machine during card access.** Rejected: card
  access inside a field deadline.
- **(E) Assuming contiguous files.** Rejected under §7.2.
- **(F) Persistence later.** Rejected by Francesco.
- **(H) Temporary file and rename.** Rejected: allocation and a directory
  write.
- **(I) Read-only with `WPRO*` asserted.** Superseded by persistence.
- **(K) FAT12/FAT16.** Rejected under §6.5 until a card needs it.
- **(L) Loading before any device exists** (before the R0436 stage).
  Rejected: it would create a second card-access discipline beside the
  stop point for no gain, since the write-back needs the stop point with
  live hooks anyway.
- **(M) Placing D9 under `src/hal/` or `include/aminds/`.** Rejected: the
  first departs from ADR-0008's reservation, the second is where the
  machine's own boundaries live.

## Consequences

- The HAL gains its first storage path and its first header under
  `include/aminds/hal/`; `src/machine/` is untouched by this release.
- HYP-SD1–SD5 gate everything built on them; a refutation returns the
  release here.
- R0462 builds and tests its drive layer on the host independently, and
  owes the four D10 interfaces before integration.

## Register

Owners that survive this release's freeze are **the Platform Input
milestone**; the rows move into `PLATFORM_INPUT_MILESTONE_STATE.md`'s live
register at Gate 5.

| item | class | owner | trigger |
|---|---|---|---|
| HYP-SD1 (layout) | hypothesis | Platform Input | D8 boot 1; any register not behaving as D1.1 says |
| **CONV-SD1** (access workaround) | convention | Platform Input | D1.1 or a board observation contradicting it; a measured cost that makes testing it worthwhile |
| HYP-SD2 (MBR) | hypothesis | Platform Input | D8 boot 1's hash; a `BPB_HiddSec` mismatch on any card |
| HYP-SD3 / SD4 / SD5 | hypotheses | Platform Input | D8 boot 1's pre-touch dump and hash |
| HYP-SD6 (FAT32 layout, if D1.3 (b)) | hypothesis | Platform Input | D8 host tests and boot 1's hash |
| **C-SW1** — machine time stops at a stop point | Platform Input convention | Platform Input | (a) D7.6's measured stop exceeds Gate 1's pre-declared bound; (b) an RTC model or any host-wall-clock coupling enters the machine; (c) keyboard or mouse ingest runs inside the Kickstart loop — today it runs only in its own stage (`main.c:1103-1116`), and once it does, input during a stop must be buffered or its loss declared |
| FAT32 only | convention | Platform Input | a card whose boot partition is FAT12/16 |
| DD images only | convention | Platform Input | Francesco wanting HD or non-standard images |
| 3.3 V signalling only | convention | Platform Input | a card or board requiring 1.8 V |
| PIO only | convention | Platform Input | D7.6's stop duration exceeding its bound |
| Polled, no interrupt | convention | Platform Input | a need for card access outside a stop point |
| Changes lost if unplugged before the write-back line | residual | Platform Input | an image found stale after an unplug |
| Write-back crash window | residual | Platform Input | an image found damaged after an unplug; Francesco wanting crash safety |
| "Masters live elsewhere" | convention (Francesco's) | Francesco | his decision |
| D1.4 terms (pinned, quoted, never copied) | source policy | Platform Input | any vendor file used at a second commit |
| D7.1, D7.2, D7.6 | VERIFY | Platform Input | D8 boot 1 and boot 2 |
| Stop drain N, write-back quiet interval, stop bound, ring resume, D8 window across a stop | owed by Gate 1 | R0463 | Gate 1 |
| D1.3 agreement question | decision | Francesco | D1 ratification |
| `/aminds/disks/` | convention | Francesco | his asking for another path; a card layout that cannot hold it |

**Pointer, not a row:** the guest-write MFM decoder is already R0462's
scope; D10 records the dependency.

## The decisions this ADR asks for

1. **D1.0** — the route: **(R1)** additional information sources with
   evaluated reliability (recommended, no Manifest amendment), or **(R2)**
   joining the normative list?
2. **D1.1–D1.2** — may the SD Association's two simplified specifications
   be admitted on that route, with their click-through acceptance yours?
3. **D1.3** — the FAT32 format's source: **(a)** resolve the Microsoft
   agreement question and use it, **(b)** vendor-class hypothesis confirmed
   by D8 (recommended as not depending on a legal determination), or
   **(c)** another specification if one is found?
4. **D1.4** — admit the vendor-artifact class as secondary evidence on the
   stated terms?
5. **D1.5** — the MBR: **(iii)** vendor-class hypothesis with the
   `BPB_HiddSec` check (recommended), **(i)** UEFI, or **(ii)**
   observation only?
6. **D9** — the HAL storage boundary at `include/aminds/hal/am_storage.h`,
   as ADR-0008 reserved it, with the confinement check?
