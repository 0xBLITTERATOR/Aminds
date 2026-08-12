# Release R0050
## CPU Move: Absolute Long Write

**Release ID:** R0050
**Status:** FROZEN (2026-08-12 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0050 decodes and executes `MOVE.L Dn,(xxx).L` — the reverse direction
of R0049's own `MOVE.L (xxx).L,Dn`, completing the `.L`-size read/
write pair for Absolute Long addressing, mirroring
R0025->R0026/.../R0045->R0046's own exact "first vs mirror" pattern.

The write-address computation is byte-for-byte identical to R0049's
own: a single `am_memory_read32` call, reused unchanged, with no
sign-extension and no register operand.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
reusing R0046's own exact `0xFFF8` MASK shape with only the
destination sub-mode field changed from `000` to `001`.
`MATCH = 0x23C0`, verified by direct bit construction and reused from
R0049's own Gate 0 byproduct (Musashi's own explicitly-named
`move 32 al d` row), re-verified fresh rather than blindly copied.

**No new ADR is introduced** — the 45th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

No-sign-extension is re-verified on the write side via a positive
confirmation test, rather than assumed to transfer from R0049's own
read-side finding.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0049+R0050 joint ownership), with 21 new tests
including the project's FIRST six-sibling non-collision proof on the
WRITE side (against R0026/R0030/R0034/R0038/R0042/R0046's own
already-real write-direction rows).

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 32-bit
absolute address in one Memory access, writes a Dn's own long value to
that address — correctly advancing `pc` by 6 and leaving `cpu` AND
`memory` completely unmodified on either of the two possible failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_DN_AL_MASK`/`MATCH` — public constants,
  reusing R0046's own `0xFFF8` MASK shape
- `handle_move_l_dn_al` — one new private handler, reusing
  `am_memory_read32`/`write32` unchanged (no new helper, no new Memory
  primitive, no register-access call at all)
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 21 new tests added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including a
  no-sign-extension confirmation re-verified on the write side, and a
  six-sibling non-collision proof on the write side

### Excluded

- `MOVE.B/W (xxx).L,Dn` and `MOVE.B/W Dn,(xxx).L` (the byte/word
  waves, both directions)
- PC-relative addressing (`(d16,PC)`, `(d8,PC,Xn)`), and immediate
  addressing — the remaining mode-111 sub-forms
- JMP, JSR
- Any other memory-addressing-mode form of anything
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0004 (frozen) — `am_memory_read32`/`write32`. R0026 (frozen) — the
handler-initiated write-path discipline, reused unchanged. R0049
(frozen) — the single-32-bit-read address computation, reused
byte-for-byte unchanged for the write address, and the `0x23C0` MATCH
value already independently derived as a Gate 0 byproduct.
R0026/R0030/R0034/R0038/R0042/R0046 (frozen) — the six sibling rows
this Release's own non-collision tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Musashi's own opcode-table source (`m68k_in.c`) — the `move 32 al d`
  row, already fetched during R0049's own Gate 0, reused and
  re-verified here

---

# 7. Outputs

- One new table entry correctly decoding `MOVE.L Dn,(xxx).L`,
  including correct `pc+=6` advancement and a six-sibling non-
  collision proof on the write side
- `tests/machine/test_cpu_move.c` extended with 21 new tests (1631
  total in this suite)
- All nineteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_DN_AL opcode constants)

src/machine/
    am_cpu.c      (add handle_move_l_dn_al, 1 table row)

tests/machine/
    test_cpu_move.c   (extended: move_l_dn_al_opcode() helper, 21 new
                        test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all nineteen other pre-R0050 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0050 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (1631 checks, including R0008's
  through R0049's own 1588 unchanged) passes;
- all nineteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all nineteen other pre-R0050 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- **no sign-extension is re-confirmed on the write side**;
- both independent failure points are confirmed (address-word read,
  effective-address write), each leaving `cpu` AND `memory` completely
  unmodified;
- R0026's own already-frozen `MOVE.L Dn,(An)`, R0030's own
  already-frozen `MOVE.L Dn,(An)+`, R0034's own already-frozen
  `MOVE.L Dn,-(An)`, R0038's own already-frozen `MOVE.L Dn,(d16,An)`,
  R0042's own already-frozen `MOVE.L Dn,(d8,An,Xn)`, and R0046's own
  already-frozen `MOVE.L Dn,(xxx).W` are ALL SIX confirmed to still
  decode to their own real effects, unaffected by this Release's own
  new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0049's checks, `test_cpu_move`'s extended 1631-check
suite, and the static allocation check — all passing. Given
`MOVE.L D2,$00000100.L` with `D2 = 0x12345678`, the long value
`0x12345678` is stored at address `0x00000100` and `pc` advances by
exactly 6.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_move` (see Section 9)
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

As R0001-R0049: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W (xxx).L,Dn / Dn,(xxx).L (byte/word waves). PC-relative and
immediate addressing modes. JMP, JSR. Any other memory-addressing-mode
form of anything. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.B/W
(xxx).L,Dn` (the byte/word read wave, mirroring R0025->R0027's own
pattern); `MOVE.B/W Dn,(xxx).L` (the byte/word write wave); or
beginning PC-relative addressing. The choice is made by that Release's
own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0049:

```
releases/
└── R0050_CPU_Move_Absolute_Long_Write/
    ├── R0050_CPU_Move_Absolute_Long_Write.md   (this document)
    ├── specs/
    │   ├── move_dn_al_semantics.md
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
