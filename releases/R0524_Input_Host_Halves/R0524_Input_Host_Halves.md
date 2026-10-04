# R0524 — Independent Components: the HAL models' host-facing halves (keyboard, pointing), and the observation audit

**Model in force for this step: Sonnet** (Gate Model Policy default; no escalation: Gate 0 found no new architecture, below). **Gate 0 opened and done 2026-10-04**, the first release of the *Independent Components* milestone's order by risk (R0523, `releases/R0523_Independent_Components_Gate0/`: rank 1, "none, and no power to detect either"). Research only: no `src/`, `tools/`, `tests/`, ADR, Manifest or Roadmap edit; `reference/` untouched; nothing committed. Full evidence, with every sweep and its dispositions: `docs/gate0_research.md` (cited **S1–S9**); one disclosed scratch experiment in `docs/gate0_scratch/` (**X1–X4**). Tree at `0c946746`.

Manifest v2.1 §17.3: the HAL-side models' host-facing halves "gather events for the next barrier"; at the barrier they publish "the events they gathered"; their machine-facing steps run at the barrier. The milestone's acceptance per release: the acceptance set passes the Oracle (ε = 0), and the component observes nothing outside rule (a)–(d) — "a structural check, not a test" (Roadmap v2.1 §9B).

## Result

1. **Amendment A1 to ADR-0068, not a new ADR.** No new observation, no new timing: the same events reach the models at the same boundaries (S3). A new ADR would be owed only if the refusal rule, the capacity or the timing moved; none does.
2. **The split's shape (S2): one hand-off.** The port's pop loop and recovery move into **one `static` function of the host half**, `port_take(port, cursor, &event)`, pulled by the machine half at the boundary; the boundary becomes *tick, hook, `while (take) dispatch`, /KBRST*. One struct, one translation unit, the same field names and public functions (so the tests stay byte-identical); each member carries an owner tag. After it **no word has two writing groups**: R0523's F13 ("written by both halves") is itemised in S1 as five words (`count`, `recovering`, `down`, `reset_pending`, `dev_pending`) and the seven host-owned members the boundary reads.
3. **Bit-identical, tested at Gate 0, not argued (S2.2).** A differential harness (HEAD's port against the patched one, random pushes and boundaries, pushes re-entering from the callbacks) found **0 divergences in about 3 million boundaries** over five queue capacities; two seeded "snapshot at the barrier" variants diverge in 300 of 400 seeds, so the harness sees the one corner that matters. `test_input_port` on the patched file: 41/0, output byte-identical.
4. **C-0068-Q, R-0068-TA, R-0070-TX: triggers not fired** (`in_refused=0` in the R0520 and R0522 sittings, 17,702 fields, 1,613 events; all hash-image counters 0). They stay OPEN with their triggers; **the refusal rule is not changed** (S3). The board has never exercised a refusal; that is disclosed, not repaired.
5. **`tests/check_component_observation.sh` (R-IC-OBS), L1 (S4):** eight rules (reach, receivers, file-scope state, per-member owner, named self-expiring exceptions, bare globals, function-local state, port access), nine rows: the board's C1/C2 host half and machine half, the board's access to the port, the exporter's `rx_parse_event`, and Denise and Paula folded in as prior art (their TUs checked for what already holds; three named exceptions: Denise's F4 and profile instrument, owner R0526, and the status line's `refused` read, owner R0528). Mutation-tested: 59 mutants of the check and 17 of the two amended assertions (Gate 0's "about 20" was a first estimate; A1 revision 2 and the spec carry the count). What the check does not enforce is stated in the spec and registered as R-IC-OBS-X.
6. **Evidence for a release the Oracle cannot see (S5):** the acceptance run never touches the port (the exporter does not use it), so it cannot move; the stand-ins are `test_input_port`, `test_hal_boundary`, `test_exporter_record`, `test_board_hash` and `test_board_method` T3 (the board's loop on the host with the real `board_hash.c` and port source), all **unedited and passing**, plus a new differential test and the check's mutation runner.
7. **The board image changes; a board comparison sitting is not owed by the letter** (S6): the boot check 40/0 on `r0524-bench` and `r0524-hash` is. The comparison rides the first sitting the milestone owes anyway (R0525's) unless Francesco wants it earlier — his decision, below. **Cost ≈ 0** (S7): +0.95 ns per boundary on the host, ≈ 0.0015 % of board real time.

## What this release will do

1. Split `am_input_port.c` along the existing function boundary with the hand-off of §S2.1; tag every `am_input_port_t` member `[host]` or `[machine]` in the header's comments (10 host, 8 machine; wiring is a class of *functions*, not a tag: machine-owned members are written only at wiring, A1.D1).
2. Add `tests/check_component_observation.sh` (nine rows, eight rules R1–R8) to `verify` (CMake) and its mutation runner (59 mutants of the check, 17 of the two amended assertions); amend, where the assertions live, `check_input_boundary.sh` (4) and `check_board_hash.sh` (5) (the only two guards that fail on the patched port, S2.3).
3. Annotate ADR-0068 D3, D4, D8 inline with A1; update the header comment ("Only `am_input_port_boundary` pops").
4. Add the differential test and the runner under this release's own `tests/host/`.

**Not in this release (Smallest Correct Change):** the refusal rule, capacity (4,096) or type-ahead behaviour; the exporter (it never used the port); `kbd_input.c`, `main.c`, `guest.c`, the bridge; `src/machine/`; any physical (sub-struct) or translation-unit split; the status line's `refused` read (`main.c:2091`, R0528's classification); disk I/O (R0525).

## Gate 0 findings (2026-10-04)

- **G1 — the host half reads no machine data and never did** (S1.2): the three TUs hold 0 reads of machine state and no machine identifier outside the boundary's `am_machine_t *machine` parameter (the /KBRST reset, `am_input_port.c:286`). The input part of **A-0068-AUDIT passes**.
- **G2 — what is shared is the refusal bookkeeping** (S1): `count` and `head` (queue occupancy), `recovering`, `down`, `reset_pending`, `dev_pending`. The machine half reads and clears them at the boundary (`am_input_port.c:232-280`).
- **G3 — the recovery is the host half's publication**: a function of host-owned bookkeeping only. Moving the loop that walks it to the host side is what makes the data separable without changing a single call the models receive.
- **G4 — pull, not snapshot.** D3/D4's semantics are pull semantics (the queue's length fixed at the boundary's start, the head advanced before each call, the flag cleared when the queue is exhausted): a snapshot at the barrier differs when a callback pushes (the T11 (a) case), and the harness shows it (S2.2). The hand-off is therefore an iterator with a cursor owned by the machine half.
- **G5 — two guard assertions pin the boundary's text** and move with it (S2.3); nothing else in the tree does.
- **G6 — the Oracle and the acceptance run cannot move** (S5); the evidence is the exporter-side and port-side suites, unedited.
- **G7 — the check is expressible in grep** (S4): receiver census per function, owner tags per member, named exceptions that fail when stale; `check_hash_coverage.sh`'s struct parser needs one extension (function-pointer members).
- **G8 — the exporter needs nothing**: its host half is `rx_parse_event`, a pure function of its arguments (S1.6).

## Positions the amendment starts from (draft outline of A1)

*Amendment A1 to ADR-0068 — the input port's two halves and their one hand-off.* Status line: proposed; ratification Francesco's (Manifest §6.3).

1. **Context.** §17.3's host-facing halves gather and publish; ADR-0068 D3/D4 built the publication (the queue) and left both halves in one object whose five bookkeeping words both write (R0523 F13, S1).
2. **Decision.** (a) The port's members are partitioned by owner: *host* (`q`, `tail`, `head`, `count`, `refused`, `recovering`, `down`, `refused_make`, `reset_pending`, `dev_pending`), *machine* (`kbd`, `ptr`, `observer`, `observer_ctx`, `on_machine_reset`, `reset_ctx`, `record`, `record_ctx`), the machine's being set at wiring; (b) **one hand-off**, `port_take`, yields the host half's publication to the boundary in D3/D4's order — the queue's events (their number fixed at the first pull; each taken and the head advanced before dispatch), then, if a refusal is pending, the flag cleared, then D4's recovery events — through the one dispatch the queue's events use; (c) the machine half names no host-owned member and calls no host function but the hand-off; the host half names no machine-owned member and calls no model; (d) `check_component_observation.sh` enforces (c) as D8's new check.
3. **What does not change** (stated, not argued): the events, their order, the boundaries, the observer and record-sink call sequence, the refusal rule and capacity, the type-ahead limit, the publication record, `/KBRST`'s field granularity. Evidence: S2.2 and the unedited suites.
4. **Amends (inline, annotated):** D3's pop paragraph and "Reach"; D4's "The recovery runs at the boundary, after the queue drains"; D8 check (4) (the boundary's order, and now the hand-off's order) and, with ADR-0070 D9, check (5); `am_input_port.h:10-11`.
5. **Alternatives:** T0 annotate-and-whitelist (the check would pass without separating anything); T2 several pull functions; **P** sub-structs (every test that reads `count`, `refused`, `recovering` changes) and a TU split (four CMake targets; a public symbol) — both left to *Components on Cores*; a **snapshot at the boundary** (differs when a callback pushes, S2.2).
6. **Consequences.** Two guard assertions amended; one new check; ADR-0068 text annotated; the board image changes by a few hundred bytes; cost ≈ 0.
7. **Register.** R-IC-OBS closed at the freeze; A-0068-AUDIT's input part recorded as passing (row open for R0525, R0528); C-0068-Q, R-0068-TA, R-0070-TX open with their triggers; **new R-IC-PORTCORE**: the port is one object on one core; across cores `count`, `recovering` and the recovery words need single-writer counters or epochs (and the status line's read of `refused` an atomic one); owner *Components on Cores*, trigger its Gate 0.

