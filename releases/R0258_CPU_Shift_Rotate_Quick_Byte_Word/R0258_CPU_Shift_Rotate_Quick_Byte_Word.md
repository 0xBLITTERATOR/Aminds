# Release R0258
## CPU Shift/Rotate: ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR .B/.W #<data>,Dn (quick-count byte/word "second wave")

**Release ID:** R0258
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0258 extends the Shift/Rotate family's own quick-count form
(register-count byte/word deferred to a follow-up Release) to `.B`
and `.W` sizes, mirroring MOVE/ADD/SUB/CMP/AND/OR/EOR/ADDQ/SUBQ's own
established byte/word "second wave" pattern. All eight quick-count
mnemonics now support all three sizes. This is the nineteenth Release
executed under the CPU Architecture Release Optimization Protocol,
and the first following R0257's own completion of Bit Manipulation.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: sixteen more table
rows. Pure size-field substitution: the shift/rotate opcode word's own
`ss` field (bits 7-6) already encodes size (`00` byte, `01` word,
`10` long) in every `.L` MATCH constant already frozen at R0245-R0248
- substituting `00`/`01` for `10` gives each new MATCH directly
(`.B` = `.L` MATCH `- 0x80`, `.W` = `.L` MATCH `- 0x40`). `MASK =
0xF1F8` unchanged. Every one of the eight mnemonics' own CCR shape was
already individually derived and proven at `.L` quick-count - this
Release introduces no new CCR derivation for seven of the eight
mnemonics, only a width substitution (narrower masks, narrower shift
amounts, results merged back into the destination register's own
unaffected upper bits - the same "two-sided partial-width idiom"
already used identically at MOVE.B/W, ADD.B/W, SUB.B/W, ADDQ.B/W,
SUBQ.B/W).

**Genuine new edge case found and resolved: ASL.B's own width==data
boundary.** Quick-count's own maximum data value is 8 (field 0). For
`.L` (width 32) and `.W` (width 16), 8 is always comfortably below the
width - an ordinary case. For `.B` (width 8), data can equal 8, exactly
matching the width, for the first time in this family. ASL's own
V-flag formula - `top_bits_mask = mask << (width - (data + 1))` - hits
`width - (data + 1) = 8 - 9 = -1` at this exact point: an undefined
negative shift in C, not merely a wrong numeric answer. This was
caught by a standalone numerical pre-verification program (2304
cases: 8 mnemonics x 2 widths x count 1-8 x nine operand patterns x
both `X`-starting-states, cross-checked against an independent
bit-by-bit "long way" reference) BEFORE any handler code was written -
every other mnemonic/width/count/pattern combination matched the
reference exactly; only `ASL.B` at `data == 8` diverged. Confirmed
against Musashi's own `asl,8,s,.` reference handler: its own V-flag
line carries an explicit `&& shift < 8` guard absent from every other
size's own ASL handler (`,16,s,.`/`,32,s,.`), confirming this is a
real, size-specific hardware boundary Musashi's own authors already
had to special-case, not an implementation artifact of this codebase.
`handle_asl_b_dn` branches: `data < 8` uses the general formula
(unchanged in shape from `.L`/`.W`); `data == 8` sets overflow
whenever the ORIGINAL value is nonzero at all, matching Musashi's own
bypassed comparison exactly. Proven with a dedicated test using a
value (`0xFF`, all bits identical) that the ORDINARY "all-bits-equal
means no overflow" rule would incorrectly clear V for, positively
distinguishing the correct boundary-aware formula from the tempting
but wrong naive generalization.

