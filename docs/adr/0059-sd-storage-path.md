# ADR-0059 — The SD storage path: a disk image loaded and written back only while the machine is stopped

- **Status:** **RATIFIED by Francesco 2026-09-15 ("ratifico ADR-0059"), revision 7.**
  - Gate 2 attempt 5 (blind; Fable, a rule-14 deviation) returned **PASS
    WITH CONDITIONS** on revision 6. Revision 7 applies every condition and
    minor; the mapping is
    `releases/R0463_SD_Storage_Path/docs/gate2_attempt5_disposition.md`.
  - The review history moves to the release's `docs/adr_history.md` at
    Gate 5. Next: R0463 Gate 1.
- **Date:** 2026-09-13
- **Release:** R0463, milestone **Platform Input** (Roadmap v1.5).
  - Gate 0 record: `releases/R0463_SD_Storage_Path/docs/research_gate0.md`.
  - Evidence: under that record's `docs/sources/`.
- **Sources and the filesystem are decided by ADR-0060** (ratified
  2026-09-13), which this ADR follows and does not repeat:
  - the SD Association specifications (S1);
  - FatFs R0.16 with patch 2 and its terms (S2, S3);
  - vendor artifacts as secondary evidence (S4);
  - the partition table (S5).

  Revision 4's D1 is withdrawn.
- **Follows, and does not amend:**
  - **ADR-0046 R1** (hold the last sample);
  - **ADR-0055 D2**, including its `WPRO*` row;
  - **ADR-0056**: no stop falls inside its D8 window, and the ring's
    recovery after a stop is the controller's ratified clamped slew (D3).
- **Amends:** nothing.

## Context

Francesco decided on 2026-09-12 that Amiga disk images reach the machine
from **a directory on the Raspberry Pi 4's SD card**, and that **the
guest's writes must survive a power cycle**: *"la persistenza è un
requisito non negoziabile."* The HAL has no storage of any kind today.

What Gate 0 established, with the evidence class of each:

1. **The BCM2711 datasheet documents no SD interface.**
   - Its thirteen chapters include no mass-media chapter.
   - Its SD, eMMC and EMMC2 names appear only as DREQ-table and
     interrupt-table rows and as GPIO alternate functions
     (`sources/bcm2711_sd_emmc_absence.txt`,
     `sources/bcm2711_sd_alias_resweep.txt`).
   - *Primary, searched in full.*
2. **No firmware file service is described in the committed mailbox
   document.** That document is provably incomplete: it lacks
   `GET_THROTTLED`, which this project's code sends.
   - The boot-time loader (`ramfsfile`, `initramfs`) is described as
     loading only.
   - *Primary as far as it goes.*
   - *Corroboration only, deciding nothing (ADR-0060 S4 does not cover
     it):* the vendor kernel's 118-tag enumeration shows no file service
     either.
3. **The mailbox carries the EMMC2 base clock** and related queries.
   - The EMMC2 clock is ID `0x0000000c`, distinct from `0x00000001` (EMMC).
   - The mailbox also offers `Get clock rate measured` and `Get firmware
     revision`.
   - Its power device `0x00000000` is labelled "SD Card", but its relation
     to this controller is not shown.
   - *Committed mailbox document.*
4. **The vendor describes EMMC2.** *Secondary, hypothesis-grade (ADR-0060
   S4: address, supplies, access quirks).*
   - **Address and class.** EMMC2 is at legacy `0x7E340000`, in a 256-byte
     window. It is an SDHCI-class controller whose driver applies access
     rules plain SDHCI does not have.
   - **Supplies.** The Pi 4 board declares, for `&emmc2`, `vqmmc-supply =
     <&sd_io_1v8_reg>`, `vmmc-supply = <&sd_vcc_reg>` and `broken-cd`
     (`bcm2711-rpi-4-b.dts:189-192`).
   - **The signalling supply is switchable.** `sd_io_1v8_reg` is a
     `regulator-gpio` from 1.8 to 3.3 V on `expgpio 4`, marked boot-on and
     always-on, with `states = <1800000 0x1>, <3300000 0x0>` (`:24-36`).
     Driving the line high selects 1.8 V.
   - **One property this ADR does not rely on.** `bcm2711-rpi-ds.dtsi:353-355`
     adds `mmc-ddr-3_3v` to `&emmc2`. Its binding definition is not in the
     record.
   - **Pinned commit.** Every vendor file used is byte-identical at
     `rpi-6.6.y` `bba53a117a4a5c29da892962332ff1605990e17a`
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

**Conventions.** No boot can confirm these, because a driver that follows
them works whether or not their premise holds.

