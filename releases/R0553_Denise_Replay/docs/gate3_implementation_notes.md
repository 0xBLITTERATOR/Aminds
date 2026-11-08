# R0553 Gate 3 — implementation notes (ADR-0042 Amendment A1 in the machine's Denise)

**Model.** Opus 5.5, the session in force. This deviates from rule 14, whose Gate 3 default is Sonnet. Gate 0's dependency analysis escalated R0553 on new architecture (`docs/adr_0042_a1.md`, Model in force), and rule 13 covers Gate 3 on that finding.

**What governs it.** ADR-0042 Amendment A1, revision 2, **RATIFIED 2026-11-08**. Francesco's words, verbatim: *"R0553 A1: ratifico"*. Its A1.5 lists what Gate 3 must satisfy, item by item. This file follows that list.

**Where.** Branch `r0553-gate3`, worktree `/home/francesco/aminds-build/r0553-gate3-wt`, from main at `a32eb142`.

## 1. The code (`src/machine/am_denise.c`)

| what | where | A1 |
|---|---|---|
| The sprite predicate, per channel: `spr_out == 0 && spr_sr_a == 0 && spr_sr_b == 0 && (spr_armed == 0 \|\| (spr_data == 0 && spr_datb == 0))`. Placement unchanged: at the end of the `hpos == 0` tick, while the flag is 0 | `den_tick`, the sprite re-derivation | D1-A1 |
| The collision key walk. It visits only the set bits: `hm & (0u - hm)` isolates the lowest set bit, and a 32-entry de Bruijn table (`0x077CB531`) gives its index. ISO C17, with no compiler builtin | `den_collide` | A1.3 |
| The comparator's switch. Under `AM_DENISE_SPRQ_SELFTEST` the sprite skip and the quiet run's admission also test `!(AM_DENISE_SPRQ_UNGATED)`, an expression the test defines over its own state before the `#include`. The unit declares no object for it, and an `#error` fires if the macro is missing | before `den_sprites`; `den_sprites`; `den_replay_range` | D3-A1 |
| The code comments rewritten to D1-A1 and D2-A1 (A1.7's four sites), plus the "twenty-four compares" sentence in `den_tick`'s re-derivation comment (C5) | `den_sprites`' header and skip; `den_tick`'s header; `den_quiet_run`'s header | A1.7 |

**Unchanged:**
- the clearing site, the skip and the quiet run's guard;
- the Frozen Reference (`reference/`);
- `src/machine/am_chipset.c`.

**The structural check passes unchanged** (`tests/check_denise_process_structure.sh`, all eighteen checks plus the three R0541 ON checks). Checks 15 and 17 are A1.5 item 1. The checker's own strip (`/^#ifdef AM_[A-Z_]*_SELFTEST/,/^#endif/d`) removes the switch's two uses.

## 2. The ADR annotations (A1.7)

Each annotation is added in place, dated, and names A1. The ratified text above it is not otherwise edited.
- **ADR-0042:**
  - a Status line;
  - inline notes at D1 (the predicate), D2 (the cost), D3 (the skip's argument) and D4 (the equivalence);
  - the amendment's ratified text, appended as "Amendment A1 (R0553)", as ADR-0037 carries R0551's.
- **ADR-0038:** a note after D3's R0433 annotation.
- **ADR-0054:** a note at D2's "no converter state is touched".
- **ADR-0066:** a note in Scope.

## 3. The comparator (`tests/host/test_denise_sprq.c`; A1.5 items 2-4)

**The shape.** It is one translation unit, the R0443 shape. It `#include`s the machine's `am_denise.c` with `AM_DENISE_SPRQ_SELFTEST`, which needs nothing outside itself but `memcpy` and `memset`. Two instances are fed the same synthetic records:
- **G** runs the shipped path;
- **U** runs with the switch set: no skip, no quiet run.

**What is compared,** as D3-A1 defines it:
- **At every observed inter-tick instant,** the whole `am_denise_t`, field by field. These are the exceptions:
  - `spr_sr_left[n]`, allowed to differ only on a channel whose shifters are both 0;
  - the collision keys (`cur_key`, `work_key`, `last_key`, `due_key`), allowed to differ only within their order class against every entry key fed so far.
- **What D3-A1 allows but the test does not use:** the ring, its indices, the cursors and the counters are compared exactly.
- **At every line end:**
  - the published row (colour, code and sprite presence over `units` periods, plus its stamps);
  - after `am_denise_take_merge`, the merged mask both before the reset filter and after it, at every possible reset key.

**Three schedules** per scenario:
- **STEP:** `am_denise_continue` one clock at a time, so every inter-tick instant is observed;
- **CHUNK:** `am_denise_continue` to seeded random clocks, so multi-clock quiet runs are observed mid-line;
- **WHOLE:** `am_denise_replay`, the machine's own path.

**The flag's invariant, on G,** with the predicate written in the test from the ADR's text:
- **SAFETY:** at every observed instant;
- **LIVENESS:** after every `hpos == 0` tick, on lines with no CPU-phase SPRx entry at clock 0;
- **PLACEMENT:** a 0 → 1 transition happens only across the `hpos == 0` tick or a RESET.

**COLLWALK:** `den_collide`'s walk against the 16-step loop, on every code × presence × eleven CLXCON values (180,224 cases).

### The scenarios

| case | what it builds | A1.5 |
|---|---|---|
| ARMEDZERO | all eight channels armed with zero data, starts 0, 1, 441, 453, 445, 100, 233, 300; then non-zero DATA (and a DATB-only word) written before the start in a later line; then zero data again | item 3, first; gate0 §1.3's state |
| STATICDATA | a non-zero sprite line held across `hpos == 0` with no SPRx entry, displayed on the following lines | item 2, data terms |
| STATICDATB | the same with DATA = 0, DATB ≠ 0 | item 2, single word |
| DISARMWRAP | start 445, word 0x8001, a CTL disarm after the match: the pair at p = 1 of the next `hpos == 0` tick is 00 with bit 0 still in the shifters | item 2, shifter terms |
| OUTWITNESS | start 440, word 0x0001, disarmed: at the end of the next `hpos == 0` tick `spr_out` ≠ 0, the shifters 0, the counter 0 | item 2, `spr_out` |
| TOPWITNESS | start 440, word 0x0004, disarmed: `spr_out` ≠ 0 at the top of the next `hpos == 0` tick and 0 at its end | item 4, top placement |
| MIDLINE | a word that finishes mid-line, then a disarm: the predicate holds mid-line | item 4, every-clock placement |
| RESETS | gated stretches with frozen counters (starts 445, 0, 1, 452, 441), interrupted by RESET_INSTR, RESET_MACHINE and a reset-only record | item 3, resets |
| QUIETCOLL | a quiet run newly enabled by A1 (eight armed zero-data channels), CLXCON 0 (PF1-PF2 at every in-window period), an entry inside the window, a RESET entry; the merge and the filter at every key | item 3, collisions |

**NTSC (item 3's last scenario) is not exercised, because the machine cannot run it.** `am_machine_init_with_profile` refuses every profile but PAL (`am_machine.c:142`, *"R0518 (ADR-0066): Denise's process and the records; PAL only"*). ADR-0066 D1 says the same: *"The new machine is **PAL only** — every line 227 clocks, ADR-0040 — and refuses the NTSC profile at init; the replay runs to the record's last clock, 226."* So no NTSC line reaches `am_denise.c`. The Reference's NTSC coverage stays where it is (`test_denise_quiescence`'s `ntsclong`).

### The result

**748,434 checks, 0 failures**, on all nine scenarios and all three schedules. Each scenario's own non-vacuity checks pass:

| scenario | gated instants | counter exceptions | key-class exceptions | other |
|---|---|---|---|---|
| ARMEDZERO | 1,722 | 8,751 | 152 | LIVENESS checked with the predicate true 8 times |
| RESETS | 2,663 | 4,496 | — | — |
| QUIETCOLL | 1,941 | — | 173 | — |
| COLLWALK | — | — | — | 180,224 cases, 0 bad |

So the two D3-A1 exceptions do occur, and they are allowed only where D3-A1 allows them.

### The mutants (`tests/host/mutate_denise_sprq.sh`)

**ALL PASS.** M0 passes, and every mutant is killed by the case named for it.

| mutant | killed by |
|---|---|
| DATA | STATICDATA, STATICDATB |
| DATB | STATICDATB |
| SHIFT | DISARMWRAP |
| OUT | OUTWITNESS: by SAFETY and the `spr_out` state comparison only, with no row differing, as A1.5 item 2 says |
| EVERY | MIDLINE (PLACEMENT), and five others |
| TOP | TOPWITNESS (LIVENESS) |
| D1, the pre-R0553 predicate | ARMEDZERO, QUIETCOLL, RESETS (LIVENESS) |
| COLLTAB | COLLWALK |
| COLLBIT | COLLWALK |

**SELFTEST-NEUTRAL:** `am_denise.c`'s `.text` and `.rodata` are byte-identical with the self-test blocks stripped (D3-A1).

## 4. The full host verify

**PASS at `22ca2498`.**
- Run on a clean clone with `cmake -DCMAKE_BUILD_TYPE=Release` and `cmake --build -j3 --target verify`, with `TMPDIR` outside the clone.
- It ended `EXIT 0` after 57 min 43 s, with 32,998 `[PASS]` and no top-level `[FAIL]`. The 54 `[FAIL]` strings in the log all sit inside mutant-kill and planted-defect reports.
- `test_denise_sprq` passes there.
- `check_denise_process_structure.sh` (15) and (17) pass, as do `check_component_observation.sh` (7), B12 and CS7 with R0553's declared hunk.
- **`test_denise_sprites` (the R0428 suite) passes:** *"RESULT: ALL CHECKS PASSED"*. Its `no_sprite_anywhere` reader of `spr_sr_left` is unchanged in outcome, as D2-A1 item 5 inferred.
- Summary: `gate3_evidence/verify_22ca2498_summary.txt`. The full log's sha256 starts `575271bf…`; the log is not committed.

## 5. The Oracle (A1.5 item 5)

**epsilon = 0 everywhere.**
- **`oracle_cores.sh`, the three acceptance titles** (`gate3_evidence/oracle_cores_22ca2498.out`, 9 min 44 s): 31 `[PASS]`.
  - Frames and audio of the cores run against the Frozen Reference: VERDICT PASS, with 12,800 / 12,000 / 6,000 fields exact.
  - Serial and cores runs SAME (manifest, rows, audio, barriers).
  - The F lines equal the goldens.
  - The barriers are identical across two delay seeds.
  - The `/KBRST` case SAME.
  - Exit 5 is the known `rcm` finding: the worker's largest per-replay host CPU time, 0.9-4.3 ms. It is a host measure, as at R0546, R0549, R0550 and R0551.
- **`oracle_spooky_r0553.sh`, *Spooky Town*, 18,500 fields** (`gate3_evidence/oracle_spooky_22ca2498.out`, 9 min 41 s): **PASS**.
  - Serial and cores SAME on all four outputs.
  - Frames and audio of BOTH runs against the Reference: VERDICT PASS (18,500 fields, 20,472,562 samples).
  - Barriers identical at 5,772,000 barriers, across two seeds.
  - fqw 0, and ww = 18,500.
  - **(B): manifest, rows and audio are byte-identical to the pre-R0553 machine's** (main at `a32eb142`, built out of tree). The amendment changes no output on the title it is for.

## 6. The FP/SIMD scan of the board image (A1.5 item 6)

It is run by `tools/check_rpi4_boot_image.sh` on every board image that `tests/target/build_r0553_images.sh` builds. The result is in Gate 4's build record.

## 7. Findings

1. **The first form of the switch was a file-scope `static int` inside a SELFTEST block. `verify` refused it** at `check_component_observation.sh` (7), R3: *"non-const file-scope objects: den_sprq_selftest_ungated"*. That check reads both branches of every `#if`, and Denise must hold no mutable file-scope state (ADR-0066 A1.D5, F4 closed). The check is right and was not edited. The switch became a macro the test defines over its own variable, so the unit declares no object. The first form also nested an `#ifndef` inside the SELFTEST block, which ended the line-range strip early; the guard is now one flat `#if`. Everything else in that run passed: 30,290 `[PASS]`, the one `[FAIL]` above, 41 min 34 s.
2. **A verify run that does not count.** Before that one, a run placed `TMPDIR` inside the clone's own work tree. There `check_reference_frozen.sh`'s `git apply` in the temporary directory found the clone's repository, applied nothing, and the check reported that the Reference differed. It did not: the check passes in the worktree and on main, and the clone's `git status` was clean. The run was discarded. Later runs keep `TMPDIR` outside the clone, as R0551 did.
3. **R0541's OFF identity check (CS7, `off_preprocessed_identity.sh`) pins `am_denise.c`'s OFF preprocessing to 09558f1d plus declared hunks, so it failed on R0553's change, as it did on R0549's and R0551's.** It was amended where it lives, as they were. R0553's declared hunk (`tests/host/declared/src__machine__am_denise.c.patch`) is cut against 09558f1d's text plus R0549's and R0551's hunks, and the script applies it strictly after theirs. CS7 and 7.2 (b) then pass: 14 units and 25 headers, and the objects are equal.
