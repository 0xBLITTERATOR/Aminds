# R0522 — Gate 3 implementation notes

Model in force: Claude Opus 5.5 (`claude-opus-5-5`). The orchestrating session
invoked the `gate-new-mechanism-implementation` subagent, as ADR-0070 D9 and
the Gate Model Policy require for this escalated release. No fallback was
observed. Manifest v2.1 governs. The design is ADR-0070 revision 6, ratified
by Francesco on 2026-10-04; the names, places and tests are those of
`specs/board_hash.md`.

- Nothing here was run on the physical board. Bare-Metal Target Validation of
  `r0522-hash` and `r0522-bench`, and the sitting of ADR-0070 D7, are
  Francesco's.
- Gate 5 is not declared here.
- Nothing was committed: the tree is left for the orchestrator.
- A concurrent session committed `0db4728f` (the state file only) during this
  Gate 3. No file overlaps. It moved the build identity: see "Observed".

## T7(b) first

Before any source change, on the clean tree at `a0dcd1a0`, R0521's
new-machine exporter ran a fixed script covering all eleven kinds
(`tests/host/t7b_script.txt`), with four REFUSED results and one insert from
an ADF read in place. Its sha256s are recorded in `docs/t7b_reference.txt`:

| file | sha256 |
|---|---|
| AMBAR2 (88-byte records, 18,720 barriers) | `3797d441…` |
| new-build manifest | `ef63c0d6…` |
| Reference-build manifest | `d89a7ae5…` (for D5's parser change) |

After the fold moved into the shared unit and the script cap was lifted, all
three are **byte-identical**. `test_board_hash` T7(b) re-runs the comparison
on every run.

## What was implemented (ADR-0070 D1–D9, spec §1–§5)

| ADR-0070 | where |
|---|---|
| D3: the shared record unit | `include/aminds/am_input_record.h`, `src/hal/am_input_record.c`. Host-compilable, no board header, no libc call (its own decimal and hex rendering). `am_input_record_t {kind, a, b, result}`. `AM_INREC_*` 0–10 equal to `rx_event_kind_t`, pinned by eleven `_Static_assert`s in `refexport.c` (new build). `am_inrec_fold` is R0521's rendering R2, byte for byte. `am_inrec_format` produces `[BI]`, and `unsupported` outside D3's domain. Also `am_inrec_bh_fold`, `am_inrec_bh_format` (with `<check>`), `am_inrec_line_digest`, plus `am_inrec_bk_format`, `am_inrec_bm_format`, `am_inrec_in_domain` and `am_inrec_fnv`. |
| D3: the port's record sink | `am_input_port.h/.c`. `record`/`record_ctx` in `am_input_port_t`, cleared by `am_input_port_init`. One static `port_record` is called right after `am_kbd_post_event` (in `port_key`), `am_kbd_post_reset` (in the new `port_reset`, used by the pop loop and the recovery) and `am_pointing_post` (in `port_pointing`). Result 0 for true or void, 1 for false. The tick, the hook, `am_machine_reset` and `am_kbd_model_reset` record nothing. The header's forbidden-callbacks block names the sink, its no-push rule and its no-print rule. |
| D2/D4: the board buffer | `src/hal/rpi4/board_hash.h/.c`, compiled only with `AMINDS_BOARD_HASH=ON`. A 512 KiB byte ring of whole lines. `bh_append` never blocks; under the 64 KiB reserve it drops a `[BI]` line, still counted in the span's `bi_count`, digest and `<drops>`. `bh_drain` moves a line only when `uart0_tx_room()` takes it whole. `bh_wait` runs while fill > capacity − 256 KiB, calling the wait hook, the ring drain and the buffer drain; a wait of at least one field ends with the re-anchor. `bh_flush` serves the halt paths. Counters: `bh_waits`, `bh_max`, `bh_drops`. Also `bh_boundary_key` (the `[BK]` rule) and `bh_barrier`/`bh_barriers_done` (the `[BH]` partition). |
| D2: `guest.c` | Under the option: the board's `am_line_t` and the attach between the ROM load and the reset (the combined `if` split, with the same FAIL line in both branches). Key capture at boundary entry (`watch.fields`, `timing.vpos`), then `bh_boundary_key`, before `on_field`/`on_boundary`. After the callbacks: `am_machine_line_barriers` (a failure prints and calls `guest_request_halt`), then `bh_barriers_done`, then the rebase. `bh_flush` before `uart0_tx_flush` on both return-2 paths. Accessors `guest_boundary_key` and `guest_line_terms` in `guest.h`. |
| D1/D2/D4: `main.c` | Under the option: the banner adds ` board-hash=on id=<AM_BUILD_ID>` inside the image-config brackets. `[BM] medium_id=… insert_us=…` is printed directly after a successful power-on insert, timed around `am_machine_disk_insert`. `ks_on_start` calls `kbd_input_bind_record()` and `bh_set_hooks(hal_wait_cb, &g_audio, gov_prime, ks_now_us, AM_KS_FIELD_US)`. `ks_drain` adds `bh_drain(); bh_wait();` before the ring's drain. `ks_boundary`/`ks_field` set `model_hash` as the statement right after `am_input_port_boundary`. The swap gesture is refused with a print; `ks_disk_swap` is compiled only without the option. The status line gains `bh_waits= bh_max= bh_drops=`. |
| D3: `kbd_input.c` | Under the option: `record_sink`, which folds into `guest_line_terms()`'s `pub_digest`/`pub_count` and appends its `[BI]` line keyed by `guest_boundary_key`; `kbd_input_bind_record()`. |
| D2/D6: build identity | `tools/build_identity.cmake`, run on every build by a custom target. It writes `AM_BUILD_ID` as the 40-hex commit plus `-dirty` if `git status --porcelain` (untracked files included, `.gitignore` honoured) reports anything, and rewrites the header only on change. Root CMake feeds it to all six exporter executables; the rpi4 CMake feeds it to the hash image. |
| D5: the exporter | The script list grows by `realloc` in both builds; `RX_MAX_EVENTS` is gone. A malformed line, or a list that cannot grow, is an error. `rx_pub_fold` builds a record and calls `am_inrec_fold`. `refexport --version` prints `refexport id=<AM_BUILD_ID>`. |
| D6: Oracle | `oracle barriers --fold-fields IN` prints every partition of an AMBAR1/AMBAR2 stream as `<index> <frame> <first serial> <barriers> <fold>`, the last (possibly cut) partition included. `oracle fnv FILE [FILE…]` prints one `%016llx` per file. |
| D6: the tool | `tools/board_compare.sh CAPTURE ROM ADF`. Checks provenance: build id against `--version`, a dirty build, the ROM prefix, `[BM]` against `oracle fnv`. n is the run of valid `[BH]` lines (check, continuity, `bi_count`/`bi_digest`/`bk_count`, `drops` 0, no `unsupported`, no `[BK]`). The script is the `[BI]` lines preceding `[BH]` n−1. The replay runs n+2 fields, rerunning until n+1 complete partitions. E-line check, then a comparison of exactly n fields by index. |
| D9: checks and tests | `tests/check_board_hash.sh` (new, 11 clauses) and `tests/check_input_boundary.sh` check (6) (amended). `releases/R0522_Board_Hash/tests/host/test_board_hash.c` (T1, T2, T5, T7) and `test_board_method.c` (T3, T4, T6). All registered in CMake (`board_hash`, `board_method`) and in `verify`, with the check. |

## Renderings: choices the ADR and spec left open, made and recorded

- **R1. The line is a file-scope static of `guest.c`**, not a local of
  `guest_run_kickstart` as D2 words it: `guest_line_terms()` must reach it.
  `guest_run_kickstart` remains its only attacher.
- **R2. The `[BK]` rule and the `[BH]` partition live in `board_hash.c`.**
  `guest.c` calls them at the points D2 and D4 name: `bh_boundary_key` at key
  capture, `bh_barrier` from `on_barrier`, `bh_barriers_done` after the
  barriers call. This gives the board loop and T3's harness one code instead
  of a mirrored copy.
- **R3. T3 compiles the board's own `board_hash.c`.** The spec says "a host
  copy of the buffer rules". The real file is stronger than a copy. The test
  supplies the four `uart0` functions it calls (a 4,096-byte ring, one byte
  per drain call) and its hooks (a fake clock, +87 µs per wait-hook call).
- **R4. `bh_set_hooks`.** The spec has `bh_wait(void)` call `hal_wait_cb` and
  `gov_prime`, which are statics of `main.c`. The hooks reach `board_hash.c`
  through one install, the shape of `uart0_set_wait_hook`. Also added:
  `bh_counters`, `bh_fill`.
- **R5. `uart0_tx_room()`** is added to `uart0.c`/`uart0.h`, because the
  whole-line rule needs the ring's free space. It is compiled into every
  image. In the bench image it is unreferenced and the link discards it (`nm`:
  absent); in the hash image it is inlined. Frozen R0483 `test_uart0_tx_ring`
  (which compiles `uart0.c`): 11/0, unchanged.
- **R6. An insert's `medium_id` in the record** is `a` = low 32 bits, `b` =
  high 32. The spec fixes the record as four `uint32_t`, and R2 folds the
  identity as one `uint64_t`; the fold reassembles it. Only the exporter
  produces inserts.
- **R7. `AM_INREC_OTHER` (0xFFFFFFFF)** is the kind of a model call outside
  D3's domain, such as a key event of kind `AM_KBD_EV_RESET` through the key
  entry point. No producer emits one. It formats as `unsupported`, and its
  fold is the kind plus the result.
- **R8. The domain is strict.** A record is formattable only if it parses back
  to itself: unused named fields must be 0, and a pointing record's `a` must
  be its kind's `AM_PTR_EV_*`.
- **R9. A dropped `[BI]` line enters the span's digest too**, so the digest
  covers lines generated, as `bi_count` counts them. Either reading makes the
  tool report damage; this one keeps count and digest consistent.
- **R10. A lost `[BH]` (outside D4's bound)** skips its index; the tool sees a
  continuity gap. Pending partitions per barriers call are capped at 64
  (derived bound: 15). Overflow is counted in `bh_drops`, never written out of
  order.
- **R11. `[BM]` is printed only when the power-on insert succeeds.** A refused
  insert already has its own line, and there is no identity to print.
- **R12. Banner placement.** `board-hash=on id=…` is printed inside the image
  line's brackets after `AMINDS_IMAGE_CONFIG`. `_img_cfg` is frozen at
  configure time, and the identity must be build-time. The literal
  `" board-hash=on id="` does not spell `check_r0463_line_spelling.sh`'s
  `" id="`.
- **R13. The swap refusal print** is `[R0522] disk change NOT taken - the hash
  image keeps the power-on diskette (ADR-0070 D1): <name>`. It is not one of
  the pinned literals (check: 11 PASS).
- **R14. A failing barriers call prints `[R0522 KS] [FAIL]
  am_machine_line_barriers`** before the halt line.
- **R15. The tool's outputs and exit codes:**
  - `PASS over n fields[, comparison stopped at [BK] at field F]` exits 0;
  - `FAIL at field k: …` exits 1;
  - `REFUSED: build id|ROM|ADF|usage …` exits 2;
  - `DAMAGED at field k: <reason> - fields 0..k-1 compared` is printed before
    the verdict over 0..k−1 and exits 3 (1 if that verdict is FAIL).

  A replay whose E lines do not match the script is a FAIL at the event's
  field: the board's boundary was not the host's. ROM and ADF refusals are
  additions to the spec's list.
- **R16. `AMINDS_BOARD_COMPARE_ALLOW_DIRTY=1`** makes the tool accept a dirty
  build and print a note. R0522's host tests run on this uncommitted tree; a
  sitting never sets it. T6 checks that without it a dirty build is REFUSED.
  **Orchestrator's disposition (2026-10-04):** kept as a test hook, and made
  unable to produce an admissible verdict — with it set, every PASS line ends
  in ` - NOT ADMISSIBLE (dirty build)`. The sitting's behaviour is D2's (a
  dirty build is refused); the hook changes only what the host tests can run.
  Not an architectural change, so not referred to Francesco.
- **R17. `oracle fnv` takes several files**, printing one line each. With one
  file it is exactly the spec's form. The tool hashes every `[BH]` prefix and
  span in one `xargs` pass.
- **R18. T7(b)'s script** is committed beside the tests, with the ADF path in
  place (`/home/francesco/Amiga_Floppy/Wb13_1.adf`). Its ROM and ADF are
  R0521's T7 cache paths (`AMINDS_R0521_ROM`, `AMINDS_R0521_FLOPPY_DIR`).

- **R19 (Gate 4, 2026-10-04). The tool drops NUL bytes** as it drops CR.
  Francesco's first hash-image capture (cost run H) carried six NULs: two at
  power-on, four INSERTED into `[BH]` 7333–7335 by a receiver burst that also
  lost about three lines. The board emits no NUL inside a line, and the
  `<check>` still guards every byte kept; a NUL that replaced a byte stays
  damage (T3 case (b)). New T3 case (c2) inserts NULs into a `[BI]` and a
  `[BH]` line and expects the same PASS; a mutant tool without the drop fails
  it (`logs/r0522_gate4_nul_mutant.log`). The lost lines remain damage, as D6
  wants.

## Where the spec and the ADR read differently (the ADR governs; recorded)

- **Spec §3, "`on_barrier` accumulates the field partition … emits each
  closed field's `[BH]` line"**, against ADR D4, "built after
  `am_machine_line_barriers` returns". Implemented as D4 says: `on_barrier`
  only accumulates, and the lines are built and appended after the call
  returns (R2).
- **Spec §1 fixes `am_input_record_t` as four `uint32_t`**, while ADR D3
  requires R2's fold of an insert's 64-bit identity. Both hold through R6.
- **ADR fact 5, "this release's T3 asserts the boundary-by-boundary agreement
  across a /KBRST".** The spec names no such case. It was added to run A as a
  sweep: a no-op keyboard STATUS at every one of the 933 boundaries of fields
  10–12, across the `/KBRST` at field 11's close. Each E line sits at its key,
  checked both by the tool and independently by the test.

No other disagreement was found.

## Corrections found by Gate 3's own runs (authoring bugs, fixed)

1. **T1 expected the recovery to release only key 0x10.** The twelve makes of
   T1's first part (0x20–0x2B, the type-ahead overflow) were accepted by the
   port and never released, so the recovery correctly releases all thirteen in
   ascending order (4,113 records, not 4,101). The expectation was fixed, not
   the port.
2. **The harness's `/KBRST` detector compared machine time against a
   `mark_cck` it never advanced**, so it could not see the rewind (reported
   `/KBRST 0`). The mark now follows every step, as `guest.c`'s windows do.
3. **T6(b) and the id-garble case did not save the character they changed.**
   Restoring by "flip back" corrupted the capture for the next sub-test (the
   status-line case reported DAMAGED at field 12). Both now save and restore
   the original byte.
4. **Run A asserted a multi-line step.** Kickstart 1.3 with State of the Art
   closes one line per boundary in its first 31 fields (widest boundary: 1).
   The case belongs to run B's synthetic ROM, whose short nasty blit gives an
   event at a several-line boundary that is compared. Run A now reports the
   figure and asserts nothing about it.
5. **`check_board_hash.sh` (8) read CMake comments** (my own comment mentions
   `build_identity`). (10) required one power-on insert in `ks_storage_load`,
   but the source holds one per branch of the option. Fixed: comments
   stripped; at least one insert.
6. **`check_board_hash.sh` (3) took the first rebase after the barriers
   call**, so mutant 3d (barriers moved after the rebase) survived by matching
   the rewind guard's rebase. The clause now takes the first rebase after the
   callbacks. Second pass: 42/42.

No implementation defect was found by the runs. The frozen suites passed
unchanged on their first run after the change.

Two additions came out of the runs, not out of bugs:

- **Run D, the negative control.** One pointing call bypasses the port at
  field 6's closing boundary, and the tool must say `FAIL at field 5`. It
  does.
- **The fact-5 sweep** above.

## The sweep: dispositions

| population | disposition |
|---|---|
| `am_input_port.h`'s forbidden-callbacks block and init comment | Updated: the sink, the no-push and no-print rules, the init clears it. |
| `refexport.h`'s `RX_MAX_EVENTS`; `refexport.c`'s publication-record comment | Removed with a note; annotated (the layout moved, T7 pins it). |
| `tests/check_input_boundary.sh` (6) | Amended where the assertion lives: the record sink is checked with the list plus the port's pushes, its one-call-deep reach including `am_input_record.c`; header notes. |
| `check_uart_overrun.sh`, `check_input_integration.sh`, `check_kbd_reset.sh`, `check_pointing_integration.sh`, `tools/check_r0463_line_spelling.sh` | Reviewed, not edited. All pass on the source with both branches present: 12, 10, 8, 6 and 11 PASS. Check (3)'s single `on_field` rule holds. |
| `check_hash_coverage.sh` (exporter order, clause 6) | Reviewed: 7/7 PASS. The fold moved; the order did not. |
| ADR-0068/0069 inline notes, R0520 `hal_boundary.md` §2/§3 | Already annotated or superseded at ratification; not touched. |
| `export_format.md` (R0508) | States no cap; nothing to change. |
| Frozen tests (R0508, R0517–R0521, R0483) | Not edited. All pass unchanged. |
| The release document's Gate table and the milestone state file | Left to the orchestrator (Gate 3 row, register rows). |

## Sizes (the machine is unchanged)

No machine structure changed: `am_machine_t` is untouched, and `main.c`'s
`_Static_assert` holds in both images. `am_input_port_t` gains two pointers
(+16 B in the port's `.bss` object). The bench image's `.bss` total is
unchanged by alignment.

| image | `kernel8.img` | text | `.bss` |
|---|---|---|---|
| `r0521-bench` (R0521) | 885,708 B | 885,694 | 3,562,072 |
| **`r0522-bench`** (option OFF) | 885,924 B (+216: the sink's NULL tests) | 885,906 | 3,562,072 |
| **`r0522-hash`** (option ON) | 909,264 B | 909,238 | 4,089,624 (+527,552: the 512 KiB buffer, the line, the pending partitions) |

## Mutation tests

**`tests/check_board_hash.sh`: 38 of 38 mutants killed, and check (6)'s
amendment: 4 of 4. Total 42/42, each killed by the clause it targets.** Each
ran on a fresh scratch copy of `src/hal`, `src/machine`, `include/aminds`,
`refexport.c` and the two scripts; the unmutated copy passes both. Record:
`logs/r0522_check_board_hash_mutations.log`.

| clause | mutants |
|---|---|
| (1) | the sink calls `bh_wait`; `bh_append` drains the ring; `ks_boundary` waits; `put_line` (one call deep) runs the wait hook; the sink decodes input |
| (2) | the key's line not `timing.vpos`; the two-wrap rule removed; an equal key no longer a rewind; the rule after the callbacks; the previous key never updated |
| (3) | the attach after the reset; a failing barriers call does not halt; `[BH]` lines never appended; the barriers after the rebase; a second barriers call before the callbacks |
| (4) | the sink writes `model_hash`; a print between the port and `model_hash`; `ks_boundary` writes none |
| (5) | the hook recorded; the reset recorded before its call; the pointing call not recorded; the model reset recorded; the recovery's RESET bypasses the recording call |
| (6) | the sink prints; an accessor it calls prints |
| (7) | the hash branch swaps; `ks_disk_swap` compiled in the hash image |
| (8) | the drain and wait in every image; `board_hash.c` in every image's sources; the hash headers in every image; the sink compiled in every image; an attach outside the option |
| (9) | `RX_FIELD_US` 19968 |
| (10) | the keyboard model initialised before the insert; the exporter's models before its insert; `on_start` after the watch's init |
| (11) | a `double` in the record unit; a `float` in `src/machine` |
| (6) of `check_input_boundary.sh` | the sink pushes to the port; `bh_append` (one call deep) steps the machine; the shared fold (one call deep) ticks a model; the sink not installed |

**The suites' own sensitivity** (seeded in the real files, rebuilt, restored
from saved copies; `logs/r0522_test_mutations.log`):

| seeded defect | caught by |
|---|---|
| the result folded as 1 byte | T7(a) and T7(b) (3 failures); not by T3, as expected, since both sides share the fold |
| the port records results inverted | T1 (3) and T3 (13) |
| no `[BK]` for a two-wrap step | T3 run B and T6's reserve case (4) |
| the drain moves a line that does not fit | T3 run A's wait case (1) |

## Results

### The new suites

**`test_board_hash` (R0522): 34 checks, 0 failures**
(`logs/r0522_final_test_board_hash.log`).
- T1 covers every kind in pop order. The twin models' results include the
  type-ahead's refusals. No record for the tick, hook or resets, across a
  field-closing `/KBRST`. The refusal case gives 4,096 pops, then BREAKs for
  every key down, BTN 0, SW 0, the DEV_STATUS and the RESET. A NULL sink
  leaves the models identical.
- T7(a): 352 records equal R2 singly and chained.
- T7(b): the byte identity above.
- T2: `--fold-fields` equals the test's own partition on the T7(b) stream (a
  `/KBRST` included), on a synthetic AMBAR2 whose frames repeat (0 0 1 1 0 0 2
  gives four partitions), and on AMBAR1. `oracle fnv` of `Wb13_1.adf` equals
  the drive's `medium_id`.
- T5: 1,539 records round-trip through `rx_parse_event`. Six out-of-domain
  records print `unsupported`, which the exporter refuses. The `[BH]` check
  and the line digest are verified.

**`test_board_method` (R0522): 30 checks, 0 failures**
(`logs/r0522_final_test_board_method.log`).
- **Run A** (Kickstart 1.3, State of the Art):
  - 9,679 boundaries; 4 refusals recovered; one `/KBRST`;
  - 3 full-queue bursts, after which `ks_drain` waited 835 times, the longest
    over a field on the fake clock; 0 drops;
  - **`board_compare.sh`: PASS over 31 fields**, script **13,259 events**
    (T4), host 33 fields;
  - the same hash and group 7 at all **9,672** compared barriers;
  - 13,259 E lines each at its key;
  - the fact-5 sweep: 933 boundaries.
- **Run D:** `FAIL at field 5`.
- **Run B:** widest boundary 585 lines; one two-wrap step, one `[BK]`;
  **PASS over 5 fields, stopped at `[BK]` at field 7**; groups equal.
- **Run C:** case (a) built from ROM code (a delay, 81 NOPs, RESET); one
  `[BK]`; **PASS over 3 fields, stopped at `[BK]` at field 3**; groups equal.
- **T6:**
  - a dropped `[BI]` gives `DAMAGED at field 7`, PASS over 7;
  - a garbled `[BH]` gives `DAMAGED at field 12`, PASS over 12;
  - an interleaved status line still gives PASS over 31;
  - refusals: dirty build, another build, another ADF, another ROM;
  - whole lines: 400 `[BI]` lines and 24 direct lines through a tiny ring, 0
    split;
  - the reserve: 2 drops counted in `bi_count` and `drops`; the `[BK]` and
    the `[BH]` written; `bh_drops` = 2.

### Structure checks

| check | PASS | FAIL |
|---|---|---|
| `check_board_hash` (new) | 12 | 0 |
| `check_input_boundary` (6 amended) | 8 | 0 |
| `check_input_integration` | 10 | 0 |
| `check_kbd_reset` | 8 | 0 |
| `check_pointing_integration` | 6 | 0 |
| `check_uart_overrun` | 12 | 0 |
| `check_hash_coverage` | 7 | 0 |
| `check_denise_process_structure` | 17 | 0 |
| `check_drive_event_closure` | 6 | 0 |
| `check_bus_discipline` | 19 | 0 |
| `tools/check_r0463_line_spelling.sh` | 11 | 0 |
| `check_reference_frozen` | `reference/` untouched | |

### Frozen suites, unchanged

| suite | result |
|---|---|
| R0508 `test_refexport` | 20/0 |
| R0518 `test_line_loop` | 15/0 |
| R0518 `test_denise_process` | 35/0 |
| R0519 `test_paula_output` | 55/0 |
| R0520 `test_hal_boundary` | 49/0 |
| R0520 `test_input_port` | 41/0 |
| R0521 `test_complete_hash` | 46/0 |
| R0521 `test_exporter_record` | 38/0 |
| R0483 `test_uart0_tx_ring` | 11/0 |
| `test_disk_drive` | 229/0 |

### Instruments and full runs

- **The `RX_FAULT` builds build, and the Oracle's broken-build verdicts are
  line-for-line identical to R0521's** (`logs/r0522_broken_builds.log`; State
  of the Art, 2,600 fields).
  - Frames: f1 FAIL 803,642 rows; f2 FAIL 353,917; f3 PASS; f4 FAIL 271,711,
    PASS at drift −1; the Reference against itself PASS.
  - Audio: f3 FAIL 1,250,176 samples, 38.01 dB at 200 Hz; f1 PASS; the
    Reference against itself PASS.
- **Golden reproduction, early signal at 400 fields:** the rebuilt Reference
  exporter, with each golden's title, commit and stages, gives F lines
  identical to golden on all three titles, and header lines equal apart from
  `fields` (`logs/r0522_early_golden_prefix.log`). The full titles are
  Gate 4's.
- **ctest: 196 of 196 pass** (R0521's 194 plus `board_hash` and
  `board_method`). 194 ran with `-j4`; `storage_rpi4` and `writeback_span` ran
  serially (`logs/r0522_ctest_parallel.log`, `logs/r0522_ctest_serial.log`).
- **`verify`: PASS, 30,321 PASS lines, 0 `[FAIL]`** (`logs/r0522_verify.log`;
  build dir `build-r0522`, Release). R0521's last log holds 30,239. The +82
  are 34 + 30 + 12, plus six verdict lines printed by the tool inside
  `test_board_method`.

### Board images

Both were built from `src/hal/rpi4` with the toolchain file, Kickstart 1.3
rev 34.005 from its path in place, `AMINDS_DISK_IMAGE=joy.adf`,
`AMINDS_VSYNC_PROBE=OFF` and `AMINDS_VSYNC_ALIGN=OFF`.

| | `r0522-hash` | `r0522-bench` |
|---|---|---|
| build dir | `build-r0522-rpi4` | `build-r0522-bench-rpi4` |
| `AMINDS_BOARD_HASH` | ON | OFF |
| `kernel8.img` sha256 prefix | `1c664dd3…` | `0f80d9a2…` |
| `tools/check_rpi4_boot_image.sh` | **40 PASS / 0 FAIL** | **40 PASS / 0 FAIL** |
| `board-hash=on id=` in the image | once | absent |
| `bh_*`/`am_inrec_*` symbols | — | 0 |

- Both builds had the same six LTO warnings as R0521's (`freestanding.c` ×4,
  `am_sha256.c` ×2) and none new.
