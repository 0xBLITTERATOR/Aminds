# Release R0324
## CPU Autovectored Interrupt Entry — standalone primitive

**Release ID:** R0324
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0324 closes ADR-0009's own second and last named extension point for
this codebase's exception architecture: Interrupts/autovectoring
(Address Error, the first, closed at R0310-R0323). It introduces
`am_cpu_request_autovector_interrupt` — a standalone, directly-callable
CPU primitive implementing the MC68000's own interrupt-recognition
decision (comparing a presented interrupt level against the CPU's own
interrupt priority mask) and entry (the same simple exception frame
`am_cpu_raise_exception` already pushes, plus updating the interrupt
mask to the acknowledged level). This is the eighty-fifth Release
executed under the CPU Release Optimization Protocol, and the first to
require Gate 2 escalation to Opus in this session (per the Concurrent
Release Protocol's own Gate Model Policy, rule 13).

---

# 2. Architectural Rationale

Full architectural reasoning lives in **ADR-0012**
(`docs/adr/0012-autovectored-interrupt-entry.md`), Accepted after two
Opus architecture reviews (an initial Gate 2 review and an independent
verification pass Francesco specifically requested, focused on
verifying — not assuming — that the intermediate CPU state between the
composed `am_cpu_raise_exception` call and the interrupt-mask update
is genuinely unobservable). Summary of the decision:

- **Mechanism now, wiring later** — the same ADR-0006 distinction
  already applied three times (R0004, R0279, R0310): a primitive
  invoked as a single, deliberate, externally-triggered event does not
  violate Manifest Sec 20.3's "must not advance independently" rule,
  regardless of whether anything calls it from a loop yet.
- **The CPU itself performs the priority comparison** — verified
  against Section 6.3.2 of the M68000 User's Manual, and against this
  codebase's own State Ownership rule (`am_cpu.h`'s own opening
  comment: "nothing outside this module may read or write [CPU
  registers] directly").
- **Composition, not duplication** — `am_cpu_raise_exception` is reused
  verbatim for the frame push (confirmed: interrupts use the same
  simple 6-byte frame, not Address Error's Group-0 frame), with the
  interrupt-mask update applied as a single, explicit statement
  immediately after it returns `AM_OK`. Two already-frozen tests
  (`test_cpu_exception.c:126-139`, `test_cpu_trap.c:94-113`) already
  assert `am_cpu_raise_exception` preserves the interrupt mask, so
  composition is not merely cleaner than duplication — duplication
  would break those tests.
- **The intermediate-state safety argument is structurally verified**,
  not assumed: `am_memory.c` does not include `am_cpu.h` and has no
  path to CPU state at all; the codebase's only function-pointer type
  is unreachable from `am_cpu_raise_exception`; no mutable global state
  exists; and `am_cpu_raise_exception` uses only the raw `am_memory_*`
  calls, never ADR-0011's `data_*` wrappers, so it cannot recurse back
  into the trap machinery.

---

# 3. Engineering Goal

Implement `am_cpu_request_autovector_interrupt` as a standalone,
fully host-tested CPU primitive, introducing no new CPU state, no
wiring into any execution loop, and zero diff on `am_machine.*`,
`am_memory.*`, and `src/hal/**`.

---

# 4. Scope

### Included

- New primitive `am_cpu_request_autovector_interrupt(am_cpu_t *cpu,
  am_memory_t *memory, uint8_t interrupt_level, int *out_taken)` in
  `include/aminds/am_cpu.h` / `src/machine/am_cpu.c`
- The MC68000's own interrupt-recognition rule (level 7 always taken;
  every other level taken only strictly above the current interrupt
  mask; level 0 a valid no-op; levels 8-255 invalid arguments)
- Composition of `am_cpu_raise_exception` for the frame push (vector =
  24 + level), followed by the interrupt-mask update to the
  acknowledged level
- New test file `tests/machine/test_cpu_interrupt.c`, covering the
  full recognition matrix and every field of the resulting CPU/frame
  state, per ADR-0012's own bound "Required validation coverage"

