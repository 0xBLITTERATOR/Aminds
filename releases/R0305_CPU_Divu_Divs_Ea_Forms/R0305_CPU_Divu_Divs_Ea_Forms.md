# Release R0305
## CPU Arithmetic — DIVU.W/DIVS.W all `<ea>` source forms

**Release ID:** R0305
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0305 extends `DIVU.W`/`DIVS.W` (R0304's own `Dy,Dx`-only scope) to
the remaining ten `<ea>` source addressing forms per mnemonic,
reaching the same eleven-form addressing-mode completeness CHK and
MULU/MULS already hold. This is the sixty-sixth Release executed
under the CPU Release Optimization Protocol.

---

# 2. Architectural Rationale

**The identical "prove the mechanism on Dn,Dn first, then extend to
every source form" precedent**, this time its THIRD application
(CHK's own R0298 -> R0299, MULU's/MULS's own R0302 -> R0303, now
DIVU's/DIVS's own R0304 -> R0305).

**Encoding derived by the identical formula MULU's/MULS's own R0303
already proved**: each submode's own MATCH is the `Dy,Dx` base MATCH
(`0x80C0`/`0x81C0`) plus `(mode << 3)` for AI/PI/PD/DI/IX, or the
mode-111 base (`+0x38`) plus the register sub-field for AW/AL/PCDI/
PCIX/IMM. Verified against the same real-hardware cross-check shape
R0303 used: `DIVU.W (A0),D0 = 0x80D0`, `DIVU.W #imm,D0 = 0x80FC`,
`DIVS.W #imm,D0 = 0x81FC`.

**No refactor needed this time**: unlike R0303's own refactor of
`handle_mulu_w`/`handle_muls_w`, R0304 already wrote
`handle_divu_w`/`handle_divs_w` to call the shared `divu_w_finish`/
`divs_w_finish` cores directly from their own first version,
anticipating this exact extension — the twenty new handlers reuse
those helpers completely unchanged.

**The canary migrates to a permanently-safe slot**: implementing
DIVU's own AI form at `0x80D0` makes the canary R0304 chose (from
exactly this future candidate, named explicitly at the time) describe
a real instruction — the ninth "own regression opcode now real"
correction. Since every DIVU/DIVS source form is now real, no
sibling form remains to borrow a canary from within this family. The
new canary is DIVU's own permanently-EXCLUDED An-direct slot
(`0x80C8`, mode `001`) — a fact already established by this same
Release's own encoding derivation, not a fresh guess, and (unlike
every prior canary in this codebase's history) architecturally
guaranteed to remain unclaimed forever.

**A self-caught address-range bug**: the new memory-form tests
initially used addresses `>= 0x400`, past `AM_MEMORY_INTERIM_SIZE`
(1024 bytes) — every new check failed on the first run. Diagnosed via
a standalone debug program confirming the IMPLEMENTATION was correct
(the same opcode, decoded and executed directly against the library,
produced the exact right result), isolating the bug to the test
file's own address choices. Corrected by reusing the exact
`0x200`-`0x2C4` address range MULU's/MULS's own R0303 memory-form
tests already proved safe.

---

# 3. Engineering Goal

Add twenty new opcode rows (ten `<ea>` source forms x two mnemonics),
reusing the trap-vs-abort mechanism R0304 already proved, reaching
addressing-mode completeness for both `DIVU.W` and `DIVS.W`.

---

# 4. Scope

### Included

- 20 new opcode constant pairs (`AM_CPU_OPCODE_DIVU_W_AI_MASK`/
  `MATCH` through `AM_CPU_OPCODE_DIVS_W_IMM_MASK`/`MATCH`)
- 20 new private handlers (`handle_divu_w_ai` through
  `handle_divs_w_imm`)
