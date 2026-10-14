# R0545 — Research: optimising the bus process and the CIA

**OPENED 2026-10-14** on Francesco's instruction (*"Avvia una release di ricerca per valutare l'ottimizzazione del processo bus, e della CIA. Tenendo conto che non siamo più cicle exact."*). **This is Research under Roadmap §6: it has no Gates, no Freeze, may fail, and may be discarded.** It changes no `src/`, writes no ADR, makes no Roadmap or Manifest edit, and nothing it produced is committed. Its precedent in form is the Deterministic Temporal Parallelism track (`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md`, `docs/research/dtp/`, releases R0485–R0499); this is one release and not a track. Identifiers are sequential and permanent (Manifest §10.1): R0545 was assigned when it opened.

Model and effort, as the settings show them: **Sonnet 5.5** (`claude-sonnet-5-5`), the model the invoking session set; `.claude/settings.json` carries a `permissions` block only, so no effort level is configured by any file read and none is claimed. No fallback was observed.

## Objective (one, bounded)

Establish, from the code, the committed board captures and measurements on the host, **what an optimisation of the bus process and of the CIA could be worth, what Manifest v2.1 allows it to change, and how it would be proved exact** — so that Francesco can decide whether to open releases for it, and which, from numbers and not from memory.

## The framing the question was given

Under Manifest v2.1 §17.2–17.3 the bus process still runs the Frozen Reference's colour-clock loop whole inside the line — the 68000, the Copper, the Blitter, Agnus's arbitration, the audio and disk DMA, the drive, the serial port and the CIAs — and only Denise, Paula's output, presentation and the HAL-side models' host-facing halves are line-granular; the Oracle bar is ε = 0 and scanline determinism is a constraint (§4.4). **Optimisations may change *how* the bus process computes; they may not change *what* any guest-visible state is at any point a guest program, a DMA channel or a chip can observe.** Anything that would need a relaxation of ε = 0 or of cycle-exactness is listed separately as requiring a Manifest change that is Francesco's alone, and is never recommended silently. (`docs/research/r0545_bus_cia/00_brief.md` §2.)

## Scope and exclusions

**In:** the colour-clock loop and the CIA model as the code has them at `main` `6e8fe37f`; the committed board captures (R0537 `[LP]`, R0542 sitting (c) `[CK]` and `pmu:`) as evidence of where core 0's cycles go; a host profile of the bus process on the three acceptance titles; a catalogue of exact optimisations with their gain, risk, proof, interaction with the cores schedule and size; scratch prototypes of the most promising, measured and compared at ε = 0.

**Out (explicitly):** any change to `src/`, `include/`, `tests/`, `tools/`, `docs/adr/`, `reference/`, the Manifest or the Roadmap; any board sitting; R0543's branch and files and R0544's files; any commit, push or tag; any relaxation of ε = 0 (listed, not proposed — `01_findings.md` §8); a design for Denise, Paula's output or the presentation (not bus-process members).

## Research questions

- **RQ1** What does Manifest v2.1 grant and withhold for work inside the bus process? Does "line-granular" give any freedom inside it?
- **RQ2** Where does the bus process's time go, on the host and on the board?
- **RQ3** How is the CIA stepped, what does it cost, and how often does anything observable happen in it?
- **RQ4** Which optimisations exist, with what gain, ε = 0 risk and proof, interaction with ADR-0080/0081 and the hash images, size, and ADR need?
- **RQ5** Do the most promising prototypes hold ε = 0 on the three titles, and what do they gain?
- **RQ6** Is any of it worth doing, in what order, and does anything need a Manifest change?

## Evidence sources

Manifest v2.1 (§4.4, §4.5, §7.2, §7.3, §13.5, §17.2, §17.3, §17.6, §17.8, the revision entries); Roadmap v2.1 (§6, §9B); `COMPONENTS_ON_CORES_MILESTONE_STATE.md`; R0537's `docs/gate4_board_sitting.md`; R0542's `tests/target/sitting_c/` captures and `docs/gate4_board_sittings.md`; R0540's baseline as R0544 Gate 0 restates it; R0544 Gate 0; R0532 and R0460 (earlier performance work and the layout lottery); `research/Platform_Output_Cost/pmu_profile.md`, `research/PGO_Layout/findings.md`, `docs/research/2026-09-21_performance_evaluation.md`, `docs/research/optimisation_milestone_proposal.md`; ADR-0013, 0022, 0024, 0041, 0061 (A1), 0064 (D5), 0079–0082; the code (`am_bus.c`, `am_machine.c`, `am_chipset.c`, `am_cia.c`, `am_memory.c`, `am_cpu.c`, `am_timing.c`, `include/aminds/`). Host: the repository's host (QEMU VM on Apple Silicon), ROM and ADFs read in place.

## Acceptance criteria (what the artifact must establish)

