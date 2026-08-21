# Release R0240
## CPU Arithmetic: ADDQ/SUBQ #<data>,(xxx).W and #<data>,(xxx).L — ALL SIZES

**Release ID:** R0240
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0240 decodes and executes ADDQ/SUBQ `#<data>,(xxx).W` (Absolute
Short) and `#<data>,(xxx).L` (Absolute Long), at all three sizes
(`.B`/`.W`/`.L`), for both mnemonics — the sixth and seventh of ADDQ's/
SUBQ's own seven expected `<ea>` mechanisms, mirroring EOR's own
R0221-R0224 establishment pattern for these two mechanisms exactly.

**This is the first Release executed under Francesco's CPU
Architecture Release Optimization Protocol** (2026-08-21, saved to
memory as `aminds-cpu-release-optimization-protocol`): the protocol
directs Claude to determine release scope dynamically and batch
aggressively when patterns are already proven. Absolute Short and
Absolute Long introduce no new architecture — both reuse the
already-proven full-32-bit (R0230) and byte/word partial-width (R0231)
CCR idioms unchanged, and neither has ANY register operand for the
destination (no base register, no index register), making this
Release's own risk profile lower than any prior `<ea>` mechanism
despite covering twice the mechanism-count in one Release. Governance,
the Definition of Done, and every validation requirement are
unchanged from every prior Release.

