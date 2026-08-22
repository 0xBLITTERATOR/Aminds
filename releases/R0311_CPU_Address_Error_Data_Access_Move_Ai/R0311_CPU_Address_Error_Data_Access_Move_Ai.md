# Release R0311
## CPU Address Error, data-access alignment — MOVE AI slice

**Release ID:** R0311
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0311 begins the data-access Address Error rollout ADR-0010/R0310
explicitly deferred: word/long alignment checking for individual
instruction handlers' own computed-effective-address Memory reads and
writes, as opposed to R0310's own single instruction-fetch trigger.
This Release proves the general mechanism (a CPU-level wrapper layer,
ADR-0011) on one small, representative slice — MOVE's own plain
Address Register Indirect forms — rather than attempting the full
~1165-handler sweep in one pass. This is the seventy-second Release
executed under the CPU Release Optimization Protocol.

---

# 2. Architectural Rationale

**Alignment is a CPU bus property, not a RAM property**: on real
hardware, the 68000's own bus interface unit raises the fault before
any bus cycle happens — the check belongs CPU-side of the ADR-0005
boundary, not inside the Memory subsystem. `am_memory_read16`/
`read32`/`write16`/`write32` remain pure storage operations with no
CPU-state access, unchanged by this Release.

**A wrapper layer, not a Memory-level status code**: extending
`am_memory_*`'s own return type with a new "misaligned" status was
considered and rejected (see ADR-0011) — it cannot carry the fault
address, direction, or function code the Group-0 frame needs without
side-band mutable state on `am_memory_t`, violating State Ownership
(Manifest Sec 15.6). Instead, four file-local wrappers in `am_cpu.c`
(`data_read16`, `data_read32`, `data_write16`, `data_write32`) check
oddness before delegating, and raise the trap themselves via R0310's
own `am_cpu_raise_address_error`, reused verbatim.

**Extension-word and vector-table reads correctly need no check**: 
every extension-word read happens at `cpu->pc + even offset` (`pc`
itself guaranteed even at handler entry by R0310's own instruction-
fetch check), and vector-table reads happen at `vector * 4`. Neither
path can ever produce an odd address — only a COMPUTED effective
address (An-derived, displacement-derived, indexed, absolute, or
immediate-supplied) can be odd, and only those call sites need
wrapping.

**One representative slice, not the full sweep**: matching R0310's
own "prove the mechanism on the simplest trigger first" discipline,
now applied to breadth of call sites rather than addressing-mode
variety. MOVE's own plain Address Register Indirect forms (`MOVE.W/L
(An),Dn` and `MOVE.W/L Dn,(An)`) were chosen as the slice: the
codebase's own OLDEST memory-addressing family (R0025-R0028),
covering both read and write direction and both checkable sizes in
four small handlers, with a uniform three-line conversion pattern
that the remaining rollout can now replicate mechanically.

**A disclosed, deterministic pushed-`pc` choice**: the converted
handlers push the faulting instruction's own address (handlers never
advance `pc` before their own accesses succeed — an existing,
long-established discipline that makes this deterministic). Real
hardware's own mid-instruction value is less deterministic (Musashi
itself pushes its own mid-instruction `REG_PC`); this codebase's own
choice is the more debuggable one, stated explicitly in ADR-0011
rather than left implicit.

**Zero regressions found**: unlike R0310 (which found two pre-existing
tests relying on odd-`pc` tolerance), a full `verify` run immediately
after the implementation change — before any new test was written —
found no pre-existing test using an odd data address for any of the
four converted handlers.

---

# 3. Engineering Goal

Introduce the CPU-level wrapper layer for data-access alignment and
prove it correctly on one representative handler family, establishing
a mechanical conversion pattern the remaining rollout can follow.

---

# 4. Scope

### Included

- New ADR-0011, documenting the wrapper-layer decision
- Four new file-local wrapper functions in `am_cpu.c`: `data_read16`,
  `data_read32`, `data_write16`, `data_write32`, plus the small
  `data_access_function_code` helper
- Conversion of exactly four handlers: `handle_move_w_ai_dn`,
  `handle_move_l_ai_dn`, `handle_move_w_dn_ai`, `handle_move_l_dn_ai`
- New test file `tests/machine/test_cpu_address_error_data.c` (22
  checks across 8 test functions)

### Excluded

- Every OTHER word/long data-access call site in the codebase
  (roughly 1160 handlers) — a disclosed, tracked, mechanical rollout
  campaign for future Releases, not a silent gap
- Byte-sized accesses of any kind — real MC68000 hardware has no
  alignment constraint on byte accesses, unaffected by this Release
- Stack-operation alignment (BSR/JSR/PEA pushes, RTS/RTR/RTE pops,
  exception-frame pushes themselves at an odd `ssp`) — a related but
  distinct question (ADR-0011's own Future Implications), deliberately
  not folded into the data-access campaign
- A persistent instruction-register field on `am_cpu_t` — the pushed
  IR value for data-access traps remains the same disclosed
  `0x0000` placeholder R0310 established
- Privilege Violation, Interrupts/autovectoring
- Any change to `am_memory.h`/`.c`, `am_machine.c`/`.h`,
  `am_status.h` — zero diff, verified
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

`am_cpu_raise_address_error` (R0310/ADR-0010, reused verbatim for the
data-access trigger). ADR-0011's own alternatives analysis.

---

# 6. Inputs

- ADR-0010's own Future Implications section, naming the data-access
  rollout explicitly as the next candidate
- The existing `am_memory_read16`/`read32`/`write16`/`write32`
  contracts (unchanged, consulted to confirm the wrapper boundary)
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- Four MOVE handlers correctly trap Address Error on an odd data
  address, before any Memory byte is touched
- `tests/machine/test_cpu_address_error_data.c` — 22 checks, all
  passing
- Zero regressions in the pre-existing suite
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
docs/adr/
    0011-data-access-alignment-wrapper-layer.md   (NEW ADR)

src/machine/
    am_cpu.c        (add data_read16/32, data_write16/32,
                     data_access_function_code; convert four
                     handle_move_*_ai_dn/dn_ai handlers)

tests/machine/
    test_cpu_address_error_data.c   (NEW FILE, 22 checks)

CMakeLists.txt   (new test_cpu_address_error_data executable + verify
                  target wiring)
```

