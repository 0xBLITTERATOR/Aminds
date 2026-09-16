# R0463 — The SD storage path: the HAL learns to read files

**OPENED 2026-09-12**, by Francesco's decision of the same day. Asked
how a disk image should reach the machine — embedded at configure time
like the Kickstart ROM, or through a real storage path — he answered:
**"una directory nella SD della rpi4."**

It is opened as a **release of its own**, not folded into R0462, under
Manifest §28.3: it is a new HAL subsystem with its own acceptance, its
own hardware VERIFY and its own failure modes, and R0462 was opened for
a different objective (the drive and the medium layer). Bundling them
would hide a driver inside a chipset release.

## Which milestone owns it — answered 2026-09-13

**Platform Input**, added to the Roadmap (v1.5) on Francesco's
instruction the day after this release opened, precisely because
neither R0462 nor R0463 had a home: Platform Output's objective is
*"make the reconstructed machine seen and heard"*, and storage is
neither. The new milestone's scope is his: *"la gestione della
tastiera, del mouse, del joystick e dei lettori floppy (questi ultimi
virtuali via file adf)."* This release is how the ADF files reach the
machine.

This closes the Gate 2 attempt-1 condition C-14, which asked the
question and was right to.

## Why it exists

`src/hal/` today holds the framebuffer, the PWM audio device, UART0,
the keyboard bridge, the MMU and boot. **There is no storage of any
kind: no SD, no eMMC, no filesystem, no file API.** Every byte the
machine has ever consumed was compiled in — the guest programs as
generated headers, and the Kickstart ROM read at *configure* time and
embedded. A repository-wide search finds no `emmc`, `sdhci` or SD-host
reference in `src/` or in any ADR. This is greenfield.

Francesco's decision makes that a dependency of the whole disk track:
disk images live in a directory on the Pi 4's SD card, so the ARM must
read that card itself.

## FROZEN — Gate 5, 2026-09-16

**Francesco's decision the same day**, after the board half was run and
verified: freeze, with the one criterion that was missed recorded as missed,
and the two findings dispositioned to releases of their own under §28.3.

**What this release set out to do, it did, and the proof does not rest on our
own code.** On the physical Raspberry Pi 4 the shipped driver identified a real
SD card, listed a real FAT32 directory, loaded 901,120 bytes whose SHA-256
matched the host's to the digit, handed them to the machine as a diskette, and
later wrote the guest's own changes back to the card. The written image is
**byte-identical** to what the host model produces from the same input, and
`unadf` — which shares no line of code with Aminds — mounts it and extracts
`aminds.txt` containing `AMINDS-R0462-WRITE-TEST-OK`.

**The write-back's figures were predicted before the boot and read after it**:
the session told Francesco in advance that the stop would fire at the t = 65 s
status and print `sha256=cf24d764…63637` with `generation=8`. All three landed.

### The criterion that was NOT met

**`stop=5781233us` = 5.78 s, against the specification's own `≤ 5 s`**
(`specs/sd_storage_path.md:1195`), exceeded by **15.6 %**. It is structural:
pure transfer is 0.288 s — **5 % of the stop** — and the other 95 % is
per-command cost across 1,760 single-block writes (3,285 µs/sector against
461 µs/sector to read the same bytes). **CONV-SD5's trigger is fired**, exactly
as that convention foresaw. The repair touches ratified text, so under §28.3 it
cannot live here: **→ R0466**.

### A regression found here that is not this release's

Inside the D8 window `[prime, t = 60 s]`, `dma_hold_episodes` 0 → 14,
`dma_late_links` 0 → 35, `min_fresh_segments` 4 → 0 against R0454's own board
logs. Nothing audible (`fifo_empty_drains=0`, `underruns=0`), but the margin is
gone. **Not R0463's**: the load precedes the prime, the write-back is fenced out
of the window by `_Static_assert` (`main.c:1085`), and the no-diskette audio
stages on the same boots read 0/0/6. It is **R0462's per-CCK drive tick**
(`am_bus.c:127-128`). **→ R0467.**

### Three errors of the session's own, all in the run sheet, all repaired

The `max_drain_gap_us` check was given twice wrongly — first against the wrong
lines, then claiming the counter is reset at the stop (it is not; `gov_prime()`
resets nothing) — and the 144 µs bound does not apply to this image at all,
being declared *"with the polled fallback live"* while every capture reads
`path=dma`. And the sheet never said to hold the capture open until
`storage: written` appears, which cost a sitting. All corrected in
`docs/RUN_SHEET_board.md`, which now also states that boot 2 is a **one-shot per
prepared diskette**.

Full account, with every figure re-verified by the session:
`docs/gate4_board/board_session.md`.

---

## Status (2026-09-16)

**Gate 3 is in three parts, all merged and independently verified by the
session on the merged tree.**

