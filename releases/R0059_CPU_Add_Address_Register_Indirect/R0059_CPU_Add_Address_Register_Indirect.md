# Release R0059
## CPU Add: Address Register Indirect

**Release ID:** R0059
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0059 decodes and executes `ADD.L (An),Dn` — the CPU Architecture
milestone's FIRST non-MOVE addressing-mode instruction, opening the
milestone's next phase now that MOVE's own addressing-mode surface is
100% complete (R0025-R0058, 34 consecutive Releases). It reuses
MOVE's own R0025 address-computation machinery
(`read_address_register`, `am_memory_read32`) completely unchanged for
the source operand, combined with R0010's own already-proven ADD.L
Dn,Dn CCR formula (genuine V/C, X mirroring C) unchanged.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
reusing ADD.L Dn,Dn's own exact MASK shape (`0xF1F8`) with only the
effective-address mode field changed. `AM_CPU_OPCODE_ADD_L_AI_DN_MATCH
= 0xD090` (from `0xD080`, changing bits 5-3: `000` -> `010`).

**No new ADR is introduced** — the 54th consecutive Release reaching
this determination, now confirmed across a MNEMONIC boundary for the
first time, not just a direction/size boundary within one mnemonic.
Full reasoning in `docs/README.md`.

The key open question this Release resolved — does a data-dependent
CCR formula (proven only for two register operands, R0010) compose
correctly with a Memory-sourced operand? — was confirmed via a full
four-quadrant V/C boundary matrix, not assumed.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059 joint ownership), with 20 new tests. `tests/machine/test_cpu_move.c`
is **NOT modified** — the first Release since R0008 to leave it
untouched, confirming MOVE's own address-computation helpers are
genuinely reusable outside MOVE's own file.

One test-authoring bug was caught and fixed during Gate 4 (not a
production bug): a missing `cpu.pc` assignment in one test — see
`specs/validation_strategy.md` for detail.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads a 32-bit
value from the address held in an address register, adds it to a
destination Dn, and sets N/Z/V/C/X per ADD.L's own already-proven
formula — correctly advancing `pc` by 2 and leaving `cpu` completely
unmodified on the single possible read failure.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_L_AI_DN_MASK`/`MATCH` — public constants, reusing
  ADD.L Dn,Dn's own `0xF1F8` MASK shape
- `handle_add_l_ai_dn` — one new private handler, reusing
  `read_address_register`, `am_memory_read32`, and R0010's own CCR
  formula, all unchanged
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 20 new tests / 44 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.L Dn,(An)` (write direction) — deferred to R0060
- `ADD.B/W (An),Dn` / `Dn,(An)` (byte/word waves)
- Every other addressing mode for ADD (postincrement, predecrement,
  displacement, indexed, absolute short/long, PC-relative
  displacement/indexed, immediate)
- SUB/CMP/AND/OR/EOR's own `<ea>` support — deferred until ADD's own
  full addressing-mode matrix is complete, per the sequencing decision
  in `CPU_MILESTONE_STATE.md`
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

R0004 (frozen) — `am_memory_read32`. R0010 (frozen) — the ADD.L Dn,Dn
CCR formula, reused unchanged, and the `0xF1F8` MASK shape / ADDA
non-hazard finding, re-confirmed at the new ea-mode value. R0025
(frozen) — `read_address_register`, reused unchanged at a genuinely
new (non-MOVE) call site.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Musashi's own opcode-table source (`m68k_in.c`) — the `add 32 er .`
  general catch-all row

---

# 7. Outputs

- One new table entry correctly decoding `ADD.L (An),Dn`, including
  correct `pc+=2` advancement and re-confirmed ADDA non-collision
- `tests/machine/test_cpu_add.c` extended with 20 new tests / 44 new
  checks (183 total in this suite)
- `tests/machine/test_cpu_move.c` and all seventeen other prior test
  files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- Confirmation that MOVE's own address-computation machinery composes
  cleanly with a different mnemonic's own CCR formula — the
  foundational finding for the milestone's entire next phase

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_L_AI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_ai_dn, 1 table row)

tests/machine/
    test_cpu_add.c   (extended: add_l_ai_opcode() helper,
                       20 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`tests/machine/test_cpu_move.c`, and all seventeen other pre-R0059
test files are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0059 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (183 checks, including R0010's/
  R0013's own 139 unchanged) passes;
- all nineteen other prior test suites (including `test_cpu_move`)
  continue to pass unchanged;
- `git diff --stat` on all other pre-R0059 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the source read failure is confirmed to leave `cpu` completely
  unmodified;
- a full four-quadrant V/C boundary matrix and X-mirrors-C are
  confirmed with a Memory-sourced operand;
- A7-as-base is confirmed in both user and supervisor mode;
- ADDA.L's own opmode-111 exclusion is re-confirmed at the new
  ea-mode value;
- R0010's own already-frozen `ADD.L Dn,Dn` is confirmed to still
  decode to its own real effect, unaffected by this Release's own new
  row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0058's checks, `test_cpu_add`'s extended 183-check
suite, and the static allocation check — all passing. Given
`ADD.L (A0),D1` with `A0` holding an address whose 32-bit Memory
content is `7` and `D1` holding `5`, `D1` becomes `12` and `pc`
advances by exactly 2.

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

As R0001-R0058: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ADD.L Dn,(An) (write direction, deferred to R0060). ADD.B/W byte/word
waves. Every other addressing mode for ADD. SUB/CMP/AND/OR/EOR's own
`<ea>` support. Every other non-MOVE instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`ADD.L Dn,(An)` (R0060, the write-direction mirror, mirroring
R0025->R0026's own exact pattern) — continuing to build out ADD's own
full addressing-mode matrix before moving to any other non-MOVE
mnemonic, per the sequencing decision in `CPU_MILESTONE_STATE.md`. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0058:

```
releases/
└── R0059_CPU_Add_Address_Register_Indirect/
    ├── R0059_CPU_Add_Address_Register_Indirect.md   (this document)
    ├── specs/
    │   ├── add_ai_dn_semantics.md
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
