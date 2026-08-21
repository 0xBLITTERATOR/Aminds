# Release R0276
## CPU Shift/Rotate Address: LSL/LSR.W <ea>

**Release ID:** R0276
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0276 closes the memory-form gap for LSL and LSR the same way R0275
closed it for ASL/ASR — all seven data-alterable memory forms
(14 handlers: 2 mnemonics × 7 forms, word-only, fixed shift count of
1). This is the thirty-seventh Release executed under the CPU
Architecture Release Optimization Protocol, and the second Release in
the Shift/Rotate family's own memory-form sequence.

---

# 2. Architectural Rationale

Unlike R0275 (which required a dedicated Gate 0 research pass to
derive a genuinely new opcode sub-format), this Release reuses that
already-derived encoding directly: `1110 0 tt d 11 mmm rrr`, with
`tt=01` (Logical Shift) instead of `00` (Arithmetic Shift) — the same
two-bit type value the register form's own R0246 comment already
established for LSL/LSR, now confirmed at the memory form's own bit
position (10-9).

**Handlers derived by transforming ASL's/ASR's own frozen R0275
source**, the same discipline SUBI/ANDI/ORI/EORI's own memory forms
(R0270-R0273) each applied relative to ADDI's own R0269 precedent.
The shift computation is IDENTICAL between ASL and LSL (both compute
`(value << 1) & 0xFFFF`) and between ASR and LSR (both start from
`value >> 1`, differing only in ASR's own sign-extension step) — only
the V-flag formula differs: LSL/LSR always clear V (re-confirmed from
LSL's/LSR's own Dn-only R0246 formula, not assumed to mirror ASL's
own computed top-bits check), and LSR zero-fills instead of ASR's
sign-extension. The transformation script asserted the complete
absence of leftover `handle_asl_`/`handle_asr_`, `is_overflow`,
`top_bits`, and `is_negative` tokens across its own output before any
line was spliced into `am_cpu.c`.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all fourteen of this
Release's own new MATCH values, AND the entire test tree. Found ZERO
existing constants or handlers in this range.

**Deliberately scoped to LSL/LSR alone**, mirroring R0246's own
Dn-form pairing precedent for these two mnemonics (shared `tt=01`
"logical" type family). ROL/ROR and ROXL/ROXR's own memory forms
remain each their own future Release.

---

# 3. Engineering Goal

Extend the opcode dispatch table with fourteen handlers (2 mnemonics
× 7 forms) that read a 16-bit value from any legal LSL/LSR memory
destination, shift it left/right by exactly 1, write the result back
to the same address, and set N/Z/C with X mirroring C and V always
clear — with PC advancement uniform across form.

---

# 4. Scope

### Included

- 14 new `AM_CPU_OPCODE_{LSL,LSR}_W_{AI,PI,PD,DI,IX,AW,AL}_MASK`/
  `MATCH` constant pairs
- 14 new private handlers
- 14 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_lsl.c` and `test_cpu_lsr.c` each extended
  in place — 13/14 new tests each (27 total)

### Excluded

- ROL/ROR, ROXL/ROXR's own memory `<ea>` forms — each deferred to
  its own future Release
- LSL/LSR's own `.B`/`.L` memory forms — structurally nonexistent,
  the same reason ASL's/ASR's own R0275 excluded them
- LSL/LSR's own Dn-direct, An-direct, PC-relative, and immediate-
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

R0275 (frozen) — ASL's/ASR's own memory-form source, the direct basis
for this Release's own scripted transformation. R0246 (frozen) —
LSL's/LSR's own Dn-only CCR formula, reused verbatim for the
V-always-clear finding. R0261/R0267/R0059-R0122 (frozen) — the offset
ladder, extension-word ordering, and read-modify-write idiom, each
reused unchanged via R0275's own derivation.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Direct inspection of ASL's/ASR's own frozen R0275 source as the
  mechanical basis for this Release's own LSL/LSR-equivalent
  derivation, cross-checked against LSL's/LSR's own already-frozen
  Dn-only handlers for the correct V-always-clear CCR formula
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- 14 new table entries correctly decoding `LSL.W <ea>` and
  `LSR.W <ea>` across all seven legal data-alterable destination forms
- `tests/machine/test_cpu_lsl.c` and `test_cpu_lsr.c` — 13/14 new
  tests each, all passing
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
    test_cpu_lsl.c    (13 new tests, EXTENDED IN PLACE)
    test_cpu_lsr.c    (14 new tests, EXTENDED IN PLACE)

CMakeLists.txt   (verify target COMMENT/echo wording updated only)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0276 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0276 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all new tests (13 in `test_cpu_lsl`, 14 in `test_cpu_lsr`) pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to `test_cpu_lsl.c` and
  `test_cpu_lsr.c` among test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms V is unconditionally clear on a memory
  destination even when the sign changes during the shift (LSL), and
  that LSR zero-fills rather than sign-extending, both reused
  verbatim from the Dn-only forms;
- a dedicated test confirms a single fallible destination read AND a
  single fallible destination write each correctly leave the cpu (and,
  for the read, memory) completely unchanged on their own failure;
- a dedicated test confirms full isolation: no register and no
  memory location outside the destination width is ever touched;
- a dedicated test confirms the adjacent direction bit (LSL vs. LSR)
  and the adjacent type field (vs. ASL/ASR) never collide.

### Note: thirty-seventh consecutive Release, clean on first run

All new tests passed on the first build/test run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_lsl`'s and
`test_cpu_lsr`'s own extended totals, all passing. Given a memory
word at `(A0)` holding `0x8000` and `LSL.W (A0)` executed, the memory
location becomes `0`, V remains clear even though the sign changed —
unlike ASL, which would set V here. Given that same memory location
holding `0x8000` and `LSR.W (A0)` executed instead, the location
becomes `0x4000` (zero-filled, not sign-extended) and N is clear.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_lsl` and `test_cpu_lsr`
  (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct derivation from ASL's/ASR's own
  frozen memory-form source (R0275), mechanically transformed to
  LSL's/LSR's own logical-shift shape — dropping ASL's own computed
  V formula and ASR's own sign-extension — cross-checked against
  LSL's/LSR's own Dn-only handlers for the correct simplified CCR
  formula, plus a proactive collision-check grep across both the
  source tree and the entire test tree)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run, zero pre-existing regression-test updates required, a
  representative sample of the transformed handler source (AI, DI,
  both mnemonics) was read directly before wiring
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ROL/ROR, ROXL/ROXR's own memory `<ea>` forms. LSL's/LSR's own
`.B`/`.L`, Dn-direct, An-direct, PC-relative, and immediate-source
memory forms. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates: **ROL/ROR's own
memory `<ea>` forms** (the natural next step — X untouched, only C
newly set, transformable from this Release's own frozen source),
ROXL/ROXR's own memory forms (X consumed as an input to the rotate —
the most structurally distinct of the remaining pairs, deserving its
own careful re-derivation), MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD,
CMPM, ANDI/ORI/EORI `#imm,SR` (still blocked pending real privilege-
checking machinery), or — the comprehensive status assessment's own
single highest-significance finding, still unaddressed — beginning
general exception/interrupt architecture (currently ≈2% complete).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0276_CPU_Shift_Rotate_Lsl_Lsr_Address/
    ├── R0276_CPU_Shift_Rotate_Lsl_Lsr_Address.md
    ├── specs/
    │   ├── lsl_lsr_address_semantics.md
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
