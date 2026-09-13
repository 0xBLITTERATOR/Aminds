# ADR-0060 — Platform Input's sources, and the first third-party code in the image

- **Status:** **PROPOSED 2026-09-13, revision 1. AWAITING GATE 2, then
  FRANCESCO.** Every decision below is his (§6.3, §4.3.1); the session
  recommends and does not decide.
- **Date:** 2026-09-13
- **Releases served:** **R0463** (the SD storage path) and **R0462** (the
  drive and the medium), milestone Platform Input. Evidence under
  `releases/R0463_SD_Storage_Path/docs/sources/` and
  `releases/R0462_Drive_And_Medium/docs/`.
- **Why a separate ADR.** On 2026-09-13 Francesco ordered the source
  decisions separated from ADR-0059, and a FatFs evaluation (*"separare le
  decisioni sulle fonti e valutare l'uso di fatfs"*). ADR-0059 failed Gate 2
  three times running, and each repair round brought new blocking defects,
  mostly in claims about sources, licences and other ADRs rather than in
  the driver. This ADR carries those decisions and leaves ADR-0059 as the
  design. **ADR-0059's D1 is withdrawn in favour of this ADR.** Its revision 5
  follows this ADR's ratification.
- **Amends:** nothing, if S0 takes route (R1). **Annotates on
  ratification:** `docs/guides/GATE0_RESEARCH_PROTOCOL.md` (S3, S6), and
  ADR-0027 A1.6(2) if S6 (a) is chosen.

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

**One question is new in kind.** The project has admitted secondary
sources before: Emu68, WinUAE and vAmiga, and the observed behaviour of
original software. **It has never put someone else's code into its image.**
FatFs would be the first case. The Manifest has no rule on it. That makes
it a question of development philosophy and repository structure, which
§6.3 reserves to Francesco.

## Decisions

### S0 — The route

- **(R1) Recommended.** The sources below are *considered* under §4.3.1's
  "additional information sources" sentence, each with its reliability
  evaluated here. No Manifest text changes.
- **(R2)** They join the normative list, as ARM DDI 0487 and the BCM2711
  datasheet did on 2026-08-25. That is a Manifest amendment.

### S1 — The SD Association's two simplified specifications

**Which documents.** The *SD Host Controller Simplified Specification*
covers EMMC2's register layout and meaning (ADR-0059's HYP-SD1). The *SD
Physical Layer Simplified Specification* covers the card's commands and
initialisation.

**Reliability.** They are the standard's own documents. *Simplified* means
abridged, so a missing section returns R0463 to Gate 0.

**Identity.** Edition, version and sha256 are recorded at receipt. **Not
obtained:** the downloads sit behind a click-through agreement, and
accepting it is Francesco's act.

**Sequencing.** R0463's Gate 1 cannot begin before both are received and
pinned.

**If he declines.** No specification remains for the register map or the
card protocol. The only remaining class is S4's vendor artifacts: the
kernel's SDHCI and MMC-core sources, pinned, quoted and never copied, used
as hypotheses confirmed only by the board. Every register meaning would
then be a hypothesis with no document behind it. That is a large increase
in what the first boot must confirm, and it is stated so it is chosen
knowingly.

### S2 — The filesystem: whose FAT32

Three options. **None of them settles any legal question.** This ADR
asserts nothing about patents, licences beyond their text, or what the
law requires; that holds for every option.

#### (F1) Recommended: FatFs R0.16 with patch 2, as third-party code

Evaluation: `sources/fatfs_r016_evaluation.txt`.

**Identity**, pinned by hash, fetched 2026-09-13 from `elm-chan.org/fsw/ff/`:

| artifact | sha256 |
|---|---|
| archive `ff16.zip` | `99f7dc1f…` |
| patch 1 (2025-09-13) | `7996ddc3…` |
| patch 2 (2026-07-10) | `5cd39f1f…` |
| resulting `ff.c` | `3c30280f…` |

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
   text and 528 bytes of `.bss`, and use no allocator
   (`FF_USE_LFN 1`: *"static working buffer on the BSS"*, which the same
   comment calls *"Always NOT thread-safe"* — so S3 confines every call
   to one core and one context).
   - Its unresolved symbols are the five `disk_*` functions Aminds would
     write, plus `memcmp`, `memcpy`, `memset` and `strchr`.
   - `freestanding.c` defines only `memset` and `memcpy`, so two small
     functions would be added.
2. **A same-size overwrite allocates nothing.** `f_write` follows the chain
   through `create_chain`, which returns before any free-cluster search:
   `ff.c:1560` in the pinned, patched file, *"It is already followed by next cluster"*.
