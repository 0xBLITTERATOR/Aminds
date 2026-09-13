# ADR-0059 — The SD storage path: a disk image loaded and written back only while the machine is stopped

- **Status:** **PROPOSED 2026-09-13, revision 5. AWAITING GATE 2
  (attempt 4), then FRANCESCO.**
  - Revisions 1–4 failed Gate 2 three times. Every attempt-3 finding is
    mapped to its repair in
    `releases/R0463_SD_Storage_Path/docs/gate2_attempt3_disposition.md`.
  - The review history moves to the release's `docs/adr_history.md` at
    Gate 5.
- **Date:** 2026-09-13
- **Release:** R0463, milestone **Platform Input** (Roadmap v1.5).
  - Gate 0 record: `releases/R0463_SD_Storage_Path/docs/research_gate0.md`.
  - Evidence: under that record's `docs/sources/`.
- **Sources and the filesystem:** decided by **ADR-0060** (ratified
  2026-09-13), which this ADR follows and does not repeat:
  - the SD Association specifications (S1);
  - FatFs R0.16 with patch 2 and its terms (S2, S3);
  - vendor artifacts as secondary evidence (S4);
  - the partition table (S5).

  Revision 4's D1 is withdrawn.
- **Follows, and does not amend:**
  - **ADR-0046 R1**, the audio underrun policy: hold the last sample.
  - **ADR-0055 D2**, including its `WPRO*` row.
  - **ADR-0056**: no stop falls inside its D8 window (D3).
- **Amends:** nothing.

## Context

Francesco decided on 2026-09-12 that Amiga disk images reach the machine
from **a directory on the Raspberry Pi 4's SD card**, and that **the
guest's writes must survive a power cycle**: *"la persistenza è un
requisito non negoziabile."* The HAL has no storage of any kind today.

What Gate 0 established, with the evidence class of each:

1. **The BCM2711 datasheet documents no SD interface.**
   - It has thirteen chapters, none of them on mass media.
   - Its SD, eMMC and EMMC2 names appear only as DREQ-table and
     interrupt-table rows and as GPIO alternate functions
     (`sources/bcm2711_sd_emmc_absence.txt`,
     `sources/bcm2711_sd_alias_resweep.txt`).
   - *Primary, searched in full.*
2. **No firmware file service is described in any source obtained.**
   - Not in the committed mailbox document, which is provably incomplete:
     it lacks `GET_THROTTLED`, a tag this project's code sends.
   - Not in the vendor kernel's 118-tag enumeration.
   - The boot-time loader (`ramfsfile`, `initramfs`) is described as
     loading only.
   - *Primary as far as the mailbox document goes; vendor artifacts
     otherwise.*
3. **The mailbox carries the EMMC2 base clock** and related queries.
   - The clock ID is `0x0000000c`, distinct from `0x00000001` (EMMC).
   - It also carries `Get clock rate measured` and `Get firmware revision`.
   - Power device `0x00000000` is labelled "SD Card"; its relation to this
     controller is not shown.
   - *Committed mailbox document.*
4. **The vendor describes EMMC2.** *Secondary, hypothesis-grade (ADR-0060
   S4).*
   - It sits at legacy `0x7E340000` in a 256-byte window, and is an
     SDHCI-class controller whose driver applies access rules plain SDHCI
     does not have.
   - The Pi 4 board declares, for `&emmc2`, `vqmmc-supply =
     <&sd_io_1v8_reg>`, `vmmc-supply = <&sd_vcc_reg>` and `broken-cd`
     (`bcm2711-rpi-4-b.dts:189-192`).
   - `sd_io_1v8_reg` is a `regulator-gpio` from 1.8 to 3.3 V on `expgpio 4`,
     marked `regulator-boot-on` and `regulator-always-on`, with `states =
     <1800000 0x1>, <3300000 0x0>` (`:24-36`). That is a **switchable
     signalling supply**: the line high selects 1.8 V.
   - `bcm2711-rpi-ds.dtsi:353-355` adds `mmc-ddr-3_3v` to `&emmc2`. The
     property's binding definition is not in the record, and nothing here
     rests on it.
   - The legacy SDHOST controller is disabled on this board
     (`bcm2711-rpi-4-b.dts:416-418`).
   - Every vendor file used is byte-identical at one commit, `rpi-6.6.y`
     `bba53a117a4a5c29da892962332ff1605990e17a`
     (`sources/vendor_corpus_single_commit.txt`,
     `sources/vendor_sdhost_and_bcm270x_rpi.txt`).
