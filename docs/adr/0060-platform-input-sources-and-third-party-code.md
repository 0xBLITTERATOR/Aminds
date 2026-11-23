# ADR-0060 — Platform Input's sources, and the first decided third-party code in the kernel image

- **Status:** **RATIFIED by Francesco 2026-09-13**, revision 3. This is the
  clean ratified text.
  - **What he ratified:** *"ratifico ADR-0060, solo per S6 estendere
    l'ammissione di WinUAE/vAmiga ai formati del disco"*. Asked which of the
    two readings he meant, he confirmed *"Tutto ADR-0060, S6 = (a)"*.
  - **The gap and track length:** asked whether they fall inside "formati
    del disco", he answered *"Gap e traccia dentro"*.
  - **What revision 3 adds:** the errata of the post-ratification
    verification pass.
  - **Rotation speed:** asked afterwards, he admitted it too (*"Ammetti WinUAE/vAmiga"*,
    2026-09-13); S6's table records it.
  - **Where the history is:**
    `releases/R0463_SD_Storage_Path/docs/adr0060_history.md` and
    `adr0060_verification_pass.md`.
- **Date:** 2026-09-13
- **Releases served:** **R0463** (the SD storage path) and **R0462** (the
  drive and the medium), milestone Platform Input. Evidence is under
  `releases/R0463_SD_Storage_Path/docs/sources/` and
  `releases/R0462_Drive_And_Medium/docs/`.
- **Separated from ADR-0059** on Francesco's instruction of 2026-09-13
  (*"separare le decisioni sulle fonti e valutare l'uso di fatfs"*).
  **ADR-0059's D1 is withdrawn in favour of this ADR.** Its revision 5 is
  written against the decisions below.
- **Amends:** nothing (S0).
- **Annotates:** `docs/guides/GATE0_RESEARCH_PROTOCOL.md` (S3, S6) and
  ADR-0027 A1.6(2) (S6).

## Context

Two releases need sources that the Manifest's §4.3.1 list does not contain:

- **R0463** needs a register map and card protocol for EMMC2, a controller
  the BCM2711 datasheet does not document. It also needs the FAT32 on-disk
  format and the card's partition table.
- **R0462** needs the algorithm for the header and data checksums of an
  Amiga sector.
  - Its Gate 0 record (G1) searched the AHRM, all 32 RKRM Devices trackdisk
    nodes, Appendix C, the `devices` and `dos` Includes, the RKRM Libraries
    appendices and AmigaMail.
  - **No source consulted defines** either checksum.

§4.3.1 gives the terms:

> *"Additional information sources may be considered only when their
> reliability is evaluated."*
>
> *"Unvalidated assumptions cannot become architectural dependencies until
> confirmed."*

**§33.10, Dependency Management, governs a library:**

> *"Dependencies must be evaluated for:"*
>
> - *"determinism;"*
> - *"compatibility;"*
> - *"long-term availability;"*
> - *"architectural impact."*

§6.3 reserves the choice to Francesco, because it touches repository
structure and development philosophy.

**No explicit decision had ever admitted third-party code into the
Raspberry Pi 4 kernel image.** The project's RP2040 keyboard firmware
(`firmware/rp2040/CMakeLists.txt:15-17`, `:31-35`, ADR-0034) already links
the Pico SDK and TinyUSB. Those libraries are unpinned and were never
decided under the terms below (Register).

## Decisions

### S0 — The route: additional information sources

The sources below are *considered* under §4.3.1's "additional information
sources" sentence, and each has its reliability evaluated here. **No
Manifest text changes.**

### S1 — The SD Association's two simplified specifications are admitted

**Which documents:**

