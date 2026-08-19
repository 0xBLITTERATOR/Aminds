# Release R0177
## CPU Or: Address Register Indirect

**Release ID:** R0177
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0177 decodes and executes `OR.L (An),Dn` — OR's own FIRST
addressing-mode mechanism, Address Register Indirect, mirroring AND's
own R0144/ADD's own R0059/SUB's own R0087/CMP's own R0124
establishment pattern for this same mechanism. This opens OR's own
`<ea>` phase — the first Release in this phase since AND's own entire
addressing-mode surface completed at R0176. This Release covers OR's
own forward READ-direction form specifically (`Dn = Dn | <ea>`, source
in `<ea>`, destination in `Dn`).

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as every prior `<ea>` mechanism. `MATCH =
0x8090`, from OR.L Dn,Dn's own `0x8080` (R0016) via the same `+0x10`
mode-000-to-mode-010 step AND's own R0144 (`0xC080` → `0xC090`) and
ADD's own R0059 (`0xD080` → `0xD090`) both used — re-derived fresh
from OR's own actual base value, not assumed from AND's/ADD's own
numeric result.

**No new ADR is introduced.** Full reasoning in `docs/README.md`.

`handle_or_l_ai_dn` reads the 32-bit value at the address held in the
source address register (`read_address_register`, reused unchanged),
ORs it into the destination data register, and stores the result. ONE
fallible Memory operation (no extension word at this mechanism,
confirmed by direct inspection of AND's own `handle_and_l_ai_dn`). CCR
reuses OR.L Dn,Dn's own R0016 formula unchanged (N/Z from result, V/C
unconditionally cleared, X never touched — OR is a logical, not
arithmetic, instruction, sharing AND's own defining CCR shape). A7
aliasing NOT APPLICABLE at Address Register Indirect (no auto-modify
side effect at this mechanism, reused from MOVE's own R0027/ADD's own
R0059/SUB's own R0087/CMP's own R0124/AND's own R0144 finding).

`tests/machine/test_cpu_or.c` is **extended in place** with 17 new
tests, mirroring AND's own R0144 test template exactly (with `|` in
place of `&`).

All 17 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 32-bit
value from the address held in a source address register, ORs it into
a destination data register — correctly advancing `pc` by 2 and
leaving `cpu` completely unmodified on the single possible read
failure.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_L_AI_DN_MASK`/`MATCH` — public constants
- `handle_or_l_ai_dn` — one new private handler, reusing
  `am_memory_read32`/`read_address_register` unchanged
- One new table row in `k_opcode_table` (now three hundred and
  fourteen entries)
- Host-Side Automated Validation: 17 new tests / 34 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked)

### Excluded

- `OR.L Dn,(An)` — the write-direction mirror, a later Release
- `OR.B/W (An),Dn` (the byte/word read wave)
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

R0016 (frozen) — the OR.L CCR formula. R0144 (frozen, AND) — the
Address Register Indirect template, reused directly. R0059/R0087/
R0124 (frozen, ADD/SUB/CMP) — the establishment pattern for this same
mechanism.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_L_AI_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_and_l_ai_dn` — the
  Address Register Indirect template, confirmed by direct inspection
  this Release
- The cached Musashi opcode-table source (`m68k_in.c`) — the `or 32,
  re, .` write-direction row confirming OR's own eventual read-modify-
  write shape, checked ahead of this work at R0124's own Gate 0

---

# 7. Outputs

- One new table entry correctly decoding `OR.L (An),Dn`, including
  A7 aliasing confirmed in both privilege modes and non-collision
  against `OR.L Dn,Dn` (R0016) and DIVU.W's own opmode-011 shape
- `tests/machine/test_cpu_or.c` extended with 17 new tests / 34 new
  checks (144 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- OR's own `<ea>` phase is now OPEN

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_L_AI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_or_l_ai_dn, 1 table row)

tests/machine/
    test_cpu_or.c   (or_l_ai_opcode() helper, 17 new test
                      functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0177 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0177 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (144 checks, including R0016's/R0019's
  own 110 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0177 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the address register is confirmed completely unchanged (no
  auto-modify);
- A7 aliasing is confirmed at the source role, in both privilege
  modes;
- non-collision against `OR.L Dn,Dn` (R0016) and DIVU.W's own
  opmode-011 shape is confirmed.

---

# 10. Observable Result

Given `OR.L (A0),D1` at `pc=0x10` with `A0=0x100`, `D1=0xFF00FF00`,
and the long value `0x000000FF` stored at address `0x100`, `D1`
becomes `0xFF00FFFF` and `pc` advances by exactly 2.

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

As R0001-R0176: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`OR.L Dn,(An)` (write-direction mirror). `OR.B/W (An),Dn` (byte/word
wave). Every other OR addressing-mode mechanism. EOR's own `<ea>`
support. Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `OR.L
Dn,(An)` — Address Register Indirect's own write-direction mirror,
mirroring AND's own R0145 establishment pattern. The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0177_CPU_Or_Address_Register_Indirect/
    ├── R0177_CPU_Or_Address_Register_Indirect.md   (this document)
    ├── specs/
    │   ├── or_ai_dn_semantics.md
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
