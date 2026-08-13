# Release R0060
## CPU Add: Address Register Indirect Write

**Release ID:** R0060
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0060 decodes and executes `ADD.L Dn,(An)` — R0059's own write-
direction mirror, but NOT a plain overwrite the way every one of
MOVE's own ten write-direction mechanisms was. Verified via Musashi's
own C decode logic (`M68KMAKE_OP(add, 32, re, .)`) that this is a
genuine READ-MODIFY-WRITE: the destination Memory value is read,
added to Dn (which is never itself modified), and the sum written
back — the first read-modify-write pattern in this project's own
history.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
reusing ADD's own `0xF1F8` MASK shape with the opmode field changed
from `010` to `110`. `AM_CPU_OPCODE_ADD_L_DN_AI_MATCH = 0xD190`.

**No new ADR is introduced** — the 55th consecutive Release reaching
this determination, despite the genuinely new read-modify-write
handler shape. Full reasoning in `docs/README.md`.

The key methodological point: it would have been easy to assume this
Release "mirrors" R0059 the way every MOVE write-direction Release
mirrored its own read direction — but the actual semantic was checked
via Musashi's own C source before writing any code, not assumed.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059+R0060 joint ownership), with 24 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the second consecutive Release to leave it
untouched.

All 24 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads the
32-bit value at the address held in an address register, adds a
source Dn to it, writes the sum back to that same address, and sets
N/Z/V/C/X per ADD's own already-proven formula — correctly advancing
`pc` by 2 and leaving both `cpu` and Memory completely unmodified on
either possible failure.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_L_DN_AI_MASK`/`MATCH` — public constants, reusing
  ADD's own `0xF1F8` MASK shape
- `handle_add_l_dn_ai` — one new private handler, a genuine read-
  modify-write reusing `read_address_register`, `am_memory_read32`,
  `am_memory_write32`, and R0010's own CCR formula, all unchanged
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 24 new tests / 50 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.B/W (An),Dn` / `Dn,(An)` (byte/word waves)
- Every other addressing mode for ADD
- SUB/CMP/AND/OR/EOR's own `<ea>` support
- Every other non-MOVE instruction family's own addressing-mode
  support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0004 (frozen) — `am_memory_read32`/`am_memory_write32`. R0010
(frozen) — the ADD.L CCR formula, reused unchanged. R0025 (frozen) —
`read_address_register`, reused unchanged. R0059 (frozen) — the
opmode-based non-collision reasoning, extended to a third opmode
value.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Musashi's own opcode-table source (`m68k_in.c`) — the `add 32 re .`
  row
- Musashi's own CPU core source (`m68k_in.c`'s own
  `M68KMAKE_OP(add, 32, re, .)`) — fetched directly to resolve the
  read-modify-write question

---

# 7. Outputs

- One new table entry correctly decoding `ADD.L Dn,(An)`, including
  correct `pc+=2` advancement
- `tests/machine/test_cpu_add.c` extended with 24 new tests / 50 new
  checks (233 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- Confirmation that ADD's own write direction is a genuine read-
  modify-write — a foundational finding for SUB/AND/OR's own future
  write-direction Releases

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_L_DN_AI opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_dn_ai, 1 table row)

tests/machine/
    test_cpu_add.c   (extended: add_l_dn_ai_opcode() helper,
                       24 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0060 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (233 checks, including R0010's/
  R0013's/R0059's own 183 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0060 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the read-modify-write fact is confirmed via a dedicated test (the
  OLD Memory value is read and added, not overwritten);
- the source register is confirmed unchanged;
- a full four-quadrant V/C boundary matrix is confirmed with operand
  roles swapped;
- A7-as-destination-address is confirmed in both privilege modes;
- MOVE.L Dn,(An)'s own real opcode is re-confirmed to still perform a
  plain overwrite, unaffected by this Release's own new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0059's checks, `test_cpu_add`'s extended 233-check
suite, and the static allocation check — all passing. Given
`ADD.L D1,(A0)` with `A0` holding an address whose 32-bit Memory
content is `7` and `D1` holding `5`, that Memory location becomes `12`
(D1 stays `5`) and `pc` advances by exactly 2.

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

As R0001-R0059: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ADD.B/W byte/word waves. Every other addressing mode for ADD.
SUB/CMP/AND/OR/EOR's own `<ea>` support. Every other non-MOVE
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `ADD.B/W
(An),Dn`/`Dn,(An)` (the byte/word waves, mirroring R0027/R0028's own
pattern, with the read-modify-write finding re-confirmed at narrower
widths). The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0059:

```
releases/
└── R0060_CPU_Add_Address_Register_Indirect_Write/
    ├── R0060_CPU_Add_Address_Register_Indirect_Write.md   (this document)
    ├── specs/
    │   ├── add_dn_ai_semantics.md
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
