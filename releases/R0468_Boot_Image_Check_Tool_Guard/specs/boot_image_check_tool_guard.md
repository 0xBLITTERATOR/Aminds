# R0468 — Gate 1 specification: the boot-image check learns what it cannot evaluate

**2026-09-17.** Written against `tools/check_rpi4_boot_image.sh` as it stands at
commit `2dc4d00c` (484 lines), and against `src/hal/rpi4/CMakeLists.txt` — **not
against the release document's prose**. Every line range below was read out of
the script. Gate 0's findings and their measurement: `docs/research_gate0.md`.

---

## 1. What this release changes, and what it must not

**It changes one thing:** the script decides, once and up front, whether the
three cross binutils it needs are available, and says so instead of producing
verdicts that cannot mean anything.

**No clause's logic changes.** Not one grep, awk field, threshold or message of
the 16 clause groups is touched. This is Manifest §6.5's smallest correct change,
and it is also what makes acceptance criterion **A1** below checkable at all: with
the tools present the script's output must be **byte for byte** what it is today.

**Three things are explicitly out of scope**, each recorded so a later reader does
not think they were missed:

| out of scope | why |
|---|---|
| the **LTO vacuity** (`CMakeLists.txt:74`, *"three symbol checks vacuous by inlining"*) | a different defect, repaired at **R0435 D3**. Its `else` branch is correct for its own case and must survive unchanged — see I-TG2 |
| printing `dsk_overflows` / `dsk_underruns` | a different objective; §28.3 forbids bundling it here. It stays the next candidate |
| making any clause stricter, or adding clauses | this release is an instrument repair, not an instrument extension |

## 2. The tool partition, enumerated so Gate 3 does not re-derive it

**Tool-dependent clause groups (7).** They must not run when their tool is
absent:

| # | clause group | lines | tool |
|---|---|---|---|
| T1 | ELF entry point is `0x80000` | `:26-33` | `READELF` |
| T2 | no floating-point/SIMD instruction in the disassembly | `:35-59` | `OBJDUMP` |
| T3 | `.bss` size and 8-byte alignment of both bounds | `:78-103` | `NM` (via `sym_addr`, `:76`) |
| T4 | `_stack_top` above `__bss_end` and inside RAM | `:105-122` | `NM` |
| T5 | the linked image has no undefined symbols at all | `:124-132` | `NM` |
| T6 | the five libc symbols resolve, are undefined, or were inlined | `:147-156` | `NM` |
| T7 | the four libc symbols do not call themselves | `:159-167` | `OBJDUMP` |
| T8 | the eleven storage and block-device entry points are defined | `:263-283` | `NM` |

**Source-only clause groups (9), 23 passes.** They need no toolchain and **must
still run**:

`:61-68` image size (`wc -c`) · `:174-185` the audio drain never prints ·
`:193-226` the three DMA-path files never print, never call the mailbox, never
call storage · `:231-249` the EMMC2 block device never prints or calls the
mailbox · `:301-349` the storage stage's wiring, five properties ·
`:363-394` `am_fb_rpi4_flip` cleans before its early return and its post ·
`:409-456` the controller's instrument window, four properties ·
`:458-482` the embedded guest image's two hashes.

*(`sym_addr` at `:76` is a helper, not a clause; it may stay where it is.)*

## 3. The guard

**Placement.** Immediately after the three assignments at `:22-24` and **before**
the first clause at `:26`. Nothing may print a verdict before the guard has run.

**Shape.** The one `tools/check_r0463_line_spelling.sh:60` already uses, extended
to report every missing tool rather than the first:

- for each of `OBJDUMP`, `NM`, `READELF`, test availability with
  `command -v "${TOOL}" >/dev/null 2>&1`;
- accumulate the missing ones (the `MISSING` accumulation of
  `tests/check_fatfs_vendoring.sh:41`), so one run names all three rather than
  sending the operator round three times.

**What it prints when a tool is missing.** One line per missing tool, in the
script's existing `  [FAIL] …` shape, and each line **names both the tool and the
environment variable that overrides it** — `RPI4_OBJDUMP`, `RPI4_NM`,
`RPI4_READELF`. A message that says only *"objdump not found"* sends the reader
to `PATH`; the variable is what the cross `verify` actually sets
(`src/hal/rpi4/CMakeLists.txt:494-505`), and today's operator has no way to guess
that from the failure.

**What it does then.**

1. **The tool-dependent groups T1–T8 do not run at all.** Not skipped silently,
   not attempted: the script states, once, which checks it is therefore not
   performing.
