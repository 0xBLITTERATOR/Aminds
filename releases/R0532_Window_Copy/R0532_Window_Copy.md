# R0532 - Independent Components: the presentation log's copy (R-PRES-COPY)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy default, decided once at Gate 0: no escalation, the change is a copy range and a copy loop; Gate 2 on the main session unless Francesco asks for a blind review). **Gate 0 opened 2026-10-07; research done 2026-10-07.** Research only; nothing committed. Record: `docs/gate0_research.md` (S1-S6).

## Trigger
R0528 (ADR-0072) cost -2.2 to -2.6 `ratio` points on *State of the Art* on the board against `r0530-bench` (`R0528_Presentation/docs/gate4_board_sitting.md:17`; control started after a warm reset, Part 2 from power-on). R-PRES-COPY fired; named remedy: the window-only copy (ADR-0072 Alternatives 2). The board runs below real time (R-DN6) and real time is Historical Fidelity (Manifest 7.3).

## Result
1. **Cost found:** the copy is a byte loop on the board (`freestanding.c:74-86`, no NEON: `-mgeneral-regs-only`; five instructions per byte in the shipped ELF). Estimated >= 3.2 % of a core, matching the observed 2.9-3.4 %. ADR-0072's "2-4 GB/s" premise is wrong for this build. [S1]
2. **The window** = lines 44..299 x periods 258..897 (`am_chipset.h:1398-1401`), what `fb_on_line` reads; the exporter reads whole rows and keeps them. Non-window rows are still appended, without colour. [S2]
3. **Window-only alone is not enough** [inferred]: -42.4 % of the bytes recovers about 40 % of the cost; about -1.3..-1.5 points would remain, still over the one-point trigger. A word-wise copy removes most of the cost on its own (host: byte loop +3.3 %, word loop and window within noise). [S1.4, S4]
4. **Identity of the board's picture holds** with the window (prototype): T-PICT 0 differing flips in 30,065, three titles. [S3]
5. **Vehicle:** an Amendment A1 to ADR-0072 suffices for the window (what the slot holds, one setter, one header line); the word copy changes a HAL primitive, no ADR clause. [S5]

## Positions (proposals until Gate 2 and Francesco)
- **P1** `bus_pres_push_row` copies `[first, first+count)` of the colour words per a window the **driver declares after `am_machine_present_start`** (new setter; default = the whole row, so the exporter, every test and the Oracle are untouched). The board declares the four `AM_CHIPSET_PAL_STD_WINDOW_*` constants, spelled once, with a `_Static_assert` that they fit 912.
- **P2** Rows outside the vertical window are appended header-only (marker, flags, serial, RESET stamp intact); the drain still delivers `units`; the contract line: `colour` is valid only inside the declared range.
- **P3** (Question 1) a word-wise (64-bit, unaligned-tolerant: `SCTLR_EL1.A` = 0, `boot.S:85`) copy for the log's row, local to `am_bus.c`, or in `freestanding.c`'s `memcpy`.
- **P4** Checks: R17 writers for the new words; R16/R14 bodies; size guards untouched (the log, not the machine, grows by a few words).

