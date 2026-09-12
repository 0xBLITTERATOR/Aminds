# R0449 — Gate 4 result, host part (2026-09-11)

Run by the `gate-new-mechanism-implementation` subagent (Opus 5)
immediately after its Gate 3, as `gate3_brief_hal.md` lists it. Branch
`release/r0449-kickstart-cold-start` at `d68869a9` (code) on base
`fb2f4d26`. The baseline images were built from this same worktree at
`fb2f4d26` before any change. Every build directory without the ROM is
outside every work tree; the Kickstart one is `build-rpi4-kickstart/`
inside the worktree, which git ignores. The ROM was read in place at
`/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom` (262,144
bytes, sha256 `ee05862d8102a084…`, re-verified before use).

**Every host check listed in the brief PASSES. There is no host oracle
difference.** One Gate 3 finding, G3-F1 (`gate3_notes.md` §3), predicts
that target acceptance 7 FAILS as pre-declared. That decision is needed
before the target session.

## 1. Host `verify` (acceptance 1)

| run | reading | verdict |
|---|---|---|
| default configuration (`build/`) | exit 0; **28,868** `[PASS]`, 0 `[FAIL]`, 164 RESULT lines; 0 compiler warnings | PASS |
| `-DCMAKE_BUILD_TYPE=Release` (`build_release/`) | exit 0; **28,868** `[PASS]`, 0 `[FAIL]`, 164 RESULT lines; 0 compiler warnings | PASS |
| PASS sets, default vs Release | identical (sorted `diff` empty) | PASS |
| `tools/check_rpi4_driver_syntax.sh` inside verify | `src/hal/rpi4/main.c` compiles freestanding, `-Werror`, without `AMINDS_KICKSTART` | PASS |

**Nothing under `src/machine/`, `include/`, `tests/`, `tools/` or the root
`CMakeLists.txt` changes** (`git diff --stat fb2f4d26..HEAD`: four files,
all in `src/hal/rpi4/`). Goldens, frozen guests and `sizeof(am_machine_t)`
are therefore untouched by construction. `main.c`'s `_Static_assert`
(1,320,176) compiles in all three cross builds.

## 2. Cross builds WITHOUT `AMINDS_KICKSTART_ROM` (acceptance 3, first half)

`cmake -B <dir> -S src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=<worktree>/tools/rpi4-baremetal.toolchain.cmake [-DAMINDS_ENGINE_PROFILE=ON]`,
then `cmake --build <dir>` and `cmake --build <dir> --target verify`.

| build | exit | `kernel8.img` | sha256 | warnings vs main | banner `grep -c` | `nm` `k_kickstart_rom`/`guest_run_kickstart` | boot-image checks |
|---|---|---|---|---|---|---|---|
| main `fb2f4d26`, default | 0 | 530,640 B | `d2f08964121510c6…` | reference: 4 × `freestanding.c:113 -Wstringop-overflow=` + the lto-wrapper serial note | — | — | — |
| main `fb2f4d26`, profile | 0 | 533,068 B | `618c5105422436…` | same set | — | — | — |
| **branch, default** | 0 | 530,640 B | `d2f08964121510c6…` | **identical** | **0** | **0** | 15/15 PASS |
| **branch, profile** | 0 | 533,068 B | `618c5105422436…` | **identical** | **0** | **0** | 15/15 PASS |

**Both images are byte-identical to main's** (`cmp`). The C-3 expectation
("byte identity is impossible") was written when the model change was
still inside R0449. Since the split, the model change (R0452) and the UART
hook (R0453) are on main, so the ROM-less image carries no difference at
all. This is also the strongest form of "every existing target stage is
unchanged in behaviour".

## 3. Cross build WITH the ROM (acceptance 3, second half)

