# R0324 — Release-Specific Documentation

R0324 introduces **ADR-0012** — the first new ADR since ADR-0011
(R0311), and the first Release in this session requiring Gate 2
escalation to Opus per the Concurrent Release Protocol's own Gate
Model Policy (rule 13).

## Two Gate 2 passes, not one

Gate 0 concluded genuinely new architecture and escalated. An initial
`gate-architecture-review` (Opus) pass produced the first draft of
ADR-0012 and a PASS WITH CONDITIONS verdict. Rather than approve that
draft directly, Francesco requested a SECOND, independent verification
pass from the same reviewing agent, focused specifically on one claim
the first review had asserted but not fully discharged: that the
intermediate CPU state between the composed `am_cpu_raise_exception`
call and the interrupt-mask update is unobservable. The second pass
traced the actual call chain (`am_memory.c`'s own `#include` list, the
codebase's only function-pointer type, the absence of any mutable
global state, `am_cpu_raise_exception`'s own use of the raw
`am_memory_*` calls rather than ADR-0011's reentrancy-capable `data_*`
wrappers) and confirmed the claim was true - and would have been
weakly argued otherwise, since the first draft's own reasoning rested
on properties of the codebase (single-threaded, no bus model) that are
explicitly on the Roadmap to change. Seven corrections came out of
that second pass; none changed the API, the signature, or the
architecture itself.

This two-pass pattern is new to this milestone's own history and is
recorded here as a precedent: when a Gate 2 review's own safety
argument rests on a claim that CAN be verified directly against code
rather than argued about, a second pass that actually performs that
verification is worth the cost, especially for a release whose own
correctness the rest of an eventual Machine Timing milestone will
build on without re-deriving it.

## A release with no live trigger, by necessity not convenience

Every prior exception-entry Release in this project's history (ILLEGAL
at R0279, Address Error at R0310) paired its own new primitive with a
real, already-existing MC68000 instruction or condition that reaches
it. R0324 cannot do this: no MC68000 instruction raises an
autovectored interrupt, and no interrupt source exists anywhere in
this codebase. `am_cpu_request_autovector_interrupt` is reachable ONLY
from `tests/machine/test_cpu_interrupt.c`'s own direct calls - the
same isolation-not-absence posture ADR-0006 established for
`am_cpu_execute_instruction` itself, now extended to a THIRD exception
primitive. This is disclosed explicitly in the Release Document and
in ADR-0012 itself, rather than left for a future reader to notice as
an apparent gap in integration quality.

## Gate Model Policy

Gates 2 and 3 ran on Opus (`gate-architecture-review`, twice, and
`gate-new-mechanism-implementation`, once), per the Concurrent Release
Protocol's own rule 13 - the escalation Gate 0 correctly identified
("genuinely new architecture; no new CPU state", a wording correction
the second Gate 2 pass itself made explicit). Gates 0, 1, 4, and 5
stayed on Sonnet.

See `docs/adr/0012-autovectored-interrupt-entry.md` for the full
architectural reasoning, both review passes' own findings, and the
seven corrections applied between them.
