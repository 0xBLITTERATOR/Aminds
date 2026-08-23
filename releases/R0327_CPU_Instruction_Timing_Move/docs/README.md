# R0327 — Release-Specific Documentation

R0327 is the first Release of the data-rollout campaign ADR-0014
scheduled at R0326: batch B1, Tables 8-2/8-3 (MOVE.B/W/L and
MOVEA.W/L). It introduces no new mechanism, no new CPU state, and no
ADR — it applies ADR-0014's already-Accepted contract to a named,
bounded set of 76 dispatch rows.

## Why no Gate 2

The Gate Model Policy reserves the `gate-architecture-review` subagent
for releases whose own Gate 0 finds genuinely new architecture or new
CPU state (rule 13). This Release's Gate 0 verified `include/aminds/am_cpu.h`
stays at zero diff — no field, no type, no declaration is added — and
found nothing to escalate. ADR-0014's own Gate 2 (three independent
Fable reviews at R0326) already reviewed and approved the mechanism
this batch exercises unchanged. Stating "no Gate 2" explicitly, with the
reason, follows this project's own convention of arguing that
conclusion rather than defaulting to it.

## Two independent verification passes, not one

Every one of the 76 timing cells was verified twice before any
implementation or test code was written: a hand-typed transcription of
Tables 8-2/8-3 and a separate, machine-parsed regex extraction of the
same markdown source. The two were diffed against each other — zero
disagreements — and only then used to generate the implementation
constants and the test suite's own (separately re-typed) expected
values. See `specs/instruction_timing_move_semantics.md` Sec 4.

## A finding worth recording

No MOVE/MOVEA form in this codebase's addressing-mode surface diverges
between its documented and actual bus-cycle count — the 21-form
access-count cross-check confirmed this for a representative sample
spanning every addressing mode. Unlike STOP (X-C1) or the flow-control
forms (X-P1…X-P6), MOVE has no prefetch-sensitive branching and no
negative-remainder defect. Stated explicitly in
`specs/accuracy_classification.md` rather than left as a silent
absence from the exception list.

## One disclosed correction to a frozen test

R0326's `test_cpu_timing_exposure.c` used `MOVE.L (An),Dn` as its
example of a not-yet-attached form whose Address-Error entry is masked
to `UNAVAILABLE`. This batch attaches that row, so the example no
longer demonstrates the masking behaviour it existed to prove. Replaced
with `CLR.W (An)` (Table 8-6, batch B4's own future scope, still gated
0). Recorded in the test file and in `specs/validation_strategy.md`.
