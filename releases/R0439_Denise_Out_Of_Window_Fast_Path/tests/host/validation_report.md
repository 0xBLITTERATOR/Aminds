# R0439 — Gate 4 host validation report

**Date:** 2026-09-06. **Branch:** `release/r0439-denise-out-of-window-fast-path`
(51dcf5a goldens → 4c1527a change → dbe1005 notes → this Gate's
corrections). **Gate 4 model:** the session's (Fable 5.1; rule-13
deviation recorded in the release document). **Verdict: HOST GREEN;
GATE 5 HELD for the target figure.**

## 1. Independent verify

`cmake --build build --target verify`, run by the orchestrating session
on the branch, independently of Gate 3's run: **28,705 [PASS] / 0
[FAIL], exit 0** — identical to Gate 3's tally (28,684 on main + 21:
the suite's twenty new checks and check (16)). The MCL68 suite (1,082
assertions), the display-sink and audio-sink host checks, and every
frozen suite pass; `test_denise_quiescence` reproduces all twenty-nine
goldens byte for byte, the twenty-four pre-existing ones never
regenerated.

## 2. Obligations mapped (ADR-0042 D5 + the R0439 addendum)

| obligation | evidence |
|---|---|
| (11) five new goldens byte for byte, twenty-four unchanged | verify; sha256s in `docs/gate3_implementation_notes.md` §2 |
| (12) obligation 2's invariants on (ix)–(xiii) | suite green (156 [PASS]) |
| (13) the sixteenth check | `check_denise_structure.sh` 17 [PASS] lines / 0 [FAIL] |
| (14) host figure before/after, recorded, not a criterion | Gate 3 notes §7: busy 5.245 → 5.277 s (**−0.6%**, 7 interleaved pairs, all one way); idle 3.195 → 3.218 s (−0.7%) |
| (15) target figure | **OWED — Francesco's one boot; decides Gate 5** (§4) |
| D4's C-7 two-commit shape | 51dcf5a (goldens, parent 9109cb8 with no `den_in_window`/`fast =` in src/) then 4c1527a |
| mutations (the addendum's table) | Gate 3 notes §6: every row caught by the artefact it names; M6 by check (16) only; M8 by the host figure only (+4.8%); N1 correctly not a mutation |
| `sizeof(am_machine_t)` unchanged | 1,319,016 — the `_Static_assert` compiles in both cross builds and inside verify |
| no frozen suite changed | verified (Gate 3 notes §8) |

## 3. Bounds audit (Manifest §6.5)

`git diff --stat main..4c1527a`: `src/machine/am_chipset.c`,
`tests/machine/test_denise_quiescence.c`, `tests/check_denise_structure.sh`,
five new goldens — the spec's file list exactly. `git diff -w` on
`am_chipset.c` removes one line (step 4's inline compare) and adds the
helper, the predicate, the `if (fast)` branch and two comment sentences;
the rest of the hunk is the re-indentation spec §1.3 declared. Step 6,
`den_hold`, the `hpos == 0` block and the re-derivations are untouched.
Deviations D-1..D-5 (Gate 3 notes §4) are recorded and accepted: D-1
docs-only branch point; D-2 `src/hal/rpi4` untouched with the figure
measured; D-3 the ADR/spec corrections made at this Gate (F-1); D-4 one
false word in the suite's PASS text corrected; D-5 both mutation
spellings run.

**This Gate's own edits:** ADR-0042's D5 addendum sentence on (ix)
(F-1, corrected to the measurement); spec §2.1 (xiii)'s parallel
sentence; `tests/execution/busy.c` — a dated ERRATUM comment on the
BPL1MOD sentence (F-2), comment only: `busy68k.bin` sha256
`da85ec842c8d55a2…` before and after, identical, so the frozen guest,
its golden and every figure measured on it are unchanged; the release
document; the state file (§1, ledger, a new "busy-guest
representativeness" register row with owner and trigger).

## 4. The finding that governs Gate 5 (F-3)

The host proxy shows **no saving** — a 0.6–0.7% regression on both
guests, every interleaved pair in the same direction — against ADR-0042
D3''s ~5.5% projection, while the fast path demonstrably fires on 41.4%
of the busy guest's colour clocks (the PMU's 41.8%) and the same
instrument sees +4.8% from mutation M8. Reading: on this host the work
the fast path skips (one compare, two immediately-returning calls, one
load per period) already cost less than the predicate and branch that
skip it; the kept per-period work (three stores, the bound test, the
hold, the loop) is most of the 70-74 cycles the PMU attributed to those
classes. The projection assumed otherwise. **Not a pass criterion, by
the spec and both obligations — but a change to the frozen model's hot
path is not shipped on a projection the host contradicts.**

**Therefore Gate 5 (freeze + merge) is HELD.** The target measurement
decides — one boot of the per-class PMU image built from this branch:

- `build-rpi4-pmu/kernel8.img`: **520,388 bytes**, sha256
  `140be6e25853f6e3d56cedf8c0ace255fb25834e7b944f7dd379ad78cfec3742`
  (rebuilt by this session from 4c1527a; matches Gate 3's).
- Read: `[PMU] den:vclosed`, `den:border`, `den:window` net cyc/CCK
  against session 2's **70.1 / 73.6 / 194.0**; and the `none` busy
  ratio against **125**.
- **Rule, written before the capture:** a measured net saving on
  `vclosed`+`border` that the `none` ratio confirms → R0439 freezes and
  merges, and ADR-0047 D5's order proceeds to the display release with
  the datum. No saving (or a regression) → R0439 is recorded as
  **implemented, measured, NOT shipped** (its identifier permanent, its
  branch kept, its goldens and the busy-guest finding retained as
  research), the ADR-0042 D3' amendment is withdrawn to a recorded
  alternative, and D5's order proceeds to D3 with the headroom as it
  is. A result at the noise floor (< ~1% of the run) is the second
  case: a change that cannot be shown to pay is not shipped.

## 5. Not done here

No Bare-Metal Target Validation performed or simulated (Francesco's
alone). Not merged, not frozen.