## Evidence plan
Host: T-DIFF unchanged (exporter, whole row, byte-identical to HEAD); T-PICT with the board's window declared (chains `4be2baf2c4716c47`, `864df0cdceb7dd1d`, `94c8e9d2640d11e7`, 0 differing rows); T-PICT mutants (window one column narrower, one line shorter, first line off by one) must fail; a unit test that a header-only row still carries marker, parity, RESET flag; `verify`; R16-R18 mutation set re-run. Image: disassembly of the shipped ELF proves no byte loop in the log's copy. **(Superseded by Francesco's answers above: the sitting compares `r0528-bench` with `r0532-bench`, with `r0530-bench` an optional unlike reference; `specs/window_copy.md` section 9 is the plan.)** **Board sitting owed** (the remedy's purpose is the board's `ratio`): three images - `r0530-bench` (control), `r0528-bench`, `r0532-bench` - *State of the Art*, **all three started the same way** (power-on, so the caveat of the last sitting disappears), `ratio` at the same `t=`, 24 lines; plus a visual pass (nothing new expected). Pass: within < 1 point of `r0530-bench`. Batchable with R0531's sitting.

## Gate 0's three questions — decided by Francesco (2026-10-07)

His words: *"1. Window + word copy  2. In freestanding.c's memcpy (accetto di invalidare r0530-bench)  3. Sonnet"*. He overrode the orchestrator's choice on Question 2: the word copy goes into the board's general `memcpy`, R-FREESTANDING-MEMCPY is absorbed into R0532 by his explicit decision (§28.3), and `r0530-bench` stops being a like control for the sitting, which he accepts. The orchestrator's earlier reasoning, kept for the record:

They are technical choices inside an amendment, not architecture or Manifest
readings, so they are decided here and shown to Francesco with the amendment.

1. **Window plus word copy, in the log's own copy.** The window alone leaves
   about −1.3 to −1.5 points [inferred], above the trigger; the word copy
   removes most of the cost on its own, and the window halves what remains.
   Both live in R0532 because both serve R-PRES-COPY's remedy.
2. **The word copy lives in `am_bus.c` for the log, not in `freestanding.c`'s
   `memcpy`.** A faster `memcpy` would also speed Denise's own row copy
   (3,648 B per row, the same byte loop) and every other caller — a broad
   performance change with its own objective (R-DN6), which §28.3 gives its
   own release, and which would make `r0530-bench` an unlike control for this
   sitting. Registered as **R-FREESTANDING-MEMCPY** (owner: a release of this
   milestone or *Components on Cores*; trigger: R0532's freeze — evaluate it
   then against the board's `ratio`, R-DN6).
   **Gate 1 correction (not Francesco's decision, a fact under it):** the
   shipped r0528 image already compiles Denise's three row copies as 16-byte
   `ldp`/`stp` loops, so a general `memcpy` does not speed *Denise's* copy;
   Gate 0 S1.5 was wrong on that (A1 Context 5; `docs/gate1_measurements.txt`
   M7). A1 puts this to him under *Decisions for Francesco*.
3. **Gate 2: Sonnet, blind** — the precedent for an amendment with no new
   observation or timing (R0524, R0525, R0526, R0527); escalate if the review
   finds otherwise.

## Gates
| Gate | Model | State |
|---|---|---|
| 0 Research | Sonnet | done 2026-10-07 |
| 1 Specification, Amendment A1 | Sonnet | **DONE 2026-10-07** (`docs/adr_0072_a1.md` Proposed, `specs/window_copy.md`, `docs/check_citations.py`, `docs/gate1_measurements.txt`); A1 awaits Francesco's ratification |
| 2 Review | Sonnet (main session) | owed |
| 3 Implementation + tests | Sonnet | owed |
| 4 Host evidence + board sitting | Sonnet / Francesco | owed |
| 5 Freeze | Sonnet | owed |

## Questions for Francesco
1. **Scope of the remedy.** The named remedy (window-only) is estimated to leave the trigger still fired. Word-wise copy alone is estimated to clear it and is the smaller change; both together leave about 0.2-0.3 points. Do you want (a) window + word copy (recommended), (b) word copy alone first and the window only if the sitting says so, or (c) the window alone as named? (b) honours Smallest Correct Change (6.5) best; (a) removes a second sitting.
2. **Where the word copy lives.** In `am_bus.c` for the log only (control stays comparable; Denise's 3,648 B/row byte copy stays), or in `freestanding.c`'s `memcpy` (also lifts Denise's copy and R-DN6, but changes every build's speed and makes `r0530-bench` no longer a like-for-like control; the `r0530` control would be rebuilt from a tree with only the memcpy change). That is a HAL/performance decision, yours.
3. **Review depth for A1.** Sonnet main-session Gate 2, or a blind Opus review as ADR-0072 had.
