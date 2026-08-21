# Release R0259
## CPU Shift/Rotate: ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR .B/.W Dx,Dy (register-count byte/word "second wave")

**Release ID:** R0259
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0259 extends the Shift/Rotate family's own register-count form
(count sourced from a Dn register's own low 6 bits, range 0-63) to
`.B` and `.W` sizes, mirroring R0258's own quick-count byte/word
batch and completing the Dn-destination Shift/Rotate encoding grid in
its entirety: 8 mnemonics × 2 count forms × 3 sizes, all now present
and validated (Memory `<ea>` destination forms remain out of scope,
see Section 4). This is the twentieth Release executed under the CPU
Architecture Release Optimization Protocol, and the first following a
comprehensive read-only status assessment of the whole CPU
implementation.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: sixteen more table
rows. Encoding: `MATCH = <quick-count .B/.W MATCH, R0258> | 0x0020`
(bit 5, the register-count flag) — the same bit-5 substitution R0249
already established converting `.L` quick-count into `.L`
register-count, applied here to R0258's own `.B`/`.W` quick-count
MATCH values instead. `MASK = 0xF1F8` unchanged. Bit 5 sits inside
`MASK`, so quick-count and register-count rows can never collide by
construction. The count is masked from the SAME 6-bit field (`Dx &
0x3F`, range 0-63) at every size — re-confirmed directly from
Musashi's own `asr,8,r,.`/`lsr,8,r,.`/`ror,8,r,.`/`roxr,8,r,.`
handlers (all read `DX & 0x3f` verbatim, identical to their own
`,32,r,.` siblings), not narrowed to a smaller field just because the
destination is narrower.

**Genuinely new territory, addressed via numerical pre-verification
BEFORE any handler code was written.** Register-count's own range
(0-63) is far wider than quick-count's own (1-8), so `.B`'s width (8)
and `.W`'s width (16) are reached and exceeded many times over within
that range — unlike quick-count's own R0258 finding, where `data ==
width` was a single narrow boundary point for `.B` alone. A standalone
C program (5472 cases: 8 mnemonics × 2 widths × nineteen
representative count values spanning every mnemonic's own critical
thresholds — 0, 1, 2, 6, 7, 8, 9, 14, 15, 16, 17, 24, 31, 32, 33, 40,
48, 56, 63 — × nine operand patterns × both `X`-starting-states)
cross-checked each mnemonic's own already-established `.L`
three-way-branch shape (R0249-R0252) against an independent
bit-by-bit reference at the narrower widths, confirming zero
mismatches on the first run:

- **ASL/LSL/LSR**: `count < width` uses the general formula;
  `count >= width` collapses to 0, with `C`/`X` gated on `count ==
  width` EXACTLY (a single bit of the original value) and cleared
  unconditionally for any `count > width` — the SAME asymmetry
  already established at `.L` (R0249/R0250), now trivially reachable
  within register-count's own 0-63 range at the narrow widths (unlike
  quick-count, whose own 1-8 field never came close to `.B`'s width
  except at the single boundary point 8 itself).
- **ASR**: `count < width` uses the general sign-extending formula;
  `count >= width` collapses to all-1s (negative) or all-0s
  (non-negative), with `C`/`X` gated UNCONDITIONALLY on the original
  sign alone — NOT on the exact count — the genuine asymmetry from
  ASL/LSL/LSR already established at `.L` (R0249), directly
  reconfirmed unchanged at `.B`/`.W` via Musashi's own `asr,8,r,.`
  handler (its own `count >= width` branch checks only
  `GET_MSB_8(src)`, never the exact shift value).
- **ROL/ROR**: NO collapse branch — the shift reduces PERIODICALLY via
  `orig_shift & (width - 1)` (`& 0x07` for `.B`, `& 0x0F` for `.W`,
  generalizing the `.L` form's own `& 0x1F`), confirmed via Musashi's
  own `ror,8,r,.` (`shift = orig_shift & 7`). When the reduced
  `effective_shift` is itself 0 — reachable at MULTIPLE `orig_shift`
  values within the 6-bit range for narrower widths (e.g. 8, 16, 24,
  32, 40, 48, 56 for `.B` — seven distinct values, vs. `.L`'s own
  single such value, 32) — the destination is a VALUE no-op but `C` is
  FRESHLY RECOMPUTED from a fixed bit of the original value (bit 0 for
  ROL, bit `width-1` for ROR), restating R0251's own `orig_shift == 32`
  finding at every one of these narrower-width repeats.
- **ROXL/ROXR**: `effective_shift = orig_shift % (width + 1)` (`% 9`
  for `.B`, `% 17` for `.W`, generalizing the `.L` form's own `% 33`),
  confirmed via Musashi's own `roxr,8,r,.`/`roxr,16,r,.` (`shift =
  orig_shift % 9` / `% 17`). `C` mirrors `X`'s own current value
  whenever `effective_shift == 0` (reachable at MULTIPLE distinct
  `orig_shift` values, same multiplicity pattern as ROL/ROR but with a
  different period), never freshly recomputed from a rotated bit —
  unchanged from the `.L` form's own established convention, and
  distinct from ROL's/ROR's own "freshly recomputed" behavior at their
  own equivalent no-op case.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all sixteen of this
Release's own new MATCH values. Found ZERO existing constants or
handlers in this range.

No new files — all eight `test_cpu_{asl,asr,lsl,lsr,rol,ror,roxl,
roxr}.c` files are EXTENDED IN PLACE (not forked), matching every
prior Shift/Rotate Release's own extension convention.

---

# 3. Engineering Goal

Extend the opcode dispatch table with sixteen handlers (8 mnemonics ×
2 sizes) that shift or rotate a byte- or word-width slice of a data
register by a count sourced from another Dn register's own low 6
bits, preserving the destination register's own unaffected upper
bits.

---

# 4. Scope

### Included

- 16 new `AM_CPU_OPCODE_{ASL,ASR,LSL,LSR,ROL,ROR,ROXL,ROXR}_{B,W}_DN_R
  _MASK`/`MATCH` constant pairs
- 16 new private handlers
- 16 new table rows in `k_opcode_table`
- All eight `tests/machine/test_cpu_{asl,asr,lsl,lsr,rol,ror,roxl,
  roxr}.c` files extended in place — no new executables
- Host-Side Automated Validation: 286 new checks across 121 new tests

### Excluded

- Shift/Rotate's own Memory `<ea>` forms (any size, either count
  form) — not yet scoped
- `.L` register-count is unaffected (already complete, R0249-R0252);
  `.B`/`.W` quick-count is unaffected (already complete, R0258)
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0249-R0252 (frozen) — the register-count form's own `.L` three-way-
branch shape for all eight mnemonics, individually re-derived and
confirmed to generalize (not assumed) at the narrower widths. R0258
(frozen) — the quick-count form's own `.B`/`.W` MATCH values, reused
as the base for this Release's own bit-5 substitution.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- A Gate 0 research subagent's own recommendation (launched after
  R0258's freeze), independently re-verified by direct bit-level
  decomposition of every derived MATCH constant against the `.B`/`.W`
  quick-count form's own frozen values before any code was written
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `asr,8,r,.`/`lsr,8,r,.`/`ror,8,r,.`/`roxr,8,r,.` (and
  their own `,16,r,.` siblings) reference handlers, consulted directly
  to confirm the count-mask width, the ASL/LSL/LSR-vs-ASR collapse
  asymmetry, and the ROL/ROR and ROXL/ROXR periodic-reduction divisors
  at each new width
- A standalone numerical pre-verification program (5472 cases),
  written and run before any handler code, then deleted per the
  project's own established discipline

---

# 7. Outputs

- 16 new table entries correctly decoding every register-count `.B`/
  `.W` Shift/Rotate mnemonic
- All eight Shift/Rotate test files — extended, 286 new checks across
  121 new tests
- All other pre-R0259 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- **The Dn-destination Shift/Rotate encoding grid (8 mnemonics × 2
  count forms × 3 sizes) is now complete in its entirety**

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
`src/machine/am_memory.c`, and every other pre-R0259 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0259 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all new checks across all eight extended suites pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0259 test file OTHER than the eight
  Shift/Rotate files shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per mnemonic confirms its own width-boundary
  behavior at the narrower size, distinguishing ASL/LSL/LSR's own
  count==width-gated collapse, ASR's own unconditional-on-sign
  collapse, and ROL/ROR's/ROXL's/ROXR's own periodic reduction
  reaching a zero-equivalent case at multiple distinct `orig_shift`
  values;
- a dedicated test per mnemonic confirms the register-count form's
  own count is masked from the same 6-bit field (`& 0x3F`) at the
  narrower widths, unnarrowed relative to the `.L` form.

### Note: twentieth consecutive Release with zero test-authoring bugs

All 286 new checks passed on the first build/test run across all
eight extended files — unlike R0258's own two arithmetic slips (both
in hand-computed expected values, not handler defects), this
Release's own test batteries were written directly from the same
numerically pre-verified formulas already confirmed correct, and
every expected value was either directly lifted from or cross-checked
against that same verification program's own passing output before
being written into a test assertion.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus all eight extended suites' own new
totals, all passing. Given `D1 = 40` and `D0 = 0x87` (bit 0 set),
`ROL.B D1,D0` leaves `D0` completely unchanged (since `40 & 7 == 0`,
a value no-op) but sets `C` from `D0`'s own original bit 0 (1) — a
SECOND, entirely distinct register value (`D1 = 8` would give the
identical outcome) from the one the `.L` form's own R0251 Release
could ever produce, since `.L`'s own periodic reduction (`& 0x1F`)
only reaches its own zero-equivalent case at `orig_shift == 32`
within the same 0-63 range.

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
  decomposition of every derived constant against the `.B`/`.W`
  quick-count form's own frozen values; a standalone numerical
  pre-verification program written and run BEFORE any handler code,
  confirming all eight mnemonics' own width-boundary behavior at the
  narrower sizes against an independent reference; each mnemonic's
  own resulting formula then independently cross-checked against
  Musashi's own `,8,r,.`/`,16,r,.` reference handlers; proactive
  collision search performed; found zero collisions)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — zero
  test-authoring bugs, first clean run for all eight files
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Shift/Rotate's own Memory `<ea>` forms. `.L` register-count and
`.B`/`.W` quick-count (both already complete). Odd-address checking.
No change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. **With this freeze, the entire
Dn-destination Shift/Rotate encoding grid (8 mnemonics × 2 count
forms × 3 sizes) is complete.** Candidates flagged by this session's
own comprehensive status assessment (a read-only baseline review
against the full MC68000 specification, conducted immediately prior
to this Release) include: TST and MOVEA (among the highest-frequency
real-world 68000 opcodes, both currently entirely absent), the
immediate-to-`<ea>` family (ADDI/SUBI/CMPI/ANDI/ORI/EORI, plus
ANDI/ORI/EORI to CCR/SR), address-register arithmetic (ADDA/SUBA/
CMPA), CLR's/NOT's own memory-operand forms (currently Dn-only despite
reading as "done"), MULU/MULS/DIVU/DIVS, or — the assessment's own
single highest-significance finding — beginning general exception/
interrupt architecture (currently ~2% complete, the least-built area
of the entire CPU by a wide margin, and the Manifest's own explicitly
named accuracy requirement, Sec 20.2).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0259_CPU_Shift_Rotate_Register_Byte_Word/
    ├── R0259_CPU_Shift_Rotate_Register_Byte_Word.md
    ├── specs/
    │   ├── shift_rotate_register_byte_word_semantics.md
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
