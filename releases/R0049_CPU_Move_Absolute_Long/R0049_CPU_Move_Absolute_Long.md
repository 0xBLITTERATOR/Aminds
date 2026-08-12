# Release R0049
## CPU Move: Absolute Long

**Release ID:** R0049
**Status:** FROZEN (2026-08-12 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0049 decodes and executes `MOVE.L (xxx).L,Dn` — the project's
SEVENTH addressing-mode mechanism, Absolute Long, MC68000 mode 111
with register-field sub-selector 001. Establishes the mechanism first
at `.L` size, read direction, mirroring every prior mechanism's own
"establish first" pattern.

The effective address is the full 32-bit value formed by two
consecutive extension words, read with a single `am_memory_read32`
call — no register operand, no sign-extension.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
reusing R0045's own exact `0xF1FF` MASK shape with only the MATCH's
own low 3 bits changed from `000` to `001`. `MATCH = 0x2039`, verified
two ways: direct bit construction, and decoding Musashi's own raw
opcode-table row `move 32 al d` (the explicitly-named WRITE-direction
row, decoding to `0x23C0`, independently confirming this Release's own
field-position derivation).

**No new ADR is introduced** — the 44th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

A genuinely new fact was discovered and verified during Gate 0:
`am_memory_read32` already reads its own four bytes most-significant-
byte-first, exactly matching the real MC68000's own big-endian
instruction-stream word order for a value spanning two extension
words — so a SINGLE `am_memory_read32` call at `pc+2` correctly forms
the address, with no manual word-order assembly needed. This means the
handler has only TWO fallible operations (not three, as an initial
speculation recorded in `CPU_MILESTONE_STATE.md` before this Release's
own Gate 0 assumed).

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0048+R0049 joint ownership), with 21 new tests
including the project's FIRST six-sibling non-collision proof (against
R0025/R0029/R0033/R0037/R0041's own `.L`-read rows, plus R0045's own
now-real Absolute Short row).

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 32-bit
absolute address in one Memory access, fetches a long value from that
address into a destination Dn — correctly advancing `pc` by 6 and
leaving `cpu` completely unmodified on either of the two possible read
failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_AL_DN_MASK`/`MATCH` — public constants
- `handle_move_l_al_dn` — one new private handler, reusing
  `am_memory_read32` unchanged (no new helper, no new Memory
  primitive, no `read_address_register` call)
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 21 new tests added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including a
  no-sign-extension confirmation test and a six-sibling non-collision
  proof

### Excluded

- `MOVE.L Dn,(xxx).L` (the write direction)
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

R0004 (frozen) — `am_memory_read32`, reused unchanged, its own
existing big-endian byte order confirmed to match the real MC68000's
own instruction-stream convention. R0025/R0029/R0033/R0037/R0041/R0045
(frozen) — the six sibling rows this Release's own non-collision tests
check against. R0045 (frozen) — the no-register-operand addressing
shape this Release reuses at a wider extension-word span.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — Absolute Long
  Addressing mode's own two-extension-word address formation
- Musashi's own opcode-table source (`m68k_in.c`) — the `move 32 al d`
  row and the general `move 32 d .` catch-all's own legend
- `am_memory.c`'s own existing `am_memory_read32` implementation,
  inspected directly to confirm its byte order

---

# 7. Outputs

- One new table entry correctly decoding `MOVE.L (xxx).L,Dn`,
  including correct 32-bit address formation, correct `pc+=6`
  advancement, and a six-sibling non-collision proof
- `tests/machine/test_cpu_move.c` extended with 21 new tests (1588
  total in this suite)
- All nineteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_AL_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_move_l_al_dn, 1 table row)

tests/machine/
    test_cpu_move.c   (extended: move_l_al_opcode() helper, 21 new
                        test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all nineteen other pre-R0049 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0049 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (1588 checks, including R0008's
  through R0048's own 1547 unchanged) passes;
- all nineteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all nineteen other pre-R0049 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- **no sign-extension is confirmed**: a 32-bit extension-word value
  with its own top bit set is used AS-IS as the address, not
  sign-extended;
- both independent failure points are confirmed (address-word read,
  effective-address read), each leaving `cpu` completely unmodified;
- R0025's own already-frozen `MOVE.L (An),Dn`, R0029's own
  already-frozen `MOVE.L (An)+,Dn`, R0033's own already-frozen
  `MOVE.L -(An),Dn`, R0037's own already-frozen `MOVE.L (d16,An),Dn`,
  R0041's own already-frozen `MOVE.L (d8,An,Xn),Dn`, and R0045's own
  already-frozen `MOVE.L (xxx).W,Dn` are ALL SIX confirmed to still
  decode to their own real effects, unaffected by this Release's own
  new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0048's checks, `test_cpu_move`'s extended 1588-check
suite, and the static allocation check — all passing. Given
`MOVE.L $00000100.L,D2` with the long value `0x12345678` stored at
address `0x00000100`, `D2` becomes `0x12345678` and `pc` advances by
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

As R0001-R0048: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.L Dn,(xxx).L (write direction). MOVE.B/W (xxx).L,Dn /
Dn,(xxx).L (byte/word waves). PC-relative and immediate addressing
modes. JMP, JSR. Any other memory-addressing-mode form of anything. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.L
Dn,(xxx).L` (the write direction, mirroring R0025→R0026's own
pattern); `MOVE.B/W (xxx).L,Dn` (the byte/word read wave); or
beginning PC-relative addressing. The choice is made by that Release's
own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0048:

```
releases/
└── R0049_CPU_Move_Absolute_Long/
    ├── R0049_CPU_Move_Absolute_Long.md   (this document)
    ├── specs/
    │   ├── move_al_dn_semantics.md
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
