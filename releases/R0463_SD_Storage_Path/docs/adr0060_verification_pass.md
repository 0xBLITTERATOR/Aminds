# ADR-0060: post-ratification verification pass

This record summarises the review's findings. The full text was returned by
the subagent to the session and is summarised here, faithfully and with
every identifier kept.

- **Reviewed:** revision 2, commit `8ed24e46`.
- **Reviewer:** `gate-architecture-review` (Opus 5). It worked blind from
  the session's copies: it re-fetched FatFs over HTTPS, reproduced every
  hash, and rebuilt with both native gcc 14.2.0 and `aarch64-none-elf-gcc`
  15.2.1, with and without LTO.
- **Verdict:** none is given, because Francesco had already ratified. The
  outcome is **errata**, plus **two questions for Francesco**.

## What the session verified before accepting

- **E-1:** `firmware/rp2040/CMakeLists.txt:15-17` and `:31-35`.
- **E-2:** Manifest §33.10.
- **E-3:** MITRE's records. 6685 is REJECTED; 6686 (`f_lseek` past EOF) and
  6688 (a long-name caller buffer overflow) are published and apply to this
  configuration.
- **E-4:** `DIR_ModTime` is a DWORD holding both time and date (`ff.c:160`).
- **E-6:** `build-rpi4` `flags.make` reads `-std=gnu17 … -O3
  -mcpu=cortex-a72 -flto`.
- **E-8 and E-9:** `ff.c:3385-3403`, `:3447-3453` and `:3592`.

## The questions for Francesco, and his answers (2026-09-13)

- **Q-1.** Could "solo per S6" mean that only S6 was ratified?
  - **Answer:** *"Tutto ADR-0060, S6 = (a)"*, the full reading.
- **Q-2.** Is G2 inside "formati del disco"?
  - **Answer:** *"Gap e traccia dentro"*.
  - The gap length and the track length in bit cells are inside the
    extension. **Rotation speed stays outside.**

## Errata (§6.4), ranked

**Project history and the governing rule**

- **E-1:** "never put someone else's code into its image" is false. The
  RP2040 firmware image links the Pico SDK and TinyUSB, unpinned. The claim
  now applies to the Pi 4 kernel image only, with a Register row.
- **E-2:** "The Manifest has no rule" is false. §33.10, Dependency
  Management, requires evaluating determinism, compatibility, long-term
  availability and architectural impact. The evaluation lacked determinism
  and long-term availability, and an addendum is owed.

**What the evaluation says about FatFs's behaviour**

- **E-3:** the CVE characterisation was wrong. 6685 is rejected; 6686 and
  6688 apply and are caller obligations. Only 6682 is fixed by patch 2.
- **E-4:** under `FF_FS_NORTC` the modified date and time are a constant.
  The first write-back sets the entry to 2025-01-01, and later write-backs
  rewrite the same values. A size-and-date copy tool would therefore miss
  later guest changes. The timestamp source is ADR-0059 revision 5's choice.
- **E-5:** the `disk_write` guard is independent of FatFs's write path, but
  not of its cluster-to-sector mapping. Boot 1's hash and host tests against
  independently built images confirm the mapping.
