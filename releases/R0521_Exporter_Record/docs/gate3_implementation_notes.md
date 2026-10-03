# R0521 — Gate 3 implementation notes

Model in force: Claude Opus 5.5 (`claude-opus-5-5`). The orchestrating session
invoked the `gate-new-mechanism-implementation` subagent, as ADR-0069 D10 and
the Gate Model Policy require for this escalated release. No fallback was
observed. Manifest v2.1 governs. The design is ADR-0069 revision 7, ratified by
Francesco on 2026-10-03; the names, places and tests are those of
`specs/complete_hash.md`. Nothing here was run on the physical board.
Bare-Metal Target Validation of `r0521-bench` is Francesco's. Gate 5 is not
declared here. Nothing was committed: the tree is left for the orchestrator.

## What was implemented (ADR-0069 D1–D10, spec §1–§4)

| ADR-0069 | where |
|---|---|
| D1: the chain of eight group hashes | `src/machine/am_machine.c` `line_barrier`. Each group is FNV-1a 64 from the offset basis; the barrier hash is FNV-1a 64 over `g[0..7]` as 8-byte little-endian words, in one loop that also writes `line->group_hash`, before `on_barrier`. Group 0 is R0520's sequence byte for byte (its three widened fields and the packed drive word now go through an `LHW` macro that hashes the same four bytes). `_Static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)` beside it. |
| D2: every field by name, every exclusion by name | Groups 1–6 in `line_barrier`, the CIAs through `hash_cia` / `hash_cia_timer`. The **HASH-EXCLUSIONS table** is a comment block above `line_barrier`: 59 lines, one per excluded member with its reason, D2's list with "every pointer" named pointer by pointer. `tests/check_hash_coverage.sh` (1) checks it against the headers. |
| D3: the track buffer by its writes | `am_drive.c`: `am_drive_set_track_tap` and a call at the guest write site only (after `drive->trk[drive->word] = out_word`). `am_machine.c`: `line_trk_tap` folds `(uint16_t word, uint16_t value)` into `line->trk_stream` and counts `trk_writes`. `am_line_attach` installs the tap, `am_line_detach` removes it; group 5 hashes `trk_stream` and the barrier resets it to the basis. It does not touch `writes`. |
| D4: the medium's presence and identity | `am_drive_t.medium_id`, appended after `next_boundary_cck`; `am_drive_insert` computes FNV-1a 64 over the 901,120 bytes when it accepts; `am_drive_eject` zeroes it; init's memset gives 0; `am_drive_reset` and `am_drive_dresb` leave it (comments added). `am_machine_medium_id()` in `am_machine.h`. Group 5 hashes `(uint32_t)(medium != NULL)` and `medium_id`. |
| D5: the driver's terms as data | `am_line_t` gains `model_hash`, `pub_digest`, `pub_count`, `group_hash[8]`, `trk_stream`, `trk_writes`; `am_line_attach` sets (0, basis, 0, zeros, basis, 0). Group 7 hashes `model_hash` at every barrier and the publications at the first barrier only (then resets them to (basis, 0)), (basis, 0) at the others; `am_machine_line_barriers` passes `first`. `am_kbd_model_hash` / `am_pointing_model_hash` in the model sources, field by field (bools and the state enum widened), the host pointer excluded, with a local FNV-1a because `test_am_kbd_real` compiles `am_kbd_model.c` without the machine. |
| D6: the field boundary on the bus's wrap | `am_bus_t.fields_closed`, appended. `enter_one_cck`'s line-close block increments it when `vpos == 0` (the wrap) unless `bus_rec_reset_at_last_clock()` finds a `RESET_INSTR` among the closing record's trailing entries stamped 226, before `bus_den_close`. The retained-FIFO push writes `reset_at_226 = 0`. `am_line_watch_t.frame` became `fields` (`uint64_t`) and FIELD keys on `fields_closed`. |
| D7: the k-line fold | No new code: the existing first-barrier pattern, extended to `trk_stream` and the publications; comments in `am_machine.h`. |
| D8: AMBAR2 and `oracle barriers` | `refexport.c`: the magic, the 24-byte header record, then little-endian records written field by field (`rx_le`), with the eight group hashes after each with `--barrier-groups` (`refexport_main.c`, a value-less flag). `oracle_main.c`: `ob_open` / `ob_compare` / `ob_project`. They read AMBAR1 and AMBAR2, refuse a mixed pair or AMBAR2 files whose version, group count or record size differ, name the first differing group, and handle `--project-group0 IN OUT`. In the new build the insert log line follows the insert and carries `medium_id=`, or `REFUSED`. |
| D9: the grammar and /KBRST, both builds | `refexport.h`: `RX_EV_KEY_RESET`, `RX_EV_KEY_STATUS`, `RX_EV_PAD_STATUS`, appended. `rx_parse_event`: the four-token fallback is skipped when the frame token carries `:`, so `F:L disk eject` parses. `apply_event`: the three new kinds. `rx_run`: `rx_field_close` is set beside the tick (the Reference build's F block; the new build's FIELD block) and consumed after the SKIPPED-late line, before the barriers call or the next step. On consumption, if asserted: `am_machine_reset`, then `am_kbd_model_reset`; on failure, an `ERROR` line, the model reset, and the run ends. |
| D5 (exporter): the fold and `model_hash` | New build only: `rx_pub_fold` folds every processed event (applied or REFUSED, SKIPPED-late excluded). `model_hash = am_pointing_model_hash(&ptr, am_kbd_model_hash(&kbd, basis))` is set last before each barriers call, including the trailing one. The tick and hook follow the watch's FIELD after each advance; the F line stays on `on_frame`. |
| D10: checks and tests | `tests/check_hash_coverage.sh` (6 clauses, below), in `verify`. Tests in `releases/R0521_Exporter_Record/tests/host/` (`test_complete_hash.c`: T1–T5, T7, T8, T12; `test_exporter_record.c`: T6, T9–T11), registered in CMake (`complete_hash`, `exporter_record`) and in `verify`. |