- **A1** Manifest v2.1's grants and withholds, each with its quotation, and a precise statement of what freedom "line-granular" gives inside the bus process, if any.
- **A2** A profile of the bus process by component, with host figures labelled as such, and the board evidence mined from committed captures.
- **A3** How the CIA is stepped and how often anything observable happens in it.
- **A4** A candidate catalogue with, for each: gain (measured or estimated, with its basis), ε = 0 risk and its proof, interaction with the cores schedule and the hash images, size, ADR need.
- **A5** Prototypes of the one or two most promising, with the host gain and the comparison at ε = 0 on the three titles.
- **A6** A recommendation (a ranked list with Gates, or "not worth it"), questions for Francesco with a plain-Italian file, and a separate list of anything needing a Manifest change.
- **A7** Every important statement carries an evidence class; no host figure is presented as a board figure; every quotation is machine-checked.

## Validation method

A1 by quotation (`evidence/verify_quotes.sh`, 52 fixed-string checks, "ALL QUOTATIONS PRESENT"); A2–A3 by the instruments named in `01_findings.md` §3 and the counters in `evidence/cia_event_statistics.txt`; A4 by reading the code and the committed records; A5 by `refexport`, `refexport_new`, `refexport_cores` and `oracle frames|audio|barriers` in the form of R0541's `oracle_cores.sh` (`--rows --audio --barriers --barrier-groups`), a per-cycle bus trace digest, a differential test with mutants, and an exhaustive 2²⁴-address test; A7 by the grading in the text. **Research has no Gate 2**; a blind review of the claims and citations is offered to Francesco (it was not run).

## Result

`docs/research/r0545_bus_cia/01_findings.md` (the findings), `00_brief.md` (the request and framing), `q_domande.md` (the questions, in plain Italian, with a suggested answer to each), `evidence/` (the data). In one sentence each:

- **R1 (RQ1)** v2.1 grants a release the freedom to change *how* the bus process computes (§4.4, the revision entry) and prescribes the proof (the Oracle at ε = 0; the per-cycle bus trace as a "should"); it grants **no approximation inside the bus process** (§17.3, §17.6, §17.8). "Line-granular" gives structure, not licence: the barrier as a natural catch-up point, and no other process noticing how the bus process is organised.
- **R2 (RQ2)** The 68000 is 3.6–6.3 % of the bus process on the host; 80–90 % is the per-colour-clock machinery; audio is 15 % on the demos; the CIA is 5.6–8 % by the sampler and ≈ 2 % on the board. On the board the bus process is instruction-bound (556 instructions per colour clock at IPC 1.57, 22.7 % branches, 546 mispredicts a line, ≈ 250 refills a line).
- **R3 (RQ3)** The CIA is stepped per E-clock tick, two calls every fifth colour clock; anything observable happens at 0.02–0.18 % of those ticks.
- **R4 (RQ4)** Twelve exact candidates; two worth prototyping (a lazy CIA, a lazy audio countdown); the rest nil, small, unmeasured or not recommended.
- **R5 (RQ5)** Both prototypes are bit-identical to the unchanged machine on the three titles at ε = 0, with the whole-machine per-line hash identical at 9.6 M barriers and the per-cycle bus trace identical (83.98 / 62.99 / 19.70 M records). Host gain: lazy CIA −4.4 … −6.4 %, lazy audio −2.8 … −7.7 % on the two demos (none on *Workbench*), stable across code layouts and `-flto`. **The CIA's gain is not the CIA's own work (≈ 2 % on the board)**; its mechanism on the host is not established. The audio prototype was wrong at first; the stronger per-line hash caught it some 16 s of Amiga time before the audio output did, and the rows never showed it.
- **R6 (RQ6)** Not urgent; board value is margin and capacity above real time, since the governor holds `ratio` 100. If wanted: R-A (lazy CIA, pilot), R-B (lazy audio), then a fresh profile and at most one dispatch-hoisting release. **Nothing recommended needs a Manifest change**; one interpretation (§17.2's "colour clock by colour clock") is Francesco's to confirm.

## Unresolved questions (handed on)

The seven questions of `q_domande.md` (Q1–Q7). The open evidence items are in `01_findings.md` §11: no board figure for the components; the host gain's mechanism; a sufficient proof for the audio prototype; the cores wait counters on the board; programs other than the three titles.

## Architectural consequences

None yet — research decides nothing. If the releases are opened: an **amendment to ADR-0022** (the CIA's E-clock stream evaluated at observations and deadlines) and an **amendment to ADR-0041** (the audio countdown), each with a blind Gate 2, both in the form of ADR-0061 A1 (R0467). No Manifest or Roadmap change is proposed.

## Status — RESEARCH RECORD, not frozen

Written 2026-10-14, uncommitted. **The scratch tree (`/home/francesco/projects/r0545-scratch/`) is deleted**; nothing else was left running. The patch of the prototypes is `docs/research/r0545_bus_cia/evidence/prototype.diff`; the instruments are in `tools/` here (written for the scratch tree; a record of the method, not repository tooling). Whether the record is committed, discarded or reviewed blind is Francesco's decision (Q7).