- the *SD Host Controller Simplified Specification*, for EMMC2's register
  layout and meaning (ADR-0059's HYP-SD1);
- the *SD Physical Layer Simplified Specification*, for the card's commands
  and initialisation.

**Reliability.** They are the standard's own documents. *Simplified* means
abridged, so a missing section returns R0463 to Gate 0.

**Identity.** Edition, version and sha256 are recorded at receipt.

**Not yet obtained.** The downloads sit behind a click-through agreement,
and accepting it is Francesco's act. The session does not download them.

**Sequencing.** R0463's Gate 1 cannot begin before both are received and
pinned.

**Fallback, should the acceptance not happen.**

- The only class admitted is S4's vendor artifacts, and S4 does **not**
  cover a register map or card protocol.
- The generic SDHCI and MMC-core kernel sources were not obtained.
- The fallback would therefore need a further decision from Francesco to
  extend S4's scope. It is raised only if the fallback is needed.

### S2 — The filesystem is FatFs R0.16 with patch 2

**No option settles any legal question.** This ADR asserts nothing about
patents, about licences beyond their text, or about what the law requires.

Evaluation: `sources/fatfs_r016_evaluation.txt`.

**Identity**, pinned by hash, fetched 2026-09-13 over HTTPS from
`elm-chan.org/fsw/ff/`:

| artifact | sha256 |
|---|---|
| archive `ff16.zip` | `99f7dc1f…` |
| patch 1 (2025-09-13) | `7996ddc3…` |
| patch 2 (2026-07-10) | `5cd39f1f…` |
| resulting `ff.c` | `3c30280f…` |

The evaluation file holds the full hashes.

**Licence.** Upstream makes two statements:

- the source files' notice: *"Redistribution and use of FatFs in source and
  binary forms, with or without modification, are permitted provided that
  the following condition is met: 1. Redistributions of source code must
  retain the above copyright notice, this condition and the following
  disclaimer."*;
- the home page: *"You can use, modify and/or redistribute it for any
  purpose without any restriction under your responsibility."*

`LICENSE.txt` calls it *"equivalent to the 1-clause BSD license"*.

The only obligation the text sets is retaining the notice (S3.3). How that
relates to Aminds' eventual licence (§1.9.1, undecided) is not examined.

**Reliability.**

- **Authorship.** A single-author module, developed since 2006. Its
  `00history.txt` opens at *"R0.00 (February 26, 2006)"*. It keeps a public
  record of known problems.
- **Sources it names.** Its home page names *"FAT32 Specification by
  Microsoft"* as *"The authorized document on FAT filesystem"*, and says
  FatFs *"is written based on"* the author's own page on FAT basics.
- **Known problems.** The patch page lists seven CVEs published in 2026.
  Checked against MITRE's records:

  | CVE | status | applies to this configuration | handled by |
  |---|---|---|---|
  | 6682 | published | yes | fixed by patch 2, which is why patch 2 is part of the pin |
  | 6685 | **rejected** | no | — |
  | 6686 | published | **yes**: newly allocated clusters are not zero-filled when `f_lseek` extends past EOF | caller obligation (S3.7) |
  | 6688 | published | **yes**: a long name of up to 255 characters overflows a short caller buffer | caller obligation (S3.7) |
  | 6683, 6687 | published | no | concern exFAT, which is off |
  | 6684 | published | no | concerns GPT with `FF_LBA64`, which is off |

**§33.10's four axes:**

- **Compatibility and architectural impact:** the fit below and S3.
- **Determinism:** under S3's configuration FatFs has no allocator, no
  clock (`FF_FS_NORTC 1`), no threads and no randomness. For the same card
  contents and the same calls it performs the same sector reads and writes.
  Its behaviour on an inconsistent volume is bounded by S3.7 and the guard.
- **Long-term availability:** a single author on a personal site. The
  mitigation is the vendored, hash-pinned copy in the repository, which
  makes the build independent of the site.

**Fit, checked on the code rather than taken from its documentation:**

1. **It builds in this kernel.**
   - The patched `ff.c` and `ffunicode.c` compile cleanly with the kernel's
     compiler, `aarch64-none-elf-gcc` 15.2.1.
   - They use its actual flags from `build-rpi4`: `-std=gnu17 -Wall -Wextra
     -Werror -ffreestanding -fno-builtin -mgeneral-regs-only -O3
     -mcpu=cortex-a72 -flto`.
   - An LTO link succeeds.
   - Before LTO they add 21,587 + 1,422 bytes of text and 528 bytes of
     `.bss`.
   - They use no allocator. `FF_USE_LFN 1` gives a *"static working buffer
     on the BSS"*, which the same comment calls *"Always NOT thread-safe"*.
   - Unresolved symbols: the five `disk_*` functions Aminds writes, plus
     `memcmp`, `memcpy`, `memset` and `strchr`. `freestanding.c` defines
     only `memset` and `memcpy`, so `memcmp` and `strchr` are added.
2. **A same-size overwrite allocates nothing on a consistent volume.**
   `f_write` follows the chain through `create_chain`, which returns before
   any free-cluster search (`ff.c:1560` in the pinned, patched file: *"It is
   already followed by next cluster"*). A chain shorter than the file's
   recorded size would make it allocate. S3.7 and the guard cover that case.
3. **It rewrites the directory entry.**
   - `f_write` sets `FA_MODIFIED` (`:4211`).
   - `f_sync` then rewrites the entry's sector: it sets the archive bit,
     rewrites the same start cluster and size, and zeroes `DIR_LstAccDate`.
   - It also writes `DIR_ModTime` (a DWORD holding time and date, `:160`)
     from `GET_FATTIME()`. Under `FF_FS_NORTC` that value is a constant,
     2025-01-01 with the pinned `ffconf.h`.
   - **The consequence:** after the first write-back, size and modified date
     never change again. A tool that copies by size and date would miss
     later guest changes.
   - ADR-0059 revision 4's "the directory entry is never modified" no longer
     holds. Revision 5 carries that and chooses the timestamp source under
     S3.2.
4. **Volume discovery belongs to the library.**
   - `find_volume` (`:3410`) first checks sector 0 itself.
   - Only if sector 0 carries a valid boot signature and is not FAT does it
     read the four primary MBR entries' start LBAs (`:3447-3449`) and try
     each non-zero one in turn (`:3451-3453`). It never examines the
     partition type byte.
   - `check_fs` (`:3385-3403`) always requires a jump byte. A FAT32 volume
     is then recognised only by `0xAA55` together with `"FAT32   "`. The
     plausibility path accepts only FAT12/16-shaped boot sectors.
   - Mount refuses a sector size other than 512 (`:3592`).
   - `BPB_HiddSec` is never compared, and with `FF_LBA64` off no GPT is read.

**What this changes for R0463.**

- **Aminds writes no FAT code.** None of ADR-0059's FAT layout claims (D4's
  type rule, D5's cluster arithmetic, D1.5's MBR constants) remains a claim
  Aminds must source.
- **Test independence.** The host builds synthetic card images with an
  independent FAT tool, and FatFs is tested against them. The tool must not
  be FatFs's own `f_mkfs` or the archive's `mkfatimg`, and it is pinned. No
  suitable tool is installed on the session host today, so choosing one is
  Gate 1's.
- **The write guard sits where Aminds owns the code, at the `disk_write`
  seam.** It is a whitelist of the captured chain's sectors plus the one
  directory-entry sector, and it refuses any other LBA.
  - It is **independent of FatFs's write path, not of its cluster-to-sector
    mapping**, because the whitelist is filled from what FatFs read at load.
  - Boot 1's hash and the host tests against independently built images
    confirm that mapping.
  - The directory sector also holds other entries.
  - The guard's exact form is ADR-0059 revision 5's.

**What it costs.**

- **About 7,255 lines of `ff.c`, plus `ff.h` and the `ffunicode.c` tables,
  that the project did not write and does not justify line by line.** §7.2
  is met at the boundary instead: the pin, the configuration, the
  evaluation, and acceptance tests at the `disk_*` seam.
- **A standing duty to watch upstream problems** (S3.5, Register).
- **Directory-entry fields rewritten on every write-back**, as point 3
  describes.

**Why this over an Aminds-owned FAT.**

- **Historical fidelity (§7.3, first rank)** is not engaged. The card's
  filesystem is platform, not machine.
- **Architectural correctness (second rank).** The highest-consequence code
  R0463 contains writes into the card's filesystem.
  - As Aminds-owned code, it would be new code.
  - FatFs is an established module with a public defect record, and it sits
    behind a guard at the seam Aminds owns.

### S3 — Terms for FatFs in the kernel image

1. **Location.** It lives in `third_party/fatfs/`, a new top-level directory
   (§6.3, repository structure).
2. **Upstream, or derived by the recorded procedure, and verified.**
   - The procedure is recorded once: HTTPS URLs, CRLF normalised to LF, then
     patch 1, then patch 2.
   - Every vendored file is pinned by sha256: `ff.c`, `ff.h`,
     `ffunicode.c`, `diskio.h`, `LICENSE.txt`, and the upstream `ffconf.h`
     as a reference.
   - `third_party/** -text` in `.gitattributes` keeps the hashes stable
     across checkouts.
   - A repository check verifies the hashes.
   - **`ffconf.h` is the only project-owned file.** A check diffs it against
     the pinned upstream `ffconf.h` and requires a reason comment on every
     changed `#define`.
   - The options that matter are listed with their reasons even when
     unchanged: `FF_FS_READONLY 0`, `FF_MIN_SS`/`FF_MAX_SS 512`,
     `FF_LBA64 0`, `FF_FS_EXFAT 0`, `FF_FS_REENTRANT 0`, `FF_FS_LOCK 0`,
     `FF_FS_TINY 0` (a 512-byte buffer per open file), and the timestamp
     source.
3. **Licence.** The notice is retained wherever upstream carries it, and
   `LICENSE.txt` is vendored.
4. **Confined to the HAL, and to one context.**
   - It is compiled only into the Raspberry Pi 4 image and the host HAL
     tests. A CMake reference check enforces this.
   - `src/machine/` never includes it. A repository check enforces this.
   - Every `f_*` call lives in one HAL file, whose entry points are called
     only at the stop point. A check enforces this.
   - **The reason:** `FF_FS_REENTRANT 0` makes the module non-re-entrant,
     and the long-name buffer is static.
5. **Upgrades are releases, by this ADR's own rule** (stricter than §28.3,
   which does not name dependency upgrades).
   - A change of version or patch level is its own release: re-pin, re-run
     the evaluation's build check, run the acceptance tests.
   - The known-problems page is checked at every Platform Input release's
     Gate 0 and before R0463's freeze.