| check | reading | verdict |
|---|---|---|
| configure in `build-rpi4-kickstart/` | `.gitignore:29` matches it; "build directory is ignored by git … allowed"; "Kickstart ROM accepted (262144 bytes, sha256 ee05862d…a5c113ca53)" | PASS |
| build | exit 0; `kernel8.img` **784,480 B**, sha256 `5783f9f2ebf627c66734bbb9da67b6e8749f6f7b2ba05144ae49f6f74b898b3c` | PASS |
| warnings | identical to main's default set | PASS |
| banner `=== Aminds R0449 - Kickstart 1.3 cold start ===` | `grep -c` = **1** (0 in both ROM-less images) | PASS |
| `tools/check_rpi4_boot_image.sh` | **15/15 PASS**, including the 1 MiB ceiling ("kernel8.img is 784480 bytes") and "no floating-point/SIMD instructions" (the ROM sits in `.rodata`, a separate read-only segment that `objdump -d` does not disassemble) | PASS |
| the embedded bytes | `k_kickstart_rom` is a local symbol at `0xF4D80`, size `0x40000`; its 262,144 bytes at image offset `0x74D80` equal the ROM file (`cmp` in place, no copy) | PASS |
| stage layout (strings in the image) | R0374/R0375/R0436/R0438/R0447 LISTEN present; R-PO and R-PO +pacing absent; R0422 absent (unreachable after the stage's `return`); the status and stop strings present | PASS |
| **ROM + profile** (`-DAMINDS_ENGINE_PROFILE=ON`, fresh directory outside the tree) | exit 1: "REFUSED - AMINDS_ENGINE_PROFILE is ON … (finding 4) … No kickstart_image.h was written"; no header present | PASS |
| **refusal test**: `<worktree>/r0449-refusal-scratch/` (`git check-ignore` → 1 beforehand) | exit 1: "REFUSED - the build directory … is inside the git work tree … and `git check-ignore -q` did not report it ignored (exit 1)"; no `kickstart_image.h`, no file mentioning `k_kickstart_rom`; directory deleted, `git status` clean | PASS |
| **tamper test**: `/home/francesco/Amiga_ROM/.tamper-test.rom`, one byte XOR 0x01 at offset `0x20000` (`cmp -l`: 1 difference), configured from a directory outside every work tree | exit 1: placement "allowed", then "REFUSED - sha256 8e03dfde… is not Kickstart 1.3 rev 34.5's ee05862d…"; no header; copy and directory deleted (the ROM directory holds only the original) | PASS |
| extra: a stale-header placeholder (not ROM bytes) in the configured directory, tampered ROM | refused; placeholder **removed** (G3-D1) | PASS |
| extra: git "not found" (`-DAMINDS_GIT_EXECUTABLE=…-NOTFOUND`) inside the work tree, under the ignored `build/` | refused: "…git was not found, so its ignore status cannot be established"; no header; deleted | PASS |

Not exercised: git exiting 128 (e.g. "dubious ownership") cannot be
produced here without changing the repository's ownership. The code treats
it exactly like exit 1 (anything other than `"0"` is refused).

## 4. Staged images (local only — finding 2; never committed or pushed)

| file | bytes | sha256 |
|---|---|---|
| `~/aminds-target-images/kernel8-r0449-kickstart.img` | **784,480** | `5783f9f2ebf627c66734bbb9da67b6e8749f6f7b2ba05144ae49f6f74b898b3c` |
| `~/aminds-target-images/kernel8-r0449-main-rpo.img` | **530,640** | `d2f08964121510c6ae313e430d7145a24de468f417ffcd0815c3be4f0001be7f` (= main `fb2f4d26`'s default image) |

`~/aminds-target-images/` is outside every git repository. The Kickstart
image embeds the ROM's bytes (L1-d: it must not leave Francesco's machine).
The ROM-less image is the one the run sheet's extra R-PO boot needs.

## 5. Host predictions for the target session (informational)

The model is deterministic from reset, and the sinks only observe: the
output below is identical with the display and audio sinks attached. A
host replica of the runner's machine-side half (same load, reset and
per-step order; scratch, not committed) prints what the target's lines
must carry in these fields. The ratio, the audio counters and the health
fields are the target's own. As in R0375, a divergence in these fields is
a porting defect to investigate.

```
reset PC=$00FC00D2  LED: CIA-A PA1 pin=1 at reset
LED: CIA-A PA1 pin 1->0 at frame 16 cck 1179727
LED: CIA-A PA1 pin 0->1 at frame 16 cck 1179742
LED: CIA-A PA1 pin 1->0 at frame 107 cck 7642872
t=5s frame=251 pc=$00FC5E46 dmacon=$03F0 bplcon0=$1302 color00=$0FFF max_step_cck=68241
t=10s frame=500 pc=$00FE9C5A dmacon=$03D0 bplcon0=$0302 color00=$0FFF max_step_cck=68241
t=15s frame=751 pc=$00FE9C42 dmacon=$03D0 bplcon0=$2302 color00=$0FFF max_step_cck=97
t=20s frame=1001 pc=$00FC0726 dmacon=$03D0 bplcon0=$2302 color00=$0FFF max_step_cck=97
t=25s frame=1252 pc=$00FE5A68 dmacon=$03D0 bplcon0=$0302 color00=$0FFF max_step_cck=97
t=30s frame=1502 pc=$00FE8638 dmacon=$03D0 bplcon0=$2302 color00=$0FFF max_step_cck=97
t=35s frame=1752 pc=$00FC0780 dmacon=$03D0 bplcon0=$0302 color00=$0FFF max_step_cck=97
t=40s frame=2003 pc=$00FE9C88 dmacon=$03D0 bplcon0=$2302 color00=$0FFF max_step_cck=97
t=45s frame=2253 pc=$00FE9C7C dmacon=$03D0 bplcon0=$2302 color00=$0FFF max_step_cck=97
t=50s frame=2504 pc=$00FE9378 dmacon=$03D0 bplcon0=$0302 color00=$0FFF max_step_cck=97
t=55s frame=2754 pc=$00FE9C4C dmacon=$03D0 bplcon0=$2302 color00=$0FFF max_step_cck=97
t=60s frame=3004 pc=$00C03A86 dmacon=$03D0 bplcon0=$0302 color00=$0FFF max_step_cck=97
```

The target line carries more fields (`ratio`, `fifo_empty_drains`,
`max_drain_gap_us`, `throttled`, `temp_mC`) and a `[R0449 KS]` prefix, and
prints the reset PC in the opening line. `bplcon0` alternates because the
status instant falls at different points of a field that the Copper
reprograms.

**Audio on the model:** DMACON's AUD0–3EN are clear throughout. The tap's
only change is one DC step on LEFT, 0 → −5504 at frame 318 (≈ 6.4 s),
constant afterwards. So there is no tone, and possibly one click on the
jack.

**Acceptance 7, predicted (G3-F1):** `fifo_empty_drains` rises through the
t=5 s and t=10 s lines and is flat from t=15 s; `max_drain_gap_us`
(cumulative) stays in the milliseconds. That is a **FAIL as pre-declared**,
and `max_step_cck` attributes it to the Copper-held steps. PREDICTED FROM
HOST EVIDENCE — A72 TO VERIFY.

## 6. Hand-off

Target acceptance 4–7 is **Bare-Metal Target Validation, Francesco's
alone**, and none of it was attempted or simulated here. The run sheet is
the release document's (one session: the Kickstart image, then one
ordinary boot of `kernel8-r0449-main-rpo.img` for the A72 reading owed by
R0450/R0452/R0453). **Before that session, G3-F1's decision** (options
(i)–(iii) in `gate3_notes.md` §3) belongs to Francesco or the orchestrating
session. The staged Kickstart image implements option (i) as it stands.
