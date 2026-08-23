# R0353 — Release-Specific Documentation

The implementation narrative for the second half of ADR-0015. Five
things are worth keeping: a frozen test that asserted the absence of
what this Release adds; a specification number that is wrong in a way
its own arithmetic already contradicts; a parity effect a stopped CPU
creates by existing; the ADR-0012 re-examination, discharged with the
trace cited by line; and what "the three clauses are complete" does and
does not mean.

## 1. The one frozen test that could not survive, and why

`tests/machine/test_cpu_timing_exposure.c` carried, since R0326,
`test_the_interrupt_primitive_publishes_nothing`. Its central assertion
was that a taken autovectored interrupt leaves `last_instruction_timing`
untouched, because "vectors 24-31 are deliberately unmapped until H-6,
the autovectored interrupt-acknowledge duration and E-clock phase, is
resolved at the bus-wiring Release".

R0353 **is** the bus-wiring Release, and ADR-0015 Decision 10 resolved
the question in a direction R0326 did not anticipate: H-6 is **not**
resolved — the E-clock model is deferred to the milestone that must
build one for the CIAs regardless — and the entry publishes Table
8-14's printed cell anyway, as numbered convention X-C7, with the
footnote disclosed through `kind == CONVENTION`. Disclosure replaced
silence; it did not wait for certainty.

`specs/validation_strategy.md`'s zero-diff list did not foresee this. It
pinned every `tests/machine/test_cpu_*.c` at zero diff on the grounds
that "no CPU suite touches the new field's default-zero" — true of
`stopped`, and silent about publication. **The list is wrong on this one
point, and the specification's own Sec 2 is what makes it wrong**, so
the revision is disclosed rather than argued away: under the Manifest's
authority order (Sec 11.1) an approved specification outranks an
acceptance test, and a test asserting the absence of required behaviour
cannot survive the Release that adds it.

Handled as R0345 and R0352 handled their own frozen-suite revisions:
**rewritten, not replaced.** The function keeps its place and its
subject, under a name that says what it now asserts
(`..._publishes_convention_x_c7`); the superseded expectation is
recorded verbatim in the function's own header comment; and the half of
the old assertion that is *still true* — a NOT-taken request publishes
nothing at all — is asserted explicitly rather than lost. Net +3 checks.

## 2. `(4/3)` is a transcription slip; the granted-cycle arithmetic is right

`specs/boundary_poll_stop_semantics.md` Sec 6 says: "Documented (5/3) vs
real (4/3): one read short — the handler-prefetch S-1 pair member".

**The real counts are `(2/3)`, and the difference is THREE reads, not
one.** Verified against the body of `am_cpu_raise_exception` rather than
inferred: the vector `read32` is 2 word cycles, the pc push `write32` is
2, the sr push `write16` is 1. Two reads, three writes.

The correction is confined to that label. The **arithmetic in the same
sentence is already computed from the true counts** — "3 frame-push word
writes + 2 vector-read word cycles = 5 cycles = 10 CCK … remainder
22 − 10 = 12" — and the measured value is exactly 5 granted word cycles
and 10 CCK. So nothing in Sec 6 needs recomputing, X-C7's published
`44(5/3)` is unchanged, and the 22-CCK documented charge is unchanged.
Only the parenthesised `(4/3)` and the words "one read short" are wrong.

The three missing reads have **two distinct causes**, and conflating
them would write a false cause into the record (the same discipline
R0345 applied refusing to fold X-P8/9/10 into X-P1):

| missing | cause | already named as |
|---|---|---|
| −2 reads | the fetch of the first instruction of the handler routine, which Table 8-14's own header says its times include | disclosed simplification **S-1**; the identical pair **X-P15** records for RESET |
| −1 read | the interrupt-**acknowledge** cycle, which this model does not perform at all | ADR-0012's own scope boundary ("the interrupt-acknowledge bus cycle"); its real duration is **H-6**, open |

That −1 is not a defect and not a new gap: it is the very cycle Table
8-14's footnote assumes takes four clock periods, and the reason X-C7
is a CONVENTION rather than an EXACT cell in the first place.

Registered as exception-list entry **X-P16** (next free after X-P15) and
asserted with the recorded-difference discipline in
`test_the_entry_s_real_accesses_are_the_recorded_difference`, so the
list is enforced rather than narrated.

**Carried forward for Francesco:** the `(4/3)` / "one read short" phrase
in `specs/boundary_poll_stop_semantics.md` Sec 6 should be corrected to
`(2/3)` / "three reads short, two causes" if he ratifies this reading.
The specification is left as approved; this document is the record.

## 3. A stopped CPU flips the slot parity every colour clock

Clause (i) is **exactly one CCK** — an odd number. So **every halted
step flips the boundary's even/odd slot parity**, and a CPU that has
been halted for an odd number of colour clocks wakes up mis-phased with
respect to the 68000's even-slot grid.

Observed as a test failure, not predicted: `STOP #$2300` (4 CCK, even
boundary preserved) followed by one inhibited halted step (1 CCK) left
the wake-up entry starting on an ODD slot, so its first bus cycle paid
exactly one parity-denial CCK and the step cost **23**, not 22.

That is correct behaviour, and it belongs to the same H-3 class R0352
found for PAL line lengths: the documented total is charged in full and
the wait sits **on top of** it, never inside it. What is new is the
mechanism — R0352's re-phasing came from the beam structure (227-CCK
odd lines); this one comes from the CPU's own idleness, and it happens
on any halt of odd duration, on any line. The test now asserts the
parity before the entry, the 22 + 1 total, and the re-phasing after it,
so the number is derived rather than fitted.

