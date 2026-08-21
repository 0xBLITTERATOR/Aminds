# Release R0225
## CPU Arithmetic: ADDQ.L #<data>,Dn

**Release ID:** R0225
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0225 decodes and executes ADDQ.L #<data>,Dn — Quick Add, immediate
data (1-8) embedded directly in the opcode word added to a data
register. It opens the ADDQ/SUBQ family, the CPU Architecture
milestone's next unscoped instruction family following EOR's own
entire addressing-mode surface reaching 100% completion at R0224 (see
`CPU_MILESTONE_STATE.md`, the "*** MAJOR MILESTONE: WITH R0224's OWN
FREEZE ***" marker).

ADDQ/SUBQ was selected over the other unscoped candidates (shifts/
rotates, bit manipulation, MULU/MULS/DIVU/DIVS, LEA/PEA, LINK/UNLK,
MOVEM/MOVEP, the immediate-to-`<ea>` forms ANDI/ORI/EORI/CMPI,
TRAP/TRAPV/CHK, RTE) because it reuses the most already-proven project
infrastructure of any remaining family: the entire `<ea>` dispatch
mechanism (ADR-0007) built out across R0025-R0224, and ADD's own
byte/word/long CCR formula (R0009/R0013) unchanged.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
mechanically the same "N+1th row" every Release since R0005 has added.
The CCR computation logic inside the new handler body is
pixel-identical to `handle_add_l_dn_dn`'s own formula (R0010) — real
signed-overflow and unsigned-carry bit-tricks, with the quick data
value substituted for the second Dn's own value. This is a data-flow/
instruction-semantics detail, not an architectural-boundary change per
Manifest §7.5. **No new ADR is introduced.**

`tests/machine/test_cpu_addq.c` is a **new file**, not an extension: 
ADDQ is a new mnemonic.

**Scope decision**: ADDQ.L #<data>,Dn alone, Dn-direct only, mirroring
R0010's own "isolate the new mechanism first" precedent (ADD.L Dn,Dn
alone, not bundled with SUB.L). Two forms are deliberately excluded,
each for a distinct, already-established reason in this project's own
history:

- **ADDQ to An (mode 001)** — real hardware treats this as a
  structurally different, no-CCR-effect operation (word/long only),
  the same "different mnemonic at destination-mode 001" shape MOVEA
  (R0008/R0009) and ADDA (R0010) each excluded and left as a tracked,
  not-yet-implemented gap rather than implementing immediately.
- **ADDQ.B/W (size 00/01)** and **the `<ea>` memory-destination form
  (modes 010-111)** — natural "second waves" for future Releases,
  mirroring ADD.L→ADD.B/W's own R0010→R0013 precedent and the
  project's own established `<ea>`-phase-after-Dn,Dn sequencing.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that correctly adds a
3-bit quick-data value (1-8, where a field value of 0 means 8, not 0)
into a data register — computing N/Z from the full 32-bit result, V
from signed overflow, C from unsigned carry, and X identically to C —
while correctly excluding the ADDQ-to-An form (a structurally
different, no-CCR-effect mnemonic).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADDQ_L_DN_MASK`/`MATCH` — public constants
- `handle_addq_l_dn` — one new private handler
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: `tests/machine/test_cpu_addq.c`, a
  new file with 44 checks

### Excluded

- ADDQ.B, ADDQ.W — a natural "second wave" for a future Release
- SUBQ.L (and SUBQ.B/W) — the mirrored arithmetic instruction,
  deliberately deferred (same posture as ADD.L→R0011's SUB.L)
- ADDQ to An (word/long only, no CCR effect — a different mnemonic
  entirely, same posture as MOVEA/ADDA)
- Any memory-addressing-mode `<ea>` form of ADDQ — Dn-direct only
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0224 (frozen) — the dispatch table (ADR-0007), and R0010's own
`handle_add_l_dn_dn` CCR formula, which this Release's handler reuses
unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0224's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — encoding facts
- Cached Musashi source (`m68k_in.c`) — `addq`/`subq` opcode handlers,
  consulted directly at Gate 0 to confirm the quick-data-field
  encoding rule and the CCR formula's identity with plain ADD, per
  Manifest Sec 4.3.1's secondary-cross-check allowance

---

# 7. Outputs

- One new table entry correctly decoding ADDQ.L #<data>,Dn, including
  real V/C/X computation and the ADDQ-to-An exclusion
- `tests/machine/test_cpu_addq.c`: new file, 44 checks
- All pre-R0225 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADDQ_L_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_addq_l_dn, 1 table row)

tests/machine/
    test_cpu_addq.c   (new file, 44 checks)

CMakeLists.txt   (new test_cpu_addq executable, test, and verify wiring)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0225 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0225 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_addq` (44 checks) passes;
- all prior test suites continue to pass unchanged;
- `git diff --stat` on all pre-R0225 test files shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- the V/C boundary facts in `specs/addq_semantics.md` (including the
  genuinely new "V and C can never both be set" structural finding)
  are independently re-verified before the test suite is trusted.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_addq`'s 44-check suite,
all passing. Given `D0 = 0x7FFFFFFC`, `ADDQ.L #8,D0` sets
`D0 = 0x80000004`, `V=1` (signed overflow), `C=0` — demonstrating the
genuinely new structural fact that ADDQ.L can never set V and C
simultaneously (unlike general ADD.L Dn,Dn), since the quick data
value is always positive and small.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_addq` (see Section 9)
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
  Target Not Applicable to this Release, per Section 11)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ADDQ.B/W. SUBQ.L/B/W (deferred). ADDQ to An (no CCR effect). No
memory-addressing forms of ADDQ. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document, but strongly indicated:
**R0226, ADDQ.B/W #<data>,Dn**, the natural "second wave" mirroring
ADD.L→ADD.B/W's own R0010→R0013 precedent. Also viable: SUBQ.L (the
mirrored arithmetic instruction), or the ADDQ-to-An form. The choice
is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0225_CPU_Addq_Long/
    ├── R0225_CPU_Addq_Long.md   (this document)
    ├── specs/
    │   ├── addq_semantics.md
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
