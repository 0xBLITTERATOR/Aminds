# Release R0149
## CPU And: Postincrement, Write Direction

**Release ID:** R0149
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0149 decodes and executes `AND.L Dn,(An)+` — the write-direction
mirror of AND.L (An)+,Dn (R0148), mirroring ADD's own R0064/SUB's own
R0092 establishment pattern. This closes AND's own Postincrement
mechanism at `.L` size, both directions.

---

# 2. Architectural Rationale

`MATCH = 0xC198`, from AND.L Dn,(An)'s own R0145 `0xC190` via the same
ea-mode `011` `+0x08` step ADD's own R0060→R0064 (`0xD190` →
`0xD198`) used — re-derived fresh from AND's own actual R0145 value,
not assumed from ADD's own numeric result alone.

**No new ADR is introduced** — the sixth consecutive Release in AND's
own fresh sub-streak (26th overall since R0123's own ADR-0008).

**READ-MODIFY-WRITE THEN INCREMENT, confirmed by direct inspection of
ADD's own `handle_add_l_dn_pi`**: read the old value at the
PRE-increment address, compute `Dn & old_value`, write the result back
to that SAME pre-increment address, THEN increment the address
register by 4 — only after a successful write. If the read or the
write fails, the address register remains completely untouched.

CCR reuses AND.L Dn,(An)'s own R0145 formula unchanged (N/Z from
result, V/C unconditionally cleared, X never touched). A7 exception
NOT APPLICABLE at `.L` size, same as R0148's own finding — both usp
and ssp increment by the full 4 when aliased as A7.

`tests/machine/test_cpu_and.c` is **extended in place** with 19 new
tests, including the documented "shared bounds check" finding first
established at R0145: since read and write happen at the same address
in this project's own flat Memory model, a genuinely separate
write-only failure case does not exist — a successful destination read
always implies a successful destination write. All 19 passed on the
first full build/test run — zero test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads the old
32-bit value at the PRE-increment address held in the destination
address register, ANDs it with the source data register, writes the
result back to that same address, increments the address register by
4, and sets N/Z (V/C unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_L_DN_PI_MASK`/`MATCH` — public constants
- `handle_and_l_dn_pi` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  seventy-two entries)
- Host-Side Automated Validation: 19 new tests / 38 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- `AND.B/W (An)+,Dn` and `AND.B/W Dn,(An)+` (the byte/word wave, both
  directions)
- Predecrement and every other AND addressing-mode mechanism beyond
  Postincrement
- OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB/non-CMP instruction family's
  own addressing-mode support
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

R0148 (frozen, AND.L (An)+,Dn) — the read-direction CCR formula and A7
finding. R0145 (frozen, AND.L Dn,(An)) — the write-direction shared-
bounds-check finding. R0064 (frozen, ADD)/R0092 (frozen, SUB) — the
Postincrement write-direction read-modify-write-then-increment shape,
reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_L_DN_PI_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_l_dn_pi` — the
  Postincrement write-direction template, confirmed by direct
  inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `AND.L Dn,(An)+`, including
  correct `pc+=2` advancement, and non-collision proofs against AND.L
  (An)+,Dn (R0148), AND.L Dn,(An) (R0145), and MULU.W's own opmode-011
  shape
- `tests/machine/test_cpu_and.c` extended with 19 new tests / 38 new
  checks (387 total in this suite)
- AND's own Postincrement mechanism 100% complete at `.L` size, both
  directions — the SECOND of AND's own ten mechanisms fully closed at
  `.L` size

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_L_DN_PI opcode constants)

src/machine/
    am_cpu.c      (add handle_and_l_dn_pi, 1 table row)

tests/machine/
    test_cpu_and.c   (and_l_dn_pi_opcode() helper, 19 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0149 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0149 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (387 checks, including R0016's/R0019's/
  R0144-R0148's own 349 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0149 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- A7 aliasing confirmed at the destination role, in both privilege
  modes, including the full `+4` increment;
- BOTH fallible Memory operations (read, write) are documented, with
  the shared-bounds-check finding explicitly recorded rather than
  silently assumed;
- non-collision is confirmed against AND.L (An)+,Dn (R0148), AND.L
  Dn,(An) (R0145), and MULU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `AND.L D1,(A0)+` at `pc=0x10` with `A0=0x100`,
`D1=0xFF00FF00`, and Memory[0x100..0x103]=0xFFFF0000,
Memory[0x100..0x103] receives `0xFF000000`, `D1` remains unchanged,
`A0` becomes `0x104`, and `pc` advances by exactly 2.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_and` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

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

As R0001-R0148: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`AND.B/W (An)+,Dn` / `AND.B/W Dn,(An)+`. Predecrement and every other
AND addressing-mode mechanism. OR/EOR's own `<ea>` support. Every
other non-MOVE/non-ADD/non-SUB/non-CMP instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
Postincrement's own byte/word wave, both directions
(`AND.B/W (An)+,Dn` and `AND.B/W Dn,(An)+`), mirroring ADD's own
R0065/SUB's own R0093-R0094 pattern, before AND's own addressing-mode
surface moves on to Predecrement. The choice is made by that Release's
own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0149_CPU_And_Postincrement_Write/
    ├── R0149_CPU_And_Postincrement_Write.md   (this document)
    ├── specs/
    │   ├── and_dn_pi_semantics.md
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
