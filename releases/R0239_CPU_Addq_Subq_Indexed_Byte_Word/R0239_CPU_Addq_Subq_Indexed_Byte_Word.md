# Release R0239
## CPU Arithmetic: ADDQ.B/W #<data>,(d8,An,Xn), SUBQ.B/W #<data>,(d8,An,Xn)

**Release ID:** R0239
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0239 decodes and executes ADDQ.B/W #<data>,(d8,An,Xn) and SUBQ.B/W
#<data>,(d8,An,Xn) — the natural "second wave" for Indexed, ADDQ's/
SUBQ's own `<ea>` phase fifth mechanism (R0238), mirroring EOR's own
R0219→R0220 precedent for this identical mechanism exactly. This
CLOSES Indexed entirely for both mnemonics, at all three sizes.

**This Release re-confirms that Indexed has NO A7 byte-width exception
at any size, in EITHER register role** — matching Displacement's own
R0237 finding (not Postincrement's R0233 or Predecrement's R0235
finding, both of which DID discover an A7 exception). This is the
first mechanism where the "no exception" confirmation must hold across
TWO distinct register roles (base and index) rather than one.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: four more table rows.
Combines R0238's own brief-extension-word index-decode shape (base
register, index register selection, index size, 8-bit displacement)
with R0231's own Address Register Indirect byte/word partial-width CCR
idiom - a data-flow/instruction-semantics matter (documented in
`specs/addq_subq_ix_semantics_bw.md`), not an architectural-boundary
change per Manifest §7.5. **No new ADR is introduced.**

**A proactive cross-file check performed BEFORE writing any code**,
continuing the discipline established at R0229-R0238: `grep`'d both
`test_cpu_addq.c` and `test_cpu_subq.c` for this Release's own four
new opcode values (`0x5030`, `0x5070`, `0x5130`, `0x5170`). Found
ZERO existing misdecode-regression tests using these shapes.

**Test addresses deliberately kept wide apart from the start**,
continuing R0235's/R0236's/R0237's/R0238's own proactive application
of R0234's own address-collision lesson: every new test in this
Release used a strict split between the opcode+extension-word range
(`0x270`-`0x350`) and the data range (`0x360`+), chosen BEFORE any
test was written. Zero test-authoring bugs resulted.

`tests/machine/test_cpu_addq.c` and `tests/machine/test_cpu_subq.c`
are **extended in place**, not forked.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers that correctly
read a 16-bit brief extension word, decode its three packed fields,
compute the effective address as `An + index_value + disp8`, then
add/subtract a 3-bit quick-data value (1-8) to/from the byte/word
value at that address - computing full N/Z/V/C/X exactly as R0238's
own `.L` form does, with NO auto-modify at any size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADDQ_B_IX_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADDQ_W_IX_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_B_IX_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_W_IX_MASK`/`MATCH` — public constants
- `handle_addq_b_ix`, `handle_addq_w_ix`, `handle_subq_b_ix`,
  `handle_subq_w_ix` — four new private handlers
- Four new table rows in `k_opcode_table`
- Host-Side Automated Validation: 31 new checks in `test_cpu_addq.c`,
  31 new checks in `test_cpu_subq.c`

### Excluded

- Every other addressing-mode mechanism (Absolute Short, Absolute
  Long) — Indexed only, now CLOSED entirely at all three sizes
- PC-relative and Immediate forms — permanently invalid as a
  destination
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0238 (frozen) — the Indexed mechanism this Release's own byte/word
wave extends. R0231 (frozen) — ADDQ.B/W's/SUBQ.B/W's own Address
Register Indirect partial-width CCR idiom, reused unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0238's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- EOR's own R0220 findings (`handle_eor_b_dn_ix`), consulted directly
  to confirm the brief-extension-word decode shape persists unchanged
  at narrower widths, rather than assumed

---

# 7. Outputs

- Four new table entries correctly decoding ADDQ.B/W and SUBQ.B/W
  `#<data>,(d8,An,Xn)`, confirming NO A7 byte-width exception in
  EITHER register role at this mechanism
- `tests/machine/test_cpu_addq.c` extended with 31 new checks (368
  total)
- `tests/machine/test_cpu_subq.c` extended with 31 new checks (365
  total)
- All other pre-R0239 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADDQ_B_IX / ADDQ_W_IX / SUBQ_B_IX / SUBQ_W_IX
                    opcode constants)

src/machine/
    am_cpu.c      (add handle_addq_b_ix, handle_addq_w_ix,
                    handle_subq_b_ix, handle_subq_w_ix, 4 table rows)

tests/machine/
    test_cpu_addq.c   (extended: new IX byte/word test section, updated main())
    test_cpu_subq.c   (extended: new IX byte/word test section, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `CMakeLists.txt`, and every other pre-R0239
test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0239 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_addq` (368 total) and `test_cpu_subq` (365
  total) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0239 test file EXCEPT
  `test_cpu_addq.c` and `test_cpu_subq.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c`, and `CMakeLists.txt` is empty;
- a dedicated test confirms an ADDRESS register (not just a data
  register) can serve as the index at byte width;
- a dedicated test confirms BOTH the base register AND the index
  register are completely unchanged after execution at byte width -
  no auto-modify at all;
- a dedicated test confirms A7 aliases correctly to usp/ssp when used
  in EITHER role, in both privilege modes;
- a dedicated test confirms an extension-word read failure leaves
  `cpu` completely unchanged at byte width;
- a dedicated regression confirms the `.L`-size Indexed shape (R0238's
  own real opcode) still decodes through its own 32-bit-wide handler,
  not misrouted through the new byte/word handlers.

### Note: zero test-authoring bugs, applying R0234's own lesson proactively

Every test address in this Release was chosen from a pre-planned,
strictly separated opcode+extension-word/data range BEFORE any test
was written - continuing R0235's, R0236's, R0237's, and R0238's own
proactive application of the lesson R0234's own address-collision bug
taught.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both suites' new totals, all
passing. Given `A0 = 0x364`, `D2 = 8`, and a memory cell at `0x370`
(= `0x364 + 8 + 4`) holding `0xEF`, `ADDQ.B #3,(4,A0,D2.L)` writes
`0xF2` back to address `0x370`, leaves `A0` and `D2` both unchanged,
and advances `pc` by exactly 4.

**This closes Indexed entirely for both ADDQ and SUBQ, at all three
sizes (R0238-R0239).**

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_addq` and
  `test_cpu_subq` (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (proactive cross-file opcode-shape search
  performed before any code was written; found zero collisions)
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

Every other addressing-mode mechanism. PC-relative and Immediate
forms. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document, but strongly indicated:
**R0240, ADDQ.L/SUBQ.L #<data>,(xxx).W** — Absolute Short, the next
mechanism EOR's own R0221 opened, mirroring that precedent. The choice
is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0239_CPU_Addq_Subq_Indexed_Byte_Word/
    ├── R0239_CPU_Addq_Subq_Indexed_Byte_Word.md
    ├── specs/
    │   ├── addq_subq_ix_semantics_bw.md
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