| part | what it shipped | commit |
|---|---|---|
| 1 | FatFs R0.16 + patch 2 vendored and pinned on ADR-0060 S3's terms; the EMMC2 block device `am_sd_rpi4`; SHA-256 from FIPS 180-4; host suites | `7b1fa300` |
| 1 (follow-up) | a spec defect fixed spec-first: §4.1 omitted A2 §3.7.1.2 (7)–(9), so an R1 card status reporting an error was accepted. The E-bit mask `0xFDF98008` is now checked after CMD55, CMD7, CMD17 and CMD24; the DAT-line reset follows the error bits; CMD13 after every call catches the last block's errors | `7fa563c6` |
| 2 | `am_storage_rpi4`: the FatFs seam, the one-cluster-at-a-time load with its repeat refusals, guards 1–5 and the in-place write-back, against real FAT images built with dosfstools 4.2-1.2 and mtools 4.0.48-1 | `20d7938e` |
| 3 | the storage path enters the Pi 4 image (held there by `-Wl,--undefined=`, proven necessary), the `[R0463] ` prefix with a spelling check that pins 25 codes and 25 driver names, and ADR-0059 D3's image clause | `ac1f0bde` |
| 4 | **the stage wiring**: the load inside `ks_on_start` before `gov_prime()`, the write-back from the t = 65 s status, the wait hook installed, `am_sd_rpi4.c` into the image, and the four mailbox read-backs D7.3/D7.4 ask for | this part |