## Renderings: choices the ADR and spec left open, made and recorded

- **R1. `medium_id` is hashed once in group 5.** The spec lists "`am_drive_t`'s
  members other than group 0's packed word, `trk[]` and `medium`; then
  presence, `medium_id`, `trk_stream`". Read literally, that hashes
  `medium_id` twice. The member sweep stops at `next_boundary_cck` and
  `medium_id` follows the presence bit, in the spec's explicit order.
- **R2. The publication entry's layout.** It starts with the kind (`uint32_t`,
  the script's `rx_event_kind_t`) and ends with the result (`uint32_t`: 0
  applied, 1 refused). The named fields in between:
  - make, break and STATUS: the code, `uint8_t`;
  - the five pointing kinds: the pointing kind (`uint32_t` `AM_PTR_EV_*`) and
    the argument (`uint8_t`, the value the model receives);
  - insert: `medium_id` (`uint64_t`);
  - key reset and eject: nothing.
- **R3. A refused or failed insert folds an identity field of 0.** The spec
  says "0 if refused", and the result field says it was refused. The ADR says
  "by its kind and the result, with no identity": 0 is not an identity there,
  so the two readings agree on substance. Recorded because the ADR's words
  could also be read as "omit the field".
- **R4. Argument validation.** `key status` takes exactly 0 or 1; `pad status`
  takes a whole number (base 0) from 0 to 255. Anything else is a malformed
  line, as an unknown kind is.
- **R5. `--barrier-groups` without `--barriers` is refused** (return 2, a log
  line), and the Reference build refuses it as it refuses `--barriers`.
- **R6. The exporter rebases its watch after a /KBRST machine reset.** This
  follows the watch's contract in `am_machine.h`; the ADR is silent. It has no
  effect on FIELD, since `fields_closed` is touched by no reset, and it keeps
  LINE exact.
- **R7. The REFUSED insert's log line** is `disk insert PATH sha256=… REFUSED`.
  The successful one is `… medium_id=%016llx`. The Reference build's line is
  unchanged.
- **R8. The failed-/KBRST ERROR line** is `ERROR machine reset failed at /KBRST,
  field N`, on the manifest stream like the exporter's other ERROR lines.