### Excluded (all per ADR-0012's own explicit scope boundary)

- Any interrupt-request/pending mechanism, INTENA/INTREQ, or any
  interrupt SOURCE
- Wiring into `am_machine_step` or any execution loop
- The interrupt-acknowledge bus cycle, CPU-space (FC=7) cycles, VPA/
  AVEC/DTACK/BERR
- Device-vectored (non-autovectored) interrupts
- Spurious Interrupt (vector 24) and Uninitialized Interrupt (vector
  15)
- Level 7 edge/transition detection (only the level-comparison path is
  modeled — a disclosed accuracy gap, see Section 9)
- Exception priority arbitration (Table 6-3)
- STOP-state exit
- Alignment checking on the interrupt frame push at an odd `ssp` —
  inherits R0323's own deliberate boundary for the trap machinery's
  own pushes
- Any new field on `am_cpu_t`, any new `am_status_t` value, any change
  to `am_cpu_raise_exception`'s own signature or behavior
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

`am_cpu_raise_exception` (R0279/ADR-0009, reused verbatim, zero
changes). `AM_CPU_SR_IPL_MASK` / `AM_CPU_SR_IPL_SHIFT` (existing since
R0003, previously written-but-never-read).

---

# 6. Inputs

- ADR-0009's own Future Implications section, naming Interrupts/
  autovectoring as the second and last remaining extension point
- The M68000 8-/16-/32-Bit Microprocessors User's Manual
  (Motorola/Freescale, ninth edition), Section 6 "Exception
  Processing" and Section 2.1.3 "Status Register" — consulted directly
  as the Authorized Technical Ground Truth for this Release (the PRM
  named in Manifest Sec 4.3.1 was encrypted and could not be text-
  extracted in this environment; the User's Manual is the same
  vendor's own documentation and the canonical locus for exception
  processing specifically, which the PRM does not cover at this
  depth — disclosed per Sec 4.3.1/6.4)
- `am_cpu_raise_exception`'s own existing implementation, `handle_rte`,
  and the existing frozen exception test suites, all read directly
  during Gate 2's own two review passes

---

# 7. Outputs

- `am_cpu_request_autovector_interrupt`, fully host-tested via direct
  calls, correctly implementing the MC68000's own interrupt-
  recognition and entry behavior
- `tests/machine/test_cpu_interrupt.c` — the full recognition matrix
  and frame/state validation ADR-0012 requires
- Zero regressions in the pre-existing suite
- A passing static check confirming no dynamic allocation was
  introduced
- ADR-0012, Accepted

---

# 8. Deliverables

