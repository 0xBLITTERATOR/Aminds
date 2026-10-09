# R0534 follow-up - the search for the stub revision (Francesco's option (b), 2026-10-09)

**Model in force: Sonnet** (Sonnet 5.5). Not a Gate of R0534, which stays frozen; this is the comparison Francesco decided on after the NO MATCH ("b), with (a) if it finds no match", `R0534_Substrate_Probe.md`, last section). Local only; nothing pushed or tagged. No closed-firmware byte was acquired, stored or decoded; no stub source file or built byte is committed (ADR-0073 S3/S4: cited at a pin, quoted, never copied).

## Verdict

**MATCH, one revision: `raspberrypi/tools` `fc0e73c13865450e95edd046200e42a6e52d8256` (2020-09-24, "armstub8: Initialize ACTLR here too (closes #114)"), `armstubs/armstub8.S`, sha256 `af6ed222708c9227591165a5c8cdcf0e4be252122b3bd065fcd42c15f7ee9bf8`, built as the `armstub8-gic` variant (`-DGIC=1 -DBCM2711=1`): 15 of 15 windows equal the board's, and `d8`/`e0`/`e8` equal (all zero).** No other revision nor variant of any revision matches. The plain and the high-peripheral variants of the same revision do not (3 of 7 and 13 of 15).

R0533's pin (`439b6198`, file sha256 `a8b323ec...`) is the **next** revision of the file: `armstub8.S` changed only once between the two (`2e59fc67`, 2021-07-05, "armstub8: Initialize CPTR_EL3 with zeros (#123)"). `439b6198` itself touched `armstub.S` only; its `armstub8.S` is `2e59fc67`'s. `13474ee7` (2021-10-31) also touched `armstub.S` only.

## Method

1. `git clone --filter=blob:none https://github.com/raspberrypi/tools` into a new empty scratch directory (deleted at the end). `git log -- armstubs/` lists 25 commits (2016-04-04 to 2022-07-11); `git log -- armstubs/armstub8.S` lists the 11 revisions of the file tested below. The history of the directory was read for a move: it ends at `439b6198`, the repository's head; no later commit exists. (The prebuilt `armstub*.bin` files of `raspberrypi/firmware` were not looked at: they are built bytes, and a source match made them unnecessary.)
2. For each of the 11 revisions of `armstub8.S`: `git show <commit>:armstubs/armstub8.S` into a scratch directory, then **the tool's own build** (`compare_stub_dump.py` `build_all`, i.e. `docs/sources/stub_build_recipe.sh`: `aarch64-none-elf-gcc -c`, `ld --section-start=.text=0`, `objcopy -O binary`, padded to 256), the same toolchain (`arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf`), the same three variants, the tool's own `digests()` (FNV-1a 64 over the same 15 windows) and its `parse_capture()` on `tests/target/01-probe.log`. The tool was **not edited**; a scratch script (kept as `docs/sources/stub_revision_search.py`, which stores nothing) imports its functions from the unedited file by absolute path and does not apply the sha256 refusal, which is the only thing it bypasses. The tool's "refuse an unpinned copy" rule is thereby met by this record, not by the tool: **the tool still refuses `fc0e73c`'s file; a re-pin needs the tool's `PIN` changed in a release (R0535's or a chore), not here.**
3. Makefile: `fc0e73c` and `439b6198` have identical `armstubs/Makefile` (the diff of the directory between them is `armstub.S` and `armstub8.S` only); the recipe's flags are the Makefile's. Older revisions' Makefiles were not separately used (the revisions before `7f4a937`, 2018-05-23, have no BCM2711 define; the recipe's `-DBCM2711=1` is then a no-op). No Makefile flag change affects the match.

## Results

Windows equal to the board's, of those the build defines (7 for a 256-byte build, 15 for 512 bytes). `words` is the tool's `d8/e0/e8` test.