**ROL.B's/ROR.B's own width==data boundary is a value no-op with C
freshly recomputed** (not a UB hazard like ASL's own, but still worth
stating explicitly): rotating an 8-bit value by its own full width (8)
returns every bit to its own original position - a VALUE no-op - but
`C` is NOT simply cleared; it is freshly recomputed from the ORIGINAL
bit that rotates through the carry position on the rotation's own
final single-bit step (bit 0 for ROL, bit 7 for ROR). This exactly
mirrors the REGISTER-count form's own R0251 finding at `count == 32`,
restated here for the quick-count form's own byte-width boundary.
Confirmed via the same numerical pre-verification (zero mismatches for
ROL/ROR at this boundary, since their own formulas involve no `+1`
term the way ASL's own does).

**ROXL.B's/ROXR.B's own width==data boundary is explicitly NOT a value
no-op**, unlike ROL/ROR: their own rotation period is `width + 1` (the
`width` data bits plus `X`), so `data == width` (8 for a byte) is only
8 of the 9 steps in a full period - the value genuinely changes.
Confirmed via the numerical pre-verification (ROXL/ROXR's own formulas
required no special-casing at all - their `+1`-free formula shape,
unlike ASL's own, generalizes cleanly to this boundary without hitting
undefined behavior) and proven with a dedicated test showing the
result differs from the original value.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all sixteen of this
Release's own new MATCH values. Found ZERO existing constants or
handlers in this range.

No new files - all eight `test_cpu_{asl,asr,lsl,lsr,rol,ror,roxl,roxr}
.c` files are EXTENDED IN PLACE (not forked), matching every prior
Shift/Rotate Release's own extension convention.

---

# 3. Engineering Goal

Extend the opcode dispatch table with sixteen handlers (8 mnemonics x
2 sizes) that shift or rotate a byte- or word-width slice of a data
register by a fixed 1-8 immediate count, preserving the register's own
unaffected upper bits.

---

# 4. Scope

### Included

- 16 new `AM_CPU_OPCODE_{ASL,ASR,LSL,LSR,ROL,ROR,ROXL,ROXR}_{B,W}_DN
  _MASK`/`MATCH` constant pairs
- 16 new private handlers
- 16 new table rows in `k_opcode_table`
- All eight `tests/machine/test_cpu_{asl,asr,lsl,lsr,rol,ror,roxl,
  roxr}.c` files extended in place - no new executables
- Host-Side Automated Validation: 143 new checks across 106 new tests
  (13 tests/mnemonic-size pair average, 16 pairs)

### Excluded

- The register-count form's own byte/word "second wave" - deferred to
  a follow-up Release, per the Protocol's own "batch the proven
  pattern, scope the next genuinely-new-territory question
  separately" discipline (register-count's own three-way branch shape
  at narrower widths has not yet been Gate-0-researched)
- Shift/Rotate's own Memory `<ea>` forms (any size, either count form)
- `.L` register-count is unaffected (already complete, R0249-R0252)
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0245-R0248 (frozen) - the quick-count form's own `.L` encoding and
individually-derived CCR shape for all eight mnemonics, reused
verbatim except for width substitution. R0251 (frozen) - ROL's/ROR's
own register-count `count == 32` finding, restated here at the
quick-count form's own byte-width boundary.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- A Gate 0 research subagent's own recommendation (launched after
  R0257's freeze), independently re-verified by direct bit-level
  decomposition of every derived MATCH constant against the `.L`
  form's own already-frozen values before any code was written
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `asl,8,s,.`/`asr,8,s,.`/`lsl,8,s,.`/`lsr,8,s,.`/
  `rol,8,s,.`/`ror,8,s,.`/`roxl,8,s,.`/`roxr,8,s,.` reference handlers,
  consulted directly to resolve the ASL.B width-boundary V-flag
  question specifically
- A standalone numerical pre-verification program (2304 cases),
  written and run before any handler code, then deleted per the
  project's own established discipline

---

# 7. Outputs

- 16 new table entries correctly decoding every quick-count `.B`/`.W`
  Shift/Rotate mnemonic
- All eight Shift/Rotate test files — extended, 143 new checks across
  106 new tests
- All other pre-R0258 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- The ASL.B width==data==8 boundary correctly resolved and positively
  tested, not merely avoided by scope-narrowing

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add 16 opcode constant pairs)