## Gates

| gate | state |
|---|---|
| 0 | **DONE 2026-10-04** — the findings and positions above; `docs/gate0_research.md`, `docs/gate0_scratch/` |
| 1 | **DONE 2026-10-04** (Sonnet) — Amendment A1 to ADR-0068 drafted, PROPOSED (`docs/adr_0068_a1.md`: owner partition 10 host / 8 machine, the one hand-off `port_take`, reach rules, the new check; annotates ADR-0068 D3, D4, D8 and ADR-0070 D3, D9 at ratification only) and the spec `specs/input_halves.md` (ownership table, `port_take`'s contract and stage order, the boundary's body, the two amended assertions, `check_component_observation.sh` rows (1)–(9), rules R1–R8 and 59 + 17 mutants, tests T1–T4, Gate 4 acceptance) |
| 2 | **DONE 2026-10-04: attempt 1 PASS WITH CONDITIONS (C1-C7), applied as revision 2; Amendment A1 RATIFIED by Francesco 2026-10-04** ("Ratifico Aq e Adr-0068"; revision 2, tree `5ce41295`) — the blind review is `docs/gate2_blind_review_1.md`, the history `docs/adr_history.md`; ADR-0068 carries the amendment's clean text and the inline annotations, ADR-0070 D3 and D9 likewise |
| 3 | **DONE 2026-10-04** (Sonnet) — `port_take` and the boundary's new body in `am_input_port.c`, owner tags in the header; `check_component_observation.sh` (R1–R8, 9 rows, named exceptions) 59/59 mutants killed, the two amended assertions 17/17; `test_input_halves` 26/0 (0 divergent seeds of 400; variants V1–V3 killed); the five suites unedited and passing; ctest 197/197; `verify` 0 `[FAIL]`; both images 40/0; orchestrator mutation (BTN/SW swapped in the recovery) killed by `test_input_halves`; deviations in `docs/gate3_implementation_notes.md` |
| 4 | **DONE 2026-10-04** on the committed tree `833de0eb`: R0517 `acceptance.sh` — Oracle frames and progress PASS at ε = 0 on the three titles, BARRIERS identical at 3,993,600 / 3,744,735 / 1,872,000 barriers (`logs/r0524_gate4_acceptance.log`); `verify` 30,359 PASS lines, 0 `[FAIL]`; images rebuilt clean — `r0524-hash` (909,288 B, `e3ee0b4fc0f38f58…`, id `833de0eb…` without `-dirty`), `r0524-bench` (885,996 B, `68a9ebf33634f60e…`), boot check 40/0 each; comparison exporter kept in `build-r0524-cmp/`; cost re-measured on the host: an empty boundary 2.03 → 2.19 ns, +0.15 ns (`logs/r0524_gate4_bench.log`); **board comparison carried to R0525's sitting (R-0524-BOARD)** |
| 5 | **FROZEN 2026-10-04** — R-IC-OBS closed; A-0068-AUDIT's input part recorded PASS, trigger restated (R0525/R0528 Gate 0); R-IC-OBS-X, R-0524-BOARD, R-IC-PORTCORE opened; C-0068-Q, R-0068-TA, R-0070-TX open, not fired |

