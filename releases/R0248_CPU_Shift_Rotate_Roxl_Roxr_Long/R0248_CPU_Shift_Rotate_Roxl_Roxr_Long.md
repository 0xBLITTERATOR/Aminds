# Release R0248
## CPU Shift/Rotate: ROXL.L/ROXR.L #<data>,Dn (quick-immediate count)

**Release ID:** R0248
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0248 decodes and executes `ROXL`/`ROXR #<data>,Dn` (Rotate through
Extend) — the fourth and final Shift/Rotate type opened at this scope
level (after ASL/ASR at R0245, LSL/LSR at R0246, ROL/ROR at R0247),
reusing the exact same quick-immediate-count, Dn-destination,
`.L`-size-only table shape with `tt = 10`. This is the ninth Release
executed under the CPU Architecture Release Optimization Protocol, and
it completes the entire quick-count, `.L`-size, Dn-destination
Shift/Rotate family.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
Every CCR fact was re-derived directly from Musashi's own `roxl,32,s`/
`roxr,32,s` reference handlers, not assumed from either the shift
instructions' own R0245/R0246 shape or the plain-rotate instructions'
own R0247 shape:

- **A third distinct CCR relationship for this family.** Shift
  (ASL/ASR/LSL/LSR) sets `X = C` together, both freshly computed from
  the operation. Plain Rotate (ROL/ROR, R0247) never touches `X` at
  all. ROXL/ROXR do neither: the OLD value of `X` is consumed as an
  INPUT to the rotation itself (filling the bit vacated at the far
  end), and the NEW `C` and `X` are then BOTH set together to the bit
  rotated out — a 33-bit rotation, not a 32-bit one.
- **`V` is ALWAYS CLEAR** for both ROXL and ROXR (confirmed via
  Musashi's own `FLAG_V = VFLAG_CLEAR` in both handlers).
- **`C`/new-`X`** reuse the same bit-position formulas the shift and
  plain-rotate instructions established for the bit rotated out
  (ROXL's own at bit `(32 - data)` of the original value; ROXR's own
  at bit `(data - 1)`), independently re-confirmed against Musashi's
  own `new_x_flag` expressions in both handlers, not assumed to
  transfer merely because the table shape looks similar.

Encoding `1110 ccc d ss i tt rrr` with `tt = 10` — cross-checked
against the well-known real-hardware opcode value with the quick-count
field explicitly ORed in at 1: `ROXL.L #1,D0 = 0xE390`. This same
value was already independently cross-checked by R0247's own
derivation (which confirmed the `tt` field ordering `00`=AS, `01`=LS,
`10`=ROX, `11`=RO before ROXL/ROXR were in scope) — R0248 now consumes
that pre-validated ordering directly. `MASK = 0xF1F8`, unchanged.

**R0245's own MATCH-constant lesson applied proactively for the fourth
consecutive Shift/Rotate Release** — both constants correctly derived
as their own field=0 base from the start (`0xE190`/`0xE090`). Zero
test-authoring bugs resulted.

**The result-value formulas required a genuinely new derivation
step**, since no prior mnemonic in this project has X participating as
both an input and an output. The single-bit "rotate through X"
operation was hand-simulated iterated `data` times to arrive at
closed-form bit-position formulas for the 32-bit result, independently
verified two ways before any handler code was written: (1) a full
numeric hand-trace against an independent 64-bit-rotate cross-check
method for one representative case, and (2) a standalone 256-case
numeric cross-check (all 8 quick-counts × both starting `X` values × 8
representative 32-bit operand patterns, for both directions) against
an iterative single-bit reference implementation — zero mismatches.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for this Release's own two new
opcode values. Found ZERO existing constants or handlers in this
range.

`tests/machine/test_cpu_roxl.c` and `test_cpu_roxr.c` are **new
files**, matching the "new mnemonic, new file" precedent.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that rotate a
32-bit Dn register through the Extend flag by a quick immediate count
(1-8) — the old `X` value entering at the vacated end, and the bit
rotated out of the opposite end becoming the new `C` and `X` together
— computing full N/Z/C/X (V always clear) per Musashi's own re-derived
formulas, with no Memory access at all.

---

# 4. Scope

### Included

- Two new `AM_CPU_OPCODE_{ROXL,ROXR}_L_DN_MASK`/`MATCH` constant pairs
- Two new private handlers: `handle_roxl_l_dn`, `handle_roxr_l_dn`
- Two new table rows in `k_opcode_table`
- Two new files, two new executables (CMakeLists.txt)
- Host-Side Automated Validation: 48 checks across 22 tests (24 ROXL,
  24 ROXR)

### Excluded

- `.B`/`.W` sizes — deferred to a future "second wave" Release
- The register-count form — deferred
- Every Memory `<ea>` destination form — entirely unscoped
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0247 (frozen) — the plain-rotate table shape and opcode-derivation
discipline reused unchanged, including its own independent
cross-check of the `tt = 10` opcode value now consumed directly by
this Release; every CCR formula independently re-derived from
Musashi's own reference handlers.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0247's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `roxl,32,s`/`roxr,32,s` reference handlers, consulted
  directly for the CCR formulas and the 33-bit rotation mechanic
- Francesco's own CPU Architecture Release Optimization Protocol
  (2026-08-21), consulted directly to determine this Release's own
  scope

---

# 7. Outputs

- Two new table entries correctly decoding `ROXL.L`/`ROXR.L
  #<data>,Dn`
- `tests/machine/test_cpu_roxl.c` — new file, 24 checks across 11
  tests
- `tests/machine/test_cpu_roxr.c` — new file, 24 checks across 11
  tests
- All other pre-R0248 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add 2 opcode constant pairs)