- The boot checks used the 15.2 toolchain's objdump, nm and readelf
  (`logs/r0522_bootcheck_r0522-rpi4.log`,
  `logs/r0522_bootcheck_r0522-bench-rpi4.log`). **The hash image needed no
  check adjustment.**
- Each image is reproduced **byte-identically** by a from-scratch build of
  the final tree.

## What Bare-Metal Target Validation will need (Francesco's; not performed)

1. **The images to sit are not these.** Both carry the identity
   `0db4728f…-dirty`, and `board_compare.sh` refuses a dirty build, by design.
   After the orchestrator commits, rebuild `r0522-hash` and `r0522-bench`
   from the committed, clean tree (same commands). The banner must show
   `board-hash=on id=<commit>` with no `-dirty`, and `refexport_new
   --version` built from the same commit must print the same id.
2. **ADR-0070 D7's sitting.**
   - The cost runs, bench then hash, power-on to title, no input, same card,
     both showing `gen=0`, stated with R0460's 6.3 %.
   - The card's image to the host, unless `oracle fnv` already matches
     `[BM]`.
   - The comparison: keyboard, joystick, one Ctrl-Amiga-Amiga, and at least
     3,000 fields before any `[BK]`, for R-0068-BOARD.
   - The swap gesture should print the refusal line and change nothing.
