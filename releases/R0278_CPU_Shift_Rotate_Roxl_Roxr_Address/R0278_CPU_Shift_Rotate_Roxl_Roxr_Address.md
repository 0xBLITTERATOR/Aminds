# Release R0278
## CPU Shift/Rotate Address: ROXL/ROXR.W <ea>

**Release ID:** R0278
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0278 closes the memory-form gap for ROXL and ROXR the same way
R0275/R0276/R0277 closed it for ASL/ASR, LSL/LSR, and ROL/ROR — all
seven data-alterable memory forms (14 handlers: 2 mnemonics × 7
forms, word-only, fixed rotate count of 1). **This Release closes the
ENTIRE eight-mnemonic Shift/Rotate memory-form effort** first opened
at R0275: ASL, ASR, LSL, LSR, ROL, ROR, ROXL, and ROXR all now have
complete addressing-mode parity between their own Dn-only and
seven-form memory-destination shapes. This is the thirty-ninth
Release executed under the CPU Architecture Release Optimization
Protocol, and the fourth and final Release in the Shift/Rotate
family's own memory-form sequence.

---

# 2. Architectural Rationale

Reuses R0275's own already-derived opcode sub-format directly:
`1110 0 tt d 11 mmm rrr`, with `tt=10` (Rotate through Extend) — the
same two-bit type value the register form's own R0248 comment already
established for ROXL/ROXR. No new bit-level research was required.

**Fresh per-form templates, following R0277's own precedent rather
than R0276's own transformation approach**: ROXL's/ROXR's own compute
step introduces a THIRD genuinely distinct CCR relationship within
this family. Unlike plain Rotate (ROL/ROR, R0277 — X entirely
ignored) and unlike plain Shift (ASL/ASR/LSL/LSR, R0275/R0276 — X
mirrors C as an OUTPUT only), rotate-through-extend actively CONSUMES
the OLD X value as an INPUT to the rotate itself (becoming the new
LSB for ROXL, or the new MSB for ROXR), while ALSO freshly computing
a NEW X = C as an output from the bit rotated out. This dual
input-and-output role for X has no memory-form precedent anywhere in
this codebase; fresh templates, written directly from ROXL's/ROXR's
own already-frozen Dn-only formula, kept this distinction explicit
rather than risking a transformation script conflating the "consume
old X" and "compute new X" steps.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all fourteen of this
Release's own new MATCH values, AND the entire test tree. Found ZERO
existing constants or handlers in this range.

**No batching decision was needed** — ROXL/ROXR is the last pair in
the Shift/Rotate memory-form family, so unlike R0275-R0277, there is
no remaining sibling pair to weigh against.

---

# 3. Engineering Goal

Extend the opcode dispatch table with fourteen handlers (2 mnemonics
× 7 forms) that read a 16-bit value from any legal ROXL/ROXR memory
destination, rotate it left/right through the X flag by exactly 1
(consuming the old X value as the vacated bit, and producing a new
X = C from the bit rotated out), write the result back to the same
address, and set N/Z/C/X with V always clear — with PC advancement
uniform across form.

---

# 4. Scope

### Included

- 14 new `AM_CPU_OPCODE_{ROXL,ROXR}_W_{AI,PI,PD,DI,IX,AW,AL}_MASK`/
  `MATCH` constant pairs
