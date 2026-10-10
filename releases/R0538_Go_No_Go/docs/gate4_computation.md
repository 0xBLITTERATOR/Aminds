# R0538 - Gate 4: the official computation (2026-10-10)

**Model in force: Opus** (Opus 5.5, the orchestrating session). This is a recorded deviation from Francesco's Q4 (Gates 1–5 on Sonnet). The run is mechanical: the committed tool, unchanged, on the committed captures. The judgement-bearing step, the second reader below, runs on Sonnet.

## The run

```
cd releases/R0538_Go_No_Go
python3 -I -B tests/host/go_no_go.py --selftest          # exit 0
python3 -I -B tests/host/go_no_go.py \
  ../R0537_Line_Profile/tests/target/01-k-lp-sota-1.log \
  ../R0537_Line_Profile/tests/target/02-k-lp-sota-2.log \
  ../R0537_Line_Profile/tests/target/03-k-lp-capricorn.log \
  ../R0537_Line_Profile/tests/target/04-k-lp-wb13.log > docs/gate4_computation_output.txt     # exit 0
```

- **Tool:** `tests/host/go_no_go.py` as committed at Gate 3 (`8f231b0c`).
- **Output:** `docs/gate4_computation_output.txt`, 224 lines, sha256 `60ccf5f3cd3b89cb1154393bfd97502e872f856a6014e70137da701364a19d8e`.
- **Byte-for-byte:** the output equals the Gate 3 rehearsal's.

## What it reports (quoted from the output; the method is ADR-0077 D1–D5, D7, ratified "A-Q1: sì")

- **Heaviest phase H:** *Capricorn One*, boot 1, t=195 s. It has the smallest cycle margin, and the G-margin selector agrees.
- **Statistic:**
  - S = 125,938.1
  - T = B̄ 75,521.4 + X̄ 303.8 + C 234.1 + stall 372.2 = 76,431.5
  - **G = 1.6477**
  - bar 100/r = **1.3057**
- **δ = 0.14907:** c1–c7 linear give 0.05142; c8, the 6.3 % allowance, is 0.09765.
- **Rule on H:** G − δ = **1.4986**.
  - condition 1 (≥ bar) **holds**, margin 0.1929;
  - condition 2 (> 1) **holds**, margin 0.4987;
  - Q4 as received, with δ on the second condition only, also says GO.
- **Robustness (V0–V9, printed, not judged):** the smallest G − δ − bar is **0.0665**, in V4 (the window-ratio bar plus the spans left on core 0).
- **Context:** 0 of 122 windows exceed 96,450 cycles, at g1 and g4, for x_d p50, p99 and max. The slack on H is 20,018.5 cycles (20.76 % of the line). Denise's cost on the beside core would have to rise ×1.85 to reach the bar.
- **R10:** **RECOMMENDATION: GO.** It comes with the statements S1–S4: G is composed, not measured on a running parallel machine; the write side, cold caches, a busy beside core and the clock under load are unmeasured; an intermediate release short of g4 will not clear the bar by itself.

**This is a recommendation, not a decision.** The decision is Francesco's, in his own words, at Gate 5 (ADR-0077 D6, empty).

## Second reader

- **Model:** Sonnet (claude-sonnet-5-5), a fresh session.
- **Clone:** fresh `git clone` of the main repository, `checkout main`; HEAD `feb53a23ded7fe22da69f0a9ac7c1822c9e0da0b`.
- **Commands** (in `releases/R0538_Go_No_Go` of the clone): `python3 -I -B tests/host/go_no_go.py --selftest` (exit 0; "self-test: 0 of 15 failed"); `python3 -I -B tests/host/go_no_go.py ../R0537_Line_Profile/tests/target/01-k-lp-sota-1.log ../R0537_Line_Profile/tests/target/02-k-lp-sota-2.log ../R0537_Line_Profile/tests/target/03-k-lp-capricorn.log ../R0537_Line_Profile/tests/target/04-k-lp-wb13.log > second_reader_output.txt` (exit 0).
- **Second reader's output sha256:** `60ccf5f3cd3b89cb1154393bfd97502e872f856a6014e70137da701364a19d8e`.
- **cmp / diff** against the committed `docs/gate4_computation_output.txt`: `cmp` exit 0, `diff` exit 0 and empty; the output is byte-for-byte identical (the committed file has the same sha256).
- **Capture hashes:** the four capture files' sha256 match the table in `specs/go_no_go_computation.md` section 1 (rows 1-4, all four equal).
- **Last section:** `=== R10 RECOMMENDATION (not a decision) ===`, `RECOMMENDATION: GO`, ending "The decision is Francesco's, in his words (ADR-0077)."
- The second reader was blind to `gate4_computation.md`, `gate4_computation_output.txt` and the rehearsal log until step 3, after its own output and hash were produced.