3. **On the board, first:**
   - `[BM]`'s `insert_us` (ADR-0069's delegated measurement);
   - the status line's `bh_waits`, `bh_max` and `bh_drops` (R-0070-TX's
     trigger);
   - `tx_stalls`.

## Observed, not changed

- **The build identity moved during Gate 3.** The concurrent commit
  `0db4728f` (the state file only) changed `AM_BUILD_ID` from
  `a0dcd1a0…-dirty` to `0db4728f…-dirty`, and the relinked hash image changed
  bytes accordingly. This is the build-time identity working as D2 intends.
  T7(b)'s reference was recorded at `a0dcd1a0` and stays valid: that commit
  touched no source.
- **A halt can take a while to finish printing.** `bh_flush` drains up to
  512 KiB at the link's 11.5 KB/s, about 45 s at worst, before the halt line's
  flush completes. The halt still happens; the capture is complete only after
  it.
- **Kickstart 1.3 with State of the Art never closes more than one line per
  boundary in its first 31 fields.** Recorded so that no later reader takes
  run A as evidence for multi-line steps; run B carries that case.
- **Partitions merged by a reset**: no T3 run exercised the tool's rerun
  path. It needs a `/KBRST` whose reset frame equals the frame before it.
  The path exists and is bounded (8 reruns).
