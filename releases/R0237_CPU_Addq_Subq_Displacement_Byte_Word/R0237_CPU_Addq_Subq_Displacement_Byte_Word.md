# Release R0237
## CPU Arithmetic: ADDQ.B/W #<data>,(d16,An), SUBQ.B/W #<data>,(d16,An)

**Release ID:** R0237
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0237 decodes and executes ADDQ.B/W #<data>,(d16,An) and SUBQ.B/W
#<data>,(d16,An) — the natural "second wave" for Displacement, ADDQ's/
SUBQ's own `<ea>` phase fourth mechanism (R0236), mirroring EOR's own
R0217→R0218 precedent for this identical mechanism exactly. This
CLOSES Displacement entirely for both mnemonics, at all three sizes.

**This Release re-confirms that Displacement has NO A7 byte-width
exception at any size** — the genuinely different outcome from R0233's
own Postincrement finding and R0235's own Predecrement finding, both
of which DID discover an A7 exception at their own byte/word wave.
Displacement has no auto-modify at all, so there is nothing for
`postincrement_byte_amount`/`predecrement_byte_amount` to apply to.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: four more table rows.
Combines R0236's own extension-word-first, three-fallible-operation
shape with R0231's own Address Register Indirect byte/word
partial-width CCR idiom - a data-flow/instruction-semantics matter
(documented in `specs/addq_subq_di_semantics_bw.md`), not an
architectural-boundary change per Manifest §7.5. **No new ADR is
introduced.**

**A proactive cross-file check performed BEFORE writing any code**,
continuing the discipline established at R0229-R0236: `grep`'d both
`test_cpu_addq.c` and `test_cpu_subq.c` for this Release's own four
new opcode values (`0x5028`, `0x5068`, `0x5128`, `0x5168`). Found
ZERO existing misdecode-regression tests using these shapes.

**Test addresses deliberately kept wide apart from the start**,
continuing R0235's/R0236's own proactive application of R0234's own
address-collision lesson: every new test in this Release used a
strict split between the opcode+extension-word range (`0x0B0`-`0x180`)
and the data range (`0x210`+), chosen BEFORE any test was written.
Zero test-authoring bugs resulted.

`tests/machine/test_cpu_addq.c` and `tests/machine/test_cpu_subq.c`
are **extended in place**, not forked.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers that correctly
read a 16-bit displacement extension word, sign-extend it, add it to
the base address register's own current value to compute the
effective address, then add/subtract a 3-bit quick-data value (1-8)
to/from the byte/word value at that effective address - computing
full N/Z/V/C/X exactly as R0236's own `.L` form does, with NO
auto-modify at any size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADDQ_B_DI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADDQ_W_DI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_B_DI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_W_DI_MASK`/`MATCH` — public constants
- `handle_addq_b_di`, `handle_addq_w_di`, `handle_subq_b_di`,
  `handle_subq_w_di` — four new private handlers
- Four new table rows in `k_opcode_table`
- Host-Side Automated Validation: 26 new checks in `test_cpu_addq.c`,
  26 new checks in `test_cpu_subq.c`

### Excluded

- Every other addressing-mode mechanism (Indexed, Absolute Short,
  Absolute Long) — Displacement only, now CLOSED entirely at all three
  sizes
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

R0236 (frozen) — the Displacement mechanism this Release's own
byte/word wave extends. R0231 (frozen) — ADDQ.B/W's/SUBQ.B/W's own
Address Register Indirect partial-width CCR idiom, reused unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0236's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- EOR's own R0218 findings (`handle_eor_b_dn_di`), consulted directly
  to confirm the extension-word/three-fallible-operation shape persists
  unchanged at narrower widths, rather than assumed

---

# 7. Outputs

- Four new table entries correctly decoding ADDQ.B/W and SUBQ.B/W
  `#<data>,(d16,An)`, confirming NO A7 byte-width exception at this
  mechanism
- `tests/machine/test_cpu_addq.c` extended with 26 new checks (311
  total)
- `tests/machine/test_cpu_subq.c` extended with 26 new checks (308
  total)
- All other pre-R0237 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADDQ_B_DI / ADDQ_W_DI / SUBQ_B_DI / SUBQ_W_DI
                    opcode constants)

src/machine/
    am_cpu.c      (add handle_addq_b_di, handle_addq_w_di,
                    handle_subq_b_di, handle_subq_w_di, 4 table rows)

tests/machine/
    test_cpu_addq.c   (extended: new DI byte/word test section, updated main())
    test_cpu_subq.c   (extended: new DI byte/word test section, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `CMakeLists.txt`, and every other pre-R0237
test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0237 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_addq` (311 total) and `test_cpu_subq` (308
  total) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0237 test file EXCEPT
  `test_cpu_addq.c` and `test_cpu_subq.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c`, and `CMakeLists.txt` is empty;
- a dedicated test confirms a NEGATIVE displacement is correctly
  sign-extended at byte width, mirroring R0236's own `.L`-size proof;
- a dedicated test confirms the address register itself is completely
  unchanged after execution at byte width - no A7 exception, no
  auto-modify at all;
- a dedicated test confirms an extension-word read failure leaves
  `cpu` completely unchanged at byte width;
- a dedicated regression confirms the `.L`-size Displacement shape
  (R0236's own real opcode) still decodes through its own 32-bit-wide
  handler, not misrouted through the new byte/word handlers.

### Note: zero test-authoring bugs, applying R0234's own lesson proactively

Every test address in this Release was chosen from a pre-planned,
strictly separated opcode+extension-word/data range BEFORE any test
was written - continuing R0235's and R0236's own proactive application
of the lesson R0234's own address-collision bug taught.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both suites' new totals, all
passing. Given `A0 = 0x214` and a memory cell at `0x21C` holding
`0xEF`, `ADDQ.B #3,(8,A0)` writes `0xF2` back to address `0x21C`,
leaves `A0` unchanged at `0x214`, and advances `pc` by exactly 4.

**This closes Displacement entirely for both ADDQ and SUBQ, at all
three sizes (R0236-R0237).**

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
**R0238, ADDQ.L/SUBQ.L #<data>,(An,Xn)** — Indexed, the next mechanism
EOR's own R0219 opened, mirroring that precedent. The choice is made
by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0237_CPU_Addq_Subq_Displacement_Byte_Word/
    ├── R0237_CPU_Addq_Subq_Displacement_Byte_Word.md
    ├── specs/
    │   ├── addq_subq_di_semantics_bw.md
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