```
docs/adr/
    0012-autovectored-interrupt-entry.md   (NEW ADR, Accepted)

include/aminds/
    am_cpu.h        (add am_cpu_request_autovector_interrupt's own
                     declaration and full doc comment)

src/machine/
    am_cpu.c        (add am_cpu_request_autovector_interrupt,
                     implemented immediately after
                     am_cpu_raise_address_error)

tests/machine/
    test_cpu_interrupt.c   (NEW FILE)

CMakeLists.txt   (new test_cpu_interrupt executable + verify target
                  wiring)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `src/hal/**`, and every pre-R0324 test file
are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0324 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_interrupt.c` passes, covering at minimum:
  the boundary recognition matrix (`0/1` taken, `1/1` rejected, `1/2`
  taken, `5/6` taken, `6/6` rejected, `6/7` taken, `7/7` taken — the
  ONLY row exercising the nonmaskable clause — `7/1` rejected, any
  level against `0` rejected/no-op with `cpu`/`memory` byte-for-byte
  unchanged); the pushed SR contains the PRE-interrupt mask (tested
  with a non-zero prior mask); the final SR carries the acknowledged
  level with all five CCR bits preserved bit-for-bit; `out_taken`
  correct on both the taken and not-taken paths; the vector address
  for all seven levels (`0x64`/`0x68`/`0x6C`/`0x70`/`0x74`/`0x78`/
  `0x7C`); `pc` pushed with no adjustment; argument validation (`NULL
  cpu`, `NULL out_taken`, uninitialized `cpu`, `interrupt_level > 7`);
  failure propagation (vector-read and frame-write failures) leaving
  the mask un-updated and `cpu` completely untouched; an RTE round
  trip restoring a NON-ZERO prior mask;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/
  am_machine.h`, `include/aminds/am_status.h`, `include/aminds/
  am_memory.h` / `src/machine/am_memory.c`, and `src/hal/**` is empty;
- `am_cpu_raise_exception`'s own signature and behavior are unchanged,
  confirmed by its own pre-existing tests continuing to pass without
  modification.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_interrupt`'s own checks,
all passing. Given `cpu->sr` with an interrupt mask of 5 (bits 10-8 =
`101`): `am_cpu_request_autovector_interrupt(cpu, memory, 6,
&out_taken)` sets `out_taken = 1`, pushes a 6-byte frame at `ssp-6`
(PC then the OLD sr, mask still 5), loads `pc` from vector 30
(`0x78`), and leaves `cpu->sr`'s own mask at 6 (the acknowledged
level) with Supervisor set, Trace clear, and every CCR bit unchanged.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_interrupt` (see
  Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (Sonnet; concluded genuinely new
  architecture, no new CPU state; escalated per Gate Model Policy rule
  13)
- Gate 1 — Specification Approval (Sonnet; this document and its own
  `specs/` folder, written against the already-reviewed and approved
  ADR-0012 rather than a pre-review sketch)
- Gate 2 — Architecture Review (Opus, `gate-architecture-review`
  subagent, TWO passes: an initial review producing the original
  ADR-0012 draft, and an independent verification review Francesco
  specifically requested — focused on verifying, not assuming, the
  intermediate-CPU-state safety argument by tracing the actual code.
  Verdict: APPROVE WITH MINOR CHANGES; seven factual/evidential
  corrections applied; Francesco approved the corrected ADR-0012)
- Gate 3 — Implementation Readiness (Opus, `gate-new-mechanism-
  implementation` subagent — acceptance tests first, then the smallest
  correct implementation satisfying ADR-0012)
- Gate 4 — Dual-Layer Validation (Sonnet; Host-Side; Bare-Metal Target
  Not Applicable, per Section 11) — `verify` run immediately after the
  implementation change, per this project's own "verify before writing
  new tests" discipline; zero-diff confirmed on `am_machine.*`,
  `am_memory.*`, `src/hal/**`
- Gate 5 — Release Freeze (Sonnet)

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Everything listed in Section 4's own Excluded list. Restated: no
interrupt source or pending-request mechanism, no execution-loop
wiring, no IACK bus cycle, no device-vectored interrupts, no spurious/
uninitialized interrupt vectors, no level-7 edge detection, no
exception priority arbitration, no STOP-state exit, no alignment
checking on the trap machinery's own frame push, no new CPU state, no
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

With this Release, ADR-0009's own two named extension points for
`am_cpu_raise_exception` (Address Error, Interrupts/autovectoring) are
both closed. Every named mnemonic and every named exception mechanism
this milestone's own tracking has carried is now addressed. Standing
candidates: the 21 ambiguous SP-relative sites are already closed
(R0323); the Machine Timing milestone (a separate Roadmap milestone)
is the natural next major body of work, though opening it is
Francesco's own decision, not an automatic continuation of the CPU
Architecture Release Optimization Protocol.

---

# 16. Release Directory Structure

```
releases/
└── R0324_CPU_Interrupt_Autovector/
    ├── R0324_CPU_Interrupt_Autovector.md
    ├── specs/
    │   ├── interrupt_autovector_semantics.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/
    │   └── README.md
    ├── host/
    │   └── validation_report_template.md
    ├── target/
    │   └── NOT_APPLICABLE.md
    ├── docs/
    │   └── README.md
    └── src/
        └── README.md
```
