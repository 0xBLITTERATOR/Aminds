# ADR-0009: CPU Exception Entry — A New Primitive, Scoped to One Unambiguous Trigger

**Status:** Accepted
**Release:** R0279_CPU_Exception_Illegal_Instruction
**Date:** 2026-08-22

## Context

CPU_MILESTONE_STATE.md has repeatedly flagged general exception/
interrupt architecture as the CPU Architecture milestone's own single
highest-significance gap, unaddressed across ten consecutive Releases
(R0269-R0278, all addressing-mode-closure or family-closure work).
Prior to this Release, exception handling in this codebase consisted
of exactly one thing: `am_cpu_reset` reads two hardcoded literal
addresses (`0x00000000`/`0x00000004`) and sets Supervisor/clears
Trace — a RESET-specific sequence, not a general mechanism. No vector
table is read generically, no exception stack frame is ever pushed,
and the Supervisor bit in `cpu->sr`, while set by RESET, is never
READ anywhere to gate or restrict behavior (confirmed by direct grep
before scoping this Release — the same finding R0268's own comment
already recorded for the ANDI/ORI/EORI-to-SR deferral).

Every prior Release in this project's history has been either a new
mnemonic reusing already-proven dispatch/addressing mechanisms, or an
addressing-mode extension of an already-implemented mnemonic — hence
"no new ADR" in every one of their own doc comments. Exception entry
is different in kind: it is a second flow-control mechanism, distinct
from normal sequential/branch-based instruction dispatch, involving a
privilege-mode switch, a dedicated vector table, and a stack-frame
shape (SR + PC, 6 bytes) that BSR's own R0022 precedent (PC only, 4
bytes) does not cover. This crosses the same kind of boundary
ADR-0004/0005/0006 were each written for, so a new ADR is warranted
here for the first time since ADR-0008 (R0123).

A further, narrower risk needed resolving before any code was
written: `AM_ERROR_OPCODE_NOT_IMPLEMENTED` (introduced R0004) has an
explicit, already-documented "legal but undecoded" contract — dozens
of frozen regression tests across this codebase assert on it for
opcodes that are legally-defined MC68000 instructions Aminds simply
hasn't decoded yet, NOT opcodes real hardware would fault on. A naive
first exception-architecture Release scoped as "any unmatched opcode
raises Illegal Instruction" would silently break that contract for
every one of those tests. This needed to be avoided by construction,
not by hoping no test happened to notice.

## Alternatives Considered

- **Wire "any unmatched opcode in `am_cpu_execute_instruction`'s own
  dispatch loop raises Illegal Instruction (vector 4)."** Rejected.
  This is architecturally correct for what REAL Illegal Instruction
  means on real hardware, but is NOT correct for what "unmatched" means
  in THIS codebase today: most currently-unmatched opcodes are legal
  MC68000 instructions this project hasn't reached yet (MOVEM, CMPM,
  MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, and more), not real illegal
  encodings. Silently reclassifying every one of them would break the
  "legal but undecoded" contract dozens of frozen tests already assert
  on, and would make future Gate 0 research for those still-pending
  mnemonics harder to reason about (would a new mnemonic's own
  not-yet-added row need to also un-classify it as "no longer illegal"?
  a bookkeeping burden this project has never needed before).
- **Wire the exception-raise primitive into `am_machine_step`.**
  Rejected for the same reason ADR-0006 rejected wiring
  `am_cpu_execute_instruction` into `am_machine_step`: no machine-wide
  timing model exists yet (Machine Timing has not been reached), and a
  CPU-subsystem primitive should not presume how the finished machine
  will pace or trigger exception entry once interrupts/DMA exist to
  interleave with it.
- **Build a fully general exception subsystem in one Release (vector
  table abstraction, privilege-violation checking on SR writes,
  address-error checking, autovectored interrupts, multiple real
  triggers).** Rejected as scope creep disproportionate to a single
  Release, and precisely the shape of over-reach the CPU Architecture
  Release Optimization Protocol's own "scope conservatively when
  genuinely new architecture is introduced" principle exists to guard
  against. Each of those pieces (privilege checking, address-error
  checking, interrupt controller/autovector logic) is its own
  genuinely separate mechanism deserving its own Gate 0.
- **Introduce `am_cpu_raise_exception` as a new, isolated primitive
  (the same "new primitive, not a redefinition of an existing one"
  shape ADR-0006 already established for `am_cpu_execute_instruction`
  itself), and wire exactly ONE real, unambiguous trigger to it: the
  literal ILLEGAL opcode (`0x4AFC`), which the MC68000 architecture
  itself reserves as always-illegal-by-definition — not a judgment
  call about this codebase's own decode coverage, an ISA-level fact.
  Pair it with RTE (the symmetric "return from exception" half),
  mirroring BSR+RTS's own R0022 precedent of bundling a push mechanism
  with its own matching pop mechanism in the same Release rather than
  leaving a "how do you ever get back" gap.** Chosen.


> **AMENDED by ADR-0021 (R0402), 2026-08-26.** This ADR states that
> the Illegal Instruction row is reachable "not via the fallback path
> at all", and that the legal-but-undecoded contract is "completely
> unchanged". Both are now false: an opcode with no dispatch row
> raises vector 4 through this same primitive. `0x4AFC` keeps its own
> row, so what this ADR says about *that* encoding still holds.

