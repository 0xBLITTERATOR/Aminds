# ADR-0059 — The SD storage path: a disk image loaded and written back only while the machine is stopped

- **Status:** **RATIFIED by Francesco 2026-09-15 ("ratifico ADR-0059"), revision 7.** **AMENDED by Amendment A4 (ADR-0092, R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"):** in an image built with AMINDS_EXT_DRIVES the card has a first stop before the machine is composed (D3), one new f_read site and no new f_* name (D4), four load records (D5, D9), a second path /aminds/drives.txt (D6), and every connected drive persisted in the field it was written in (A2, A3; his W1 "a: tutti entro il campo (Recommended)"). Without the option the text below stands. The amendment is at the end of this file; dated notes at D3, D4, D5, D6, D9, A2 and A3.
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

> **[ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-25.]** Amendment A4 (ADR-0092 D3). In an image built with AMINDS_EXT_DRIVES the card has a FIRST stop before the machine is composed: kernel_main's Kickstart block, after am_fb_rpi4_init and am_audio_rpi4_init and before guest_run_kickstart, makes the mailbox read-backs, the as-found dump and am_sd_rpi4_init, then reads /aminds/drives.txt once (ADR-0092 D2, D3.1). No machine exists at that point, so this Decision's definition holds ("an interval in which no colour clocks advance and the card is read or written"); D3.3's placement sentence (the load stop in on_start, before the prime) holds for the load stop, which keeps its place and its part after the SD's initialisation (ADR-0092 D3.3). The SD lines and the [XD] line print before the Kickstart banner in such an image. Without the option this Decision stands as written.

> **[ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15 ("a: ratifico (Recommended)"); placed 2026-12-15.]** Amendment A4 (ADR-0092 D3) is widened: the card's first stop before the composition is in EVERY image with the Kickstart stage, not in XD images only (ks_card_stop, unconditional, then ks_rom_step reads the Kickstart ROM from /aminds/ROM/Kickstart_A500.ROM, ADR-0097 D5, KS-6.1). ks_storage_load drops its own first part (the read-backs, the dump, am_sd_rpi4_init) in every image; the SD lines print before the Kickstart banner in every image. The text above is not rewritten.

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

  > **[Annotated by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15 ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b").]** **In flip-core images the status line is still one physical line** (ADR-0084 D7.1, Amends row 14): ` vs: off` is replaced by the ` flip:` block; in every other image the status line is unchanged.
  > **[Annotated by ADR-0084 Amendment A-4 (R0582), RATIFIED by Francesco 2026-12-07 ("a: ratifico (Recommended)"); the late-field rule L1 ("L1: parte appena pulito"); placed 2026-12-07 at R0582's Gate 3.]** (A-4.6 row 9) The ` flip:` block gains ` fcl=` and ` fcmax=` after ` fph=`; still one physical line. The text above is not removed.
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

> **[ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-25.]** Amendment A4 (ADR-0092 D2.2, D4.3). The call list is unchanged in names and open modes: the configuration's read adds ONE f_read call site (tests/check_fatfs_call_sites.sh clause 5: f_read 2) and reuses open_read() and close_file(); the file's identity (am_storage_identify) adds no f_* call site. ADR-0060's register trigger "any new f_* call site" fires: R-XD-FATFS (the known-problems page re-read before the freeze).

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

> **[ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-25.]** Amendment A4 (ADR-0092 D4). Under AM_EXT_DRIVES the unit keeps FOUR load records (one per drive: the sectors, the clusters, the directory sector and its flag, the cluster size, `loaded`) in place of the one; am_storage_load_rec and am_storage_write_sectors_rec take a record 0..3 (outside: argument) and the unit-less entries are record 0; a load into record u discards record u only; the CONV-SD8 words are set and reset only by a load into record 0. am_storage_writeback and _span get no record variant (unreached from the Kickstart image) and stay record 0's. A file's identity is its first data cluster (am_storage_identify; ADR-0092 D4.3; R-XD-SAMEFILE).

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

> **[ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-25.]** Amendment A4 (ADR-0092 D2.1). A second path, /aminds/drives.txt on the same FAT boot partition, beside /aminds/disks/ and outside it, spelled once beside AM_STORAGE_DIR (AM_STORAGE_XD_CONFIG), in an image built with AMINDS_EXT_DRIVES only. The catalogue's walk never sees it.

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

> **[ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-25.]** Amendment A4 (ADR-0092 D4.1, D2.3). "ONE context" holds: one FATFS, FIL, DIR, FILINFO, path, med_lo/med_hi, run, walk buffer and line, each set by the call that uses it; under AM_EXT_DRIVES the context's load record becomes four (above, D5). The parser of /aminds/drives.txt is a portable HAL unit outside this file (src/hal/am_xd_config.c): it calls nothing.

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

## Amendment A1 (R0466) — the write path: CONV-SD5 splits, and a write call of more than one block becomes one CMD25 run

- **Status:** **RATIFIED by Francesco, 2026-09-17** (*"Ratifico A1 rev 2"*, then
  *"Ratifico"* for revision 3 the same day), **revision 3** — revision 3 carries
  one change only, and it **narrows** the amendment: Gate 3's transcription of
  A2 §3.7.1.1 steps (2)–(4) discharged Gate 2's condition C-3, so ratification item 2
  is unconditional, the pre-CMD12 *Command Inhibit (DAT)* wait is not performed
  for an Abort, and CONV-SD6′ stays at three waits. One blind Gate 2, PASS WITH
  CONDITIONS with **no blockers**;
  seven conditions and five minors, all verified and applied. **Gate 3 next.**

  **What he ratified**, in the amendment's own six points: CONV-SD5 splits into
  **CONV-SD5′** (1-bit bus and Default Speed, unchanged) and **CONV-SD9** — a
  write of more than one block becomes a counted **CMD25** with Auto CMD
  disabled, terminated by an **explicit CMD12 (Abort type)**, the DAT-line reset
  and CMD13 confirming `CURRENT_STATE == tran`, with reads staying CMD17; the
  **run-coalescing seam** without which CMD25 gains nothing on a `csize = 1`
  card; **CONV-SD6′**'s 1 s on **three** write-path waits — revision 3 removed
  the conditional fourth, Gate 3's transcription having shown that an Abort
  command does **not** wait *Command Inhibit (DAT)* at all (**A2 §3.7.1.1
  steps (2)–(4)**, and not §2.2.6 where A1 expected to find the rule); **H-1 registered with the board as its only discharge** — the
  gain is all or nothing, and no primary text quantifies it; the seam's deferral
  interpretation, with `CTRL_SYNC`'s comment inverting by design; and B and
  ACMD23 as registered fallbacks, ordered.

  *(The Gate 2 review history — every attempt, finding and disposition —
  moved to `releases/R0466_SD_Write_Speed/docs/adr_history.md` at R0466's Gate 5, per Francesco's standing rule that the
  ratified ADR text stays clean.)*

### A1.0 — Why this amendment is narrow by construction, stated before anything else

**CONV-SD5 is not a decision of this ADR.** *(Stated as a durable property at
Gate 2, condition C-1: revision 1 told the reader to run `grep -c CONV-SD5` and
expect **0**, which appending this amendment falsified — the count is now 12,
and CONV-SD6's is 7, every one of them inside A1 itself from line 689 onward.
The substance is unchanged and checkable: **no decision of the ratified body —
D1 through D10, the guards, CONV-SD1/2/3, the Register — names either
convention.**)* Before this amendment, `grep -c CONV-SD5` returned **0** in
`docs/adr/0059-sd-storage-path.md` and **4** in R0463's Gate 1 specification
(re-verified by the drafting session; Gate 0 §10). The same holds for
CONV-SD6: **0** here. Both are **approved specifications of a frozen release
— authority level 3** (§11.1), and their supersession therefore belongs in
R0466's own Gate 1 specification, where it is complete (§2 there).

So this amendment could have been dropped. It is not, for one reason: **the
release document promised an ADR amendment and a blind Gate 2 before
ratification**, and the promise is kept in **narrowed** form rather than
abandoned — five items, listed in A1.2 and nothing beyond them. What
ratification buys is that the convention change, the hypothesis it rests on,
and the two fallbacks are things Francesco has seen and accepted **before**
the board sitting that decides them, not after.

**Architectural significance: none that needs a fresh architecture pass.** No
new machine state, no HAL boundary change, no `src/machine/` edit, no new
register class, no third-party code (Gate 0 §8, §10). The blind Gate 2 this
amendment owes is the right and sufficient review.

### A1.1 — Why

**The bound this ADR's D7.6 owed was declared at ≤ 5 s and the board
measured 5.78 s** — `stop=5781233us`, **+15.6 %**. R0463's specification
names the consequence itself: *"A bound that is exceeded fires CONV-SD5's
trigger and C-SW1's trigger (a)"* (`R0463 specs:1199`). Both fired.

**The write is correct; only its cost is wrong.** The bytes on the card are
byte-identical to the host's reproduction of the same guest write, and
`unadf` 0.7.11a-7+b2 reads the guest's file out of them. Nothing about
correctness is reopened here.

**The deficit is structural, by measurement, not marginal:**

| quantity | value |
|---|---|
| bytes moved | 901,120 (1,760 sectors) |
| pure transfer, 1-bit at 25 MHz, framed | **0.288 s — 5 % of the stop** |
| command tokens, both pairs per sector | **≤ 23 ms — 0.4 %** |
| write cost per sector | **3,285 µs** |
| read cost per sector, same bytes, boot 1 | **461 µs** |
| ratio | **7.1×** |
| needed to come inside the bound | **≤ 2,841 µs/sector** — a 15.7 % reduction of the per-block program cost (444 µs against ≈ 2,820 µs) |

**Where the time goes, and this corrects a statement already committed.** It
is **not** the command tokens: it is the card's **per-block program cycle**.
Each CMD24 leaves the card in `prg`, busy on DAT0, and the next DAT-line
command cannot start until that clears (E-2). Sending the same bytes as one
counted CMD25 run is the primary sources' own answer to that (A1.3).

**And one fact defeats CMD25 on its own.** The reference card has **512-byte
clusters** — every board capture prints `clusters=1760` beside
`sectors=1760`, so `csize = 1` — and FatFs clips every direct data transfer
at the cluster boundary (`third_party/fatfs/ff.c:4165`, *"Clip at cluster
boundary"*). The one `f_write` of 901,120 bytes therefore reaches the seam as
**1,760 one-sector `disk_write` calls**, and CMD25 with a count of 1 *is*
CMD24. **The run coalescing is what makes the multi-block command reachable
at all**, which is why it is part of this amendment and not an
implementation detail.

### A1.2 — The decisions (five items, and nothing beyond them)

**1. CONV-SD5 becomes CONV-SD5′ + CONV-SD9.**

- **CONV-SD5′ (kept):** **1-bit bus and Default Speed.** ACMD6, CMD6 and
  CMD6 are never sent and the data clock stays ≤ 25 MHz *(CMD11 belongs to ADR-0059 D2 / CONV-SD3's signalling decision, not to CONV-SD5; Gate 2 minor M-1)*. *Trigger:* a stop
  bound exceeded **with the bus term measured as the dominant one** — which
  is not this finding (it is 5 %).
- **CONV-SD9 (new):** **a write call of more than one block is one counted
  CMD25 transfer over a coalesced run** — *Block Count Enable* set and the
  block count programmed, **Auto CMD disabled**, terminated by an **explicit
  CMD12** (R1b, Command Type **Abort**) after *Transfer Complete*, followed
  by the **DAT-line reset** A2 §2.2.6(3) requires after an Abort command and
  then the existing CMD13, **whose `CURRENT_STATE` must read `tran`**.
  - **A write call of exactly one block stays CMD24** (§6.5: CMD25 with a
    count of 1 is CMD24 with extra state).
  - **Reads stay CMD17, one block per command; CMD18 remains unsent.** Boot 1
    read the same 1,760 sectors in `stop=811242us`, 6.2× inside its bound.
  - *Trigger:* H-1, H-2 or H-3 refuted on the board; the **load** stop
    exceeding its own bound, which this convention does not address.

**2. CONV-SD6 becomes CONV-SD6′ for three waits.** 500 ms becomes **1 s** for
*Buffer Write Ready* (per block inside a run), the write's *Transfer
Complete*, and **CMD12's R1b busy**. **CMD7's R1b busy stays 500 ms**, as do
*Buffer Read Ready*, the read path's *Transfer Complete*, *Command Inhibit
(DAT)* and the inhibit wait before a clock stop. This is **per command, not a
global change** to the transfer timeout.

**3. H-1 is registered as a hypothesis whose only discharge is the board.**
*A CMD25 run over the image's data sectors is programmed by the card as a
stream, so the per-block program cycle stops serialising and the write-back
stop falls to ≈ 0.4–1.3 s.* **No primary text quantifies the gain** (A1.3),
so **the candidate does not fail gracefully**:

| outcome | measured stop | what it means |
|---|---|---|
| the card streams | **≈ 0.4–1.3 s** | H-1 confirmed; the bound is met with margin |
| the card does not stream | **≈ 5.76 s** | H-1 refuted; **nothing changes** — the rule removes ≤ 23 ms of command tokens and nothing else |

**There is no tuning knob** — the removed term is the
card's own behaviour, not the host's. **Fallbacks, in this order:** ACMD23
pre-erase, then alternative B (item 5).

**4. The seam defers, and a deferred failure is named by the phase it
surfaced in (I-seam, I-lba).**

- The seam keeps **one pending run** — a first LBA, a block count and a
  pointer into the medium — and appends a `disk_write` to it only when
  contiguous in **both** LBA and buffer address, and only when the buffer
  lies **inside the medium**. **Guard 2 runs first, per sector, on arrival,
  before any deferral:** a sector outside the whitelist refuses the
  write-back whether or not the run it would have joined is ever flushed.
  **D5 guard 2 is unchanged in substance**, and the whitelist keeps the
  independence D5 claims for it.
- **Five flush points, and no others:** a non-contiguous medium write; any
  window write (FatFs's own buffer — the directory entry); a `disk_read`
  overlapping the pending run; **`disk_ioctl(CTRL_SYNC)`**; and the disarm.
  **On a refusal path the pending run is discarded, not written** — the
  write-back is abandoned, and writing more of it would be the opposite of
  abandoning it.
- **`CTRL_SYNC` inverts, by design.** Its comment *"Nothing is buffered below
  this seam"* becomes false, the call becomes real work, and it returns
  `RES_ERROR` if the flush fails. This is the one place in the blast radius
  whose meaning inverts, and it is declared here rather than edited quietly.
- **Guard 5's phase note.** A device failure inside a flush is named by **the
  phase it surfaced in** — `write` inside `f_write`, `sync` inside `f_sync`,
  `close` at the disarm — which is R0463's existing rule (*"Guard 5 names the
  PHASE that failed"*, `am_storage_rpi4.c:898`) applied to a seam that now
  defers. **The documented shift:** a run's device failure can surface
  **later** than the `disk_write` that contributed its sectors. **D5's
  ratified text stays literally true** — one `f_write` of 901,120 bytes
  through FatFs, then `f_sync`, then `f_close` — and guard 5 still refuses
  the completion line.
- **`lba=` names the failing block (I-lba).** The refusal line's existing
  `lba=` field carries the LBA **the device failed at**, not the run's first,
  read through one addition to the injected block device
  (`uint32_t (*failed_lba)(void *dev)`, **may be NULL**, meaning "the run's
  first LBA"). The storage unit still includes no `am_sd_rpi4.h` (D9,
  ADR-0059 D9 (and ADR-0060 S3.4 as the adjacent family rule)). Over a 1,760-block run the difference between *"the run
  failed"* and *"block 1,412 failed"* is the difference between a readable
  capture and an unreadable one.

**5. Alternative B and ACMD23 are registered fallbacks, not work.**

- **ACMD23 pre-erase** (fallback #1) is *"will make a following Multiple
  Block Write operation faster"* by the primary text — and is **not taken
  here** because an early-terminated run leaves *"the content of the
  remaining write blocks … undefined"*, which turns this ADR's registered
  crash window from *partly old, partly new* into *partly undefined*.
- **B — write only the changed sectors** (fallback #2) is far more powerful
  in principle and is rejected **on evidence, not on cost**: the system has
  no change detector (`generation` counts changed **sectors** and carries
  **no location**, `src/machine/am_drive.c:418-433`), and — the reason it is
  registered rather than chosen — **it would break CONV-SD2's
  identical-layout swap.** D5 guard 1 accepts a card whose layout is
  identical, and whole-image write-back is what makes that harmless — **this amendment's own inference, not ratified text**. Writing
  only the changed sectors would leave every unchanged sector on the card as
  it found it, so a swapped identical-layout card would end up a **hybrid
  file** — part this image, part the card's — and the printed SHA-256 would
  stop describing the card. **B therefore touches ratified text (CONV-SD2,
  D5) and would need its own ADR amendment**, which is precisely why it is
  registered with a trigger instead of built here.

**Three Gate 1 decisions recorded here because a reader must be able to check
them**, and because each could have been made silently:

1. **`state-not-tran` is the 26th block-device code**, named separately.
   `CURRENT_STATE` is an **S-type** field, which the existing R1 error mask
   `0xFDF98008` neither covers nor should (R0463 `:534-535`: *"The S-type
   bits are not checked (for example CURRENT_STATE …)"*). **Folding it into
   the E-bit code `card-status` would make a capture say something false** —
   it would report a card-reported error where the card reported none.
2. **`failed_lba` on the injected block device**, so `lba=` names the failing
   block over a 1,760-block run (I-lba above).
3. **`runs=<n>` on the `written` line**, counting **every device write call
   made during a write-back**. **Pre-declared: 2** on the board — one run of
   1,760 data blocks and one directory-sector write at `f_sync` — against
   **1,761** without this release. One integer separates *"the coalescing
   happened and the card did not stream"* from *"the coalescing did not
   happen"*, and those two have different fallbacks.

### A1.3 — Why these rules, source by source

**Provenance of every citation below, stated plainly.** Each is **R0466's
Gate 0 record's own reading, carried unchanged with its section, page
(**PDF page [printed page]**) and short identifying quote**, and tagged with
that record's evidence number (E-1…E-10). **This session could not re-open
the two SD Association PDFs**: they are git-ignored binaries in
`docs/references/`, and this host has no PDF text tool (`pdftotext`,
`mutool`, `pdfgrep` and `pypdf` are all absent) and no `pdftoppm`, which the
file reader needs to render pages. **No citation in this amendment was
composed here.** PL = *Physical Layer Simplified Specification 9.10*; A2 =
*SD Host Controller Simplified Specification Part A2 4.20*. **Neither is ever
committed**, and neither is reproduced at length.

**1. The direction is primary-source text; the size is not** (E-2, E-3).

- Normative: *"Multiple block write command shall be used rather than
  continuous single write command to make faster write operation"* (PL p. 80
  [54]).
- The mechanism: *"The card may provide buffering for block write. This means
  that the next block can be sent to the card while the previous is being
  programmed. If all write buffers are full … the DAT0 line will be kept low
  (BUSY)"* (PL p. 77 [51]).
- The host side of the cost: *Command Inhibit (DAT)* follows *DAT Line
  Active*, cleared only *"When the SD card releases write busy of the last
  data block"* (A2 p. 70 [57]). **Every single-block write therefore
  serialises one full program cycle.**
- **The gap is documented, not unread:** PL's Table 4-59 *Timing Values* and
  **§4.1 step 6 (`:521-548`) is superseded too** *(Gate 2, condition C-2)*: the
frozen response check is a **closed list** — *"Response check, for R1 and R1b
(CMD55, CMD7, CMD17, CMD24, and §4.3's CMD13)"* — and its DAT-line-reset clause
names only CMD17 and CMD24. R0466's specification routes **CMD25 and CMD12**
through that check while calling it unchanged; under §11.1 both files are
level 3, so without this row the frozen enumeration would still govern and
would contradict the new error path — the path that decides whether a
card-reported error inside a 1,760-block run is caught at all. The list extends
to CMD25 and CMD12; the DAT-line-reset clause extends to CMD25.

§4.12.3's data-write timing diagrams are *"Removed in the Simplified
  Specification"* (PL p. 162-163 [136-137]). **That is why H-1 is a
  hypothesis and why only the board discharges it.**

**2. CMD25 and CMD12 are admissible under the existing posture,
unconditionally** (E-1). CMD25 is class 4, **Mandatory** for memory cards
(PL Table 4-25, p. 131 [105]: *"Continuously writes blocks of data until a
STOP_TRANSMISSION follows"*); CMD12 is class 0, Mandatory, R1b. State
transitions (PL Table 4-35, p. 140 [114]): CMD25 `tran → rcv`; CMD12
`rcv → prg`, then `prg → tran` — which is what the CMD13 state check
observes.

**3. Nothing conditions a block-write command on bus width or speed mode**
(Gate 0 §2, E-1). PL p. 35 [9] states the opposite for the mechanism that
matters: busy and the CRC status are on DAT0 *"regardless of the number of
data lines used"*; ACMD6 is the only bus-width mechanism (PL §4.3.1). **So
CONV-SD3 and both surviving clauses of CONV-SD5 are untouched by CONV-SD9** —
the two changes are independent, and that independence is the reason
CONV-SD5 can be split rather than replaced.

**4. How a counted multi-block PIO write is programmed** (E-4, A2 §3.7.2.1,
p. 184-185 [171-172]): Block Size 512, Block Count N, Transfer Mode with
*Multi/Single Block Select* and *Block Count Enable* set; then **per block**
wait *Buffer Write Ready*, clear it, write the block, *"Repeat until all
blocks are sent"*; then wait *Transfer Complete*. **CONV-SD1's shadowing
order does not change — only the values written do.**

**5. *Transfer Complete* fires at the end of the counted transfer without any
CMD12** (E-5: A2 p. 93 [80], p. 69 [56], p. 70 [57]), and nothing conditions
it on Auto CMD12. This is **H-2**, a register meaning, discharged by the
board's first run.

**6. Why an explicit CMD12 and not the alternatives** (E-6):

| way to end a CMD25 | why not |
|---|---|
| **Auto CMD12** | needs the *Auto CMD Error* interrupt, which `AM_SD_ERROR_STATUS_EN = 0x00FF` masks out (`src/hal/rpi4/am_sd_rpi4.h:204`), plus a new status register and a new recovery flow |
| **CMD23** (set block count) | **card-optional** (SCR[33]), needs a new ACMD51 data read to discover, and *"If another command follows CMD23, set block count is canceled"* — fragile against this driver's CMD13 discipline |
| **explicit CMD12** | one command through the **existing** R1b path, one DAT-line reset, one state check. **The smallest change** (§6.5) |

**7. Why the error path must extend** (E-7). Across blocks the error
semantics change: on a CRC failure *"all further transmitted blocks (in
multiple block write mode) will be ignored"* (PL p. 79 [53]), and *"Host
needs to issue CMD12 if any error is detected in the CMD18 and CMD25
operations"* (PL p. 199 [173]). R0463's error path stops at A2 §3.10.1 steps
(8)–(9); a run that fails at block *k* leaves a card still inside a
multi-block write, which step (9) alone does not take out. **Steps (10)–(15)
therefore run for a data command.** Their **text is transcribed at Gate 3
beside the code**, section number for section number, exactly as R0463 §1.1
requires of every A2 field: Gate 0 establishes that the steps exist and what
they are for, and does not quote them. **Writing their substance here from
memory would be fabrication (§6.4).**

**8. Why 1 s, and only for three waits** (E-8, E-3). Inside a run, the
per-block buffer-ready wait now contains the **previous block's block-gap
busy**, which PL §4.6.2.2 bounds at **250 ms**; the last block's busy and the
busy after CMD12 are bounded at **500 ms** for SDXC — and the same section
tells hosts to exceed that figure: *"It is strongly recommended for hosts to
implement more than 500ms timeout value."* **CONV-SD6's 500 ms therefore sits
exactly on the boundary the PL says to exceed**, which is a timeout waiting
to fire on a slow but healthy card.

**9. FatFs already defines the flush point for a write-behind lower layer**
(E-10, and re-verified in the pinned source by the drafting session):
`sync_fs` writes the directory window, then calls `disk_ioctl(CTRL_SYNC)`
under the comment *"Make sure that no pending write process in the lower
layer"* (`third_party/fatfs/ff.c:1147`). **The deferral is not an invention
at this seam; it is the shape FatFs's own interface anticipates**, which is
why I-seam can keep D4's call list and D5's text untouched.

**10. The wait hook keeps N = 1** (E-9). Under PIO the driver returns to its
own loop for every block, so the hook runs after every block exactly as it
does today; only DMA would skip it, and *"PIO only"* excludes DMA. **D3's
analysis stands and is not reopened** — this is a correction to a premise
written before the research, not a change.

**11. Hypothesis-grade cross-checks, never code donors** (ADR-0060 S4, Gate 0
§5). U-Boot's `mmc_write.c` / `bcm2835_sdhci.c` take exactly this shape on
this controller — single block below two, otherwise multi-block, then an
explicit `STOP_TRANSMISSION` (R1b) and CMD13 polling — and carry
`SDHCI_QUIRK_BROKEN_R1B` on this SoC, **which is a reason the CMD13 after
CMD12 stays**. The vendor's `sdhci-iproc.c` forces Auto CMD12 for multi-block
**reads** on this controller class, which is a reason **not** to touch the
read path. Neither is authority; both are recorded as hypothesis-grade.

### A1.4 — Hypotheses and conventions

**Hypotheses.**

| id | statement | grade | discharged by |
|---|---|---|---|
| **H-1** | a CMD25 run over the image's data sectors is programmed as a **stream**, bringing the stop to ≈ 0.4–1.3 s | the **direction** is primary-source text (PL p. 80 [54]); the **size** is nowhere in either specification (PL p. 162-163 [136-137]) | **the board only**: ≤ 5 s confirms, > 5 s refutes → ACMD23, then B |
| **H-2** | EMMC2 raises *Transfer Complete* at the end of a counted multi-block PIO write with Auto CMD disabled, and accepts a subsequent CMD12 | register meaning, A2 (E-5) | the board's first run; a timeout at step CMD12 |
| **H-3** | the card leaves `prg` for `tran` within 1 s of CMD12, so CMD13 reads `tran` | PL Table 4-35 gives the transition, not its duration | the board; `state-not-tran` on a card that works elsewhere |

**Conventions and interpretations.**

| id | statement | class | trigger |
|---|---|---|---|
| **CONV-SD5′** | 1-bit bus and Default Speed (CONV-SD5's surviving clauses) | convention | a stop bound exceeded **with the bus term measured as dominant** |
| **CONV-SD9** | multi-block writes over coalesced runs; explicit CMD12 (Abort), DAT-line reset, CMD13 state check; **reads stay single-block** | convention | H-1/H-2/H-3 refuted; the **load** stop exceeding its bound |
| **CONV-SD6′** | 1 s for *Buffer Write Ready*, the write's *Transfer Complete* and CMD12's busy; everything else keeps 500 ms | convention | a timeout on a card that works elsewhere |
| **I-seam** | the seam defers medium-buffer writes into runs and flushes at five points; guard 2 runs **on arrival, before deferral**; a pending run is **discarded** on a refusal path | interpretation | FatFs changing `sync_fs`'s order; a refusal Francesco cannot read back to a block |
| **I-abort** | the CMD12 following a **completed** run carries Command Type **Abort** and is followed by a DAT-line reset | interpretation | a board observation that the reset disturbs the next command |
| **I-lba** | the block device reports the LBA it failed at and the seam prints it; `failed_lba` NULL means the run's first LBA | interpretation | a refusal line naming a block that did not fail |
| **`state-not-tran`** | the 26th block-device code, named **separately** from `card-status` because `CURRENT_STATE` is S-type | interface | the code reported on a card that works elsewhere |

**Two consequences of CONV-SD6′ and CONV-SD9, disclosed here rather than
discovered later.**

1. **A run has no aggregate bound.** With a per-block wait of 1 s, a
   pathological card could hold a 1,760-block run far beyond any stop bound —
   as it could already at 500 ms per block under R0463. Nothing in A1 adds a
   watchdog, and **that is stated, not fixed**: the machine is stopped for the
   duration either way, and a bound would be a new mechanism this release has
   no evidence to size.
2. **A failed transfer can leave a run partly programmed** — the same class as
   this ADR's already-registered crash window, now reachable by a card error
   as well as by power loss, and healed by the next successful write-back
   exactly as today.

### A1.5 — Acceptance (R0466's Gate 1 §6 defines; its Gate 4 runs)

**Host, in `verify`** — and only what the objective needs (Francesco's
standing rule: no test that serves no real objective; nothing here re-proves
R0463's 141 storage and 540 driver checks, all of which are re-run
unchanged):

- the fake controller gains a **Block Count it honours**, **per-block *Buffer
  Write Ready***, ***Transfer Complete* after the last block with no Auto
  CMD12** — which is what makes **H-2 testable on the host as a register
  meaning** — and a **CMD12 R1b** with a settable `CURRENT_STATE`;
- a 3-block write issues **one CMD25, not three CMD24s**; a 1-block write
  still issues **CMD24 and no CMD12**; every expected register word is
  **computed from the header's own transcribed bit macros, never hard-coded**;
- CMD12 carries **Abort** and is followed by a **DAT-line reset** and **one
  CMD13**; a `CURRENT_STATE` other than `tran` fails as **`state-not-tran`**
  with **no retry**; an error injected at block *k* names block *k*'s LBA and
  writes no further block;
- **reads are untouched** (`count[18] == 0` everywhere);
- **one host image with `csize > 1`**, because the multi-sector seam paths
  have **never** been exercised — all three existing images are built `-s 1`,
  so every `disk_read` and `disk_write` the suite has ever made carried one
  sector;
- the coalescing itself: a contiguous image produces **one** device call of
  **1,760 blocks**; a fragmented one **one call per fragment**, in file order;
  the directory write is its own call, after the data; `runs=` equals the
  number of calls; a deferred failure is named by its phase with the right
  `lba=`, and with `failed_lba` NULL names the run's first; **`CTRL_SYNC`
  flushes**.

**Board — Francesco's, and his alone.** R0463's boot 2 exactly as run on
2026-09-16, from a freshly prepared working copy, **the capture held open
until `storage: written` appears**: (1) the stop **≤ 5 s**, the bound R0463
declared before boot 2, **unchanged and not renegotiated**; (2) the medium
**byte-identical** to the host's reproduction (`sha256=cf24d764…63637`);
(3) **`unadf` reads the guest's file out of the card**; (4) **`runs=` on the
written line, reading 2**. Comparability is declared, not assumed: same
image, same startup-sequence edit, same guest write of 8 changed sectors, so
the stop figures are directly comparable and the medium hash is the control
that says so.

| reading | H-1 | H-2 | H-3 | consequence |
|---|---|---|---|---|
| stop ≤ 5 s, `runs=2`, hash matches | **confirmed** | confirmed | confirmed | the bar is met |
| stop ≈ 5.8 s, `runs=2`, hash matches | **refuted** | confirmed | confirmed | the card does not stream → **ACMD23**, then **B** |
| a timeout at step CMD12 or CMD13 | — | refuted / — | — / refuted | I-abort or H-3 is wrong: the rule, not the card |
| `runs=1761` | — | — | — | the coalescing did not happen: a seam defect, not a card finding |

**One classification this table does not carry, and it is owed to the board
run sheet:** `runs=` between 2 and 1,761 means **the working copy's file is
fragmented on the card**, not that anything failed — the expected reading is
*f* + 1 for *f* fragments. The storage unit already records the load-time
cluster sequence, so **the expected figure can be read from the load capture
before the sitting** rather than guessed at it. Registered as owed (A1.7).

**Nothing about the board step is performed, simulated or anticipated by any
session.** The release stops cleanly at it.

### A1.6 — Alternatives considered (§7.5)

| # | alternative | why not, and what would reopen it |
|---|---|---|
| **A-direct** | issue CMD25 in the block device without coalescing at the seam | **gains nothing on this card**: `csize = 1` makes every `disk_write` one sector, and CMD25 with a count of 1 *is* CMD24 |
| **A-seam with the deferral above the seam** | let FatFs see a write-behind buffer | it would amend **D5's** *"one `f_write` … through FatFs"* and **D4's** call list. Kept below the seam so both stay literally true |
| **ACMD23 pre-erase** | *"will make a following Multiple Block Write operation faster"* (PL p. 80 [54]) | an early-terminated run leaves the remaining blocks *"undefined"* — the crash window becomes *partly undefined* instead of *partly old, partly new*. **Registered as fallback #1** if H-1 fails |
| **B — write only the changed sectors** | ~99 % of the stop could vanish (the guest touched 8 sectors) | no change detector exists (`generation` carries no location), and it would make CONV-SD2's identical-layout swap produce a **hybrid file**. **Registered as fallback #2**, and it needs its own ADR amendment |
| **CMD23 / Auto CMD12** | other ways to end a CMD25 | card-optional (SCR[33], needs ACMD51) and a new error-status register plus recovery flow, respectively. **Registered, not built** |
| **C — 4-bit bus (ACMD6); D — High Speed (CMD6)** | more bandwidth | **confirmed rejected on the measurement**: they scale the **0.288 s** bus term, 5 % of the stop, against a 0.78 s deficit |
| **E — raise the bound to 6 s** | make the number fit | rejected: Francesco's numeric-trigger rule allows a recorded one-off exception for an **occasional** deficit. This one is **structural**, so the exception does not apply — it would be moving the target |
| **Drop the amendment entirely** | CONV-SD5 is level-3 text, so nothing here strictly needs ratifying (A1.0) | the release document promised an amendment and a blind Gate 2. Kept, narrowed — so that H-1 and the two fallbacks are accepted **before** the sitting that decides them |

### A1.7 — Register

**Where these rows go:** the **active** milestone register —
`PLATFORM_INPUT_MILESTONE_STATE.md`, *"Register — the rows this milestone
owns"* — at R0466's Gate 5. Not this ADR's own Register table above, whose
rows are unchanged, and not any closed milestone file.

| id / item | class | owner | trigger / discharge |
|---|---|---|---|
| **H-1** (the run is programmed as a stream) | hypothesis | Platform Input | the board: ≤ 5 s confirms, > 5 s refutes → ACMD23, then B |
| **H-2** (*Transfer Complete* on a counted transfer, then CMD12 accepted) | hypothesis (register meaning) | Platform Input | the board's first run; a timeout at step CMD12 |
| **H-3** (`prg → tran` within 1 s of CMD12) | hypothesis | Platform Input | the board; `state-not-tran` on a card that works elsewhere |
| **CONV-SD9** | convention | Platform Input | H-1/H-2/H-3 refuted; the load stop over its bound |
| **CONV-SD5′** | convention | Platform Input | a stop bound exceeded with the bus term dominant |
| **CONV-SD6′** | convention | Platform Input | a timeout on a card that works elsewhere |
| **I-seam**, **I-abort**, **I-lba** | interpretations | Platform Input | as A1.4 |
| **`state-not-tran`**, the 26th code | interface | Platform Input | the code reported on a card that works elsewhere |
| **ACMD23 pre-erase** | registered fallback #1 | Platform Input | H-1 refuted on the board |
| **B — write only the changed sectors** | registered fallback #2 (needs its own ADR amendment: CONV-SD2, D5) | Platform Input | H-1 refuted **and** ACMD23 insufficient; a release needing frequent write-backs |
| **CMD23 / Auto CMD12** | registered, not built | Platform Input | a card or controller that refuses the explicit CMD12 |
| A run left **partly programmed** by a card error | residual | Platform Input | an image found damaged after a refused write-back |
| **No aggregate bound on a run** (1 s per block × up to 1,760) | disclosure | Platform Input | a stop that never returns on a failing card |
| `csize = 1` on the reference card and on R0463's three host images | fact, recorded | Platform Input | discharged by R0466's fourth host image |
| **The board's expected `runs=`, read from the load capture** (2 if contiguous, *f* + 1 if fragmented) | owed | R0466 board run sheet | the sitting |
| **A2 §3.10.1 steps (10)–(15)**: numbers established at Gate 0, **text transcribed at Gate 3** | owed | R0466 Gate 3 | Gate 3 |
| **A2 §2.2.6 Command Type field**, transcribed at Gate 3 — **including whether an Abort command waits *Command Inhibit (DAT)*** | **DISCHARGED at Gate 3, and it closed the question the other way**: the rule is not in §2.2.6 at all but in **§3.7.1.1 steps (2)–(4)**, which send an Abort past that wait. CONV-SD6′ stays at three waits; ratification item 2 is unconditional | R0466 Gate 3 | — |
| **The DAT-line reset after an error is required by A2 §3.8.2**, not by §2.2.6(3) as A1's revision 2 cited it | transcription corrected at Gate 3 | Platform Input | a re-reading of A2 that contradicts §3.8.2 |
| **I-abort2 — A2 §3.8.1 prescribes a SECOND CMD12+CMD13 attempt after a failed abort; this release deliberately makes none** (no-retry: a second attempt on a card that has already failed to abort cannot be distinguished, from the host side, from the first having worked) | interpretation, declared | Platform Input | a board capture where an abort fails and the single attempt leaves the card outside `tran` |
| The 14-mutation run of `check_r0463_clauses_bite.sh` after the spelling check's three changes (I-SD21's trigger) | owed | R0466 Gate 5 | Gate 5 |

### A1.8 — What Francesco is asked to ratify

**Six points. Each is complete here; none needs the sections above to be
read first.**

1. **CONV-SD5 splits into CONV-SD5′ and CONV-SD9.**
   - **What:** the 1-bit bus and Default Speed **stay** (CONV-SD5′). The
     third clause — *no multi-block commands* — is **replaced**: a write call
     of more than one block becomes **one counted CMD25 run** over sectors
     the storage seam has coalesced, ended by an **explicit CMD12** (Abort
     type), a **DAT-line reset**, and the existing **CMD13, which must now
     read `CURRENT_STATE == tran`**. One-block writes stay CMD24. **Reads are
     untouched** (CMD17; CMD18 stays unsent).
   - **Why:** the primary text is normative on the direction — *"Multiple
     block write command shall be used rather than continuous single write
     command to make faster write operation"* — and **nothing in either
     specification conditions a block-write command on bus width or speed
     mode**, so the two halves are genuinely separable.
   - **Alternatives:** Auto CMD12 (a new error-status register and recovery
     flow); CMD23 (card-optional, needs ACMD51, cancelled by any following
     command); 4-bit or High Speed (they scale 5 % of the stop).
   - **Cost:** one new command, one new step, one new error code, one new
     error field; a ~60-line deferral in the seam. **No new machine state, no
     `src/machine/` change, no third-party code.**
2. **CONV-SD6′: 1 s for three write-path waits.** *(Made conditional at Gate 2
   as condition C-3; the condition is DISCHARGED and this item is
   unconditional — revision 3, ratified 2026-09-17.)* **The pre-CMD12
   *Command Inhibit (DAT)* wait is not performed at all**, because CMD12 here
   is of **Abort** type by CONV-SD9's own decision and **A2 §3.7.1.1
   steps (2)–(4) send a command of that type past the *Command Inhibit (DAT)*
   wait**, step (3) being the one that skips it. The
   question A1 deferred to Gate 3's transcription — whether an Abort waits that
   inhibit — is therefore answered **no**, and the text that governs it is
   **§3.7.1.1 steps (2)–(4), not §2.2.6**, which is where A1 expected to find it.
   Two consequences follow and both narrow this amendment rather than widen it:
   the conditional fourth wait **does not arise**, so CONV-SD6′ stays at three;
   and the risk A1 disclosed while the question was open — a false
   `dat-inhibit-timeout` on a slow-but-healthy card — **cannot arise either**,
   there being no such wait to time out. The last block's program busy, which
   was the reason the question mattered, is covered by the write's
   *Transfer Complete* and by CMD13's confirmation that the card has reached
   `tran`. The three are
   *Buffer Write Ready* per
   block, the write's *Transfer Complete*, and CMD12's busy. **CMD7's busy
   and every read-path wait stay 500 ms.**
   - **Why:** PL §4.6.2.2 bounds the block-gap busy at 250 ms and the last
     busy at 500 ms, and tells hosts to exceed that figure: *"It is strongly
     recommended for hosts to implement more than 500ms timeout value."* The
     current 500 ms sits **exactly on the boundary the specification says to
     exceed**.
   - **Cost:** a genuinely stuck card is waited on twice as long per block,
     and a run carries no aggregate bound (disclosed, not fixed).
3. **H-1 is registered as a hypothesis, and this release does not fail
   gracefully.**
   - **What:** that the card programs a CMD25 run as a **stream**. **No
     primary text quantifies the gain** — PL's Table 4-59 *Timing Values* is
     *"Removed in the Simplified Specification"*.
   - **Therefore:** either the card streams and the stop falls to **≈ 0.4–1.3
     s**, or it does not and **nothing changes** (the rule removes ≤ 23 ms of
     command tokens, 0.4 %). There is no partial credit and nothing to tune.
   - **Only the board discharges it.** The host suite can prove the right
     commands are issued in the right order over runs of the right length; it
     cannot prove the card is faster, and it is never asked to.
   - **What is being accepted:** a release that may deliver the whole gain or
     none of it, with the fallbacks named in advance — **ACMD23 pre-erase
     first, then B**.
4. **The seam defers, and a deferred failure is named by the phase it
   surfaced in.**
   - **What:** contiguous medium writes accumulate into one pending run,
     flushed at five points; **guard 2 still checks every sector on arrival,
     before any deferral**; a pending run is **discarded**, never written, on
     a refusal path; **`disk_ioctl(CTRL_SYNC)` inverts** — its *"nothing is
     buffered below this seam"* becomes false and the call becomes real work;
     and `lba=` now names **the block the device failed at**, over runs of up
     to 1,760 blocks.
   - **Why it is needed at all:** the reference card has **512-byte
     clusters**, so FatFs hands the seam **1,760 one-sector writes** and CMD25
     without coalescing would be CMD24 with extra steps.
   - **§24.2 is invoked** for this and for the command-sequence change: both
     redefine behaviour validated on the board and in R0463's host suite, and
     the redefinition is declared rather than made quietly.
   - **Cost:** one documented shift — a run's device failure can surface
     **later** than the `disk_write` that contributed its sectors. **D5's
     ratified text stays literally true** (one `f_write` of 901,120 bytes,
     then `f_sync`, then `f_close`), D4's call list is unchanged, and guard 5
     still refuses the completion line.
5. **B and ACMD23 are registered fallbacks, not work.**
   - **ACMD23** would make a following multi-block write faster by the
     primary text, but an early-terminated run leaves the remaining blocks
     *"undefined"* — worse than the registered crash window. **Trigger:** H-1
     refuted on the board.
   - **B — writing only the changed sectors** is the powerful option and is
     **not chosen**, on evidence: the system has no change detector, and B
     would make **CONV-SD2's identical-layout swap produce a hybrid file**
     (part this image, part the card's) and the printed SHA-256 stop
     describing the card. **That is ratified text, so B would need its own ADR
     amendment.** **Trigger:** H-1 refuted **and** ACMD23 insufficient.
6. **Three decisions R0466's Gate 1 made, recorded so they can be checked:**
   - **`state-not-tran` is a 26th device code**, not folded into
     `card-status`: `CURRENT_STATE` is an **S-type** field that the R1 error
     mask deliberately does not cover, and folding it in **would make a
     capture say the card reported an error when it did not**.
   - **`failed_lba` on the injected block device** (NULL permitted, meaning
     the run's first LBA), so a refusal over a 1,760-block run names the
     failing block.
   - **`runs=<n>` on the `written` line**, counting every device write call,
     **pre-declared as 2** on the board against **1,761** without this
     release — the one integer that separates *"the coalescing happened and
     the card did not stream"* from *"the coalescing did not happen"*.

**What ratification buys:** the write-back's cost is attacked where the
measurement says it lives — the card's per-block program cycle, 95 % of the
stop — using the mechanism the primary specification names for exactly this
purpose, with the correctness R0463 proved on real hardware kept intact and
re-checked by the same three criteria.

**What it costs:** a hypothesis this project cannot discharge without the
board, on a release that returns either the whole gain or none of it; a seam
that defers, so one class of failure surfaces one phase later than it does
today; and a doubled per-block timeout. **If that trade is not one Francesco
wants made on this evidence**, the alternative is to leave the bound
exceeded and registered — the write is correct either way — until ACMD23 or
B is built instead.

---

## Amendment A2 (R0479, R0480) — the card is touched when the guest's data needs it, not on a schedule

> **[ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-25.]** Amendment A4 (ADR-0092 D6). Per drive: every connected drive's write-through runs at the field boundary in unit order, DF0 first, each drive written in a field reaching the card in that field (his W1 "a: tutti entro il campo (Recommended)", confirmed on the corrected cost: about 5.4 ms for two commits after recent ones; 181-333 ms for a first commit after idle, the card's or each file's, unsourced; R-XD-PERSIST).

> **RATIFIED by Francesco, 2026-09-21**, after being shown in plain terms what
> each release is: R0479 is the disk change he had already used on the board
> that day, R0480 is the answer to his own question about switching off after
> writing. He ratified knowing that **write-through has not yet worked on the
> board** (A2-W2).
>
> *Recorded rather than glossed: this amendment did not exist until he asked
> what he was being asked to ratify. The release documents had twice said "his
> to ratify" without producing the thing to ratify.*

### A2.1 — What D3 decided, and what it could promise

D3 defines a **stop point** — *"an interval in which no colour clocks advance
and the card is read or written"* — and places exactly two of them: the **load**
inside `ks_on_start` before `gov_prime`, and the **write-back** from
`on_status`, from t = 65 s onward. From those two placements it derives the
guarantee that carries the rest:

> *"The window **[prime, t = 60 s] never contains a stop**."*

That window is where ADR-0056 D8 measures audio delivery. D3 could promise it
because both stops sit at fixed, known points.

### A2.2 — Why it must change: powering off lost the guest's data

Measured from the code, not argued:

| when | what reached the card |
|---|---|
| **t < 65 s** | **nothing, ever** (`AM_KS_WRITEBACK_FIRST_SECONDS = 65`, held above the D8 run end by a `_Static_assert`) |
| **t ≥ 65 s** | only at the **second consecutive quiet 5-second status** (`due()` needs `prev.quiet && cur.quiet`, `prev.generation == cur.generation`, `generation != mark`) |
| **during a write burst** | **nothing**, for its whole duration: the generation keeps moving, so the equality never holds |

There was **no shutdown, no sync and no indicator**. Switching off lost whatever
had not reached the card, and nothing said what that was.

**This is less safe than the machine being modelled.** On an A500 the head
commits within a rotation and the medium *is* the persistent thing. Here the
medium is RAM and the card is the only persistence: a write cache with no flush.

**And the 65-second hole existed to protect a MEASUREMENT.** §7.3 ranks
Historical Fidelity and Architectural Correctness above Reproducibility; losing
a user's data to keep an audio benchmark clean inverts that order.

**A host-side flush key was proposed and REJECTED by Francesco** — *"deve essere
come una vera Amiga"*. He was right: a sync key is an emulator concept, and it
does not fix the defect but moves it onto the user as a ritual the real machine
never had.

### A2.3 — The decisions

1. **WRITE-THROUGH REPLACES THE SCHEDULE.** When the guest commits a track, the
   sectors it changed reach the card **within one field**. No threshold, no
   quiet-sample rule, no window.
2. **The commit point is the model's own and is not moved.** `end_run()` decodes
   the write span into the medium, and ADR-0061 D5.2's list of what ends a run
   is precisely when a real drive has finished committing. **Nothing in
   `src/machine/` changes.**
3. **The HAL finds the changed sectors by COMPARISON, not by notification.** A
   shadow copy of the medium is compared per 512-byte sector when, and only
   when, `generation` moves — which `decode_sector` advances only if a byte
   really changed. It cannot drift if the model's commit points ever change.

> **[Amendment A2 to ADR-0068 (R0525), RATIFIED by Francesco 2026-10-04.]** **The shadow's role is split in two**: the **published mirror**, which the machine half compares with the live medium, still per 512-byte sector and only when `generation` moves, at the field boundary; and **the card's image** (`card_img`, host-owned), which the host half compares with the mirror before it writes a sector. The host half writes the card **from the mirror**, not from the live bytes (A2.D2). A2.3 (3)'s mechanism and its "cannot drift" property are kept, and "the card's shadow" of A2.3 (5) below is `card_img`.

4. **`am_storage_writeback` becomes one case of `am_storage_writeback_span`**,
   with every guard, the whitelist, the seam and the ordering unchanged.
5. **Guards 3 and 4 (CONV-SD8) belong to the PERIODIC policy alone.** They
   demand two consecutive quiet samples with an unchanged generation — the rule
   *"write when the guest has stopped writing"*. Write-through's rule is the
   opposite, *"write because the guest just wrote"*, and the two cannot both
   hold. The span path carries its own, stronger precondition: the caller has
   **compared** the medium against the card's shadow sector by sector, where
   `due()` only infers change from a counter.

> **[Amendment A2 to ADR-0068 (R0525), RATIFIED by Francesco 2026-10-04.]** The precondition is kept as **two comparisons in two halves**: the machine half compares the live medium with the mirror (when `generation` moved), and the host half compares **the mirror — which equals the live medium at the boundary where it compares — against the card's image** before it writes a sector; "the medium" the host half compares is the published mirror, "the card's shadow" is `card_img`, and the caller that compared is the unit's `persist`, not the driver (A2.D2; spec §1.4 I8).

6. **A THIRD STOP POINT EXISTS, at a moment the user chooses** (R0479's disk
   change, Ctrl + Left-Amiga + Left-Alt). It performs eject → write-back →
   load → insert, in **that order**, because `am_drive_insert` refuses over a
   present medium precisely so *"the outgoing diskette's pending track is
   decoded into the image the caller is about to write back"* (ADR-0061 D6).
   Writing the card before ejecting would write the image **without the guest's
   last track**.

   > **[Annotated by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17 ("R0564: ratifico; tutte a»." as received; every question answered (a)).]** **The disk menu is a second trigger of the same stop** (ADR-0086 D7, Amends row 25): the same eject, write-back, load and insert, in the same order, with the diskette named by the menu. No new stop point, no rescan (ADR-0086 D6.3).

> **[Amended by ADR-0071 (R0529), RATIFIED by Francesco 2026-10-04.]** **The order stands; the insert is made N boundaries after the load.** (The refusal is ADR-0059 A3.2 (6)'s, below.)

7. **D3's stop-free window is NO LONGER GUARANTEED, and the measurement says
   so.** A swap in the first minute is counted and the D8 block prints
   `D8 CONTAMINATED: n disk change(s) …  THIS READING IS NOT COMPARABLE WITH ONE
   TAKEN WITHOUT A SWAP.` Refusing the swap inside the window was rejected: a
   demo that wants disk 2 in its first minute must be able to have it.
8. **Every resume is `gov_prime()` and nothing else**, exactly as D3's own stop
   already does.

### A2.4 — What this retires

`AM_KS_WRITEBACK_FIRST_SECONDS`'s hole, the two-quiet-sample rule as the *only*
route to the card, CONV-SD5's timer as a data-safety mechanism, and the
flush-hotkey proposal of the same morning. **The periodic write-back is kept as
a backstop** and is not removed by this amendment.

### A2.5 — Why it is affordable only now

| | before R0466 | after R0466 (frozen 2026-09-17) |
|---|---|---|
| whole-image write-back, on the board | **5.78 s** | **0.53 s**, `runs=15` not 1,761 |
| cost per sector | **3,285 µs** | **~300 µs** |
| one track = 11 contiguous sectors | **36 ms** | **a few ms** |
| audio queue (`TARGET_FILL` 2304 pairs at ~55,722/s) | **41 ms** | **41 ms** |

**Proposed a week earlier this would have emptied the audio queue on every
track** and pinned the resample step at its −2 % clamp. R0466 was opened to meet
a 5-second bound, not for this.

### A2.6 — Cost, stated plainly

Disk writes become a few milliseconds slower per track — **more faithful, not
less**, since a real drive is busy for a whole rotation and the guest already
budgets for it. And 880 KB of `.bss` for the shadow, against an image of 3.3 MB
on a board with at least 1 GB.

> **[Amendment A2 to ADR-0068 (R0525), RATIFIED by Francesco 2026-10-04.]** The 880 KB is the mirror's now; `card_img` adds 880 KB and the generations 13.75 KB — **+915,200 bytes over today's image**, read against R0524's two images (A2.D2): `.bss` 4,480,104 and 5,004,840 bytes, `_stack_top` 5,906,784 and 6,454,816, inside the boot check's bounds; `kernel8.img` does not grow.

### A2.7 — Register

| id | item | owner / trigger |
|---|---|---|
| **A2-W1** | The periodic write-back is kept as a backstop and will occasionally write the whole image although write-through has already made the card current. Wasteful, not unsafe | Historical Validation; trigger: a measured stop that matters |
| **A2-W2** | ~~No bare-metal evidence for write-through yet.~~ **DISCHARGED 2026-09-21: it works on the board** — a file written from the Shell survived a power cycle, and the commit is exact at `bytes=512`, `runs=2`. **But A2.5's "a few ms" was wrong by ten times: a single-sector commit costs 35 ms**, because that section extrapolated R0466's AMORTISED ~300 us/sector to a case with no amortisation. Rowed as its own item | discharged, superseded by A2-W4 |
| **A2-W4** | **A single-sector write-through costs 35 ms**, against a 41 ms audio queue, so `ratio` falls to 93-98. By R0466's own 3,285 us isolated-block figure and `runs=2`, about 6.6 ms is the card and **~28 ms is ours** — open, guard 2's walk, `f_sync`, close, paid once per commit | performance; owner Francesco, deferred by him. Candidates: stop syncing the directory entry when the size cannot change; retire the periodic backstop (A2-W1), now measured at 355 ms for 880 KB it need not write; coalesce commits within one field |
| **A2-W2-old** | **No bare-metal evidence for write-through yet.** Its first board run hit the guards of decision 5 and printed `refused not-due` after every committed track; that is fixed and host-tested against real FAT images, but has not run on the card | Francesco; trigger: his next sitting |
| **A2-W3** | The swap and the write-through are both stops the guest cannot observe (its time base is emulated colour clocks), but the OPERATOR can: **C-SW2 means the audio queue refills at ±2 % for about 2 s after a stop, during which the pitch is low by up to 2 %** | recorded; trigger: Francesco judging it unacceptable, which would make a stop a re-prime case |

### A2.8 — What Francesco is asked to ratify

That **the card is written when the guest's data needs it rather than on a
schedule**, that a **user-chosen third stop point** exists and D3's stop-free
window is replaced by a **declared contamination** instead of a promise, and
that **CONV-SD8's guards bind the periodic policy alone**.

---

## Amendment A3 (R0482) — a commit is one block write, and a short stop is absorbed rather than forgiven

> **[ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-25.]** Amendment A4 (ADR-0092 D6, Context 10). A3.2 holds per drive: one commit is one block write by the LBAs of THAT drive's load record; a stop of one field or more re-anchors the governor, per drive. This Amendment's board figures (2,677-2,727 us; 333,018 and 181,042 us for a first commit after idle) are ADR-0092's reference for every write-through cost.

> **RATIFIED by Francesco, 2026-09-24** (*"ratifico DR-0059 A3 e ADR-0052 A2"*),
> and **the ratification STANDS.**
>
> *Recorded because the record should show what happened, not a tidied version
> of it: on 2026-09-29 Francesco wrote "non ratifico, respingo tutte le ADR e
> le ultime due release", and this amendment was marked REFUSED for a few
> minutes on that reading. Asked whether A3 was meant to be inside that
> refusal — it is already shipped, R0482 implemented it, the board read it on
> 2026-09-22 and 2026-09-23, and it is what carries the guest's writes to the
> card — he answered that it was not what he intended. The refusal is
> withdrawn and A3 is ratified as of 2026-09-24. No code was ever reverted.*
>
> Code was written
> and verified on the host; **not yet run on the board**. It amends three things
> Amendment A2 ratified the same day — decisions 4 and 8, and A2.4's backstop —
> against a measurement A2 did not have.

### A3.1 — What the board measured, and what stood behind it

Francesco's benchmark: *"il 100% fisso dopo la scrittura su disco."* A2's
write-through worked — a file survived a power cycle — but a **single 512-byte
commit cost 35 ms** and `ratio` read 93–98. A2.5 had said *"a few ms"*: it
extrapolated R0466's **amortised** ~300 µs per sector to a case with no
amortisation.

**The 35 ms, accounted for.** A host count of the block operations behind one
single-sector commit, priced at R0466's measured figures for this card (461 µs a
read, 3,285 µs an isolated write):

| component | cost | why it was there |
|---|---|---|
| **25 block reads** | ~11.5 ms | the mount, the `/aminds/disks` walk, guard 2, the FAT walk for `f_lseek` — **repeated at every commit** |
| **2 block writes** | ~6.6 ms | the data sector, and a directory entry **whose contents cannot have changed**: an in-place write alters neither size nor chain |
| the `storage: written … sha256=…` line | **~15 ms** | ~170 bytes at 115200 8N1, **with the machine stopped** |
| SHA-256 | a few ms | over the **whole 880 KB image**, for a 512-byte write |

And A2.4's backstop fired anyway: **`stop=355629us bytes=901120`**, 355 ms to
rewrite an image write-through had already made current.

### A3.2 — The decisions

1. **WRITE-THROUGH WRITES BY LBA** (amends A2 decision 4). The load records the
   LBA of every one of the file's sectors, in file order, and that list **is**
   guard 2's whitelist. `am_storage_write_sectors` writes sectors
   `[first, first+count)` of the medium to the LBAs recorded for them, merging
   LBA-contiguous sectors into one device write, **and touches nothing else**:
   no mount, no open, no FAT, no directory, no print, no hash.

> **[Amendment A2 to ADR-0068 (R0525), RATIFIED by Francesco 2026-10-04.]** "of the medium" reads "of the view's bytes, which on the board is the published mirror"; `am_storage_write_sectors` is unchanged (`am_storage_rpi4.c:917-960`) and still reads only the bytes it is handed.

2. **What that relies on, stated rather than assumed.** The file's chain cannot
   change while the machine runs: this unit is the card's only writer and never
   extends, truncates or creates. And **a card swapped under power is not
   silently corrupted**: a re-inserted card is idle and answers no write until
   re-initialised, which this driver never does — so the write fails and is
   **counted**, rather than landing on a stranger's sectors.
3. **NO LINE PER COMMIT.** The 5-second status line carries `wt_commits`,
   `wt_sectors`, `wt_failures` and `wt_max_stop_us`. A line per commit was
   itself a third of the cost it reported.
4. **A STOP SHORTER THAN ONE FIELD DOES NOT RE-ANCHOR** (amends A2 decision 8).
   `gov_prime()` **discards** the stop's wall time, so a few-millisecond commit
   read as `ratio=99` for ever after — the machine was made to look slow in
   order to forgive a delay it could simply have absorbed. The governor's
   deadline is absolute: a stop inside one field's slack is repaid by the
   following fields and `ratio` reads exactly 100. **A stop of one field
   (19,967 µs) or longer still re-anchors**, as D3 requires, rather than
   sprinting. The threshold is the field, named here and not invented in code.

> **[Amended by ADR-0071 (R0529), RATIFIED by Francesco 2026-10-04.]** Restated unchanged; D4 applies it to the insert's own stop.

5. **THE PERIODIC WRITE-BACK IS RETIRED** (amends A2.4). It covered exactly one
   case — a span that failed after the guest's *last* write — and
   write-through now covers that itself: **a failed span is retried once a
   second without waiting for the guest to write again.** With the backstop go
   the t = 65 s threshold and the two-quiet-sample rule as anything the running
   machine depends on. `am_storage_writeback` and its guards stay in the storage
   unit, host-tested and unreached.
6. **THE DISK SWAP USES THE SAME PATH.** R0479's swap called the whole-image
   write-back and on the board printed `refused not-due`: it carries the
   periodic policy's guards, which a swap can never satisfy. After the eject,
   one comparison writes exactly the sectors the eject's own decode changed.
   **If any sector fails to reach the card, the swap is REFUSED and the diskette
   goes back in** — it is never traded for the next one with data outstanding.

> **[Amended by ADR-0071 (R0529), RATIFIED by Francesco 2026-10-04.]** Restated unchanged (D3 (4)).

### A3.3 — Evidence

- **Host, against real FAT images read back with `mcopy`**: a track's eleven
  sectors written by LBA with **zero block reads and one device write**; the
  whole image written across **every fragment boundary** of a fragmented chain,
  every byte landing in the file. **Two mutations — every run at the first
  run's LBA, and from the first run's bytes — both fail it.** *(The first version
  of that case passed both mutations: its track sat inside one fragment and its
  `>= 1` writes check could not fail. It was rebuilt to cross the boundaries.)*
- `tools/check_rpi4_boot_image.sh` **tightened, not loosened**: exactly one call
  reaches the card, `am_storage_write_sectors` inside `ks_write_through`, and
  the whole-image write-back must be unreached. Both mutations bite.
- Host `verify` rc=0, 29,533 `[PASS]`; cross build rc=0; cross `verify` rc=0, 40
  `[PASS]`.

### A3.4 — The projection, and it is only that

One commit becomes **one block write: ~3.3 ms** by R0466's isolated-write
figure, a tenth of today's 35 ms, inside both the 41 ms audio queue and one
field's slack. **`wt_max_stop_us` on the status line is where the board says
whether that is true.**

### A3.5 — Register

| id | item | owner / trigger |
|---|---|---|
| **A3-W1** | The ~3.3 ms figure is derived from R0466's measurement of an ISOLATED block write, not measured for this path | Francesco; trigger: `wt_max_stop_us` on his next sitting |
| **A3-W2** | Decision 4 relies on headroom: a stop is repaid only if the machine can run faster than real time. Workbench has it (1.15–1.26× unpaced); the demo gets it from R0481 | performance; trigger: `ratio` below 100 after a commit on a workload with no headroom |
| **A3-W3** | `wt_failures` above 0 means guest data is in RAM and not on the card. It is retried once a second and it blocks a swap, but nothing tells the OPERATOR except the status line | Francesco; trigger: any non-zero reading |

### A3.6 — What Francesco is asked to ratify

That **write-through writes by LBA through the load's own sector map**, that **a
stop shorter than one field is absorbed rather than re-anchored**, and that **the
periodic write-back is retired** in favour of write-through retrying its own
failures.

## Amendment A4 (R0571, ADR-0092) — external drives: a first card stop before the composition, a load record per drive, a second path

- **Status:** **RATIFIED by Francesco 2026-11-24** ("a: ratifico (Recommended)"; ADR-0092 revision 2.1, text at 5b5b084a; releases/R0571_External_Drives_Board/docs/gate2/risposte.md). Placed 2026-11-25 at R0571's Gate 3. The decision is ADR-0092 (docs/adr/0092-external-drives-board.md); this section is its row of the Amends table, and the dated notes above are its placement.
- **Scope:** an image built with AMINDS_EXT_DRIVES (OFF by default; no delivered image turns it on before P3). Without the option every Decision and Amendment of this ADR stands as written, and the default images are byte-identical (ADR-0092 D10.1).

| clause | change (ADR-0092) |
|---|---|
| D3 (D3.3's placement) | a first card stop before the composition (D3) |
| D4 (the call list) | names unchanged; one new f_read site (D2.2) |
| D5, D9 ("ONE context") | four load records; the write-backs record 0's (D4) |
| D6 ("/aminds/disks/ ... spelled once") | a second path, /aminds/drives.txt, spelled once (D2.1) |
| A2, A3 | per drive; W1 a (D6) |