A stopped 68000 waiting for an interrupt is exactly the state real Amiga
software spends idle time in, so this is not an exotic path.

## 4. ADR-0012's re-examination, discharged — the trace, cited by line

ADR-0012's "Ordering fidelity" section named three future changes, any
of which would require the composed interrupt entry to be re-examined
**before it ships**: a Machine Bus mediating CPU↔Memory access, a
per-access cycle or bus-cycle accounting model, and any trace/diagnostic
hook on `sr` writes. Two of the three have now fired. The re-examination
was performed here, against the implemented bus path, and its finding is
that the composition **remains correct**.

The trace, in `src/machine/am_cpu.c` at the state this Release leaves it:

- **1688** — `am_memory_read32(memory, vector_address, &handler_address)`:
  the vector fetch, now 2 timed word bus cycles.
- **1698** — `am_memory_write32(memory, new_ssp + 2u, cpu->pc)`: 2 timed
  word cycles.
- **1702** — `am_memory_write16(memory, new_ssp, old_sr)`: 1 timed word
  cycle, and `old_sr` was captured at **1693**, before anything was
  modified. **The PRE-entry SR is what reaches memory.**
- **1709** — `cpu->sr = (old_sr | SUPERVISOR) & ~TRACE`. This is where
  the intermediate SR (S set, T clear, OLD mask) comes into existence —
  **after the last bus cycle of the entry, not before it.**
- **1718** — `return AM_OK`.
- **1826** — the composed call returns into
  `am_cpu_request_autovector_interrupt`.
- **1827–1830** — the `AM_OK` check and its failure return.
- **1837–1838** — the mask update. Between 1830 and 1837 there is a
  comment and nothing else: **no call of any kind**, exactly as
  ADR-0012's implementation invariant requires.

Under the bus model the argument is now **stronger** than the one R0324
could make, and the reason is worth stating: the intermediate SR is
created at 1709, and every bus cycle of the entry has already completed
by then. So during the window in which the intermediate value exists,
**no bus cycle occurs at all** — which means `am_bus_cpu_cycle` is not
entered, which means `am_chipset_tick` is not entered, which means no
clocked participant runs. The unobservability no longer rests only on
"nothing can reach the CPU"; it rests on "nothing runs".

One honest nuance, recorded because the invariant is stated absolutely:
there **is** a call between 1709 and 1718 — `timing_exception_entry_cell`
at **1715**. It is a file-local pure function that does not receive
`cpu` at all, and for the interrupt autovectors (25–31) it returns 0, so
its guarded publication is not even reached. ADR-0012's invariant is
about the window between the composed **return** and the mask update,
and that window contains nothing.

The third structural check (spec Sec 5(c)) is enforced mechanically on
every `verify` run rather than asserted once here:
`tests/check_bus_discipline.sh` confirms `src/machine/am_chipset.c`
contains zero references to `am_cpu` — no participant reachable from the
catch-up loop has any path to `am_cpu_t`. R0353's `am_chipset_ipl`
deliberately keeps it that way: the chipset presents a level, and the
CPU decides, on CPU-owned state, which is where real hardware decides
it.

**The trigger that has NOT fired** is the third one, an `sr` write hook.
The obligation stands for whoever adds one; it is restated in
`am_cpu.h`'s own doc comment so it is not lost with this document.

## 5. What "the three clauses are complete" does and does not mean

Complete: every step is now clause (i), (ii) or (iii), chosen by machine
state and never by the caller; a stopped CPU is real; an interrupt can
be recognised at a boundary; and clause (ii) is charged through the same
`am_bus_instruction_boundary` clause (iii) uses — one charging path, no
special case, which is what keeps X-C6's invariant, the odd-`n` refusal
and the settle-on-failure contract applying to an entry automatically.

Not complete, and disclosed rather than implied:

- **No real source.** `am_chipset_t::ipl` is deterministic interface
  state that tests drive. Paula's INTENA/INTREQ — a second, independent
  masking layer deciding which chip sources drive the IPL lines at all,
  upstream of the SR mask — is Custom Chipset work.
- **No acknowledge cycle, no E clock.** H-6 is open, which is precisely
  why X-C7 is a convention. See Sec 2.
- **No priority arbitration.** At a boundary the only externally pending
  exception is the interrupt; an instruction's own exceptions arise
  inside clause (iii). There is nothing to arbitrate until a second
  boundary-pending source exists, so no arbiter was written for a
  one-element set (Manifest Sec 6.5). The obligation to implement Table
  6-3's ordering is named **at the poll itself** in `am_machine.c`,
  where whoever adds trace, an external reset, or a real source will be
  standing.
- **No trace exception**, so STOP's other documented exit is not
  modelled — stated in `am_cpu_t::stopped`'s own doc comment.

## 6. One smaller note

**Where the granted-cycle count is zeroed moved, and it is not a
refactor.** R0352 zeroed `bus.cpu_word_cycles` immediately before
`am_cpu_execute_instruction`; it is now zeroed at the very top of the
step, ahead of the poll. That is required, not tidier: clause (ii)'s
entry performs real bus cycles and is charged by the same boundary, so
its accounting has to start from zero too. Clause (iii) is unaffected —
between the top of the step and the old position the only code that can
run is the poll, which performs bus cycles only when the entry is taken,
and a taken entry returns through clause (ii) without ever reaching
clause (iii). R0352's own reason for zeroing at the START rather than at
a successful boundary (a failed step must retry deterministically)
survives verbatim.
