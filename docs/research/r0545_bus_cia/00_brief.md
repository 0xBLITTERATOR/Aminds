# R0545 — Research: optimising the bus process and the CIA — the brief

**Opened 2026-10-14, on Francesco's instruction.** **Research (Roadmap §6): no
Gates, no Freeze, may fail, may be discarded.** It changes no `src/`, writes no
ADR, makes no Roadmap edit and no Manifest edit. Its precedent in form is the
Deterministic Temporal Parallelism track (`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md`,
`docs/research/dtp/00_brief.md`); this is one release, not a track.

Model and effort, stated as the settings show them (CLAUDE.md, No Magic): this
research ran on **Sonnet 5.5** (`claude-sonnet-5-5`), the model the invoking session
set. `.claude/settings.json` carries a `permissions` block only (no `model`,
`fallbackModel` or `effortLevel` key), so **no effort level is configured by any
file I read and I claim none**. No fallback was observed.

## 1. The request, verbatim (Francesco, 2026-10-14)

> "Avvia una release di ricerca per valutare l'ottimizzazione del processo bus, e della CIA. Tenendo conto che non siamo più cicle exact."

## 2. The framing, as the session told him

(Written here so the record carries what the question was taken to mean. It is the
session's reading of Manifest v2.1, not a new rule.)

Under Manifest v2.1 §17.2–17.3 the **bus process still runs the Frozen Reference's
colour-clock loop whole inside the line**: the 68000, the Copper, the Blitter,
Agnus's arbitration, the audio and disk DMA, the drive, the serial port and **the
CIAs** are cycle-exact inside the bus process. Only Denise, Paula's output,
presentation and the HAL-side models' host-facing halves are line-granular. The
Oracle bar is ε = 0 against the Reference, together with scanline determinism
(§4.4).

- **Optimisations may change *how* the bus process computes** — event-driven or lazy
  evaluation, fast paths, batching, data layout, branch structure. They may **not
  change *what* any guest-visible state is at any point a guest program, a DMA channel
  or a chip can observe.**
- This research must **identify where "line-granular" already gives freedom, if
  anywhere inside the bus process, and say precisely what freedom v2.1 grants and
  what it does not.**
- If any candidate would need a relaxation of ε = 0 or of cycle-exactness, it is
  listed **separately** as *requiring a Manifest change that is Francesco's alone*.
  **No such relaxation is recommended silently.**

"Non siamo più cycle exact" is therefore read, here, as **"the Manifest no longer
requires the bus process to *be computed* the way the Reference computes it"**
(§4.4's parenthetical) — **not** as "the bus process may be approximate". Whether
that reading is Francesco's is the first question to him (`q_domande.md`, Q1).

## 3. What was read

Manifest v2.1 §4.4, §4.5, §7.2, §7.3, §13.5, §17.2, §17.3, §17.6, §17.8 and the v2.1
revision entry; Roadmap v2.1 §6 and §9B; `COMPONENTS_ON_CORES_MILESTONE_STATE.md`;
R0537's line profile (`releases/R0537_Line_Profile/docs/gate4_board_sitting.md`);
R0542's sitting (c) captures (`releases/R0542_Denise_Core1_Board/tests/target/sitting_c/`)
and `gate4_board_sittings.md`; R0540's Reference baseline; R0544 Gate 0
(`releases/R0544_Cores_Acceptance/docs/gate0_research.md`); R0532 (window copy and
`memcpy`) and R0460 (layout lottery and the PMU instrument) as earlier performance work and
precedent for method; the earlier host/board profiles in `research/` and
`docs/research/` (`2026-09-21_performance_evaluation.md`,
`optimisation_milestone_proposal.md`, `research/Platform_Output_Cost/pmu_profile.md`,
`research/PGO_Layout/findings.md`); and the code: `src/machine/am_bus.c`,
`am_machine.c`, `am_chipset.c` (the tick), `am_cia.c`, `am_memory.c`, `am_cpu.c`,
`am_timing.c`, `include/aminds/am_cia.h`, `am_engine_profile.h`.

## 4. Research questions

- **RQ1** What exactly does Manifest v2.1 grant a release that works *inside* the bus
  process, and what does it withhold? Is there any freedom that "line-granular" gives
  *inside* it?
- **RQ2** Where does the bus process's time go — by component — on the acceptance set,
  on the host, and (from committed captures) on the board?
- **RQ3** How is the CIA stepped, how much does it cost, and how often does anything
  *observable* happen in it?
- **RQ4** Which optimisations are available, with what expected gain, what ε = 0 risk,
  what proof, what interaction with the cores schedule and the hash images, what size,
  and does each need an ADR?
- **RQ5** For the most promising one or two: does a prototype hold ε = 0 on the three
  titles, and what does it gain?
- **RQ6** Is any of it worth doing, in what order, and is there anything that would need
  a Manifest change?

## 5. Method, and the rules this research ran under

- **Host measurements** on the repository's host (a QEMU VM on Apple Silicon,
  `Vendor ID: Apple`, 4 vCPU, gcc 14.2, `-O3 -DNDEBUG`, no LTO; `perf` and `valgrind` are
  not installed and `perf_event_paranoid` is 3). With no `perf`, the profile is a
  **PC sampler** written for this research (a timer signal records the program counter;
  `addr2line -i` resolves inlined callees to their source lines), because the
  participants are inlined at `-O3` and only a line-resolved profile separates a
  participant from the dispatch that calls it (the R0500 method finding,
  `PLATFORM_INPUT_MILESTONE_STATE.md:105`). A lean harness runs the machine the way the
  board does — `am_machine_step`, both sinks attached, the presentation log started, no
  line/barrier hashing — so the exporters' own hashing (27 % of `refexport_new`'s
  samples) is not mistaken for the machine.
- **Board evidence** is mined from committed captures only (R0537's `[LP]` classes,
  R0542 sitting (c)'s `[CK]` lines and `pmu:` fields). **The board was not touched.**
- **Host shares are not board units** (Roadmap §9B *Components on Cores* acceptance: the
  speedup "is measured in board units against the Frozen Reference baseline — never as a
  host share converted"). Every host figure below carries the label **[host]**; where a
  board figure exists it is labelled **[board, committed capture]**; where I convert, it
  is labelled **[estimate]** with its basis.
- **Prototypes** lived in a scratch copy of the tree at
  `/home/francesco/projects/r0545-scratch/` (a `git archive` of `main` at `6e8fe37f`,
  outside every repository), and are deleted. Their patches and results are recorded here
  as text (`evidence/`). ROM and ADFs were read in place and never copied or written.
- **Equivalence evidence** used the repository's own instruments: `refexport` (the Frozen
  Reference) and `refexport_new` (the scanline machine, serial schedule) with `--rows
  --audio --barriers --barrier-groups`, and `oracle frames`, `oracle audio`, `oracle
  barriers` — the form of R0541's `oracle_cores.sh`. `--barrier-groups` hashes the whole
  machine (CPU, chipset, **both CIAs**, drive…) at **every line barrier**, which is strictly
  stronger than the Oracle's rows-and-audio output.
- **Evidence classes** (the DTP track's, brief §19): **MEASURED / DERIVED / INFERRED /
  ESTIMATED / HYPOTHETICAL**. A claim in `01_findings.md` carries one.

## 6. Excluded

Any `src/`, `include/`, `tests/`, `tools/`, `docs/adr/` or `reference/` edit; any board
sitting; R0543's branch and files; R0544's files; any commit, push or tag; any proposal
to relax ε = 0 (see §2 — if one is needed it is *listed*, not recommended).
