# Release R0243
## CPU Bit Manipulation: BTST/BCHG/BCLR/BSET Dn,Dn (register bit-number form)

**Release ID:** R0243
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0243 decodes and executes `BTST`/`BCHG`/`BCLR`/`BSET Dn,Dn` — the
register bit-number form, with a Data Register Direct destination
only. This is the FIRST genuinely new instruction family since
LEA/PEA (R0241-R0242), and the fourth Release executed under the CPU
Architecture Release Optimization Protocol.

Each mnemonic tests bit number `(source Dn % 32)` in the destination
Dn: BTST reads it and modifies nothing; BCHG complements it; BCLR
clears it; BSET sets it. All four set `Z` from the tested bit's own
PRE-modification value — the FIRST mnemonic family in this project's
own history where Z's own definition is not "the result equals zero".

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: four more table rows.
Per the Release Optimization Protocol, this family is treated as its
own isolated release (new architecture: a bit-level operation with a
CCR shape no prior mnemonic in this project has used), but its four
mnemonics are batched into that one release, since they share an
identical structure (bit-number extraction, modulo-32 wrap, Z-flag
computation from the pre-modification bit) and differ only in their
own 2-bit opmode field and their own one-line modification rule.

Encoding `0000 sss 1 oo mmm rrr` — cross-checked against the
well-known real-hardware opcode value `BTST D1,D0 = 0x0300` (bit-
number register = D1, destination = D0). `MASK = 0xF1F8` — the same
wildcard-shape this project has used throughout ("one 3-bit field at
bits 11-9, one 3-bit field at bits 2-0, everything else fixed"), even
though here both wildcarded fields are register numbers rather than a
quick-data value and a destination register.

`set_nz_flags` is NOT reused: it would compute Z from the wrong value
(the modified result, not the pre-modification tested bit) and would
incorrectly touch N (never affected by this family). A new
`set_z_flag_from_tested_bit` helper is introduced instead, placed
immediately after `set_nz_flags` following the project's own
helper-placement convention.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for this Release's own four new
opcode values. Found ZERO existing constants or handlers in this
range.

Four **new files** — `test_cpu_btst.c`, `test_cpu_bchg.c`,
`test_cpu_bclr.c`, `test_cpu_bset.c` — one per mnemonic, matching the
precedent AND.L/OR.L (R0016) set: multiple mnemonics batched into one
Release, but each still gets its own dedicated test file and build
target.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers that each extract
a bit number (modulo 32) from a source register, apply their own
mnemonic-specific rule (test-only / complement / clear / set) to that
bit in a destination register, and set Z from the bit's own
pre-modification value.

---

# 4. Scope

### Included

- Four new `AM_CPU_OPCODE_{BTST,BCHG,BCLR,BSET}_DN_DN_MASK`/`MATCH`
  constant pairs
- Four new private handlers: `handle_{btst,bchg,bclr,bset}_dn_dn`
- A new `set_z_flag_from_tested_bit` helper
- Four new table rows in `k_opcode_table`
- Four new files, four new executables (CMakeLists.txt)
- Host-Side Automated Validation: 61 checks across 36 tests (16 BTST,
  15 each BCHG/BCLR/BSET)

### Excluded

- The immediate bit-number form (`BTST/BCHG/BCLR/BSET #<data>,<ea>`)
  — a natural "second wave", not this Release
- Every Memory `<ea>` destination form (where the bit number is taken
  modulo 8, not 32) — permanently deferred to a future Release
- Every other `0000`-prefixed instruction (ORI, ANDI, SUBI, ADDI,
  EORI, CMPI, MOVEP, and the CCR/SR immediate-logic forms) — entirely
  unscoped, no Gate 0 research done on any of them yet
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

None — this Release introduces a genuinely new CCR shape and does not
reuse any prior mechanism's own formula (unlike R0242's own PEA, which
was the union of two proven mechanisms).

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0242's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — the explicit "Z: Set
  if the bit tested is zero. Cleared otherwise. N, V, C: Not
  affected." rule
- Francesco's own CPU Architecture Release Optimization Protocol
  (2026-08-21), consulted directly to determine this Release's own
  scope (isolated family, batched mnemonics, each its own file)

---

# 7. Outputs

- Four new table entries correctly decoding `BTST`/`BCHG`/`BCLR`/
  `BSET Dn,Dn`
- Four new files: `test_cpu_btst.c` (16 checks), `test_cpu_bchg.c`
  (15 checks), `test_cpu_bclr.c` (15 checks), `test_cpu_bset.c` (15
  checks) — 61 checks total
- All other pre-R0243 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add 4 opcode constant pairs)

src/machine/
    am_cpu.c      (add set_z_flag_from_tested_bit, 4 handlers, 4 table rows)

tests/machine/
    test_cpu_btst.c   (NEW FILE)
    test_cpu_bchg.c   (NEW FILE)
    test_cpu_bclr.c   (NEW FILE)
    test_cpu_bset.c   (NEW FILE)

CMakeLists.txt   (4 new executables, verify target wiring)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0243 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0243 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in the four new suites (61 total) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0243 test file shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per mnemonic confirms Z is set/cleared from the
  tested bit's own PRE-modification value, not the post-modification
  result;
- a dedicated test per mnemonic confirms N, V, and C are all
  completely unaffected;
- a dedicated test per mnemonic confirms the bit number wraps modulo
  32 (bit-number 33 tests bit 1);
- a dedicated test per mnemonic confirms the same-register case
  (`BTST D0,D0` etc.) computes correctly, since the source register
  supplies the bit number AND (as the destination) the tested value
  simultaneously.

### Note: zero test-authoring bugs

Every test address was chosen from a pre-planned, sequential range
BEFORE any test was written. All checks passed on the first build/test
run across all four files.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus all four new suites' own totals, all
passing. Given `D1 = 3` and `D0 = 0`, `BSET D1,D0` sets bit 3 of D0
(giving `D0 = 8`) and sets Z (the tested bit's own old value was 0),
leaving N, V, and C untouched.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_btst`, `test_cpu_bchg`,
  `test_cpu_bclr`, `test_cpu_bset` (see Section 9) and the full
  regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (proactive collision search performed
  before any code was written; found zero collisions; scope determined
  per the Release Optimization Protocol — isolated new family, batched
  mnemonics)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — zero
  test-authoring bugs, first clean run across all four files
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

The immediate bit-number form. Every Memory `<ea>` destination form.
Every other `0000`-prefixed instruction. Odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time — candidates include the
Shift/Rotate family, MULU/MULS/DIVU/DIVS, or Bit Manipulation's own
"second wave" (the immediate bit-number form and/or Memory `<ea>`
destinations).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0243_CPU_Bit_Manipulation_Register/
    ├── R0243_CPU_Bit_Manipulation_Register.md
    ├── specs/
    │   ├── bit_manipulation_register_semantics.md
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
