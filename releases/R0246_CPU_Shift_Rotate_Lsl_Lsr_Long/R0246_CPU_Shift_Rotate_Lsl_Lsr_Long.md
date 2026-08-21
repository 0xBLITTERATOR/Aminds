# Release R0246
## CPU Shift/Rotate: LSL.L/LSR.L #<data>,Dn (quick-immediate count)

**Release ID:** R0246
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0246 decodes and executes `LSL`/`LSR #<data>,Dn` — the natural
companion to ASL/ASR (R0245), reusing the exact same table shape and
quick-immediate-count, Dn-destination, `.L`-size-only scope. This is
the seventh Release executed under the CPU Architecture Release
Optimization Protocol.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
LSL/LSR occupy the exact same opcode shape ASL/ASR do, differing only
in the `tt` field (`01` = Logical Shift instead of `00` = Arithmetic
Shift). Every fact was re-derived directly from Musashi's own
`lsl,32,s`/`lsr,32,s` reference handlers, not assumed to mirror
ASL/ASR merely because the table shape is identical:

- **LSL's own CCR is identical to ASL's own R0245 formula in every
  respect except `V`, which is ALWAYS CLEAR** — re-confirmed via
  direct inspection of Musashi's own `lsl,32,s` handler
  (`FLAG_V = VFLAG_CLEAR`, no top-bits-uniform check at all).
- **LSR's own result is a plain UNSIGNED right shift with ZERO fill**
  (not sign-extended, unlike ASR) — for any quick count 1-8, the
  zero-filled result's own bit 31 is always 0, so `set_nz_flags` is
  safely reusable unchanged even though Musashi's own handler writes a
  literal `FLAG_N = NFLAG_CLEAR` (re-confirmed by direct reasoning,
  not merely assumed to be equivalent).
- **`V` is ALWAYS CLEAR for LSR too**, matching ASR's own R0245
  finding.

**Applying R0245's own lesson proactively**: the MATCH constants were
correctly derived as the field=0 base from the start this time (not
the field=1 cross-check value), avoiding a repeat of R0245's own
Gate-4 bug. Zero test-authoring bugs resulted.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for this Release's own two new
opcode values. Found ZERO existing constants or handlers in this
range.

`tests/machine/test_cpu_lsl.c` and `test_cpu_lsr.c` are **new files**,
matching the "new mnemonic, new file" precedent.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that logically
shift a 32-bit Dn register by a quick immediate count (1-8), computing
full N/Z/C/X per Musashi's own re-derived formulas with V always
clear, and no Memory access at all.

---

# 4. Scope

### Included

- Two new `AM_CPU_OPCODE_{LSL,LSR}_L_DN_MASK`/`MATCH` constant pairs
- Two new private handlers: `handle_lsl_l_dn`, `handle_lsr_l_dn`
- Two new table rows in `k_opcode_table`
- Two new files, two new executables (CMakeLists.txt)
- Host-Side Automated Validation: 39 checks across 21 tests (10 LSL,
  11 LSR)

### Excluded

- `.B`/`.W` sizes — deferred to a future "second wave" Release
- The register-count form — deferred
- ROXL/ROXR, ROL/ROR — every other Shift/Rotate type, entirely
  unscoped
- Every Memory `<ea>` destination form — entirely unscoped
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0245 (frozen) — ASL/ASR's own establishment; the "quick count is
never literally 0" reasoning and the general table shape are reused
unchanged, though every CCR formula was independently re-derived from
Musashi's own reference handlers.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0245's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `lsl,32,s`/`lsr,32,s` reference handlers, consulted
  directly for the CCR formulas rather than assumed to mirror ASL/ASR
- Francesco's own CPU Architecture Release Optimization Protocol
  (2026-08-21), consulted directly to determine this Release's own
  scope

---

# 7. Outputs

- Two new table entries correctly decoding `LSL.L`/`LSR.L
  #<data>,Dn`
- `tests/machine/test_cpu_lsl.c` — new file, 19 checks across 10 tests
- `tests/machine/test_cpu_lsr.c` — new file, 20 checks across 11 tests
- All other pre-R0246 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add 2 opcode constant pairs)

src/machine/
    am_cpu.c      (add 2 handlers, 2 table rows)

tests/machine/
    test_cpu_lsl.c   (NEW FILE)
    test_cpu_lsr.c   (NEW FILE)

CMakeLists.txt   (2 new executables, verify target wiring)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0246 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0246 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in the two new suites (19/20) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0246 test file shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms V is ALWAYS CLEAR for LSL even when given
  the EXACT operand that sets V for ASL (`D0 = 0x80000000`) — proving
  the difference, not just the absence of a positive test;
- a dedicated test confirms LSR zero-fills from the top even for a
  negative original value, contrasted directly against ASR's own
  sign-extension behavior;
- dedicated non-collision regressions confirm LSL's own and LSR's own
  real opcodes each decode through their own handler, and that ASL's/
  ASR's own real opcodes (differing only in the `tt` field) still
  decode through THEIR OWN handlers too, not misrouted into LSL's/
  LSR's own always-clear-V logic.

### Note: zero test-authoring bugs, applying R0245's own lesson proactively

The MATCH-constant bug R0245 caught reactively was avoided here by
deriving both constants correctly as their own field=0 base from the
start. All checks passed on the first build/test run for both files.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both new suites' own totals, all
passing. Given `D0 = 0x80000000`, `LSL.L #1,D0` produces `D0 = 0`,
setting Z and C, but leaving V CLEAR — the same operand that set V for
ASL.L at R0245 does NOT set V for LSL.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_lsl`, `test_cpu_lsr`
  (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (proactive collision search performed
  before any code was written; found zero collisions; Musashi's own
  reference handlers consulted directly; scope determined per the
  Release Optimization Protocol — natural companion to R0245, same
  table shape reused)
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

`.B`/`.W` sizes. The register-count form. ROXL/ROXR, ROL/ROR. Every
Memory `<ea>` destination form. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time — candidates include ROL/ROR
(Rotate, no X involvement at all), ROXL/ROXR (Rotate through X, the
most complex of the four types), the byte/word "second wave" for
ASL/ASR/LSL/LSR, MULU/MULS/DIVU/DIVS, or the immediate-to-`<ea>`
forms.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0246_CPU_Shift_Rotate_Lsl_Lsr_Long/
    ├── R0246_CPU_Shift_Rotate_Lsl_Lsr_Long.md
    ├── specs/
    │   ├── lsl_lsr_semantics.md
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