## Register rows

| row | action here |
|---|---|
| **R-IC-OBS** | closed at Gate 5 (its trigger: this Gate 3), for L1 within the limits registered as R-IC-OBS-X; F16 is not presented as fully closed |
| **A-0068-AUDIT** | input part recorded PASS (G1); the row stays OPEN, owner *Independent Components*; trigger restated (the state file's "its Gate 0" is consumed): R0525's Gate 0 (disk I/O inline) and R0528's Gate 0 (LED, status line, drain) |
| **C-0068-Q**, **R-0068-TA**, **R-0070-TX** | stay OPEN, owner *Independent Components*, triggers unchanged; Gate 0 checked them as ordered: not fired (S3). The refusal rule is not changed |
| **R-IC-ORACLE** | trigger reached (R0524's Gate 4): the Oracle's blindness to input is recorded in S5 with the stand-ins; the row stays with the milestone (R0525's Gate 4, R0526/R0527's Gate 0 remain its triggers) |
| **R-IC-PORTCORE** (new) | see A1's Register: it now also records that a core boundary changes the pull semantics at the T11 (a) corner, so *Components on Cores* needs a new ADR that changes an observation |
| **R-IC-OBS-X** (new) | what the check does not enforce (state through a call, F3, F5, L2, R3's const pointer, R4d's libc calls, the exporter's loader, the board's other reads, the test suites): owner *Independent Components*, trigger each later release's Gate 0 (R0525–R0528); R-IC-OBS closes at the freeze for L1 within these limits |
| **R-0524-BOARD** (new) | the board comparison of the split port, deferred to R0525's sitting: owner R0525's Gate 4 sitting (or an earlier sitting if Francesco asks); not held: stays OPEN, never closed by lapse; a divergence: R0524 reopened by a corrective release under Manifest §28.3 (A1's Register) |
| the rest | untouched |

## The sitting question (decided, not asked)

Gate 0 framed the board comparison's timing as Francesco's question. The
orchestrator decided it (2026-10-04): the split is trace-identical on the host
(about 3 M boundaries, the unedited suites, T3 on the real `board_hash.c`), the
board-specific code is not edited, and a sitting is the project's scarcest
resource — so R0524 freezes on host evidence plus 40/0 on both images, and its
board comparison rides R0525's sitting, which the disk-swap path owes anyway
(register row R-0524-BOARD: owner, trigger and the consequence of a missed
sitting or a divergence are in A1's Register).
Francesco can still ask for a separate ≈ 6-minute sitting. **Nothing needs him
before Gate 2's ratification of A1.**
