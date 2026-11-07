# R0552 — SIMD Paths, Gate 0

**Status: Gate 0 OPEN (2026-11-07).** Part 1 written; the BPU = 7 record in (§8); K1 read (§6: core 1 is late on *Spooky Town*, core 0 is not). Waiting for Francesco's answers to R0545's questions (`docs/q_domande_it.md`).

**Opened by.** The closure of *Components on Cores*. His words, as received: *"Chiudo Components on Cores. Q1 sì; Q2 a; Q3 a; Q4 a; Q5 a; Q6 a; Q7 a; Q8 sì in blocco."* The order "procedi" came on 2026-11-07.

**Milestone.** *SIMD Paths*, the seventh of Roadmap v2.1 §9B (`SIMD_PATHS_MILESTONE_STATE.md`).

**Kind.** A Gate 0 research release under `docs/guides/GATE0_RESEARCH_PROTOCOL.md`:
- no `src/`, `include/`, `reference/` or ADR change;
- one board sitting, Francesco's.

**Model.** Opus 5.5, the session in force (rule 14 deviation; the policy default is Sonnet).

## Contents

| file | what |
|---|---|
| `docs/gate0_research.md` | the research record: RQ1-RQ6; what is known; the paths; what stands in the way (`-mgeneral-regs-only`, the FP/SIMD scan); the K sitting's protocol and reading rule; R0545's questions brought up to date; the register rows |
| `tests/target/build_k_spooky.sh` | the K image recipe (R0542's instrument with *Spooky Town*'s diskette), from a clean clone |
| `tests/target/run_sheet_k_it.md` | the run sheet, in Italian: K1 required, K2 optional |
| `tests/target/sitting_k/` | K1's capture (`k1-k-spooky.log`) and the rule's output (`rule_k1.out`) |
| `docs/q_domande_it.md` | R0545's questions brought up to date, in Italian, with suggested answers |
| `tests/host/k_spooky_reading.py` | the reading rule. It reuses R0542's parser by import; `--selftest` reproduces R0542's committed figures (6 PASS) |

## Gates

| Gate | state |
|---|---|
| 0 | part 1 written; section 6 (K1) and section 8 (BPU = 7) filled; his answers to R0545's questions pending |
