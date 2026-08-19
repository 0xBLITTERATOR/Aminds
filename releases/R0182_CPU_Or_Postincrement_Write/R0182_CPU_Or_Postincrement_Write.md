# Release R0182
## CPU Or: Postincrement, Write Direction

**Release ID:** R0182
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0182 decodes and executes `OR.L Dn,(An)+` — the write-direction
mirror of `OR.L (An)+,Dn` (R0181), mirroring AND's own R0149
establishment pattern. Closes OR's own Postincrement mechanism at
`.L` size, both directions — the SECOND of OR's own ten mechanisms
fully closed at `.L` size (byte/word wave still outstanding).

---

# 2. Architectural Rationale

`MATCH = 0x8198`, from OR.L Dn,(An)'s own R0178 `0x8190` via the same
ea-mode `011` `+0x08` step AND's own R0145→R0149 (`0xC190` → `0xC198`)
used — re-derived fresh from OR's own actual R0178 value.

**No new ADR is introduced.** Full reasoning in `docs/README.md`.

READ-MODIFY-WRITE THEN INCREMENT, confirmed by direct inspection of
AND's own `handle_and_l_dn_pi`: read the old value at the
PRE-increment address, compute the OR result, write it back to that
SAME pre-increment address, THEN increment the address register by 4
— only after a successful write. If the read or the write fails, the
address register remains completely untouched. CCR reuses OR.L
Dn,(An)'s own R0178 formula unchanged. A7 exception NOT APPLICABLE at
`.L` size, same as R0181's own finding.

`tests/machine/test_cpu_or.c` is **extended in place** with 19 new
tests, mirroring AND's own R0149 test template exactly (with `|` in
place of `&`).

All 19 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads the old
32-bit value at the address held in a destination address register,
ORs it with a source data register, writes the result back to that
same address, then increments the address register by 4 — correctly
advancing `pc` by 2 and leaving `cpu` completely unmodified on either
possible failure.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_L_DN_PI_MASK`/`MATCH` — public constants
- `handle_or_l_dn_pi` — one new private handler, reusing
  `am_memory_read32`/`am_memory_write32`/`read_address_register`/
  `write_address_register` unchanged
- One new table row in `k_opcode_table` (now three hundred and
  twenty-one entries)
- Host-Side Automated Validation: 19 new tests / 38 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked)

### Excluded

- `OR.B/W (An)+,Dn` / `OR.B/W Dn,(An)+` (the byte/word wave, both
  directions)
- Every other OR addressing-mode mechanism (Predecrement,
  Displacement, Indexed, Absolute Short, Absolute Long, PC-relative
  Displacement, PC-relative Indexed, Immediate)
- EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction
  family's own addressing-mode support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind (`src/hal/rpi4/`
  untouched)

---

# 5. Dependencies

R0178 (frozen, OR) — the OR.L Dn,(An) write-direction shape. R0181
(frozen, OR) — the Postincrement read-direction shape and A7 finding.
R0149 (frozen, AND) — the Postincrement write-direction template,
reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_L_DN_PI_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_and_l_dn_pi` — the
  Postincrement write-direction template, confirmed by direct
  inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `OR.L Dn,(An)+`, including
  the shared-bounds-check finding and non-collision against `OR.L
  (An)+,Dn` (R0181, opmode `010`) and `OR.L Dn,(An)` (R0178, ea-mode
  `010`)
- `tests/machine/test_cpu_or.c` extended with 19 new tests / 38 new
  checks (387 total in this suite)
- *** OR's own Postincrement mechanism reaches 100% COMPLETION at
  `.L` size, both directions — the SECOND of OR's own ten mechanisms
  fully closed at `.L` size. ***

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_L_DN_PI opcode constants)

src/machine/
    am_cpu.c      (add handle_or_l_dn_pi, 1 table row)

tests/machine/
    test_cpu_or.c   (or_l_dn_pi_opcode() helper, 19 new test
                      functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0182 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0182 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (387 checks, including R0016's/R0019's/
  R0177's-R0181's own 349 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0182 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the address register is confirmed incremented only AFTER a
  successful write, not before;
- A7 aliasing is confirmed at the destination role, in both privilege
  modes, including the full `+4` increment;
- non-collision against `OR.L (An)+,Dn` (R0181) and `OR.L Dn,(An)`
  (R0178) is confirmed.

---

# 10. Observable Result

Given `OR.L D1,(A0)+` at `pc=0x10` with `A0=0x100`, `D1=0xFF00FF00`,
and the long value `0x000000FF` stored at address `0x100`, address
`0x100` receives `0xFF00FFFF`, `D1` remains unchanged, `A0` becomes
`0x104`, and `pc` advances by exactly 2.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_or` (see Section 9)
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
  Target Not Applicable to this Release)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0181: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`OR.B/W (An)+,Dn` / `OR.B/W Dn,(An)+` (byte/word wave). Every other OR
addressing-mode mechanism. EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
Postincrement's own byte/word read wave, `OR.B/W (An)+,Dn`, mirroring
AND's own R0150 establishment pattern. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0182_CPU_Or_Postincrement_Write/
    ├── R0182_CPU_Or_Postincrement_Write.md   (this document)
    ├── specs/
    │   ├── or_dn_pi_semantics.md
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
