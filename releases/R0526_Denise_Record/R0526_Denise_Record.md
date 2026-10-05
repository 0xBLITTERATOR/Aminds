# R0526 — Independent Components: Denise's record, its lifecycle and its copy discipline

**Model in force for this step: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy default). **Gate 0 opened and done 2026-10-05.** Research only: no `src/`, `include/`, `tools/`, `tests/`, ADR, Manifest or Roadmap edit; `reference/` untouched; nothing committed; logs in `logs/r0526_*`. Tree: HEAD `ce433b9f`; `src/`, `include/`, `tools/`, `tests/` are R0529's `b0e17550`. Release number R0526 as the milestone plan gave it (R0523 rank 3). Full evidence, with every sweep and its disposition: `docs/gate0_research.md` (cited **S1–S13**); scratch experiments in `docs/gate0_scratch/` (**X1** instrumentation of the three titles, **X2** the cost of copies and digests, **X3** the design as a patch, proved byte-identical on the whole acceptance set, **X4** the poison runs, **X5** the table); the milestone's four structural checks were run at HEAD and pass.

## Result

1. **R0526 is conformance first (S3, G1).** The record's lifecycle is already ratified: "append-only during the line and read-only after the barrier" (ADR-0063 D2, `0063:105`), "immutable from then on" (ADR-0066 §Amends, `0066:169`), "Paula's output never writes the record" (`0067:91-94`), a row slot "released after its `on_line` returns" (`0066:106`, `:179`; ADR-0037's amendment `0037:469`). **The code departs from it in two places:** Denise writes a replay cursor into the record (F3, `am_denise.c:2140-2141`, `:2167`, `:2192`), and the ring slot is released at the pop, before the sink reads it (F2, `:2226-2227`; `am_bus.c:1373-1377`). F4 (the lazy shared table) and F5 (the producer's read of a flag the consumer's function writes) are the other two places a core would break the unit.
2. **The minimal design changes no observation and no timing, and it is proved on all three titles before any ADR is written (S6, X3).** As a patch (`docs/gate0_scratch/p1_prototype.patch`, +64 / −84 lines, applies to HEAD) the exporter's rows (31.3 / 30.0 / 15.0 MB) and its complete barrier hash (3,993,601 / 3,744,736 / 1,872,001 records) are **byte-identical to HEAD's** on *State of the Art*, *Capricorn One* and *Workbench 1.3* at full length, the F lines equal the golden, and the same holds with every borrowed row and every closed record **poisoned** after its release (X4; the control that poisons the open record fails at once). Layout: `am_machine_t` +8 bytes; the record's size does not change.
3. **No copy is needed, and copies are nearly free anyway (S7).** The ring slot is already a `memcpy` of Denise's working buffers; a further row copy per line measures −0.3 % (noise) and a record copy per line +0.14 % on the host (13.4 µs a line). The design adds none.
4. **An amendment, not a new ADR (S11):** **Amendment A1 to ADR-0066**, annotated in ADR-0067 D3. **R0523's prediction (a new ADR, Opus for Gates 2–3) is not confirmed:** no new machine state, no changed observation, the cursor moves under Paula's own precedent, and the rest is ratified text brought to the code. It still goes to an independent blind Gate 2 and to Francesco's ratification. **Gates 2 and 3 do not escalate: Sonnet for every Gate**, with recorded re-decision triggers (Gate Model Policy, below).
5. **Capacities re-derived from the Amiga's own bounds, failure modes stated (S5).** R-DN1: the in-grid writers cannot exceed **190** entries a line (68000 ≤ 113, Copper ≤ 56, sprite DMA ≤ 16, resets ≤ 5; AHRM node012B and node002A), against 256 — a margin of 66, not 29; the writers *outside* the grid have no bound (a convention, as ADR-0066 says); measured maximum 62. R-0068-FIFO: **no hardware bound exists** (ADR-0036's Liveness; the Copper outranks the blitter), so 4,095 is a chosen bound with a formula — it holds the full-size four-channel blit while the blitter averages 64 of the 226 slots a line — measured maximum 229. **Both failures are permanent**: the capacity flag is never cleared (G3); the registers had not said so.
6. **Two small defects found on the way (S3):** a silent drop of an undelivered row, counted in a counter nobody reads (G2, unreachable on the host schedule, measured 0), and a stale contract in `am_display_sink.h:50-54` (G4).
7. **Do not hash Denise's output now (S8).** The golden is unaffected, but the barrier-hash baseline moves for every barrier, both images and the comparison change, and the cost is +5.5 % (word-wise) to +33 % (byte-wise FNV-1a) on the host. The natural home is a consumer-side digest in R0528's sink. **Francesco's call (Q1).**
8. **No board comparison is owed by ADR-0070's criterion** (the board computes nothing different); both images change and owe 40/0; **images are cumulative**, so R0528's comparison covers R0526's code. It *can* ride the pending R0529 sitting at the cost of a second kernel and about six minutes (S10). **Q2.**
9. **Register:** A-0067-BACKEDGE (Denise's part), F4 and R-IC-OBS-X (b) close at the freeze; R-DN1 and R-0068-FIFO are restated and stay OPEN; E-PROF stays, with a structural expiry (S12).

## What this release will do

1. **Amendment A1 to ADR-0066** (Gate 1), annotated in ADR-0067 D3: the record immutable from `am_den_record_close` to the slot's re-open, with its writers named (the bus-side open, append and close of both lists) and everything else `const`; the replay cursor as a Denise-owned `(serial, hpos, n)` keyed by the record's serial; the ring as two single-writer counters with `valid` removed, a sticky Denise-owned overflow flag the bus reads at one site and raises through the existing capacity channel; the row released after `on_line` returns and before `on_frame`; the slot-return predicate stated once (below); the lookup table a constant expression; R-DN1 and R-0068-FIFO restated with their derivations and permanent failure mode; the register.
2. **The specification** `specs/denise_record.md` (Gate 1): function by function in `am_denise.h`, `am_denise.c`, `am_bus.c`; the check's rules R12–R14 and their mutants; the tests of S9.2.
3. **The code** (Gate 3): P1 of the prototype, with the display-sink header's contract corrected (G4); the size assertions and their comments moved by 8 where they live; `check_denise_process_structure.sh` (5)(9) and (7) and `check_bus_discipline.sh` check (5) amended where they live.
4. **`tests/check_component_observation.sh`:** row (7) loses F4 (its own staleness rule forces it), gains R12–R14, names the merge, restates E-PROF.
5. **This release's own `tests/host/`:** T-IMM, T-SPSC, T-LUT, T-CONT, T-POISON, T-REENTRY (S9.2). Nothing is appended to another release's file.

**Not in this release (Smallest Correct Change):** the record's depth or any queue for cores (R-DN4, *Components on Cores*); Paula's open-record read and her own back-edges (R0527); the sink's pointers on another core and the LED/status reads (R0528); an output digest in the hash (Q1); a recovery path for the terminal capacity flag (R-DN-FLAG, Q3).

## Gate 0 findings (2026-10-05)

- **G1 — the code departs from ratified text** in F2 and F3 (S3); the amendment cites the text it implements.
- **G2 — a silent drop:** `rows_dropped++` on an undelivered slot (`am_denise.c:2171`) with no reader anywhere; the ratified rule is "never a dropped entry".
- **G3 — the capacity flag is terminal:** `den_record_overflow` is never cleared (`am_chipset_reset` does not touch it; `am_machine_reset` returns it, `am_machine.c:259`); one overflow ends the machine until it is re-initialised.
- **G4 — stale contract text:** `am_display_sink.h:50-54` still says "until the machine's next line boundary".
- **G5 — Paula's cursor is already outside the record** (`am_paula.h:57-60`, `:79`); R0519's blind Gate 2 (finding 4) forced it. The same move for Denise is the precedent, not an invention.
- **G6 — no sink keeps a pointer** (four sinks and the exporter, S4.3): the release point is safe to tighten.
- **G7 — the ring never holds more than one undelivered row on either schedule** (derived, S5.2; measured 0): depth 2 has one slot of slack; a depth of 1 would suffice on one core.
- **G8 — `am_denise_take_merge` is the one outside write into Denise's accumulators** (`am_denise.c:2207-2214`); it is barrier-ordered and ratified (ADR-0066 D4); named in the check, not changed.
- **G9 — the structural check polices its own exceptions:** F4 cannot be left behind (`check_component_observation.sh:765`).

## Positions the amendment starts from (outline; the full text is Gate 1's)

*A1 to ADR-0066 — The record's lifecycle and copy discipline.* Status at Gate 1: proposed; ratification Francesco's (§6.3).

- **P1 Vehicle.** An amendment to ADR-0066 (D1 (3), D2, D3, R-DN1), annotated in ADR-0067 D3, ADR-0063 D2 and ADR-0037's C3 line. If the blind Gate 2 or Francesco finds P6 or P5 to be new architecture it becomes **ADR-0072** and Gate 3's model is re-decided.
- **P2 The record is immutable from its close.** The bus-side writers are exactly `am_den_record_open/_append/_close` and `am_pa_record_append/_close`, in that order of a slot's life; Denise's and Paula's other functions take the record `const`. The digest is taken at the close and is the only value of it that reaches the hash. Rule R12.
- **P3 Denise's cursor.** `(cont_serial, cont_hpos, cont_n)` in `am_denise_t`, keyed by the record's serial (Paula's precedent), used only by the TEST-ONLY continuation, consumed at the replay and at the reset-only processing, **not** cleared by `am_denise_reset`. The machine's own schedule never carries a cursor: the replay starts fresh.
- **P4 The ring.** `ring_w` written only by the replay, `ring_r` only by `am_denise_ring_release`; `valid` removed; full is `ring_w − ring_r ≥ AM_DEN_RING` (power-of-two depth, free-running unsigned); a full ring sets the sticky Denise-owned `ring_overflow`, which the bus reads **at one site, `bus_den_process`**, and raises through `den_record_overflow` (the R-DN1 pattern) — never a silent drop. `am_denise_ring_pop` splits into `_peek` (writes nothing) and `_release`. Rule R13.
- **P5 The back-edge (A-0067-BACKEDGE, Denise's part).** After P4 Denise reads exactly one word another unit writes: `ring_r`, a single-writer monotonic counter, inside the overflow guard; the bus reads one latched Denise flag at one site. Both are *capacity guards on single-writer counters whose failure is a latched error*; the amendment names them as the only form of back-edge Denise has. The merge is named as the barrier-ordered hand-off. Paula's three edges (`ring_overflow`, `cursor.serial`, `samples_produced`) are R0527's and use the same pattern.
- **P6 Slot return, stated once.** A record's slot may be re-opened when `serial ≤ Denise.replayed_serial` **and** `serial < Paula.cursor.serial`. Today's code meets the Denise half by construction on the host schedule (the replay precedes the next open, `am_bus.c:1254`, `:115-116`) and by the pending count on the deferred one (`:1216-1222`), and the Paula half by the existing guard (`:1223-1231`). **The amendment adds no guard code**; it states the predicate, and T-IMM checks that both sites are its instances.
- **P7 The release point.** `peek`, `on_line`, `release`, `on_frame`: the ratified "after `on_line`" and, before `on_frame`, the ring as it is today for the one callback ratified to reset the machine (ADR-0067 D3 (iv), guard `am_machine.c:182`). Rule R14 (the only guard of the order on one core).
- **P8 The table.** `static const` by constant expression from ADR-0039 step 4's bit rule, no hand-typed values (§7.2); the builder, `g_clx_hits_ready` and F4 deleted; T-LUT against the original builder.
- **P9 Capacities** as in S5, in the register's words: R-DN1 (in-grid ≤ 190 of 256; outside-grid unbounded; measured 62), R-0068-FIFO (formula; no hardware bound; measured 229), the second and third append guards unreachable before the first (`n_words ≤ n ≤ 320`), the failure permanent.
- **P10 Observation and timing.** None changes (X3). The amendment states it as a Consequence with the evidence, and states what the poison test cannot show.
- **P11 The check.** R12 (const record), R13 (the ring's single writers and the one guarded read), R14 (release order), the merge named, E-PROF restated with a structural expiry (the macros empty without `-DAM_ENGINE_PROFILE`, `am_engine_profile.h:169-173`; the objects only in the research build, `src/hal/rpi4/CMakeLists.txt:94`), F4 removed.
- **P12 Alternatives for the ADR:** the record **copied** to Denise at the close (measured +0.14 %; rejected: it duplicates what immutability already gives and hides the writers); the row **copied** by the bus before `on_line` (≈ 0 cost; rejected for one core: the lend with a named release is the ratified reading, as A2 D3 of ADR-0068; needed only when the sink leaves the core — R0528); a **seqlock or epoch** on the ring (the cores' problem, R-DN4); **hashing the row** (Q1); a **numbered ADR** (P1).

## The Gate Model Policy decision (rule 10: once, here)

**Sonnet for Gates 0–5; no escalation of Gate 2 or Gate 3.** Why, in S11: no new machine or CPU state; amendment-sized; the equivalence already measured. **Recorded re-decision triggers** (rule 13, second bullet; rule 14: returned to Francesco, escalating that finding only): (i) Q1 answered *yes* — a hash change is a machine-level observation and baseline move; (ii) the blind Gate 2 returns a blocking finding on §15.6 ownership; (iii) Gate 1 finds that P6 needs new bus or machine state. The independent blind Gate 2 stands; if the orchestrator runs it on a stronger model (as for R0529) that is a rule-14 deviation recorded in the release's documents.

## The evidence plan (S9)

| | what | where |
|---|---|---|
| **Oracle** | `acceptance.sh`: frames and progress at ε = 0, two runs identical at every barrier, on the three titles | R0517's instrument |
| **Build-to-build identity** | `--rows` and `--barriers` of R0526's exporter `cmp`-equal to those of `build-r0529/refexport_new` on the three titles (Gate 0's X3 is the pre-ratification instance) | `docs/gate4/` |
| **T-IMM** | every closed record equal to a byte copy taken at the close, at the instant both consumers have passed it; host and deferred schedules, pools 64 and 8, resets from `on_frame`, k-line steps | R0526's `tests/host/` |
| **T-SPSC, T-LUT, T-CONT, T-REENTRY** | the ring's protocol; the table against the builder (64/64); the six existing suites (nine call sites) that continue a record, unedited; a sink that resets from `on_frame` | same |
| **T-POISON** | rows poisoned after `on_line`, closed records poisoned after both consumers — **supporting evidence, never the audit** (it cannot see order or stores on one core) | same |
| **Structure** | `check_component_observation.sh` rows (7) amended, R12–R14, a mutation runner; the amended assertions of S9.3; `verify` 0 `[FAIL]`; both images 40/0 | as R0524–R0529 |
| **Orchestrator mutations** | a store into a closed record (T-IMM, R12); release before `on_line` (R14 alone); the table edited by one bit (T-LUT, the Oracle); the overflow guard removed (T-SPSC) | Gate 4 |
| **Cost** | the host figure of X2 repeated on the committed tree; the board's is R-DN6's and not claimed | Gate 4 |
| **Board** | none owed (S10); Q2 | Francesco |

## Gate 0's questions: two decided here, two carried to the ratification (2026-10-05, the orchestrator)

- **Q1 (a Denise output digest in the barrier hash): decided — no, not now.**
  The rows are already compared exactly by the Oracle at ε = 0 on every
  title; a digest costs 5.5 % (word-wise) to 33 % (byte-wise FNV) of host time
  and would move AMBAR2's group continuity and every recorded barrier hash (the golden manifests carry none and are unaffected, S8). R-IC-ORACLE keeps
  the question for the release that moves Denise to another core.
- **Q2 (R0526's own board comparison): decided — none now.** The board's
  computation is byte-identical by the host evidence (rows and the full
  barrier hash equal to HEAD, also with the source poisoned after release);
  both images get the 40/0 check; if the batched sitting has room, R0526's
  hash image joins R0529's (one kernel, about six minutes), otherwise not.
- **Q3 (both capacities as stated, with an overflow that stops the machine
  permanently) and Q4 (the engine-profile hooks, E-PROF):** these shape the
  amendment's text and go to Francesco with it, each explained.

## Gates

| gate | state |
|---|---|
| 0 | **DONE 2026-10-05** — the findings and positions above; `docs/gate0_research.md` (S1–S13), `docs/gate0_scratch/` (X1–X5), logs `logs/r0526_*` |
| 1 | **DONE 2026-10-05 (Sonnet)** — **Amendment A1 to ADR-0066 drafted PROPOSED, revision 1** (`docs/adr_0066_a1.md`: A1.D1–D8 as normative text — the record immutable from its close, its six writers named and the cursor Denise-owned and keyed by serial; the row ring as two single-writer counters, `peek`/`release`, `pop` removed, a full ring a latched error (G2 in); the slot-return predicate stated once, both guards pinned; the complete list of cross-unit reads and the one flag read at `bus_den_process`; the table a constant expression; the capacities with their derivations and the permanence of the failure; G4's header text in, G3 out; the Amends quoted — 17, machine-checked against the sources —, the alternatives, the register with owner and trigger for every row, **Decisions Q3 and Q4 in plain sentences with a recommendation**, and a note that Q1 and Q2 were decided at Gate 0) and **the specification `specs/denise_record.md`** (data and function changes; the seven differences from the prototype, D-1…D-7; every amended guard assertion with its current and new text — **including M22 of R0524's frozen mutation runner, amended where it lives because a ratified rule removes F4's exception**; check rows (7) and (8), rules R12–R14, E-PROF's structural expiry, **41 + 8 mutants and 5 controls**; tests **T-IMM, T-SLOT, T-SPSC, T-FULL, T-CONT, T-LUT, T-REENTRY, T-POISON, T-DIFF** and the cost script; Gate 4 acceptance; the optional board step). **Additions to this document's plan, declared:** T-SLOT and T-FULL (the slot-return and flag-read pins), R12 also in row (8) (Paula's unit; her TEST-ONLY writer `am_paula_test_append` joins the six writers), R14 (b) (the two slot guards' text), the check header re-lettered to the register's. **Gate 1 corrections to Gate 0:** four stores by Denise, not five; `replayed_serial` is written and read by no code; the check's header lettering of R-IC-OBS-X differs from the register's. **Re-decision triggers (i)–(iii): none fired** — P6 needed no new bus or machine state (A1.D3), Q1 is decided no. The blind Gate 2 is next |
| 2 | independent **blind** Gate 2 (Sonnet by default; the defect classes to expect, from R0524–R0529: wrong citation ranges, a claim of "L1" that is L2, an undisclosed divergence from HEAD, a Manifest section not reconciled, Amends incomplete, a register row without owner and trigger, a pinned reference in the wrong release); then Francesco's ratification (§6.3) |
| 3 | implementation and tests; T-DIFF is X3 run as a test; amendments of S9.3 where the assertions live |
| 4 | host: acceptance, build-to-build identity, `verify`, both images 40/0; board: Q2 |
| 5 | freeze; A-0067-BACKEDGE (Denise), F4, R-IC-OBS-X (b) close; R-DN1, R-0068-FIFO restated; E-PROF restated |

## Register rows

| row | action here |
|---|---|
| **R-DN1** | restated (S5.1): in-grid ≤ 190 of 256, margin 66; outside-grid unbounded by hardware; failure permanent (G3); **stays OPEN**, trigger unchanged |
| **R-0068-FIFO** | restated (S5.3): no hardware bound, the formula, 4,095 lines ≙ 64 free slots a line for the full blit; failure permanent; **stays OPEN**, trigger unchanged |
| **A-0067-BACKEDGE** (Denise) | closes at the freeze (P5); Paula's part stays R0527's |
| **R-IC-OBS-X** (b), (c for Denise) | (b) closed by R12; (c) restated for Denise (R13); (a), (d)–(h) untouched |
| **R-IC-ORACLE** (Denise's output) | decided here (S8): not hashed (Q1); the trigger for Denise is consumed; Paula's part stays R0527's |
| **E-PROF** | kept, restated with a structural expiry; owner *Components on Cores* from the freeze (the counters are a shared write the day Denise runs elsewhere with the instrument built in) |
| **F4** (named exception) | closes with the objects |
| **R-DN4** | carried: the ring's and the queue's depth on cores |
| **R-DN-RING** (new) | G2's silent drop; opened and closed in this release (P4) |
| **R-DN-FLAG** (new) | G3: the capacity flag is terminal, no recovery short of re-initialising; owner the milestone; trigger a sitting or harness that reaches `AM_ERROR_CAPACITY` and needs to continue (today none: the board stops) |
| **E-IC-CITE** | no ratified citation drifted in this area; G4's header text corrected in the code change |
| the rest | untouched |

## Questions (genuinely Francesco's; none blocks Gate 1's drafting)

- **Q1 — Fold Denise's output into the barrier hash?** *Explanation:* today the machine's fingerprint at each line covers what Denise is *fed*, not the picture she produces; on the PC her pictures are checked against the golden at ε = 0, on the board no automatic comparison sees them (you do, by eye). Adding a picture fingerprint to the machine's own would let the board comparison catch a Denise error too — but it changes every fingerprint ever recorded, both board images, the comparison tool, and costs from +5.5 % (fast hash) to +33 % (the project's usual hash) of PC run time; and because the board runs the same C source for Denise as the PC, the only errors it could add are compiler or memory faults. **Recommended: no, now.** If you want it, the right place is a picture fingerprint in the *screen sink* (R0528), which leaves the machine's fingerprint alone. *Yes* sends Gate 2 to the stronger model for that part (re-decision trigger i).
- **Q2 — Does R0526 get its own board comparison?** *Explanation:* both board images are rebuilt and must pass the boot check (40/0), but nothing the board computes changes, so by the rule you set (a comparison when a release changes what the board computes) none is owed; and every later image contains this code, so R0528's comparison covers it. The pending R0529 sitting is one kernel and about 12 minutes; R0526's comparison would add **a second kernel and about six minutes** to that session. **Recommended: none now.**
- **Q3 — Accept the two capacities as they stand, with an overflow that stops the machine for good?** *Explanation:* the register lists (a) writers *outside* the Amiga's slot grid — a test or the board stacking register writes at one instant — which no hardware rule bounds, and (b) the longest single instruction, a full-size blitter run that can last thousands of lines (the Amiga gives no upper bound: the Copper outranks the blitter, AHRM node012B, and ADR-0036's Liveness note calls the span unbounded). The design stops the machine with a capacity error if either is exceeded, and no code clears that error; in the three titles the largest figures are 24 % of the first and 5.6 % of the second. **Recommended: accept both as stated** (they stay OPEN with their triggers); a recovery path would be a new row (R-DN-FLAG) and its own decision, not this release's.
- **Q4 — Keep the engine-profile research hooks in Denise?** *Explanation:* the PMU profile build (`-DAMINDS_ENGINE_PROFILE`) counts cycles per engine, Denise's included, through one global; it is absent from every shipped image and every host link, but it is the one thing that keeps a named exception in the check, and it becomes a real shared write when Denise runs on another core. **Recommended: keep** (the instrument is yours to retire; nothing in R0526 needs it removed); if you retire it, E-PROF and Denise's profile macros are deleted in the same release and the exception closes.

*A note, not a question:* the amendment's lend of the ring slot to the sink for the duration of the call, and the record's reservation until both consumers have passed it, are the **lending reading** of Manifest §15.6 that you already ratified for the disk (ADR-0068 A2, Decision 3); the amendment cites it and does not reopen it.

## Limits and inferences

Stated in `docs/gate0_research.md` S13: the 190-entry bound rests on the AHRM nodes quoted and was not audited against the model's own cycle charging; the FIFO's threshold arithmetic is on the AHRM slot table; every cost figure is the contended development host's and the board's is not measured; the poison test's limits (S6); no board image was built; sizes and the Gate-model decision are [inferred]. The Kickstart ROM and the ADFs were read in place by the exporter only; nothing was printed or copied.
