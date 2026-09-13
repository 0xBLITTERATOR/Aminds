# ADR-0060 — Platform Input's sources, and the first third-party code in the image

- **Status:** **RATIFIED by Francesco 2026-09-13** (*"ratifico ADR-0060,
  solo per S6 estendere l'ammissione di WinUAE/vAmiga ai formati del
  disco"*), revision 2. This is the clean ratified text. The session reads
  the ratification as taking every recommended option (S0 R1, S1, S2 F1, S3,
  S4) and, for S6, option (a) bounded to disk formats; that reading and the
  review history are in
  `releases/R0463_SD_Storage_Path/docs/adr0060_history.md`.
- **Date:** 2026-09-13
- **Releases served:** **R0463** (the SD storage path) and **R0462** (the
  drive and the medium), milestone Platform Input. Evidence under
  `releases/R0463_SD_Storage_Path/docs/sources/` and
  `releases/R0462_Drive_And_Medium/docs/`.
- **Separated from ADR-0059** on Francesco's instruction of 2026-09-13
  (*"separare le decisioni sulle fonti e valutare l'uso di fatfs"*).
  **ADR-0059's D1 is withdrawn in favour of this ADR**; its revision 5 is
  written against the decisions below.
- **Amends:** nothing (S0). **Annotates:**
  `docs/guides/GATE0_RESEARCH_PROTOCOL.md` (S3, S6) and ADR-0027 A1.6(2)
  (S6).

## Context

Two releases need sources the Manifest's §4.3.1 list does not contain.

- **R0463** needs a register map and card protocol for EMMC2, the
  controller the BCM2711 datasheet does not document. It also needs the
  FAT32 on-disk format and the card's partition table.
- **R0462** needs the algorithm of the header and data checksums of an
  Amiga sector. Its Gate 0 record (G1) searched the AHRM, all 32 RKRM
  Devices trackdisk nodes, Appendix C, the `devices` and `dos` Includes, the
  RKRM Libraries appendices and AmigaMail. It found the two checksums named
  and **defined nowhere**.

§4.3.1 gives the terms:

> *"Additional information sources may be considered only when their
> reliability is evaluated."*
>
> *"Unvalidated assumptions cannot become architectural dependencies until
> confirmed."*

**One question was new in kind.** The project had admitted secondary
sources before: Emu68, WinUAE and vAmiga, and the observed behaviour of
original software. **It had never put someone else's code into its image.**
The Manifest has no rule on it, which made it a question of development
philosophy and repository structure, reserved to Francesco by §6.3.

## Decisions

### S0 — The route: additional information sources

The sources below are *considered* under §4.3.1's "additional information
sources" sentence, each with its reliability evaluated here. **No Manifest
text changes.**

### S1 — The SD Association's two simplified specifications are admitted

**Which documents.** The *SD Host Controller Simplified Specification*
covers EMMC2's register layout and meaning (ADR-0059's HYP-SD1). The *SD
Physical Layer Simplified Specification* covers the card's commands and
initialisation.

**Reliability.** They are the standard's own documents. *Simplified* means
abridged, so a missing section returns R0463 to Gate 0.

**Identity.** Edition, version and sha256 are recorded at receipt. **Not
yet obtained:** the downloads sit behind a click-through agreement, and
accepting it is Francesco's act. The session does not download them.

**Sequencing.** R0463's Gate 1 cannot begin before both are received and
pinned.

**Fallback, should the acceptance not happen.** The only remaining class is
S4's vendor artifacts: the kernel's SDHCI and MMC-core sources, pinned,
quoted and never copied, used as hypotheses confirmed only by the board.
Every register meaning would then be a hypothesis with no document behind
it.

### S2 — The filesystem is FatFs R0.16 with patch 2

**No option settles any legal question.** This ADR asserts nothing about
patents, licences beyond their text, or what the law requires.

Evaluation: `sources/fatfs_r016_evaluation.txt`.

**Identity**, pinned by hash, fetched 2026-09-13 from `elm-chan.org/fsw/ff/`:

| artifact | sha256 |
|---|---|
| archive `ff16.zip` | `99f7dc1f…` |
| patch 1 (2025-09-13) | `7996ddc3…` |
| patch 2 (2026-07-10) | `5cd39f1f…` |
| resulting `ff.c` | `3c30280f…` |

The full hashes are in the evaluation file.

**Licence**, as written: *"Redistribution and use of FatFs in source and
binary forms, with or without modification, are permitted provided that the
following condition is met: 1. Redistributions of source code must retain
the above copyright notice, this condition and the following disclaimer."*
The author's `LICENSE.txt` calls it *"equivalent to the 1-clause BSD
license"*. Aminds' own licence is still undecided (§1.9.1), and nothing
here depends on that choice.

**Reliability.**

- A single-author module, developed since 2006 (its `00history.txt` opens
  at *"R0.00 (February 26, 2006)"*), with a public record of known
  problems.
