# Release R0244
## CPU Bit Manipulation: BTST/BCHG/BCLR/BSET #<data>,Dn (immediate bit-number form)

**Release ID:** R0244
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0244 decodes and executes `BTST`/`BCHG`/`BCLR`/`BSET #<data>,Dn` —
the natural "second wave" for Bit Manipulation, mirroring R0243's own
register bit-number establishment (this identical family) exactly.
The bit number now comes from a 16-bit extension word (only the low
byte is meaningful) instead of a source register. This is the fifth
Release executed under the CPU Architecture Release Optimization
Protocol.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: four more table rows.
Per the Release Optimization Protocol, this "second wave" of an
already-proven family is batched into one Release across all four
mnemonics, mirroring R0243's own batching and every prior mnemonic
family's own "register form, then immediate/byte-word form" pacing
(e.g. R0225→R0226 for ADDQ).

Encoding `0000 1000 oo mmm rrr` — cross-checked against the
well-known real-hardware opcode value `BTST #0,D0 = 0x0800`. `MASK =
0xFFF8` — a NEW mask shape for this family (R0243's own register form
used `0xF1F8`, wildcarding two 3-bit fields; this form wildcards only
the destination register, since the bit-number source is now an
extension word, not a register field at all).

**A genuinely new failure mode for this family**: the extension-word
read can fail. R0243's own register form has NO fallible operation at
all (guaranteed success). A dedicated test per mnemonic confirms this
failure leaves `cpu` completely unchanged.

Every other fact is re-confirmed unchanged from R0243's own
establishment: `set_z_flag_from_tested_bit` is reused without
modification, N/V/C remain unaffected, and the bit number is
re-confirmed modulo 32 for the Dn destination width (not assumed to
still hold merely because it held for the register form).

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for this Release's own four new
opcode values. Found ZERO existing constants or handlers in this
range.

`tests/machine/test_cpu_btst.c`, `test_cpu_bchg.c`, `test_cpu_bclr.c`,
and `test_cpu_bset.c` are **extended in place**, not forked, matching
the established "second wave extends the same file" precedent.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers that each read a
16-bit extension word, extract a bit number (modulo 32) from its low
byte, apply the same mnemonic-specific rule R0243 established
(test-only / complement / clear / set), and set Z from the bit's own
pre-modification value.

---

# 4. Scope

### Included

- Four new `AM_CPU_OPCODE_{BTST,BCHG,BCLR,BSET}_IMM_DN_MASK`/`MATCH`
  constant pairs
- Four new private handlers: `handle_{btst,bchg,bclr,bset}_imm_dn`
- Four new table rows in `k_opcode_table`
- Host-Side Automated Validation: 64 new checks across the four
  existing suites (16 new checks each)

### Excluded

- Every Memory `<ea>` destination form (where the bit number is taken
  modulo 8, not 32, for EITHER bit-number form) — permanently
  deferred to a future Release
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

R0243 (frozen) — the register bit-number form's own establishment;
`set_z_flag_from_tested_bit` reused unchanged; the modulo-32 rule
re-confirmed rather than assumed.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0243's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Francesco's own CPU Architecture Release Optimization Protocol
  (2026-08-21), consulted directly to determine this Release's own
  scope

---

# 7. Outputs

- Four new table entries correctly decoding `BTST`/`BCHG`/`BCLR`/
  `BSET #<data>,Dn`
- `tests/machine/test_cpu_btst.c` extended with 16 new checks (32
  total)
- `tests/machine/test_cpu_bchg.c`/`test_cpu_bclr.c`/`test_cpu_bset.c`
  each extended with 16 new checks (31 total each)
- All other pre-R0244 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add 4 opcode constant pairs)

src/machine/
    am_cpu.c      (add 4 handlers, 4 table rows)

tests/machine/
    test_cpu_btst.c   (extended: new immediate-form test section, updated main())
    test_cpu_bchg.c   (extended: new immediate-form test section, updated main())
    test_cpu_bclr.c   (extended: new immediate-form test section, updated main())
    test_cpu_bset.c   (extended: new immediate-form test section, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `CMakeLists.txt`, and every other pre-R0244
test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0244 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in the four extended suites (32/31/31/31) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0244 test file EXCEPT the four Bit
  Manipulation files shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c`, and `CMakeLists.txt` is empty;
- a dedicated test per mnemonic confirms the extension-word read
  failure leaves `cpu` completely unchanged — the genuinely new
  failure class this Release introduces;
- a dedicated test per mnemonic confirms the bit number wraps modulo
  32;
- a dedicated regression per mnemonic confirms the register-form
  shape (R0243's own real opcode) still decodes through its own
  handler, not misrouted into the immediate form's.

### Note: zero test-authoring bugs

Every test address was chosen from a pre-planned, sequential range
BEFORE any test was written. All checks passed on the first build/test
run across all four files.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus all four suites' own new totals, all
passing. Given `D0 = 0` and the extension word `0x0003`, `BSET #3,D0`
sets bit 3 of D0 (giving `D0 = 8`) and sets Z, advancing `pc` by
exactly 4.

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
  per the Release Optimization Protocol — natural second wave, batched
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

Every Memory `<ea>` destination form. Every other `0000`-prefixed
instruction. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Bit Manipulation's own register
and immediate forms are both now complete for the Dn destination.
Memory `<ea>` destinations (modulo-8 bit numbering) remain deferred.
Per the Release Optimization Protocol, the next Release's own scope
will be determined from the actual repository state at that time —
candidates include the Shift/Rotate family, MULU/MULS/DIVU/DIVS, Bit
Manipulation's own Memory `<ea>` destination forms, or the
immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0244_CPU_Bit_Manipulation_Immediate/
    ├── R0244_CPU_Bit_Manipulation_Immediate.md
    ├── specs/
    │   ├── bit_manipulation_immediate_semantics.md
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