3. **It does rewrite the directory entry.** `f_write` sets `FA_MODIFIED`
   (`:4211`). `f_sync` then rewrites the entry's sector with:
   - the archive bit set;
   - the same start cluster and size;
   - `DIR_ModTime` from `GET_FATTIME()`, a fixed date under `FF_FS_NORTC`;
   - `DIR_LstAccDate` zeroed.

   **ADR-0059 revision 4's "the directory entry is never modified" would no
   longer hold.** Revision 5 must carry that.
4. **Volume discovery belongs to the library.** `find_volume` (`:3410`)
   first checks sector 0 itself as a FAT volume. Only if sector 0 carries a
   valid boot signature and is not FAT does it read the four primary MBR
   entries' start LBAs and check each in turn (`:3420`). `check_fs` accepts
   a sector by its jump byte, `0xAA55` and `"FAT32   "`, or failing those by
   a set of BPB plausibility tests. It does not compare `BPB_HiddSec` with
   the entry, and with `FF_LBA64` off it reads no GPT.

**What F1 changes for R0463.**

- **Aminds writes no FAT code**, so none of ADR-0059's FAT layout claims
  (D4's type rule, D5's cluster arithmetic, D1.5's MBR constants) remain
  claims *Aminds* must source. Attempt 3's B-2 and B-4 lose their subject.
- **Test independence (attempt 3, C-6) becomes natural.** The host builds
  synthetic card images with an independent FAT tool, and FatFs is tested
  against them. None is installed on the session host today (no
  `mkfs.fat`, `mkfs.vfat` or `mformat`); choosing one is Gate 1's.
- **The write guards move to where Aminds owns the code:** the `disk_write`
  seam. The guard is a whitelist of the captured chain's sectors plus the
  one directory-entry sector, and any other LBA is refused. That guard does
  not depend on FatFs being correct. Its exact form is ADR-0059 revision 5's.

**What F1 costs.**

- **About 7,200 lines of code the project did not write and will not
  justify line by line.** §7.2 is met at the boundary instead: the pin, the
  configuration, the evaluation, and acceptance tests at the `disk_*` seam.
- **A standing duty to watch upstream problems** (Register).
- **The archive, modified-date and access-date fields change on every
  write-back.**

#### (F2) Aminds' own FAT32, from Microsoft's specification

This is ADR-0059 revision 4's D1.3 (a). It rests on
`sources/microsoft_fat32_spec_identity_and_agreement.txt`. Francesco would
first resolve the agreement question set out there: on the face of its
Section 1(e), neither grant extends to Aminds' purpose. Aminds would then
own and source every FAT constant.

#### (F3) Aminds' own FAT32, from vendor-class sources as hypotheses

This is ADR-0059 revision 4's D1.3 (b). The vendor kernel's FAT sources
would be pinned, quoted and never copied, and confirmed by host tests and
the board's hash.

- **Not yet obtained.**
- As attempt 3 observed, Aminds' FAT constants would still need a source
  for every rule.

**Why F1 over F2 and F3.**

- **Architectural correctness (§7.3's second rank).** The highest-consequence
  code R0463 contains is a writer into the card's filesystem. In F2 and F3
  it is new code with one user. In F1 it is a mature module with many
  users, behind a guard Aminds owns.
- **Historical fidelity (first rank)** is not engaged by any option: the
  card's filesystem is platform, not machine.
- **The first-code-admission cost is real, and is the reason this is
  Francesco's.**

### S3 — Terms for third-party code (if F1)

1. **Where it lives:** `third_party/fatfs/`, a new top-level directory.
   This is a repository-structure decision (§6.3).
2. **Unmodified upstream files, verified.** A repository check compares
   each vendored file's sha256 with the pinned value. Patches are applied
   and the result is pinned. `ffconf.h` is the only project-owned file,
   and each option that differs from upstream carries its reason.
3. **The licence notice is retained** in every file, as its one condition
   requires.
4. **Confined to the HAL, and to one caller.** It is compiled only into
   the Raspberry Pi 4 image and the host HAL tests, and called from one
   core and one context (the stop point), because its long-name buffer is
   static. `src/machine/` never includes it, and a
   repository check enforces that.
5. **Upgrades are releases (§28.3).** A change of version or patch level is
   its own release: re-pin, re-run the evaluation's build check, and run
   the acceptance tests.
6. **Not a precedent by itself.** Any further third-party code needs its
   own decision. The emulator rule, *"never code donors"* (ADR-0027 A1.6(2)),
   is unchanged. It governs sources of machine behaviour. FatFs is not one:
   it is a platform library and describes nothing about an Amiga.

### S4 — Vendor-published description artifacts

The Raspberry Pi kernel and device-tree sources are the one description of
EMMC2's address, supplies and access quirks that exists.

**Admitted as secondary, hypothesis-grade evidence on these terms:**

- pinned to one commit (today `rpi-6.6.y` `bba53a11`);
- quoted, never copied, never code donors;
- every file used is searched with a disposition, including one level of
  include beyond those already searched (attempt 3, C-9).

**Their limits.** They describe how Linux drives the hardware, can lag or
lead a board revision, and none is a specification.

**Under F1** they are used for the controller only, not for the
filesystem.

### S5 — The partition table

- **Under F1:** no partition-table constant enters Aminds' code, since
  discovery is FatFs's (S2 point 4). ADR-0059's HYP-SD2 becomes a statement
  about the library's behaviour on that card, confirmed by boot 1's hash.
- **Under F2 or F3:** ADR-0059 revision 4's D1.5 options (i)–(iii) stand.
  Option (iii)'s `BPB_HiddSec` comparison is **demoted to a consistency
  heuristic**, because the field's own definition in the Microsoft document
  ends *"Exactly what value is appropriate is operating system
  specific."* (attempt 3, B-2).

### S6 — R0462's sector checksum (G1)

R0462's Gate 0 record states the options, with the reasoning, in its
*"The decision this produces, and whose it is"*:

- **(a) Recommended: extend the WinUAE/vAmiga admission to disk-format
  questions.** Today it covers *"chipset behaviour"* only (ADR-0027
  A1.6(2)). A disk-format checksum is a question about the software's data
  format, so the extension must be explicit. The terms stay the same:
  hypothesis grade, pinned commits, never code donors.
- **(b)** An AmigaDOS reference documenting the on-disk format. None has
  been obtained.
- **(c)** Reading Kickstart 1.3's own trackdisk code. This would be a new
  evidence class. The admitted class is the observed behaviour of original
  software, *gross outcome only*.

**Whichever source is chosen, the confirmation is already admitted:**
Kickstart 1.3 on the host model either accepts a synthesised track or
reports trackdisk's checksum errors, and then boots Workbench on the board.
**G1 is not an architectural dependency before that.**

## Alternatives considered and rejected

- **Keep repairing ADR-0059 as one document.** Rejected by Francesco
  (2026-09-13).
- **Embed the images at build time, avoiding FAT altogether.** Rejected by
  Francesco (2026-09-12); persistence also requires writing.
- **A FAT-free raw partition holding the images.** It would avoid a
  filesystem but take away what makes the SD directory useful: copying
  `.adf` files onto the card from any computer. Not taken. Francesco asked
  for *"una directory"*.
- **Other embedded FAT libraries.** Not evaluated. FatFs was named by
  Francesco, and the evaluation found no blocking defect. A blocking
  finding in Gate 2 or Gate 3 reopens this.

## Consequences

- **If F1:** the image gains about 26 KB of text. ADR-0057's layout policy
  is C0, so there is no link-time pattern contract to break. The ~6.3 %
  image-level speed variance recorded under R0460 already covers every
  code addition.
- ADR-0059 revision 5 is rewritten against the choices made here. It keeps
  the driver, the stop point, D9's boundary and the persistence design;
  its D1 becomes a pointer to this ADR.
- R0462 is unblocked at its ADR stage once S6 is decided.

## Register

Owner: **Platform Input**.

| item | class | trigger |
|---|---|---|
| FatFs pin (R0.16 w/ patch 2) | third-party code (if F1) | a new entry on the FatFs known-problems page; a defect found at the `disk_*` seam; any need for an option outside the pinned `ffconf.h` |
| Upstream-file hash check | repository check (if F1) | a failing hash |
| Directory-entry dates rewritten on write-back | residual (if F1) | Francesco or a tool relying on those dates |
| SDA acceptance | decision | Francesco; S1's fallback if declined |
| Vendor-artifact terms | source policy | any file used at a second commit |
| G1 hypothesis | hypothesis | Kickstart rejecting or accepting a synthesised track |

## The decisions this ADR asks for

1. **S0** — route **(R1)**, no amendment (recommended), or **(R2)**?
2. **S1** — admit the two SD Association simplified specifications, with
   the click-through yours to accept? If not, S1's fallback applies.
3. **S2** — **(F1)** FatFs (recommended), **(F2)** Aminds' FAT from the
   Microsoft document after the agreement question, or **(F3)** Aminds'
   FAT from vendor sources?
4. **S3** — if F1: third-party code in the image on those six terms,
   including the new `third_party/` directory?
5. **S4** — the vendor-artifact class on its terms?
6. **S6** — R0462's checksum: **(a)** extend the WinUAE/vAmiga admission
   (recommended), **(b)**, or **(c)**?
