# Release R0120
## CPU Sub: PC-Relative Indexed Byte/Word

**Release ID:** R0120
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0120 decodes and executes `SUB.B/W (d8,PC,Xn),Dn` — PC-relative
Indexed's own byte/word wave for the read direction, the ONLY
remaining wave for this mechanism, since it has no write direction to
wave either (real hardware forbids PC-relative destinations for any
instruction, independently re-confirmed for SUB at R0117/R0119).
Mirrors ADD's own R0084 establishment pattern at this same mechanism.
With this pair, SUB's own PC-Relative Indexed mechanism reaches 100%
completion — the NINTH of SUB's own ten addressing-mode mechanisms to
do so.

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as R0119 — only the opmode field's own top
nibble changes: `000`=byte, `001`=word (vs `010`=long, R0119),
ea-mode/sub-mode stay `111`/`011`. `MATCH = 0x903B` (byte, from
R0119's own `0x90BB`, subtracting the `010` opmode's own `0x80`
contribution); `MATCH = 0x907B` (word, subtracting the `001` opmode's
own `0x40` contribution). Verified via direct bit construction,
cross-checked against ADD's own identical opmode-substitution step at
this same mechanism (`AM_CPU_OPCODE_ADD_B_PCIX_DN_MATCH = 0xD03B`,
`AM_CPU_OPCODE_ADD_W_PCIX_DN_MATCH = 0xD07B`) and the cached Musashi
opcode-table source (the general `sub 8/16 er .` catch-all rows,
allowed-ea legend includes lowercase `x` for PC-relative indexed at
both sizes too — independently re-checked, not assumed from the
`.L`-size R0119 finding).

**No new ADR is introduced** — the 119th consecutive Release reaching
this determination.

Base and index-decode formulas unchanged from R0119's own `.L`
finding: `(cpu->pc + 2) + index(sign-extended per its own W/L bit) +
sign-extend(8-bit displacement)`. No `read_address_register` call for
the base; still called for the INDEX role. CCR reuses R0014's own
SUB.B/W formula unchanged. TWO fallible Memory operations per size
(extension word, effective address), identical shape to R0119's own
`.L`-size finding. `pc += 4` at every size. A7 aliasing NOT APPLICABLE
to the base at either size (same reason as R0119), but APPLICABLE to
the INDEX register role — reused from R0105/R0119.

**RELEASE GRANULARITY**: unlike every prior SUB mechanism with a write
direction, this mechanism has no write direction to split against —
byte and word are bundled into ONE Release, mirroring ADD's own R0084
(the identical situation at the identical mechanism) and SUB's own
R0118 precedent (the identical situation at the sibling PC-relative
mechanism).

`tests/machine/test_cpu_sub.c` is **extended in place** with 26 new
tests (13 per size), adapting ADD's own R0084 test template for SUB's
own subtraction semantics and non-commutative operand order. **Zero
test-authoring bugs — all 26 new tests passed on the first full
build/test run.**

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte, word — the
mechanism's own only direction at either size) that each read a 16-bit
brief extension word, decode an index register and an 8-bit
displacement from its own sub-fields, sum the program counter's own
`pc+2` base with the index value and the displacement, read a narrow
value from the resulting effective address, and subtract it from a
destination Dn's own low byte/word, preserving the untouched upper
bits.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_PCIX_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUB_W_PCIX_DN_MASK`/`MATCH` — public constants
- `handle_sub_b_pcix_dn`, `handle_sub_w_pcix_dn` — two new private
  handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  thirty-one entries)
- Host-Side Automated Validation: 26 new tests / 51 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist on real hardware for this
  mechanism)
- `SUB.#imm,Dn` (Immediate — the TENTH and final SUB mechanism)
- CMP/AND/OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD instruction family's own addressing-
  mode support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0014 (frozen) — SUB's own byte/word CCR formula. R0105 (frozen) —
SUB's own brief extension-word index-decode idiom. R0119 (frozen) —
SUB's own PC-relative-indexed base formula and the independently
re-confirmed "no write direction" finding. ADD's own R0084 (frozen) —
the identical byte/word opmode-substitution step at this same
mechanism.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 8/16 er .` catch-all rows, allowed-ea legend confirming
  PC-relative indexed as a legal source at both narrow sizes

---

# 7. Outputs

- Two new table entries correctly decoding `SUB.B (d8,PC,Xn),Dn` and
  `SUB.W (d8,PC,Xn),Dn`, including correct `pc+=4` advancement at
  either size, the `pc+2`-as-base address formula combined with
  index-register decoding, destination-upper-bits preservation, and a
  non-collision proof against SUB.L (d8,PC,Xn),Dn (R0119), SUB.B/W
  (An),Dn (R0089), and SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 26 new tests / 51 new
  checks (2043 total in this suite)
- SUB's own PC-relative Indexed mechanism 100% COMPLETE — all three
  sizes, its own only direction — the NINTH of SUB's own ten
  mechanisms to reach that state

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B/W_PCIX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_pcix_dn, handle_sub_w_pcix_dn,
                    2 table rows)

tests/machine/
    test_cpu_sub.c   (sub_b_pcix_opcode()/sub_w_pcix_opcode()
                       helpers, 26 new test functions, updated
                       main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0120 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0120 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (2043 checks, including R0011's/
  R0014's/R0087's-R0119's own 1992 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0120 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- destination-upper-bits preservation is confirmed at both sizes;
- full isolation confirms only the destination and index registers are
  touched — every other D register, every A register (as a base), and
  usp/ssp are untouched;
- both fallible reads (extension word, effective address) are
  confirmed independently at both sizes;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed at both sizes;
- non-collision is confirmed against SUB.L (d8,PC,Xn),Dn (R0119),
  SUB.B/W (An),Dn (R0089), SUB.B (d8,PC,Xn),Dn vs SUB.W
  (d8,PC,Xn),Dn's own cross-size non-collision, and SUBA.L's own
  opmode-111 shape.

---

# 10. Observable Result

Given `SUB.B (0x20,PC,D2.L),D1` at `pc=0x10` with `D2=0`, `D1=20`, and
Memory[0x32]=8 (since `pc+2=0x12`, `+D2(0)+0x20=0x32`), `D1`'s own low
byte becomes `12` (upper 24 bits unchanged), and `pc` advances by
exactly 4. Identically for `SUB.W` at word width.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_sub` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release; zero test-authoring bugs)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0119: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for this mechanism).
`SUB.#imm,Dn` (Immediate). CMP/AND/OR/EOR's own `<ea>` support. Every
other non-MOVE/non-ADD instruction family's own addressing-mode
support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is SUB's own
TENTH and FINAL addressing-mode mechanism, Immediate (`SUB.#imm,Dn`),
mirroring ADD's own R0085 establishment pattern. Completing it closes
SUB's own entire addressing-mode surface, mirroring ADD's own R0086
milestone. The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0120_CPU_Sub_PC_Relative_Indexed_Byte_Word/
    ├── R0120_CPU_Sub_PC_Relative_Indexed_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_pcix_dn_semantics_bw.md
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
