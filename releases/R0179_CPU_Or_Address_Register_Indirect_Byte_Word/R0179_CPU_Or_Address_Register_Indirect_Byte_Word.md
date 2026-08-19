# Release R0179
## CPU Or: Address Register Indirect, Byte/Word

**Release ID:** R0179
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0179 decodes and executes `OR.B (An),Dn` and `OR.W (An),Dn` —
Address Register Indirect's own byte/word wave, READ direction,
mirroring AND's own R0146 establishment pattern for this same
mechanism.

---

# 2. Architectural Rationale

From OR.L (An),Dn's own R0177 `MATCH = 0x8090`, byte is opmode `000`
(`MATCH = 0x8010`, step `-0x80`) and word is opmode `001` (`MATCH =
0x8050`, step `-0x40`) — cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_B_AI_DN_MATCH = 0xC010` /
`AM_CPU_OPCODE_AND_W_AI_DN_MATCH = 0xC050`, the identical
opmode-substitution step at the AND mnemonic boundary.

**No new ADR is introduced.** Full reasoning in `docs/README.md`.

`handle_or_b_ai_dn`/`handle_or_w_ai_dn` narrow R0177's own
address-computation shape to byte/word reads, combined with OR's own
forward-role, fixed-V/C-clear, X-untouched CCR shape at each width.
ONE fallible Memory operation per size. A7 aliasing NOT APPLICABLE for
auto-modify (there is none at this mechanism), but APPLICABLE at the
source role itself — re-confirmed at each size (byte tests
usp/user-mode, word tests ssp/supervisor-mode, splitting coverage
rather than duplicating both cases at both sizes, matching AND's own
R0146 convention). `pc += 2` at both sizes. Bundled into ONE Release
for the READ direction, matching AND's own R0146/ADD's own R0061/
SUB's own R0089 bundling choice (the write-direction byte/word wave is
a separate later Release).

`tests/machine/test_cpu_or.c` is **extended in place** with 35 new
tests, mirroring AND's own R0146 test template exactly (with `|` in
place of `&`).

All 35 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a
byte/word value from the address held in a source address register,
OR it into a destination data register's own low byte/word —
correctly advancing `pc` by 2 at both sizes and leaving `cpu`
completely unmodified on either possible read failure.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_B_AI_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_OR_W_AI_DN_MASK`/`MATCH` — public constants
- `handle_or_b_ai_dn`, `handle_or_w_ai_dn` — two new private handlers,
  reusing `am_memory_read8`/`read16`/`read_address_register` unchanged
- Two new table rows in `k_opcode_table` (now three hundred and
  seventeen entries)
- Host-Side Automated Validation: 35 new tests / 64 new checks added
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

R0019 (frozen) — the OR.B/W CCR formula. R0177 (frozen, OR) — the
`.L`-size Address Register Indirect address-computation shape, reused
directly. R0146 (frozen, AND) — the byte/word wave template.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_B_AI_DN_MASK`/
  `MATCH` and `AM_CPU_OPCODE_AND_W_AI_DN_MASK`/`MATCH`, and
  `src/machine/am_cpu.c`'s own `handle_and_b_ai_dn`/`handle_and_w_ai_dn`
  — the byte/word Address Register Indirect template, confirmed by
  direct inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `OR.B (An),Dn` and
  `OR.W (An),Dn`, including non-collision against `OR.L (An),Dn`
  (R0177), `OR.B/W Dn,Dn` (R0019), each other, and DIVU.W's own
  opmode-011 shape
- `tests/machine/test_cpu_or.c` extended with 35 new tests / 64 new
  checks (245 total in this suite)
- Address Register Indirect's own byte/word wave is now 100% complete,
  READ direction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_B_AI_DN / OR_W_AI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_or_b_ai_dn, handle_or_w_ai_dn, 2 table rows)

tests/machine/
    test_cpu_or.c   (or_b_ai_opcode()/or_w_ai_opcode() helpers,
                      35 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0179 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0179 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (245 checks, including R0016's/R0019's/
  R0177's/R0178's own 181 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0179 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- destination-upper-bits preservation is confirmed at both sizes;
- A7 aliasing is confirmed at the source role, split across the pair
  (byte tests usp/user-mode, word tests ssp/supervisor-mode);
- non-collision against `OR.L (An),Dn` (R0177), `OR.B/W Dn,Dn`
  (R0019), each other, and DIVU.W's own opmode-011 shape is confirmed.

---

# 10. Observable Result

Given `OR.B (A0),D1` at `pc=0x10` with `A0=0x100`, `D1=0`, and the byte
value `0x0F` stored at address `0x100`, `D1`'s own low byte becomes
`0x0F` and `pc` advances by exactly 2.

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

As R0001-R0178: all acceptance criteria satisfied, validation evidence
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

Not prescribed by this document. The natural candidate is `OR.B/W
Dn,(An)` — Address Register Indirect's own byte/word write wave,
mirroring AND's own R0147 establishment pattern. Completing it would
close OR's own Address Register Indirect mechanism entirely — every
size, both directions. The choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0179_CPU_Or_Address_Register_Indirect_Byte_Word/
    ├── R0179_CPU_Or_Address_Register_Indirect_Byte_Word.md   (this document)
    ├── specs/
    │   ├── or_ai_dn_semantics_bw.md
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