src/machine/
    am_cpu.c      (add 2 handlers, 2 table rows)

tests/machine/
    test_cpu_roxl.c   (NEW FILE)
    test_cpu_roxr.c   (NEW FILE)

CMakeLists.txt   (2 new executables, verify target wiring)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0248 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0248 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in the two new suites (24/24) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0248 test file shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per mnemonic confirms the OLD `X` value is
  correctly rotated INTO the vacated bit — using the SAME operand
  value with `X` starting clear vs. set, producing two different
  results — positively demonstrating `X` is consumed as a genuine
  rotation INPUT, not merely present in the CCR;
- a dedicated test per mnemonic confirms `C` and the NEW `X` are set
  TOGETHER to the same freshly-computed value, in both directions
  (old `X` clear → new `C`/`X` set; old `X` set → new `C`/`X` clear) —
  ruling out an implementation that treats `X` as independent (ROL/
  ROR's own R0247 shape) or that only updates `C`;
- dedicated non-collision regressions confirm ROXL's own and ROXR's
  own real opcodes each decode through their own handler, and that
  ROL's/ROR's own real opcodes (differing only in `tt`) still decode
  through THEIR OWN handlers, not being misdecoded as ROX's own
  rotate-through-X effect.

### Note: zero test-authoring bugs, fourth consecutive application of R0245's own lesson

The MATCH-constant field-baking bug R0245 caught reactively was
avoided here for the fourth consecutive Shift/Rotate Release. All
checks passed on the first build/test run for both files, and the
result-value formulas — the one part of this Release genuinely without
precedent in the codebase — were independently numerically verified
(256 cases, zero mismatches) before any test was written.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both new suites' own totals, all
passing. Given `D0 = 0`, `X` SET beforehand, `ROXL.L #1,D0` produces
`D0 = 1` — the old `X` value rotates into bit 0 even though the
operand itself was zero — while the SAME operand with `X` CLEAR
beforehand leaves `D0 = 0`, isolating `X`'s own role as a genuine
rotation input.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_roxl`, `test_cpu_roxr`
  (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (proactive collision search performed
  before any code was written; found zero collisions; Musashi's own
  reference handlers consulted directly; scope determined per the
  Release Optimization Protocol — fourth and final Shift/Rotate type
  at this scope level, same table shape reused, CCR facts
  independently re-derived, result-value formulas independently
  numerically verified)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — zero
  test-authoring bugs, first clean run for both files
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`.B`/`.W` sizes. The register-count form. Every Memory `<ea>`
destination form. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time — candidates include the
byte/word "second wave" for any of ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR
(the quick-count, `.L`-size, Dn-destination Shift/Rotate family is now
100% complete), the register-count form (shift/rotate by a Dn value
instead of a quick immediate), MULU/MULS/DIVU/DIVS, Bit Manipulation's
Memory `<ea>` forms, or the immediate-to-`<ea>` forms ANDI/ORI/EORI/
CMPI.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0248_CPU_Shift_Rotate_Roxl_Roxr_Long/
    ├── R0248_CPU_Shift_Rotate_Roxl_Roxr_Long.md
    ├── specs/
    │   ├── roxl_roxr_semantics.md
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