6. **Not a precedent.**
   - Any further third-party code in the kernel image needs its own
     decision.
   - The RP2040 image's existing dependencies are reconciled separately
     (Register).
   - The emulator rule, *"never code donors"* (ADR-0027 A1.6(2)), is
     unchanged. It governs sources of machine behaviour, and FatFs is a
     platform library that describes nothing about an Amiga.
7. **Caller obligations.**
   - **Open modes.** Files are opened only with `FA_OPEN_EXISTING |
     FA_WRITE` (or read-only).
   - **Excluded calls:** `FA_CREATE_ALWAYS` (it releases the chain),
     `FA_OPEN_APPEND`, `f_truncate`, `f_expand` and any seek past EOF.
     This bounds CVE-2026-6686.
   - **Long names.** Every copy of a long name out of a `FILINFO` is
     bounded. This bounds CVE-2026-6688.
   - **Enforcement.** A check restricts the `f_*` symbols used to a listed
     set.

### S4 — Vendor-published description artifacts are admitted as secondary evidence

**Scope.** The Raspberry Pi kernel and device-tree sources are the one
description **obtained** of EMMC2's address, supplies and access quirks.
The vendor's reduced board schematics exist and have not been read; a Gate
0 disposition is owed.

**Terms.** They are admitted as hypothesis-grade evidence, for the
controller's address, supplies and access quirks only:

