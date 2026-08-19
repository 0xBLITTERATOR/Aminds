# Release R0144
## CPU And: Address Register Indirect

**Release ID:** R0144
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0144 decodes and executes `AND.L (An),Dn` — AND's own FIRST
addressing-mode mechanism, Address Register Indirect, mirroring ADD's
own R0059/SUB's own R0087/CMP's own R0124 establishment pattern for
this same mechanism. This is the first Release in AND's own `<ea>`
phase, which opens now that CMP's own entire addressing-mode surface
is complete (R0143). Covers AND's own forward READ-direction form
specifically (`Dn = Dn & <ea>`).

---

# 2. Architectural Rationale

AND.L Dn,Dn's own `MATCH = 0xC080` (R0016) is the base. Address
Register Indirect's own `MATCH = 0xC090`, derived via the same `+0x10`
mode-000-to-mode-010 step ADD's own R0059 used
(`AM_CPU_OPCODE_ADD_L_DN_DN_MATCH = 0xD080` →
`AM_CPU_OPCODE_ADD_L_AI_DN_MATCH = 0xD090`) — re-derived fresh from
AND's own actual base value, not assumed from ADD's own numeric
result. `MASK = 0xF1F8`, the same tightest-wildcard shape used at
every prior `<ea>` mechanism across every mnemonic in this project.

**No new ADR is introduced.** The dispatch mechanism (ADR-0007) is
unchanged — one new row. CPU-Memory interaction (ADR-0005) is
unaffected — the same `am_memory_read32`/`read_address_register`
primitives, reused unchanged from ADD's own R0059/SUB's own R0087/
CMP's own R0124 finding.

AND's own eventual WRITE-direction shape (`<ea> = <ea> & Dn`) was
pre-confirmed read-modify-write against the cached Musashi source at
CMP's own R0124 Gate 0 (`res = DX & m68ki_read_32(ea); ...
m68ki_write_32(ea, res);`) — but that finding covers the write-
direction sibling only. THIS Release's own actual scope is the READ
direction (`Dn = Dn & <ea>`), structurally identical in shape to ADD's/
SUB's/CMP's own respective R0059/R0087/R0124 openings, confirmed fresh
by direct inspection of ADD's own `handle_add_l_ai_dn` this Release.

ONE fallible Memory operation (no extension word at this mechanism).
CCR reuses AND.L Dn,Dn's own R0016 formula unchanged (N/Z from result,
V/C unconditionally cleared, X never touched — AND is a logical, not
arithmetic, instruction). A7 aliasing NOT APPLICABLE at Address
Register Indirect (no auto-modify side effect), reused from MOVE's own
R0027/ADD's own R0059/SUB's own R0087/CMP's own R0124 finding —
re-confirmed independently via dedicated user-mode/supervisor-mode
tests, not assumed.

`tests/machine/test_cpu_and.c` is **extended in place** with 17 new
tests. All 17 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads the
32-bit value at the address held in the source address register, ANDs
it into the destination data register, stores the result, and sets
N/Z (V/C unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_L_AI_DN_MASK`/`MATCH` — public constants
- `handle_and_l_ai_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  sixty-five entries)
- Host-Side Automated Validation: 17 new tests / 31 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- AND's own WRITE-direction form (`<ea> = <ea> & Dn`) at this
  mechanism — a later Release in AND's own two-Release read-then-write
  establishment pattern
- `AND.B/W (An),Dn` (the byte/word wave)
- Every other AND addressing-mode mechanism beyond Address Register
  Indirect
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

R0016 (frozen, AND.L Dn,Dn) — the CCR formula and forward-role
convention. R0059 (frozen, ADD)/R0087 (frozen, SUB)/R0124 (frozen,
CMP) — the Address Register Indirect address-computation shape and
the `0xF1F8` MASK, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_L_AI_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_l_ai_dn` — the
  Address Register Indirect address-computation template, confirmed by
  direct inspection this Release
- The cached Musashi opcode-table source (`m68k_in.c`) — AND's own
  write-direction shape, pre-confirmed at R0124's own Gate 0

---

# 7. Outputs

- One new table entry correctly decoding `AND.L (An),Dn`, including
  correct `pc+=2` advancement, and non-collision proofs against AND.L
  Dn,Dn (R0016) and MULU.W's own opmode-011 shape
- `tests/machine/test_cpu_and.c` extended with 17 new tests / 31 new
  checks (144 total in this suite)
- AND's own Address Register Indirect mechanism established at `.L`
  size, its own READ direction — the FIRST of AND's own ten mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_L_AI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_and_l_ai_dn, 1 table row)

tests/machine/
    test_cpu_and.c   (and_l_ai_opcode() helper, 17 new test functions,
                       updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0144 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0144 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (144 checks, including R0016's/R0019's
  own 113 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0144 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- A7 aliasing confirmed at the source role, in both privilege modes;
- the source read failure is confirmed via a directed test;
- non-collision is confirmed against AND.L Dn,Dn (R0016) and MULU.W's
  own opmode-011 shape.

---

# 10. Observable Result

Given `AND.L (A0),D1` at `pc=0x10` with `A0=0x100`, `D1=0xFF00FF00`,
and Memory[0x100..0x103]=0xFFFF0000, `D1` receives `0xFF000000`, and
`pc` advances by exactly 2.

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

As R0001-R0143: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

AND's own WRITE-direction form at this mechanism. `AND.B/W (An),Dn`.
Every other AND addressing-mode mechanism. OR/EOR's own `<ea>`
support. Every other non-MOVE/non-ADD/non-SUB/non-CMP instruction
family's own addressing-mode support. JMP, JSR. No odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`/`src/hal/rpi4/`. No interrupts, DMA, bus
arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is AND's own
byte/word wave for this same mechanism (`AND.B/W (An),Dn`), mirroring
ADD's own R0060-R0061/SUB's own R0088-R0089 pattern, OR AND's own
write-direction mirror at this mechanism (`AND.L Dn,(An)`), depending
on which establishment order that Release's own Research and Release
Planning selects.

---

# 16. Release Directory Structure

```
releases/
└── R0144_CPU_And_Address_Register_Indirect/
    ├── R0144_CPU_And_Address_Register_Indirect.md   (this document)
    ├── specs/
    │   ├── and_ai_dn_semantics.md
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
