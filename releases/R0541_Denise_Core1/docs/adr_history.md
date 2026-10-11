# ADR-0080 - Gate 2 history and the ratification

The release-local draft is `docs/adr_0080.md` (revision 2.1, commit `230f055f`; revision 2 at `2e9e0694`; revision 1 at `0f928a06`). `docs/adr/0080-denise-replay-on-core-1-cores-schedule.md` was created at the ratification (2026-10-11) together with the amendment and annotations of "Amends / Annotates"; the draft is history (banner added). Precedents: `releases/R0540_Cores_Allocation/docs/adr_history.md`, `releases/R0539_SMP_Flip/docs/adr_history.md`.

**Rule-14 note (model).** Gate 0 and Gate 1 (revisions 1, 2 and 2.1) ran on **Sonnet 5.5** (`claude-sonnet-5-5`; Gate Model Policy rules 10, 11 and 13); Gate 2 attempts 1 and 2 ran on **Opus** (configured effort high), by Gate 0's recorded escalation decision (Gates 2 and 3 on Opus) and Francesco's "Q6 Opus"; the recording of the ratification ran on Sonnet 5.5. No fallback was observed. **Gate 3 is next, on Opus, on branch `r0541-gate3`.**

| attempt | revision reviewed | verdict | what changed in response |
|---|---|---|---|
| 1 (blind, Opus, 2026-10-11) | 1 (`0f928a06`) | **FAIL** on B1 (O1's once-per-field wait targets only the wrap record; the exporter closes the field after the step, so post-wrap rows split by core 1's progress: run B 789/147 serial against 624/312); C1-C8, N1-N10 (`docs/gate2_review_attempt1.md`, evidence `docs/gate2_attempt1_evidence/`) | revision 2 (`2e9e0694`, Sonnet): B1 the wrapping step's wait targets every record closed in the step (D7.4; run S added; mutant 23; A-Q2 raised for Francesco); C1 the host's deadline rule on the worker's CPU-time clock (D10.6); C2 drain-window and quiesce waits; C3 the lend stays on core 0 (D3.6); C4 the suite under `ulimit -s 65536` with a negative control; C5 the four-channel recipe; C6 four additions listed; C7 `[BF]` by on_frame ordinal; C8 Gate 0 annotated; N1-N10 |
| 2 (blind, Opus, 2026-10-11) | 2 (`2e9e0694`) | **PASS WITH CONDITIONS**; no BLOCKING; B1 closed (reproduced 789/147, 390/234, parked; partial-replay seeds identical); ADR-0079 D2.6 (f) (1)-(8) all MET; R-Q3-RETURN does not fire; item (7)'s board deferral accepted if ratified as Amends row 16; C-A..C-F, N-1..N-15 (`docs/gate2_review_attempt2.md`) | revision 2.1 (`230f055f`, Sonnet): text edits only; C-A the watchdog's classification (D10.6 (d)); C-B `am_bus_present_window` refused once cores exist (waits nine -> eight), so ADR-0072 D3 and frozen check R16 (b) stand; C-C the two `sizeof(am_machine_t)` pins of `tests/machine/test_disk_drive.c` amended under ON only; C-D link-time `--wrap` for the delay and `rcm`; C-E A-Q1 (i)-(xliv) with Amends row 16 as (xli); C-F counts; N-1..N-15; the Italian page `docs/a_q1_domande.md` |

## Francesco's decisions

- **Gate 0's questions Q1-Q6, 2026-10-11:** *"R0541: Q1 S1, Q2 O1, Q3 a, Q4 a, Q5 sì, Q6 Opus."* (`R0541_Denise_Core1.md`, "Francesco's answers").
- **The ratification, 2026-10-11:** *"A-Q2: (a); A-Q1: sì a tutti i gruppi."*

## Ratification

Ratified by Francesco on **2026-10-11** with the words **"A-Q2: (a); A-Q1: sì a tutti i gruppi."** (as received), on revision 2.1 (commit `230f055f`), through the Italian page `docs/a_q1_domande.md`. They ratify:

- **A-Q2 = (a):** O1 is confirmed with the corrected wait target: at the end of a wrapping step core 0 waits for the replay of every record closed in that step (D7.4). Option (b), O2 (rows stay late; consumers partition by stamp), is not taken.
- **A-Q1: every group, (i)-(xliv), none struck.** That includes **(xli), Amends row 16**: ADR-0079 D2.6 (f) item (7) is met for the host by D10.6 and, for the board, deferred to R0542's K-image worst-field reading. A worst replay above 1 ms is a defect; Delta is raised until the margin is back to at least 100; a `FATAL` on a legal program in any sitting still returns Q3 to Francesco.

**It is a ratification of the text, not of any code or measurement.** The mechanism, the amended frozen assertions (`tests/machine/test_disk_drive.c:1405`, `:1417`, under ON only), E-LPROF's deletion and the proofs are Gate 3's and Gate 4's; sittings (b) and (c) are R0542's and Francesco's alone.

**Where it was applied** (local, not committed, not pushed, not tagged, at the time of writing): `docs/adr/0080-denise-replay-on-core-1-cores-schedule.md` (created: Status, the answers resolved inline, "Considered, not chosen", the ratification section); `docs/adr_0080.md` (banner); the **amendment** in `docs/adr/0066-*` (D3, two sentences: Amends row 1); the **annotations** in `docs/adr/0066-*` (the ADR-0069 amendment at D3, D4, Amendment A1, D2, R-DN4), `0069-*` (R-SK7-CORES), `0063-*` (D1), `0067-*` (D3, C-0067-CORES), `0070-*` (D4), `0072-*` (D2, A1.D3), `0074-*` (D8), `0075-*` (D5), `0076-*` (D2.6), `0077-*` (D4) and `0079-*` (D2.6 (f) item (7), D2.12, D10, D11); the Gates table and a section of `R0541_Denise_Core1.md`; the ledger rows and the register rows of `COMPONENTS_ON_CORES_MILESTONE_STATE.md`; `CLAUDE.md` item 1 (it stated R0541 "at Gate 0"). **Not done, by design:** `src/`, `include/`, `tests/`, `tools/`, `reference/`, the root `CMakeLists.txt`, the Manifest, the Roadmap.

## Gate 4 and the freeze (2026-10-11)

Francesco, on `docs/gate4_host_validation.md`, as received: **"R0541 Gate 4: 1 accetto, 2 accetto, 3 registra"**. No ADR text changes. (1) The B12 narrowing (CS7 replaces it; M37 of `mutate_smp_bar.sh` an accepted survivor) is accepted. (2) `rcm` exit 5 on a VM is the expected host result of D10.6's reading rule; the real reading is R0542's K-image worst replay against 1 ms (R-K-WORST-REPLAY). (3) The per-commit `verify` deviation of commits 2, 3, 4 and 8 is recorded. R0541 is FROZEN and merges to `main` with the default images byte-identical (ADR-0080 D1.4); R-DN4, C-0067-CORES, R-SK7-CORES, R-PRES-DEFER and R-DENISE-ALIGN close as the ratified text said they would.