`include/aminds/am_cpu.h`, `src/machine/am_machine.c`,
`include/aminds/am_machine.h`, `include/aminds/am_status.h`,
`include/aminds/am_memory.h` / `src/machine/am_memory.c`, and every
other pre-R0311 test file are explicitly NOT in this list. The four
new wrapper functions are file-local `static` — no header changes are
needed to introduce them.

---

# 9. Acceptance Criteria

R0311 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 22 new checks pass;
- all other prior test suites continue to pass unchanged, with zero
  corrections needed;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `include/aminds/am_cpu.h`, `src/machine/am_machine.c`,
  `include/aminds/am_machine.h`, `include/aminds/am_status.h`,
  `include/aminds/am_memory.h` / `src/machine/am_memory.c` is empty;
- a dedicated test confirms both read-direction handlers
  (`MOVE.W/L (An),Dn`) trap on an odd source address before the
  destination register is touched;
- a dedicated test confirms both write-direction handlers
  (`MOVE.W/L Dn,(An)`) trap on an odd destination address before any
  Memory byte is written;
- a dedicated test confirms the data-space function codes (5 =
  supervisor, 1 = user), distinct from R0310's own program-space
  codes (6/2);
- a dedicated test confirms even addresses are completely unaffected;
- a dedicated test confirms byte accesses at an odd address are
  completely unaffected (no alignment constraint exists for them);
- a dedicated test confirms the pushed `pc` is the faulting
  instruction's own deterministic address;
- a dedicated test confirms determinism across two identical
  instances.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_address_error_data`'s own
22 checks, all passing. Given `cpu->a[0] = 0x101` (odd) and a vector-3
handler address of `0x200`: executing `MOVE.W (A0),D1` leaves
`cpu->pc = 0x200` and `D1` completely unchanged, with the pushed
frame's own fault address field reading `0x101` and the status word
correctly encoding a read, data (not instruction) access with
function code 1 (user data).

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_address_error_data`
  (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (ADR-0011's own alternatives analysis
  performed before any code was written; the four-handler slice
  chosen specifically for its coverage of both direction and both
  checkable sizes with minimal blast radius)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (**new ADR-0011** — the second new ADR
  in consecutive Releases, following ADR-0010/R0310)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — the full
  `verify` target was run IMMEDIATELY after the implementation change
  (before writing new tests), matching R0310's own discipline for
  changes touching shared handler code, surfacing zero regressions;
  all 22 new checks passed on the first test run
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

The remaining ~1160 word/long data-access call sites (a disclosed,
tracked, mechanical rollout campaign for future Releases). Byte-access
alignment (none exists on real hardware). Stack-operation alignment.
A persistent instruction-register field. Privilege Violation.
Interrupts/autovectoring. Any change to `am_memory.h`/`.c`,
`am_machine.c`/`.h`, `am_status.h`. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidate: continuing
the data-access Address Error rollout campaign to the next handler
family (the conversion pattern is now mechanical — a three-line
change per call site — so batches should follow the Optimization
Protocol's own batching guidance rather than one-family-per-Release),
or Interrupts/autovectoring once/if the Machine Timing milestone
becomes relevant.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0311_CPU_Address_Error_Data_Access_Move_Ai/
    ├── R0311_CPU_Address_Error_Data_Access_Move_Ai.md
    ├── specs/
    │   ├── data_access_alignment_semantics.md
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
