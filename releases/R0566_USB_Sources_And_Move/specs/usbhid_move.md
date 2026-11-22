# R0566 — Specification: the move of the portable units to `src/hal/usbhid/`, its byte-identity proof, its standing check

**Status:** revision 2 (2026-11-22, after Gate 2 attempt 1, BLOCKED: `docs/gate2/blind_review_1.md`; every finding's disposition in `docs/gate2/response_1.md`). PROPOSED with ADR-0034 Amendment A2 and ADR-0088 (`docs/adr_0034_a2_draft.md`, `docs/adr_0088_draft.md`); reviewed blind with them at Gate 2 (a narrow re-review of revision 2 next); executed at Gate 3 only after his ratification. Base of every file:line below: `50b54669` (branch `r0566-gate0`, `origin/main` `41351761` merged in; `src`, `include`, `firmware`, `tools`, `CMakeLists.txt`, `reference` and `tests` equal to `main`'s).

**Authority.** It refines ADR-0034 A2.3 (where the units live; his D1 a) and A2.9 (the acceptance obligations), and must not contradict them. Where the ADR text leaves a name, a path or a procedure open, this spec fixes it. Source of the plan: `docs/gate0/move_plan.md` (Gate 0), with his D1 a applied.

**Model in force:** Opus 5.5; Gate 1 is Sonnet's by rule 13: a recorded deviation (rule 14).

**What R0566's code is (N2 a):** the move, and nothing else. No behaviour changes, no Pi image changes, the RP2040 image does not change, no unit's code changes.

---

## 1. The move

### 1.1 Files moved, by `git mv` (history kept)

| from (base) | to | lines at base |
|---|---|---|
| `firmware/rp2040/src/am_hid_descriptor.c` | `src/hal/usbhid/am_hid_descriptor.c` | 286 |
| `firmware/rp2040/src/am_hid_mount.c` | `src/hal/usbhid/am_hid_mount.c` | 89 |
| `firmware/rp2040/src/am_hid_report.c` | `src/hal/usbhid/am_hid_report.c` | 188 |
| `firmware/rp2040/src/am_hostmap.c` | `src/hal/usbhid/am_hostmap.c` | 19 |
| `firmware/rp2040/src/am_kbd_state.c` | `src/hal/usbhid/am_kbd_state.c` | 103 |
| `firmware/rp2040/src/am_keymap.c` | `src/hal/usbhid/am_keymap.c` | 160 |
| `firmware/rp2040/src/am_mouse_report.c` | `src/hal/usbhid/am_mouse_report.c` | 140 |
| `firmware/rp2040/src/am_packetizer.c` | `src/hal/usbhid/am_packetizer.c` | 28 |
| `firmware/rp2040/src/am_pad_quirk.c` | `src/hal/usbhid/am_pad_quirk.c` | 26 |
| `firmware/rp2040/src/am_pad_report.c` | `src/hal/usbhid/am_pad_report.c` | 206 |
| `firmware/rp2040/include/am_<unit>.h`, the ten headers of the same names | `src/hal/usbhid/am_<unit>.h` | 735 in all |
| `firmware/rp2040/tests/test_rp2040_firmware.c` | `tests/hal/usbhid/test_rp2040_firmware.c` | 724 |
| `firmware/rp2040/tests/test_am_keymap.c` | `tests/hal/usbhid/test_am_keymap.c` | 252 |
| `firmware/rp2040/tests/test_am_hid_report.c` | `tests/hal/usbhid/test_am_hid_report.c` | 245 |
| `firmware/rp2040/tests/test_am_hid_mount.c` | `tests/hal/usbhid/test_am_hid_mount.c` | 120 |

24 files. **Stay in `firmware/rp2040/`:** `src/main.c`, `include/tusb_config.h`, `CMakeLists.txt` (edited, §2.1). `firmware/rp2040/tests/` ceases to exist (git keeps no empty directory). **Stay where they are:** `include/aminds/am_packet.h` (already shared; the units include it as `"aminds/am_packet.h"`), the rest of `src/hal/`.

Gate 3 records the line counts at its base; a count different from this table is a finding only if a frozen release changed the file after `50b54669`.

### 1.2 What changes inside the moved files: one comment line

**Not one line of code changes.** The units' `#include` lines name headers by bare name (`"am_keymap.h"`, `"aminds/am_packet.h"`), so no include line needs editing. One comment names the old path; it is updated in place, the line count kept:

- `src/hal/usbhid/am_hid_report.h:61`, from
  ` * am_hid_report.c needs no include beyond firmware/rp2040/include (the`
  to
  ` * am_hid_report.c needs no include beyond src/hal/usbhid (the`

Every other line of the 24 files is byte-identical to its base blob (§4.3, P-3 (a)). Comments that name the RP2040 as the producer stay: in P1 the RP2040 is the only producer (ADR-0034 A2.4).

