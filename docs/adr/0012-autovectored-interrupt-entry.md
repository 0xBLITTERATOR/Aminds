# ADR-0012: Autovectored Interrupt Entry — The CPU's Own Priority Decision, as a Standalone Primitive

**Status:** Accepted (Gate 2 approved by Francesco, 2026-08-22, after
an initial architecture review and an independent verification review,
both by the gate-architecture-review subagent on Opus; seven factual/
evidential corrections from the verification pass applied below)
**Release:** R0324_CPU_Interrupt_Autovector
**Date:** 2026-08-22

## Context

ADR-0009 (`am_cpu_raise_exception`, R0279) named exactly two remaining
extension points for this codebase's own exception architecture:
Address Error and Interrupts/autovectoring. Address Error is now 100%
closed (ADR-0010/ADR-0011, R0310-R0323 — instruction fetch, the
871-site data-access campaign, and the 21-site SP-relative implicit
push/pop family). Interrupts/autovectoring is the last one standing.

ADR-0009 and ADR-0010 both deferred it with the same sentence:
"explicitly out of scope until the Machine Timing milestone provides a
real clock to interleave against — the same reasoning ADR-0006 already
established for why `am_cpu_execute_instruction` itself is not wired
into any running loop yet." That reasoning was, and remains, correct
about WIRING. This ADR records that it was over-broad about the
MECHANISM.

