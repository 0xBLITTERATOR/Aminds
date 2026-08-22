# Release R0277
## CPU Shift/Rotate Address: ROL/ROR.W <ea>

**Release ID:** R0277
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0277 closes the memory-form gap for ROL and ROR the same way
R0275/R0276 closed it for ASL/ASR and LSL/LSR — all seven
data-alterable memory forms (14 handlers: 2 mnemonics × 7 forms,
word-only, fixed rotate count of 1). This is the thirty-eighth
Release executed under the CPU Architecture Release Optimization
Protocol, and the third Release in the Shift/Rotate family's own
memory-form sequence.

---

# 2. Architectural Rationale

Reuses R0275's own already-derived opcode sub-format directly:
`1110 0 tt d 11 mmm rrr`, with `tt=11` (Rotate) — the same two-bit
type value the register form's own R0247 comment already established
for ROL/ROR, now confirmed at the memory form's own bit position
(10-9). No new bit-level research was required.

**Templates generated fresh rather than transformed from ASL's/ASR's
or LSL's/LSR's own source**, because ROL's/ROR's own compute step is
a genuine rotate (wrapping the shifted-out bit back around), not a
shift — structurally distinct from both the arithmetic and logical
shift families. More significantly, ROL's/ROR's own CCR formula
differs from every prior memory-form Shift Release in a way no
transformation script could safely produce automatically: X is
DELIBERATELY LEFT ENTIRELY UNTOUCHED (not even cleared), unlike every
Shift instruction (ASL/ASR/LSL/LSR), which all set `X = C` together —
the same genuinely-new-relative-to-Shift finding ROL's/ROR's own
R0247 Dn-only Release first established. Generating fresh templates
kept this distinction explicit and directly traceable to R0247's own
already-proven formula, rather than risking an automated
transformation accidentally retaining a Shift-family X-handling line.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all fourteen of this
Release's own new MATCH values, AND the entire test tree. Found ZERO
existing constants or handlers in this range.

**Deliberately scoped to ROL/ROR alone**, mirroring R0247's own
Dn-form pairing precedent for these two mnemonics (shared `tt=11`
"rotate" type family). ROXL/ROXR's own memory forms remain their own
future Release — their own X-consumed-as-an-input mechanic has no
memory-form precedent yet in this codebase and deserves its own
careful re-derivation rather than a blind transformation from this
Release's own frozen source.

---

# 3. Engineering Goal

Extend the opcode dispatch table with fourteen handlers (2 mnemonics
× 7 forms) that read a 16-bit value from any legal ROL/ROR memory
destination, rotate it left/right by exactly 1, write the result back
to the same address, and set N/Z/C with V always clear and X left
entirely untouched — with PC advancement uniform across form.

---

# 4. Scope

### Included

- 14 new `AM_CPU_OPCODE_{ROL,ROR}_W_{AI,PI,PD,DI,IX,AW,AL}_MASK`/
  `MATCH` constant pairs
- 14 new private handlers
- 14 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_rol.c` and `test_cpu_ror.c` each extended
  in place — 14 new tests each (28 total)

### Excluded

- ROXL/ROXR's own memory `<ea>` forms — deferred to its own future
  Release
- ROL/ROR's own `.B`/`.L` memory forms — structurally nonexistent,
  the same reason ASL's/ASR's own R0275 excluded them
- ROL/ROR's own Dn-direct, An-direct, PC-relative, and immediate-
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
mechanism, reused verbatim. R0247 (frozen) — ROL's/ROR's own Dn-only
CCR formula (X deliberately untouched), reused verbatim.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Direct inspection of ASL's/ASR's own frozen R0275 addressing-mode
  handlers as the structural basis for this Release's own per-form
  templates (addressing computation and read-modify-write shape
  reused; compute step and CCR formula freshly written from ROL's/
  ROR's own already-frozen Dn-only handlers)
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- 14 new table entries correctly decoding `ROL.W <ea>` and
  `ROR.W <ea>` across all seven legal data-alterable destination forms
- `tests/machine/test_cpu_rol.c` and `test_cpu_ror.c` — 14 new tests
  each, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 14 opcode constant pairs)

src/machine/
    am_cpu.c        (add 14 handlers, 14 table rows)

tests/machine/
    test_cpu_rol.c    (14 new tests, EXTENDED IN PLACE)
    test_cpu_ror.c    (14 new tests, EXTENDED IN PLACE)

CMakeLists.txt   (verify target COMMENT/echo wording updated only)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0277 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0277 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 28 new tests (14 per file) pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to `test_cpu_rol.c` and
  `test_cpu_ror.c` among test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms X is genuinely left untouched (not merely
  cleared) even when C is freshly set, reused verbatim from the
  Dn-only forms;
- a dedicated test confirms V is unconditionally clear on a memory
  destination;
- a dedicated test confirms a single fallible destination read AND a
  single fallible destination write each correctly leave the cpu (and,
  for the read, memory) completely unchanged on their own failure;
- a dedicated test confirms full isolation: no register and no
  memory location outside the destination width is ever touched;
- a dedicated test confirms the adjacent direction bit (ROL vs. ROR)
  and the adjacent type field (vs. ASL/ASR) never collide.

### Note: thirty-eighth consecutive Release, clean on first run

All 28 new tests passed on the first build/test run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_rol`'s and
`test_cpu_ror`'s own extended totals, all passing. Given a memory
word at `(A0)` holding `0x8001` and `ROL.W (A0)` executed, the memory
location becomes `0x0003` (bit 15 wraps around to bit 0), C is set,
and X is left completely untouched regardless of X's own starting
value. Given that same memory location holding `0x0003` and
`ROR.W (A0)` executed instead, the location becomes `0x8001`
(bit 0 wraps around to bit 15).

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_rol` and `test_cpu_ror`
  (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct reuse of R0275's own already-
  derived opcode sub-format, with fresh per-form templates written
  for the rotate compute step and the X-untouched CCR formula, cross-
  checked against ROL's/ROR's own already-frozen Dn-only handlers,
  plus a proactive collision-check grep across both the source tree
  and the entire test tree)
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

ROXL/ROXR's own memory `<ea>` forms. ROL's/ROR's own `.B`/`.L`,
Dn-direct, An-direct, PC-relative, and immediate-source memory forms.
Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates: **ROXL/ROXR's own
memory `<ea>` forms** (the natural next step — closes the entire
eight-mnemonic Shift/Rotate memory-form effort, but deserves its own
careful re-derivation since the X-consumed-as-an-input rotate-
through-extend mechanic has no memory-form precedent yet), MULU/MULS/
DIVU/DIVS, ABCD/SBCD/NBCD, CMPM, ANDI/ORI/EORI `#imm,SR` (still
blocked pending real privilege-checking machinery), or — the
comprehensive status assessment's own single highest-significance
finding, still unaddressed — beginning general exception/interrupt
architecture (currently ≈2% complete).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0277_CPU_Shift_Rotate_Rol_Ror_Address/
    ├── R0277_CPU_Shift_Rotate_Rol_Ror_Address.md
    ├── specs/
    │   ├── rol_ror_address_semantics.md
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
