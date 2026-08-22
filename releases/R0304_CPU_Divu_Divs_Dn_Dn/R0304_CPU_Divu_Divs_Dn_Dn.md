# Release R0304
## CPU Arithmetic — DIVU.W/DIVS.W Dy,Dx

**Release ID:** R0304
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0304 implements `DIVU.W` and `DIVS.W`, scoped to the `Dy,Dx`
register-direct source form only. This is the first instruction
family in this codebase's own history with TWO independent failure
paths for the same operation: divide-by-zero TRAPS, quotient overflow
ABORTS WITHOUT TRAPPING. This is the sixty-fifth Release executed
under the CPU Release Optimization Protocol, and the first release
opened after the Concurrent Release Execution protocol extension was
added — evaluated and found not viable for a concurrent batch this
time (see Section 2).

---

# 2. Architectural Rationale

**Concurrent-batch evaluation (per the new protocol)**: at Gate 0,
every standing candidate remaining in the milestone's own backlog
(`DIVU`/`DIVS`, `MOVEM`, `MOVEP`, Address Error) was checked against
the Concurrent Release Execution protocol's own dependency gate. All
four introduce genuinely new architecture or CPU state, which the
protocol's own rule 3 requires stay singleton releases. No pair of
these candidates is eligible to run concurrently; R0304 therefore
proceeds as a single, sequential release, exactly as every prior
Release in this milestone has.

**Encoding derived from MULU's/MULS's own already-proven opmode-bit-8
substitution**: `DIVU`/`DIVS` occupy OR's own top nibble (`1000`),
opmode `011` (DIVU) / `111` (DIVS) — the mirror-image territory of
MULU/MULS in AND's own top nibble. MASK `0xF1F8`, MATCH `0x80C0`
(DIVU) / `0x81C0` (DIVS), the exact opmode-bit-8 (`+0x0100`)
substitution MULU→MULS's own `0xC0C0`→`0xC1C0` shift already
established.

**Two genuinely different failure paths**: division by zero is
architecturally undefined and MUST trap (vector 5, Zero Divide,
reusing `am_cpu_raise_exception` verbatim — the same "cannot proceed"
posture CHK's/TRAPV's own trap paths already established). Quotient
overflow is architecturally DEFINED to simply abort the write and set
`V`, with NO trap at all — the first instruction in this codebase's
own history where one operation has two independently-triggered,
non-equivalent failure outcomes.

**CCR resolution on overflow deliberately matches CHK's own R0298
choice, not ABCD's own R0293 choice**: on overflow, `Dx` is left
COMPLETELY UNCHANGED — a genuine value no-op, the identical shape
CHK's own in-bounds path already established. `N`/`Z` are therefore
left completely UNTOUCHED too, since (unlike ABCD/SBCD/NBCD's own
always-executing CCR update) there is genuinely no data value to
reflect on this path.

**The INT32_MIN/-1 undefined-behavior guard**: DIVS's own most-
negative-dividend-by-`-1` case is detected via a bit-pattern
comparison (`dividend_bits == 0x80000000u && divisor == -1`) BEFORE
any signed division is performed, avoiding the C-level undefined
behavior `INT32_MIN / -1` would otherwise invoke — the same house
style CLR's/NEG's own `0x80000000u`-masked boundary checks already
use.

**The canary-opcode correction, and a discarded incorrect attempt,
disclosed rather than hidden**: implementing DIVU.W at `0x80C0` makes
two long-standing regression constants describe a real instruction —
`TEST_OPCODE_UNIMPLEMENTED` and `OPCODE_OR_OPMODE_011_SHAPE` (51
sites in `test_cpu_or.c`). An initial attempt to pick the new canary
from a recalled `MOVEM` opcode value was checked against the current
`k_opcode_table` and found to ALREADY belong to `EXT.W`
(`0x4880`) — the recollection was wrong. Rather than attempt a second
guess at an unfamiliar mnemonic's own exact bit layout, the new
canary was chosen from `DIVU.W (A0),D0` (`0x80D0`, mode `010`),
derived mechanically via the same `MASK/(mode << 3)` formula already
proven correct twice (R0299, R0303) — its correctness is structural,
not recalled.

---

# 3. Engineering Goal

Add two new opcode rows (`DIVU.W`, `DIVS.W`), scoped to `Dy,Dx` only,
correct the three pre-existing files whose own canary opcode this
Release makes real, and prove the trap-vs-abort mechanism before any
future Release extends it to `<ea>` source forms.

---

# 4. Scope

### Included

- 2 new opcode constant pairs (`AM_CPU_OPCODE_DIVU_W_MASK`/`MATCH`,
  `AM_CPU_OPCODE_DIVS_W_MASK`/`MATCH`)