| commit | date | `armstub8.S` sha256 (12) | plain | GIC | GIC + high-peri | note |
|---|---|---|---|---|---|---|
| `2e59fc67` (= pin `439b6198`) | 2021-07-05 | `a8b323ec705e` | 1/7 | 10/15 | 9/15 | the NO MATCH of Gate 4 |
| **`fc0e73c1`** | **2020-09-24** | **`af6ed222708c`** | 3/7 | **15/15** | 13/15 | **MATCH (GIC)**; differs at `0A0`, `140` for high-peri |
| `86d54c61` | 2020-04-22 | `91e7cf217f7e` | 1/7 | 9/15 | 8/15 | |
| `fd1373e6` | 2020-01-10 | `2937d73cee17` | 1/7 | 9/15 | 9/15 | |
| `4a335520` | 2019-09-23 | `ccdd346b2f84` | 1/7 | 9/15 | 9/15 | |
| `7f4a937e` | 2018-05-23 | `f0eaa72603f7` | 1/7 | 9/15 | 9/15 | BCM2711 support added |
| `2b2d2046` | 2016-04-18 | `665dd8a54ac7` | 1/7 | 1/7 | 1/7 | 256-byte builds only |
| `9d4650eb` | 2016-04-08 | `ff7b9f6a1332` | 1/7 | 1/7 | 1/7 | |
| `a6731ee9` | 2016-04-06 | `c075557e5ed2` | 0/7 | 0/7 | 0/7 | |
| `39a0fcd7` | 2016-04-05 | `6382e703d558` | 0/7 | 0/7 | 0/7 | |
| `920c7ed2` | 2016-04-04 | `86d3e21a1a70` | 6/15 | 6/15 | 6/15 | first commit; builds to 32768 bytes |

`d8`/`e0`/`e8` were equal (zero) in every build; they discriminate nothing.

**How strong is the match.** Fifteen 64-bit digests equal, of which nine are over non-zero content (`000`-`0A0`, `100`-`140`; the six windows `0C0`, `160`-`1E0` are zero padding and agree trivially for any build that pads to 512). The pin's build agrees on the four content windows outside `020`-`0BF` only; the five windows `020`-`0A0` that failed at Gate 4 are exactly the ones in which `fc0e73c` and `2e59fc67` differ. A collision of five independent 64-bit digests by a wrong source is not credible; the match is of **source and flags** (with this assembler), still hypothesis-grade as to what the firmware really contains (it is equality of bytes at 15 windows, not of the whole 512 bytes: `0xF0`-`0xFF` is patched by the firmware and excluded, and `0xD8`-`0xEF` are zero on both).

## Why the pin and `fc0e73c` differ, and what that means

The whole source difference between `fc0e73c` and the pin (`git diff fc0e73c 2e59fc67 -- armstubs/armstub8.S`) is **one instruction group** in `_start`, the "Enable FP/SIMD" step:

- `fc0e73c` (matching): a comment "All set bits below are res1; bit 10 (TFP) is set to 0", `mov x0, #0x33ff`, `msr CPTR_EL3, x0` (`armstub8.S:118-120`);
- pin (`2e59fc67`): "Bit 10 (TFP) is set to 0", `msr CPTR_EL3, xzr`.

One instruction fewer in the pin shifts every later instruction by 4 bytes: that is why window `000` (up to the `CPTR_EL3` write) and `100`-`140` (`setup_gic`, past `.org 0x100`) agree and `020`-`0BF` do not, the pattern seen at Gate 4. The `.org` placement of the spin table, the literal pool's content and everything else is the same source. Gate 4's leading explanation ("a different revision of the source than the pin", V12b) is thus confirmed in direction: the firmware's stub is the *older* revision.

**Consequences for the hypotheses R0535 would rely on** (all facts about the matching *source*; hypothesis-grade until a core is released on the board):

