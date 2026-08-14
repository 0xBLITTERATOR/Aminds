# Release R0118
## CPU Sub: PC-Relative Displacement Byte/Word

**Release ID:** R0118
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0118 decodes and executes `SUB.B/W (d16,PC),Dn` — PC-relative
Displacement's own byte/word wave for the read direction, the ONLY
remaining wave for this mechanism, since it has no write direction to
wave either (real hardware forbids PC-relative destinations for any
instruction, independently re-confirmed for SUB at R0117). Mirrors
ADD's own R0082 establishment pattern at this same mechanism, and
SUB's own R0089/R0092/R0097/R0101/R0107/R0111/R0115 analogous
byte/word waves for the prior mechanisms' own read directions. With
this pair, SUB's own PC-Relative Displacement mechanism reaches 100%
completion — the EIGHTH of SUB's own ten addressing-mode mechanisms
to do so.

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as R0117 — only the opmode field's own top
nibble changes: `000`=byte, `001`=word (vs `010`=long, R0117),
ea-mode/sub-mode stay `111`/`010`. `MATCH = 0x903A` (byte, from
R0117's own `0x90BA`, subtracting the `010` opmode's own `0x80`
contribution); `MATCH = 0x907A` (word, subtracting the `001` opmode's
own `0x40` contribution). Verified via direct bit construction,
cross-checked against ADD's own identical opmode-substitution step at
this same mechanism (`AM_CPU_OPCODE_ADD_B_PCDI_DN_MATCH = 0xD03A`,
`AM_CPU_OPCODE_ADD_W_PCDI_DN_MATCH = 0xD07A`) and the cached Musashi
opcode-table source (the general `sub 8/16 er .` catch-all rows,
allowed-ea legend includes lowercase `d` for PC-relative displacement
at both sizes too — independently re-checked, not assumed from the
`.L`-size R0117 finding).

**No new ADR is introduced** — the 117th consecutive Release reaching
this determination.

Base formula unchanged from R0117's own `.L` finding: `(cpu->pc + 2) +
sign-extend(16-bit displacement)`. No `read_address_register` call at
any size — the base is the program counter itself. CCR reuses R0014's
own SUB.B/W formula unchanged. TWO fallible Memory operations per size
(extension word, effective address), identical shape to R0117's own
`.L`-size finding. `pc += 4` at every size.

**RELEASE GRANULARITY**: unlike every prior SUB mechanism
(R0087-R0116), which split each byte/word wave into a separate
read-direction and write-direction Release, this mechanism has no
write direction to split against — byte and word are bundled into ONE
Release, mirroring ADD's own R0082 (the identical situation at the
identical mechanism).

`tests/machine/test_cpu_sub.c` is **extended in place** with 34 new
tests (17 per size), adapting R0117's own test template narrowed to
byte/word width, combined with R0115's own byte/word
destination-upper-bits-preservation pattern. **Zero test-authoring
bugs — all 34 new tests passed on the first full build/test run.**

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte, word — the
mechanism's own only direction at either size) that each read a 16-bit
displacement extension word, add it (sign-extended) to the address of
that extension word itself (`pc+2`), read a narrow value from the
resulting effective address, and subtract it from a destination Dn's
own low byte/word, preserving the untouched upper bits.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_PCDI_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUB_W_PCDI_DN_MASK`/`MATCH` — public constants
- `handle_sub_b_pcdi_dn`, `handle_sub_w_pcdi_dn` — two new private
  handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  twenty-eight entries)
- Host-Side Automated Validation: 34 new tests / 66 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist on real hardware for this
  mechanism)
- Every other SUB addressing-mode mechanism beyond PC-relative
  Displacement (PC-relative Indexed, Immediate)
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

R0014 (frozen) — SUB's own byte/word CCR formula. R0117 (frozen) —
SUB's own PC-relative base formula (`pc+2`) and the independently
re-confirmed "no write direction" finding. ADD's own R0082 (frozen) —
the identical byte/word opmode-substitution step at this same
mechanism.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 8/16 er .` catch-all rows, allowed-ea legend confirming
  PC-relative displacement as a legal source at both narrow sizes

---

# 7. Outputs

- Two new table entries correctly decoding `SUB.B (d16,PC),Dn` and
  `SUB.W (d16,PC),Dn`, including correct `pc+=4` advancement at either
  size, the `pc+2`-as-base address formula, destination-upper-bits
  preservation, and a non-collision proof against SUB.L (d16,PC),Dn
  (R0117), SUB.B/W (An),Dn (R0089), and SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 34 new tests / 66 new
  checks (1956 total in this suite)
- SUB's own PC-relative Displacement mechanism 100% COMPLETE — all
  three sizes, its own only direction — the EIGHTH of SUB's own ten
  mechanisms to reach that state

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B/W_PCDI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_pcdi_dn, handle_sub_w_pcdi_dn,
                    2 table rows)

tests/machine/
    test_cpu_sub.c   (sub_b_pcdi_opcode()/sub_w_pcdi_opcode()
                       helpers, 34 new test functions, updated
                       main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0118 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0118 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1956 checks, including R0011's/
  R0014's/R0087's-R0117's own 1890 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0118 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- a negative displacement is confirmed to sign-extend correctly at
  both sizes;
- destination-upper-bits preservation is confirmed at both sizes;
- full isolation confirms EVERY A register/usp/ssp is completely
  untouched — no base/index register to read at all;
- both fallible reads (extension word, effective address) are
  confirmed independently at both sizes;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed at both sizes;
- non-collision is confirmed against SUB.L (d16,PC),Dn (R0117),
  SUB.B/W (An),Dn (R0089), SUB.B (d16,PC),Dn vs SUB.W (d16,PC),Dn's own
  cross-size non-collision, and SUBA.L's own opmode-111 shape.

---

# 10. Observable Result

Given `SUB.B (16,PC),D1` at `pc=0x10` with `D1=20` and
Memory[0x22]=8 (since `pc+2=0x12`, `+16=0x22`), `D1`'s own low byte
becomes `12` (upper 24 bits unchanged), and `pc` advances by exactly
4. Identically for `SUB.W` at word width.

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

As R0001-R0117: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for this mechanism). Every
other SUB addressing-mode mechanism beyond PC-relative Displacement
(PC-relative Indexed, Immediate). CMP/AND/OR/EOR's own `<ea>` support.
Every other non-MOVE/non-ADD instruction family's own addressing-mode
support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is SUB's own
NINTH addressing-mode mechanism, PC-relative Indexed (`SUB.L
(d8,PC,Xn),Dn`), mirroring ADD's own R0083 establishment pattern. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0118_CPU_Sub_PC_Relative_Displacement_Byte_Word/
    ├── R0118_CPU_Sub_PC_Relative_Displacement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_pcdi_dn_semantics_bw.md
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