- 14 new private handlers
- 14 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_roxl.c` and `test_cpu_roxr.c` each extended
  in place — 15 new tests each (30 total)
- **Closure of the entire eight-mnemonic Shift/Rotate memory-form
  effort** (ASL, ASR, LSL, LSR, ROL, ROR, ROXL, ROXR)

### Excluded

- ROXL/ROXR's own `.B`/`.L` memory forms — structurally nonexistent,
  the same reason every prior Shift/Rotate memory-form Release
  excluded them
- ROXL/ROXR's own Dn-direct, An-direct, PC-relative, and immediate-
  source memory forms — illegal shift/rotate targets
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0275 (frozen) — the Shift/Rotate memory-form opcode sub-format and
mechanism, reused verbatim. R0248 (frozen) — ROXL's/ROXR's own
Dn-only rotate-through-extend CCR formula, reused verbatim.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Direct inspection of ROXL's/ROXR's own already-frozen Dn-only
  handlers to derive the `data=1` special case of the rotate-through-
  extend compute step and CCR formula, combined with ASL's/ASR's own
  R0275 addressing-mode templates for the read-modify-write shape
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- 14 new table entries correctly decoding `ROXL.W <ea>` and
  `ROXR.W <ea>` across all seven legal data-alterable destination
  forms
- `tests/machine/test_cpu_roxl.c` and `test_cpu_roxr.c` — 15 new
  tests each, all passing
- A passing static check confirming no dynamic allocation was
  introduced
- The entire eight-mnemonic Shift/Rotate memory-form family now
  closed

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 14 opcode constant pairs)

src/machine/
    am_cpu.c        (add 14 handlers, 14 table rows)

tests/machine/
    test_cpu_roxl.c    (15 new tests, EXTENDED IN PLACE)
    test_cpu_roxr.c    (15 new tests, EXTENDED IN PLACE)

CMakeLists.txt   (verify target COMMENT/echo wording updated only)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0278 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0278 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 30 new tests (15 per file) pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to `test_cpu_roxl.c` and
  `test_cpu_roxr.c` among test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms the OLD X value is genuinely consumed as
  an input to the rotate (not merely ignored), reused verbatim from
  the Dn-only forms;
- a dedicated test confirms the NEW X = C relationship holds as an
  output, reused verbatim from the Dn-only forms;
- a dedicated test confirms V is unconditionally clear on a memory
  destination;
- a dedicated test confirms a single fallible destination read AND a
  single fallible destination write each correctly leave the cpu (and,
  for the read, memory) completely unchanged on their own failure;
- a dedicated test confirms full isolation: no register and no
  memory location outside the destination width is ever touched;
- a dedicated test confirms the adjacent direction bit (ROXL vs.
  ROXR) and the adjacent type field (vs. ROL/ROR) never collide.

### Note: thirty-ninth consecutive Release, clean on first run

All 30 new tests passed on the first build/test run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_roxl`'s and
`test_cpu_roxr`'s own extended totals, all passing. Given a memory
word at `(A0)` holding `4` with X set beforehand and `ROXL.W (A0)`
executed, the memory location becomes `9` (the old X value of 1
becomes the new bit 0, since 4 = `0b0100`, `4 << 1 = 8`, `8 | 1 = 9`)
— demonstrating X genuinely consumed as an input, not merely ignored.
Given a memory word at `(A0)` holding `0x8001` and `ROXL.W (A0)`
executed with X clear, C and the NEW X are both set together from bit
15 (the bit rotated out) — the same X = C output relationship the
Shift family uses, but here combined with X's own role as an input.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_roxl` and
  `test_cpu_roxr` (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct reuse of R0275's own already-
  derived opcode sub-format, with fresh per-form templates written
  for the rotate-through-extend compute step and its dual
  input/output X-handling CCR formula, cross-checked against ROXL's/
  ROXR's own already-frozen Dn-only handlers, plus a proactive
  collision-check grep across both the source tree and the entire
  test tree)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run, zero pre-existing regression-test updates required, a
  representative sample of the generated handler source (AI, AL, both
  mnemonics) was read directly before wiring
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ROXL's/ROXR's own `.B`/`.L`, Dn-direct, An-direct, PC-relative, and
immediate-source memory forms. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. With the entire Shift/Rotate
memory-form family now closed, candidates: MULU/MULS/DIVU/DIVS,
ABCD/SBCD/NBCD, CMPM (structurally distinct from CMPA, its own fixed
predecrement-both-operands shape), ANDI/ORI/EORI `#imm,SR` (still
blocked pending real privilege-checking machinery), or — the
comprehensive status assessment's own single highest-significance
finding, unaddressed across nine consecutive addressing-mode-closure
Releases now — beginning general exception/interrupt architecture
(currently ≈2% complete).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0278_CPU_Shift_Rotate_Roxl_Roxr_Address/
    ├── R0278_CPU_Shift_Rotate_Roxl_Roxr_Address.md
    ├── specs/
    │   ├── roxl_roxr_address_semantics.md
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