- pinned to one commit (today `rpi-6.6.y` `bba53a11`);
- quoted, never copied, never code donors;
- every file used is searched with a disposition, including one level of
  include beyond those already searched.

**Their limits.** They describe how Linux drives the hardware, and they can
lag or lead a board revision. None of them is a specification.

> **[Annotated by ADR-0088 (R0566), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); placed 2026-11-23.]** (ADR-0088 S3; its Amends row 1) The class is extended by ADR-0088 S3 beyond EMMC2 to the Raspberry Pi documentation, rpi-eeprom, the mailbox wiki and Intel 615212-003, each for its subject only, under these terms. The EMMC2 admission and its pin are unchanged.

### S5 — The partition table

No partition-table constant enters Aminds' code, because discovery belongs
to FatFs (S2, point 4). ADR-0059's HYP-SD2 becomes a statement about the
library's behaviour on that card, confirmed by boot 1's hash.

### S6 — WinUAE and vAmiga are admitted for disk-format questions

**The extension.** ADR-0027 A1.6(2) admits WinUAE and vAmiga source code
for *"chipset behaviour"*. That admission is extended, by Francesco's
explicit decision, to **the Amiga disk's on-disk format**.

**The terms are the Gate 0 protocol's, unchanged:**

- hypothesis grade only;
- it decides nothing a primary source states;
- it supports only a convention with a hardware trigger;
- cited at pinned commits;
- reliability evaluated in writing, with the two emulators' independence
  not presumed, and FS-UAE not a further source;