| id | convention |
|---|---|
| **CONV-SD1** | The access workaround, adopted from one vendor driver comment: 32-bit writes only; BLOCK_SIZE, BLOCK_COUNT and TRANSFER_MODE shadowed until COMMAND; a four-clock-period pause after writes at or below 400 kHz; a 200 kHz minimum clock. |
| **CONV-SD2** | The driver uses no card-detect. The vendor declares `broken-cd`. |
| **CONV-SD3** | The driver never switches card power or signalling voltage. |

None of the hypotheses becomes an architectural dependency before D8's
first boot confirms it. A refutation returns the release to this ADR.

## Decisions

### D1 — Sources

ADR-0060 decides the sources.

**Both documents are received and pinned** (ADR-0060 S1), on 2026-09-13:
the Physical Layer Simplified Specification 9.10 and the Host Controller
Simplified Specification, Part A2 4.20. Both are git-ignored in
`docs/references/` (`sources/sda_specifications_receipt.txt`). Gate 1
follows this ADR's ratification.

### D2 — The controller, and what the driver will and will not touch

**Address (HYP-SD3).**
- ARM physical **`0xFE340000`**, spelled once in the driver's header, with
  its derivation: legacy `0x7E340000` mapped by the datasheet's §1.2.4,
  *"visible to the ARM at 0x0_FEnn_nnnn if Low Peripheral mode is enabled"*
  (`releases/R0440_Display_DMA_Line_Copy/docs/sources/bcm2711_1.2.4_legacy_master_addresses.txt`).
- **Low Peripheral mode is in force by validated observation:** every
  shipped driver addresses the SoC at `PERIPHERAL_BASE 0xFE000000` and works
  on the board.
