# Release R0012
## CPU Arithmetic: CMP.L Dn,Dn

**Release ID:** R0012
**Status:** FROZEN (2026-08-10 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0012 decodes and executes CMP.L Dn,Dn — a candidate R0011's own
Release Document (Section 15) named precisely because R0011's research
surfaced a real, distinct fact: CMP is "structurally close to SUB but
with the real, distinct 'X unaffected' behavior." CMP.L Dn,Dn is this
project's **first instruction that computes a result purely to set
flags and discards it** — no register, anywhere, is ever written.
Every prior instruction (back to MOVEQ, R0005) wrote to at least one
register.

It continues the Roadmap's CPU Architecture milestone's Arithmetic
family, building on R0010/R0011.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row.
The genuinely new fact — a handler that computes but never stores — is
instruction semantics (`specs/cmp_semantics.md`), not an architectural
boundary change per Manifest §7.5. **No new ADR is introduced** — the
7th consecutive Release reaching this determination, each reasoned
fresh. See `docs/README.md`.

CMP needs **two distinct** "no adjacency hazard" arguments, not one
like ADD/SUB: CMPA (different opmode, same shape as ADDA/SUBA's
argument) and CMPM (a structurally different argument — CMPM requires
postincrement addressing, mode `001`, never reachable through this
Release's mode-`000`-fixed match, regardless of which opmode value
CMPM itself occupies).

V/C formulas are reused verbatim from SUB.L's (same underlying
subtraction) but independently re-verified this Release, not trusted
by inheritance. X is the one genuine difference: explicitly **not**
affected, unlike SUB.L.

`tests/machine/test_cpu_cmp.c` is a **new file** (new mnemonic).

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that correctly
compares one data register against another — computing N/Z/V/C as if
a subtraction occurred, leaving X untouched, and never writing any
register — while correctly excluding CMPA.L and CMPM's territory.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_L_DN_DN_MASK`/`MATCH` — public constants
- `handle_cmp_l_dn_dn` — one new private handler
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: `tests/machine/test_cpu_cmp.c`, a
  new file with 41 checks

### Excluded

- CMP.B, CMP.W — a natural "second wave" for a future Release
- CMPA.L, CMPA.W (a different mnemonic, different CCR behavior)
- CMPM (memory-to-memory, restricted addressing, different mnemonic)
- CMPI (immediate compare)
- Any memory-addressing-mode form of CMP — Dn-direct only, both sides
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0011 (frozen) — the dispatch table (ADR-0007), the V/C formulas this
Release reuses, and the "X unaffected" fact R0011's own research
surfaced and named as the reason to do this Release next.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0011's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — encoding facts; CMP's
  opmode field and CMPA/CMPM's distinguishing facts freshly verified
  this session via web search

---

# 7. Outputs

- One new table entry correctly decoding CMP.L Dn,Dn, including reused
  V/C computation, X left unaffected, and both CMPA/CMPM exclusions
- `tests/machine/test_cpu_cmp.c`: new file, 41 checks (463 total
  across all twelve suites)
- All eleven pre-R0012 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_L_DN_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_l_dn_dn, 1 table row)

tests/machine/
    test_cpu_cmp.c   (new file, 41 checks)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and all eleven pre-R0012 test files are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0012 is considered complete when:

- `aminds_machine` and all twelve test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (41 checks) passes;
- all eleven prior test suites continue to pass unchanged;
- `git diff --stat` on all eleven pre-R0012 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- the V/C boundary matrix in `specs/cmp_semantics.md` is independently
  re-verified by hand (or script) before the test suite is trusted;
- no register, including the "destination," is ever written by
  `handle_cmp_l_dn_dn` — confirmed by dedicated tests, not just "it
  compiles."

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0011's checks, `test_cpu_cmp`'s 41-check suite, and
the static allocation check — all passing (463 total). Given
`D1 = 3` and `D0 = 5`, `CMP.L D0,D1` leaves `D1` at `3` (completely
unchanged) while setting `V=0`, `C=1` (a borrow would occur, "as if"
3-5 were computed) — the first time Aminds demonstrates an instruction
whose entire observable effect is condition-code state, with zero
register mutation.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_cmp` (see Section 9)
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

As R0001-R0011: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

CMP.B/W. CMPA.L/CMPA.W. CMPM. CMPI. No memory-addressing forms of CMP.
No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Candidates: ADD.B/W and SUB.B/W
(the byte/word "second wave" deferred twice now, R0010/R0011);
CMP.B/W (this Release's own second wave); or the deferred Raspberry
Pi 4 Platform Bring-Up once the ordered hardware arrives. The choice
is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0011:

```
releases/
└── R0012_CPU_Cmp_Long/
    ├── R0012_CPU_Cmp_Long.md   (this document)
    ├── specs/
    │   ├── cmp_semantics.md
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
