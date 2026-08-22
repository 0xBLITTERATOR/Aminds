# R0324 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with
explicitly disclosed scope boundaries** (Manifest Sec 4.2).

- The interrupt-recognition rule (level 7 unconditional, every other
  level strictly above the current mask, level 0 always idle) is
  implemented exactly as the M68000 User's Manual Section 6.3.2
  describes it, verified against primary source before any code was
  written.
- The exception frame pushed on a taken interrupt is byte-for-byte the
  same simple 6-byte (PC, SR) frame `am_cpu_raise_exception` already
  implements and every other Group 1/2 exception in this codebase
  already uses — correct per Table 6-3 and Figure 6-5.
- The autovector formula (`24 + level`) is verified against two
  independent primary-source loci (Section 5's own prose statement and
  Table 6-2's own vector assignment table).
- **The final CPU state after a taken interrupt is identical to real
  hardware in every field** — frame contents, `ssp`, `pc`, Supervisor,
  Trace, the interrupt mask, and all five CCR bits. The intermediate
  ordering (this implementation pushes the frame, then updates the
  mask, whereas real hardware conceptually updates the mask before
  pushing the already-updated SR) produces a genuinely different
  INTERMEDIATE state that is verified, not assumed, to be
  unobservable in this codebase's own current architecture (see
  ADR-0012's own "Ordering fidelity" section for the full structural
  argument) — disclosed explicitly, with a named revisit trigger for
  when it would need re-examination.
- **Level 7's own edge-triggered path is NOT modeled** — only its
  level-comparison path. Real hardware also generates a level 7
  interrupt on a transition from a lower level, which requires
  remembering a previous sample (a sampler this Release deliberately
  does not build). A genuine, disclosed accuracy gap, in the same
  class as R0279's own deferred RTE privilege check and R0310's own IR
  placeholder.
- **No interrupt source, no pending-request mechanism, no IACK bus
  cycle, no device-vectored interrupts, no spurious/uninitialized
  interrupt vectors, no exception priority arbitration, no STOP-state
  exit** — each requires machinery (a bus model, a peripheral, pending
  state, a stopped state) that does not exist anywhere in this
  codebase, disclosed as out of scope by construction, not by
  oversight.
- **The interrupt frame push is NOT alignment-checked at an odd
  `ssp`** — inherited unchanged from R0323's own deliberate boundary
  for the trap machinery's own pushes (a genuine double-fault/HALT
  question requiring CPU state this codebase does not model).
- **This primitive is reachable only from host-side tests** — no
  MC68000 instruction raises an autovectored interrupt, and no
  interrupt source exists in this codebase, so unlike every other
  exception-entry primitive (ILLEGAL, TRAP, Address Error), this one
  has no live in-codebase trigger and cannot have one. This is the
  same isolation-not-absence posture ADR-0006 established for
  `am_cpu_execute_instruction` itself.
- No bus-cycle timing is modeled for the trap itself (unchanged
  posture, every prior exception-related Release).