src/machine/
    am_cpu.c      (add 16 handlers, 16 table rows)

tests/machine/
    test_cpu_asl.c    (EXTENDED IN PLACE)
    test_cpu_asr.c    (EXTENDED IN PLACE)
    test_cpu_lsl.c    (EXTENDED IN PLACE)
    test_cpu_lsr.c    (EXTENDED IN PLACE)
    test_cpu_rol.c    (EXTENDED IN PLACE)
    test_cpu_ror.c    (EXTENDED IN PLACE)
    test_cpu_roxl.c   (EXTENDED IN PLACE)
    test_cpu_roxr.c   (EXTENDED IN PLACE)

CMakeLists.txt   (verify target COMMENT wording only - no new executables)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0258 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0258 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all new checks across all eight extended suites pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0258 test file OTHER than the eight
  Shift/Rotate files shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated ASL.B test positively distinguishes the correct
  width-boundary V-flag formula from the naive (and wrong)
  generalization, using an all-bits-identical operand;
- a dedicated ROL.B/ROR.B test confirms the width-boundary case is a
  VALUE no-op with C freshly recomputed, not cleared;
- a dedicated ROXL.B/ROXR.B test confirms the width-boundary case is
  explicitly NOT a value no-op, distinguishing it from ROL/ROR.

### Note: two of my own test-authoring arithmetic errors, caught by the harness on first run

Unlike every one of the eighteen prior Releases this segment
(R0240-R0257), this Release's own first build/test run surfaced two
genuine test-authoring bugs - both wrong hand-computed expected values
in my own test assertions (ASR.W's own misdecode test; ROXL.B's own
width-boundary test), not defects in the handler implementations
themselves (both handlers had already been numerically pre-verified
against the independent reference). Both were diagnosed and corrected
immediately from the failing `[FAIL]` output, and the suite passed
cleanly afterward. Recorded here plainly, matching the project's own
practice of stating what actually happened rather than only reporting
clean runs.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus all eight extended suites' own new
totals, all passing. Given `D0 = 0xFF` (a byte with every bit
identical), `ASL.B #8,D0` clears `D0`'s own low byte to `0x00` and
SETS `V` - even though the "all-bits-equal means V clear" rule that
holds for every OTHER quick-count value correctly does not apply at
this exact width==data==8 boundary, confirmed against Musashi's own
explicit guard for exactly this case.

---

# 11. Validation

- **Host-Side Automated Validation:** all eight extended Shift/Rotate
  suites (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a background research subagent's own
  recommendation independently re-verified via direct bit-level
  decomposition of every derived constant against the `.L` form's own
  frozen values; a standalone numerical pre-verification program
  written and run BEFORE any handler code, surfacing the ASL.B
  boundary; that boundary then independently confirmed against
  Musashi's own source; proactive collision search performed; found
  zero collisions)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — two
  test-authoring arithmetic errors surfaced and fixed on first run
  (see Section 9's own note)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Register-count's own byte/word "second wave". Shift/Rotate's own
Memory `<ea>` forms. `.L` register-count (already complete). Odd-
address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates include: the
register-count form's own byte/word "second wave" (now that the
quick-count form's own width boundaries are fully mapped, the
register-count form's own equivalent boundaries - e.g. whether its own
`count == width` special case, distinct from its already-known
`count == 0`/`count >= 32`-analog cases, needs similar re-derivation
at narrower widths - remain to be Gate-0-researched), MULU/MULS/DIVU/
DIVS, or the immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0258_CPU_Shift_Rotate_Quick_Byte_Word/
    ├── R0258_CPU_Shift_Rotate_Quick_Byte_Word.md
    ├── specs/
    │   ├── shift_rotate_quick_byte_word_semantics.md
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
