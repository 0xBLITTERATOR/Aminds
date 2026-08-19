# Release R0180
## CPU Or: Address Register Indirect, Write Direction, Byte/Word

**Release ID:** R0180
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0180 decodes and executes `OR.B Dn,(An)` and `OR.W Dn,(An)` —
Address Register Indirect's own byte/word wave, WRITE direction,
mirroring AND's own R0147 establishment pattern. Completes Address
Register Indirect at every size and direction — the FIRST of OR's own
ten mechanisms fully done.

---

# 2. Architectural Rationale

From OR.L Dn,(An)'s own R0178 `MATCH = 0x8190`, byte is opmode `100`
(`MATCH = 0x8110`, step `-0x80`) and word is opmode `101` (`MATCH =
0x8150`, step `-0x40`) — cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_B_DN_AI_MATCH = 0xC110` /
`AM_CPU_OPCODE_AND_W_DN_AI_MATCH = 0xC150`, the identical
opmode-substitution step at the AND mnemonic boundary.

**No new ADR is introduced.** Full reasoning in `docs/README.md`.

`handle_or_b_dn_ai`/`handle_or_w_dn_ai` narrow R0178's own
read-modify-write shape to byte/word: `am_memory_read8`/`read16` then
`am_memory_write8`/`write16` at the same address — the narrow write
functions naturally touch only their own width, so no manual "preserve
the untouched bytes" logic is needed (confirmed by direct inspection
of AND's own `handle_and_b_dn_ai`). TWO fallible Memory operations per
size, same shared-bounds-check behavior as R0178's own `.L`-size
finding. CCR reuses R0178's own formula unchanged. A7 aliasing NOT
APPLICABLE at Address Register Indirect (no auto-modify), but
APPLICABLE at the destination role, confirmed at each size (byte tests
usp/user-mode, word tests ssp/supervisor-mode).

`tests/machine/test_cpu_or.c` is **extended in place** with 37 new
tests, mirroring AND's own R0147 test template exactly (with `|` in
place of `&`).

All 37 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read the old
byte/word value at the address held in a destination address register,
OR it with a source data register's own low byte/word, write the
result back to that same address — correctly advancing `pc` by 2 at
both sizes and leaving `cpu` completely unmodified on either possible
failure.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_B_DN_AI_MASK`/`MATCH` and
  `AM_CPU_OPCODE_OR_W_DN_AI_MASK`/`MATCH` — public constants
- `handle_or_b_dn_ai`, `handle_or_w_dn_ai` — two new private handlers,
  reusing `am_memory_read8`/`read16`/`write8`/`write16`/
  `read_address_register` unchanged
- Two new table rows in `k_opcode_table` (now three hundred and
  nineteen entries)
- Host-Side Automated Validation: 37 new tests / 67 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked)

### Excluded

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

R0019 (frozen) — the OR.B/W CCR formula. R0178 (frozen, OR) — the
`.L`-size read-modify-write Address Register Indirect shape, reused
directly. R0179 (frozen, OR) — the byte/word address-computation
narrowing. R0147 (frozen, AND) — the byte/word write-direction
template.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_B_DN_AI_MASK`/
  `MATCH` and `AM_CPU_OPCODE_AND_W_DN_AI_MASK`/`MATCH`, and
  `src/machine/am_cpu.c`'s own `handle_and_b_dn_ai`/`handle_and_w_dn_ai`
  — the byte/word Address Register Indirect write-direction template,
  confirmed by direct inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `OR.B Dn,(An)` and
  `OR.W Dn,(An)`, including a dedicated adjacent-bytes non-clobbering
  proof and non-collision against `OR.B/W (An),Dn` (R0179), `OR.L
  Dn,(An)` (R0178), and `OR.B/W Dn,Dn` (R0019)
- `tests/machine/test_cpu_or.c` extended with 37 new tests / 67 new
  checks (312 total in this suite)
- *** OR's own Address Register Indirect mechanism reaches 100%
  COMPLETION at every size and direction — the FIRST of OR's own ten
  addressing-mode mechanisms fully done. ***

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_B_DN_AI / OR_W_DN_AI opcode constants)

src/machine/
    am_cpu.c      (add handle_or_b_dn_ai, handle_or_w_dn_ai, 2 table rows)

tests/machine/
    test_cpu_or.c   (or_b_dn_ai_opcode()/or_w_dn_ai_opcode()
                      helpers, 37 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0180 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0180 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (312 checks, including R0016's/R0019's/
  R0177's/R0178's/R0179's own 245 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0180 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- a dedicated adjacent-bytes non-clobbering test confirms the narrow
  write functions touch only their own width;
- A7 aliasing is confirmed at the destination role, split across the
  pair (byte tests usp/user-mode, word tests ssp/supervisor-mode);
- non-collision against `OR.B/W (An),Dn` (R0179), `OR.L Dn,(An)`
  (R0178), and `OR.B/W Dn,Dn` (R0019) is confirmed.

---

# 10. Observable Result

Given `OR.B D1,(A0)` at `pc=0x10` with `A0=0x100`, `D1=0`, and the
byte value `0x0F` stored at address `0x100`, address `0x100` receives
`0x0F`, `D1` remains unchanged, and `pc` advances by exactly 2.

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

As R0001-R0179: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other OR addressing-mode mechanism. EOR's own `<ea>` support.
Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction
family's own addressing-mode support. JMP, JSR. No odd-address
checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With Address Register Indirect now
100% complete, the natural candidate is OR's own SECOND addressing-
mode mechanism, Postincrement, mirroring AND's own R0148 establishment
pattern. The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0180_CPU_Or_Address_Register_Indirect_Write_Byte_Word/
    ├── R0180_CPU_Or_Address_Register_Indirect_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── or_dn_ai_semantics_bw.md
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