**Completing this Release CLOSES ADDQ's/SUBQ's own ENTIRE `<ea>`
phase** — mirroring EOR's own R0224 "entire addressing-mode surface
complete" milestone marker.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: twelve more table
rows. `MASK = 0xF1FF` for every new row (not `0xF1F8`): Absolute
Short/Long have NO register field to wildcard — mode is fixed at
`111`, and the low 3 bits (fixed `000` for AW, `001` for AL) are part
of the match, not a wildcard, re-confirmed by direct inspection of
EOR's own `AM_CPU_OPCODE_EOR_B_DN_AW_MASK` constant. Absolute Short
sign-extends a single 16-bit extension word to form the address
(`handle_eor_l_dn_aw`'s own R0221 shape); Absolute Long reads a full
32-bit extension address directly via `am_memory_read32`, no
sign-extension needed (`handle_eor_l_dn_al`'s own R0223 shape),
advancing `pc` by 6 — a new value never used before in ADDQ's/SUBQ's
own history. Both mechanisms keep the THREE-fallible-operation shape
(extension-word read, destination read, destination write) already
established at Displacement/Indexed. This is a data-flow/instruction-
semantics matter (documented in `specs/addq_subq_aw_al_semantics.md`),
not an architectural-boundary change per Manifest §7.5. **No new ADR
is introduced.**

**A proactive cross-file check performed BEFORE writing any code**:
`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for this
Release's own twelve new opcode values. Found ZERO existing misdecode
regressions using these shapes.

`tests/machine/test_cpu_addq.c` and `tests/machine/test_cpu_subq.c`
are **extended in place**, not forked.

---

# 3. Engineering Goal

Extend the opcode dispatch table with twelve handlers (two mechanisms
× three sizes × two mnemonics) that correctly compute an
extension-word-derived absolute address (sign-extended for Absolute
Short, direct for Absolute Long) with no register operand at all, then
add/subtract a 3-bit quick-data value (1-8) to/from the value at that
address — computing full N/Z/V/C/X exactly as every prior `<ea>`
mechanism does.

---

# 4. Scope

### Included

- Twelve new `AM_CPU_OPCODE_{ADDQ,SUBQ}_{B,W,L}_{AW,AL}_MASK`/`MATCH`
  constant pairs
- Twelve new private handlers: `handle_{addq,subq}_{b,w,l}_{aw,al}`
- Twelve new table rows in `k_opcode_table`
- Host-Side Automated Validation: 22 new checks in `test_cpu_addq.c`,
  22 new checks in `test_cpu_subq.c`

### Excluded

- PC-relative and Immediate forms — permanently invalid as a
  destination (ADDQ/SUBQ's own `<ea>` phase is now fully closed at
  seven of seven valid mechanisms)
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind
- A positive, in-bounds test distinguishing sign-extension from
  zero-extension for Absolute Short's own 16-bit address (this
  project's own 1024-byte flat host Memory model cannot represent an
  address large enough for the two behaviors to diverge while staying
  in-bounds — see `docs/README.md` for the full reasoning)

---

# 5. Dependencies

R0238/R0239 (frozen) — Indexed's own closure, the fifth mechanism to
close before Absolute Short/Long open. R0230 (frozen) — the `<ea>`
full-32-bit CCR formula, reused unchanged. R0231 (frozen) — the
byte/word partial-width CCR idiom, reused unchanged. R0221-R0224
(frozen) — EOR's own Absolute Short/Long establishment pattern,
mirrored here.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0239's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- EOR's own R0221/R0223 findings (`handle_eor_l_dn_aw`,
  `handle_eor_l_dn_al`), consulted directly to confirm the
  extension-word shape and the `0xF1FF` mask rather than assumed
- Francesco's own CPU Architecture Release Optimization Protocol
  (2026-08-21), consulted directly to determine this Release's own
  batched scope

---

# 7. Outputs

- Twelve new table entries correctly decoding ADDQ/SUBQ
  `#<data>,(xxx).W` and `#<data>,(xxx).L` at all three sizes
- `tests/machine/test_cpu_addq.c` extended with 22 new checks (390
  total)
- `tests/machine/test_cpu_subq.c` extended with 22 new checks (387
  total)
- All other pre-R0240 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add 12 ADDQ/SUBQ AW/AL opcode constant pairs)

src/machine/
    am_cpu.c      (add 12 handlers, 12 table rows)

tests/machine/
    test_cpu_addq.c   (extended: new AW/AL test section, updated main())
    test_cpu_subq.c   (extended: new AW/AL test section, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `CMakeLists.txt`, and every other pre-R0240
test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0240 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_addq` (390 total) and `test_cpu_subq` (387
  total) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0240 test file EXCEPT
  `test_cpu_addq.c` and `test_cpu_subq.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c`, and `CMakeLists.txt` is empty;
- dedicated tests confirm `pc += 4` for Absolute Short and `pc += 6`
  for Absolute Long — a value never used before in ADDQ's/SUBQ's own
  history;
- dedicated tests confirm correct results at all three sizes for both
  mechanisms;
- dedicated tests confirm the extension-word/address read failure
  leaves `cpu` completely unchanged for both mechanisms;
- a dedicated regression confirms the Indexed shape (R0238's own real
  opcode) and the sibling Absolute Long/Short shape each still decode
  through their own handler, not misrouted into each other.

### Note: zero test-authoring bugs

Every test address was chosen from a pre-planned, strictly separated
opcode+extension-word range (`0x000-0x0FF`) and data range
(`0x100+`) BEFORE any test was written. All checks passed on the
first build/test run for both files.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both suites' new totals, all
passing. Given a memory cell at absolute address `0x110` holding
`0xEF`, `ADDQ.B #3,($110).W` writes `0xF2` back to address `0x110` and
advances `pc` by exactly 4. Given a memory cell at absolute address
`0x100` holding `0`, `ADDQ.L #1,($100).L` writes `1` back to address
`0x100` and advances `pc` by exactly 6.

**This CLOSES ADDQ's/SUBQ's own ENTIRE `<ea>` addressing-mode phase —
all seven mechanisms (Address Register Indirect, Postincrement,
Predecrement, Displacement, Indexed, Absolute Short, Absolute Long),
at all three sizes, for both mnemonics.**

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
  performed before any code was written; found zero collisions;
  batched scope determined per the new Release Optimization Protocol)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — zero
  test-authoring bugs, first clean run for both files despite the
  twelve-handler batched scope
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

PC-relative and Immediate forms. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

ADDQ's/SUBQ's own ENTIRE `<ea>` phase is now complete. The milestone's
own true full scope beyond MOVE/ADD/SUB/CMP/AND/OR/EOR/ADDQ/SUBQ
remains unscoped: shifts/rotates, bit manipulation,
MULU/MULS/DIVU/DIVS, LEA/PEA, LINK/UNLK, MOVEM/MOVEP, the
immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI), TRAP/TRAPV/CHK, RTE,
and exception handling beyond RESET. The next Release's own scope will
be determined per the Release Optimization Protocol from the actual
repository state at that time.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0240_CPU_Addq_Subq_Absolute_Short_Long/
    ├── R0240_CPU_Addq_Subq_Absolute_Short_Long.md
    ├── specs/
    │   ├── addq_subq_aw_al_semantics.md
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