## Decision

R0279 introduces `am_cpu_raise_exception(am_cpu_t*, am_memory_t*,
uint8_t vector_number)` as a standalone CPU-level primitive: reads the
handler address from `vector_number * 4` (extending `am_cpu_reset`'s
own literal-address vector-read precedent to a general vector, still a
direct `am_memory_read32` call — ADR-0005's boundary unchanged), pushes
a 6-byte frame (PC then SR, matching real hardware's own push order)
onto `ssp` EXPLICITLY (never through the current-mode-dependent
`am_cpu_get_a7`/`am_cpu_set_a7` alias, since an exception raised from
user mode must still target `ssp`), sets Supervisor and clears Trace,
and sets `pc` to the handler address.

*[R0565, ADR-0087, RATIFIED 2026-11-22: the primitive gains a caller, `am_cpu_take_trace` (vector 9, the trace exception).]*

Two real opcodes are wired in this same Release: `ILLEGAL` (`0x4AFC`,
`handle_illegal` calls the primitive with `vector_number=4`) and `RTE`
(`0x4E73`, `handle_rte` pops the 6-byte frame back off `ssp` and
restores `sr`/`pc`). No other trigger (TRAP, CHK, address error,
privilege violation, interrupts) is wired by this Release.
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`'s own dispatch-loop fallback in
`am_cpu_execute_instruction` is completely unchanged — this Release
adds one new table row that happens to be reachable ONLY via the
single, literal, always-illegal `0x4AFC` encoding, not via the
fallback path at all.

RTE's own real-hardware privilege requirement (executing RTE outside
Supervisor mode should itself raise Privilege Violation, vector 8) is
explicitly NOT enforced by this Release, since no privilege-checking
machinery exists anywhere yet — stated here as a real, tracked
limitation, not hidden.

## Rationale

Manifest Sec 20.2 names exception handling as a required accuracy
dimension, not a stretch goal — this Release begins satisfying that
requirement rather than deferring it an eleventh consecutive time.
Scoping to exactly one unambiguous trigger (an ISA-reserved-illegal
opcode, not a coverage-gap judgment call) means the Release is
genuinely useful and directly testable (a real opcode, a real
round-trip via RTE) while carrying none of the risk a broader
"unmatched opcode" scope would carry against this codebase's own
already-frozen regression suite. Pairing entry with return mirrors
BSR/RTS's own established precedent for bundling complementary
push/pop mechanism halves in one Release rather than leaving an
asymmetric capability gap.

## Consequences

- `am_cpu_raise_exception` is reachable today via direct host-test
  calls AND via the real `ILLEGAL` opcode — a stronger integration
  than ADR-0006's own "isolated, host-test-only" primitive, since a
  real dispatch-table trigger already exists for it in this same
  Release (unlike `am_cpu_execute_instruction`, which R0004 left with
  no live caller inside `am_machine_step` at all).
- `am_machine_step`/`am_machine.c`/`am_machine.h` are unchanged by
  this Release — zero diff, verified by `git diff`, the same
  ADR-0006-style isolation from the still-nonexistent machine-timing
  loop.
- `AM_ERROR_OPCODE_NOT_IMPLEMENTED`'s own "legal but undecoded"
  contract is completely unchanged — every pre-R0279 regression test
  asserting on it continues to pass unmodified, confirmed via the full
  `verify` target.
- The Supervisor bit in `cpu->sr` is now genuinely SET by a mechanism
  other than RESET for the first time (exception entry), but is still
  never READ to gate or restrict any operation — real privilege
  enforcement remains future work.
- RTE's own missing privilege check is a real, documented accuracy
  gap (see `handle_rte`'s own doc comment and
  `specs/accuracy_classification.md`), not a silent omission.

## Future Implications

Revisit this ADR when any of the following is scoped:
- **TRAP** (`0100 1110 0100 vvvv`, vector = 32 + v): an unconditional
  trap, structurally similar to ILLEGAL (calls
  `am_cpu_raise_exception` with a vector derived from the opcode's own
  low nibble instead of a fixed constant) — likely the smallest next
  extension of this same primitive.
- **Privilege Violation** (vector 8): requires introducing the
  still-nonexistent SR-write privilege check this Release explicitly
  deferred — at that point, RTE's own missing enforcement (see
  Consequences above) should be revisited and closed in the same
  Release that introduces the check.
- **Address Error** (vector 3): requires the still-deferred odd-address
  alignment check this codebase has skipped since R0004's own opcode
  fetch path (and every subsequent Memory access) — a materially
  larger Release, since it would touch every fallible Memory-access
  handler in this codebase, not just add one new table row.
- **Interrupts / autovectoring** (Manifest Sec 20.3/20.4): explicitly
  out of scope until the Machine Timing milestone provides a real
  clock to interleave against — the same reasoning ADR-0006 already
  established for why `am_cpu_execute_instruction` itself is not
  wired into any running loop yet.

This ADR takes no position on which of these comes next; it only
establishes that `am_cpu_raise_exception` is the shared primitive each
of them will extend or reuse, not replace.
