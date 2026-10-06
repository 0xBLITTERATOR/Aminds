# R0527 — specification: the check's rule R15 for Paula's back-edges, the tests that make the Gate 0 differentials repeatable, and the Gate 4 acceptance (against ADR-0067 Amendment A1, PROPOSED)

**Model in force for this step: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`). Gate 1, **Revision 1 of 2026-10-06**. Tree: HEAD `bd78c0b4`; `src/`, `include/`, `tools/`, `tests/`, `reference/` and `golden/` are R0530's `3ebcf283` (`git diff --stat 3ebcf283 HEAD -- src include tools tests reference golden` printed nothing at Gate 1).

The authority is Manifest v2.1 §15.6, §16.3, §17.3, then ADR-0067 with **Amendment A1** (`docs/adr_0067_a1.md`; **this file is a specification against A1 and takes effect only if Francesco ratifies it**), then the Release Document, then this file (Manifest §11.1). It fixes names, places, texts and tests so that Gate 3 implements one reading. A clause here that disagrees with A1 or the Release Document is a defect of this file. Line references are to the tree above and were opened and read for this document; **`docs/check_citations.py` searches every quotation of this file and A1 in the lines cited, and recomputes the sweeps the lists below rest on**; expected values marked **[derived]** come from reading the code and were not run, and Gate 3 reports what it observes — a difference is the finding, not a test to adjust.

**No `src/`, `include/` or `tools/` file changes in this release** (Manifest §6.5; A1, What does not change). Gate 3 edits exactly: `tests/check_component_observation.sh` (R15, row (8), the header), `CMakeLists.txt` (the new host tests and their `verify` lines, as R0526 did at `CMakeLists.txt:2397-2418`), and files under `releases/R0527_Paula_Output/`. If Gate 3 finds a reason to touch `src/`, the release returns to Gate 1 and the Release Document's re-decision triggers apply (the model for Gate 3, the images).

## 1. What R15 pins, in one table

| pin | what | A1 |
|---|---|---|
| (a) callers | `am_paula_process`, `am_paula_ring_free`, `am_paula_sample_at` each called from one function; `bus_pa_through` from three, `am_bus_paula_sync` from four, `am_bus_deliver_samples` from three | A1.D5 (a) |
| (b) reads | Paula's words named outside `am_paula.c`: the fifteen sites by function and count, and nothing of `ring_w`, `ring_cap`, `aud_flt_*`, `ring[` in `am_bus.c`/`am_machine.c` | A1.D1, A1.D5 (b) |
| (c) failure only | every read of the flag is the condition of an `if` that returns `AM_ERROR_CAPACITY` (or `break`s in `am_bus_den_wait`); the flag has one writer | A1.D2, A1.D5 (c) |
| (d) order | in `enter_one_cck`, the flag is read after `am_pa_record_append(` | A1.D5 (d) |
| (e) the record, read | the members of the record that `am_paula.c` names, by function and count | A1.D5 (e) |
| (f) the record, named outside | `pa`, `pa_n`, `pa_digest` named outside the unit at four places | A1.D5 (f) |
| (g) the type | `am_paula_t` named in `am_bus.c`/`am_machine.c` only as `bus_pa_through`'s pointer | A1.D5 (g) |

## 2. R15 — the text

**Parsing basis: the script's own machinery**, as R12–R14 use it (`slurp`, `strip_all`, `drop_pp`, `parse_tu`, `classify`: comments neutered, preprocessor lines dropped, statements at brace depth 0, a function's `sig` and `body`; `load` `check_component_observation.sh:451`, `funcs` `:468`, `by_unit` `:916`, `balanced` `:847`, `find_files` `:396`, `stripper_fail` `:469`). All counts below are over **function bodies** (`$s->{body}`), so a function's own definition is not a call of itself; file-scope statements (prototypes, the forward declaration at `am_bus.c:7`) are not bodies. Row (8) loads, new, `src/machine/am_bus.c`, `src/machine/am_machine.c` and `src/machine/am_denise.c`; a file that cannot be read **fails the row**, with its number (the script's stripper rule), and R15 (a) walks every `.c` under `src/` and `tools/` with `find_files`. *Occurrence* means the identifier with a word boundary; *receiver* means the identifier immediately before `->` or `.`.

**(a) Callers.** Over the function bodies of every `.c` under `src/` and `tools/` but `src/machine/am_paula.c`, the call tokens (the name followed by optional whitespace and `(`) occur exactly as follows, **each once, and nowhere else**:

| token | functions (file) |
|---|---|
| `am_paula_process(` | `bus_pa_through` (`am_bus.c`) |
| `am_paula_ring_free(` | `bus_pa_through` |
| `am_paula_sample_at(` | `am_bus_deliver_samples` (`am_bus.c`) |
| `bus_pa_through(` | `bus_den_hand_over`, `am_bus_den_wait`, `am_bus_paula_sync` (all `am_bus.c`) |
| `am_bus_paula_sync(` | `bus_audio_change` (`am_bus.c`); `am_machine_reset`, `am_machine_step`, `am_machine_line_advance` (`am_machine.c`) |
| `am_bus_deliver_samples(` | `enter_one_cck`, `bus_pa_through`, `am_bus_paula_sync` (all `am_bus.c`) |
| `am_paula_init(`, `am_bus_paula_start(` | `am_machine_init` (`am_machine.c`), once each |

(`tests/check_bus_discipline.sh` (5) already pins which translation units call `am_bus_deliver_samples`; R15 adds the functions.) A listed function that no longer calls its token is reported **STALE** with the instruction to remove the entry, as R12's writer list does.

**(b) Reads of Paula's words.** In `am_bus.c` and `am_machine.c` (together), over function bodies, the occurrences are **exactly**:

| identifier | counted as | function (file): occurrences |
|---|---|---|
| `ring_overflow` | every occurrence whose receiver is not `denise` (Denise's one read is R13 (h)'s) | `enter_one_cck` (`am_bus.c`): 1; `bus_audio_change`: 1; `am_bus_den_wait`: 1; `am_machine_reset` (`am_machine.c`): 1; `am_machine_step`: 1; `am_machine_line_advance`: 1 |
| `cursor` | every occurrence | `bus_den_open` (`am_bus.c`): 1; `am_bus_den_defer`: 1; `bus_pa_through`: 3; `machine_paula_idle` (`am_machine.c`): 2 |
| `samples_produced` | every occurrence | `machine_paula_idle`: 1 |
| `initialized` | occurrences whose receiver is `paula` | `am_bus_paula_start` (`am_bus.c`): 1 |

and **none** of `ring_w`, `ring_cap`, `aud_flt_bq`, `aud_flt_op`, and none of the member `ring` followed by `[` (regex `(?:->|\.)\s*ring\s*\[`), in either file. Any other function, any other count, or a missing entry fails. These are the fifteen sites of A1's table: six flag reads, `cursor` at 1 + 1 + 3 + 2 = seven occurrences (six `cursor.serial` and one `cursor.entry`), one `samples_produced`, one `initialized`.

**(c) A read of the flag is a failure or a stop, and nothing else.** In `am_bus.c` and `am_machine.c`: every occurrence of `ring_overflow` whose receiver is `paula` lies inside the condition of an `if (…)` (found by `balanced` from the `(` after `if`) whose controlled statement, whitespace collapsed, is `{ return AM_ERROR_CAPACITY; }` or `return AM_ERROR_CAPACITY;` — **except in `am_bus_den_wait`, where it is `break;`** (and there only). `ring_overflow` is **assigned** (`asg_re`, `check_component_observation.sh`) nowhere in `am_bus.c`, `am_machine.c`, `am_denise.c`, and in `am_paula.c` **exactly once**, `= 1u` in `am_paula_process`. (The clear is `am_paula_init`'s `memset`, `am_paula.c:316`, which is not an assignment of the member and is not pinned: A1.D6 P7.)

**(d) Order.** In `enter_one_cck` (`am_bus.c`), the call token `am_pa_record_append(` occurs **before** the occurrence of `ring_overflow`, in source order (an ordered-occurrence rule like R14 (a)).

**(e) The record, as Paula's unit reads it.** In `am_paula.c`, over function bodies, the members named through the receiver `rec` (the only record receiver the unit's R2 allows) are exactly: `am_paula_process`: `serial` ×4, `pa_n` ×3, `pa` ×1, `closed` ×1, `frame` ×1, `vpos` ×1; `am_pa_record_append`: `closed` ×1, `pa` ×1, `pa_n` ×3; `am_pa_record_close`: `pa` ×1, `pa_digest` ×1, `pa_n` ×3; no other function names `rec->`. (`am_paula_test_append` names none: it calls the append.) The six read members of `am_paula_process` are A1's "six members of a `const` record"; the counts are those of `awk` over HEAD's `am_paula.c` at Gate 1.

**(f) The record's Paula list, named outside the unit.** In every `.c` under `src/` and `tools/` but `am_paula.c`, the member names `pa`, `pa_n`, `pa_digest` after `->` or `.` occur at **exactly these functions**: `am_den_record_open` (`am_denise.c`: `pa_n`, `pa_digest`, 2); `bus_den_closed_push` (`am_bus.c`: `pa_digest`, 1); `bus_pa_through` (`am_bus.c`: `pa_n`, 1); `machine_paula_idle` (`am_machine.c`: `pa_n`, 1).

**(g) The type.** In `am_bus.c` and `am_machine.c`, the identifier `am_paula_t` occurs exactly once, in `bus_pa_through`, as `am_paula_t *p` (a pointer declaration; regex `\bam_paula_t\s*\*\s*\w+`); in `am_machine.c` not at all. (`am_bus.h` holds `struct am_paula *paula`, `am_machine.h:150` the member; headers are not bodies.)

**What R15 restates.** R-IC-OBS-X (c) for Paula; it **replaces nothing**: R12 (the record `const`), R13 (h)'s receivers for the flag, R14 (b)'s text of the slot guard and `check_bus_discipline.sh` (5)–(8) stand. R13 (h) accepts the receiver `paula` for any number of reads — its test is "elsif ($r ne 'paula')" (`check_component_observation.sh:1010`) — and (b) and (c) pin what it accepted.

## 3. Row (8), the header, and what is not enforced

**Row (8)** becomes: *Paula's output (prior art; R0526 adds R12; R0527 adds R15)* — `src/machine/am_paula.c` — R1, R2, R3, R6, R7 as today, **R12** over `am_paula.c`, and **R15** over `am_bus.c`, `am_machine.c`, `am_denise.c` and the `.c` files of `src/` and `tools/`. Its PASS text gains: "the bus process and the machine read Paula's words at the fifteen listed sites and nowhere else (R15 (a)–(b)); each read of the flag fails the step or stops a loop and does nothing else (R15 (c)), after the TAP (R15 (d)); her unit reads six members of a `const` record (R15 (e)); the record's Paula list is named outside it at four places (R15 (f)); the type is never copied (R15 (g))". Rows (1)–(7), (9)–(16) are untouched.

**The header** of `tests/check_component_observation.sh` is rewritten: the row (8) line; R15 in the RULES block (a)–(g); the WHAT IT DOES NOT ENFORCE list's "(c) … open for Paula (R0527)" becomes "(c) … restated for Paula by R15 (R0527)"; item (i)'s eight things gain the sentence "P1–P8 re-read for Paula's pass at R0527 (ADR-0067 A1.D6)"; the mutation-testing paragraph names R0527's runner (P01–P30, PN1–PN5) beside R0526's.

**What R15 does not enforce — stated as A1.D6 states it, not further:** a store into a closed record by the producer outside the units (P1: `am_denise.c:1956` is the open's clearing, named by R15 (f); `am_bus_den_defer`'s copy of the open record is invisible to a name rule); execution order against source order beyond (d) (P2); the flag read at the right time beyond (d) (P3: R0519's frozen group (d) and T-FLAG S1 are the executed evidence); a sink's retention (P4: nothing to retain, samples go by value, `am_audio_sink.h:87`); memory ordering across cores (P5); a whole-struct read through an alias (P6: (g) pins a name); the flag's permanence and the counters' monotonicity (P7); the **value** claim (P8: X4, L1). R15 is **L1 within this list**.

## 4. Mutants of the check, and controls

The runner is `releases/R0527_Paula_Output/tests/host/mutate_paula_backedge.sh <repo-root>`, **built on R0526's runner's pattern** (`releases/R0526_Denise_Record/tests/host/mutate_denise_record.sh`: a scratch tree of `src/hal`, `src/machine`, `include/aminds`, `tools/refexport`, the root `CMakeLists.txt` and the scripts copied; one edit at a time; an anchor not found or not unique is a runner **ERROR, never a pass**; the repository is never modified; the unmutated copy must pass FIRST), re-implementing the small helpers in its own file (a script is not a library). **Every mutant must be KILLED with row (8) among the failing lines and the targeted letter, `R15 (x)`, in its message** — stronger than R0526's, which required the row only.

**P — 30 mutants of `check_component_observation.sh`'s R15:**

| # | edit (to the scratch tree) | kills |
|---|---|---|
| P01 | a second call `am_paula_process(…)` in `am_bus_deliver_samples` | (a) |
| P02 | `am_paula_process(…)` called in `am_machine_step` | (a) |
| P03 | a second call of `am_paula_ring_free(` in `am_bus_deliver_samples` | (a) |
| P04 | `am_paula_sample_at(` called in `bus_pa_through` | (a) |
| P05 | a fourth caller of `bus_pa_through(`: in `bus_den_open` | (a) |
| P06 | a fifth caller of `am_bus_paula_sync(`: in `am_bus_den_defer` | (a) |
| P07 | `am_bus_paula_sync(` removed from `am_machine_reset` (a listed caller gone: STALE) | (a) |
| P08 | a fourth caller of `am_bus_deliver_samples(`: in `am_bus_den_wait` | (a) |
| P09 | `bus->paula->cursor.entry` read in `am_bus_deliver_samples` | (b) |
| P10 | `m->paula.samples_produced` read in `am_machine_step` | (b) |
| P11 | `bus->paula->cursor.serial` read in `am_bus_deliver_samples` | (b) |
| P12 | a seventh read of the flag, `bus->paula->ring_overflow`, in `am_bus_den_defer` | (b) |
| P13 | the flag read in `am_machine_line_advance` deleted (a listed read gone: STALE) | (b) |
| P14 | `bus->paula->ring_cap` named in `am_bus.c` | (b) |
| P15 | `machine->paula.ring_w` named in `am_machine.c` | (b) |
| P16 | `bus->paula->aud_flt_bq[0][0][0]` named in `am_bus.c` | (b) |
| P17 | `bus->paula->ring[0]` named in `am_bus.c` | (b) |
| P18 | `enter_one_cck`'s flag read: its controlled statement changed to `return AM_OK;` | (c) |
| P19 | `am_bus_den_wait`'s `break;` replaced by `continue;` | (c) |
| P20 | `bus->paula->ring_overflow = 0u;` added in `bus_audio_change` (the bus clears the flag) | (c) |
| P21 | `p->ring_overflow = 1u;` added in `am_paula_test_shrink_ring` (a second writer in the unit) | (c) |
| P22 | `bus->den_closed_overflow |= bus->paula->ring_overflow;` added in `enter_one_cck` (the flag used as a value) | (c) |
| P23 | `enter_one_cck`'s flag read moved before the `am_pa_record_append(` call | (d) |
| P24 | `rec->reset_only` read added in `am_paula_process` | (e) |
| P25 | `rec->closed &&` removed from `am_paula_process`'s final condition (a listed member gone) | (e) |
| P26 | `rec->digest` read added in `am_pa_record_close` | (e) |
| P27 | `bus->den_recs[0].pa_n` read in `bus_audio_change` | (f) |
| P28 | `machine->bus.den_recs[0].pa[0].kind` read in `am_machine_reset` | (f) |
| P29 | `am_paula_t snapshot = *bus->paula;` added in `am_bus_deliver_samples` (a whole-struct copy) | (g) |
| P30 | `am_paula_t *q = &machine->paula;` added in `am_machine_step` | (g) |

Mutants whose edit also changes a count that a second letter reads (P20, P22: (b) too) are killed on the **targeted** letter and the second is noted, not required. **Controls (must pass):** **PN1** the real tree passes the check; **PN2** the unmutated scratch copy passes; **PN3** comment-only mentions pass (each of `am_paula_process(`, `ring_overflow`, `cursor.entry`, `samples_produced`, `ring_w`, `am_paula_t snapshot` inside comments in `am_bus.c` and `am_machine.c`); **PN4** legitimate edits pass (the local `p` of `bus_pa_through` renamed; whitespace inside the flag reads' conditions; a comment added between `am_pa_record_append(` and the flag read; a new `const am_den_record_t *` function in `am_paula.c`); **PN5** a scratch tree **without** the root `CMakeLists.txt` passes.

**Gate 4 states "all the runner's mutants killed" as exactly this:** the 30 listed plus the controls, nothing more. What the runner cannot kill is §3's list. The four older runners (R0524's Q1–Q17 and M-series, R0525's, R0526's J01–J40/JE/JQ, R0529's) are rerun unedited: their scratch trees copy `src/machine`, so row (8)'s new reads find their files; a runner that failed because **its premise** changed would be amended where it lives (R0526's M22 precedent), and none is expected: R15 reads no file a runner's mutant removes, and a mutant that now fails on an extra row still fails the row it targets.

## 5. The tests (`releases/R0527_Paula_Output/tests/host/`)

New tests live **in this directory**; nothing is appended to another release's file. The programmes re-implement the small `setup()`/`resume()` helpers of R0519's test (`test_paula_output.c`, no ROM; `BRA.S *` at `$1000`; the same helpers `docs/gate0_scratch/x5_rpa3_reset_storm.c` carries) because a file that defines `main` cannot be included. The long differentials build **scratch trees** with `releases/R0526_Denise_Record/tests/host/build_tree.sh` (included by path, not copied: the project's flags, `-O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror`, on copies of `src/`, `include/`, `tools/`, never on the repository), apply this release's patch scripts — **the Gate 0 scratch scripts re-homed** as `tests/host/patches/` (`patch_x1_instrument.pl`, `patch_x2_stamped_stream.pl`, `patch_x4_chain_and_blind.pl`, `patch_x6_poison_tail.pl`, and X3's one line `if (1) { return 0; }` before the `return` of `machine_paula_idle`), **every anchor matched exactly once or the runner stops** — and run each title with the command line of R0517's `run_one cand` (`releases/R0517_Line_Loop/tests/host/acceptance.sh`: `--rom`, `--adf`, `--fields` 12,800 / 12,000 / 6,000, `--stages golden/<t>/stages.txt`), the ROM and diskettes read in place and never printed or copied.

| test | file | what it asserts | in `verify`? |
|---|---|---|---|
| **T-FLAG** | `test_paula_flag.c` (links `aminds_machine`) | **the six flag reads, each seen by an executed assertion**; the flag is set white-box (`m.paula.ring_overflow = 1u`) **[derived expectations]**: **S1** `enter_one_cck` (`am_bus.c:296`): `am_bus_elapse(&m.bus, 1u, &m.memory)` one clock at a time returns `AM_ERROR_CAPACITY` within 227 clocks, with `m.chipset.den_record_overflow == 0`; with the flag clear, 454 clocks all `AM_OK` (the control). **S2** `bus_audio_change` (`:910`): `am_bus_audio_attach(&m.bus, &sink)` returns `AM_ERROR_CAPACITY` and `m.bus.audio` is unchanged (`NULL`); after clearing the flag the same call returns `AM_OK` and `m.bus.audio == &sink`. **S3** `am_bus_den_wait` (`:1317`): on the deferred schedule (`am_bus_den_defer` over a pool of 8) driven by `am_bus_elapse` across two line closes so that `den_n_pending >= 1`, with the flag set `am_bus_den_wait(&m.bus, m.bus.den_serial)` leaves `den_n_pending` **unchanged**; after clearing the flag the same call brings it to 0 (the control, same state). **S4** `am_machine_reset` (`am_machine.c:259`): returns `AM_ERROR_CAPACITY` with the flag set. **S5** `am_machine_step` (`:329`): positioned mid-line (`hpos` about 100 by `am_bus_elapse`, so the step crosses no line end and S1 cannot answer), one step returns `AM_ERROR_CAPACITY`, `timing.hpos != 0u` afterwards; with the flag clear the same step returns `AM_OK`. **S6** `am_machine_line_advance` (`:1287`): on the deferred schedule with `am_paula_test_shrink_ring(&m.paula, 2u)` right after `setup` (it refuses once a sample exists) and a line attached, the first `am_machine_line_advance` returns `AM_ERROR_CAPACITY` with `m.paula.ring_overflow == 1`, `m.chipset.den_record_overflow == 0` and `m.bus.den_closed_overflow == 0` (a record's four TAPs overflow a ring of two at the boundary's processing, `am_bus.c:1470`); the next `am_machine_step` also returns it (S5: permanent). *Each assertion is the one that dies when its read is deleted* (JP01–JP06, §6). **T-FLAG runs against HEAD and must PASS there** (a pin of existing behaviour, not a control, as R0526's T-SLOT). | yes |
| **T-RPA3** | `test_paula_reset_storm.c` (links `aminds_machine`) | R-PA3's failure mode, the X5 harness as a test (`docs/gate0_scratch/x5_rpa3_reset_storm.c`, `x5_rpa3_result.txt`): `_Static_assert(AM_MACHINE_RESET_DIGESTS == 2u * 64u, …)` (the formula); with a line attached, after a first `am_machine_line`, `n` machine resets, `resume`, then `am_machine_line`: **n = 63 and 64** return `AM_OK` (barriers 2, `n_reset_digests == 0`); **n = 65** returns `AM_ERROR_CAPACITY` with `n_reset_digests == 128` and the FIFO count 2; **three further** `am_machine_line` calls return `AM_ERROR_CAPACITY` with the FIFO count 3, 4, 5 and `barriers` unchanged; `am_machine_step` returns `AM_OK`; `am_line_detach` + `am_line_attach` give `AM_OK` and `n_reset_digests == 0`, and `am_machine_line` then returns `AM_OK` with `barriers == 1`. R0519's frozen group (c) already pins the first return at n = 64 and n = 65 (`test_paula_output.c:443-461`); T-RPA3 adds **the permanence and the recovery**, which A1.D4 states and no test pins. | yes |
| **T-OPEN-EQ** | `t_open_eq.sh` (+ patches X1, X2) | **ADR-0067 D3 (b)'s equivalence, falsifiable** (A1.D3; X2): the instrumented exporter hashes every delivered sample with its stamps (`serial, frame, vpos, hpos, left, right`) and prints the running hash every 2^20 samples; run on the **host schedule** and on the **deferred schedule** (`am_bus_den_defer`, a pool of **512** records for *State of the Art* — a 64-record pool fails at field 66 with `AM_ERROR_CAPACITY` on X1's 229-line step — and of 64 for the others): on the three titles **every checkpoint common to both is identical** (expected common prefixes 13, 12 and 6 checkpoints, i.e. 13,631,488 / 12,582,912 / 6,291,456 samples, 94.7–96.2 % of each stream — **a prefix, not the stream**, A1, What does not change, limit (2)), and the host runs' totals are **14,164,800 / 13,282,107 / 6,639,750** samples with stamped-stream hashes **`8dddc395f153d836` / `013f8bdf1bcc85f1` / `9652ae6cee1208f4`** (a pin of existing behaviour: Gate 0's figures, `x2_results.txt`). The X1 counters in the same build assert the depth theorem's margin as measured: `min_free_slots == 8`, `max_pending_after_process <= 4`, `max_pa_n_at_close <= 4`, `max_reset_only_between_barriers <= 1`. **Control:** the same build with Paula's arithmetic removed (X4's blind patch) must give a **different** stamped-stream hash on *State of the Art* and *Capricorn One* — the stream hash has power over a changed value | no (Gate 4 instrument) |
| **T-IDLE** | `t_idle.sh` (+ X1, X2, X3) | **the idle shortcut is not a decision input** (A1.D2; X3): the build with `machine_paula_idle` forced false (so `am_bus_paula_sync` runs at the end of every step) gives, on the three titles at full length, the **same** stamped-stream hash and sample count as the baseline, F lines equal to `golden/*/manifest.txt`, and the same `S`/`END`/`barriers` lines. **Control:** the calls of `am_paula_process` rise (expected 13,390,896 → 81,472,785, 16,291,147 → 98,305,602, 8,487,267 → 360,836,220: the instrument is on) | no |
| **T-BLIND** | `t_blind.sh` (+ X1, X4) | **no value Paula computes is read by the bus process** (A1.D2; X4): with `pa_stage_output` and `pa_filter` not run and every sample 0, the chain of **every barrier hash** (frame, vpos, line index and hash of each barrier folded by FNV-1a) is equal to the baseline's — **`a89174040b58e68a` (n = 3,993,600), `be5155802e6a2b05` (3,744,735), `4a1b0497da8984ee` (1,872,000)** — and every F line but its audio-hash column equals golden. **Control:** the blind build's audio hash differs from golden in 11,115 of 12,800 (*State of the Art*) and 11,021 of 12,000 (*Capricorn One*) fields, so the build is not a no-op; ***Workbench 1.3*'s golden audio is silent** (its audio hash equals the all-zero build's in every one of its 6,000 fields, `x4_control.txt`), so the test **records that title as carrying no control** instead of asserting one | no |
| **T-TAIL** | `t_tail.sh` (+ X1, X4 baseline, X6) | **Paula never reads past `pa_n`** (A1.D6; X6; R0526's T-POISON for her list): `pa[pa_n..15]` overwritten with `0xA5` before every `am_paula_process` call gives, on the three titles, the same barrier chain, the same stamped stream and F lines equal to golden. **Control (re-obtained, and recorded in a non-empty log):** poisoning the **unprocessed head** of the list instead ends the run at once with `ERROR machine line failed at field 0` (*Workbench 1.3*, `--fields 300`) — Gate 0 observed this on the console, and its log `logs/r0527_x6_control.log` is 0 bytes (A1, What does not change, limit (3)); the test writes `logs/r0527_t_tail_control.log` and **fails if it is empty or lacks that line**. As T-POISON, it sees a read of a dead slot, not a misplaced one | no |

CMake: `test_paula_flag` and `test_paula_reset_storm` (link `aminds_machine`), registered with `add_test` and `verify` echo lines beside R0529's and R0526's; the four scripts are Gate 4 instruments like `acceptance.sh` (long: full titles). Logs go in `logs/` (Francesco's standing instruction).

## 6. Code mutants (killed by tests, or declared)

| # | edit to the code (scratch tree) | killed by |
|---|---|---|
| JP01 | `enter_one_cck`'s read of the flag deleted (`am_bus.c:296`) | T-FLAG S1 |
| JP02 | `bus_audio_change`'s read deleted (`:910`) | T-FLAG S2 |
| JP03 | `am_bus_den_wait`'s `break` deleted (`:1317`) | T-FLAG S3 |
| JP04 | `am_machine_reset`'s read deleted (`am_machine.c:259`) | T-FLAG S4 |
| JP05 | `am_machine_step`'s read deleted (`:329`) | T-FLAG S5 |
| JP06 | `am_machine_line_advance`'s read deleted (`:1287`) | T-FLAG S6 |
| JP07 | `am_paula_process` ignores `free_slots` (a full ring is overwritten) | R0519's frozen group (d) (`test_paula_output.c:462-484`: "no sample dropped") — **to be confirmed by running it** [derived]; R15 does not see it (the unit's own code) |
| JP08 | Paula's slot guard removed from `bus_den_open` (`am_bus.c:1226`) | R0519's frozen group (d) and R14 (b) (as R0526's JT13) |
| JP09 | `AM_MACHINE_RESET_DIGESTS` set to 64 (`am_machine.h:94`) | T-RPA3 (the 64-reset case) and R0519's group (c) |
| JP10 | the capacity test before the pop removed (`am_machine.c:1331-1333`: a digest dropped silently) | T-RPA3 (the 65th returns `AM_OK`) and R0519's group (c) |
| JP11 | `machine_paula_idle` made always true (Paula never processed at a step's end) | **not claimed**: expected to move the audio hash and sample count per field, so the Oracle and R0519's step-driven tests; Gate 3 runs it on one title and reports the observed killer, and if none kills it, it is declared surviving |

Gate 3 states per mutant which instrument killed it; **a mutant none kills is declared surviving, not omitted** (R0524's review, C5: a percentage of a list measures only the list). JP07 and JP11 are named here **as questions** the run answers, because their killers are inferred.

## 7. Gate 4 acceptance (host, on the committed tree)

1. **`verify` 0 `[FAIL]`**, run as R0530's Gate 4 did (30,848 `[PASS]` lines, 0 `[FAIL]`, `logs/r0530_*`), the `[PASS]` count recorded (it grows by the two new tests and the check's new text only).
2. **R0517's `acceptance.sh`** (`releases/R0517_Line_Loop/tests/host/acceptance.sh <build-dir> <work-dir>`): the F lines equal to golden, the Oracle's frames and progress verdicts PASS at **ε = 0**, and the two new-machine runs identical at every barrier, on *State of the Art*, *Capricorn One* and *Workbench 1.3*. **Recorded as not evidence for this release's rules** (the Oracle sees rows and barriers; with no `src/` change it can only repeat R0530's result), but it is the acceptance set the Roadmap names and is run.
3. **Build-to-build identity** (the Release Document's evidence plan): `git diff --stat 3ebcf283 <freeze> -- src include tools` **prints nothing**, and the committed tree's exporter `--rows` and `--barriers` on the three titles are `cmp`-equal to the outputs of `build-r0530/refexport_new` on the same titles (the sizes are recorded at Gate 4 from that run; R0526's figures of 2026-10-05 predate R0530's change and are not asserted here).
4. **The new tests:** T-FLAG and T-RPA3 pass (on HEAD's code: they are pins); T-OPEN-EQ, T-IDLE, T-BLIND, T-TAIL pass **with each control behaving as required** (T-OPEN-EQ's blind hash differs; T-IDLE's calls rise; T-BLIND's audio hash differs on two titles and *Workbench 1.3* is recorded as silent; T-TAIL's control log non-empty and ending the run at once).
5. **The mutation runners:** R0527's (30 + controls PN1–PN5, each killed on its letter), and R0524's, R0525's, R0526's and R0529's runners **unedited**, all killed, logs in `logs/r0527_*`.
6. **The code mutants** JP01–JP11, each with its killer or declared surviving (§6).
7. `check_component_observation.sh` PASS 17/17 rows on the committed tree; `check_denise_process_structure.sh`, `check_bus_discipline.sh`, `check_hash_coverage.sh` and `check_reference_frozen.sh` PASS.
8. **`docs/check_citations.py`** exits 0 on the final text of A1 and this file at the freeze (a citation moved by a later edit fails there).
9. **Cost:** none to measure — no `src/` change; the check's run time is reported (0.37 s at Gate 1; R15 is the same order).

The freeze records, per the Release Document and A1's Register: A-0067-AUDIT closed (decided); A-0067-BACKEDGE (Paula) closed by ratification of the form; R-IC-OBS-X (c) closed for Paula within R15, (i) re-read; R-PA3 restated, OPEN; R-PA1 re-homed to *Components on Cores*; O-AUDIO-DMA restated, OPEN; R-PA6 opened; E-IC-CITE extended.

## 8. No image change, no sitting — confirmed

**No image change is expected, and none is owed.** The images' inputs are `src/`, `include/` and `tools/` (A1's Consequences); this release edits none (the third paragraph of this file), `tests/check_component_observation.sh`, `CMakeLists.txt` (host test targets and `verify` lines only) and files under `releases/R0527_Paula_Output/`. The board code is therefore byte-identical to R0530's `3ebcf283` and the images `build-r0530-rpi4` and `build-r0530-bench-rpi4` stay the images of this tree; Gate 4 states it by §7 item 3's empty diff. **If** the diff is not empty, or the `CMakeLists.txt` edit touches an image target's sources or flags, the images are rebuilt clean from the committed tree and the boot check run at 40/0 before the freeze, and the release's Gate Model Policy trigger (i) of the Release Document is re-read. **No sitting:** the board computes nothing different (the same C source runs on both, host evidence only, `docs/gate0_research.md` S10); R-WB1's board repeat stays with `NEXT_BENCH_SITTING.md`, which is not this release's. The physical Raspberry Pi 4 is Francesco's alone (CLAUDE.md); this document never simulates a run on it.

## 9. Limits, stated

- R15 is **L1 within §3's list**; it reads names, counts and the textual order of statements, and it pins the *form* of Paula's back-edges, not the cores' argument.
- T-FLAG's expectations are **derived by reading the code**, not run; the only run behaviours are those of Gate 0's X-series. A site whose observed value differs is a finding returned to Gate 1.
- T-OPEN-EQ compares **a prefix** (94.7–96.2 %) of each stream; the deferred run's exporter closes its fields differently, its totals exceed the host's, and that was not examined (A1, What does not change item 2). The three titles reach no capacity path, no sink change mid-line and no reset between steps; T-FLAG and R0519's groups carry those.
- **X6's control was not on file at Gate 0** (A1, What does not change, limit (3)); T-TAIL re-obtains it. Until Gate 3 runs it, A1 rests on nothing X6 alone carries.
- The AHRM's reset qualifier is read two ways (A1.D4); T-RPA3 pins the failure mode, which does not depend on either.
- Expected figures marked as Gate 0's (stream hashes, chain values, call counts) are on HEAD `95ea40c8`'s instrumented builds; Gate 3 recomputes them on the committed tree, and a difference caused by anything but the instrumentation would be a `src/` difference the empty diff of §7 item 3 excludes.
