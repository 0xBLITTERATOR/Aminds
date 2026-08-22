# Release R0312
## CPU Address Error, data-access alignment — ADD/SUB slice

**Release ID:** R0312
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0312 continues the data-access Address Error rollout campaign R0311/
ADR-0011 began, converting ADD's and SUB's own entire memory-form
family (64 handlers, 92 call sites) to the wrapper mechanism proven
on MOVE's own plain AI forms. This is the seventy-third Release
executed under the CPU Release Optimization Protocol, and the first
to apply the Concurrent Release Protocol's new Gate Model Policy
addendum (Sonnet throughout, per rule 11 - this Release reuses an
established pattern and introduces no new architecture or CPU state).

---

# 2. Architectural Rationale

**No new mechanism - the wrapper generalizes as designed**: ADR-0011
already established the `data_read16`/`data_read32`/`data_write16`/
`data_write32` wrapper functions and the uniform three-line handler-
conversion pattern. R0312 applies that pattern, unchanged, to 92 more
call sites. No new ADR is needed - the same reasoning this project has
applied at every "reuse an already-proven mechanism on more forms"
Release (MULU/MULS's own R0302->R0303, DIVU/DIVS's own R0304->R0305,
MOVEM.L's own R0308).

**A scripted, mechanical conversion, verified by construction and by
build**: rather than hand-edit 64 functions individually, a Python
script (`convert_wrapper.py`, kept in the session scratchpad, not
committed to the repository) performed the transform: it locates each
`status = am_memory_read{16,32}/write{16,32}(memory, ADDR, ...); if
(status != AM_OK) { return status; ... }` block, EXCLUDES any block
whose address argument begins with `cpu->pc` (extension-word reads,
always even), and replaces every remaining block with the wrapper
call plus a `if (trapped) { return AM_OK; }` follow-up, inserting a
new `int trapped;` local declaration once per touched function. The
script was first proven correct on a scratch copy of the file (ADD
family only), diffed by hand against several representative handlers
- including a Displacement (DI) form and a PC-relative (PCDI) form,
specifically chosen to confirm the extension-word/computed-address
distinction is honored - before being applied to the real file for
both ADD and SUB.

**Proving the mechanism beyond plain Address Register Indirect**:
R0311's own slice covered only the simplest addressing mode (plain
AI). R0312 additionally proves the wrapper correctly handles
Displacement (DI) and PC-relative Displacement (PCDI) forms, where an
extension word is read first (always at `cpu->pc + 2`, guaranteed
even, correctly UNwrapped) and the actual operand is read second at a
COMPUTED address (`base + displacement`, which CAN be odd, correctly
WRAPPED) - two reads in the same handler, requiring different
treatment, both handled correctly by the exclusion rule.

**Zero regressions**: matching R0311's own result (and unlike R0310's
own two), the full `verify` target run immediately after the scripted
conversion - before any new test was written - found no pre-existing
test relying on odd-address tolerance for any of the 92 converted
call sites.

---

# 3. Engineering Goal

Extend the proven wrapper mechanism to ADD's and SUB's own entire
memory-form family, and specifically confirm it generalizes correctly
to addressing modes involving an extension-word read ahead of the
actual (possibly odd) computed operand address.

---

# 4. Scope

### Included

- Conversion of 64 handlers (32 ADD + 32 SUB, word and long sizes,
  all EA-mode forms with a memory-side operand) via the scripted
  mechanical transform
- New test file `tests/machine/test_cpu_address_error_add_sub.c` (21
  checks across 7 test functions), covering both mnemonics, both
  directions, the DI and PCDI extension-word/computed-address
  distinction, and even-address non-interference

### Excluded

- Byte-sized ADD.B/SUB.B forms - no alignment constraint exists for
  them, unaffected by this Release
- Every OTHER remaining word/long data-access call site in the
  codebase (roughly 1068 after this Release) - a disclosed, tracked,
  mechanical rollout campaign continuing in future Releases
- Stack-operation alignment, a persistent instruction-register field,
  Privilege Violation, Interrupts/autovectoring - unchanged from
  R0311's own Exclusions
- Any change to `include/aminds/am_cpu.h`, `am_memory.h`/`.c`,
  `am_machine.c`/`.h`, `am_status.h` - zero diff, verified
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

`data_read16`/`data_read32`/`data_write16`/`data_write32` and
`am_cpu_raise_address_error` (R0311/R0310, reused verbatim, zero
changes).

---

# 6. Inputs

- ADR-0011's own Future Implications section, naming the rollout
  campaign explicitly