**Verified at part 4, in fresh build directories:** host `verify` rc=0,
**29,293 PASS / 0 FAIL**, with `test_sd_rpi4` 540/540, `test_sha256` 157/157
and `test_storage_rpi4` **132/132** (111 before; the new checks are the medium
adapter over the ratified `am_disk_medium_t` and the stage's status window);
Pi 4 `verify` rc=0, **40 PASS** (35 before); `kernel8.img` `c45a04fe…` at
604,792 bytes → **`68ed08f9…` at 614,764 bytes**, the growth being
`am_sd_rpi4.c` entering the image with the stage that hands it its mailbox
clock.

**The stage wiring is done.** The load runs inside `ks_on_start` before
`gov_prime()`, the write-back from the t = 65 s status with `gov_prime()`
alone as the resume, the storage driver's wait hook is installed beside the
other two, and the four mailbox read-backs ADR-0059 D7.3/D7.4 ask for are
exported from `am_fb_rpi4.c`, whose single message buffer owns the mailbox.

**Still owed before Gate 4:** Gate 4 itself — and the board sittings of
ADR-0059 D8, which are **Francesco's alone** and are serialised after
R0462's Gate 3 (done). Nothing in this part was validated on hardware.

## Gate 4 (host half) — 2026-09-16

**§8.1 is discharged item by item** in `docs/gate4/gate4_host_result.md`, each
against the test source rather than against Gate 3's summary of it. Host
`verify` rc=0, **29,293 PASS / 0 FAIL** (`test_sd_rpi4` 540/540, `test_sha256`
157/157, `test_storage_rpi4` **141/141**, 132 before); Pi 4 `verify` rc=0, **40
PASS**; `kernel8.img` **unchanged** at `0a442e9b…`, 615,100 bytes — Gate 4
changed no shipped source, and a moved hash would have been a defect.

**Two of the fourteen items were not what the specification says, and both are
repaired, spec first:**
1. **Guard 5's `short-write` branch had no case behind it.** ADR-0059 D8
   pre-declares it; the two existing guard-5 cases make the *card* fail, which
   is `write` and `sync`. It is now reached the way FatFs reaches it — no free
   cluster **and** a chain that ends mid-write, the break made from inside the
   block device because guard 1 refuses one it can see (I-SD20).
2. **"Shown to bite" was prose.** Items 9 and 13 now have a committed harness,
   `tests/host/check_r0463_clauses_bite.sh`: **14 mutations, 14 distinct
   failures**, with the unmutated copy asserted to pass first.

**I-SD15 decided: accepted**, with the four `-Wstringop-overflow` warnings that
pre-date the release, on the analyser note Gate 3 did not have (*"at offset 64
into destination object 'block' of size 64"* — the store the loop's own `i < 64`
never makes).

**The link retention was re-measured, not inherited:** without
`-Wl,--undefined=` the image defines **none** of the eleven entry points and
falls to 566,616 bytes.

**One board-reading gap found and registered, not repaired** (§6.5): D7.6's
hook-interval figure is readable for the **write-back** stop (`max_drain_gap_us`
on the next status line) but **not for the load stop**, whose counters
`ks_on_start` zeroes immediately after the load.

**Still Francesco's alone:** every D7 VERIFY item, D8's two boots, and the three
§8.3 figures. Nothing was validated on hardware, simulated or inferred.

**Two findings recorded at part 4, not silently fixed:**
1. **`main.c`'s Kickstart half had never been compiled by `verify`.** It is
   behind `#ifdef AMINDS_KICKSTART`, which only a cross build holding the
   Kickstart ROM defines — so R0449's callbacks, R0454's D8 block and this
   release's two stop points were compiled by nobody in the host pipeline. A
   second syntax pass with the macro defined now covers them (I-SD19). It
   needs no ROM: the ROM reaches the image through `guest.c`'s generated
   header, never through `main.c`.
2. **The link retention is still load-bearing**, re-measured rather than
   assumed: without it the default image defines none of the eleven storage
   and block-device entry points and falls from 614,764 to 566,328 bytes,
   because the stage that calls them is itself conditional.

## Status at Gate 1 (2026-09-13)

**Gate 0 answered, and amended by five Gate 2 passes.**

- **Attempts 1–3 FAILed**, on five, four and four blocking findings.
- **Francesco then separated the source decisions** into **ADR-0060**,
  ratified 2026-09-13: the SD Association specifications admitted, FatFs as
  the filesystem, vendor artifacts as secondary evidence.
- **Attempt 4 FAILed** on two local blockers.
- **Attempt 5 returned PASS WITH CONDITIONS.** It ran blind, on Fable, a
  rule-14 deviation.
- **ADR-0059 revision 7 applies every condition**, and was **ratified by
  Francesco on 2026-09-15**.
- **Gate 1 CLOSED 2026-09-15.** The specification is
  `specs/sd_storage_path.md`, with the controller sequence from Part A2 §3,
  card identification from the Physical Layer §4.2, the timeouts, the
  divider rule, the load and quiet interval, SHA-256 from FIPS 180-4, and
  the validation criteria. Its new conventions (CONV-SD4 to CONV-SD8) and
  interpretation I-SD1 are registered. Gate 3 (Opus) is next, and needs
  dosfstools and mtools installed on the development host.

**Both SD Association specifications are received and pinned** (Physical
Layer 9.10 and Host Controller Part A2 4.20), so ADR-0060 S1's condition on
Gate 1 is met. Gate 1 follows ratification. **This document was amended
before Gate 1, as §11.1 requires** (Gate 2 attempt 2, C-12): until
today it still described a read-only release whose objective ended at
reading a file, although Francesco made persistence non-negotiable on
2026-09-12.

## What Gate 0 settled, in one paragraph each

1. **Which controller.** EMMC2, at ARM physical `0xFE340000`, by vendor
   description (a hypothesis, HYP-SD3). What the firmware leaves it in
   remains a VERIFY answered by the first boot.
2. **Whether a shortcut exists.** No source obtained describes a firmware
   file service, and the boot-time loader cannot write back.
3. **Read only, or read and write.** **Read and write**: persistence is a
   requirement. Writes are applied to the medium and written back in
   place, without allocation, at a stop point.
4. **How much filesystem.** FatFs R0.16 with patch 2 (ADR-0060), FAT32
   only, one directory, long names, whole-file load and same-size in-place
   write-back behind Aminds' own seam guard. Aminds writes no FAT code.
5. **The directory.** `/aminds/disks/`, Francesco's convention.

## Scope

- The EMMC2 PIO driver, with its as-found diagnostics.
- FatFs vendored in `third_party/fatfs/` on ADR-0060 S3's terms, its
  `disk_*` seam, and the in-place, guarded write-back.
- **The stop point**: every card access happens while the machine's time
  is held, the audio device holds its last sample and the wait hooks keep
  running; the load runs before the stage's prime, the write-back only
  after the t = 60 s D8 run end, and resume re-primes the governor only
  (convention C-SW1).
- **The storage code in `src/hal/rpi4/`** (an EMMC2 block driver and the
  storage file), host-tested where pure, and the repository checks that
  keep it and FatFs out of `src/machine/`.

## What it does NOT do

- It does not model anything: `src/machine/` is untouched.
- **It does not implement swap.** It provides the stop point a swap will
  use; the user's swap command belongs to a Platform Input input release,
  and the medium's eject/insert interface to R0462.
- It does not own the image's bytes: the medium does (R0462).
- No FAT12/16, no non-DD images, no 1.8 V signalling, no power
  switching, no interrupts, no allocation, no file creation, no FAT
  writes. (FatFs rewrites the file's own directory entry on sync; that is
  the one directory write, ADR-0059 D5.)

## Dependency, and why the two releases can run together

**R0462 (the drive and the medium) does not wait for this one to make
progress.** Its survey established that seven of its eight gaps — the
MFM layer, the drive mechanism, the sense-line semantics, the pacing
clock, the index pulse, the write path and the medium container itself
— are host-testable and indifferent to where the bytes came from. R0462
can reach its own host-green Gate 3 with an ADF supplied by a test
harness.

What R0462 cannot do without R0463 is its **target validation**, and
R0463's own board acceptance loads into R0462's medium. The two are
therefore a concurrent pair with a serialized integration, the shape
`CONCURRENT_RELEASE_PROTOCOL.md` exists for: **R0463's board boots are
serialised after R0462's Gate 3** (Gate 2 attempt 3, C-4); R0463 ships
the bytes, R0462 ships the drive, and the sitting that proves either
proves both.

## Objective

The Pi 4, from bare metal, loads a disk image from `/aminds/disks/` on
its own SD card into the machine's medium, and writes the guest's changes
back to the same file so that they survive a power cycle — validated by
Francesco in **two boots**: the first proving every byte of the load
against the host's hash, the second proving persistence across a
power cycle.

The drive and the medium that make those bytes a diskette are R0462's.