5. **A whole Amiga DD image is 901,120 bytes.**

§4.3.1 governs what may be built on these:

> *"Behavioral assumptions not supported by primary documentation or
> physical hardware trace validation must be explicitly marked as
> hypotheses."*
>
> *"Unvalidated assumptions cannot become architectural dependencies
> until confirmed."*

**Hypotheses** (named once here and at each use):

| id | hypothesis | confirmed by |
|---|---|---|
| **HYP-SD1** | EMMC2's register **layout and meaning** are SDHCI's (ADR-0060 S1) | D8 boot 1, for the registers it exercises |
| **HYP-SD2** | FatFs's volume discovery (ADR-0060 S2, point 4) finds the card's FAT32 boot partition | D8 boot 1's hash |
| **HYP-SD3** | EMMC2 at legacy `0x7E340000` is the card-slot controller | D8 boot 1's pre-touch dump, then its hash |
| **HYP-SD4** | the card's supplies are on when the ARM starts | D8 boot 1 reading the card at all |

**Conventions** (no boot can confirm these, because a driver that follows
them works whether or not their premise holds):

| id | convention | why it is a convention |
|---|---|---|
| **CONV-SD1** | The access workaround, adopted from one vendor driver comment: 32-bit writes only; BLOCK_SIZE, BLOCK_COUNT and TRANSFER_MODE shadowed until COMMAND; a four-clock-period pause after writes at or below 400 kHz; a 200 kHz minimum clock. | A working boot abstains on the defect it avoids. |
| **CONV-SD2** | The driver uses no card-detect. | The vendor declares `broken-cd`; not depending on a signal confirms nothing about it. |
| **CONV-SD3** | The driver never switches card power or signalling voltage. | Supplies left on are all it needs. |

None of the hypotheses becomes an architectural dependency before D8's
first boot confirms it. If one is refuted, the release returns to this ADR.

## Decisions

### D1 — Sources

ADR-0060 decides them. **R0463's Gate 1 cannot begin until the two SD
Association specifications are received and pinned** (ADR-0060 S1), and
receiving them is Francesco's act.

### D2 — The controller, and what the driver will and will not touch

**Address (HYP-SD3).**
- ARM physical **`0xFE340000`**, spelled once in the driver's header with
  its derivation.
- The derivation: legacy `0x7E340000`, mapped by the datasheet's §1.2.4,
  *"visible to the ARM at 0x0_FEnn_nnnn if Low Peripheral mode is
  enabled"*
  (`releases/R0440_Display_DMA_Line_Copy/docs/sources/bcm2711_1.2.4_legacy_master_addresses.txt`).
- **Low Peripheral mode is in force by validated observation:** every
  shipped driver addresses the SoC at `PERIPHERAL_BASE 0xFE000000` and works
  on the board.
