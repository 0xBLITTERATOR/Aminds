# Release R0197
## CPU Or: Absolute Short

**Release ID:** R0197
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0197 decodes and executes `OR.L (xxx).W,Dn` — OR's own SIXTH
addressing-mode mechanism, Absolute Short, mirroring AND's own R0164
establishment pattern (itself mirroring MOVE's own R0045/ADD's own
R0075). OR's own FIRST mechanism living in MC68000 addressing mode
`111` (the "extended" mode).

---

# 2. Architectural Rationale

From R0177's own baseline `MATCH = 0x8090` (ea-mode `010`), Absolute
Short is ea-mode `111`, sub-mode `000`: `MATCH = 0x80B8` (opmode `010`
unchanged, `+0x28` from the ea-mode step), cross-checked against AND's
own actual `AM_CPU_OPCODE_AND_L_AW_DN_MATCH = 0xC0B8`.

**A NEW MASK SHAPE**: unlike every prior OR addressing-mode row
(ea-mode `010` through `110`), whose own low 3 bits (the An/Xn
register field) were always WILDCARDED, this mode's own low 3 bits
are a SUB-MODE SELECTOR (`000` = absolute short, `001` = absolute
long, `010`/`011` = PC-relative forms, `100` = immediate) — a FIXED
part of the pattern, not a variable register — re-verified fresh via
direct inspection of AND's own R0164 finding rather than assumed to
transfer merely because both are AND/OR. `MASK = 0xF1FF` (not
`0xF1F8`).

**No new ADR is introduced.**

Effective address = sign-extend(16-bit extension word) to 32 bits,
reused unchanged from MOVE's own R0045/ADD's own R0075/AND's own
R0164 finding. No `read_address_register` call at all — the first OR
addressing-mode handler with zero register reads for its own address
computation. A7 ALIASING NOT APPLICABLE by construction (no register
operand at all) — a THIRD distinct reason (after "no auto-modify" for
Displacement/Indexed) for A7-independence.

Two sequential fallible Memory reads (extension word, then effective
address), reapplying R0189's own two-step-fallible-read discipline
unchanged. CCR reuses R0177's own formula unchanged.

`tests/machine/test_cpu_or.c` is **extended in place** with 18 new
tests. All 18 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads a 16-bit
absolute-address extension word, sign-extends it to a 32-bit address,
reads the 32-bit source value there, ORs it with the destination data
register, and sets N/Z (V/C unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_L_AW_DN_MASK`/`MATCH` — public constants
- `handle_or_l_aw_dn` — one new private handler
- One new table row in `k_opcode_table` (now three hundred and
  forty-four entries)
- Host-Side Automated Validation: 18 new tests / 35 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked)

### Excluded

- `OR.L Dn,(xxx).W` (the write direction)
- `OR.B/W (xxx).W,Dn` / `OR.B/W Dn,(xxx).W` (the byte/word wave, both
  directions)
- Every other OR addressing-mode mechanism beyond Absolute Short
  (Absolute Long, PC-relative Displacement, PC-relative Indexed,
  Immediate)
- EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction
  family's own addressing-mode support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind (`src/hal/rpi4/`
  untouched)

---

# 5. Dependencies

R0045 (frozen, MOVE Absolute Short) / R0075 (frozen, ADD Absolute
Short) / R0164 (frozen, AND Absolute Short) — the address-computation
shape, sign-extension finding, new mask shape, and A7-not-applicable
finding, reused directly. R0177 (frozen, OR.L (An),Dn) — the CCR
formula.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_L_AW_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_and_l_aw_dn` — the
  Absolute Short template, confirmed by direct inspection this
  Release

---

# 7. Outputs

- One new table entry correctly decoding `OR.L (xxx).W,Dn`, including
  correct `pc+=4` advancement, sign-extension of high addresses, and
  non-collision proofs against OR.L Dn,Dn (R0016), OR.L (An),Dn
  (R0177), and DIVU.W's own opmode-011 shape
- `tests/machine/test_cpu_or.c` extended with 18 new tests / 35 new
  checks (1346 total in this suite)
- OR's own sixth addressing-mode mechanism, Absolute Short,
  established at `.L` size, read direction only

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_L_AW_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_or_l_aw_dn, 1 table row)

tests/machine/
    test_cpu_or.c   (or_l_aw_opcode() helper, 18 new test
                      functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0197 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0197 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (1346 checks, including R0016's/
  R0019's/R0177-R0196's own 1311 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0197 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- sign-extension of high addresses is explicitly proven via a directed
  failure;
- A7 aliasing is explicitly confirmed NOT APPLICABLE by construction
  (no register operand);
- non-collision is confirmed against OR.L Dn,Dn (R0016), OR.L
  (An),Dn (R0177), and DIVU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `OR.L (0x0100).W,D1` at `pc=0x10` with `D1=0x0F000F00` and
Memory[0x100]=0x00F000F0, `D1` becomes `0x0FF00FF0`, and `pc` advances
by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_or` (see Section 9)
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
  Target Not Applicable to this Release)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0196: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`OR.L Dn,(xxx).W` (write direction). `OR.B/W (xxx).W,Dn`/`OR.B/W
Dn,(xxx).W` (byte/word wave, both directions). Every other OR
addressing-mode mechanism. EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `OR.L
Dn,(xxx).W`, the write-direction mirror, mirroring AND's own R0165
establishment pattern. The choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0197_CPU_Or_Absolute_Short/
    ├── R0197_CPU_Or_Absolute_Short.md   (this document)
    ├── specs/
    │   ├── or_aw_dn_semantics.md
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