- The window lies in the MMU's device region (`0xFE340000 ≥
  MMU_DEVICE_BASE 0xFE000000`, `src/hal/rpi4/mmu.h:47`), so no
  translation-table change is needed.

**Register access.**
- The layout follows HYP-SD1, and access follows CONV-SD1.
- Service code is bracketed with `dsb sy`, per datasheet §1.3, as
  `am_fb_rpi4.c` and `am_audio_rpi4.c` already do.

**Clock.** The EMMC2 base clock (`0x0000000c`) is **read back, not set**,
and printed as found. **Gate 1 decides the clocking** from the two
specifications: the Physical Layer's identification and default-speed
rules, and Part A2's Clock Control register. Boot 1's as-found dump (D7.1)
**confirms** that decision; it does not supply it.

**Power.**
- Mailbox power device `0x00000000` is read back as a diagnostic and never
  set.
- The expander lines are not driven (CONV-SD3).

**No card-detect (CONV-SD2), no interrupt.** The driver polls.

**Signalling: 3.3 V only**, this ADR's own choice.
- The board can switch the signalling supply (Context item 4). The driver
  does not.
- A card found in 1.8 V signalling is refused with a printed message
  (D7.2).
- The expander line's mailbox numbering is unsourced, so it is not read.

**Transfer mode: PIO**, through the buffer data register. There is no ADMA
and no DMA, so every buffer is CPU-only memory.

**The mailbox is not shared concurrently.**
- Its one message buffer belongs to `am_fb_rpi4.c` (`am_fb_rpi4.c:807`:
  *"THE ORDERING IS THE CALLER'S"*).
- The storage driver's mailbox queries are exported from that file, as the
  health and DMA-mask queries are, and are called in sequence.

### D3 — The card is touched only at a stop point

**A stop point** is an interval in which no colour clocks advance and the
card is read or written.

**1. The audio device holds, as ratified.**
- The DMA engine holds *"the last delivered pair when it outruns the
  producer (ADR-0046 R1, by construction)"* (`am_audio_rpi4.c:25-26`).

**2. The wait hooks keep running, bounded where the bound binds.**
- **Its own setter.** The storage driver gets its own wait-hook setter, as
  `am_fb_rpi4_set_wait_hook` (`am_fb_rpi4.c:118`) and `uart0_set_wait_hook`
  (`uart0.c:100`) have. The Kickstart image installs the audio drain
  through it beside `main.c:1529` and `:1533`.
- **Status polls.** The driver calls the hook on every poll of a status
  wait, as `mbox_call` does (`am_fb_rpi4.c:168-199`).
- **Data transfer.** It calls the hook every N blocks, as `fb_clean_lines`
  does every 1,024 cache lines (`am_fb_rpi4.c:148-166`).
- **The bound on N depends on the delivery path.**
  - **Polled fallback live.** The interval between hook calls is held under
    **144 µs**: ADR-0046 D5's rule, kept for the polled fallback *"as a
    **conservative** rule"* (`0046:176-182`), and ADR-0056 D7's
    *"conservative 144 µs rule"* (`0056:435-436`).
    - ≈ 577 µs is that amendment's *true* figure, pending R-AD3's VERIFY. It
      is not the rule.
  - **DMA path live.** During a stop the stage produces no audio, so the
    ring drains and the chain reaches its R1 hold whatever N is. The 27.7 ms
    protected interval (ADR-0056 D3) therefore does not bind N, and the
    hold is rule 1's.
- **How N is set.** N is **1**, safe by construction before any
  measurement. The hook runs inside every status poll, including the
  buffer-ready poll, and after every block. D7.6 measures the maximum
  interval between hook calls. N changes only if that measurement shows a
  cost that matters, and only through a recorded change (Register).
- **Enforcement.** `tools/check_rpi4_boot_image.sh`'s DMA-path clause
  (`:170-199`) is extended so the audio path's files make no storage call.

**3. Where the stops are, and why neither touches ADR-0056 D8.**

- **The load stop** runs inside the stage's `on_start` callback,
  `ks_on_start` (`main.c:945`), **before** `gov_prime()`.
  - `guest_run_kickstart` calls `on_start` (`guest.c:818`) only after
    `am_machine_init` (`:768`), the ROM load (`:776`) and `am_machine_reset`
    (`:778`).
  - In between it only prints, samples the LED and attaches the sinks
    (`:783-817`).
  - So the loaded bytes do not pass through the machine's init or reset.
  - Because the load precedes the prime, the governor and the ADR-0056 D8
    counters start after it. **No resume is needed.**
- **The write-back stop** runs from the stage's `on_status` callback
  (`guest.c:904`), **from the t = 65 s status onward**. It never runs
  inside the t = 60 s callback that prints the D8 block. ADR-0056 A2.2(1)
  declares the t = 60 s status the Kickstart stage's D8 run end.
  - The window **[prime, t = 60 s]** never contains a stop.
  - A guest write made before t = 60 s stays in the medium until the first
    eligible status.
- **Resume after a write-back**, decided here and not left to Gate 1:
  - **The governor.** The stage calls **`gov_prime()` only**
    (`main.c:816-821`). The governor re-anchors instead of racing to recover
    lost wall time. Its `g_fb.back_parity` recompute (`:820`; ADR-0052 A1.1)
    is a no-op in steady state.
  - **What is not reset:** the D8 counters, the resampler window,
    `d8.valid`, the PWM flags and `g_gapo_armed`.
  - **The audio chain during a stop.** The stage produces nothing, so the
    DMA chain reaches a starvation hold. Each stop counts at least one
    `dma_hold_episodes` (`am_pwm_dma_rpi4.c:454-464`). This is a designed
    post-window hold, of the same class as the D8 block's own hold after
    t = 60 s (`0056:1087-1092`): silent, and outside the snapshot.
  - **The audio ring after a stop: convention C-SW2** (Platform Output,
    declared as such). No re-prime runs. The queue refills only at the
    elastic controller's reach, which is clamped at ±2 %
    (`am_audio_rpi4.c:780`).
    - This is the ramp ADR-0056 D3 avoided at stage start: *"the queue can
      grow only at the controller's reach (±2 %)"*.
    - Refilling `TARGET_FILL` at 2 % of the output rate takes, by
      derivation, about 2 s. During that time the pitch is low by up to 2 %,
      because a fill below target drives the step to its low clamp.
    - D3's 27.7 ms protection is not in force until the queue has refilled.
    - These figures are derived here and measured at D7.6.
- **How a stop reads in the 5 s status.**
  - `on_status` runs after the window's `now` is sampled (`guest.c:875`)
    and before the status line's `"\n"` (`:906`). The next window starts at
    that `now` (`:914`), so **a stop is charged to the next 5 s window**.
  - The write-back prints its own line, with the stop's duration, starting
    with `"\n"`, as `ks_on_status` does before the D8 block
    (`main.c:1012`). The status line is therefore not split.
  - The next window's ratio is read net of that printed duration.

**C-SW1 is a Platform Input convention.**
- **The guest cannot observe a stop.** Its time base is emulated colour
  clocks. The real-time-clock window is an absent-device placeholder
  (`am_memory.c:134`) that reads `$0000` and ignores writes (`:113`).
- **What it departs from** is Francesco's 2026-09-04 ruling that holding
  real Amiga speed is a fidelity requirement. During a stop the host shows
  a held frame and a held sample. The departure is disclosed and bounded
  (D7.6, Register).

### D4 — The filesystem is FatFs, used this narrowly

- **FatFs as ADR-0060 S2 and S3 fix it.** Aminds writes no FAT code.
- **FAT32 only.**
  - A mounted volume FatFs reports as anything else is refused with a
    printed message.
  - exFAT is compiled out.
  - A sector size other than 512 is refused by FatFs (`ff.c:3592`, pinned).
- **`FF_USE_FASTSEEK` stays 0**, as upstream ships it. No link map is ever
  built.
- **The complete call list**, which a repository check enforces:
  `f_mount`, `f_opendir`, `f_readdir`, `f_closedir`, `f_open`, `f_read`,
  `f_lseek`, `f_write`, `f_sync`, `f_close`.
  - **Open modes.** `f_open` only with `FA_READ`, or `FA_OPEN_EXISTING |
    FA_WRITE`.
  - **Seeks.** `f_lseek` only on a file opened `FA_READ`, never past its
    size.
  - ADR-0060 S3.7's obligations apply.
- **Absent, not stubbed:** allocation, file creation, truncation, directory
  writes other than FatFs's own entry update, formatting, labels, and any
  VFS.

### D5 — Writes go to the medium, and are written back in place

Persistence is a requirement, so both halves ship.

1. **In the medium.** The guest's writes are decoded (R0462) and applied to
   the medium's bytes (D9). The card is never written while the guest
   writes.
2. **Written back** at a stop point (D3), to the same file, in place, with
   one `f_write` of 901,120 bytes, then `f_sync` and `f_close`.

**`WPRO*` stays as ADR-0055 D2 ratified it.**

**What FatFs writes** (ADR-0060 S2, points 2–3):
- The file's data sectors.
- Its directory entry's sector: the archive bit, the same start cluster
  and size, `DIR_LstAccDate` zeroed, and `DIR_ModTime` set to the constant
  `FF_FS_NORTC` date. That sector also holds other entries.
- Nothing else. The attempt-4 harness logged exactly the data sectors plus
  one directory sector, and no FAT, FSInfo or boot sector.

**The load is also the guard's source.**
- **How the file is read.** It is opened `FA_READ` and read **one cluster
  at a time** into the medium, with `f_read` and a byte count of one
  cluster.
- **What that produces.** On a cluster boundary, `f_read` reads the whole
  cluster directly into the caller's buffer, in one `disk_read` of up to a
  cluster's sectors (`ff.c:4049-4053`). FAT lookups go to FatFs's own
  window buffer instead.
- **What is recorded:**
  - after each cluster, `fp->clust` (a public `FIL` field, `ff.h:223`),
    giving the load-time **cluster sequence**;
  - at the seam, every sector of every `disk_read` whose buffer lies inside
    the medium's 901,120 bytes, giving the **data-sector list**;
  - `fp->dir_sect` (`ff.h:226`).

  Reads into FatFs's window (the FAT, FSInfo, boot and directory sectors)
  never enter the list.
- **Refusals at load:**
  - **A cyclic chain.** A cluster or data sector seen twice refuses the
    load. The check is bounded by the file's size, because `f_read` stops
    there.
  - **A bad-cluster mark or a short chain.** `f_read` itself fails:
    `clst2sect` yields 0 and `f_read` returns `FR_INT_ERR`
    (`ff.c:4045-4046`).
  - **Either way,** the load is refused with a message, and the medium is
    not inserted.

**The guards**, all checked, and the allowed set built, **before the first
byte is written**:

1. **The same file on the same volume, walked with a bound.** The driver
   re-mounts, re-opens the file `FA_READ`, checks that its size is still
   901,120, and compares:
   - its `fp->dir_sect` with the load-time value;
   - its cluster sequence with the load-time sequence.

   The sequence comes from `f_lseek` to `min(k × cluster bytes, size)` for
   k = 1..n, recording `fp->clust`. After a seek to k × cluster bytes,
   `fp->clust` holds cluster k−1, so the walk yields the load's sequence in
   the same order. No seek ever goes past the file's end (D4; ADR-0060
   S3.7). A read-only seek range-checks every link it follows
   (`ff.c:4685-4686`), and the walk's length is the caller's count.

   Any difference refuses the write-back. That covers a swapped card, a FAT
   changed since the load, and a relocated directory entry.
   **Unobserved removal cannot be detected** (CONV-SD2). A card with an
   identical layout passes, and writing to it lands on the same file.
2. **The seam whitelist.** `disk_write` accepts only the load-time
   data-sector list plus the one directory sector. That sector is taken from
   the `FA_WRITE` object's `fp->dir_sect`, which must equal the `FA_READ`
   object's. **A data-sector list that intersects the cluster holding the
   directory sector is refused before writing.** That cluster is computed
   from `FATFS`'s public `database` and `csize` (`ff.h:179`, `:159`). This
   catches a chain cross-linked into the image's own directory. Every sector of a
   multi-sector call is checked. Any other LBA is refused, the write-back is
   abandoned, and a message is printed.
   - **Independence.** The whitelist is independent of FatFs's write path.
     It is not independent of FatFs's cluster-to-sector mapping, which D8's
     host tests against independently built images and boot 1's hash
     confirm.
   - **Allocation.** Guard 1 has proven the chain covers the file, so
     `f_write` has no reason to allocate. An allocation attempt would be
     refused here.
3. **Only when something changed.** The write-back runs only if the medium
   reports a change since the last write-back (R0462's change indicator,
   D10). Otherwise no stop is taken.
4. **Never while a guest write is in flight** (R0462's writes-quiet query).
5. **Completion is checked.** The completion line prints only if `f_write`
   reports 901,120 bytes written, and `f_sync` and `f_close` return
   `FR_OK`. Otherwise an error line prints, with the codes: a short write,
   or an `f_sync` or `f_close` failure.

**The allocation residual is closed.** Guard 1 and `f_read`'s refusal at
load together close ADR-0060's residual that a chain inconsistent with the
directory size makes FatFs allocate. ADR-0060's pointers to "ADR-0059
revision 5" are errata for Gate 5 (Register).

**What the guards do not catch: a cross-linked chain** into another file's
clusters. Its sectors are read at load as image bytes, enter the whitelist,
and are overwritten at write-back. This residual is registered.

**When.**
- The write-back runs at the first eligible status (D3), once guards 3 and
  4 hold for an interval Gate 1 derives.
- Bare metal has no power-off event, so **changes are lost if the board is
  unplugged before the completion line** (Register).

**The crash window.**
- Power lost during a write-back leaves that image partly old and partly
  new.
- Temporary-file-and-rename needs allocation and directory writes, so it is
  not used.
- The mitigation is a convention: **the directory holds working copies, and
  masters live elsewhere.**

**The directory date.** The Pi 4 has no real-time clock, so `FF_FS_NORTC`'s
constant is kept. After the first write-back the file's size and date never
change again, so a tool that copies by size and date would miss later guest
changes (Register).

### D6 — The directory

**`/aminds/disks/`** on the card's FAT boot partition, spelled once. A
missing directory produces a printed message.

### D7 — VERIFY items (§34.5, Francesco's)

1. **The state the firmware leaves EMMC2 in.** Boot 1's pre-touch register
   dump answers it.
2. **The signalling voltage as found**, before the first card command, from
   *1.8V Signaling Enable* in Part A2's *Host Control 2 Register (Cat.C
   Offset 03Eh)*, received 2026-09-13. The bit's exact use is written into
   Gate 1's specification from that document. A card in 1.8 V signalling is
   refused.
3. **The firmware revision**, through the mailbox.
4. **The mailbox read-backs:** power device `0x00000000`, and clock
   `0x0000000c`'s rate and measured rate.
5. **HYP-SD1 to HYP-SD4**, as tabled.
6. **Stop durations.** How long a stop lasts, for the load and for a
   write-back, against a bound Gate 1 declares before boot 2. With the
   polled path live, the maximum interval between hook calls is checked
   against 144 µs.

### D8 — Acceptance, pre-declared

**On the host: the test code.**
- The storage file (the seam, the load, the guards, the write-back) has no
  MMIO, and its block device is injected. It **compiles hosted unchanged**,
  and the host tests run it, not a replica.
- The images come from an **independent, pinned tool** that Gate 1
  chooses: neither FatFs's own `f_mkfs` nor the archive's `mkfatimg`.
- Corrupted variants are made **by raw edit of the image**, never through
  FatFs.

**The read path:**
- an MBR-partitioned FAT32 card;
- a fragmented file;
- an 8.3 name and a long name;
- a missing directory;
- a FAT16 volume, which must be refused;
- **a cyclic chain, a bad-cluster mark and a short chain**, each refused
  at load, with the medium left empty.

**The write path:**
- a write-back over a fragmented chain;
- **every sector outside the whitelist byte-identical** before and after,
  across the whole image, a `kernel8.img`-sized file included;
- the whitelist refusing an out-of-set LBA, with the image unchanged;
- guard 1 refusing a changed FAT, a swapped image and a relocated directory
  entry;
- guard 3 taking no stop when nothing changed;
- guard 4 holding off during an in-flight write;
- guard 5 printing the error line on a short write.

**On the board: two boots, serialised after R0462's Gate 3.**

**Boot 1.**
- The image announces its name.
- **Before its first write to the controller** it prints the firmware
  revision, EMMC2's registers as found, the signalling state and the mailbox
  read-backs.
- It lists `/aminds/disks/` and loads `Wb13_1.adf` into the medium.
- It prints the entry count, the byte count, the stop's duration and the
  **SHA-256 of the loaded bytes**, which must equal the host's hash of the
  same file.

**Boot 2.**
- **The guest writes the pattern, with no input device and no test code.**
  - On the host, the working copy's `s/startup-sequence` is edited with the
    pinned, independent ADF tool Gate 1 chooses, to append a command that
    writes a small file of known content to DF0:.
  - At boot, Kickstart and Workbench run that command, and the write goes
    through R0462's decoder into the medium.
  - This needs neither the keyboard, which has never been validated on
    hardware, nor the mouse.
- **From the t = 65 s status**, the write-back prints, in order:
  - the stop's duration;
  - the byte count written;
  - `f_sync`'s result;
  - **the SHA-256 of the medium's bytes as written**;
  - the medium's change counter.
- **The board is power-cycled.**
- Francesco reads the card **on his own computer, through its operating
  system**. His SHA-256 of the image must equal the printed one.
- **A further boot** loads the image again. The startup-sequence's next
  line prints the file's content to the Workbench console, so it can be read
  on screen without any input device.

### D9 — Where the code lives, and who owns what

**Placement.** The code lives in `src/hal/rpi4/`: an EMMC2 block driver,
and the storage file described in D8.
- ADR-0008's own Consequences already place *"storage"* there: *"Every
  future piece of Raspberry Pi 4 platform-specific code (display, audio,
  input, timers, storage) belongs under `src/hal/rpi4/`"*
  (`0008:73-75`).
- The storage file compiles hosted, as `am_audio_rs_window.c` already does
  (`CMakeLists.txt:1140-1150`).
- **No new include directory is created, and ADR-0008 is not touched.**

**Why not `include/aminds/hal/`.**
- ADR-0008 reserved that directory for *"that interface header"* of its
  deferred abstract HAL interface (`0008:65-68`).
- ADR-0008 records that interface as discharged by ADR-0044 and ADR-0046,
  whose headers live in `include/aminds/`.
- Using it here would give the reservation a new meaning.

**Who may see it.** HAL stage code only. `src/machine/` never includes the
storage headers or anything under `third_party/fatfs/`. A repository check
in the style of `tests/check_pmu_confinement.sh` enforces this, written at
Gate 3.

**What it owns** (§15.6). The storage file's static state is one context:
- the `FATFS` and `FIL` objects;
- the load-time cluster sequence and data-sector list, sized at Gate 1 for
  a DD image;
- guard 1's walk buffer;
- the directory sector;
- the last write-back's change mark;
- the SHA-256 context.

It owns **no image bytes**, and it is rebound on a swap by re-opening.

**The on-board SHA-256** that boots 1 and 2 print.
- It is written by Aminds from **FIPS 180-4**, the published standard, which
  is considered under §4.3.1 with its reliability evaluated: it is the
  defining document, and its published test vectors check any
  implementation.
- It is host-tested against those vectors.
- It is a **permanent diagnostic** of the storage path, not test-only code.
- It is **not third-party code**, and needs no ADR-0060 S3.6 decision.
- No SHA-256 exists in the image today: `guest.c:757` holds a
  configure-time string (`KICKSTART_ROM_SHA256`), which `:790-793` prints.

**What keeps it allocation-free.**
- `check_no_dynamic_allocation.sh` covers `src/hal/`.
- For FatFs, ADR-0060 S3.2's `ffconf.h` check covers it, together with the
  vendored file list, which excludes `ffsystem.c`.

**Who owns the image's 901,120 bytes: the medium**, as R0462 defines it.
The stage passes the medium's buffer to the load and the write-back.

### D10 — What R0463 depends on

- **From R0462**, to be decided in R0462's ADR:
  - the medium's storage;
  - an insert call usable between reset and the first step (D3);
  - a **writes-quiet** query;
  - a **change indicator** since a given mark (D5, guard 3);
  - an eject/insert interface for a swap;
  - the decoder of the guest's written MFM.

  R0463's board acceptance comes after R0462's Gate 3.
- **From Francesco:** the SD Host Controller Simplified Specification
  (Part A2), received and pinned, before Gate 1 (D1).
- **From a Platform Input input release (not yet opened):** the user's
  swap command. **R0463 does not implement swap.**

## Alternatives considered and rejected

- **(A) Embed the image at configure time.** Rejected by Francesco.
- **(B) A runtime firmware file service.** Rejected under §6.4: no source
  obtained describes one.
- **(B′) The boot-time loader.** Rejected on persistence and on swapping.
- **(C) The legacy SDHOST controller.** Rejected: the mailbox's EMMC2
  clock `0x0000000c` and the board description attach the card to EMMC2.
  *Corroboration only:* the board disables `&sdhost`
  (`bcm2711-rpi-4-b.dts:416-418`).
- **(D) Lazy, track-by-track reading; (G) writing through as the guest
  writes; (J) continuing the machine during card access.** Rejected: card
  access would fall inside a field deadline.
- **(F) Persistence later.** Rejected by Francesco.
- **(H) Temporary file and rename.** Rejected: it needs allocation and a
  directory write.
- **(I) Read-only with `WPRO*` asserted.** Superseded by persistence.
- **(K) FAT12/FAT16.** Rejected under §6.5 until a card needs it.
- **(L) Loading before the Kickstart stage's device initialisation.**
  Rejected: that runs before `guest_run_kickstart`'s init and reset.
- **(N) Resuming through `ks_on_start`.** Rejected: it resets ADR-0056 D8's
  counters and window, `d8.valid`, the PWM flags and `g_gapo_armed`
  (`main.c:945-955`, `am_audio_rpi4.c:576-599`).
- **(O) Write-back inside the D8 window.** Rejected: it would change a
  ratified instrument's reading.
- **(P) A link map (`FF_USE_FASTSEEK`, `CREATE_LINKMAP`) for guard 1.**
  Rejected: its fragment loop has no iteration bound, so a cyclic chain
  never returns (Gate 2 attempt 4, B-2). A bad-cluster mark returns a
  silently short map.
- **(Q) Re-initialising the audio device after a stop, per ADR-0056 D7**
  (`0056:444-454`). That procedure is ratified. It is rejected here because:
  - it resets the resampler window and `d8.valid`
    (`am_audio_rpi4.c:310-311`);
  - it holds a mid-level output for ≈ 42 ms while prefilling (ADR-0056 D3);
  - it re-runs the pacing self-tests.

  C-SW2's slew costs less and touches no instrument.
- **(M) The header under `include/aminds/hal/` or `include/aminds/`.**
  Rejected (D9).

## Consequences

- **The HAL gains a storage path** in `src/hal/rpi4/` and, per ADR-0060, a
  `third_party/fatfs/` tree. `src/machine/` is untouched by this release.
- **Hypotheses.** HYP-SD1 to HYP-SD4 gate everything built on them.
- **R0462** owes the D10 interfaces before R0463's board acceptance.

## Register

Owners are **R0463** where a Gate owes the item, otherwise **Platform
Input**. The rows move into `PLATFORM_INPUT_MILESTONE_STATE.md` at Gate 5.
ADR-0060's own rows are not repeated.

| item | class | owner | trigger |
|---|---|---|---|
| HYP-SD1 (layout) | hypothesis | Platform Input | D8 boot 1; any register not behaving as the specification says |
| HYP-SD2 (FatFs finds the partition) | hypothesis | Platform Input | D8 boot 1's hash; a card FatFs does not mount |
| HYP-SD3 / HYP-SD4 | hypotheses | Platform Input | D8 boot 1's dump and hash |
| **CONV-SD1** (access workaround) | convention | Platform Input | the specification or a board observation contradicting it; D7.6 over its bound with write spacing measured as the dominant term |
| **CONV-SD2** (no card-detect) | convention | Platform Input | an image damaged by an unobserved card change; a need to detect removal |
| **CONV-SD3** (no power or voltage switching) | convention | Platform Input | a card needing a power cycle or 1.8 V |
| **C-SW1** (machine time stops at a stop point) | Platform Input convention | Platform Input | (a) D7.6's measured stop exceeds its bound; (b) a real-time-clock model or any host wall-clock coupling enters the machine; (c) keyboard or mouse ingest runs inside the Kickstart loop |
| **C-SW2** — no re-prime after a stop: about 2 s of refill at the controller's reach, pitch low by up to 2 %, 27.7 ms protection not in force until refilled (derived) | Platform Output convention | Platform Input | D7.6 measuring a refill time or pitch departure beyond these figures; Francesco rejecting the audible effect |
| A stop's starvation hold (at least one `dma_hold_episodes` per stop, by design) | designed post-window hold | Platform Input | a hold episode inside the D8 window [prime, t = 60 s]; more than one episode per stop |
| Cross-linked FAT chain into another file's clusters overwritten at write-back (the image's own directory cluster is refused) | residual | Platform Input | a foreign file or directory found damaged after a write-back |
| On-board SHA-256 (FIPS 180-4, written by Aminds) | permanent diagnostic | R0463 Gates 3/4 | a mismatch against the published test vectors |
| N = 1 hook cadence | convention | Platform Input | D7.6 showing the hook cost dominates a stop |
| ADR-0060's stale "ADR-0059 revision 5" pointers and its closed allocation residual | errata | R0463 Gate 5 | Gate 5 |
| Write-back only from the t = 65 s status onward | convention | Platform Input | a guest write lost because the board is unplugged before t = 65 s; an ADR-0056 D8 change |
| Cycle refusal at load (duplicate cluster or sector) | guard | R0463 Gates 3/4 | D8's cyclic-chain test; any refused load on a real card |
| Guard 1: directory-sector and cluster-sequence comparison | guard | R0463 Gates 3/4 | D8's tests; any refused write-back on a real card |
| From R0462: medium storage, insert before the first step, writes-quiet, change indicator, eject/insert, the written-MFM decoder | dependency | R0462 ADR | R0462's ADR |
| Independent ADF tool, used to edit the boot-2 working copy's startup-sequence | owed | R0463 Gate 1 | tool choice |
| Stop-point items owed by Gate 1: the clocking (from the specifications), the quiet interval, the stop bound, the list and walk-buffer sizes | owed | R0463 Gate 1 | Gate 1 |
| Storage wait-hook setter and boot-image check clause | owed | R0463 Gate 3 | Gate 3 |
| Confinement check and the `f_*` call and open-mode check | owed | R0463 Gate 3 | Gate 3 |
| Swap command path | dependency | the Platform Input input release (not opened) | its opening |
| FAT32 only | convention | Platform Input | a card whose boot partition is not FAT32 |
| DD images only | convention | Platform Input | Francesco wanting HD or non-standard images |
| 3.3 V signalling only | convention | Platform Input | a card refused for 1.8 V signalling |
| PIO only | convention | Platform Input | D7.6's stop duration exceeding its bound |
| Polled, no interrupt | convention | Platform Input | a need for card access outside a stop point |
| Changes lost if unplugged before the completion line | residual | Platform Input | an image found stale after an unplug |
| Write-back crash window | residual | Platform Input | an image found damaged after an unplug; Francesco wanting crash safety |
| Constant directory date | residual | Platform Input | a guest change missed by a size-and-date copy; Francesco choosing a date source |
| "Masters live elsewhere" | convention (Francesco's) | Francesco | an image found damaged or stale |
| `/aminds/disks/` | convention | Francesco | his asking for another path; a card layout that cannot hold it |
| Board acceptance serialised after R0462 Gate 3 | sequencing | R0463 | R0462's Gate 3 |

## What this ADR asks Francesco to ratify

1. **The stop point (C-SW1).**
   - **What:** the load before the prime, the write-back only from
     the t = 65 s status onward, and resume by `gov_prime()` alone.
   - **Why:** card access cannot fit inside a field.
   - **Cost:** a held frame and sample during each stop, and about 2 s of
     pitch low by up to 2 % afterwards (C-SW2).
2. **The persistence design.**
   - **What:** in-place write-back through FatFs, guarded by the load-time
     cycle check, the bounded walk and the seam whitelist (with the
     directory-cluster refusal); write-back only on change.
   - **Why:** no allocation, and nothing on the card except the sectors the
     FAT maps to that file, plus its entry, can be written.
   - **Residual:** a chain cross-linked into another file's clusters would
     be overwritten.
   - **Cost:** a crash window, and a date that never changes.
3. **The placement in `src/hal/rpi4/`.**
   - **Why:** ADR-0008's own Consequences.
   - **Cost:** none. No new include directory.
4. **CONV-SD1**, the vendor-derived access workaround.
   - **Why:** one vendor comment names a defect that cannot be tested
     safely.
   - **Cost:** slower register writes at low clock.
5. **3.3 V, PIO, polled, no card-detect, no power switching.**
   - **Why:** the smallest correct driver.
   - **Cost:** cards requiring 1.8 V are refused, and stops are longer.
6. **FAT32 only and DD images only.**
   - **Why:** §6.5.
   - **Cost:** other formats are refused with a message.