2. **The source-only groups still run**, unchanged, and report as they do today.
3. **The script exits non-zero.** A run that could not evaluate the FP/SIMD
   guarantee has not established it, and must not look as though it had.

**Why refuse rather than skip** — settled at Gate 0 on this repository's own
precedent, four scripts deep (`check_r0463_line_spelling.sh:60`,
`check_storage_confinement.sh:23`, `check_fatfs_call_sites.sh:58`,
`check_fatfs_vendoring.sh:41`), and not on taste. A skip is worse here than
anywhere else in the tree, because the clause it would hide is T2, which guards
against a trap on real hardware in an image whose `CPACR_EL1` is never
configured.

**Why this cannot break a build.** The cross `verify` target passes all three
tools explicitly from `RPI4_TOOLCHAIN_BIN` and cannot be configured without the
toolchain, so in the one invocation that governs a release the guard never fires.

## 4. Acceptance criteria

| # | criterion | how it is checked |
|---|---|---|
| **A1** | **With the tools present, the script's output is byte for byte what it is today.** | run the script at `2dc4d00c` and after the change against the same ELF and `kernel8.img`, and `diff` the two outputs: empty |
| **A2** | With all three tools absent, **no `[PASS]` is emitted by any of T1–T8** | the run of `docs/research_gate0.md` §1 repeated: today it yields eleven vacuous passes, after the change none |
| **A3** | With all three tools absent, **one `[FAIL]` per missing tool**, each naming the tool and its override variable | same run: three such lines, and the four of today's misleading image-defect failures gone |
| **A4** | With all three tools absent, **the 23 source-level results are still produced** | same run: the nine source-only groups report exactly as at `2dc4d00c` |
| **A5** | With all three tools absent, **exit status is non-zero** | same run |
| **A6** | With **one** tool absent (each of the three in turn), only that tool's groups are withheld | three runs; `READELF` absent withholds T1 alone, `OBJDUMP` absent withholds T2 and T7, `NM` absent withholds T3–T6 and T8 |
| **A7** | **The new clause is shown to bite** | a mutation added to `releases/R0463_SD_Storage_Path/tests/host/check_r0463_clauses_bite.sh`: with the guard removed from a scratch copy, the absent-tool run must produce a `[PASS]` from a tool-dependent clause — i.e. the harness fails unless the unguarded copy misbehaves. That harness already asserts the unmutated copy passes first, which is what keeps this from being vacuous in its turn |
| **A8** | Host `verify` is green, and the cross `verify` still passes on a real image | `cmake --build build --target verify`; and the cross target against `build-rpi4-kickstart` |

**A1 and A7 are the two that matter.** A1 is what proves the repair changed
nothing it was not meant to change; A7 is what stops this release from adding a
guard that cannot fail — which would be the same defect in a new place.

## 5. Interpretations and residuals, with owners and triggers

| id | statement | class | owner / trigger |
|---|---|---|---|
| **I-TG1** | A run that withholds T1–T8 has **not** validated the image; the non-zero exit is the whole signal, and no caller may read a partial run as an image verdict | interpretation | Platform Output; trigger: any caller that inspects individual lines rather than the exit status |
| **I-TG2** | R0435 D3's *"inlined away under LTO"* branch (`:153-155`) stays **byte for byte** as it is. With `NM` present its behaviour is unchanged; it is only reachable-with-meaning when T5 has actually run | constraint | Platform Output; trigger: any future change to the libc loop |
| **I-TG3** | The guard tests the three tools **as resolved**, including the `NM` default derived from `OBJDUMP` by string substitution (`:23`) — a caller who overrides `RPI4_OBJDUMP` alone gets an `NM` derived from it, and the guard must report the derived path it actually tried | interpretation | Platform Output; trigger: a report naming a tool nobody set |
| **R-TG1** | The script is 484 lines and has now had **two** vacuity defects — the LTO one (R0435) and this one — both found from outside it. Neither was found by the script itself, and nothing in it asserts its own clauses can fail | residual | Platform Output; trigger: a third. The mutation harness added at A7 is the first step toward closing this, and it covers only the new clause |

## 6. Gate 3 will need

- the change itself, at `:22-24` and a new block before `:26`;
- `T1–T8` made conditional on their tool, by the smallest mechanism that leaves
  their bodies untouched;
- the A7 mutation in the clauses-bite harness;
- the A1 diff, captured and committed as this release's own evidence.

**No ADR, no escalation, no board time.** If Gate 3 finds that any of the above
cannot be done without touching a clause's logic, it stops and says so rather
than widening quietly.