- Its home page names *"FAT32 Specification by Microsoft"* as *"The
  authorized document on FAT filesystem"* and says FatFs *"is written based
  on"* the author's own page on FAT basics.
- The patch page lists seven CVEs published in 2026. One applies to a
  FAT-only configuration: **CVE-2026-6682**, *"A FAT BPB with broken FAT
  size field can collapse the files or lead a system crash"*. Patch 2 fixes
  it, which is why patch 2 is part of the pin.

**Fit, checked on the code rather than taken from its documentation.**

1. **It builds in this kernel as it stands.** The patched `ff.c` and
   `ffunicode.c` compile cleanly under the kernel's exact flags
   (`src/hal/rpi4/CMakeLists.txt:46-54`, plus R0435's `-O3
   -mcpu=cortex-a72`: `-std=c17 -Wall -Wextra -Werror -ffreestanding
   -fno-builtin -mgeneral-regs-only`). They add 24,067 + 1,506 bytes of
   text and 528 bytes of `.bss`, and use no allocator (`FF_USE_LFN 1`:
   *"static working buffer on the BSS"*, which the same comment calls
   *"Always NOT thread-safe"*; S3 therefore confines every call to one core
   and one context).
   - Its unresolved symbols are the five `disk_*` functions Aminds writes,
     plus `memcmp`, `memcpy`, `memset` and `strchr`.
   - `freestanding.c` defines only `memset` and `memcpy`, so `memcmp` and
     `strchr` are added.
2. **A same-size overwrite allocates nothing.** `f_write` follows the chain
   through `create_chain`, which returns before any free-cluster search
   (`ff.c:1560` in the pinned, patched file: *"It is already followed by
   next cluster"*).
3. **It rewrites the directory entry.** `f_write` sets `FA_MODIFIED`
   (`:4211`). `f_sync` then rewrites the entry's sector with:
   - the archive bit set;
   - the same start cluster and size;
   - `DIR_ModTime` from `GET_FATTIME()`, a fixed date under `FF_FS_NORTC`;
   - `DIR_LstAccDate` zeroed.

   ADR-0059 revision 4's "the directory entry is never modified" no longer
   holds. Revision 5 carries that.
4. **Volume discovery belongs to the library.**
   - `find_volume` (`:3410`) first checks sector 0 itself as a FAT volume.
   - Only if sector 0 carries a valid boot signature and is not FAT does it
     read the four primary MBR entries' start LBAs, checking each in turn
     (`:3420`).
   - `check_fs` accepts a sector by its jump byte, `0xAA55` and
     `"FAT32   "`, or failing those by a set of BPB plausibility tests.
   - It does not compare `BPB_HiddSec` with the entry, and with `FF_LBA64`
     off it reads no GPT.

**What this changes for R0463.**

- **Aminds writes no FAT code.** None of ADR-0059's FAT layout claims (D4's
  type rule, D5's cluster arithmetic, D1.5's MBR constants) remains a claim
  Aminds must source.
- **Test independence.** The host builds synthetic card images with an
  independent FAT tool, and FatFs is tested against them. None is installed
  on the session host today (no `mkfs.fat`, `mkfs.vfat` or `mformat`), so
  choosing one is Gate 1's.
- **The write guards sit where Aminds owns the code: the `disk_write`
  seam.** The guard is a whitelist of the captured chain's sectors plus the
  one directory-entry sector, and any other LBA is refused. It does not
  depend on FatFs being correct. Its exact form is ADR-0059 revision 5's.

**What it costs.**

- **About 7,200 lines of code the project did not write and does not
  justify line by line.** §7.2 is met at the boundary instead: the pin, the
  configuration, the evaluation, and acceptance tests at the `disk_*` seam.
- **A standing duty to watch upstream problems** (Register).
- **The archive, modified-date and access-date fields change on every
  write-back.**

**Why this over an Aminds-owned FAT.**

- **Historical fidelity (§7.3, first rank)** is not engaged: the card's
  filesystem is platform, not machine.
- **Architectural correctness (second rank).** The highest-consequence code
  R0463 contains is a writer into the card's filesystem. As Aminds-owned
  code it would be new code with one user. FatFs is a mature module with
  many users, and it sits behind a guard Aminds owns.

### S3 — Terms for third-party code

1. **Where it lives:** `third_party/fatfs/`, a new top-level directory
   (§6.3, repository structure).
2. **Unmodified upstream files, verified.**
   - A repository check compares each vendored file's sha256 with the
     pinned value.
   - Patches are applied and the result is pinned.
   - `ffconf.h` is the only project-owned file, and each option that
     differs from upstream carries its reason.
3. **The licence notice is retained** in every file, as its one condition
   requires.
4. **Confined to the HAL, and to one caller.**
   - It is compiled only into the Raspberry Pi 4 image and the host HAL
     tests.
   - It is called from one core and one context (the stop point), because
     its long-name buffer is static.
   - `src/machine/` never includes it, and a repository check enforces
     that.
5. **Upgrades are releases (§28.3).** A change of version or patch level is
   its own release: re-pin, re-run the evaluation's build check, and run
   the acceptance tests.
6. **Not a precedent by itself.** Any further third-party code needs its
   own decision. The emulator rule, *"never code donors"* (ADR-0027
   A1.6(2)), is unchanged: it governs sources of machine behaviour, and
   FatFs is a platform library that describes nothing about an Amiga.

### S4 — Vendor-published description artifacts are admitted as secondary evidence

The Raspberry Pi kernel and device-tree sources are the one existing
description of EMMC2's address, supplies and access quirks. They are
admitted as hypothesis-grade evidence on these terms:

- pinned to one commit (today `rpi-6.6.y` `bba53a11`);
- quoted, never copied, never code donors;
- every file used is searched with a disposition, including one level of
  include beyond those already searched.

**Their limits.** They describe how Linux drives the hardware, can lag or
lead a board revision, and none is a specification. Under S2 they are used
for the controller only, not for the filesystem.

### S5 — The partition table

No partition-table constant enters Aminds' code, because discovery belongs
to FatFs (S2, point 4). ADR-0059's HYP-SD2 becomes a statement about the
library's behaviour on that card, confirmed by boot 1's hash.

### S6 — WinUAE and vAmiga are admitted for disk-format questions

**The extension.** ADR-0027 A1.6(2) admits WinUAE and vAmiga source code
for *"chipset behaviour"*. That admission is extended, by explicit
decision, to **the Amiga disk's on-disk format**. The terms are unchanged:
hypothesis grade, pinned commits, reliability evaluated in writing, never
code donors.

**What it covers,** against R0462's Gate 0 gaps:

| gap | covered? |
|---|---|
| **G1**, the sector header and data checksum algorithm | yes |
| **G3**, the MFM clock bit at block boundaries | yes |
| **G4**, the ADF container's order | yes |
| **G2**, rotation speed, track length and gap length | **no** |

G2 is drive and medium behaviour rather than format. It stays a hypothesis
under R0462's own record unless a further decision places it inside the
extension.

**Confirmation.** Kickstart 1.3 on the host model either accepts a
synthesised track or reports trackdisk's checksum errors, and then boots
Workbench on the board. **G1 is not an architectural dependency before
that.**

## Alternatives considered and rejected

- **(F2) Aminds' own FAT32 from Microsoft's specification.** It would first
  require resolving that document's agreement: on the face of its Section
  1(e), neither grant extends to Aminds' purpose
  (`sources/microsoft_fat32_spec_identity_and_agreement.txt`). Aminds would
  then own and source every FAT constant.
- **(F3) Aminds' own FAT32 from vendor kernel sources as hypotheses.** Those
  sources were not obtained, and every FAT rule would still need a source.
- **(R2) Adding the sources to §4.3.1's normative list.** A Manifest
  amendment, which these conditionally authoritative documents do not need.
- **S6 (b), an AmigaDOS reference.** None was obtained.
- **S6 (c), reading Kickstart 1.3's trackdisk code.** It would be a new
  evidence class; the admitted class is observed behaviour, *gross outcome
  only*.
- **Keep repairing ADR-0059 as one document.** Rejected by Francesco.
- **Embed the images at build time.** Rejected by Francesco (2026-09-12);
  persistence also requires writing.
- **A FAT-free raw partition.** It would remove what makes the SD directory
  useful: copying `.adf` files onto the card from any computer. Francesco
  asked for *"una directory"*.
- **Other embedded FAT libraries.** Not evaluated. FatFs was named by
  Francesco, and its evaluation found no blocking defect. A blocking
  finding at a later Gate reopens this.

## Consequences

- The image gains about 26 KB of text. ADR-0057's layout policy is C0, so
  there is no link-time pattern contract to break. The ~6.3 % image-level
  speed variance recorded under R0460 already covers every code addition.
- ADR-0059 revision 5 is rewritten against these decisions. It keeps the
  driver, the stop point, D9's boundary and the persistence design; its D1
  becomes a pointer here.
- R0462 proceeds to its ADR, with G1, G3 and G4 read from WinUAE and vAmiga
  at pinned commits.

## Register

Owner: **Platform Input**.

| item | class | trigger |
|---|---|---|
| FatFs pin (R0.16 w/ patch 2) | third-party code | a new entry on the FatFs known-problems page; a defect found at the `disk_*` seam; any need for an option outside the pinned `ffconf.h` |
| Upstream-file hash check | repository check (R0463 Gate 3) | a failing hash |
| Directory-entry dates rewritten on write-back | residual | Francesco or a tool relying on those dates |
| SDA click-through acceptance and receipt | hand-off to Francesco | his acceptance; S1's fallback if it does not happen |
| Vendor-artifact terms | source policy | any file used at a second commit |
| G1, G3, G4 from WinUAE/vAmiga | hypotheses | Kickstart accepting or rejecting a synthesised track |
| G2 outside S6's extension | hypothesis | a track-length or timing mismatch on the host model or the board; Francesco extending S6 |