| item | in `fc0e73c` | differs from `439b6198`? |
|---|---|---|
| spin table | `spin_cpu0` 0xD8, `spin_cpu1` 0xE0, `spin_cpu2` 0xE8, `spin_cpu3` 0xF0 (`.org`, `:176-190`); the firmware reads the stub magic and clears the next 8 bytes, "leaving the location suitable for use as spin_cpu3" (`:191-193`) | no |
| the secondary loop | `mrs x6, MPIDR_EL1; and x6, x6, #3; cbz x6, primary_cpu`; `adr x5, spin_cpu0; secondary_spin: wfe; ldr x4, [x5, x6, lsl #3]; cbz x4, secondary_spin; mov x0, #0; b boot_kernel`; `boot_kernel: mov x1,#0; mov x2,#0; mov x3,#0; br x4` (`:152-170`) | no (at `:155-161` in the pin, one line earlier) |
| `CPTR_EL3` | written `0x33ff` (TFP bit 10 = 0, bit 31 TCPAC = 0) | **yes**: the pin writes zero. Both leave TFP and TCPAC clear. R-PROBE-TCPAC's observation on core 0 (reads untrapped) agrees with either; the stub's write is the same on every core |
| `ACTLR_EL3` | `ACTLR_VAL = BIT(0)|BIT(1)|BIT(4)|BIT(5)|BIT(6)` written (`:128`) | no |
| SMPEN / `CPUECTLR_EL1` | `mov x0, #CPUECTLR_EL1_SMPEN; msr CPUECTLR_EL1, x0` (`:131-132`): a **full-register write of `0x40`** (so the prefetch fields are zero), on **every** core that runs `_start`, before the primary/secondary split - matching the board's `0x40` on core 0 | no |
| `L2CTLR_EL1` | read-modify-write `orr 0x22` (`:105-108`), on every core | no |
| `CNTFRQ_EL0` | `OSC_FREQ` 54,000,000 for BCM2711 (`:54, :111-112`) | no |
| `SCTLR_EL2` | `0x30c50830` (`:141-142`), then `eret` to EL2h | no |
| GIC | `setup_gic` at `.org 0x100` (`:215-236`): `IT_NR` 8; the secondary cores write `GICD_CTLR` `3`; `GICC_CTLR` `0x1e7`, `GICC_PMR` `0xff` (`:225-228`) on each core that reaches it; standard peripheral window `0xff841000`/`0xff842000` | no |
| `stub_version`, `dtb_ptr32`, kernel entry words at `0xF0`-`0xFF` | as the pin | no |

The check script `docs/sources/verify_stub_fragments_fc0e73c.sh <armstub8.S>` (fetched by the reader from `https://raw.githubusercontent.com/raspberrypi/tools/fc0e73c13865450e95edd046200e42a6e52d8256/armstubs/armstub8.S`) verifies the sha256 and the 19 short fragments above; run on the fetched copy it printed `FC0E73C FRAGMENTS VERIFIED`. R0533's `verify_stub_pin.sh` run on the same file fails on **exactly one** fragment, the `CPTR_EL3` line (and the sha256 check); every other R0533 fragment is present. R0534's `verify_stub_fragments.sh` likewise fails only on the sha256 and `msr CPTR_EL3, xzr`. So of R0533's and R0534's quoted fragments, **only the `CPTR_EL3` excerpt differs**; the rest hold in both revisions. R0535 relying on any line number takes it from this record (`fc0e73c`), not R0533's (one less from `_start`'s `:120` on).

## Proposal (re-pin; R0533's frozen record is not edited)

**Proposed:** R0535's Gate 0 treats `raspberrypi/tools` `fc0e73c13865450e95edd046200e42a6e52d8256` `armstubs/armstub8.S` (sha256 `af6ed222708c9227591165a5c8cdcf0e4be252122b3bd065fcd42c15f7ee9bf8`, built `armstub8-gic`) as the stub pin **in place of `439b6198`** for the facts above, under ADR-0073 S3/S4 (open source, quoted, never copied; hypothesis-grade). The caveats stay: (i) the match is of bytes at the 15 windows, with the 15.2 toolchain; it does not show the firmware's *whole* stub, only its first 0x100 bytes and the GIC block; (ii) the firmware patches `0xF0`-`0xFF`; (iii) the stub on the card is the one `start4.elf` of 2026-06-18 selects on this Pi 4 with this `config.txt`; a firmware or `config.txt` change re-opens R-PROBE-FWREV; (iv) **park-and-release is still not confirmed on silicon** - that is R0535's sitting (ADR-0073's row). The tool's `PIN` constant was not changed (the tool is part of the frozen release); R0535 adds its own tool or a chore does.

No toolchain difference was needed: the `aarch64-none-elf` 15.2 assembler reproduces the board's bytes at 15 of 15 windows; nothing suggests an encoding-choice difference.