- The window lies in the MMU's device region (`0xFE340000 ≥
  MMU_DEVICE_BASE 0xFE000000`, `src/hal/rpi4/mmu.h:47`), so no
  translation-table change is needed.

**Register access.** The layout follows HYP-SD1; access follows CONV-SD1.

**Memory barriers.** EMMC2 service code is bracketed with `dsb sy` per
datasheet §1.3, as `am_fb_rpi4.c` and `am_audio_rpi4.c` already do.

**Clock.** The EMMC2 base clock (`0x0000000c`) is **read back, not set**,
and printed as found. Whether to re-clock is Gate 1's decision, taken from
boot 1's as-found dump (D7.1).

**Power.**
- Mailbox power device `0x00000000` is read back as a diagnostic and never
  set (CONV-SD3).
- The expander lines are not driven.

**No card-detect (CONV-SD2) and no interrupt.** The driver polls.

**Signalling: 3.3 V only**, this ADR's own choice.
- Context item 4 shows that the board can switch the signalling supply to
  1.8 V. The driver does not.
- A card found in 1.8 V signalling is refused with a printed message
  (D7.2).
- The expander line's mailbox numbering is unsourced, so it is not read.

**Transfer mode: PIO**, through the host controller's buffer data
register. There is no ADMA and no DMA, so every buffer the driver touches
is CPU-only memory and needs no cache-coherence treatment.

**The mailbox is not shared concurrently.**
- Its one message buffer belongs to `am_fb_rpi4.c` (`am_fb_rpi4.c:807`:
  *"THE ORDERING IS THE CALLER'S"*).
- The storage driver's mailbox queries are exported from that file, as the
  health and DMA-mask queries are, and called strictly in sequence.

### D3 — The card is touched only at a stop point

**A stop point** is an interval in which no colour clocks advance and the
card is read or written. It follows three rules.

**1. The audio device holds, as ratified.**
- The DMA engine holds *"the last delivered pair when it outruns the
  producer (ADR-0046 R1, by construction)"*, per the file's header comment
  (`am_audio_rpi4.c:25-26`). A stop holds the last sample; it does not play
  silence.

**2. The wait hooks keep running.**
- The storage driver gets **its own wait-hook setter**, as
  `am_fb_rpi4_set_wait_hook` (`am_fb_rpi4.c:118`) and `uart0_set_wait_hook`
  (`uart0.c:100`) have. The Kickstart image installs the audio drain
  through it beside `main.c:1529` and `:1533`.
- **Status polls.** The driver calls the hook on every poll of a status
  wait, as `mbox_call` does (`am_fb_rpi4.c:168-199`).
- **Data transfer.** It calls the hook every N blocks, as `fb_clean_lines`
  does every 1,024 cache lines (`am_fb_rpi4.c:148-166`).
- **How N is bounded.** The interval between hook calls is held under the
  stricter of the two ratified rules:
  - ADR-0046 D5, as amended by ADR-0056, keeps the polled fallback's
    conservative ≈ 577 µs;
  - ADR-0056 D3 protects 27.7 ms of wall time on the DMA path.
- N is set at Gate 1 from the measured time per block, and verified at
  D7.6.
- **Enforcement.** `tools/check_rpi4_boot_image.sh`'s DMA-path clause
  (`:170-199`) is extended so that the audio path's files make no storage
  call. Otherwise the drain could recurse into the driver it runs inside.

**3. Where the stops are**, and why neither touches ADR-0056 D8.

- **The load stop.**
  - It runs inside the stage's `on_start` callback, `ks_on_start`
    (`main.c:945`), **before** `gov_prime()`.
  - `guest_run_kickstart` calls `on_start` (`guest.c:818`) only after
    `am_machine_init` (`:768`), the ROM load (`:776`) and `am_machine_reset`
    (`:778`). Between the reset and `on_start` it only prints, samples the
    LED and attaches the sinks (`:783-817`).
  - So the loaded bytes are not passed through the machine's init or reset.
    The first instruction steps after the load, with the medium already
    holding them (R0462's insert, D10).
  - Because the load precedes the prime, the governor and the ADR-0056 D8
    counters start after it, exactly as they do today. **No resume and no
    re-prime is needed.**
- **The write-back stop.**
  - It runs from the stage's `on_status` callback (`guest.c:904`), and
    **only after the t = 60 s status**, which ADR-0056 A2.2(1) declares as
    the Kickstart stage's D8 run end.
  - The D8 window **[prime, t = 60 s]** therefore never contains a stop. A
    guest write before t = 60 s stays in the medium until the first
    eligible status.
  - On resume, the stage calls **`gov_prime()` only**
    (`main.c:816-821`). That re-anchors the governor instead of racing to
    recover lost wall time. As a side effect it also resets
    `g_fb.back_parity` (`:820`; ADR-0052 A1.1).
  - The D8 counters, the resampler window, `d8.valid`, the PWM flags and
    `g_gapo_armed` are **not** reset. Resume does not run `ks_on_start`.
- **What Gate 1 owes about resume:**
  - how the ring recovers after a stop: the elastic controller clamps at
    ±2 % (`am_audio_rpi4.c:780`), so either a re-prime to target fill or a
    bounded slew, measured;
  - how the next 5 s status ratio is read. The status comment describes a
    window *"whose governor catches it up"* (`guest.c:912`), which a
    re-primed stop does not do. The write-back prints its own line with the
    stop's duration, and the status window that contains it is read as
    containing a stop.

**C-SW1 is a Platform Input convention**, for these reasons:
- **The guest cannot observe a stop.** Its time base is emulated colour
  clocks, and the real-time-clock window is an absent-device placeholder
  (`am_memory.c:134`) that reads `$0000` and ignores writes (`:113`).
- **What it departs from** is Francesco's ruling of 2026-09-04 that holding
  real Amiga speed is a fidelity requirement. During a stop the host shows
  a held frame and a held sample for as long as the card takes. It is
  disclosed as that departure, and bounded (D7.6, Register).

### D4 — The filesystem is FatFs, used this narrowly

- **FatFs as ADR-0060 S2 and S3 fix it.** Aminds writes no FAT code.
- **FAT32 only.**
  - After mounting, a volume that FatFs reports as anything other than
    FAT32 is refused with a printed message.
  - exFAT is compiled out (`FF_FS_EXFAT 0`).
  - A sector size other than 512 is refused by FatFs itself
    (`ff.c:3592`, pinned).
- **Calls used:**
  - mount;
  - open, read and close a directory;
  - `f_open` with `FA_READ`, or with `FA_OPEN_EXISTING | FA_WRITE`;
  - `f_read`, `f_write`, `f_lseek` (never past the file's size);
  - `f_sync`, `f_close`.

  Fast-seek link-map creation (`FF_USE_FASTSEEK 1`) is used for D5's guard.
  The obligations of ADR-0060 S3.7 apply. A repository check restricts the
  `f_*` symbols to this list.
- **Absent, not stubbed:** allocation, file creation, truncation,
  directory writes, formatting, labels, any VFS.

### D5 — Writes go to the medium, and are written back in place

Persistence is a requirement, so both halves ship.

1. **In the medium.** The guest's writes are decoded (R0462) and applied to
   the medium's bytes (D9). The card is never written while the guest
   writes.
2. **Written back** at a stop point (D3), to the same file, in place, with
   `f_write` over the whole 901,120 bytes, then `f_sync`.

**`WPRO*` stays as ADR-0055 D2 ratified it**: a persistent medium is not
write-protected.

**What FatFs does on that write** (ADR-0060 S2, points 2–3):
- On a consistent volume it allocates nothing.
- It rewrites the file's data sectors and its directory entry's sector: the
  archive bit, the same start cluster and size, `DIR_LstAccDate` zeroed,
  and `DIR_ModTime` set to the constant `FF_FS_NORTC` date.
- Nothing else is written. FSInfo is written only when allocation changes.

**The guards.** Every one of them is checked before the first byte is
written.

1. **The seam whitelist.** `disk_write` accepts only:
   - the data sectors recorded from the LBAs FatFs read through
     `disk_read` while loading this file;
   - the one directory-entry sector.

   Any other LBA (the FAT, FSInfo, a boot sector, another file) is refused,
   the write-back is abandoned, and a message is printed.
   - **Independent of FatFs's write path, not of its cluster-to-sector
     mapping**, because the whitelist is filled from what FatFs read.
   - That mapping is confirmed by D8's host tests against independently
     built images, and by boot 1's hash.
2. **The same file on the same volume.** Just before the write-back, the
   driver:
   - re-mounts;
   - re-opens the file by name;
   - checks that its size is still 901,120;
   - builds a fresh link map from the current FAT (`f_lseek` with
     `CREATE_LINKMAP`, `ff.c:4587`, pinned);
   - compares that map with the one built at load.

   Any difference refuses the write-back. That covers a card swapped for
   another, or a FAT changed since the load. **Unobserved removal cannot be
   detected without card-detect** (CONV-SD2). A card with an identical
   layout passes, and writing to it lands on the same file.
3. **Chain sanity is FatFs's, and it is tested.**
   - FatFs masks FAT32 entries to 28 bits (`ff.c`, `get_fat`) and treats an
     out-of-range cluster as an internal error, which aborts the read or
     write.
   - D8 tests against a cyclic chain, a bad-cluster mark and a chain
     shorter than the file's size, each of which must be refused **before**
     any write.
4. **No write-back while a guest write is in flight** (R0462's writes-quiet
   query).

**When.**
- At the first eligible status (D3) once the medium has reported its
  writes quiet for an interval Gate 1 derives.
- A printed line reports completion and the stop's duration.
- Bare metal has no power-off event, so **changes are lost if the board is
  unplugged before that line** (Register).

**The crash window.**
- Power lost during a write-back leaves that image partly old and partly
  new.
- Temporary-file-and-rename would need allocation and directory writes, so
  it is not used.
- The mitigation is a convention: **the directory holds working copies,
  and masters live elsewhere.**

**The directory date.**
- The Pi 4 has no real-time clock, so any date would be invented.
- `FF_FS_NORTC`'s constant is kept. After the first write-back, the file's
  size and date never change again.
- A tool that copies by size and date would therefore miss later guest
  changes (Register).

### D6 — The directory

**`/aminds/disks/`** on the card's FAT boot partition, spelled once. A
missing directory produces a printed message.

### D7 — VERIFY items (§34.5, Francesco's)

1. **The state the firmware leaves EMMC2 in.** Boot 1's pre-touch register
   dump answers it, even if everything after it fails.
2. **The signalling voltage as found**, before the first card command,
   read from the host controller's 1.8 V signalling enable as defined by
   the SD Host Controller Simplified Specification. A card in 1.8 V
   signalling is refused (D2).
3. **The firmware revision**, printed through the mailbox's `Get firmware
   revision`, to relate the vendor commit to the firmware on the card.
4. **The mailbox read-backs:** power device `0x00000000`'s state, and clock
   `0x0000000c`'s rate and measured rate.
5. **HYP-SD1 to HYP-SD4**, as their table states.
6. **The duration of a stop**, for the load and for a write-back of
   901,120 bytes, against a bound Gate 1 declares before boot 2, together
   with the maximum interval between hook calls against D3's bound.

### D8 — Acceptance, pre-declared

**Host tests: the images.**
- Synthetic card images are built by an **independent, pinned tool** that
  Gate 1 chooses. It must be neither FatFs's own `f_mkfs` nor the archive's
  `mkfatimg`.
- The images are: an MBR-partitioned FAT32 card; a fragmented file; an 8.3
  name; a long name; a missing directory; a FAT16 volume, which must be
  refused.

**Host tests: the write path**, the highest-consequence code in the
release:
- a write-back over a **fragmented** chain;
- **every sector outside the whitelist byte-identical** before and after,
  across the whole image, including a `kernel8.img`-sized file;
- the whitelist refusing an out-of-set LBA, with the image left unchanged;
- guard 2 refusing a changed FAT and a swapped image;
- guard 3's cyclic, bad-cluster and short chains, each refused before any
  write;
- no write-back while a guest write is in flight.

**On the board: two boots, and only the pair is the acceptance.**
- **Sequencing.** They are **serialised after R0462's Gate 3**, because the
  load fills the medium R0462 defines.
- **Boot 1.**
  - The image announces its own name.
  - **Before touching the controller**, it prints the firmware revision,
    EMMC2's registers as found, the signalling state and the mailbox
    read-backs.
  - It then lists `/aminds/disks/`, loads `Wb13_1.adf` into the medium, and
    prints the entry count, the byte count, the stop's duration and the
    **SHA-256 of the loaded bytes**.
  - That hash must equal the host's hash of the same file.
- **Boot 2.**
  - After t = 60 s, a known pattern written into a known sector of the
    medium is written back at a stop point.
  - **The board is power-cycled.** Francesco reads the card **on his own
    computer, through its operating system**, and its SHA-256 of the file
    must equal the one boot 2 printed.
  - The pattern is then found at its offset.

### D9 — Where the code lives, and who owns what

**Placement.** In `src/hal/rpi4/`, as the framebuffer and audio drivers
are:
- an EMMC2 block driver;
- a storage file holding FatFs's `disk_*` seam, the whitelist, the
  directory listing, the load and the write-back.

Their pure parts (the whitelist, the link-map comparison) are compiled
hosted for tests, as `am_audio_rs_window.c` already is
(`CMakeLists.txt:1140-1150`). **No new include directory is created, and
ADR-0008 is not touched.**

**Why not `include/aminds/hal/`.**
- ADR-0008 reserved that directory for *"that interface header"* of its
  deferred abstract HAL interface (`0008:65-68`).
- ADR-0008 records that interface as discharged for video and audio by
  ADR-0044 and ADR-0046, whose headers live in `include/aminds/`.
- Using the directory here would give the reservation a new meaning, which
  would be an amendment this release does not need.

**Who may see it.**
- HAL stage code only.
- `src/machine/` never includes the storage headers or anything under
  `third_party/fatfs/`. A repository check in the style of
  `tests/check_pmu_confinement.sh` enforces this, written at Gate 3.

**What it owns** (§15.6). The storage file's static state is one context:
- the `FATFS` and `FIL` objects;
- the load-time link map, sized at Gate 1 for a DD image's cluster count
  (a file too fragmented for it is refused with a message);
- the whitelist;
- the directory-entry sector's LBA.

It owns **no image bytes**. On a swap it is rebound by re-opening. The
existing `check_no_dynamic_allocation.sh` scans `src/hal/`, and the storage
code passes it.

**Who owns the image's 901,120 bytes: the medium.** They are the diskette's
contents, which the machine mutates, and the medium is defined by R0462.
The stage passes the medium's buffer to the load and the write-back.
Whether that buffer lives inside `am_machine_t` or is platform memory the
machine points to is R0462's decision, under the size assertions at
`main.c:150-155`.

### D10 — What R0463 depends on

- **From R0462** (see its ADR):
  - the medium's storage;
  - an insert call usable between reset and the first step (D3);
  - a **writes-quiet** query;
  - an eject/insert interface for a swap;
  - the decoder of the guest's written MFM;
  - R0463's board acceptance comes after R0462's Gate 3 (D8).
- **From Francesco:** the SD Association specifications, received and
  pinned, before Gate 1 (ADR-0060 S1).
- **From a Platform Input input release (not yet opened):** the user's
  command path for a swap. **R0463 implements the stop point and the
  write-back. It does not implement swap.**

## Alternatives considered and rejected

- **(A) Embed the image at configure time.** Rejected by Francesco
  (2026-09-12).
- **(B) A runtime firmware file service.** Rejected under §6.4: no source
  obtained describes one.
- **(B′) The firmware's boot-time loader.** Rejected on persistence and on
  swapping.
- **(C) The legacy SDHOST controller.** Rejected:
  - the board description attaches the card to `&emmc2` (Context item 4);
  - the board disables `&sdhost` (`bcm2711-rpi-4-b.dts:416-418`);
  - the mailbox clock `0x0000000c` belongs to EMMC2.
- **(D) Lazy, track-by-track reading; (G) writing through as the guest
  writes; (J) continuing the machine during card access.** Rejected: card
  access would fall inside a field deadline.
- **(F) Persistence later.** Rejected by Francesco.
- **(H) Temporary file and rename.** Rejected: it needs allocation and a
  directory write.
- **(I) Read-only with `WPRO*` asserted.** Superseded by persistence.
- **(K) FAT12/FAT16.** Rejected under §6.5 until a card needs it.
- **(L) Loading before the Kickstart stage's device initialisation.**
  Rejected: that runs before `guest_run_kickstart`'s init and reset, so the
  loaded bytes would pass through them.
- **(N) Resuming through `ks_on_start`.** Rejected: it resets ADR-0056 D8's
  counters and window, `d8.valid`, the PWM flags and `g_gapo_armed`
  (`main.c:945-955`, `am_audio_rpi4.c:576-599`).
- **(O) Write-back inside the D8 window.** Rejected: it would change a
  ratified instrument's reading.
- **(M) The header under `include/aminds/hal/` or `include/aminds/`.**
  Rejected (D9).

## Consequences

- **The HAL** gains a storage path in `src/hal/rpi4/` and, per ADR-0060, a
  `third_party/fatfs/` tree. `src/machine/` is untouched by this release.
- **Hypotheses.** HYP-SD1 to HYP-SD4 gate everything built on them; a
  refutation returns the release here.
- **R0462** builds its drive layer on the host independently, and owes the
  D10 interfaces before R0463's board acceptance.

## Register

Owners are **R0463** where a Gate owes the item, otherwise **Platform
Input**. The rows move into `PLATFORM_INPUT_MILESTONE_STATE.md` at Gate 5.
ADR-0060's own rows (the FatFs pin, its checks, CVE obligations, the SDA
hand-off) are not repeated here.

| item | class | owner | trigger |
|---|---|---|---|
| HYP-SD1 (layout) | hypothesis | Platform Input | D8 boot 1; any register not behaving as the specification says |
| HYP-SD2 (FatFs finds the partition) | hypothesis | Platform Input | D8 boot 1's hash; a card FatFs does not mount |
| HYP-SD3 / HYP-SD4 | hypotheses | Platform Input | D8 boot 1's dump and hash |
| **CONV-SD1** (access workaround) | convention | Platform Input | the specification or a board observation contradicting it; D7.6 over its bound with the write spacing measured as the dominant term |
| **CONV-SD2** (no card-detect) | convention | Platform Input | an image damaged by an unobserved card change; a need to detect removal |
| **CONV-SD3** (no power or voltage switching) | convention | Platform Input | a card needing a power cycle or 1.8 V |
| **C-SW1** (machine time stops at a stop point) | Platform Input convention | Platform Input | (a) D7.6's measured stop exceeds its bound; (b) a real-time clock model or any host wall-clock coupling enters the machine; (c) keyboard or mouse ingest runs inside the Kickstart loop, so input during a stop must be buffered or its loss declared |
| Write-back only after the t = 60 s status | convention | Platform Input | a guest write lost because the board is unplugged before t = 60 s; an ADR-0056 D8 change |
| Stop-point items owed by Gate 1 | owed | R0463 Gate 1 | Gate 1. The items: N from the measured time per block; the quiet interval; the stop bound; the ring's recovery after a stop; the reading of a status window containing a stop; the link-map size |
| Storage wait-hook setter and the boot-image check clause | owed | R0463 Gate 3 | Gate 3 |
| Confinement check and `f_*` symbol list | owed | R0463 Gate 3 | Gate 3 |
| FAT32 only | convention | Platform Input | a card whose boot partition is not FAT32 |
| DD images only | convention | Platform Input | Francesco wanting HD or non-standard images |
| 3.3 V signalling only | convention | Platform Input | a card refused for 1.8 V signalling |
| PIO only | convention | Platform Input | D7.6's stop duration exceeding its bound |
| Polled, no interrupt | convention | Platform Input | a need for card access outside a stop point |
| Changes lost if unplugged before the write-back line | residual | Platform Input | an image found stale after an unplug |
| Write-back crash window | residual | Platform Input | an image found damaged after an unplug; Francesco wanting crash safety |
| Constant directory date | residual | Platform Input | a guest change missed by a size-and-date copy; Francesco choosing a date source |
| "Masters live elsewhere" | convention (Francesco's) | Francesco | an image found damaged or stale |
| `/aminds/disks/` | convention | Francesco | his asking for another path; a card layout that cannot hold it |
| Board acceptance serialised after R0462 Gate 3 | sequencing | R0463 | R0462's Gate 3 |

## What this ADR asks Francesco to ratify

1. **The stop point (C-SW1)**, a disclosed departure from the real-time
   ruling: the load before the prime, the write-back only after t = 60 s,
   and resume by `gov_prime()` alone.
2. **The persistence design**:
   - in-place write-back through FatFs;
   - the seam whitelist and the link-map comparison as guards;
   - the constant directory date;
   - the "masters elsewhere" convention.
3. **The placement in `src/hal/rpi4/`**, with no new include directory.
4. **3.3 V only, PIO, polled, no card-detect and no power switching**, as
   conventions with triggers.