The distinction is exactly ADR-0006's own. `am_cpu_execute_instruction`
exists, is complete, and is fully host-tested, while nothing calls it
from a loop; ADR-0006 argued that Manifest Sec 20.3 ("instruction
execution must not advance independently from the global machine timing
model") is satisfied "through isolation rather than absence." The same
argument holds for interrupt entry: a primitive that is invoked as a
single, deliberate, externally-triggered event does not advance
anything independently of anything. What Machine Timing owns is the
POLLING — the decision of when to look — not the CPU's own response
once an interrupt is presented to it.

Francesco decided, explicitly, that the mechanism is built now and the
wiring is not.

Ground truth for everything below is the M68000 8-/16-/32-Bit
Microprocessors User's Manual (Motorola/Freescale, ninth edition),
Section 6 "Exception Processing" and Section 2.1.3 "Status Register",
consulted directly before any code was written. The Section 4.3.1
manual named in the Manifest (M68000 Family Programmer's Reference
Manual) is an instruction-set reference and does not cover exception
processing at this depth; the User's Manual is the same vendor's own
documentation and is the canonical locus. No Musashi checkout existed
on the development machine at the time of this Release, so R0310's
secondary cross-check was not available and was not used — every claim
below is anchored to a numbered figure, table or section instead.

Four facts from that source shape this decision:

1. **The frame is the SIMPLE frame, not Group 0.** Table 6-3 places
   Interrupt in Group 1 alongside Trace/Illegal/Privilege; Section
   6.2.5 states "Group 1 and 2 exceptions use a short format exception
   stack frame"; Figure 6-5 shows it for the MC68000 as SR at SSP+0 and
   PC at SSP+2. This is byte-for-byte what `am_cpu_raise_exception` has
   pushed since R0279. Unlike ADR-0010's Address Error, there is NO new
   frame shape here.

2. **The autovector number is 24 + level.** Section 5 (interrupt
   acknowledge): "For an autovectored interrupt, the vector number used
   is $18 plus the interrupt level." Table 6-2 confirms independently:
   Level 1 Interrupt Autovector = vector $19 (25) at address $064,
   through Level 7 Interrupt Autovector = vector $1F (31) at address
   $07C.

3. **Exception entry sets the interrupt mask — this is the one
   genuinely new piece.** Section 6.2.5: "the S bit of the status
   register is set... Also, the T bit is cleared... For the reset and
   interrupt exceptions, the interrupt priority mask is also updated
   appropriately." Section 6.3.2: "the processor priority level is set
   to the level of the interrupt being acknowledged." Figure 2-4 places
   that mask at bits 10-8 (I2-I0), with T at bit 15 and S at bit 13 —
   confirming this codebase's own `AM_CPU_SR_IPL_MASK` (`0x0700`) and
   `AM_CPU_SR_IPL_SHIFT` (8), which have existed unused since R0003,
   are correct as written.

4. **The CPU, not the device, decides whether the interrupt is taken.**
   Section 6.3.2: "The status register contains a 3-bit mask indicating
   the current interrupt priority, and interrupts are inhibited for all
   priority levels less than or equal to the current priority"; level 7
   "cannot be inhibited by the interrupt priority mask, thus providing
   a 'nonmaskable interrupt' capability"; and "all lines negated
   indicates no interrupt request" — level 0 is a legal idle encoding,
   not an error.

A structural fact narrows the design further: this Release introduces
NO new CPU state. The mask already lives in `sr`; `am_cpu_t` gains no
field. The `AM_CPU_SR_IPL_MASK` field is currently written VIA ITS OWN
NAMED constant in exactly one place in `src/` (`am_cpu_reset`, which
sets it to 7 — itself confirmed by Section 6.3.1); it is additionally
written WHOLESALE, as part of the full 16-bit `sr`, by `handle_rte`,
by `MOVE <ea>,SR`, and by `ANDI/ORI/EORI #imm,SR` — none of those sites
treat the mask as a distinct field. It is never READ to gate anything
anywhere in the codebase. This Release makes it load-bearing for the
first time — the first field of `sr` other than Supervisor to be READ
in order to gate behavior, and the first to be selectively WRITTEN (as
its own field, not as part of a wholesale `sr` assignment) by exception
entry — precisely the arc ADR-0009 recorded for the Supervisor bit
("still never READ to gate or restrict any operation"), which R0281
later closed.

## Alternatives Considered

- **Defer the entire mechanism to Machine Timing, per ADR-0009's and
  ADR-0010's own wording.** Rejected. It conflates the mechanism with
  its wiring, which is the exact distinction ADR-0006 exists to draw.
  Interrupt recognition and entry are MC68000 architectural behavior,
  and the Roadmap's CPU Architecture charter is "Implement the complete
  architectural behavior of the Motorola MC68000." Deferring would also
  push a genuinely CPU-side decision (the SR mask comparison) into a
  milestone that owns scheduling, not CPU semantics — inviting it to be
  implemented in the wrong component later.

- **A bare entry primitive that always enters, with the priority-mask
  comparison left to the caller.** Rejected, on the top two priorities
  of Manifest Sec 7.3. On Historical Fidelity: Section 6.3.2 places the
  3-bit mask in the status register and the inhibit rule in the
  processor — the interrupting device presents a level on three pins
  and decides nothing. On Architectural Correctness: the caller would
  be a future Machine-Timing-layer loop, OUTSIDE the CPU module, and
  would have to read `cpu->sr & 0x0700` to make the decision — a direct
  read of CPU-owned state from outside its owner (Sec 15.6, restated in
  `am_cpu.h`'s own opening comment as "nothing outside this module may
  read or write them directly") and an implicit, duplicated contract
  between components (Sec 16.3 No Hidden Coupling). The only priority
  favouring it is Development Convenience, which Sec 7.3 states is
  never the deciding factor.

- **Extend `am_cpu_raise_exception`'s own signature with an optional
  "new interrupt mask" parameter.** Rejected for ADR-0010's own reason,
  unchanged: it would force all existing callers (ILLEGAL, TRAP, CHK,
  TRAPV, DIVU/DIVS zero-divide, Privilege Violation) to pass a
  placeholder for a field meaningless to them.

- **A fully standalone primitive that duplicates `am_cpu_raise_
  exception`'s frame-push logic and adds the mask update, mirroring
  ADR-0010's structure.** Rejected — and rejecting it is a deliberate
  reading of ADR-0010, not a departure from it. ADR-0010's load-bearing
  fact was that the Group-0 frame "has no way to be expressed" by the
  existing signature: a DIFFERENT SHAPE. Here the shape is IDENTICAL
  (Figure 6-5). Duplicating roughly 25 lines of frozen, heavily-tested
  frame mechanics — push order, explicit-`ssp` targeting, the disclosed
  partial-write non-atomicity, the error-propagation ladder — would
  create a second implementation of the same frame that must be kept in
  sync forever: a Maintainability regression (Sec 7.3 #3), a No Magic
  hazard (Sec 7.2), and contrary to Smallest Correct Change (Sec 6.5).
  More concretely, two ALREADY-FROZEN regression tests -
  `tests/machine/test_cpu_exception.c:126-139` and `tests/machine/
  test_cpu_trap.c:94-113` - explicitly assert that `am_cpu_raise_
  exception` PRESERVES `AM_CPU_SR_IPL_MASK` unchanged. Any design that
  modified `am_cpu_raise_exception` itself to update the mask would
  break both frozen tests. Composition - leaving the shared primitive
  untouched and applying the mask only in the new wrapper, after
  `am_cpu_raise_exception` returns - is therefore not merely the tidier
  option; it is the ONLY option that leaves both frozen tests green
  without editing them, which this project's own freeze discipline
  (Manifest Sec 11.2 *[R0455, 2026-09-11: the frozen-artifact rule is Manifest §36.2; §11.2 is the authority order after a freeze]*) would not permit absent a very strong reason that
  does not exist here.

- **Introduce `am_cpu_request_autovector_interrupt` as a new public
  CPU-level primitive that (a) performs the MC68000's own priority
  comparison itself, (b) COMPOSES `am_cpu_raise_exception` verbatim for
  the frame push and vector fetch, and (c) applies the interrupt-mask
  update afterwards; reporting whether the interrupt was taken through
  a mandatory `out_taken` flag, and wired to no loop and no device.**
  Chosen.

## Decision

R0324 introduces one new public primitive in `include/aminds/am_cpu.h`,
implemented in `src/machine/am_cpu.c`:

```c
am_status_t am_cpu_request_autovector_interrupt(am_cpu_t *cpu,
                                                am_memory_t *memory,
                                                uint8_t interrupt_level,
                                                int *out_taken);
```

**Name.** `request_`, not `raise_`. The two existing `am_cpu_raise_*`
primitives enter unconditionally; this one may decline. Reusing the
`raise_` prefix for a conditional entry would make the prefix ambiguous
(Sec 7.2). "Request" is the manual's own word: "An interrupt request is
made to the processor by encoding the interrupt request levels 1-7 on
the three interrupt request lines." `autovector` is in the name so that
the deliberate exclusion of device-vectored interrupts is visible in
the API itself — the same discipline ADR-0010 used when it declined to
genericize `vector_number` out of `am_cpu_raise_address_error`.

**Argument validation.** `cpu == NULL` or `out_taken == NULL` ->
`AM_ERROR_INVALID_ARGUMENT`; `!cpu->initialized` ->
`AM_ERROR_NOT_INITIALIZED` (the established two-check preamble every
CPU entry point in this codebase uses). `interrupt_level > 7` ->
`AM_ERROR_INVALID_ARGUMENT`: three request lines cannot encode it.

**Level 0 is valid and is a guaranteed no-op.** "All lines negated
indicates no interrupt request" (Section 6.3.2) — 0 is the idle
encoding a future polling caller will present on the overwhelming
majority of calls, not a caller error. Sets `*out_taken = 0`, returns
`AM_OK`, touches nothing.

**The recognition rule** (performed by this primitive, on CPU-owned
state only):

```
current_mask = (cpu->sr & AM_CPU_SR_IPL_MASK) >> AM_CPU_SR_IPL_SHIFT
taken = (interrupt_level == 7) || (interrupt_level > current_mask)
```

Level 7 is unconditionally taken ("cannot be inhibited by the interrupt
priority mask"); every other level is taken strictly above the mask
("interrupts are inhibited for all priority levels less than or equal
to the current priority"). When not taken: `*out_taken = 0`, `AM_OK`,
`cpu` and `memory` completely untouched — the manual's own "execution
continues with the next instruction."

**When taken**, in order:

1. `vector_number = 24 + interrupt_level` (Table 6-2 / Section 5 —
   written as the literal `24u` with the table cited in a comment,
   matching `am_cpu_raise_address_error`'s own `3u * 4u` precedent
   rather than introducing a new public constant).
2. `am_cpu_raise_exception(cpu, memory, vector_number)` is called and
   reused VERBATIM. It reads the handler address from
   `vector_number * 4`, pushes the 6-byte (PC, SR) frame onto `ssp`
   explicitly, sets Supervisor, clears Trace, and loads `pc`. The
   pushed SR carries the PRE-exception interrupt mask — which is
   exactly what `RTE` must restore.
3. If that call returns anything but `AM_OK`, this primitive returns
   that status immediately, sets `*out_taken = 0`, and applies NO mask
   update. `am_cpu_raise_exception`'s own contract leaves `cpu`
   completely untouched on failure; its disclosed partial-frame-write
   behavior on a failing second write (the PC half already committed to
   memory) is inherited unchanged and is restated in this primitive's
   own doc comment rather than silently inherited.
4. On `AM_OK`, the interrupt mask is set to the acknowledged level —
   the one genuinely new SR manipulation in this codebase's history:

   ```c
   cpu->sr = (uint16_t)((cpu->sr & ~(uint16_t)AM_CPU_SR_IPL_MASK)
                        | (uint16_t)((uint16_t)interrupt_level
                                     << AM_CPU_SR_IPL_SHIFT));
   ```

   `AM_CPU_SR_IPL_MASK` = `0x0700` = SR bits 10-8, `AM_CPU_SR_IPL_SHIFT`
   = 8, both confirmed against Figure 2-4. Supervisor (bit 13) and
   Trace (bit 15) were already handled by step 2; all five CCR bits
   (X/N/Z/V/C, bits 4-0) are untouched throughout.
5. `*out_taken = 1`, return `AM_OK`.

**Ordering fidelity, disclosed and structurally verified.** Real
hardware copies SR first, then sets S / clears T / sets the mask, then
pushes the copy. This implementation pushes the pre-exception SR
(correct) and then applies the mask to the post-entry SR. The FINAL
state is identical to hardware in every field — frame contents, `ssp`,
`pc`, S, T, I2-I0, CCR. The intermediate SR value (S set, T clear, OLD
mask) exists only between the return of `am_cpu_raise_exception` and
the mask-update statement, and is unobservable - not merely because the
codebase happens to be single-threaded today, but for a STRUCTURAL
reason verified directly against the code: `src/machine/am_memory.c`
does not `#include "aminds/am_cpu.h"` and `am_memory_t` (`am_memory.h`)
holds neither a CPU pointer nor any function pointer, so Memory has no
path to CPU state at all; the only function-pointer type in the
non-HAL codebase (`am_cpu_opcode_handler_t`, ADR-0007's own dispatch
table) is reachable only from `am_cpu_execute_instruction`, never from
`am_cpu_raise_exception`; the only file-scope static in `am_cpu.c` is
`const`, so no mutable global state exists to route an observer
through; and `am_cpu_raise_exception` itself calls only the RAW
`am_memory_read32`/`write32`/`write16` functions, never ADR-0011's own
`data_read16`/`data_write16`/`data_write32` wrappers - so it cannot
recurse back into the trap machinery and re-enter this call chain.
There is no callback, hook, observer, global, or re-entrant path of any
kind between the frame-push commit and the mask update.

**Implementation invariant.** Because this guarantee depends on there
being NO intervening call between the two steps, the mask-update
statement (step 4 above) MUST be the statement immediately following
the `AM_OK` check on `am_cpu_raise_exception`'s own return, with
nothing else executed in between. This is an invariant of the
implementation, not merely a description of it, and must be preserved
by any future edit to this function.

**Caller precondition, stated but not enforceable.** Section 6.3.2: "The
saved value of the program counter is the address of the instruction
that would have been executed had the interrupt not been taken."
`cpu->pc` is pushed verbatim; the caller must invoke this primitive at
an instruction boundary, with `pc` already pointing at the next
instruction. `am_cpu_execute_instruction` advances `pc` on completion,
so a future boundary-polling caller satisfies this naturally. Unlike
`handle_trap`, this primitive performs NO `pc` adjustment of its own:
there is no instruction length to account for.

**RTE requires no work.** `handle_rte` already restores the full `sr`
from the frame, including the interrupt mask, so the entry/return round
trip is complete on arrival. The BSR/RTS-style "don't leave a
how-do-you-get-back gap" obligation that R0279 had to discharge is
already discharged; this is recorded so that its absence from this
Release's scope reads as a finding, not an omission.

**Nothing is wired.** No dispatch-table row, no `am_machine_step`
change, no device. Unlike R0279 (ILLEGAL) and R0310 (odd `pc`), this
Release has no live in-codebase trigger and CANNOT have one: no MC68000
instruction raises an autovectored interrupt, and no interrupt source
exists. This is the pure ADR-0006 shape — reachable only from host-side
tests calling it directly — and it is forced by the ISA, not chosen for
convenience.

## Rationale

Manifest Sec 20.2 names exception handling as a required accuracy
dimension and Sec 20.1 names interrupts as part of the machine model.
The Roadmap's CPU Architecture charter is "Implement the complete
architectural behavior of the Motorola MC68000" — interrupt recognition
and entry are that behavior; polling and pacing are not.

Placing the priority comparison inside the CPU is the whole point of
the Release. It is where real hardware places it (Sec 7.3 priority 1),
it is the only placement that keeps `sr` readable by its owner alone
(Sec 15.6, Sec 16.3; Sec 7.3 priority 2), and it means the future
Machine Timing wiring Release inherits a single explicit function call
instead of an ISA rule it would have to re-derive.

Composing `am_cpu_raise_exception` rather than duplicating it keeps one
implementation of one frame shape (Sec 7.3 priority 3, Sec 6.5), and is
available here precisely BECAUSE the frame is the same — the condition
that was absent in ADR-0010 and present here.

## Consequences

- `AM_CPU_SR_IPL_MASK` becomes load-bearing for the first time since
  R0003 defined it: the first field of `sr` other than Supervisor to be
  READ in order to gate behavior, and the first to be selectively
  WRITTEN by exception entry.
- `am_cpu_t` gains no field. `am_memory.h`/`.c` gain nothing — zero
  diff. `am_machine.*` — zero diff, the same ADR-0006-style isolation
  R0004/R0279/R0310 each verified by `git diff`. `src/hal/**` — zero
  diff; interrupts touch no HAL boundary (Sec 14.4).
- `am_cpu_raise_exception` acquires its EIGHTH call site (verified
  against `src/machine/am_cpu.c`: seven existing sites already call it
  — DIVU's and DIVS's own zero-divide, ILLEGAL, Privilege Violation,
  TRAP, TRAPV, CHK) and its first INTERNAL one — the first time an
  exception-entry primitive is composed by another primitive rather
  than by an opcode handler. Its own behavior and signature are
  unchanged; two already-frozen tests
  (`test_cpu_exception.c:126-139`, `test_cpu_trap.c:94-113`) confirm it
  already preserves `AM_CPU_SR_IPL_MASK`, which this composition
  depends on and does not need to introduce.
- **Required validation coverage** (binding the recognition matrix
  into this ADR, not left to Gate 1 alone): every `(current mask,
  requested level)` pair at the boundary - `0/1` taken, `1/1` rejected,
  `1/2` taken, `5/6` taken, `6/6` rejected, `6/7` taken, `7/7` taken,
  `7/1` rejected, any level against `0` rejected/no-op - with `mask 7 /
  level 7` specifically noted as the ONLY row that exercises the
  nonmaskable clause (every other "taken" row is satisfied by the
  ordinary `level > mask` comparison alone, so this row cannot be
  treated as redundant with any other). Also required: the pushed SR
  contains the PRE-interrupt mask (tested with a non-zero prior mask,
  not just the all-zero case existing tests happen to use), the final
  SR carries the acknowledged level with all five CCR bits preserved
  bit-for-bit, `out_taken` asserted on both the taken and not-taken
  paths, the vector address for all seven levels
  (`0x64`/`0x68`/`0x6C`/`0x70`/`0x74`/`0x78`/`0x7C`), `pc` pushed with
  no adjustment, argument validation (`NULL`, uninitialized `cpu`,
  `level > 7`), failure propagation leaving the mask un-updated, and an
  RTE round trip restoring a NON-ZERO prior mask (verified absent from
  existing coverage). Level-7 edge/transition detection and anything
  requiring a polling loop are explicitly NOT required here — see
  Future Implications.
- This Release's primitive is reachable ONLY from host tests. That is
  weaker integration than R0279's and R0310's and is stated as such;
  Roadmap Sec 10 "Observable Progress" is satisfied the way R0004
  satisfied it, through direct, deliberate host-side invocation.
- Level 7's edge-triggered path is NOT modeled — only its
  level-comparison path. Real hardware also generates a level 7
  interrupt "each time the interrupt request level changes from some
  lower level to level 7" (Section 6.3.2). Detecting that transition
  requires remembering a previous sample, which requires a sampler,
  which requires the loop this Release deliberately does not build.
  A real, disclosed accuracy gap, in the same class as R0279's deferred
  RTE privilege check and R0310's IR placeholder — recorded in the
  primitive's own doc comment, in `specs/accuracy_classification.md`,
  and in `CPU_MILESTONE_STATE.md`'s Known Architectural Gaps Registry.
- Spurious Interrupt (vector 24), Uninitialized Interrupt (vector 15),
  device-vectored interrupts, the interrupt-acknowledge bus cycle,
  exception priority arbitration (Table 6-3), and STOP-state exit are
  all out of scope by construction — each requires machinery (a bus
  error model, a peripheral, a bus cycle, pending state, a stopped
  state) that does not exist in this codebase.
  > **Annotation, 2026-09-11 — ADR-0024 A1 (R0451, ratified 2026-09-11).** For the
  > interrupt-acknowledge bus cycle, the machinery now exists and the
  > cycle is **performed**: one CPU-space word read, class ESYNC, at
  > $FFFFF0 | level << 1, at the start of every autovectored entry
  > (`am_memory_iack_cycle`, called by `am_cpu_request_autovector_interrupt`
  > before it composes `am_cpu_raise_exception`; A1.2.1). ADR-0012's
  > implementation invariant is untouched: the acknowledge precedes the
  > composed call, and nothing is inserted between that call's AM_OK and
  > the mask update. (STOP-state exit and the stopped state were closed
  > earlier, by R0353.)
- The interrupt frame push is NOT alignment-checked at an odd `ssp`,
  inheriting R0323's own deliberate boundary for the trap machinery's
  own pushes (a genuine double-fault/HALT question requiring CPU state
  this codebase does not model). Unchanged, restated.

## Future Implications

**Revisit trigger for the intermediate-state guarantee.** The
unobservability argument above (see "Ordering fidelity") is a
structural property of TODAY's codebase - no bus model, no callback
mechanism, no re-entrant path - not a property of this primitive's own
design. If any of the following is ever introduced, this composition
must be re-examined before it ships: a Machine Bus mediating CPU<->
Memory access (ADR-0004/ADR-0005's own named future trigger), a
per-access cycle or bus-cycle accounting model (Machine Timing), or any
trace/diagnostic hook on `sr` writes (Manifest Sec 15.7 explicitly
contemplates observation tooling). Under a bus model, the composed
call remains correct as long as the intermediate SR is still never
pushed to Memory and never read back by the CPU itself; if that stops
being true, the most likely correct fix is passing the target mask
into a shared INTERNAL helper both `am_cpu_raise_exception` and this
primitive call, not duplicating the frame push.

Revisit this ADR when the Machine Timing milestone wires interrupts.
That Release, not this one, must supply all of the following, none of
which this primitive provides or presumes:

- **An interrupt-request / pending mechanism.** Real hardware presents
  a level continuously on IPL2-IPL0 and makes requests pending until an
  instruction boundary ("Interrupt requests arriving at the processor
  do not force immediate exception processing, but the requests are
  made pending. Pending interrupts are detected between instruction
  executions"). This primitive models the response to a request, never
  its arrival, its persistence, or its withdrawal.
- **The instruction-boundary poll.** Whoever owns the execution loop
  must call this primitive exactly once per boundary, with `pc` already
  pointing at the next instruction, and must honor `out_taken` — a
  `taken` result means the loop's next iteration begins in the handler.
- **Level 7 transition detection**, per the Consequences above. If a
  "previously presented level" is genuinely needed as CPU state at that
  point, that Release should decide whether it belongs on `am_cpu_t` or
  on the sampler — this ADR takes no position, and deliberately does
  not pre-commit a field.
- **STOP-state exit.** R0301 disclosed that STOP's "halt until
  interrupt" half is unobservable in the current single-call model. The
  Release that introduces a stopped state and the Release that
  introduces interrupt polling are the same Release, and should close
  both halves together.
- **Exception priority arbitration** (Table 6-3) once trace, traps and
  interrupts can be simultaneously pending.
- **CPU timing exposure** (Manifest Sec 20.3: the CPU "must expose
  timing information required by ... interrupt handling"). This Release
  exposes none, correctly — there is no clock to express it in.

Revisit also when the Custom Chipset milestone reaches Paula: INTENA/
INTREQ are a SECOND, independent masking layer (which chip sources
drive the IPL lines at all), distinct from and upstream of the SR mask
this ADR models. Both exist on real hardware; modeling one does not
pre-empt the other. Paula becoming a second actor on Memory is also the
trigger ADR-0004/ADR-0005 named for revisiting the Machine Bus — this
Release does not create it, because it introduces no interrupt source.

Device-vectored (non-autovectored) interrupts, if ever scoped, should
be a SEPARATE primitive taking a caller-supplied vector number, not a
parameter added to this one — the same "don't genericize prematurely"
instruction ADR-0010 left for `am_cpu_raise_address_error`.
