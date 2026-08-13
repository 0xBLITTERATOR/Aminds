# Release R0062
## CPU Add: Address Register Indirect Write Byte/Word

**Release ID:** R0062
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0062 decodes and executes `ADD.B Dn,(An)` and `ADD.W Dn,(An)` —
R0060's own byte/word second wave for the write (read-modify-write)
direction, mirroring R0026->R0028's own analogous pattern for MOVE.
This closes ADD's own plain Address Register Indirect matrix
completely — all three sizes, both directions — the FIRST ADD
addressing-mode mechanism to reach that state.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
reusing ADD's own `0xF1F8` MASK shape with the opmode field changed
from `110` to `100`/`101`. `AM_CPU_OPCODE_ADD_B_DN_AI_MATCH = 0xD110`,
`AM_CPU_OPCODE_ADD_W_DN_AI_MATCH = 0xD150`.

**No new ADR is introduced** — the 57th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

Re-confirmed, not assumed, that R0060's own read-modify-write finding
holds unchanged at narrower widths — checked via Musashi's own C
decode logic that both forms use direct narrow read/write pairs, not
a wider operation masked down.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059+R0060+R0061+R0062 joint ownership), with 40 new tests.
`tests/machine/test_cpu_move.c` remains unmodified — the fourth
consecutive Release to leave it untouched.

All 40 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte, word) that
read the destination's own current narrow value, add a source Dn to
it, write the sum back to that same address, and set N/Z/V/C/X per
ADD's own already-proven formula — correctly advancing `pc` by 2 and
leaving both `cpu` and Memory completely unmodified on either possible
failure, at each size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_B_DN_AI_MASK`/`MATCH` and
  `AM_CPU_OPCODE_ADD_W_DN_AI_MASK`/`MATCH` — public constants
- `handle_add_b_dn_ai`, `handle_add_w_dn_ai` — two new private
  handlers, genuine read-modify-writes reusing
  `read_address_register`, `am_memory_read8`/`write8`/`read16`/
  `write16`, and R0013's own CCR formula, all unchanged
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 40 new tests / 87 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- Every other addressing mode for ADD (postincrement, predecrement,
  displacement, indexed, absolute short/long, PC-relative
  displacement/indexed, immediate)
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

R0013 (frozen) — the byte/word ADD CCR formula, reused unchanged.
R0025/R0028 (frozen) — `read_address_register`, `am_memory_write8`/
`write16`, reused unchanged. R0060 (frozen) — the read-modify-write
handler shape, reused and re-verified at narrower widths.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Musashi's own opcode-table source (`m68k_in.c`) — the `add 8 re .` /
  `add 16 re .` rows
- Musashi's own CPU core source — `M68KMAKE_OP(add, 8, re, .)` /
  `add, 16, re, .`, fetched to re-confirm the read-modify-write fact

---

# 7. Outputs

- Two new table entries correctly decoding `ADD.B Dn,(An)` and
  `ADD.W Dn,(An)`, including correct `pc+=2` advancement
- `tests/machine/test_cpu_add.c` extended with 40 new tests / 87 new
  checks (404 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own plain Address Register Indirect matrix now 100% COMPLETE

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_B_DN_AI / ADD_W_DN_AI opcode constants)

src/machine/
    am_cpu.c      (add handle_add_b_dn_ai, handle_add_w_dn_ai, 2 table rows)

tests/machine/
    test_cpu_add.c   (extended: add_b_dn_ai_opcode()/add_w_dn_ai_opcode()
                       helpers, 40 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0062 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (404 checks, including R0010's/
  R0013's/R0059's/R0060's/R0061's own 317 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0062 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the read-modify-write fact is confirmed via a dedicated test at each
  size;
- a full four-quadrant V/C boundary matrix is confirmed at each size
  with operand roles swapped;
- A7-as-destination-address is confirmed in both privilege modes, at
  each size;
- ADD's own plain Address Register Indirect matrix is confirmed 100%
  complete.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0061's checks, `test_cpu_add`'s extended 404-check
suite, and the static allocation check — all passing. Given
`ADD.B D1,(A0)` with `A0` holding an address whose byte content is `7`
and `D1` holding `5` (in its own low byte), that Memory location
becomes `12` (D1 stays `5`) and `pc` advances by exactly 2.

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

As R0001-R0061: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other addressing mode for ADD. SUB/CMP/AND/OR/EOR's own `<ea>`
support. Every other non-MOVE instruction family's own addressing-mode
support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. With ADD's own plain Address
Register Indirect matrix now fully complete, the natural candidate is
`ADD.L (An)+,Dn` (postincrement, the second ADD addressing-mode
mechanism, mirroring MOVE's own R0029). The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0061:

```
releases/
└── R0062_CPU_Add_Address_Register_Indirect_Write_Byte_Word/
    ├── R0062_CPU_Add_Address_Register_Indirect_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── add_dn_ai_semantics_bw.md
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