- never code donors.

**What it covers**, against R0462's Gate 0 gaps:

| gap | covered? |
|---|---|
| **G1**, the sector header and data checksum algorithm | yes |
| **G2a**, the gap length and the track length in bit cells (Francesco: *"Gap e traccia dentro"*) | yes |
| **G3**, the MFM clock bit at block boundaries | yes |
| **G4**, the ADF container's order | yes |
| **G2b**, the drive's rotation speed (Francesco, asked separately: *"Ammetti WinUAE/vAmiga"*) | yes |
| other drive mechanics: step, settle and motor timing, sense lines | **no**: AHRM questions |

**Confirmation.** Kickstart 1.3 is Commodore's original ROM code checking a
synthesised track. On the host model it either accepts the track or reports
trackdisk's checksum errors. It then boots Workbench on the board, which
needs R0463's storage path.

This is an **acceptance test**, not the admitted observed-behaviour class,
which covers observation of original hardware only. **Nothing covered by
S6 is an architectural dependency before that test passes.**

## Alternatives considered and rejected

- **(F2) Aminds' own FAT32 from Microsoft's specification.**
  - It would first require resolving that document's agreement. On the face
    of its Section 1(e), neither grant extends to Aminds' purpose
    (`sources/microsoft_fat32_spec_identity_and_agreement.txt`).
  - Aminds would then own and source every FAT constant.
- **(F3) Aminds' own FAT32 from vendor kernel sources as hypotheses.** Those
  sources were not obtained, and every FAT rule would still need a source.
- **(R2) Adding the sources to §4.3.1's normative list.** A Manifest
  amendment, which these conditionally authoritative documents do not need.
- **S6 (b): an AmigaDOS reference.** None was obtained.
- **S6 (c): reading Kickstart 1.3's trackdisk code.** It would be a new
  evidence class.
- **Keeping ADR-0059 as one document.** Rejected by Francesco.
- **Embedding the images at build time.** Rejected by Francesco
  (2026-09-12). Persistence also requires writing.
