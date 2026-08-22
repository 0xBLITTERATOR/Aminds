# Release R0299
## CPU CHK.W <ea>,Dx — the remaining ten source addressing forms

**Release ID:** R0299
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0299 closes out `CHK.W`'s own scope: R0298 deliberately proved the
conditional-trap-on-bounds mechanism via the `Dy,Dx` source form
alone; this Release extends it across the remaining ten valid source
addressing forms. This is the sixtieth Release executed under the CPU
Release Optimization Protocol.

---

# 2. Architectural Rationale

**Encoding**: same `+0x10`-per-mode ladder every general read-only
source `<ea>` family in this codebase already uses — cross-checked
directly against CMPA's own already-frozen R0263 constants
(`AM_CPU_OPCODE_CMPA_W_AI_MATCH` through `_IMM_MATCH` share the
identical `+0x10`/`+0x18`/`+0x20`/`+0x28`/`+0x30`/`+0x38`/`+0x39`/
`+0x3A`/`+0x3B`/`+0x3C` offsets), applied here to CHK's own `0x4180`
base instead of CMPA's own `0xB0C0`.

**An-direct remains permanently excluded**: a bounds value must be an
actual data value, not an address register's own contents — no MASK/
MATCH pair is defined for it, the identical "some modes are
permanently invalid, not merely deferred" posture LEA's own R0241 doc
comment already established for its own excluded modes.

**The bounds-check-and-trap core was factored into a shared helper**
(`chk_check_bounds`), since all eleven forms (the original `Dy,Dx`
plus these ten) now need the identical decision logic — only the
source operand's own addressing-mode computation differs.
`handle_chk_w` itself was refactored to use the new helper, confirmed
behavior-preserving by re-running R0298's own already-frozen test
suite unchanged BEFORE extending it with any new coverage.

**Semantics, CCR resolution, and full-atomicity discipline are all
identical to R0298's own `Dy,Dx` form** — see that Release's own
documentation for the full rationale, unchanged here.

---

# 3. Engineering Goal

Add ten new opcode rows (`CHK.W` × the remaining valid source
addressing modes) reusing the already-proven bounds-check-and-trap
mechanism, now factored into a shared helper.

---

# 4. Scope

### Included

- 10 new opcode constant pairs (`AM_CPU_OPCODE_CHK_W_AI_MASK`/`MATCH`
  through `AM_CPU_OPCODE_CHK_W_IMM_MASK`/`MATCH`)
- 10 new private handlers, plus a new shared helper (`chk_check_
  bounds`) that `handle_chk_w` was refactored to use too
- 10 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_chk.c` extended (35 new checks, 61 total)

### Excluded

- An-direct as a CHK source (permanently invalid on real hardware)
- Address Error, Interrupts/autovectoring — ADR-0009's own two
  remaining named candidates, unaffected by this Release
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0298 (CHK.W Dy,Dx) — the bounds-check-and-trap mechanism and CCR
resolution reused verbatim (now shared via `chk_check_bounds`). R0263
(CMPA) — the `+0x10`-per-mode source-`<ea>` ladder reused verbatim.
R0241 (LEA) — confirms the "permanently invalid modes" posture and
the adjacent opmode `111` non-collision.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (CHK's own
  remaining source forms, flagged explicitly at R0298's own freeze)
- Direct cross-check against CMPA's own already-frozen source-`<ea>`
  constants
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `CHK.W` correctly decoded and wired across all eleven valid source
  addressing forms
- `tests/machine/test_cpu_chk.c` — 61 total checks (35 new), all
  passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 10 opcode constant pairs, inserted after
                     CHK.W Dy,Dx's own block, before PEA's own block)

src/machine/
    am_cpu.c        (add chk_check_bounds shared helper; refactor
                     handle_chk_w to use it; add 10 new handlers;
                     10 table rows; entry-count comment bump
                     1074 -> 1084)

tests/machine/
    test_cpu_chk.c    (EXTENDED, +35 checks, 61 total)
```

`CMakeLists.txt` is unchanged — `test_cpu_chk` is extended, not
forked, matching this codebase's own established "extend, don't fork"
convention for a memory-form wave completing an already-frozen
mnemonic.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0299 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0299 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 61 checks in `test_cpu_chk.c` pass (26 pre-existing + 35 new);
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- `handle_chk_w`'s own refactor to use `chk_check_bounds` is confirmed
  behavior-preserving (R0298's own 26 checks still pass unchanged);
- `(An)` gets full depth (in-bounds, both trap cases, fallible read);
- every other new form gets at least one basic correctness test
  confirming its own addressing math;
- a dedicated test confirms the immediate form's own trap case.

### Note: sixtieth consecutive Release, one refactor verified before extension

The `chk_check_bounds` extraction was verified NOT to change R0298's
own already-frozen behavior by re-running its own test suite
unchanged immediately after the refactor, before writing a single new
test — the same discipline this codebase applies whenever an
already-proven mechanism is generalized for reuse.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_chk`'s own 61 checks, all
passing. Given `cpu->a[0] = 0x300`, memory at `0x300` holding `10`,
`cpu->d[1] = 5`: executing `CHK (A0),D1` is a genuine no-op. Given
`cpu->d[1] = 20` instead: executing `CHK (A0),D1` traps to vector 6
with `N` cleared.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_chk` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct cross-check against CMPA's own
  already-frozen source-`<ea>` ladder and LEA's own "permanently
  invalid modes" posture)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — all 61
  checks passed; full `verify` target confirmed zero regressions
  across every other prior suite
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

CHK with An-direct as a source (permanently invalid). Address Error,
Interrupts/autovectoring. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA, bus
arbitration, or cycle timing beyond what already exists. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. `CHK` is now 100% COMPLETE.
Standing candidates: MULU/MULS/DIVU/DIVS, `RESET`/`STOP` as real
instructions (privileged, ready to reuse R0281's own helper),
MOVEM/MOVEP/EXG, Address Error (vector 3), Interrupts/autovectoring
(blocked until the Machine Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0299_CPU_Chk_Memory_Forms/
    ├── R0299_CPU_Chk_Memory_Forms.md
    ├── specs/
    │   ├── chk_memory_forms_semantics.md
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
