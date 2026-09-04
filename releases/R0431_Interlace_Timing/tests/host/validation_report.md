# R0431 — Gate 4 validation report (host)

**Date:** 2026-09-04. **Branch:** `release/r0431-interlace-timing` at
22bd986 (six commits on top of main 356154a). **Gate 4 performed by:**
the orchestrating session, independently of the Gate 3 subagent's own
run. **Model in force, read from the settings files:** the project's
`.claude/settings.json` carries a `permissions` block and nothing else;
`~/.claude/settings.json` carries `"model": "opus"` and no
`fallbackModel` or `effortLevel` key (the session model is what it is;
rule 14 records the configuration, not a guess).

## Independent verification

```
cmake --build build --target verify        (Debug tree, incremental)
verify exit 0
28,205 [PASS]   0 [FAIL]
```

Baseline at main 356154a, recorded by Gate 3 before any edit: 28,096 /
0 / 158 invocations. Delta: +109 checks, +1 invocation — exactly
`test_interlace_timing`'s 109 checks in ten groups; no other suite's
count moved (Gate 3's per-invocation re-parse, not re-derived here — the
totals were re-run and match).

Structural checks inside `verify`: `check_bus_discipline.sh` (6 PASS),
`check_no_dynamic_allocation.sh`, `check_denise_structure.sh`,
`check_blitter_structure.sh`, and `tools/check_rpi4_driver_syntax.sh`,
which is the in-`verify` target that evaluates the HAL's
`_Static_assert(sizeof(am_machine_t) == 1319000u)` — evaluated, PASS
(the 2026-09-02 erratum's rule: a check nobody runs is a comment; this
one ran).

The RPi4 cross build was also re-run at Gate 4: `cmake --build
build-rpi4` exit 0 (`kernel8.img` 416,419 bytes, sha256
07fc1563…be9e37), and its build-time checks `cmake --build build-rpi4
--target verify` — **14 [PASS], 0 [FAIL]** (the count is the current
target's, not R0375's sixteen; none failed). Building an image is not
Bare-Metal Target Validation, and none was performed.

## Obligations 1–10, checked against the suite