- **A FAT-free raw partition.** It would remove what makes the SD directory
  useful: copying `.adf` files onto the card from any computer. Francesco
  asked for *"una directory"*.
- **Other embedded FAT libraries.** Not evaluated. FatFs was named by
  Francesco, and its evaluation found no blocking defect. A blocking finding
  at a later Gate reopens this.

## Consequences

- **Image size and speed.**
  - The image gains roughly 23 KB of text before link-time optimisation.
  - That is a layout perturbation of the kind R0460 measured, and ADR-0057's
    policy is C0, so there is no link-time pattern contract to break.
  - Performance figures across the change carry the standing image-level
    uncertainty recorded in the milestone register.
  - R0463's Gate 4 re-reads the Kickstart image under that row's trigger.
- **ADR-0059.** Revision 5 is rewritten against these decisions.
  - It keeps the driver, the stop point, D9's boundary and the persistence
    design.
  - It takes on S3.7, the guard's stated independence, the timestamp
    source, and the ownership of the `FATFS`/`FIL` objects.
  - Its D1 becomes a pointer here.
- **R0462.** It proceeds to its ADR, with G1, G2a, G2b, G3 and G4 read from
  WinUAE and vAmiga at pinned commits.

## Register

| item | class | owner | trigger |
|---|---|---|---|
| FatFs pin (R0.16 w/ patch 2) | third-party code | Platform Input | a new entry on the known-problems page, checked at each Platform Input Gate 0 and before R0463's freeze; a defect at the `disk_*` seam; any option outside the pinned `ffconf.h` |
| Per-file hash, `.gitattributes`, `ffconf.h` diff, CMake and `src/machine/` reference checks, single-file `f_*` check, `f_*` symbol list | repository checks | R0463 Gate 3 | a failing check |
| §33.10 evaluation (determinism, long-term availability) | dependency evaluation | R0463 | before Gate 1, and at every FatFs upgrade |
| CVE-2026-6686 / 6688 caller obligations (S3.7) | constraint | ADR-0059 revision 5 | any new `f_*` call site or directory-listing code |
| A chain inconsistent with the directory size makes FatFs allocate, and the guard refuses mid-write | residual | R0463 | a refused LBA at the `disk_*` seam |
| Directory-entry date constant after the first write-back | residual | ADR-0059 revision 5 | a guest change missed by a size-and-date copy; Francesco choosing a timestamp source |
| `memcmp`/`strchr` added to `freestanding.c` | constraint | R0463 Gates 3/4 | the disassembly check that these functions never call themselves |
| Host image-building tool: independent and pinned | test infrastructure | R0463 Gate 1 | tool choice |
| `FATFS`/`FIL` object ownership (§15.6) | design | ADR-0059 revision 5 | revision 5 |
| Kickstart image speed with FatFs linked | measurement | R0463 Gate 4 | the image-variance row's 2 % trigger |
| RP2040 image's unpinned Pico SDK and TinyUSB, not decided under S3 | reconciliation | Francesco / Platform Input | the next RP2040 firmware build, or the keyboard hardware-validation release |
| SDA click-through acceptance and receipt | hand-off to Francesco | Francesco | R0463 Gate 1 entry without both documents received |
| S1 fallback needing S4's scope extended | decision | Francesco | the fallback being needed |
| Vendor reduced schematics; `bcm270x-rpi.dtsi` (attempt 3 C-9) | Gate 0 dispositions | R0463 Gate 0 | before ADR-0059 revision 5's Gate 2 |
| Vendor-artifact terms | source policy | Platform Input | any file used at a second commit |
| G1, G2a, G3, G4 from WinUAE/vAmiga | hypotheses | R0462 | Kickstart accepting or rejecting a synthesised track on the host model |
| S6's board confirmation | acceptance | R0462 | R0463's storage path available |
| G2b rotation speed from WinUAE/vAmiga | hypothesis | R0462 | a timing or track-length mismatch on the host model or the board |
