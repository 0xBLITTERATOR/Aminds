# Release R0061
## CPU Add: Address Register Indirect Byte/Word

**Release ID:** R0061
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0061 decodes and executes `ADD.B (An),Dn` and `ADD.W (An),Dn` —
R0059's own byte/word second wave for the read direction, mirroring
R0025->R0027's own analogous pattern for MOVE.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
reusing ADD's own `0xF1F8` MASK shape with the opmode field changed to
`000`/`001`. `AM_CPU_OPCODE_ADD_B_AI_DN_MATCH = 0xD010`,
`AM_CPU_OPCODE_ADD_W_AI_DN_MATCH = 0xD050`.

**No new ADR is introduced** — the 56th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

Re-confirmed, not assumed, that this byte/word wave introduces no new
mechanism: `am_memory_read8`/`read16` already exist, no A7 exception
applies to Address Register Indirect for any mnemonic, and Musashi's
own C decode logic confirms a genuine narrow read (not a wider read
masked down, unlike R0058's own Immediate byte quirk).

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059+R0060+R0061 joint ownership), with 40 new tests.
`tests/machine/test_cpu_move.c` remains unmodified — the third
consecutive Release to leave it untouched.

One test-authoring bug was caught and fixed during Gate 4 (not a
production bug): both repeated-N-times tests initially asserted the
wrong final accumulator value — see `specs/validation_strategy.md`
for detail.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte, word) that
read a narrow value from the address held in an address register, add
it to a destination Dn (preserving its own stale upper bits), and set
N/Z/V/C/X per ADD's own already-proven byte/word formula — correctly
advancing `pc` by 2 and leaving `cpu` completely unmodified on the
single possible read failure, at each size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_B_AI_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_ADD_W_AI_DN_MASK`/`MATCH` — public constants
- `handle_add_b_ai_dn`, `handle_add_w_ai_dn` — two new private
  handlers, reusing `read_address_register`, `am_memory_read8`/
  `read16`, and R0013's own byte/word CCR formula, all unchanged
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 40 new tests / 84 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.B/W Dn,(An)` (write direction, read-modify-write) — deferred
  to R0062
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

R0013 (frozen) — the byte/word ADD CCR formula, reused unchanged.
R0025/R0027 (frozen) — `read_address_register`, `am_memory_read8`/
`read16`, reused unchanged. R0059 (frozen) — the `0xF1F8` MASK shape
and opmode-based derivation pattern.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Musashi's own opcode-table source (`m68k_in.c`) — the `add 8 er .` /
  `add 16 er .` rows
- Musashi's own CPU core source — `M68KMAKE_OP(add, 8, er, .)` /
  `add, 16, er, .`, fetched to confirm the narrow-read fact

---

# 7. Outputs

- Two new table entries correctly decoding `ADD.B (An),Dn` and
  `ADD.W (An),Dn`, including correct `pc+=2` advancement
- `tests/machine/test_cpu_add.c` extended with 40 new tests / 84 new
  checks (317 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_B_AI_DN / ADD_W_AI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_add_b_ai_dn, handle_add_w_ai_dn, 2 table rows)

tests/machine/
    test_cpu_add.c   (extended: add_b_ai_opcode()/add_w_ai_opcode()
                       helpers, 40 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0061 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (317 checks, including R0010's/
  R0013's/R0059's/R0060's own 233 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0061 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- a full four-quadrant V/C boundary matrix is confirmed at each size;
- A7-as-base is confirmed in both privilege modes, at each size;
- R0059's own already-frozen `ADD.L (An),Dn` and R0013's own already-
  frozen `ADD.B/W Dn,Dn` are confirmed to still decode to their own
  real effects, unaffected by this Release's own two new rows.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0060's checks, `test_cpu_add`'s extended 317-check
suite, and the static allocation check — all passing. Given
`ADD.B (A0),D1` with `A0` holding an address whose byte content is
`7` and `D1` holding `5` (in its own low byte), `D1`'s own low byte
becomes `12` (upper bits preserved) and `pc` advances by exactly 2.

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

As R0001-R0060: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ADD.B/W Dn,(An) (write direction, deferred to R0062). Every other
addressing mode for ADD. SUB/CMP/AND/OR/EOR's own `<ea>` support.
Every other non-MOVE instruction family's own addressing-mode
support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `ADD.B/W
Dn,(An)` (R0062, the byte/word write-direction wave, mirroring
R0026->R0028's own pattern, with R0060's own read-modify-write finding
re-confirmed at narrower widths). The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0060:

```
releases/
└── R0061_CPU_Add_Address_Register_Indirect_Byte_Word/
    ├── R0061_CPU_Add_Address_Register_Indirect_Byte_Word.md   (this document)
    ├── specs/
    │   ├── add_ai_dn_semantics_bw.md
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