- **R9. The coverage check also lists `am_cpu_instruction_timing_t`,
  `am_cia_timer_t` and `am_disk_medium_t` as types** (13 structs). They are
  D2's nested structs and the caller's medium. `am_machine_t`'s non-struct
  members are excluded by D2 one and all, so the check requires each of them
  in the table and never counts a reference to them as hashing. A presence
  test (`p->m != NULL`) does not hash the member it tests, which is how
  `am_drive_t.medium` is both excluded and tested for presence.
- **R10. T7's title paths** are CMake cache variables, `AMINDS_R0521_ROM` and
  `AMINDS_R0521_FLOPPY_DIR`. Their defaults are the paths R0517's
  `acceptance.sh` uses. The files are read in place; nothing is copied or
  printed.

## Where the spec and the ADR read differently (the ADR governs; recorded)

- **R1 above.** The spec's group-5 list would double-count `medium_id`. The ADR
  (D1, D4) hashes it once with the presence bit.
- **R3 above.** "0 if refused" (spec) against "with no identity" (ADR).
  Implemented as a zero field disambiguated by the result field.
- **Spec §1.2: "when the clock is the wrap (`hpos == 0 && vpos == 0`)".** The
  test sits inside the existing line-close block, which is also conditioned on
  `bus->denise != NULL`, so a bench bus composed without Denise's process
  counts no fields. Every `am_machine_t` composes it, so ADR D6's "on every
  schedule, attached or not" holds for every machine.

No other disagreement was found.

## Corrections found by Gate 3's own runs (authoring bugs, fixed)

1. **`check_hash_coverage.sh` (5) read the wrong text.** Its `fbody` matched
   the predicate's forward declaration at the top of `am_bus.c` first, so the
   body it checked was empty and the clause failed. The pattern now excludes
   prototypes.
2. **`check_hash_coverage.sh` (6) took the wrong reset.** It found the start-up
   `am_machine_reset` (before the loop) instead of the /KBRST one, and the
   order check failed. It now searches after the `am_kbd_reset_asserted` line.
3. **T1 expected two reset-only records** and counted the RESET instruction as
   one. That premise was wrong: the instruction appends `RESET_INSTR` to its
   line's record, and only `am_machine_reset` closes a reset-only record. The
   expectation is now one reset-only record, plus the RESET instruction
   checked by its effect (PC past it, DMACON cleared).
4. **T1's blit never held a step across lines** (widest boundary: 1 line). The
   RESET instruction re-applies the overlay (`am_machine.c`, clause 5b), so the
   68000 then ran from the unarbitrated ROM window and never waited for the
   blit. R0518's suite already documents this. The test now returns to chip
   RAM right after the RESET step, and the widest boundary is 73 lines.
5. **`test_exporter_record` called the Oracle without its `barriers`
   subcommand.** Seven checks failed until the subcommand was added.
6. **Two `-Werror=maybe-uninitialized` locals in T5** were initialised.
7. **`verify` failed with rc 2** (`/bin/sh: Unterminated quoted string`). Each
   of my two new echo messages carried a single apostrophe ("R0520's",
   "exporter's"). Both were reworded. The existing messages that contain
   apostrophes have them in pairs.
8. **Two mutants in the first mutation pass did not apply.**
   - 4e named the wrong function signature (`kernel_main`, not `main`).
   - 5c was a no-op: the moved line landed back in its own place.

   Both were corrected, and the record below is the second pass.

No implementation defect was found by the runs. The frozen suites passed
unchanged on their first run after the machine change.

## The sweep: dispositions

