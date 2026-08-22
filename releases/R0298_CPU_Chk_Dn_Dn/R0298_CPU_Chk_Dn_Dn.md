# Release R0298
## CPU CHK.W Dy,Dx

**Release ID:** R0298
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0298 implements `CHK.W Dy,Dx`, scoped conservatively to the register-
direct source form only. This is the fifty-ninth Release executed
under the CPU Release Optimization Protocol.

---

# 2. Architectural Rationale

**Encoding**: occupies opmode `110` in the same `0100 xxx ooo mmmrrr`
row LEA's own opmode `111` already occupies (R0241) — `xxx` is the
destination register `Dx` (the value being bounds-checked), `mmmrrr`
is the source `<ea>` (the upper bound). Base `0x4180`, cross-checked
against LEA's own already-frozen lowest slot (`AI` at `0x41D0` — LEA
has no Dn-direct source at all) confirming no collision.

**Scoped conservatively to `Dy,Dx` only**: CHK's own source is
architecturally a general read-only twelve-form `<ea>`, the same
breadth MOVEA's/CMPA's own R0261/R0263 source `<ea>` already proved
out — but CHK's own MECHANISM (a conditional trap comparing a
register against zero and an upper bound) is genuinely new, unrelated
to anything already implemented. Per the CPU Release Optimization
Protocol's own "scope conservatively when a genuinely new mechanism
is introduced" clause, this Release proves the mechanism out on the
simplest source form first — the same "register-direct source first,
memory forms later" precedent this codebase has followed for
essentially every multi-form family.

**Semantics**: `value` = the signed low word of `Dx`; `bound` = the
signed low word of the source. If `value < 0`, TRAP vector 6 with `N`
SET. If `value > bound`, TRAP vector 6 with `N` CLEARED. Otherwise
(`0 <= value <= bound`), a genuine no-op beyond advancing `pc` by 2.
Reuses `am_cpu_raise_exception` and TRAP's/TRAPV's own already-
established "push the NEXT instruction's address" convention.

**CCR resolution — the OTHER defensible answer to R0293's own
question**: the Motorola manual defines `N` only in the two trapping
cases and calls it, along with `Z`/`V`/`C`, "Undefined" in the no-trap
case; `Z`/`V`/`C` are "Undefined" in every case; `X` is explicitly
"Not affected" always. Unlike ABCD/SBCD/NBCD (R0293), which actively
computed a deterministic value for a CCR update that happens on every
execution regardless of outcome, this Release leaves `N`/`Z`/`V`/`C`
completely untouched whenever the manual gives them no defined value
for the ACTUAL outcome that occurred — `N` is written only when a trap
fires; in the no-trap case, nothing beyond `pc` is touched. This
differs from ABCD/SBCD/NBCD's own choice specifically because CHK's
own control flow has a natural "sometimes nothing happens" branch
those instructions never had.

**Full atomicity on the trap path**: `N` is computed into a local
variable and only committed to `sr` immediately before calling
`am_cpu_raise_exception`; both `pc` and `sr` are restored on failure.

---

# 3. Engineering Goal

Add one new opcode row (`CHK.W Dy,Dx`) implementing a conditional
bounds-check trap, reusing the already-proven `am_cpu_raise_exception`
primitive.

---

# 4. Scope

### Included

- 1 new opcode constant pair (`AM_CPU_OPCODE_CHK_W_MASK`/`MATCH`)
- 1 new private handler (`handle_chk_w`)
- 1 new table row in `k_opcode_table`
- New test file `tests/machine/test_cpu_chk.c` (26 checks)

### Excluded

- CHK's own remaining eleven source addressing forms (An-direct is
  invalid; memory/PC-relative/immediate forms all remain) — deferred
  to a future batch Release once the mechanism is proven, per Section
  2's own reasoning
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

R0280 (TRAP) / R0297 (TRAPV) — `am_cpu_raise_exception` and the
"push the next instruction's address" convention reused verbatim.
R0241 (LEA) — confirms the adjacent opmode slot in the same encoding
row is already correctly occupied, ruling out collision. R0293
(ABCD/SBCD/NBCD) — the precedent this Release deliberately deviates
from for CCR resolution, with the reasoning stated explicitly.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (`CHK` named
  explicitly)
- Direct cross-check against LEA's own already-frozen opcode
  constants
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `CHK.W Dy,Dx` correctly decoded and wired
- `tests/machine/test_cpu_chk.c` — 26 checks, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 1 opcode constant pair, inserted after LEA's
                     own block, before PEA's own block)

src/machine/
    am_cpu.c        (add 1 handler adjacent to handle_trapv; 1 table
                     row; entry-count comment bump 1073 -> 1074)

tests/machine/
    test_cpu_chk.c    (NEW FILE, 26 checks)

CMakeLists.txt   (new test_cpu_chk executable + verify target wiring;
                  COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0298 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0298 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 26 new checks pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- dedicated tests confirm the in-bounds no-op case, including both
  inclusive boundary values (`value==0`, `value==bound`);
- dedicated tests confirm both trapping cases (`value<0` with `N` set,
  `value>bound` with `N` cleared), including the ACTUAL pushed frame
  contents, not just the final `pc`/`sr`;
- a dedicated test confirms `N`/`Z`/`V`/`C` are completely untouched
  in the no-trap case;
- a dedicated test confirms `X` is never affected, even through a
  genuine trap;
- a dedicated test confirms full atomicity: a push failure after `N`
  was tentatively set leaves `cpu` (including `sr`) completely
  unchanged;
- a dedicated regression test confirms no collision with LEA's own
  adjacent opmode.

### Note: fifty-ninth consecutive Release, one self-caught test-design correction

The vector-read-failure test initially assumed an "uninitialized"
in-range vector table entry would fail to read; this codebase's own
Memory model only fails reads on genuinely out-of-range addresses.
Caught immediately on the first test run and corrected to use the
same "ssp too small for the push" technique `test_cpu_trap.c`'s own
via-dispatch failure test already established, rather than left
unfixed or worked around. All 26 checks passed after that one
correction.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_chk`'s own 26 checks, all
passing. Given `cpu->d[1] = 5` (value), `cpu->d[2] = 10` (bound):
executing `CHK D2,D1` is a genuine no-op, `pc` simply advances by 2.
Given `cpu->d[1] = -5`, `cpu->d[2] = 10`: executing `CHK D2,D1` traps
to vector 6 with `N` set, pushing the address of the instruction after
CHK.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_chk` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct cross-check against LEA's own
  already-frozen opcode constants and TRAP's/TRAPV's own already-
  established exception-raising pattern; the CCR resolution question
  was reasoned through explicitly against R0293's own precedent
  rather than copied)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — 26 checks
  passed after one self-caught test-design correction; full `verify`
  target confirmed zero regressions across every other prior suite
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

CHK's own remaining eleven source addressing forms. Address Error,
Interrupts/autovectoring. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA, bus
arbitration, or cycle timing beyond what already exists. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: CHK's own
remaining source addressing forms (now that the mechanism is proven),
MULU/MULS/DIVU/DIVS, `RESET`/`STOP` as real instructions (privileged,
ready to reuse R0281's own helper), MOVEM/MOVEP/EXG, Address Error
(vector 3), Interrupts/autovectoring (blocked until the Machine
Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0298_CPU_Chk_Dn_Dn/
    ├── R0298_CPU_Chk_Dn_Dn.md
    ├── specs/
    │   ├── chk_semantics.md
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