- 20 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_divu_divs.c` extended in place with 60 new
  checks across 21 new test functions (121 checks total)
- Correction of the canary opcode in `test_cpu_instruction_cycle.c`
  and `test_cpu_exception.c`, moving it from `0x80D0` to `0x80C8`

### Excluded

- An-direct as a DIVU/DIVS source — permanently invalid, not merely
  deferred (and now serving as this codebase's own canary opcode)
- `MOVEM`, `MOVEP` — both genuinely new mechanisms, deliberately
  deferred as singleton candidates per the Concurrent Release
  Execution protocol's own rule 3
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

R0304 (`DIVU.W`/`DIVS.W` `Dy,Dx`, the trap-vs-abort mechanism this
Release reuses unchanged, and the `divu_w_finish`/`divs_w_finish`
shared cores). R0303 (the `MASK/(mode << 3)` derivation formula and
the memory-form test address range, both reused directly).

---

# 6. Inputs

- R0304's own doc comment, naming this extension explicitly as the
  natural next step
- Direct cross-check against MULU's/MULS's own already-frozen
  memory-form encoding derivation (R0303) and handler structure
- `AM_MEMORY_INTERIM_SIZE` (`include/aminds/am_memory.h`), consulted
  directly after the self-caught address-range bug, rather than
  re-guessing a safe range
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `DIVU.W`/`DIVS.W` correctly decoded and wired across all eleven
  valid source addressing forms
- `tests/machine/test_cpu_divu_divs.c` — 121 checks total, all
  passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 20 opcode constant pairs, inserted
                     immediately after R0304's own Dy,Dx block)

src/machine/
    am_cpu.c        (add 20 handlers adjacent to handle_divu_w/
                     handle_divs_w, reusing divu_w_finish/divs_w_
                     finish unchanged; 20 new table rows; entry-count
                     comment bump 1113 -> 1133)

tests/machine/
    test_cpu_divu_divs.c              (extended in place, 60 new
                                        checks)
    test_cpu_instruction_cycle.c      (canary opcode corrected)
    test_cpu_exception.c              (canary opcode corrected)

CMakeLists.txt   (verify target COMMENT/echo wording updated - no
                  new executable, test_cpu_divu_divs extended not
                  forked)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0305 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0305 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 60 new checks pass;
- all other prior test suites continue to pass unchanged, INCLUDING
  the two corrected canary-opcode test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per mnemonic confirms the AI form's own read word
  is interpreted unsigned (DIVU) or signed (DIVS), matching the
  Dy,Dx form's own already-proven interpretation;
- a dedicated test confirms a memory-sourced zero divisor still
  traps correctly through the AI form;
- a dedicated test confirms a Memory read failure on the AI form
  leaves `cpu` and `memory` completely unchanged;
- one basic correctness test per remaining addressing form (PI, PD,
  DI, IX, AW, AL, PCDI, PCIX, IMM) confirms the address computation
  and `pc` advancement, per mnemonic;
- misdecode regression tests confirm no collision between DIVU's and
  DIVS's own new memory-form rows, or against OR's own opcode.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_divu_divs`'s own 121
checks, all passing. Given `cpu->a[0] = 0x300`, memory at `0x300`
holding `7`, and `cpu->d[1] = 100`: executing `DIVU.W (A0),D1` leaves
`cpu->d[1] = 0x0002000E` (quotient 14, remainder 2). Given the same
memory holding `0xFFF9` (-7 signed) and `cpu->d[1] = 100`: executing
`DIVS.W (A0),D1` leaves `cpu->d[1] = 0x0002FFF2` (quotient -14,
remainder 2).

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_divu_divs` (see
  Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct cross-check against MULU's/
  MULS's own already-frozen memory-form encoding derivation and
  handler structure)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — 60 new
  checks failed on the first run due to an address-range bug in the
  TEST file (implementation confirmed correct via a standalone debug
  program before the bug was even localized), corrected and re-run to
  100% pass; full `verify` target confirmed zero regressions across
  every other prior suite
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

An-direct as a DIVU/DIVS source. MOVEM, MOVEP. Address Error,
Interrupts/autovectoring. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA, bus
arbitration, or cycle timing beyond what already exists. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: `MOVEM`,
`MOVEP` (each a genuinely new mechanism requiring its own careful,
cross-checked encoding derivation — the active canary, `0x80C8`, is
architecturally permanent and will not need correcting when either
lands), Address Error (vector 3), Interrupts/autovectoring (blocked
until the Machine Timing milestone). With this Release, `MULU`/
`MULS`/`DIVU`/`DIVS` are ALL 100% addressing-mode-complete — the
entire arithmetic mnemonic set opened at ADD/SUB (R0010) now has no
remaining scope gap of this kind.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0305_CPU_Divu_Divs_Ea_Forms/
    ├── R0305_CPU_Divu_Divs_Ea_Forms.md
    ├── specs/
    │   ├── divu_divs_ea_forms_semantics.md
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