| population | disposition |
|---|---|
| `am_machine.h`: the line call's comments (R0517's "the hash … R0521 completes the field list", "this release changes no machine structure", the k-line fold, `line_index` as `cck / 227`) and the watch | Annotated, or rewritten for the watch: FIELD on `fields_closed`, case (a), no reset makes a FIELD. |
| `guest.c:774`, `:858-864`, R0475's `last_frame` note (`:896-901`); `guest.h:111` | Updated: FIELD is the bus's field counter, case (a) noted with C-0069-FLD; the rewind note says the field baseline needs no rebase and the serial baseline still does. |
| `main.c:1435` (R0470's "the hook fires when `m->timing.frame` changes") | Found by the repository sweep, not in D10's list. Updated the same way. |
| `am_bus.h:671` (`reset_at_226`) | Written 0 and read nowhere, so the struct is unchanged; the comment says so. |
| `refexport.h`'s event enum and option comment; `refexport.c`'s AMBAR1 comment; `CMakeLists.txt`'s R0517 comment | Updated (AMBAR2, the three kinds). |
| `tests/check_kbd_reset.sh` clause (3)'s message ("the frame (the line watch's baseline)") | Amended where the assertion lives. Header note added; assertion unchanged. |
| `tests/check_input_boundary.sh` | Reviewed. Its exporter clause (5) still holds: /KBRST and `model_hash` sit between the SKIPPED-late line and the barriers call. Its early-return count is 3; the new `--barrier-groups` refusal precedes the attach. Not edited. |
| The release document's F1 and Gate 0 positions 1, 5, 8 | Marked superseded (by D1–D5, D5, D6, D9). |
| The size sites | Re-measured (below). Updated: `main.c:201` and its comment, `mmu.h`, `tests/machine/test_disk_drive.c:1405/1414/1417`. |
| Frozen tests (R0508, R0517–R0520) | Not edited. All pass unchanged. |
| AMBAR1 mentions in frozen releases (R0517, R0518, R0520 tests; `gate4_r0519_ambar_sha256.txt`) | Not edited; superseded by declaration in ADR-0069 §Amends. Their checks hold on AMBAR2's 32-byte prefix: `(size − 8) % 24 == 0`, and the record counts within bounds. |

## The machine's size (ADR-0054 D5: predicted, then the compiler)

| change | predicted | measured |
|---|---|---|
| `am_drive_t`: `medium_id` (u64 after `next_boundary_cck` at 12,832) | 12,840 → 12,848, +8, at offset 12,840 | 12,848; offset 12,840 |
| `am_bus_t`: `fields_closed` (u64 after `step_close_first` at 176) | 184 → 192, +8, at offset 184 | 192; offset 184 |
| `am_chipset_t` | unchanged, 560; disk block 276 / 296 / 314 | 560; 276 / 296 / 314 |
| **`am_machine_t`** | **1,485,960 → 1,485,976 (+16)** | **1,485,976** |
| `am_line_t` (caller-owned, not asserted) | — | 168 |

The prediction was written before the probe ran. A host probe program
confirmed the figures, and so did the board compiler, through `main.c`'s
`_Static_assert` (the image builds). The board's `.bss` grew by 64 B:
3,562,008 → 3,562,072.

## Mutation tests

**`tests/check_hash_coverage.sh`: 38 of 38 mutants killed, each by the clause
it targets.** Each ran on a scratch copy of `include/aminds`, `src/machine`,
`src/hal`, `refexport.c` and the script, and the unmutated copy passes. Record:
`logs/r0521_check_hash_coverage_mutations.log`.

| clause | mutants |
|---|---|
| (1) coverage | `ser_quiet`'s LH removed; CIA `sp_pulse`'s removed; the keyboard's `reset_asserted`; the pointing model's `dropped`; `am_bus_t.den_retain`'s table line removed; `den_hpos` hashed while excluded; a new `am_drive_t` member; `hash_cia(&cs->cia_b)` removed; `last_instruction_timing.w` removed; a table line for a member that does not exist; `fields_closed`'s LH removed; a second declarator added to `fields_closed`'s line |
| (2) group order | the chain over 7 groups; group 0's two digests swapped; the little-endian assertion neutralised; group 4 not re-seeded; `g[5]`/`g[6]` assignments swapped |
| (3) group 7 | the publications hashed outside `if (first)`; `pub_digest`'s reset removed; `model_hash` read in group 6; `1` passed for `first`; `first = 0` removed |
| (4) track tap | a second tap call (in the clock fixup); the tap before the store; `writes++` in the tap; the detach not removing it; a setter call in `main.c` |
| (5) `fields_closed` | the RESET_INSTR predicate removed; a write in `am_bus_reset`; the close moved before the count; the predicate testing `RESET_MACHINE`; a write in the exporter |
| (6) exporter order | `model_hash` before /KBRST; /KBRST before the SKIPPED-late line; the model reset before the machine reset; the failure path without the model reset; the trailing `model_hash` removed; the flag set before the tick |

