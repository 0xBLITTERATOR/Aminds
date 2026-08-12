# Release R0048
## CPU Move: Absolute Short Write Byte/Word

**Release ID:** R0048
**Status:** FROZEN (2026-08-12 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0048 decodes and executes `MOVE.B Dn,(xxx).W` and `MOVE.W Dn,(xxx).W`
— R0046's own byte/word second wave for the write direction, mirroring
R0026->R0028/R0038->R0040/R0042->R0044's own analogous patterns.
Completing this closes the FULL read/write x byte/word/long matrix
for Absolute Short addressing — the SIXTH addressing-mode mechanism in
this project to reach that state.

The write-address computation is byte-for-byte identical to R0046's
own: sign-extend(16-bit extension word) to 32 bits, reused unchanged,
with only the source value's own width and narrowing differing by
size.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
reusing R0046's own exact MASK shape (`0xFFF8`) with only the size
field substituted. `AM_CPU_OPCODE_MOVE_B_DN_AW_MATCH = 0x11C0`,
`AM_CPU_OPCODE_MOVE_W_DN_AW_MATCH = 0x31C0` (from R0046's own
`0x21C0`).

**No new ADR is introduced** — the 43rd consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

This Release re-confirms, rather than assumes, that this specific
direction/width combination introduces no new machinery — checking the
actual facts (`am_memory_write8` already exists since R0028; no A7
exception applies since there's no register operand at all) rather
than pattern-matching R0040's/R0044's own "no new mechanism"
conclusions, each reached for a DIFFERENT mechanism.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0047+R0048 joint ownership), with 42 new tests
including the project's FIRST five-sibling non-collision proof against
the byte/word-WRITE sibling set (R0028/R0032/R0036/R0040/R0044) — a
FOURTH distinct sibling set for this one mechanism (after R0045's
`.L`-read, R0046's `.L`-write, R0047's byte/word-read).

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte, word) that
read a 16-bit extension word, sign-extend it to a 32-bit write
address with no register of any kind, write a narrow value from a
source Dn to that address — correctly advancing `pc` by 4 and leaving
`cpu` AND `memory` completely unmodified on either of the two possible
failures, at each size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_B_DN_AW_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_DN_AW_MASK`/`MATCH` — public constants,
  reusing R0046's own `0xFFF8` MASK shape
- `handle_move_b_dn_aw`, `handle_move_w_dn_aw` — two new private
  handlers, reusing `am_memory_write8`/`write16` unchanged (no new
  helper, no new Memory primitive, no register-access call at all)
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 42 new tests / 82 new checks added
  to `tests/machine/test_cpu_move.c` (extended, not forked)

### Excluded

- Absolute long addressing, PC-relative addressing (`(d16,PC)`,
  `(d8,PC,Xn)`), and immediate addressing — the other four mode-111
  sub-forms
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

R0004 (frozen) — `am_memory_write8`/`write16`. R0009 (frozen) — the
narrow-value-extraction half of the two-sided partial-width idiom.
R0028 (frozen) — `am_memory_write8`, reused unchanged, and the
byte/word-write sibling row this Release's own non-collision tests
check against. R0032/R0036/R0040/R0044 (frozen) — the four additional
sibling rows. R0046 (frozen) — the sign-extend-then-use-as-write-
address computation, reused byte-for-byte unchanged, and the `0xFFF8`
MASK shape reused with only the size field substituted.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — Absolute Short
  Addressing mode's own sign-extension behavior, reused from R0045/
  R0046
- Direct size-marker substitution applied to R0046's own already-
  verified `0x21C0` MATCH

---

# 7. Outputs

- Two new table entries correctly decoding `MOVE.B Dn,(xxx).W` and
  `MOVE.W Dn,(xxx).W`, including correct sign-extension of the 16-bit
  absolute address, correct `pc+=4` advancement, and a five-sibling
  non-collision proof per size
- `tests/machine/test_cpu_move.c` extended with 42 new tests / 82 new
  checks (1547 total in this suite)
- All nineteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- Absolute Short addressing's own FULL read/write x byte/word/long
  matrix, now complete

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_B_DN_AW / MOVE_W_DN_AW opcode constants)

src/machine/
    am_cpu.c      (add handle_move_b_dn_aw, handle_move_w_dn_aw, 2 table rows)

tests/machine/
    test_cpu_move.c   (extended: move_b_dn_aw_opcode()/move_w_dn_aw_opcode()
                        helpers, 42 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all nineteen other pre-R0048 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0048 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (1547 checks, including R0008's
  through R0047's own 1465 unchanged) passes;
- all nineteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all nineteen other pre-R0048 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- **sign-extension is re-confirmed at both byte and word size on the
  write side** via directed failure;
- both independent failure points are confirmed (extension-word read,
  effective-address write), each leaving `cpu` AND `memory` completely
  unmodified, at each size;
- R0028's own already-frozen `MOVE.B/W Dn,(An)`, R0032's own
  already-frozen `MOVE.B/W Dn,(An)+`, R0036's own already-frozen
  `MOVE.B/W Dn,-(An)`, R0040's own already-frozen
  `MOVE.B/W Dn,(d16,An)`, and R0044's own already-frozen
  `MOVE.B/W Dn,(d8,An,Xn)` are ALL FIVE confirmed to still decode to
  their own real effects, unaffected by this Release's own two new
  rows, at each size.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0047's checks, `test_cpu_move`'s extended 1547-check
suite, and the static allocation check — all passing. Given
`MOVE.B D2,($0100).W` with `D2`'s own low byte `0xAB`, the byte value
`0xAB` is stored at address `0x00000100` and `pc` advances by exactly
4.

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

As R0001-R0047: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Absolute long, PC-relative, and immediate addressing modes. JMP, JSR.
Any other memory-addressing-mode form of anything. No odd-address
checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. With Absolute Short addressing now
fully complete, natural candidates: Absolute Long addressing (mode
111/001, a natural sibling reusing this mechanism's own no-register-
operand shape at a wider, two-extension-word address); or beginning
PC-relative addressing. The choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0047:

```
releases/
└── R0048_CPU_Move_Absolute_Short_Write_Byte_Word/
    ├── R0048_CPU_Move_Absolute_Short_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── move_dn_aw_semantics_bw.md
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
