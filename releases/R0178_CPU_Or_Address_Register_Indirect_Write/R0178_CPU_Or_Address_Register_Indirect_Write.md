# Release R0178
## CPU Or: Address Register Indirect, Write Direction

**Release ID:** R0178
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0178 decodes and executes `OR.L Dn,(An)` — the write-direction mirror
of `OR.L (An),Dn` (R0177), mirroring AND's own R0145/ADD's own R0060/
SUB's own R0088 establishment pattern. This closes OR's own Address
Register Indirect mechanism — both directions now complete, the FIRST
of OR's own ten mechanisms.

---

# 2. Architectural Rationale

`MATCH = 0x8190`, from OR.L (An),Dn's own R0177 `0x8090` via the same
`+0x100` read-to-write opmode step (opmode `000` → `100`) AND's own
R0144→R0145 (`0xC090` → `0xC190`) used — re-derived fresh from OR's
own actual R0177 value.

**No new ADR is introduced.** Full reasoning in `docs/README.md`.

READ-MODIFY-WRITE, confirmed by direct inspection of AND's own
`handle_and_l_dn_ai`: TWO fallible Memory operations — read the OLD
value at `<ea>` first, compute `Dn | old_value`, THEN write the result
back to the SAME address. If either operation fails, `Dn` itself
remains completely untouched. This is the first genuine implementation
spot-check of OR's own read-modify-write shape, already pre-confirmed
via Musashi at R0124's own Gate 0 (`res = DX | m68ki_read_32(ea); ...
m68ki_write_32(ea, res)`).

CCR reuses OR.L (An),Dn's own R0177 formula unchanged (N/Z from
result, V/C unconditionally cleared, X never touched). A7 aliasing
NOT APPLICABLE (no auto-modify at Address Register Indirect,
regardless of direction) — re-confirmed for the WRITE direction too,
not assumed to transfer automatically from R0177's own source-role
finding.

`tests/machine/test_cpu_or.c` is **extended in place** with 20 new
tests, mirroring AND's own R0145 test template exactly (with `|` in
place of `&`).

All 20 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads the old
32-bit value at the address held in a destination address register,
ORs it with a source data register, writes the result back to that
same address — correctly advancing `pc` by 2 and leaving `cpu`
completely unmodified on either possible failure.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_L_DN_AI_MASK`/`MATCH` — public constants
- `handle_or_l_dn_ai` — one new private handler, reusing
  `am_memory_read32`/`am_memory_write32`/`read_address_register`
  unchanged
- One new table row in `k_opcode_table` (now three hundred and
  fifteen entries)
- Host-Side Automated Validation: 20 new tests / 37 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked)

### Excluded

- `OR.B/W Dn,(An)` (the byte/word write wave)
- Every other OR addressing-mode mechanism (Postincrement,
  Predecrement, Displacement, Indexed, Absolute Short, Absolute Long,
  PC-relative Displacement, PC-relative Indexed, Immediate)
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

R0177 (frozen, OR) — the Address Register Indirect read-direction
shape and A7 finding. R0145 (frozen, AND) — the read-modify-write
Address Register Indirect template, reused directly. R0060/R0088
(frozen, ADD/SUB) — the establishment pattern for this same mechanism.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_L_DN_AI_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_and_l_dn_ai` — the
  Address Register Indirect write-direction template, confirmed by
  direct inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `OR.L Dn,(An)`, including
  the shared-bounds-check finding and non-collision against `OR.L
  (An),Dn` (R0177), `OR.L Dn,Dn` (R0016), and DIVU.W's own opmode-011
  shape
- `tests/machine/test_cpu_or.c` extended with 20 new tests / 37 new
  checks (181 total in this suite)
- *** OR's own Address Register Indirect mechanism reaches 100%
  COMPLETION at `.L` size, both directions — the FIRST of OR's own
  ten addressing-mode mechanisms to reach that full state. ***

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_L_DN_AI opcode constants)

src/machine/
    am_cpu.c      (add handle_or_l_dn_ai, 1 table row)

tests/machine/
    test_cpu_or.c   (or_l_dn_ai_opcode() helper, 20 new test
                      functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0178 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0178 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (181 checks, including R0016's/R0019's/
  R0177's own 144 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0178 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the source data register is confirmed completely unchanged;
- the shared-bounds-check finding is explicitly documented;
- A7 aliasing is confirmed at the destination role, in both privilege
  modes;
- non-collision against `OR.L (An),Dn` (R0177), `OR.L Dn,Dn` (R0016),
  and DIVU.W's own opmode-011 shape is confirmed.

---

# 10. Observable Result

Given `OR.L D1,(A0)` at `pc=0x10` with `A0=0x100`, `D1=0xFF00FF00`,
and the long value `0x000000FF` stored at address `0x100`, address
`0x100` receives `0xFF00FFFF`, `D1` remains unchanged, and `pc`
advances by exactly 2.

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

As R0001-R0177: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`OR.B/W Dn,(An)` (byte/word write wave). Every other OR addressing-
mode mechanism. EOR's own `<ea>` support. Every other non-MOVE/non-
ADD/non-SUB/non-CMP/non-AND instruction family's own addressing-mode
support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With Address Register Indirect now
100% complete at every direction, the natural candidate is OR's own
byte/word wave for this mechanism, `OR.B/W (An),Dn`, mirroring AND's
own R0146 establishment pattern. The choice is made by that Release's
own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0178_CPU_Or_Address_Register_Indirect_Write/
    ├── R0178_CPU_Or_Address_Register_Indirect_Write.md   (this document)
    ├── specs/
    │   ├── or_dn_ai_semantics.md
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