T3 runs the check's negative case inside the suite: a seeded unlisted member,
then a table line for a hashed member, each detected; the restored copy passes.

## Results

- **`test_complete_hash` (R0521): 46 checks, 0 failures**
  (`logs/r0521_final_test_complete_hash.log`).
  - T1: 772 barriers compared, group 0 equal at every one; the widest boundary
    closed 73 lines; one reset-only record and one RESET instruction crossed;
    every hash is the chain.
  - T2: each of groups 0–7, perturbed alone, differs alone.
  - T4: 10 taps (8 words stored when the loop stopped, 2 more before the line closed), `writes` 0; the emptied twin differs only in
    group 5 at the boundary's first barrier.
  - T7: State of the Art, 400 fields, `fields_closed` = `on_frame` after every
    step.
  - Case (a) was built on the host and on the deferred schedule (0 BRA and 42
    NOP steps from hpos 140 of line 311). There is no count, and on the host
    no `on_frame`. The same wrap without the RESET counts.
  - T8: case (a) gives LINE without FIELD. A machine reset gives no FIELD,
    rebased or not, and FIELD comes once at the next wrap.
- **`test_exporter_record` (R0521): 38 checks, 0 failures.**
  - T10: identical E (8), F (12) and END lines across the two builds. /KBRST
    was taken at the end of field 5: the barrier stamps rewind once, after
    the record of frame 5 line 311, and the field-8 E line's colour clock is
    counted from the reset.
  - T6: a keyboard STATUS changes exactly one barrier, in group 7 only. A key
    make first differs there, in group 7 only. The same medium from two paths
    gives byte-identical barrier files. A medium one byte different first
    differs at the insert's boundary in groups 5 and 7 only, and the Oracle
    names group 7.
- **The full-title instrument for ADR-0069 D6** (`R0521_T7_TITLES=all
  R0521_T7_FIELDS=12800,12000,6000`, `logs/r0521_t7_three_titles_full.log`):
  `fields_closed` = `on_frame` after every step over the three full titles
  (12,800 / 12,000 / 6,000), with no differing step.
- **R0508 `test_refexport`: 20/0**, unchanged.
- **Frozen suites, unchanged:**
  - R0518 `test_line_loop_serial` (`test_line_loop`) **15/0**;
  - R0518 `test_denise_process` **35/0** (T5: host and deferred barrier
    hashes identical under the complete hash);
  - R0519 `test_paula_output` **55/0**;
  - R0520 `test_hal_boundary` **49/0** (T7, T8, T12 unchanged in result);
  - R0520 `test_input_port` **41/0**.
- `test_disk_drive` **229/0**, with the size figures amended.
- **The `RX_FAULT` builds build, and the Oracle's broken-build verdicts are
  identical to R0513's and R0514's evidence** (`logs/r0521_broken_builds.log`,
  2,600 fields of State of the Art, the rebuilt Reference exporter).
  - Frames: fault 1 FAIL 803,642 rows; fault 2 FAIL 353,917; fault 3 PASS;
    fault 4 FAIL 271,711, and PASS at drift −1; the Reference against itself
    PASS.
  - Audio: fault 3 FAIL, 1,250,176 samples, 38.01 dB at 200 Hz; fault 1 PASS;
    the Reference against itself PASS.
- **ctest: 194 of 194 pass.** 192 ran with `-j4`; `storage_rpi4` and
  `writeback_span` ran serially, as before (`logs/r0521_ctest_parallel.log`,
  `logs/r0521_ctest_serial.log`).
- **`verify`: PASS, 30,061 PASS lines, 0 FAIL** (`logs/r0521_verify.log`; build
  dir `build-r0521`, Release). R0520's freeze recorded 29,970. The +91 are
  R0521's 46 + 38 + 7.