| obligation | group in `test_interlace_timing.c` | checked |
|---|---|---|
| 1 LACE = 0 invariance | group 10 + the full `verify` | every pre-R0431 assertion green; the R0325 closed-form parity oracle still agrees with the flop (F-IL3's indistinguishability, asserted by an oracle written before the claim) |
| 2 PAL alternation 312/313, LOF 0/1 | group 2 | fields measured wrap-to-wrap (R-5), cross-checked against `am_timing_lines_per_frame` |
| 3 NTSC four-field pattern | group 3 | last-line lengths short/long/long/short; 262/263/262/263; the 238,875 total asserted, no per-field figure (a per-field oracle was applied as a mutation and rejected as a wrong oracle) |
| 4 LOF via VPOSR; vpos 312 | group 4 | LOF after VERTB; V8 = 1, VHPOSR V7–V0 = 56 |
| 5 hires_playfield.asm, both arms | group 5 | BPL1PTH $20000 on long fields, $20050 on short; the 640-pixel oracle field-dependent |
| 6 per-field events | group 6 | COP1LC restart, VERTB, CIA-A TOD, CC-21 once per field of either length; CIA-B TOD 313 per long field, asserted CONDITIONAL on H-9 in its own message |
| 7 C-IL1 / C-IL3 | group 7 | mid-field write inert until the wrap; a write on a field's LAST colour clock is seen by that wrap (the assertion added when the "setter after the tick" mutation survived); a long field completes after LACE is cleared |
| 8 the 313th line | group 8 | a published line with `vpos` 312, all border under $2C81/$2CC1 |
| 9 bench | group 1 | NULL/uninit rejected; dirty-state reset clears the three flops (the assertion added when a deleted `lof = 0` survived); 141,875 ticks → two wraps; `am_timing_field_is_long` 0/1/0 |
| 10 Copper across fields (node005C) | group 9 | COPER raised just after the display's first line; the 68000 handler rewrites COP1LC; the restart picks the second list next field, on both field lengths |

Mutations: all of D6's listed mutations caught (Gate 3 notes §6), the
two that initially survived now caught by the two assertions named
above. Gate 4 re-read those two assertions and the R-5 measurement
helper (anchor = the wrap that begins the field) and accepts both.

## Bounds audit (Manifest §6.5)

`git diff --stat main..HEAD`: 28 files. Every one is named in ADR-0040
D6 or its Amends list, with the single recorded exception
`src/hal/rpi4/mmu.h` (deviation D-1 — the `sizeof` figure is stated
there too, on `main.c`'s own instruction). Frozen suites touched: the
six D6 names (`test_denise_playfield.c` — the assertion rewrites, its
own line in the release document; `test_denise_sprites.c`,
`test_denise_collisions.c`, `test_agnus_skeleton.c`,
`test_timing_master_clock.c`, `test_ports.c` — comments and messages
only). No other pre-R0431 suite changed. Deviation D-2's five extra
sites are inside files D6 names and are claim corrections found by the
sweep (1,039 hits, every one dispositioned in the notes §7). Deviation
D-3: the state files are untouched at Gate 3, by design; Gate 5 writes
the rows. The core diff (`am_timing.c`, `am_bus.c`) was read line by
line at Gate 4 against D2/D3: comparisons before the flops change, `lof
= lace ? lof ^ 1 : 0` at the wrap, the step (0) comparison against the
clock's own `lace`, status propagated.

## Obligation 11 (ratification condition C-R1) — the hand-off

**Host-side context figures (this development host, ARM64 Linux, the
frozen R0362 guest via the `timed68k` target, bit-identity asserted by
R0365's check — "26,916,013 steps and 134,782,603 colour clocks,
unchanged since R0425"):**

| build | wall clock for 38.000 s of Amiga time | speed |
|---|---|---|
| Debug (`-O0`, the tree `verify` uses) | 43.003 s | 0.884× |
| Release (`-DCMAKE_BUILD_TYPE=Release`, NDEBUG) | 8.548 s | 4.446× |

These are context only: a different machine from the Pi and from the
M1 Pro R0375 quoted; the cadence's figure is the target's.

**The target measurement is Francesco's alone.** Commands, exactly
R0375's, from a checkout of main after this release merges:

```sh
cmake -B build-rpi4 -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake"
cmake --build build-rpi4
cmake --build build-rpi4 --target verify        # every line [PASS]
# copy build-rpi4/kernel8.img and src/hal/rpi4/config.txt to the boot partition
picocom --baud 115200 --logfile r0431-session.log /dev/ttyUSB0
# after "*** R0375 PASS ***":
sed -n '/^  line  1 /,/of Amiga time$/p' r0431-session.log | sed 's/\r$//' > r0431-observed.txt
diff tests/execution/frozen/rulez68k.golden r0431-observed.txt && echo IDENTICAL
```

To record here when he has run it: the diff result, the `host wall
clock` line (seconds, generic-timer Hz, the "x real Amiga speed"
figure), and the build flags line. Expected relation to the cadence:
the 2026-09-03 figure was ~0.80× on a build **without Denise**; this
build has Denise (R0427–R0429) and R0431, so the figure is expected
below it; the number itself is the finding and belongs to the
performance prompt Francesco announced, not to this release.

**Status at freeze: HAND-OFF OUTSTANDING.** Per ADR-0040 obligation 11's
execution boundary, the release freezes with the hand-off recorded and
the measurement owed to the cadence table
(`CUSTOM_CHIPSET_MILESTONE_STATE.md` §3d), where its row is opened
empty.

## Performance pattern, noted and changed nowhere (Francesco's instruction)

Gate 3 recorded, in the files it touched: `den_tick` runs four hires
periods every colour clock with no entry gate whatever BPLCON0 holds;
`aud_tick` loops four channels every colour clock; `ser_tick` calls
`ser_tx`/`ser_rx` unconditionally. Evidence for the performance prompt;
nothing was changed.

## Verdict

**Gate 4 PASS.** Verify green and independently re-run; every
obligation 1–10 mapped to a passing group; bounds respected with one
recorded deviation; obligation 11 handed off as its own text prescribes.
The release proceeds to merge and Gate 5.
