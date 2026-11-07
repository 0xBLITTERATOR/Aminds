# R0552 — SIMD Paths, Gate 0

**Status: Gate 0 OPEN (2026-11-07), part 1 written.** Waiting for Francesco's K sitting (`tests/target/run_sheet_k_it.md`) and for the BPU = 7 source record.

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
| `tests/host/k_spooky_reading.py` | the reading rule. It reuses R0542's parser by import; `--selftest` reproduces R0542's committed figures (6 PASS) |

## Gates

| Gate | state |
|---|---|
| 0 | part 1 written; part 2 after the sitting (section 6), the BPU = 7 record (section 8) and his answers to R0545's questions |
