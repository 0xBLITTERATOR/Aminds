# R0456 — Gate 4, host (2026-09-11, main session, Sonnet)

Toolchain: `~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin`
(on PATH for every cross build and for `check_rpi4_boot_image.sh`, and
passed by absolute path where CMake wants one). Host compiler: system
`cc`, GNU 14.2.0.

## Host `verify`

`cmake -B build-host -S .` then `cmake --build build-host --target verify -j4`.

- **Exit 0.**
- 170 `Running ...` command lines (`verify_repository.sh` plus one per
  test suite/oracle) executed; **0 `[FAIL]` lines** anywhere in the log.
- `test_colour_lut` (which links and compiles `am_fb_rpi4.c` under
  `-Werror`) built and ran clean - the one host target this release's
  `.c` change reaches.
- No model file recompiled or changed (`src/machine`, `include/aminds`
  both empty in `git diff --stat`).

## Cross builds

`cmake -B <dir> -S src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=".../tools/rpi4-baremetal.toolchain.cmake" [-DAMINDS_ENGINE_PROFILE=ON]`,
then `cmake --build <dir> --target aminds_rpi4_boot`.

| build | kernel8.img size | warnings |
|---|---|---|
| default | 530,252 B | only the four pre-existing `freestanding.c:113` `-Wstringop-overflow=` warnings (inlined `emit`/`snprintf.constprop` call sites into `main.c`'s `g_dump[512]`) - identical set to main's, same as R0453's table |
| profile (`-DAMINDS_ENGINE_PROFILE=ON`) | 533,200 B | same four warnings |

## `check_rpi4_boot_image.sh` (cross)

Run against both builds' ELF/`kernel8.img`, with `RPI4_OBJDUMP`,
`RPI4_READELF`, `RPI4_NM` pointed at the toolchain:

- Every existing check: **PASS** (entry point, no FP/SIMD, image size,
  `.bss`, `_stack_top`, no undefined symbols, memset/memcpy self-call,
  the R0453 audio-drain clause, the R0375 embedded-guest-image hash).
- **New clause** ("`am_fb_rpi4_flip` cleans before its early return /
  mailbox post"): **PASS** on the real source - "cleans (line 13) before
  its single-buffer early return (line 16) and before the mailbox post
  (line 21)".

### The mutation pair (proving the clause bites)

Two scratch copies of `am_fb_rpi4.c` were made under the scratchpad
(never touching the tracked file), and the script re-run against each
via the new `RPI4_FB_SRC` override:

- **Mutant A - the clean call removed** from `am_fb_rpi4_flip`:
  `[FAIL] am_fb_rpi4_flip has no fb_clean_lines( call - the clean was removed`.
  Exit 1.
- **Mutant B - the clean moved after the mailbox post** (and therefore
  also after the single-buffer return): `[FAIL] am_fb_rpi4_flip cleans
  at line 20 - after the single-buffer return (line 14) or the mailbox
  post (line 19)`. Exit 1.
- The real (unmutated) source re-checked immediately after: exit 0.

Both mutants deleted; nothing under the scratchpad committed.

## Target images for the next session

Staged in `~/aminds-target-images/` (never committed, never pushed -
L1-d). ROM read only by CMake's configure step, in place, from
`/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`; never
copied into any git tree.

| image | built from | size | sha256 |
|---|---|---|---|
| `kernel8-r0456-ks.img` | a throwaway merge of `release/r0449-kickstart-cold-start` (`e263ef84`) + `release/r0456-presentation-coherency` (`b93044a0`) on a scratch branch `research/r0456-ks-session` (auto-merged cleanly, no conflicts; deleted after the build, never pushed), configured with `-DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom` in a build directory outside any git worktree | 785,748 B | `4f1b77b7dbef4d7f4bfb97336ee35a6ae63d8fb936f3425fc90b4b8132122232` |
| `kernel8-r0456-rpo.img` | `release/r0456-presentation-coherency`'s own default cross build (the same build as the "default" row above) | 530,252 B | `84957e5a2b42395e5e807e31b8f502e039963bde73f30d7ffaf868bb3f1919a2` |

`check_rpi4_boot_image.sh` also ran PASS (every check, including the new
clause) against the merged Kickstart image's own ELF/`kernel8.img`
before it was staged.

## Deviations / judgement calls

- `RPI4_FB_SRC` added to the check script (not asked for verbatim by the
  brief) to run the mutation pair without mutating the tracked file in
  place - see `gate3_notes.md`.
- No target (board) session run - that is Francesco's alone, per the
  standing exception. This document is the host record only; A1.3's
  pre-declared reading is read on the board in the next session using
  the two images above.

## Register

No new register row opened at Gate 3/4; A1.6's rows (C-PC1, A1.4(b), the
scan-out-reads-RAM dependency, the step-granular field boundary, the
polled-delivery disposition) are recorded in the ADR itself and carried
forward unchanged.