### 1.3 Outside the moved files: one comment line in a Pi header

- `src/hal/rpi4/am_disk_menu.h:61`, from
  ` * firmware/rp2040/src/am_keymap.c, am_keymap.h AM_KEY_CAPSLOCK). */`
  to
  ` * src/hal/usbhid/am_keymap.c, am_keymap.h AM_KEY_CAPSLOCK). */`

This header is compiled into every Pi image. The change is comment-only on the same line, so no image can change; the proof shows it anyway (§4.1, P-1).

**Why not leave it stale:** the comment cites the source of the menu's key codes; after the move it would name a file that does not exist. **Gate 2 attempt 1 kept it** (N-5).

---

## 2. The build files

### 2.1 `firmware/rp2040/CMakeLists.txt` (the RP2040 build)

1. **Before `add_executable`**, one line:
   `set(AMINDS_USBHID ${CMAKE_SOURCE_DIR}/../../src/hal/usbhid)   # R0566 (ADR-0034 A2.3): the portable units`
   (`${CMAKE_SOURCE_DIR}` as the file already uses for `../../include`, `firmware/rp2040/CMakeLists.txt:41`).
2. **`add_executable(aminds_kbd ...)`:** `src/main.c` stays first; each of the ten `src/am_<unit>.c` lines becomes `${AMINDS_USBHID}/am_<unit>.c`, **in the same order** and with the same trailing comments, so that the link order, and with it the image, stays the same (P-2 proves it).
3. **`target_include_directories(aminds_kbd PRIVATE ...)`:** three entries, in this order:
   `include` (now only `tusb_config.h`, which TinyUSB includes by name), `${AMINDS_USBHID}` (the units' headers, which `main.c` includes by name), `${CMAKE_SOURCE_DIR}/../../include` (unchanged). No header name exists in two of them (§3, M1, M2), so the order cannot change which header is found.
4. **The header comment** (`:3-8`) is rewritten to say what the tree is after A2, keeping the build instructions (`:10-12`) as they are:
   ```
   # The RP2040 producer of the packet stream (ADR-0034 D4 as amended by A2,
   # R0566): its own glue (src/main.c: TinyUSB and the Pico SDK) and TinyUSB's
   # configuration (include/tusb_config.h). The portable units it runs - the
   # virtual keyboard MCU - live in src/hal/usbhid/ and are proven in the root
   # build's host tests (tests/hal/usbhid/). NOT part of the host `verify`: it
   # targets a freestanding MCU. THIS file builds the on-device image, which
   # is Francesco's to flash and validate.
   ```
5. Nothing else: the `AMINDS_TUSB_LOG` diagnostic, `pico_enable_stdio_*`, `pico_add_extra_outputs`, the link libraries are unchanged.

### 2.2 The root `CMakeLists.txt` (the host tests)

Paths only; **target names, `add_test` names (`:4283-4287`, `:4159`) and the `verify` lists (`:4809-4817`, `:4983`, `:5101`, `:5153`) unchanged**, so every reference to the targets stands.

| lines (base) | target | change |
|---|---|---|
| `:2993` | `test_rp2040_firmware` | `firmware/rp2040/tests/` → `tests/hal/usbhid/` |
| `:2994-2998`, `:3004-3005`, `:3010-3011` | `test_rp2040_firmware` | `firmware/rp2040/src/` → `src/hal/usbhid/` (eight units) |
| `:3014` | `test_rp2040_firmware` | `${CMAKE_SOURCE_DIR}/firmware/rp2040/include` → `${CMAKE_SOURCE_DIR}/src/hal/usbhid` |
| `:3021-3023`, `:3025` | `test_pad_quirk` | the same two substitutions; its source `releases/R0472_Joystick_Delivery_Path/tests/host/test_pad_quirk.c` is **not edited** (a frozen release's file) |
| `:3032-3033`, `:3035` | `test_am_keymap` | the same |
| `:3045-3047`, `:3049` | `test_am_hid_report` | the same |
| `:3058-3059`, `:3061` | `test_am_hid_mount` | the same |
| `:4128-4130` | `test_dm_firmware` (R0564) | `firmware/rp2040/src/` → `src/hal/usbhid/`; `firmware/rp2040/include` → `src/hal/usbhid`; its source in `releases/R0564_Disk_Menu/tests/host/` **not edited** |

The comment at `:3038` ("inside firmware/rp2040/src/main.c") stays: `main.c` stays there.

### 2.3 The Pi build (`src/hal/rpi4/CMakeLists.txt`)

**No change.** No unit enters any Pi image in P1 (N2 a; ADR-0034 A2.3 (2)). The units enter the Pi build at P4, behind its build option, which amends check row M6 by name. The only Pi-side file R0566 edits is the comment of §1.3.

### 2.4 `tools/check_rpi4_driver_syntax.sh` (freestanding syntax check, run by `verify`)

1. `:120`, the `FW` flags: `-I $ROOT/firmware/rp2040/include` → `-I $ROOT/src/hal/usbhid`.
2. `:121-141`, the eight echo-and-compile pairs: `firmware/rp2040/src/` → `src/hal/usbhid/`, in both the echo and the path.
3. **PROPOSED, the two units the list misses today** (research `ev_repo_sweep` X2): two pairs added after `am_pad_report.c`'s, for `am_hostmap.c` and `am_pad_quirk.c`, in the same form. **Gate 1 ran them at the base**, with the same flags over their present paths: both compile freestanding with no diagnostic; Gate 2 attempt 1 confirmed it under `aarch64-none-elf-gcc` 15.2 and the host `cc` and found the addition sound (N-4). Reason to add them: the folder's name claims ten portable units, and M3's rule (portable includes) is only half the claim without the compile. It is a two-line extension of an existing check, not a refactor; Gate 2 or he may strike it as incidental (Manifest §6.5; ratification sheet `docs/gate1/ratifica.md`, D4), and then M7 checks eight.
4. The comments (`:131-135`: "firmware/rp2040/src/main.c needs TinyUSB") and the PASS line (`:142`) stay: both remain true.

### 2.5 `verify` (root `CMakeLists.txt`, the `verify` target at `:4319`)

After `COMMAND sh ${CMAKE_SOURCE_DIR}/tools/check_rpi4_driver_syntax.sh` (`:4807`), four lines:
```
    COMMAND ${CMAKE_COMMAND} -E echo "Checking R0566 - the portable usbhid units: where they live, what they include, who builds them..."
    COMMAND sh ${CMAKE_SOURCE_DIR}/releases/R0566_USB_Sources_And_Move/tests/host/check_usbhid_move.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Checking R0566 - check_usbhid_move.sh's mutants each fail it..."
    COMMAND sh ${CMAKE_SOURCE_DIR}/releases/R0566_USB_Sources_And_Move/tests/host/check_usbhid_move.sh --selftest
```
The insertion point is re-measured on Gate 3's base (R0565's verify hunks at `@4633..4726` and R0561's at `@4841` on their branches lie on either side and are not touched; rule 3, Gate 0 §4).

### 2.6 `tests/check_audio_lazy_structure.sh`, row (d) (Gate 2 B-1)

Row (d) lists every `memcmp`, `memcpy`, `fwrite` and `memset` in `src/` and `tools/` by file and function with a disposition, and fails on a new hit (`tests/check_audio_lazy_structure.sh:289-363`; the list `want_d` at `:297-353`, the sweep at `:356-361`, the `expect` at `:362`). It never swept `firmware/`, so the move makes `src/hal/usbhid/am_keymap.c`'s two `memset` calls new hits, and `verify` would fail (Gate 2 simulated it: the base PASSES, the moved tree FAILS). **Amended where it lives:**
1. two rows in `want_d` (`:297-353`), beside the other `src/hal/` rows:
   ```
   src/hal/usbhid/am_keymap.c am_keymap_build 1 O
   src/hal/usbhid/am_keymap.c am_keymap_validate 1 Z
   ```
   `O`: `am_keymap_build` fills the caller's 256-byte keymap with `AM_KEY_NONE` (`am_keymap.c:125`), a HAL table, not a chipset or a machine, and not a zeroing; `Z`: `am_keymap_validate` zeroes its own local `seen` before it reads anything (`am_keymap.c:151`);
2. the count in the `expect` text, "57 rows since R0564" → "59 rows since R0566 (the usbhid keymap's fill (O) and its validation's clear (Z), moved from firmware/, which the sweep did not read)" [no backticks: the text goes inside a double-quoted bash string; Gate 2 attempt 2, C2-1];
3. a bracketed note above `got_d=`, in the file's own form: `# [R0566 (ADR-0034 A2, RATIFIED ...): the portable units moved into src/hal/usbhid/, so am_keymap.c's two memsets enter the sweep; two rows, amended where they live.]`

Its third sweep (`tests/` and `releases/*/tests/`, `:376-418`) will read the four moved tests in `tests/hal/usbhid/`; they compare or copy no chipset or machine, so no row is owed there (Gate 2's simulation; re-checked at Gate 3).

### 2.7 The overlap with R0561, declared (rule 3; Gate 2 B-1)

**R0566's declared region is not disjoint from R0561's.** (If R0561 integrates first, §2.8 also lists `tests/check_cia_lazy_structure.sh` among the files R0566 amends; Gate 2 attempt 2, N2-3.) R0561 (held, `r0561-gate3`) also edits `tests/check_audio_lazy_structure.sh` (row (d)'s list) and adds `tests/check_cia_lazy_structure.sh`, whose row (d) sweeps `src/` and `tools/` the same way (its `:430-436` on `r0561-gate3`). *(Gate 0 §4 said the regions were pairwise disjoint; that was wrong for this file, and `docs/gate0_research.md` §4 carries the dated correction.)* The rule, recorded in both state files:
- **the release that integrates second re-amends** the list where it lives;
- if R0566 integrates first, **R0561's rebase owes the two `am_keymap.c` rows in both lists** (`check_audio_lazy_structure.sh` and its own `check_cia_lazy_structure.sh`); if R0561 integrates first, R0566's Gate 3 adds them to both;
- R0565 (`r0565-gate3`) touches neither file.

### 2.8 Files touched, in all (the declared region, rule 3)

The 24 renames; `firmware/rp2040/CMakeLists.txt`; the root `CMakeLists.txt` (§2.2, §2.5 only); `tools/check_rpi4_driver_syntax.sh` (§2.4); `tests/check_audio_lazy_structure.sh` (§2.6, row (d) only); `src/hal/rpi4/am_disk_menu.h` (`:61`, comment); `releases/R0566_USB_Sources_And_Move/**` (the new check, the identity script, the records). At ratification, separately: the ADR texts and their dated notes (ADR-0034, ADR-0088 new, ADR-0060, ADR-0073, the packet contract's §2 ARG row, ADR-0086 D1.1, Annex A.4) and the state files. **Nothing under `src/machine/`, `include/`, `reference/`, `tools/refexport/`, `tools/oracle/` or `src/hal/rpi4/` but the one comment.** P-3 (b) checks the code commit's file set against this list.

---

## 3. The standing check: `releases/R0566_USB_Sources_And_Move/tests/host/check_usbhid_move.sh`

POSIX `sh` (CMake may run it under `/bin/sh`, as `check_rpi4_driver_syntax.sh` notes); `LC_ALL=C`; text sweeps with `/bin/grep -a` (Gate 0 protocol A-iv-bis). It prints one `[PASS]` or `[FAIL]` line per row and exits non-zero if any row fails. `--root DIR` runs it over another tree (default: the repository it lives in). It reads files only; it compiles nothing.

| row | holds when | reads | the mutant that must fail it |
|---|---|---|---|
| **M1** | `firmware/rp2040/src/` holds exactly `main.c`; `firmware/rp2040/include/` holds exactly `tusb_config.h`; `firmware/rp2040/tests/` does not exist | the directory listings | MU1: `src/hal/usbhid/am_keymap.c` copied into `firmware/rp2040/src/` |
| **M2** | `src/hal/usbhid/` holds exactly the 20 files of §1.1 (ten `.c`, ten `.h`), no other file; `tests/hal/usbhid/` holds exactly the four tests | the listings, against the names spelled once in the script | MU2a: `src/hal/usbhid/am_pad_quirk.h` removed; MU2b: a file `src/hal/usbhid/am_extra.c` added |
| **M3** | every `#include` line in `src/hal/usbhid/*.{c,h}` names one of `<stdint.h>`, `<stdbool.h>`, `<stddef.h>`, `<string.h>`, `"aminds/am_packet.h"`, or a header of §1.1 (matched on `^[[:space:]]*#[[:space:]]*include[[:space:]]*[<"]([^>"]*)[>"]`, a trailing comment allowed); **and every line matching `^[[:space:]]*#[[:space:]]*include` is one that pattern parses: an unparsed include (a macro, a computed name) fails the row** | the `#include` lines | MU3a: `#include "tusb.h"` appended to `am_keymap.c`; MU3b: `#include <stdio.h>` appended to `am_hid_mount.c`; MU3c: `#include AM_EXTRA_HEADER` appended to `am_packetizer.c` |
| **M4** | the `add_executable(aminds_kbd ...)` command of `firmware/rp2040/CMakeLists.txt` names `src/main.c` and each of the ten units as `${AMINDS_USBHID}/am_<unit>.c`, and no other source; `AMINDS_USBHID` is set to `${CMAKE_SOURCE_DIR}/../../src/hal/usbhid`; its `target_include_directories` names `include`, `${AMINDS_USBHID}` and `${CMAKE_SOURCE_DIR}/../../include` | that file, from `add_executable(aminds_kbd` to its closing parenthesis | MU4: the line of `am_keymap.c` rewritten to `src/am_keymap.c` |
| **M5** | **HAL-only.** (a) No file under `src/machine/`, `include/` or `reference/` has an `#include` whose target's **basename** is a §1.1 header name, or whose path has a `usbhid` component; (b) in the root `CMakeLists.txt`, every non-comment line naming `src/hal/usbhid` lies inside an `add_executable` or `target_include_directories` command whose first argument is one of `test_rp2040_firmware`, `test_pad_quirk`, `test_am_keymap`, `test_am_hid_report`, `test_am_hid_mount`, `test_dm_firmware` (the command tracked from its opening line to its balancing parenthesis) | those trees; the root `CMakeLists.txt` | MU5a: `#include "am_keymap.h"` added to a file of `src/machine/`; MU5b: `${CMAKE_SOURCE_DIR}/src/hal/usbhid` added to `target_include_directories(aminds_machine PUBLIC include)` |
| **M6** | **No Pi image links a unit (until P4).** (a) `src/hal/rpi4/CMakeLists.txt` names no `am_<unit>.c` of §1.1 and no `usbhid`; (b) no file `src/hal/rpi4/*.{c,h,S}` **or `src/hal/*.{c,h}`** (the common HAL units the Pi image compiles, `am_input_bridge.c` among them) has an `#include` whose target's **basename** is a §1.1 header name or whose path has a **`usbhid` component** (a comment naming one, as `am_disk_menu.h:61` does, is not an include) | that file; the `#include` lines | MU6a: `${CMAKE_CURRENT_SOURCE_DIR}/../usbhid/am_keymap.c` added to a source list of `src/hal/rpi4/CMakeLists.txt`; MU6b: `#include "am_keymap.h"` added to `src/hal/rpi4/kbd_input.c`; MU6c: `#include "usbhid/am_hid_report.h"` added to `src/hal/am_input_bridge.c` |
| **M7** | `tools/check_rpi4_driver_syntax.sh`'s `FW` flags carry `-I $ROOT/src/hal/usbhid` and not `firmware/rp2040/include`, and it compiles each of the ten units (eight if §2.4 (3) is struck) as `$CC $FW "$ROOT/src/hal/usbhid/am_<unit>.c"` | that script | MU7: the compile line of `am_keymap.c` removed (a line that exists whatever his D4) |

**`--selftest`** copies into a scratch directory under `${TMPDIR:-/tmp}` the parts of the tree the rows read (`firmware/rp2040/`, `src/hal/usbhid/`, `tests/hal/usbhid/`, `src/machine/`, `include/`, `reference/`, `src/hal/rpi4/CMakeLists.txt` and `src/hal/rpi4/*.{c,h,S}`, `src/hal/*.{c,h}`, `tools/check_rpi4_driver_syntax.sh`, the root `CMakeLists.txt`), runs the check over the unmutated copy (it must PASS every row), then applies each mutant (MU1, MU2a-b, MU3a-c, MU4, MU5a-b, MU6a-c, MU7) alone to a fresh copy and requires **the check to fail, with its own row among the failing ones**. It prints one `[PASS]` line per mutant killed and removes the scratch directory. A mutant that survives is a `[FAIL]`.

**Its life after P1.** The rows are standing structure, not a record of the move: M2's set is amended when a unit is added (its release adds the name), M6 is amended by name at P4 (ADR-0034 A2.4), M1 and M4 are retired with the RP2040 path (R-USB-RP2040-OUT). Content identity is not a standing row: it is the one-time proof of §4, because the units will change in later releases.

---

## 4. The byte-identity proof (P-1, P-2, P-3), differential

**Why differential.** If R0565 (or any other release) freezes before R0566's Gate 3, `main` changes the shipped image. So the proof never compares against a recorded hash of another base: it builds **the same base B with and without R0566** and compares (Gate 0 §4).

**Definitions.**
- **B** = the commit R0566's Gate 3 code commit is built on (`main` at that time, merged into the release branch).
- **R** = B plus R0566's code commit (§2.8's file set). **One code commit** carries the renames and the edits together, so that every commit builds.
- **Two extracts at one fixed path, outside every repository** (Gate 2 B-2). B is extracted by `git archive B | tar -x -C <T>` into a fixed directory `<T>`, e.g. `${TMPDIR}/r0566-identity/t` with `TMPDIR=/home/francesco/aminds-build/tmp`, after checking that no directory from `<T>` up to `/` holds a `.git` (as `build_shipped_r0563.sh` checks its scratch directory); B is built and its outputs copied out; then `<T>` and the build directories are removed, R is extracted into **the same `<T>`** and built into **the same build directory paths**. **Why an extract and not a clone:** the board-hash image embeds a build identity, `AM_BUILD_ID`, the commit from `git rev-parse HEAD` plus `-dirty` (`tools/build_identity.cmake:19-33`; `src/hal/rpi4/CMakeLists.txt:1015-1029`; printed by `main.c:3520`); in a tree that is not a repository it reads `unknown-dirty` for both B and R, while two checkouts of one clone would embed two commits and the H images could never be cmp-identical. This is the precedent's form (R0539's `offbuild_identity.sh:4-5`, R0541's, R0543's). The same path for both also keeps an ELF's debug information from differing by path. (Gate 0 showed the RP2040 image is path-independent anyway, `ev_fw_reproducibility.md`, A against B.) The repository is used only for `git archive` and for P-3's diffs.
- **Environment, every build:** `SOURCE_DATE_EPOCH=1795003200` exported (2026-11-18T12:00:00Z; Gate 0's value, which reproduces the firmware on his RP2040); `nice -n 19`; `-j2`; the same toolchains for B and R, recorded by `--version`: `aarch64-none-elf-gcc` 15.2.rel1 (`~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin`), `arm-none-eabi-gcc` 14.2.1 20241119, the Pico SDK at `/home/francesco/pico/pico-sdk` (identified by path only: Gate 0 F4); the ROM `/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`. The `CMAKE_TOOLCHAIN_FILE` is passed as an absolute path.
- **Nothing is written to `/home/francesco/aminds-target-images/`**; no ROM or ADF byte enters a record.
- The procedure is a script, `releases/R0566_USB_Sources_And_Move/tests/host/build_identity_r0566.sh <B> <R> <out-dir>`, written at Gate 3; its output is committed as `docs/gate3/identity_record.txt`.

### 4.1 P-1: the Pi images

Three configurations, each built at B and at R (`cmake -B <dir> -S <T>/src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=<T>/tools/rpi4-baremetal.toolchain.cmake ...`):

| image | options after the toolchain | its precedent |
|---|---|---|
| **F**, the shipped configuration | `-DAMINDS_IMAGE_NAME=<the current shipped recipe's name at B> -DAMINDS_KICKSTART_ROM=<rom> -DAMINDS_DISK_IMAGE=Wb13_1.adf` (cores on, the flip on core 2, the cut and the disk menu on, by their defaults) | `releases/R0563_Eon_Interrupt_Sampling/tests/target/build_shipped_r0563.sh`, `build()` and its name `r0563a3-f`; R0565's recipe if R0565 has frozen into B |
| **H**, the board-hash image | `-DAMINDS_IMAGE_NAME=r0566-h -DAMINDS_KICKSTART_ROM=<rom> -DAMINDS_DISK_IMAGE=Wb13_1.adf -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON` | `releases/R0564_Disk_Menu/tests/target/build_r0564_images.sh:65`; the most recent frozen board-hash recipe at B if a later one exists |
| **bootstrap default** | none | `cmake -S src/hal/rpi4` with the toolchain file only |

**Pass:**
- (a) for each of the three, `kernel8.img` **and** `aminds_rpi4_boot.elf` at R are **cmp-identical** to B's; sha256 recorded for both;
- (b) for F, the configure log at R carries the F witnesses `R0546 flip: ON, cut: ON, cal: OFF`, `R0542 cores: ON`, `R0564 disk menu: ON` (as `build_shipped_r0563.sh`'s `check()` requires), so that F is the shipped configuration and not a default that happens to match;
- (c) **the premise, checked:** the union of the dependency files of the three R builds (every `*.d` file and every `compiler_depend.make` under the three build trees) names **no path under `firmware/`, `src/hal/usbhid/` or `tests/hal/`**; and `git diff --name-only B R`, intersected with that union (paths made repository-relative), is exactly `{src/hal/rpi4/am_disk_menu.h}` (empty if §1.3 is struck).

**Expected:** identical, because no file of the Pi build's dependency set changes but one comment line.

### 4.2 P-2: the RP2040 image

Built at B and at R: `cmake -B <dir> -S <T>/firmware/rp2040 -DPICO_SDK_PATH=/home/francesco/pico/pico-sdk`, then `cmake --build <dir>`.

**Pass:**
- (a) `aminds_kbd.uf2` and `aminds_kbd.bin` at R are **cmp-identical** to B's; sha256 recorded;
- (b) **while `firmware/` and `include/aminds/am_packet.h` at B are unchanged since R0564's freeze** (`git diff df26962e B -- firmware include/aminds/am_packet.h` empty; true at `50b54669`; the header is compiled into the firmware, Gate 2 C-8), B's and R's `aminds_kbd.uf2` both have sha256 **`d9753901b13fede4865413d4d14fc3426947167b326f2834d4f245cf0adf1e89`**, the firmware on his RP2040 (`/home/francesco/aminds-target-images/rp2040-firmware/aminds_kbd-r0564.uf2`, which is read, never written), and are cmp-identical to that file. If a frozen release has changed either before B, (b) is reported not applicable and (a) stands alone;
- (c) the ELF `aminds_kbd.elf` is **not** compared byte for byte: its debug information and its symbol table name source files, and the units' paths change. Instead, the list of its allocated sections (`arm-none-eabi-readelf -SW`, every section with the `A` flag: name, address, size) is equal at B and R; the `.bin` of (a) is those sections' contents;
- (d) the diagnostic configuration (`-DAMINDS_TUSB_LOG=ON`) configures and builds at R without error (not compared: it is never the image of record).

**Result if it passes: the RP2040 is not reflashed** (ADR-0034 A2.3 (3)). The Roadmap's weaker proof, the host tests (P-3 (c)), is kept beside it.

### 4.3 P-3: the host

- (a) **The renames.** `git diff -M --name-status B R` lists the 24 moves of §1.1 as renames: 23 at `R100`, `am_hid_report.h` at its score (one line changed); `git diff -M B R -- <each renamed pair>` shows only §1.2's line.
- (b) **The file set.** The other files `git diff --name-only B R` lists are exactly §2.8's: `firmware/rp2040/CMakeLists.txt`, `CMakeLists.txt`, `tools/check_rpi4_driver_syntax.sh`, `tests/check_audio_lazy_structure.sh`, `src/hal/rpi4/am_disk_menu.h`, and files under `releases/R0566_USB_Sources_And_Move/`.
- (c) **The tests.** In a host build at B and one at R, the six targets `test_rp2040_firmware`, `test_pad_quirk`, `test_am_keymap`, `test_am_hid_report`, `test_am_hid_mount`, `test_dm_firmware` are built and run; **their standard output is identical, line for line, at B and R**, and every run exits 0. (A path appears in their output only on a `[FAIL]` line, through `__FILE__` in `test_am_keymap.c:22`'s macro and R0564's `dm_test.h:14`; a passing run prints none.) The `[PASS]` counts are recorded (R0564's Gate 3 recorded 91 for `test_rp2040_firmware`).
- (d) **The full verify at R:** a clean clone of R, `cmake -B build-verify`, then `flock -x /home/francesco/aminds-build/.timing.lock nice -n 19 cmake --build build-verify -j3 --target verify` (R0564's and R0563's freeze recipe), **VERIFY_EXIT=0**, no line beginning `[FAIL]`. The `[PASS]` line count is recorded; it equals B's count plus the lines §2.5's four commands add, B's count being a recorded freeze count of B itself if B is a freeze commit, otherwise measured the same way. A failure that is a known host-load flake of an unchanged test (R0563's freeze: R0536 T10 under load) is re-run once, as that freeze did, and recorded.
- (e) **`check_usbhid_move.sh` at B fails** (M1 and M2 at least: the folder does not exist), **at R passes every row**, and `--selftest` at R kills every mutant.

### 4.4 What is not run, and why

- **The host Oracle is not re-run.** It reads the machine, the Frozen Reference and the exporter (`src/machine/`, `reference/`, `tools/refexport/`, `tools/oracle/`), none of which R0566 touches (P-3 (b)), and the Pi images are cmp-identical (P-1). R0564 ran it because it changed the input path; R0566 changes no compiled byte of any machine or image.
- **No board sitting.** §6.

---

## 5. The acceptance tests (Gate 3 produces the evidence, Gate 4 reads it; host only)

| # | test | pass | record (`releases/R0566_USB_Sources_And_Move/docs/`) |
|---|---|---|---|
| AT-1 | ratification | ADR-0034 A2 and ADR-0088 RATIFIED by him after the blind Gate 2, **before the code commit** | `gate2_review.txt`, the ADR status lines |
| AT-2 | the Pi images (P-1) | (a), (b), (c) of §4.1 | `gate3/identity_record.txt` |
| AT-3 | the RP2040 image (P-2) | (a)-(d) of §4.2; `d9753901…` reproduced | `gate3/identity_record.txt` |
| AT-4 | the renames and the file set (P-3 (a), (b)) | 24 renames, 23 at R100; no file outside §2.8 | `gate3/identity_record.txt` |
| AT-5 | the units' tests (P-3 (c)) | six targets, identical output at B and R, exit 0 | `gate3/identity_record.txt` |
| AT-6 | the standing check (P-3 (e)) | FAIL at B; M1-M7 PASS at R; every mutant of §3 killed | `gate3/check_usbhid_move_out.txt` |
| AT-7 | the freestanding syntax check | all ten units (or eight, §2.4 (3)) compile freestanding inside `verify` | the verify log |
| AT-8 | the full verify (P-3 (d)) | VERIFY_EXIT=0, no `[FAIL]` line | `gate3/verify_record.txt` |
| AT-9 | the board | **none**: zero sittings | — |

**Order at Gate 3:** AT-1 first (no code before it); **then the directory-sweep step** (Gate 2 B-1): every check `verify` runs that reads `src/`, `tests/` or `firmware/` by directory (a recursive `grep -r`, `find`, `os.walk`, `git ls-files`, `git grep`, or a glob over a directory, rather than named files; run in a work tree with the renames staged, never in a `git archive` export, which has no index for `git ls-files` to read: Gate 2 attempt 2, C2-2) is listed by name, with the line that sweeps, in `docs/gate3/directory_sweeps.txt`, and each is run on the moved tree before the code commit; one that fails is amended where it lives, as §2.6 is, and joins §2.8's file set with a dated note (Gate 2 attempt 1 ran the find/grep-based checks on a simulated move and found only §2.6's row; the `git ls-files` checks, `tests/check_denise_process_structure.sh` and `tests/check_denise_structure.sh`, swept nothing in an export, and attempt 2 ran them in real work trees: both pass at base and at move. Gate 2 attempt 2, C2-2); then the code commit; then AT-4, AT-6, AT-5, AT-7/AT-8, AT-2, AT-3 (the cheap rows first). The builds run under `nice -n 19` and the verify under the timing lock, because another session builds and verifies R0565 on the same host.

**A failed row stops Gate 3.** An image that differs is a finding, never repaired by editing a unit (N2 a): the move is undone or narrowed, and the reason found first.

---

## 6. The board: no sitting

P1 is host only (Roadmap v2.3 §9B, P1's row: "host only: the units' host tests and the compiled objects (A3); 0 sittings").

**The identity proof makes a sitting unnecessary**, and this is a consequence, not only the Roadmap's word:
- every Pi image R0566 could ship is cmp-identical to the image built without it (P-1), so a boot of it would be a boot of an image already on his card;
- the RP2040 image is cmp-identical to the file already flashed on his RP2040 (P-2 (b)), so there is nothing to flash.

A sitting can only observe what an image does, and no image changes. Nothing is prepared for the board, and no board image is delivered.

---

## 7. What this spec does not decide

- Anything ADR-0034 A2.4 names for P2-P6 (the wire, the worker, the mailbox, the memory map, the default switch).
- The annotation of R-DM-FWHASH (SIMD Paths' register): proposed by Gate 0 (`ev_fw_reproducibility.md` F3), applied by the coordinator.
- Any change to a frozen release's file: `test_pad_quirk.c` (R0472), `test_dm_firmware.c` (R0564) and the frozen build scripts (`build_r0564_images.sh`, `build_stack_r0563_r0564_images.sh`, which clone an older commit) are unedited; ADRs and records citing the old paths are not rewritten (ADR-0034 A2.3 (4)). **Scripts that name the old paths are history too** (Gate 2 N-2), none run by `verify`: `docs/research/osd_hal/citations.sh` and `docs/research/osd_hal/unmapped_hid_keys.py` (the OSD research's citation and key-table tools, true of their date); `releases/R0564_Disk_Menu/docs/gate0/citations.sh` and `releases/R0564_Disk_Menu/specs/verify_citations_gate1.sh` (a frozen release's citation checkers). Re-run after the move they would report the old paths missing; that is expected and not repaired.

## 8. What Gate 2 is invited to check

1. That §1.1 is the whole set of units: every `firmware/rp2040/src/*.c` but `main.c`, every `firmware/rp2040/include/*.h` but `tusb_config.h` (`ls` at the base), and every `firmware/rp2040/tests/*.c`.
2. That no Pi source compiles or includes a unit at the base (Gate 0 sweep S2, S3; re-checked at Gate 3 by P-1 (c)).
3. That P-1's three configurations are the ones that matter (the shipped F, the board Oracle's H, the bootstrap default), and whether a fourth is owed. *(Gate 2 attempt 1: enough, N-6.)*
4. That M1-M7 test what ADR-0034 A2.3 (2) claims, and that each mutant would be caught by its own row.
5. §1.3 and §2.4 (3), the two edits a reviewer may call incidental.

## 9. Revision log

- **Revision 2 (2026-11-22, after Gate 2 attempt 1, BLOCKED):** B-1 (§2.6 the audio-lazy check's row (d) amended, two rows; §2.7 the overlap with R0561 declared, with the integration rule; §2.8 and P-3 (b) list the file; §5 a Gate 3 step names every `verify` check that sweeps by directory); B-2 (the two builds from `git archive` extracts at one fixed path outside every repository, for the H image's build identity); C-6 (M3 fails an unparsed include; M5 and M6 match the basename and any `usbhid` component; M6 also sweeps `src/hal/*.{c,h}`; MU3c, MU6c); C-7 (MU7 on `am_keymap.c`); C-8 (P-2 (b)'s precondition diffs `am_packet.h` too); N-2 (the scripts naming old paths dispositioned as history); N-4, N-5, N-6 recorded. Dispositions: `docs/gate2/response_1.md`.
- **Revision 1 (2026-11-22, Gate 1):** from `docs/gate0/move_plan.md`, with his D1 a; P-1's configure lines fixed from the recipes; P-2's ELF clause (the units' paths enter debug information and symbols; the allocated sections are compared instead); the same-clone, same-path procedure; M5 (b) made checkable (the six test targets); `--selftest` and its mutants named; the two missed units tried at the base (both compile freestanding); the Oracle's omission stated with its reason.
