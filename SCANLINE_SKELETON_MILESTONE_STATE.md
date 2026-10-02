# SCANLINE SKELETON MILESTONE — Persistent State

**Read this file first.** It is the resumption point for the active
milestone. Non-normative: where this file and the Manifest, the Roadmap
or an ADR disagree, **they win** (§11.1) — fix this file.

**OPENED 2026-10-01 at Gate 0**, the third milestone of Roadmap v2.0 §9B,
after the Perceptual Oracle milestone met its acceptance. **Both predecessors
were CLOSED by Francesco on 2026-10-02**; their open rows are carried below. Predecessors:
`PERCEPTUAL_ORACLE_MILESTONE_STATE.md` (the instrument this machine will be
judged by; it leaves ε and the event traces to this milestone),
`FROZEN_REFERENCE_MILESTONE_STATE.md` (the Reference at `8aa205e5`, tree
`reference/`, golden output in `golden/`).

## What to read, and in what order

1. `Aminds_Development_Manifest_v2.0.md` §17.2–17.3 (the scanline as
   execution quantum; the barrier contract: line-start state, the
   in-line schedule Copper → CPU → Denise one behind, what a component may
   observe, the blit's provisional start at the barrier, positioned
   writes and interrupts, the merge and its tie-break, the one cross-core
   wait, the budget's two dimensions), §18.3 (the per-line budget), §20.3
   (debt), §20.4, §17.6 (disclosed approximations), §17.8 (what the Oracle
   expects: `F field line bound` and `A field line` event traces).
2. `Aminds_Strategic_Roadmap_v2.0.md` §9B *Scanline Skeleton*: one core,
   deliberately; starts from a copy of the Reference's code; replaces the
   per-clock stepping with the line loop, the per-line budget and the
   barrier merge; **its Gate 0 sizes it honestly rather than calling it a
   removal**. Acceptance: *Workbench 1.3* boots and passes the Oracle; a
   repeated run is identical at every barrier.
3. The DTP research (R0485–R0494, R0499): who observes whom — the
   publication each component owes at the barrier — and the slack map
   the scanline came from (`docs/research/dtp/00_brief.md` and the
   releases' own `docs/`).
4. `docs/adr/` — the Reference's record stands and is **not** the new
   machine's: every per-slot decision (ADR-0015, 0016, 0036 among them) is
   Reference-only by R0502's classification; the new machine's
   architecture takes **new ADRs**, each with a blind Gate 2 and
   Francesco's ratification before implementation (§6.3).
5. `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`.

## The objective, from the Roadmap

The new execution model on one core: the line clock, the barrier and its
publication rules, the per-line DMA budget from display mode and DMA
state, the Copper's exact horizontal position, the 68000's estimated write
positions from its own budget. Single core: the model is proved, not the
parallelism.

## Standing constraints that bind every release here

- The Reference (`reference/`) is never edited. The new machine is
  developed in `src/machine` (Manifest §2.3.2) — which today still *is*
  the Reference's code byte for byte; the first release that changes it
  is the first line of the new machine, and `check_reference_frozen.sh`
  keeps the two apart.
- Architecture before implementation: the barrier/merge, the budget, the
  estimated position and debt, the blit start, Denise one behind, the
  event traces — each an ADR ratified before its code (§6.3).
- Every release ships with the Oracle's verdict on *Workbench 1.3* against
  `golden/workbench_13` (and on the other two titles, reported, not yet
  required), and with the determinism check (two runs, identical rows and
  audio at every field).
- ε (the CPU's relative line-time estimate error) is derived in this
  milestone, written down, and given to the Oracle before any verdict on
  this machine is a verdict.

## Gate 0 — sizing the rewrite

`releases/R0516_Skeleton_Gate0/R0516_Skeleton_Gate0.md`: the spine measured (73k lines kept, 5–8k rewritten, 2–3k new), the seven decisions named, 1–3 first.

## Release ledger

| release | scope | state |
|---|---|---|
| **R0516** | Gate 0 of the milestone: the Reference's spine sized (eight per-CCK engines, the grant loop, 619 bus-coupled CPU sites), the seven ADR-level decisions named, their order fixed (line loop and barrier; per-line budget; CPU line time, position and ε — then Copper, Blitter, interrupts, traces) | **GATE 0 OPEN** — ADR-0063/0064/0065 drafted; blind Gate 2 attempt 1 FAIL (8 blocking, all accepted, `docs/gate2_blind_review_1.md`); Erratum E1 ratified 2026-10-02; attempt 2 FAIL (4 blocking), attempt 3 FAIL (3 blocking, 20 of 27 prior findings met) — `docs/gate2_blind_review_{2,3}.md`; attempts 4 and 5 FAIL on the same mechanism (the nasty-off slot split from line-start state; reports verbatim, all findings accepted) — Francesco chose A (2026-10-02); attempt 6 FAIL — **the pair sound**, the error model not — **Francesco chose A2 and confirmed the restatement (2026-10-02)**: Manifest v2.1 and Roadmap v2.1 drafted (`docs/manifest_v2_1_covering_note.md`), attempt 7 FAIL on four fixable points (the drive into the bus process — one change to his confirmed reading, reported; the line loop on instruction boundaries; leftover sentences; citations), all applied; attempt 8 FAIL on three fixable points (the HAL-side models' steps at the barrier — one more narrowing of his reading, reported; Paula's split in the Manifest; citations), all applied; attempt 9: **"the design is sound and complete"**, FAIL on two text fixes (§15.6, one citation) and seven conditions, all applied; attempt 10 **PASS WITH CONDITIONS** (no blocking finding; seven conditions, all applied as **revision 11**) — **Manifest v2.1, Roadmap v2.1 and ADR-0063/0064/0065 revision 11 are before Francesco for ratification**; the release document carries the Gate 2 table and the decisions restated under v2.1 |

## Register — the rows this milestone owns

| item | state | owner / trigger |
|---|---|---|
| **R0516-DEC — CPU and Blitter: one process or two** | **A chosen by Francesco 2026-10-02** (one process); Erratum E2 proposed, ADR revision 6 drafted | closes at his ratification of E2 |
| **R0516-DEC2 — the bus process or the pair alone** | **A2 chosen 2026-10-02, restatement confirmed; v2.1 drafted and passed its tenth blind Gate 2 with conditions**; two narrowings of the confirmed reading reported (the drive inside the bus process; the HAL-side models' machine-facing steps at the barrier) | **A2 chosen 2026-10-02, restatement confirmed, v2.1 drafted** | closes at his ratification of Manifest v2.1 |
| **E-17.3** — Manifest §17.3's self-inconsistency on Denise's lagged publications and `CLXDAT` (B7) | **CLOSED 2026-10-02 — Erratum E1 ratified, reading (i)**: barrier N+1 takes Denise(N)'s publications first; a state-changing read clears only the bits it returned | applied in the Manifest in place |
| **ε** — the compared machine's stated relative error of its per-line time estimate (Oracle, R0515) | to derive | owner: this milestone; trigger: the CPU budget ADR |
| **O-AUDIO-DMA** (from the Oracle milestone) | open | owner: this milestone; trigger: the new machine's trace exposes channel streams |
| *carried from the Reference (closed 2026-10-02)*: **R0510** present at vblank / 50 Hz | **R0510-A DONE 2026-10-02** (50 Hz: the beat gone); **R0510-B NEGATIVE the same evening and WITHDRAWN as default** — the sitting showed the top band worse, tearing inside the picture and the picture 0.77 s behind the music; the counters name two structural causes (a machine step can last 14 ms, so an in-loop poll misses the vsync by up to a field; the firmware's vsync tag returns ≥ 1.5 ms after the sync) — `r0510c-bench` (`AMINDS_VSYNC_ALIGN` OFF, 874,188 B, boot check 40/0) restores R0510-A for every sitting; **PARKED at Gate 0**: an asynchronous flip needs a timer interrupt (GIC source ruling, or the legacy routing to verify in the datasheet) or the cores — Francesco's choice (`releases/R0510_Present_At_Vblank/R0510_Present_At_Vblank.md`) | owner: the author for R0510-B's Gate 0 and build; Francesco for its sitting |
| *carried*: **R0472** joystick Gate 4 | open release | owner: Francesco — a sitting with a USB gamepad, or abandonment |
| *carried*: **R-PT8**, **R-WB1** | board findings | owner: Francesco — sittings |
| *carried*: **`docs/adr/REFERENCE_SCOPE.md`** | **RATIFIED 2026-10-02** as guidance | closed |
| *carried*: **R-BL-IDLE** and the Reference's residual register | held | read in `FROZEN_REFERENCE_MILESTONE_STATE.md` and `PLATFORM_INPUT_MILESTONE_STATE.md` |