- The existing `handle_add_*`/`handle_sub_*` handler implementations
  (R0013/R0059-R0068 and their SUB equivalents), consulted directly to
  confirm the address-argument shape at each call site before writing
  the conversion script

---

# 7. Outputs

- 64 ADD/SUB handlers correctly trap Address Error on an odd computed
  operand address, before any Memory byte is touched (read direction)
  or written (read-modify-write direction)
- `tests/machine/test_cpu_address_error_add_sub.c` - 21 checks, all
  passing
- Zero regressions in the pre-existing suite
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
src/machine/
    am_cpu.c        (64 handlers converted to the wrapper pattern;
                     zero new functions - data_read16/32/write16/32
                     and am_cpu_raise_address_error are reused
                     verbatim from R0311/R0310)

tests/machine/
    test_cpu_address_error_add_sub.c   (NEW FILE, 21 checks)

CMakeLists.txt   (new test_cpu_address_error_add_sub executable +
                  verify target wiring)
```

`include/aminds/am_cpu.h`, `src/machine/am_machine.c`,
`include/aminds/am_machine.h`, `include/aminds/am_status.h`,
`include/aminds/am_memory.h` / `src/machine/am_memory.c`, and every
other pre-R0312 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0312 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 21 new checks pass;
- all other prior test suites continue to pass unchanged, with zero
  corrections needed;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `include/aminds/am_cpu.h`, `src/machine/am_machine.c`,
  `include/aminds/am_machine.h`, `include/aminds/am_status.h`,
  `include/aminds/am_memory.h` / `src/machine/am_memory.c` is empty;
- a dedicated test confirms ADD's own read-direction handler traps on
  an odd source address, leaving the destination register unchanged;
- a dedicated test confirms ADD's own write-direction (read-modify-
  write) handler traps before any Memory byte is written;
- a dedicated test confirms the same two properties for SUB;
- a dedicated test confirms a Displacement-form (DI) handler correctly
  reads its own extension word at the guaranteed-even `pc+2` while
  trapping on the separately computed, possibly-odd operand address;
- a dedicated test confirms the same for a PC-relative (PCDI) form;
- a dedicated test confirms even addresses are completely unaffected.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_address_error_add_sub`'s
own 21 checks, all passing. Given `cpu->a[0] = 0x100` (even) and a
displacement of `+3` for `ADD.W (3,A0),D1`: the extension word read at
`pc+2` succeeds normally, the computed operand address `0x103` (odd)
then traps, with the pushed frame's own fault address field reading
`0x103` - not the extension word's own even address.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_address_error_add_sub`
  (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable - see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 - Release Planning (a full inventory of remaining data-access
  call sites was performed first, via a dedicated research pass across
  the entire `am_cpu.c` file, before choosing ADD+SUB as the next
  slice - the two highest-call-site-count families after MOVE; the
  Gate Model Policy decision - Sonnet throughout - recorded here per
  the Concurrent Release Protocol's own rule 10)
- Gate 1 - Specification Approval
- Gate 2 - Architecture Review (no new ADR - reuses ADR-0011
  unchanged, the same reasoning every "extend a proven mechanism"
  Release in this project's history has applied)
- Gate 3 - Implementation Readiness (the conversion script was proven
  correct on a scratch copy, hand-verified against representative
  handlers including a DI and a PCDI form, before being applied to the
  real file)
- Gate 4 - Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) - the full
  `verify` target was run IMMEDIATELY after the scripted conversion
  (before writing new tests), surfacing zero regressions; all 21 new
  checks passed on the first test run
- Gate 5 - Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

The remaining ~1068 word/long data-access call sites (a disclosed,
tracked, mechanical rollout campaign for future Releases). Byte-access
alignment (none exists on real hardware). Stack-operation alignment. A
persistent instruction-register field. Privilege Violation.
Interrupts/autovectoring. Any change to `include/aminds/am_cpu.h`,
`am_memory.h`/`.c`, `am_machine.c`/`.h`, `am_status.h`. No Raspberry
Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidate: continuing
the data-access Address Error rollout campaign to the next highest-
call-site-count families (AND/OR, 91 call sites; the CLR/NOT/NEG/NEGX
single-operand family, 112 call sites; the ADDI/SUBI/ANDI/ORI/EORI
immediate family, 140 call sites) - the conversion script proven in
this Release generalizes directly, so future batches are expected to
be sized similarly or larger per the Optimization Protocol's own
batching guidance.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0312_CPU_Address_Error_Data_Access_Add_Sub/
    ├── R0312_CPU_Address_Error_Data_Access_Add_Sub.md
    ├── specs/
    │   ├── data_access_alignment_semantics.md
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
