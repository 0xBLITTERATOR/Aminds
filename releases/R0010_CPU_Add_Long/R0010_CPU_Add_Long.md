# Release R0010
## CPU Arithmetic: ADD.L Dn,Dn

**Release ID:** R0010
**Status:** FROZEN (2026-08-10 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0010 decodes and executes ADD.L Dn,Dn — this project's first
instruction with genuine, data-dependent carry (C) and overflow (V)
computation, and the first to touch the Extend flag (X) at all. Every
instruction decoded through R0009 either left V/C unconditionally
cleared, or (for N/Z) simply mirrored a value's own sign/zero-ness; X
has been deliberately deferred for 6 consecutive Releases (R0003-R0009,
per `am_cpu.h`'s own standing comment).

It opens the Roadmap's CPU Architecture milestone's Arithmetic family,
building on the register-direct mechanics established by R0005-R0009.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
mechanically the same "N+1th row" every Release since R0005 has added.
The new thing is the CCR computation logic inside the handler body —
real signed-overflow and unsigned-carry bit-tricks, replacing every
prior handler's unconditional clear. This is a data-flow/instruction-
semantics detail, not an architectural-boundary change per Manifest
§7.5. **No new ADR is introduced** — the 5th consecutive Release
reaching this determination, each reasoned fresh. See `docs/README.md`.

`tests/machine/test_cpu_add.c` is a **new file**, not an extension:
ADD is a new mnemonic, unlike R0009's same-mnemonic MOVE.B/W addition
to `test_cpu_move.c`.

**Scope decision, confirmed with Francesco**: ADD.L Dn,Dn alone, not
bundled with SUB.L. This is the first Release computing genuine
carry/overflow from real arithmetic — a new correctness-critical
mechanism worth isolating and verifying thoroughly before SUB.L (whose
overflow/borrow logic is the mirror image of ADD's, not identical)
reuses the same shape as R0011's natural "second wave" — the same
MOVEQ-alone-first, then CLR/NOT/SWAP-bundled precedent from
R0005→R0006.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that correctly adds
one data register into another — computing N/Z from the full 32-bit
result, V from signed overflow, C from unsigned carry, and X
identically to C — while correctly excluding ADDA.L (a structurally
different opmode, not a destination-mode variation the way MOVEA was
for MOVE).

---

# 4. Scope

### Included

- `AM_CPU_SR_X` — defined for the first time
- `AM_CPU_OPCODE_ADD_L_DN_DN_MASK`/`MATCH` — public constants
- `handle_add_l_dn_dn` — one new private handler
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: `tests/machine/test_cpu_add.c`, a
  new file with 50 checks

### Excluded

- ADD.B, ADD.W — a natural "second wave" for a future Release
- SUB.L (and SUB.B/W) — deliberately deferred to R0011 (see Section 2)
- ADDA.L, ADDA.W (a different mnemonic entirely, no CCR effect)
- Any memory-addressing-mode form of ADD — Dn-direct only, both sides
- ADDX — uses X as an *input*, not just an output; a genuinely
  different mechanism from a plain ADD
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0009 (frozen) — the dispatch table (ADR-0007), the CCR bit-mask
layout `AM_CPU_SR_X` is added into, and every register-direct handler
pattern this Release reuses.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0009's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — encoding facts;
  ADD's CCR effects freshly verified this session via web search and
  cross-checked against well-established 68000 literature

---

# 7. Outputs

- One new table entry correctly decoding ADD.L Dn,Dn, including real
  V/C/X computation and the ADDA.L exclusion
- `tests/machine/test_cpu_add.c`: new file, 50 checks (375 total
  across all ten suites)
- All nine pre-R0010 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AM_CPU_SR_X, ADD_L_DN_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_dn_dn, 1 table row)

tests/machine/
    test_cpu_add.c   (new file, 50 checks)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and all nine pre-R0010 test files are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0010 is considered complete when:

- `aminds_machine` and all ten test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (50 checks) passes;
- all nine prior test suites continue to pass unchanged;
- `git diff --stat` on all nine pre-R0010 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- the V/C boundary matrix in `specs/add_semantics.md` is independently
  re-verified by hand (or script) before the test suite is trusted,
  same discipline as R0006's caught NOT.L opcode error.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0009's checks, `test_cpu_add`'s 50-check suite, and
the static allocation check — all passing (375 total). Given
`D1 = 0x7FFFFFFF` and `D0 = 0x00000001`, `ADD.L D0,D1` sets
`D1 = 0x80000000`, `V=1` (signed overflow: positive+positive yielded a
negative-looking result), `C=0` (no unsigned carry) — the first time
Aminds demonstrates a real, data-dependent overflow/carry computation
rather than a fixed clear.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_add` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0009: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ADD.B/W. SUB.L/B/W (deferred to R0011). ADDA.L/ADDA.W. ADDX. No
memory-addressing forms of ADD. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document, but strongly indicated:
**R0011, SUB.L Dn,Dn**, the natural "second wave" mirroring this
Release's newly-proven V/C/X mechanism against subtraction's inverted
overflow/borrow logic. Also viable: ADD.B/W (extending this Release's
own mnemonic, matching R0008→R0009's precedent), or the deferred
Raspberry Pi 4 Platform Bring-Up once the ordered hardware arrives.
The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0009:

```
releases/
└── R0010_CPU_Add_Long/
    ├── R0010_CPU_Add_Long.md   (this document)
    ├── specs/
    │   ├── add_semantics.md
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
