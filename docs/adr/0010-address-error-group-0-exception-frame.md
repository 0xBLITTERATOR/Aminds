# ADR-0010: Address Error — A Second, Differently-Shaped Exception Frame

**Status:** Accepted
**Release:** R0310_CPU_Address_Error_Instruction_Fetch
**Date:** 2026-08-22

## Context

ADR-0009 (`am_cpu_raise_exception`) explicitly named Address Error
(vector 3) as one of two remaining named extension points, and
explicitly flagged it as "a materially larger Release, since it would
touch every fallible Memory-access handler in this codebase, not just
add one new table row." With MOVEM/MOVEP now closed (R0306-R0309),
every named mnemonic this codebase's own milestone tracking has ever
carried is at least minimally addressed, making Address Error the
next genuine candidate.

Real MC68000 hardware's own Address Error trap fires whenever a WORD
or LONG-sized access (instruction fetch or data read/write — NEVER a
byte access, which has no alignment constraint) targets an ODD
address. Cross-checked directly against Musashi's own
`m68ki_stack_frame_buserr` before any code was written (the approved
secondary reference): the pushed exception frame is NOT the simple
6-byte (PC, SR) shape `am_cpu_raise_exception` already implements. It
is the real MC68000's own 7-word (14-byte) "Group 0" frame: PC (4),
SR (2), the instruction register IR (2), the faulting access address
(4), and a status word packing read/write direction, instruction/not-
instruction, and a 3-bit function code (2). This is a second,
genuinely different frame shape this codebase has never needed before
— `am_cpu_raise_exception`'s own existing signature has no way to
express it, and changing that signature would touch every one of its
own existing callers (ILLEGAL, TRAP, CHK's bounds trap, TRAPV, DIVU's/
DIVS's zero-divide trap) for no reason connected to their own,
already-correct 6-byte frame.

*[R0565, ADR-0011 Amendment A1, RATIFIED 2026-11-22: the frame's PC field, for a DATA-access Address Error, is X + 2 + E (CC-47); for the instruction fetch it stays the odd fetch address (R-AE-FETCHPC). IR stays the disclosed placeholder $0000.]*

A second, narrower question: real hardware's own Group-0 frame
includes the "instruction register" (IR) — the opcode word that was
current when the fault occurred. This codebase's own execution model
(`am_cpu_execute_instruction`, ADR-0006) is a single per-call decode-
and-execute step with no persistent "current instruction" state
carried between calls, and for an INSTRUCTION-FETCH address error
specifically, the fetch that would have populated IR never
successfully completes at all — there is no real value to report,
only a genuinely ambiguous, implementation-specific one even on real
silicon.

## Alternatives Considered

- **Extend `am_cpu_raise_exception`'s own signature with optional
  parameters covering the Group-0 fields, defaulting to the simple
  frame when unused.** Rejected: this would force every one of its
  five existing callers to pass placeholder values for fields that
  are meaningless to them, coupling two genuinely different frame
  shapes into one signature for no shared benefit — the same kind of
  "one primitive quietly doing two jobs" shape this project's own
  discipline avoids elsewhere (e.g., `chk_check_bounds` vs. `mulu_w_
  finish` staying separate despite superficial similarity).
- **Roll Address Error out to every fallible Memory-access handler in
  one Release**, exactly as ADR-0009 originally described it. Rejected
  as this Release's own scope specifically: this would mean modifying
  every one of the roughly 1165 `k_opcode_table` entries' own read/
  write call sites in a single pass — a mechanical but enormous
  blast-radius change, disproportionate to a single Release and
  precisely the shape of over-reach the CPU Release Optimization
  Protocol's own "scope conservatively when genuinely new architecture
  is introduced" principle exists to guard against. The mechanism
  itself (the Group-0 frame, the vector-3 trap) is what is genuinely
  new here, not the breadth of call sites — so the mechanism should be
  proven on the SIMPLEST possible trigger first, matching this
  project's own repeated "Dn,Dn before `<ea>`" precedent (CHK's own
  R0298 -> R0299, MULU's/MULS's own R0302 -> R0303, DIVU's/DIVS's own
  R0304 -> R0305).
- **Introduce `am_cpu_raise_address_error` as a new, standalone
  primitive with its own signature (fault address, function code,
  read/write direction, instruction/not-instruction), and wire it to
  exactly ONE trigger: an odd `pc` at instruction-fetch time inside
  `am_cpu_execute_instruction`'s own single choke point — every
  instruction already flows through this one call site, so this
  covers the SIMPLEST, LOWEST-RISK possible trigger (one call site
  modified, not hundreds) while proving the full, real Group-0 frame
  shape faithfully. Data-access alignment checking (word/long reads/
  writes inside individual instruction handlers, the "materially
  larger" rollout ADR-0009 originally anticipated) is explicitly
  deferred to future Release(s).** Chosen.

## Decision

R0310 introduces `am_cpu_raise_address_error(am_cpu_t*, am_memory_t*,
uint32_t fault_address, uint8_t function_code, uint8_t is_write,
uint8_t is_instruction)`: reads the vector-3 handler address (the
SAME `vector_number * 4` pattern `am_cpu_raise_exception` already
established, vector fixed at 3 — Address Error has no operand-derived
vector, unlike TRAP), pushes the real 7-word Group-0 frame (`ssp-14`
through `ssp-1`) in real hardware's own push order, sets Supervisor
and clears Trace (matching `am_cpu_raise_exception`'s own established
behavior), and sets `pc` to the handler address.

The IR field is pushed as a disclosed placeholder (`0x0000`) — for an
instruction-fetch address error specifically, no opcode was ever
successfully fetched, so there is no real value to report, and this
codebase does not model a persistent "current instruction register"
as CPU state. This is stated explicitly in the primitive's own doc
comment and in `specs/accuracy_classification.md`, not hidden.

`am_cpu_execute_instruction` gains exactly one new check, at its own
very first line: if `cpu->pc` is odd, call the new primitive with
`fault_address = cpu->pc`, `is_write = 0` (a read), `is_instruction =
1`, and `function_code` derived from the current Supervisor bit (`6`
for supervisor program space, `2` for user program space — the
standard MC68000 function-code encoding) — then return its result
directly, without ever attempting the opcode read at all. Every
instruction currently executing at an EVEN `pc` is completely
unaffected; this is a pure addition ahead of the existing fetch, not
a modification of it.

No other trigger (word/long DATA access at an odd address, inside any
individual instruction handler's own Memory read/write calls) is
wired by this Release.

## Rationale

Manifest Sec 20.2 continues to name exception handling as a required
accuracy dimension. Scoping to the single instruction-fetch trigger
means this Release proves the genuinely new, more complex Group-0
frame mechanism completely and correctly in the lowest-risk possible
context (one call site, not a sweep across the entire opcode table)
— matching this project's own "Dn,Dn before `<ea>`"/"prove on the
simplest form first" discipline, now applied to breadth of Memory-
access call sites rather than addressing-mode variety. Deferring the
"every fallible Memory-access handler" rollout to future Release(s)
is a disclosed scope boundary, not a silent gap: `CPU_MILESTONE_
STATE.md` and this Release's own doc comment both name it explicitly
as the natural next step.

## Consequences

- `am_cpu_raise_address_error` is reachable today via direct host-
  test calls AND via a real, live trigger (an odd `pc` reaching
  `am_cpu_execute_instruction`) — the same "stronger integration than
  a host-test-only primitive" property ADR-0009 already established
  for `am_cpu_raise_exception`.
- `am_machine_step`/`am_machine.c`/`am_machine.h` are unchanged by
  this Release — zero diff, verified by `git diff`, the same
  ADR-0006-style isolation from the still-nonexistent machine-timing
  loop.
- Every pre-R0310 test that executes an instruction at an even `pc`
  is completely unaffected — confirmed via the full `verify` target.
- Word/long DATA access alignment (inside individual instruction
  handlers' own Memory reads/writes) remains a real, disclosed,
  tracked gap — not yet checked anywhere. `CPU_MILESTONE_STATE.md`
  names this explicitly as the next Address-Error-related candidate.
- The Group-0 frame's own IR field is a disclosed placeholder
  (`0x0000`) for the instruction-fetch trigger specifically; a future
  Release wiring DATA-access address errors (where an instruction
  genuinely IS mid-execution, and a real IR value could in principle
  be tracked) should revisit whether a persistent "current opcode"
  field belongs on `am_cpu_t` at that point — not assumed to transfer
  automatically from this Release's own placeholder choice.

## Future Implications

Revisit this ADR when any of the following is scoped:
- **Data-access Address Error**: extending the odd-address check to
  individual instruction handlers' own word/long Memory reads/writes
  — the "materially larger" rollout ADR-0009 originally anticipated,
  deliberately deferred by this Release. Likely requires deciding
  whether to centralize the check inside `am_memory_read16`/`read32`/
  `write16`/`write32` (which have no CPU-state access today and so
  cannot themselves raise a CPU exception) or to introduce a CPU-level
  wrapper layer that every handler's own Memory access routes through.
- **Privilege Violation** (vector 8) is already closed (R0281); this
  ADR does not affect it.
- **Interrupts / autovectoring** (Manifest Sec 20.3/20.4): still
  explicitly out of scope until the Machine Timing milestone, per
  ADR-0009's own already-established reasoning, unaffected by this
  ADR.

This ADR takes no position on how the data-access rollout should be
sequenced (one Release, or several, addressing-mode-by-addressing-
mode) — it only establishes that `am_cpu_raise_address_error` and the
real Group-0 frame shape are now the proven, shared primitive that
rollout will reuse.
