# Release R0291
## CPU Arithmetic: NEGX.B/.W/.L, Dn AND all seven data-alterable memory forms

**Release ID:** R0291
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0291 implements `NEGX.B/.W/.L` across Dn and all seven data-alterable
`<ea>` memory forms — the fourth and final sibling in the `0100 0dd0`
single-operand family, closing it out (CLR/NEG/NOT are already 100%
complete). Deliberately deferred from R0290's own NEG batching
Release because NEGX is architecturally distinct: it is the FIRST
"extend" instruction in this codebase, consuming the incoming X flag
as a genuine input rather than merely mirroring C on output — the
same family ADDX/SUBX/ABCD/SBCD/NBCD all belong to. This is the
fifty-second Release executed under the CPU Release Optimization
Protocol.

---

# 2. Architectural Rationale

**Encoding derived by direct cross-check**: NEGX's own base (`0x4000`)
was obtained by inspecting CLR's (`0x4200`)/NEG's (`0x4400`)/NOT's
(`0x4600`) own already-frozen constants directly — same `+0x40`-
per-size, `+0x10`-per-mode ladder. Confirmed collision-free by a
proactive grep across `include/aminds/am_cpu.h` before any code was
written: nothing in `0x4000`-`0x40BF` was previously claimed. The
row's own size=`11` slot (`0x40C0`-`0x40FF`) already belongs to `MOVE
SR,<ea>` (R0286) — the identical non-collision shape NEG's own row
already demonstrated against `MOVE <ea>,CCR` (R0284).

**X consumed as a genuine input, not merely mirrored on output**:
`result = 0 - operand - X`. `is_borrow = (operand != 0) || (X != 0)`
— a borrow occurs unless BOTH are zero, since `0 - 0 - 0 = 0` is the
only case with no borrow at all. `is_overflow = (operand & result &
sign_bit) != 0` — the identical NEG-shaped formula, applied to the
X-adjusted result.

**A non-obvious real-hardware property, hand-derived and confirmed by
test before being trusted**: overflow can NEVER occur when X=1 on
entry, for any width. Proof sketch: for any negative-signed operand
(top bit set), `result = (2^n - 1 - operand) mod 2^n` when X=1, which
always lands in `[0, 2^(n-1) - 1]` — the result's own top bit is
always 0, so `operand & result & sign_bit` can never be nonzero. This
was verified directly (not merely asserted) by testing the width's own
most-negative value with X=1 and confirming `V=0`, contrasted against
the identical operand with X=0 (where `V=1`, matching NEG's own known
boundary exactly).

**The codebase's first sticky-Z flag**: "Z: Cleared if the result is
nonzero; UNCHANGED otherwise" (Motorola manual, verbatim) — the first
flag in this project's history that is ever conditionally left alone
rather than unconditionally overwritten. `set_nz_flags` (reused by
every prior single-operand handler) is deliberately NOT reused here;
a new file-local `set_negx_nz_flags` helper was introduced instead,
the same "family has a genuinely different CCR definition, so a
dedicated helper is warranted" precedent BTST/BCHG/BCLR/BSET's own
R0243 Z redefinition already established. A dedicated two-instruction
test demonstrates the actual purpose of this rule: a multi-word
extended-precision negation chain, where a zero high word must NOT
force Z back to 1 and erase an earlier nonzero low word's own finding.

---

# 3. Engineering Goal

Add twenty-four new opcode rows (`NEGX.B`/`.W`/`.L` × Dn + seven
data-alterable memory forms) computing a genuine extended two's-
complement negation with a sticky Z flag.

---

# 4. Scope

### Included

- 24 new opcode constant pairs (`AM_CPU_OPCODE_NEGX_B_MASK`/`MATCH`
  through `AM_CPU_OPCODE_NEGX_L_AL_MASK`/`MATCH`)
- 24 new private handlers
- 24 new table rows in `k_opcode_table`
- New file-local helper `set_negx_nz_flags`
- New test file `tests/machine/test_cpu_negx.c` (65 checks)

### Excluded

- ADDX/SUBX/ABCD/SBCD/NBCD — the rest of the "extend" family; NEGX
  establishes the sticky-Z pattern these will reuse, but each is its
  own separate mnemonic-introduction Gate 0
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

R0006/R0104/R0264 (CLR/NEG/NOT) — the exact 24-slot opcode ladder and
clean-write memory handler shape reused verbatim. R0011/R0014 (SUB) /
R0290 (NEG) — the borrow/overflow formula, extended with the X term.
R0243 (BTST/BCHG/BCLR/BSET) — the precedent for introducing a
dedicated file-local flag helper when a family's own CCR definition
genuinely differs from `set_nz_flags`. R0286 (MOVE SR,`<ea>`) —
confirms the size=`11` slot in this same opcode row is already
claimed.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (`NEGX`
  named explicitly as R0290's own deliberately-deferred sibling)
- Direct cross-check against CLR's/NEG's/NOT's own already-frozen
  opcode constants
- Direct cross-check against SUB's/NEG's own already-proven flag
  formula, extended with the X term
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `NEGX.B/.W/.L` correctly decoded and wired across Dn and all seven
  data-alterable memory forms, with a genuine sticky-Z flag
- `tests/machine/test_cpu_negx.c` — 65 checks, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 24 opcode constant pairs, inserted after NEG's
                     own memory-form block, before EXT.W/EXT.L)

src/machine/
    am_cpu.c        (add set_negx_nz_flags helper adjacent to
                     set_nz_flags; add 24 handlers adjacent to NEG's
                     own memory-form handlers; 24 table rows;
                     entry-count comment bump 1015 -> 1039)

tests/machine/
    test_cpu_negx.c    (NEW FILE, 65 checks)

CMakeLists.txt   (new test_cpu_negx executable + verify target wiring;
                  COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0291 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0291 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 65 new checks pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms X is consumed as a genuine input (not
  merely mirrored), for both X=0 and X=1 starting states;
- a dedicated test confirms the true no-op case (`operand=0`, `X=0`);
- a dedicated test confirms a zero operand alone does not prevent a
  borrow when X=1;
- a dedicated test confirms the overflow boundary at X=0 (matching
  NEG's own) AND the non-obvious "never overflows at X=1" property;
- dedicated tests confirm the sticky-Z rule in both directions (Z
  stays set / stays clear on a zero result, regardless of starting
  state) and that a nonzero result always clears Z regardless of
  starting state;
- a dedicated two-instruction chain test demonstrates the sticky-Z
  rule's own real purpose across a simulated multi-word negation;
- a dedicated test confirms the size=`11` slot (already claimed by
  `MOVE SR,<ea>`) does not collide with NEGX.L;
- dedicated tests confirm all seven memory addressing forms for
  `.L`, plus basic coverage for `.B`/`.W` (An)-indirect;
- a dedicated test confirms a fallible destination read leaves `cpu`
  and `memory` completely unchanged.

### Note: fifty-second consecutive Release, first sticky flag in this codebase

Both the encoding and the non-sticky part of the CCR formula were
obtained by direct cross-check against already-frozen code. The
sticky-Z rule itself is genuinely new territory, verified via a
dedicated two-instruction chain test demonstrating its real purpose
rather than merely asserting the rule in isolation. All 65 checks
passed on the first run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_negx`'s own 65 checks, all
passing. Given `cpu->d[0] = 5`, `cpu->d[1] = 0`, `cpu->sr = 0`
(X clear): executing `NEGX.L D0` then `NEGX.L D1` leaves
`cpu->d[0] = 0xFFFFFFFB` (Z cleared, X set from the borrow) and
`cpu->d[1] = 0xFFFFFFFF` (the high word absorbs the incoming borrow;
Z correctly stays cleared, reflecting that the overall two-word value
is nonzero even though D1's own operand was zero).

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_negx` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct cross-check against CLR's/NEG's/
  NOT's own already-frozen opcode constants and against SUB's/NEG's
  own already-proven flag formula, extended with the X term; the
  sticky-Z rule and the "never overflows at X=1" property were both
  hand-derived and then confirmed via dedicated tests rather than
  assumed)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — all 65
  checks passed on the first test run; full `verify` target confirmed
  zero regressions across every other prior suite
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ADDX/SUBX/ABCD/SBCD/NBCD. Address Error, Interrupts/autovectoring.
Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA, bus
arbitration, or cycle timing beyond what already exists. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. The entire `0100 0dd0`
single-operand family (CLR/NEG/NOT/NEGX) is now 100% COMPLETE.
ADR-0009's own Future Implications section names two remaining
candidates for extending `am_cpu_raise_exception` itself: Address
Error (vector 3) and Interrupts/autovectoring (blocked until the
Machine Timing milestone). Other standing candidates: ADDX/SUBX (the
natural next step, now free to reuse `set_negx_nz_flags`'s own sticky-
Z pattern), ABCD/SBCD/NBCD, MULU/MULS/DIVU/DIVS, `RESET`/`STOP` as
real instructions (privileged, ready to reuse R0281's own helper),
MOVEM/MOVEP/EXG, TAS, RTR/TRAPV/CHK.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0291_CPU_Negx_Byte_Word_Long/
    ├── R0291_CPU_Negx_Byte_Word_Long.md
    ├── specs/
    │   ├── negx_semantics.md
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