- **Structure checks**, final run:

  | check | PASS | FAIL |
  |---|---|---|
  | `check_hash_coverage` (new) | 7 | 0 |
  | `check_input_boundary` | 8 | 0 |
  | `check_kbd_reset` (message amended) | 8 | 0 |
  | `check_input_integration` | 10 | 0 |
  | `check_pointing_integration` | 6 | 0 |
  | `check_uart_overrun` | 12 | 0 |
  | `check_denise_process_structure` | 17 | 0 |
  | `check_drive_event_closure` | 6 | 0 |
  | `check_bus_discipline` | 19 | 0 |
  | `check_reference_frozen` | `reference/` equals `8aa205e5` | |

- **Board image `r0521-bench`.**
  - Build dir: `build-r0521-rpi4`, from `src/hal/rpi4`, with the toolchain
    file. Kickstart 1.3 rev 34.005 from its path in place; disk "State of the
    Art (Spaceballs).adf"; `AMINDS_VSYNC_PROBE=OFF`, `AMINDS_VSYNC_ALIGN=OFF`.
  - The build had the same six LTO warnings as R0520's (`freestanding.c` ×4,
    `am_sha256.c` ×2) and none new.
  - `tools/check_rpi4_boot_image.sh` with the 15.2 toolchain's objdump, nm and
    readelf: **40 PASS / 0 FAIL** (`logs/r0521_bootcheck.log`).
  - `kernel8.img` is 885,708 B (R0520: 885,692). The image name is present in
    the image.
- **Early signals, not Gate 4.**
  - **Group 0 continuity.** 400 fields of each of the three titles ran with
    `--barrier-groups`, projected with `oracle barriers --project-group0`.
    Each projection is **byte-identical to R0520's exporter's AMBAR1**
    (`build-r0520-ref/refexport_new_r0520`); State of the Art's sha256 starts
    `c6fef0e7`, as in R0520's own prefix log. F, E, S and END lines are
    identical, and the footers are equal (124,800 barriers each)
    (`logs/r0521_early_signal_prefix.log`).
  - **Golden reproduction.** The rebuilt Reference exporter, run with each
    golden's recorded title, commit and stages, gives 400 F lines identical to
    golden on all three titles, and identical header lines apart from
    `fields` (`logs/r0521_early_golden_prefix.log`).
  - **Cost, indicative only.** Capricorn One, 2,000 fields, two alternating
    pairs against R0520's exporter: 8.51 → 8.89 s and 8.54 → 8.87 s, about
    **+4.3 % / +4.1 %** (`logs/r0521_cost_indicative.log`). The machine had a
    background load of about 1.2. Gate 4's full-title solo measurement
    decides.

## What Bare-Metal Target Validation will need (Francesco's; not performed)

The board path changes in four ways:

- The watch's FIELD now comes from the bus's counter. This is identical to
  before except in case (a), C-0069-FLD.
- Every disk swap computes the medium's identity: about 1.1 ms on the host,
  2–3 ms inferred for the Pi, to be measured at R0522's sitting.
- Each guest disk-write word costs one branch.
- Each field costs one scan and one increment.

A sitting would boot `r0521-bench` on State of the Art, swap a disk with the
selection gesture, and take a Ctrl-Amiga-Amiga /KBRST. The board's barrier
hash is R0522's (R-0068-BOARD).

## Observed, not changed

- **R-0069-M2** (the exporter's insert loads into `medium2` before ejecting)
  is untouched, per Decision 2. T6's two-path insert runs from an empty drive,
  so it does not reach the defect.
- **A bench bus without Denise's process counts no fields** (third item of the
  spec–ADR section). No machine is affected.
- **In the test programme, field 0 after a reset ends at line 311**, which T7
  learns rather than assumes. This is machine behaviour, observed only to
  place case (a).
- **The deferred schedule's `on_frame`** fires only from the row delivery
  while the beam is at (0,0) (R-SK7-CORES, ADR-0069 D6). T7 checks the counter
  there, not `on_frame`.
