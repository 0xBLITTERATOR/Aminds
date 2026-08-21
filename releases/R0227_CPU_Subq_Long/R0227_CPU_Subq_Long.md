# Release R0227
## CPU Arithmetic: SUBQ.L #<data>,Dn

**Release ID:** R0227
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0227 decodes and executes SUBQ.L #<data>,Dn — the mirrored
instruction to ADDQ.L #<data>,Dn (R0225), substituting SUB's own CCR
formula (`handle_sub_l_dn_dn`, R0011) for ADD's. Selected at R0226's
own Gate 0 as the lowest-research-cost candidate among three viable
next steps (SUBQ, the ADDQ/SUBQ-to-An forms, or ADDQ/SUBQ's own `<ea>`
memory-destination form), since it reuses the most already-proven
project infrastructure of any of them: identical quick-data-field
extraction, identical MASK derivation - only the arithmetic operator
and CCR formula differ from ADDQ.L.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row.
The CCR computation logic inside the new handler body is
pixel-identical to `handle_sub_l_dn_dn`'s own formula (R0011) - real
signed-overflow (non-negated XOR term) and unsigned-borrow bit-tricks,
with the quick data value substituted for the source Dn's own value.
This is a data-flow/instruction-semantics detail, not an
architectural-boundary change per Manifest §7.5. **No new ADR is
introduced.**

`tests/machine/test_cpu_subq.c` is a **new file**, not an extension:
SUBQ is a new mnemonic, mirroring `test_cpu_addq.c`'s own R0225
precedent.

**A concrete, real consequence, caught at Gate 4**: `test_cpu_addq.c`
(R0225) already defined `OPCODE_SUBQ_L_SHAPE` (`0x5380`) as a
misdecode-regression opcode asserting `AM_ERROR_OPCODE_NOT_IMPLEMENTED`.
It is now a real, legal `SUBQ.L #1,D0` encoding. The corresponding
test (`test_addq_does_not_misdecode_subq_l_shaped_opcode`) is
**updated in place** (same name, same purpose, new assertion) - the
same pattern `test_cpu_add.c` used for R0013's own equivalent
correction. Unlike R0225's/R0226's own citation, this correction was
NOT explicitly anticipated in R0226's own Gate 0 notes, but was
recognized immediately as the same established pattern once the full
`verify` target surfaced it as a single failing check.

**Scope decision**: `SUBQ.L` alone, `Dn`-direct only, `.L` size only -
mirroring ADDQ.L's own R0225 "isolate the new mechanism first"
precedent exactly. `SUBQ.B/W` (a natural second wave), `SUBQ` to `An`
(a different, no-CCR-effect mnemonic), and any `<ea>` memory-
destination form are all deliberately deferred.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that correctly
subtracts a 3-bit quick-data value (1-8, where a field value of 0
means 8) from a data register — computing N/Z from the full 32-bit
result, V from signed overflow (SUB's own non-negated formula), C from
unsigned borrow, and X identically to C — while correctly excluding
the SUBQ-to-An form, and while re-deriving (not assuming) whether the
"V and C never both set" structural fact from ADDQ.L (R0225) has a
symmetric counterpart for subtraction.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUBQ_L_DN_MASK`/`MATCH` — public constants
- `handle_subq_l_dn` — one new private handler
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: `tests/machine/test_cpu_subq.c`, a
  new file with 43 checks
- One planned correction to `test_cpu_addq.c`'s own now-invalidated
  `OPCODE_SUBQ_L_SHAPE` regression test

### Excluded

- SUBQ.B, SUBQ.W — a natural "second wave" for a future Release
- SUBQ to An (word/long only, no CCR effect — a different mnemonic
  entirely, same posture as ADDQ's own R0225 exclusion)
- Any memory-addressing-mode form of SUBQ — Dn-direct only
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0225/R0226 (frozen) — the dispatch table (ADR-0007), and ADDQ.L's own
quick-data-field extraction shape, which this Release's handler
reuses unchanged. R0011 (frozen) — SUB.L Dn,Dn's own V/C/X computation
shape, reused unchanged with the quick data value substituted for the
source Dn's own value.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0226's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — encoding facts
- Cached Musashi source (`m68k_in.c`) — `M68KMAKE_OP(subq, ...)`
  handler family, consulted directly at Gate 0 to confirm the operand
  order (`Dn - data -> Dn`, not `data - Dn`) rather than assumed from
  ADDQ's own shape

---

# 7. Outputs

- One new table entry correctly decoding SUBQ.L #<data>,Dn, including
  real V/C/X computation and the SUBQ-to-An exclusion
- `tests/machine/test_cpu_subq.c`: new file, 43 checks
- `tests/machine/test_cpu_addq.c`: one test updated in place (its
  premise invalidated by this Release's own opcode)
- All other pre-R0227 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUBQ_L_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_subq_l_dn, 1 table row)

tests/machine/
    test_cpu_subq.c   (new file, 43 checks)
    test_cpu_addq.c   (1 test updated in place)

CMakeLists.txt   (new test_cpu_subq executable, test, and verify wiring)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0227 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0227 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_subq` (43 checks) passes;
- `test_cpu_addq`'s updated test asserts SUBQ.L's own real effect, not
  merely "no longer NOT_IMPLEMENTED";
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0227 test file EXCEPT
  `test_cpu_addq.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- the "V and C never both set" symmetric finding for SUBQ.L
  (`specs/subq_semantics.md`) is independently re-verified and proven
  by a dedicated boundary-sweep regression test before being trusted.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_subq`'s 43-check suite,
all passing. Given `D0 = 0x80000004`, `SUBQ.L #8,D0` sets
`D0 = 0x7FFFFFFC`, `V=1` (signed overflow: a very-negative destination
minus a small positive quick data wrapped to positive-looking), `C=0`
— demonstrating the symmetric counterpart to R0225's own "V and C
never both set" finding.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_subq` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — surfaced
  the `test_cpu_addq.c` correction via the full `verify` target
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

SUBQ.B/W. SUBQ to An (no CCR effect). No memory-addressing forms of
SUBQ. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document, but strongly indicated:
**R0228, SUBQ.B/W #<data>,Dn**, the natural "second wave" mirroring
ADDQ.L→ADDQ.B/W's own R0225→R0226 precedent. Also viable: the
ADDQ/SUBQ-to-An forms, or ADDQ/SUBQ's own `<ea>` memory-destination
form. The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0227_CPU_Subq_Long/
    ├── R0227_CPU_Subq_Long.md   (this document)
    ├── specs/
    │   ├── subq_semantics.md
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
