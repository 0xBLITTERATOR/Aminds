# Release R0045
## CPU Move: Absolute Short

**Release ID:** R0045
**Status:** FROZEN (2026-08-12 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0045 decodes and executes `MOVE.L (xxx).W,Dn` — the project's SIXTH
addressing-mode mechanism, Absolute Short, MC68000 mode 111 with
register-field sub-selector 000. Establishes the mechanism first at
`.L` size, read direction, mirroring
R0025/R0029/R0033/R0037/R0041's own "establish the mechanism first"
pattern for every prior mechanism.

The effective address is the sign-extended 16-bit absolute address
held in a single extension word — the project's FIRST addressing-mode
handler with no register operand contributing to its own address
computation at all.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
but with a genuinely new MASK shape. Every prior addressing-mode row
wildcarded its own low 3 bits as a register field (`0xF1F8`); this
Release's own low 3 bits are a FIXED sub-mode selector distinguishing
absolute short from the other four mode-111 sub-forms (absolute long,
PC-relative displacement, PC-relative indexed, immediate), giving
`AM_CPU_OPCODE_MOVE_L_AW_DN_MASK = 0xF1FF`,
`AM_CPU_OPCODE_MOVE_L_AW_DN_MATCH = 0x2038`. Verified two independent
ways: direct bit construction from the field layout, and decoding
Musashi's own raw opcode-table row `move 32 aw d` (the explicitly-
named WRITE-direction row, decoding to `0x21C0` and independently
confirming this Release's own read-direction field positions).

**No new ADR is introduced** — the 40th consecutive Release reaching
this determination, reasoned fresh despite the new MASK shape. Full
reasoning in `docs/README.md`: a new numeric MASK value is a new
instance of ADR-0007's own existing parameter space, not a new
dispatch mechanism; the absence of a register-based address term is
instruction semantics, not an architectural boundary change.

Sign-extension of the 16-bit extension word to a 32-bit address is
verified via the established directed-failure idiom (R0041): an
extension word with its own top bit set must produce an out-of-range
address and a failed read.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0044+R0045 joint ownership), with 21 new tests
including the project's FIRST five-sibling non-collision proof
(against R0025's plain indirect, R0029's postincrement, R0033's
predecrement, R0037's displacement `.L` read, and R0041's indexed `.L`
read rows).

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 16-bit
extension word, sign-extends it to a 32-bit effective address with no
register addend of any kind, fetches a long value from that address
into a destination Dn — correctly advancing `pc` by 4 and leaving
`cpu` completely unmodified on either of the two possible read
failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_AW_DN_MASK`/`MATCH` — public constants, the
  project's first `0xF1FF`-shaped mask
- `handle_move_l_aw_dn` — one new private handler, reusing
  `am_memory_read16`/`read32` unchanged (no new helper, no new Memory
  primitive, and — unlike every prior addressing-mode handler — no
  call to `read_address_register` at all)
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 21 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including a
  sign-extension directed-failure test and a five-sibling non-
  collision proof

### Excluded

- `MOVE.L Dn,(xxx).W` (the write direction)
- `MOVE.B/W (xxx).W,Dn` and `MOVE.B/W Dn,(xxx).W` (the byte/word
  waves, both directions)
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

R0004 (frozen) — `am_memory_read16`/`read32`. R0020 (frozen) — the
sign-extend-then-use-as-address idiom, reused here with zero
register-addend terms. R0025 (frozen) — the `0x2010` base MATCH this
Release's own encoding is structurally related to. R0027 (frozen) —
the ground-truth citation-precision discipline reapplied. R0029/R0033/
R0037/R0041 (frozen) — the four additional sibling rows this
Release's own non-collision tests check against; R0037 specifically
for the extension-word-read-then-effective-address-read two-step
discipline, reused unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — Absolute Short
  Addressing mode's own sign-extension behavior
- Musashi's own opcode-table source (`m68k_in.c`) — the `move 32 aw d`
  row
- Direct bit-field construction from the MC68000 mode-111 sub-form
  layout

---

# 7. Outputs

- One new table entry correctly decoding `MOVE.L (xxx).W,Dn`,
  including correct sign-extension of the 16-bit absolute address,
  correct `pc+=4` advancement, and a five-sibling non-collision proof
- `tests/machine/test_cpu_move.c` extended with 21 new checks (1343
  total in this suite)
- All nineteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_AW_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_move_l_aw_dn, 1 table row)

tests/machine/
    test_cpu_move.c   (extended: move_l_aw_opcode() helper, 21 new
                        test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all nineteen other pre-R0045 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0045 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (1343 checks, including R0008's
  through R0044's own 1322 unchanged) passes;
- all nineteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all nineteen other pre-R0045 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- **sign-extension is confirmed via directed failure**: an extension
  word with its own top bit set (`0x8000`) produces an out-of-range
  address and a failed read, proving sign- rather than zero-extension;
- both independent failure points are confirmed (extension-word read,
  effective-address read), each leaving `cpu` completely unmodified;
- R0025's own already-frozen `MOVE.L (An),Dn`, R0029's own
  already-frozen `MOVE.L (An)+,Dn`, R0033's own already-frozen
  `MOVE.L -(An),Dn`, R0037's own already-frozen `MOVE.L (d16,An),Dn`,
  and R0041's own already-frozen `MOVE.L (d8,An,Xn),Dn` are ALL FIVE
  confirmed to still decode to their own real effects, unaffected by
  this Release's own new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0044's checks, `test_cpu_move`'s extended 1343-check
suite, and the static allocation check — all passing. Given
`MOVE.L ($0100).W,D2` with the long value `0x12345678` stored at
address `0x00000100`, `D2` becomes `0x12345678` and `pc` advances by
exactly 4.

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

As R0001-R0044: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.L Dn,(xxx).W (write direction). MOVE.B/W (xxx).W,Dn /
Dn,(xxx).W (byte/word waves). Absolute long, PC-relative, and
immediate addressing modes. JMP, JSR. Any other memory-addressing-mode
form of anything. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.L
Dn,(xxx).W` (the write direction, mirroring R0025→R0026's own
pattern); `MOVE.B/W (xxx).W,Dn` (the byte/word read wave); or
beginning Absolute Long addressing (a natural sibling, reusing this
Release's own no-register-operand shape at a wider extension word).
The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0044:

```
releases/
└── R0045_CPU_Move_Absolute_Short/
    ├── R0045_CPU_Move_Absolute_Short.md   (this document)
    ├── specs/
    │   ├── move_aw_dn_semantics.md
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