- 2 new file-local shared helpers (`divu_w_finish`, `divs_w_finish`)
- 2 new private handlers (`handle_divu_w`, `handle_divs_w`)
- 2 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_divu_divs.c` (61 checks)
- Correction of the canary opcode in `test_cpu_instruction_cycle.c`
  and `test_cpu_exception.c`, moving it from `0x80C0` to `0x80D0`
- Correction of 51 dedicated misdecode-regression test functions in
  `test_cpu_or.c` (each poisons `D0` to a nonzero value so `DIVU.W
  D0,D0` divides cleanly rather than trapping)

### Excluded

- `DIVU`/`DIVS`'s own remaining ten `<ea>` source forms — their real
  source is a general read-only twelve-form `<ea>`, deliberately
  deferred to a follow-up Release, matching CHK's own R0298 -> R0299
  and MULU's/MULS's own R0302 -> R0303 precedent
- `MOVEM`, `MOVEP` — both genuinely new mechanisms, deliberately
  deferred as singleton candidates per the Concurrent Release
  Execution protocol's own rule 3
- Address Error, Interrupts/autovectoring — ADR-0009's own two
  remaining named candidates, unaffected by this Release
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0016 (AND/OR's own opmode `011`/`111` territory). R0302/R0303
(MULU's/MULS's own opmode-bit-8 substitution formula, reused
identically for OR's top nibble). R0299 (`chk_check_bounds`'s own
"one mechanism, many source forms" factoring pattern, and its own
`MASK/(mode << 3)` derivation formula, reused for the canary-opcode
selection). R0281/ADR-0009 (`am_cpu_raise_exception`, reused verbatim
for the divide-by-zero trap).

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (`DIVU`/
  `DIVS` named explicitly since R0301's own canary migration)
- `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` (evaluated at Gate 0,
  found not viable for a batch this Release — see Section 2)
- Direct cross-check against MULU's/MULS's own already-frozen
  opmode-bit-8 substitution and CHK's own already-frozen trap
  handling and `MASK/(mode << 3)` derivation formula
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `DIVU.W Dy,Dx` and `DIVS.W Dy,Dx` correctly decoded and wired, both
  the trap path and the abort-without-trap path fully implemented
  and tested
- `tests/machine/test_cpu_divu_divs.c` — 61 checks, all passing
- Three pre-existing files corrected to use a genuinely unimplemented
  canary opcode / to avoid a now-real divide-by-zero trap
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 2 opcode constant pairs, inserted after
                     MULS.W's own IMM block, before SBCD's own block)

src/machine/
    am_cpu.c        (add 2 shared helpers + 2 handlers adjacent to
                     handle_muls_w_imm; 2 table rows; entry-count
                     comment bump 1111 -> 1113)

tests/machine/
    test_cpu_divu_divs.c              (NEW FILE, 61 checks)
    test_cpu_instruction_cycle.c      (canary opcode corrected)
    test_cpu_exception.c              (canary opcode corrected)
    test_cpu_or.c                     (51 sites corrected)

CMakeLists.txt   (new test_cpu_divu_divs executable + verify target
                  wiring; COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0304 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0304 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 61 new checks pass;
- all other prior test suites continue to pass unchanged, INCLUDING
  the three corrected files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms divide-by-zero traps to vector 5 with the
  dividend left completely unchanged, for both mnemonics;
- a dedicated test confirms quotient overflow leaves `Dx` completely
  unchanged, sets `V`, and leaves `N`/`Z` untouched, for both
  mnemonics, including the exact boundary (widest still-valid
  quotient does NOT overflow);
- a dedicated test confirms the `INT32_MIN`/`-1` case is handled
  without invoking undefined behavior;
- a dedicated test confirms `N`/`Z` on success reflect the 16-bit
  quotient's own bit 15/zero, not the packed 32-bit register's own
  bit 31;
- `test_cpu_instruction_cycle.c`, `test_cpu_exception.c`, and
  `test_cpu_or.c` all continue to pass using the corrected canary
  opcode / poisoned `D0` values.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_divu_divs`'s own 61
checks, all passing. Given `cpu->d[1] = 100` and `cpu->d[2] = 7`:
executing `DIVU.W D2,D1` leaves `cpu->d[1] = 0x0002000E` (quotient 14,
remainder 2). Given `cpu->d[1] = 100` and `cpu->d[2] = 0`: executing
`DIVU.W D2,D1` traps to vector 5's own handler address, leaving `D1`
completely unchanged.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_divu_divs` (see
  Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (concurrent-batch evaluation performed
  and found not viable per the new protocol; direct cross-check
  against MULU's/MULS's own opmode-bit-8 substitution and CHK's own
  trap handling)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — 61 checks
  passed on the first run; full `verify` target confirmed zero
  regressions across every other prior suite, including the 51-site
  correction in `test_cpu_or.c`
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

DIVU's/DIVS's own remaining ten `<ea>` source forms. MOVEM, MOVEP.
Address Error, Interrupts/autovectoring. Odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA, bus
arbitration, or cycle timing beyond what already exists. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: `DIVU`'s/
`DIVS`'s own remaining ten `<ea>` source forms (a likely near-term
follow-up, matching MULU's/MULS's own R0302 -> R0303 precedent),
`MOVEM`, `MOVEP` (each a genuinely new mechanism requiring its own
Gate 0 encoding derivation — cross-checked against a primary or
secondary reference before being written into any permanent doc
comment, per this Release's own explicit lesson), Address Error
(vector 3), Interrupts/autovectoring (blocked until the Machine
Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0304_CPU_Divu_Divs_Dn_Dn/
    ├── R0304_CPU_Divu_Divs_Dn_Dn.md
    ├── specs/
    │   ├── divu_divs_semantics.md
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