- **E-6:** the build was not at the "exact flags". The kernel uses
  `aarch64-none-elf-gcc` 15.2.1 with `-std=gnu17` and `-flto`. The sizes are
  21,587 + 1,422 bytes of text (review's figures), not 24,067 + 1,506.

**Attributions and scope claims**

- **E-7:** R0460's record does not say its variance "covers" code additions.
  It records a standing uncertainty with a 2 % trigger. R0463's Gate 4
  re-reads the Kickstart image speed.
- **E-8:** `check_fs` always requires the jump byte. The plausibility path
  accepts only FAT12/16-shaped boot sectors; FAT32 needs `0xAA55` together
  with `"FAT32   "`. Mount refuses a sector size other than 512.
- **E-9:** the MBR scan is at `:3447-3453`, not `:3420`. The partition type
  byte is never examined.
- **E-10:** "the one existing description" should read "the one obtained".
  The Raspberry Pi reduced schematics PDF exists and has not been read, and
  a Gate 0 disposition is owed.
- **E-11:** S1's fallback would need S4's scope extended to the register map
  and card protocol. `sdhci.c` and the MMC core were not obtained.
- **E-12:** "nothing here depends on that choice" is a licence judgement.
  Replace it with the text-only obligation, and record the home page's
  second licence statement.

**Smaller items**

- **E-13:** "many users" has no evidence behind it.
- **E-14:**
  - `ff.c` is 7,255 lines, and `ffunicode.c` and `ff.h` also enter the
    image;
  - "defined nowhere" should read "no source consulted defines";
  - the evaluation's URLs should be `https`;
  - the patched `BPB_HiddSec` is at `:109`;
  - S6's term list is shorter than the protocol's.

## Where the clean text differed from the ratification

- **Standing documents recorded a reading as fact.** Q-1 settled the reading.
- **G2 was carved out wholesale.** Q-2 narrowed the exclusion to rotation
  speed.
- **Two S3 terms were missing from the protocol paragraph:** the pinned
  result after patching, and the `src/machine/` check.
- **Stale state-file text:** the R0462 row still said the decision was
  pending, and the R0463 row still said the loop was halted.
- **The history did not list revision 2's changes.**

## Missing Register rows

- **RP2040 image dependencies:** the Pico SDK and TinyUSB, unpinned, set
  against S3.6.
- **§33.10:** the determinism and long-term-availability addendum.
- **CVE-2026-6688:** every copy of a long name must be bounded.
- **CVE-2026-6686 and open modes:**
  - use only `FA_OPEN_EXISTING|FA_WRITE`;
  - never `FA_CREATE_ALWAYS` (it calls `remove_chain`), `FA_OPEN_APPEND`,
    `f_truncate`, `f_expand`, or a seek past EOF.
- **Inconsistent chains:** a chain shorter than `DIR_FileSize` makes
  `create_chain` allocate. The whitelist then refuses the write mid-way and
  leaves a partial image.
- **Upstream watch:** a named observer, and a check at each Platform Input
  Gate 0 and before R0463's freeze.
- **Kickstart image speed:** a re-read with FatFs linked in.
- **`memcmp` and `strchr`:** the Gate 4 disassembly self-call check extends
  to them.
- **Host image tool:** an independent tool, not FatFs's own `f_mkfs` or
  `mkfatimg`, and pinned.
- **Vendoring reproduction:** the CRLF policy, patch order, `https` URLs,
  per-file hashes and `.gitattributes`.
- **`FATFS`/`FIL` object ownership (§15.6):** carries attempt 3's C-11.
- **Still open from attempt 3:** C-9 (`bcm270x-rpi.dtsi`).
- **The reduced schematics:** a disposition is owed.
- **S6's board confirmation:** it depends on R0463's storage path.
- **Weak triggers to sharpen:** the directory-entry dates row and the SDA
  acceptance row.
- **S6 wording:** Kickstart accepting a synthesised track is an acceptance
  test, not the admitted evidence class.

## Terms in S3 that cannot be enforced as written

- **U-1:** only four hashes are pinned, and CRLF line endings plus the
  absence of a `.gitattributes` make any hash check fragile. Pin every file
  and set `third_party/** -text`.
- **U-2:** "unmodified" should read "upstream, or derived by the recorded
  procedure".
- **U-3:** `ffconf.h`'s reasons need a mechanism. Pin the upstream
  `ffconf.h` (`202a7321…`) and diff against it. List the options that
  matter even when unchanged, for example `FF_FS_TINY 0` (a 512-byte buffer
  per `FIL`) and `FF_FS_REENTRANT 0`.
- **U-4:** "the licence notice in every file" contradicts the hash check,
  because upstream `ffconf.h` and `diskio.h` carry no notice. Retain the
  notice where upstream has it, and vendor `LICENSE.txt`.
- **U-5:** the single-context rule has no check. Add one confining the
  `f_*` calls to one HAL file used at the stop point. The stated reason
  should be `FF_FS_REENTRANT 0`.
- **U-6:** "compiled only into …" has no check. Add a CMake reference check.
- **U-7:** §28.3 does not name dependency upgrades. Make it S3's own rule,
  with the upstream-watch trigger.
- **U-8:** "not a precedent" is declarative, and the RP2040 image already
  contradicts it.

## What survives

- Every pin and derivation reproduces.
- Every quotation is verbatim.
- `ff.c` `:1560`, `:4211` and `:3410` are exact.
- The `create_chain` early return, FSInfo written only when allocation
  changes, no `BPB_HiddSec` comparison, and no GPT scan all hold.
- The build is clean with the real toolchain, including LTO.
- Keeping third-party code apart from the "never code donors" rule is
  correct.

## Gate 3 model

**Opus** for R0463, unchanged.
