# R0468 — Gate 3: the guard, and the two defects it took to get right

**2026-09-17.** Implemented against `specs/boot_image_check_tool_guard.md`, on
the tree at `51c402cf`. Every figure below was produced by running the script,
and every run's output is committed beside this file in `docs/evidence/`.

---

## What changed

**One file of production code:** `tools/check_rpi4_boot_image.sh`, 484 → 553
lines. A guard block before the first verdict, and eight `if`/`fi` pairs around
the tool-dependent groups **inserted around them, not re-indenting their
bodies** — so not one grep, awk field, threshold or message of the sixteen
clause groups changed. That is what makes A1 checkable at all.

**One acceptance harness:** `releases/R0463_SD_Storage_Path/tests/host/check_r0463_clauses_bite.sh`
gains A7's mutation, taking it from 14 mutations to 15.

## The acceptance criteria, each with its measurement

| # | criterion | result |
|---|---|---|
| **A1** | with the tools present the output is **byte for byte** what it was | **`diff` empty**, exit 0, 40 `[PASS]` / 0 `[FAIL]` — and re-proved a second time after the message repair below |
| **A2** | with all three tools absent, **no `[PASS]` from T1–T8** | **none**; before the change the same run produced **eleven** |
| **A3** | one `[FAIL]` per missing tool, naming tool **and** override variable | **three**, each naming the binary and its `RPI4_*` variable |
| **A4** | the 23 source-level results are still produced | **24 passes** — the 23 plus `kernel8.img is … bytes`, which uses `wc -c` |
| **A5** | exit status non-zero | **exit=1** |
| **A6** | one tool absent at a time withholds only that tool's groups | **40 → 39 / 35 / 30** for `READELF` / `OBJDUMP` / `NM` absent, and **24** with all three |
| **A7** | the new clause is **shown to bite** | **15 mutations, 15 distinct failures, rc=0** — without the guard an absent `nm` brings the vacuous pass back; with it, it does not |
| **A8** | host `verify` green, **and** the cross `verify` still passes on a real image | host: **rc=0, 29,365 `[PASS]`, 0 `[FAIL]`** — unchanged, as it must be, since the host `verify` does not exercise this cross-build script. Cross: **discharged by A1's own run**, which is the same invocation the cross target makes — the three tools from `RPI4_TOOLCHAIN_BIN`, against `build-rpi4-kickstart`'s real ELF and `kernel8.img` — and it reads exit 0 with 40 passes. Stated this way rather than claiming a separate cross-target run, which was not made |

**A6's arithmetic closes the partition rather than making it plausible.** The
baseline is 40 passes. `READELF` absent removes 1 (T1). `OBJDUMP` absent removes
5 (T2's one, T7's four). `NM` absent removes 10 (T3's two, T4's one, T5's one,
T6's five, T8's one). All three absent removes 16, giving 24 — which is exactly
the A2 run's count, reached independently. The eight groups' passes are
accounted for one by one, with none left over and none double-counted.

## Two defects of my own, found here and repaired here

**1. The message denied results it had just produced.** The first
implementation printed the whole list of eight withheld groups whatever was
missing. Acceptance criterion **A6** caught it: with only `READELF` absent the
script announced it had not performed the floating-point scan, `.bss`,
`_stack_top`, the undefined-symbol check and the storage entry points — **while
performing all of them and printing their passes three lines below**. A check
that says something it has not established is the defect this release removes;
saying it in the other direction is the same defect wearing a hat. The list is
now built from the tools actually absent, and A6 re-run shows each run naming
only its own withheld groups.

**2. The first A7 mutation matched nothing, and the harness caught it.** The
mutation targeted `if ! command -v "${bin}" …`, and **perl's `\Q…\E` suppresses
metacharacters but not interpolation**: `${bin}` was interpolated as an empty
perl variable, so the pattern could never match. The run reported
`[FAIL] R0468's tool guard: the mutation changed nothing - it would prove
nothing` — the harness refusing to credit a mutation that changed nothing, which
is the guarantee it exists to give and the reason A7 was specified through it.
Repaired by targeting `for t in OBJDUMP NM READELF; do`, which contains no `$`.

Both are recorded rather than quietly fixed, because in both cases the thing
that caught the defect was an acceptance criterion doing its job, and that is
worth more to the record than a clean narrative.

## What this release did **not** touch, deliberately

- **R0435 D3's *"inlined away under LTO"* branch** stays byte for byte (I-TG2);
  A1's empty diff is the proof, since that branch is on the tools-present path.
- **The LTO vacuity** (`src/hal/rpi4/CMakeLists.txt:74`) is a different defect,
  already repaired at R0435, and is not conflated with this one.
- **Printing `dsk_overflows`/`dsk_underruns`** is a different objective and stays
  out, per §28.3.

## Residual carried forward

**R-TG1** stands and is unchanged by this Gate: the script has now had **two**
vacuity defects, and neither was found by the script itself. A7's mutation
covers only the new clause. Owner: Platform Output; trigger: a third.
