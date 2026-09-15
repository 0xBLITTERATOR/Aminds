third_party/fatfs - FatFs R0.16 with patch 2, vendored on ADR-0060 S3's terms
=============================================================================
Decision:   docs/adr/0060-platform-input-sources-and-third-party-code.md
            (RATIFIED 2026-09-13), S2 and S3. Not a precedent (S3.6).
Evaluation: releases/R0463_SD_Storage_Path/docs/sources/fatfs_r016_evaluation.txt
Vendored:   R0463 Gate 3, 2026-09-15.

IDENTITY (fetched over HTTPS from elm-chan.org/fsw/ff/ on 2026-09-15; every
hash equals the one the evaluation recorded on 2026-09-13)
  https://elm-chan.org/fsw/ff/arc/ff16.zip
      99f7dc1f7e095356e4a9e3dbe29959090d8b948afe2bbc5441e52fdf4b85449e
  https://elm-chan.org/fsw/ff/patch/ff16p1.diff   (2025-09-13)
      7996ddc3135f3d534a8153f7d75d587030e5c8551b003c3b7ee823ffb7fc64bf
  https://elm-chan.org/fsw/ff/patch/ff16p2.diff   (2026-07-10)
      5cd39f1fc299f0f1dec9fa1ce544dc0bc048b2f6eb3b8161476ed20f9cf1e290

DERIVATION PROCEDURE (recorded once, ADR-0060 S3.2)
  1. unzip ff16.zip. The archive holds LICENSE.txt at its top and the
     sources under source/, all with CRLF line endings.
  2. Normalise CRLF to LF in LICENSE.txt and every file under source/
     (sed -i 's/\r$//').
  3. In source/: patch -p0 ff.c < ff16p1.diff  (its header names ff.c).
  4. In source/: patch ff.c < ff16p2.diff      (its header names ff16p1.c,
     so the target file is given explicitly). The patches are cumulative
     and distributed with LF endings; they apply only after step 2.
  5. ff.c's banner now reads "R0.16 w/patch 2", 7,255 lines.
  6. Copy LICENSE.txt, source/ff.c, source/ff.h, source/ffunicode.c and
     source/diskio.h here; copy source/ffconf.h to upstream/ffconf.h (the
     pinned reference) and to ffconf.h (the project-owned copy, then edited).

FILES
  PIN.sha256          sha256 of every upstream-or-derived file below
  LICENSE.txt         upstream, LF-normalised (S3.3: the notice is retained)
  ff.c                derived: LF-normalised, patch 1, patch 2
  ff.h                upstream, LF-normalised
  ffunicode.c         upstream, LF-normalised (needed by FF_USE_LFN 1)
  diskio.h            upstream, LF-normalised (the disk_* seam's prototypes)
  upstream/ffconf.h   upstream, LF-normalised: the pinned reference
  ffconf.h            PROJECT-OWNED: the only file Aminds edits; every
                      changed #define and every S3.2-listed option carries
                      an "AMINDS:" reason comment
  README.aminds.txt   this record (Aminds-written)

NOT VENDORED, deliberately
  ffsystem.c          OS-dependent memory and mutex helpers; FF_USE_LFN 1 and
                      FF_FS_REENTRANT 0 need neither (ADR-0059 D9)
  diskio.c            upstream's example seam; Aminds writes its own disk_*
  00history.txt, 00readme.txt, documents/   not needed to build

CHECKS (registered in the host `verify` target)
  tests/check_fatfs_vendoring.sh     file set, PIN.sha256, .gitattributes,
                                     ffconf.h diff with reasons and pinned
                                     values, kernel-flag build, undefined
                                     symbols, freestanding memcmp/strchr
  tests/check_storage_confinement.sh no include from src/machine/ or include/;
                                     CMake references confined
  tests/check_fatfs_call_sites.sh    f_* call sites, symbol list, open modes

UPGRADES are releases (ADR-0060 S3.5): re-pin, re-run the evaluation's build
check, run the acceptance tests. The known-problems page
(https://elm-chan.org/fsw/ff/patches.html) is checked at every Platform Input
release's Gate 0 and before R0463's freeze.
