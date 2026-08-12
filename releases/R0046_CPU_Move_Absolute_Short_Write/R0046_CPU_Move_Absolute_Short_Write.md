# Release R0046
## CPU Move: Absolute Short Write

**Release ID:** R0046
**Status:** FROZEN (2026-08-12 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0046 decodes and executes `MOVE.L Dn,(xxx).W` — the reverse direction
of R0045's own `MOVE.L (xxx).W,Dn`, completing the `.L`-size read/write
pair for Absolute Short addressing, mirroring
R0025->R0026/R0029->R0030/R0033->R0034/R0037->R0038/R0041->R0042's own
exact "first vs mirror" pattern.

The effective address is the sign-extended 16-bit absolute address
held in a single extension word — identical to R0045's own
computation, reused unchanged for the write address this time.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
but with a THIRD distinct MASK shape. R0045 wildcarded a destination
REGISTER field while fixing a source sub-mode selector (`0xF1FF`).
This Release fixes BOTH of the destination's own fields (bits 11-9 AND
bits 8-6, since Absolute Short as a destination has no register
operand to vary) while wildcarding a source REGISTER field instead,
giving `AM_CPU_OPCODE_MOVE_L_DN_AW_MASK = 0xFFF8` — the widest fixed
mask in the project so far. `AM_CPU_OPCODE_MOVE_L_DN_AW_MATCH =
0x21C0`, verified by direct bit construction and reused from R0045's
own Gate 0 byproduct (Musashi's own explicitly-named `move 32 aw d`
row), re-verified fresh rather than blindly copied.

**No new ADR is introduced** — the 41st consecutive Release reaching
this determination, reasoned fresh despite the new MASK shape. Full
reasoning in `docs/README.md`: a new numeric MASK value is a new
instance of ADR-0007's own existing parameter space, not a new
dispatch mechanism.

Sign-extension is re-verified on the write side via the established
directed-failure idiom, rather than assumed to transfer from R0045's
own read-side finding.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0045+R0046 joint ownership), with 21 new tests
including the project's FIRST five-sibling non-collision proof on the
WRITE side (against R0026's plain indirect, R0030's postincrement,
R0034's predecrement, R0038's displacement write, and R0042's indexed
write rows).

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 16-bit
extension word, sign-extends it to a 32-bit effective address with no
register of any kind on either side, writes a Dn's own long value to
that address — correctly advancing `pc` by 4 and leaving `cpu` AND
`memory` completely unmodified on either of the two possible failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_DN_AW_MASK`/`MATCH` — public constants, the
  project's third distinct MASK shape (`0xFFF8`)
- `handle_move_l_dn_aw` — one new private handler, reusing
  `am_memory_read16`/`write32` unchanged (no new helper, no new Memory
  primitive, no call to `read_address_register`/
  `write_address_register` on either side)
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 21 new tests / 42 new checks added
  to `tests/machine/test_cpu_move.c` (extended, not forked), including
  a sign-extension directed-failure test re-verified on the write
  side, and a five-sibling non-collision proof on the write side

### Excluded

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

R0004 (frozen) — `am_memory_read16`/`write32`. R0026 (frozen) — the
handler-initiated write-path discipline (compute value/address into
locals, attempt write, commit only on success), reused unchanged.
R0045 (frozen) — the sign-extend-then-use-as-address computation,
reused byte-for-byte unchanged for the write address, and the `0x21C0`
MATCH value already independently derived as a Gate 0 byproduct.
R0026/R0030/R0034/R0038/R0042 (frozen) — the five sibling rows this
Release's own non-collision tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — Absolute Short
  Addressing mode's own sign-extension behavior, reused from R0045
- Musashi's own opcode-table source (`m68k_in.c`) — the `move 32 aw d`
  row, already fetched during R0045's own Gate 0, reused and
  re-verified here
- Direct bit-field construction from the MC68000 mode-111 sub-form
  layout, applied to the destination side this time

---

# 7. Outputs

- One new table entry correctly decoding `MOVE.L Dn,(xxx).W`,
  including correct sign-extension of the 16-bit absolute address,
  correct `pc+=4` advancement, and a five-sibling non-collision proof
  on the write side
- `tests/machine/test_cpu_move.c` extended with 21 new tests / 42 new
  checks (1385 total in this suite)
- All nineteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_DN_AW opcode constants)

src/machine/
    am_cpu.c      (add handle_move_l_dn_aw, 1 table row)

tests/machine/
    test_cpu_move.c   (extended: move_l_dn_aw_opcode() helper, 21 new
                        test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all nineteen other pre-R0046 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0046 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (1385 checks, including R0008's
  through R0045's own 1343 unchanged) passes;
- all nineteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all nineteen other pre-R0046 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- **sign-extension is re-confirmed on the write side via directed
  failure**: an extension word with its own top bit set (`0x8000`)
  produces an out-of-range address and a failed write;
- both independent failure points are confirmed (extension-word read,
  effective-address write), each leaving `cpu` AND `memory` completely
  unmodified;
- R0026's own already-frozen `MOVE.L Dn,(An)`, R0030's own
  already-frozen `MOVE.L Dn,(An)+`, R0034's own already-frozen
  `MOVE.L Dn,-(An)`, R0038's own already-frozen `MOVE.L Dn,(d16,An)`,
  and R0042's own already-frozen `MOVE.L Dn,(d8,An,Xn)` are ALL FIVE
  confirmed to still decode to their own real effects, unaffected by
  this Release's own new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0045's checks, `test_cpu_move`'s extended 1385-check
suite, and the static allocation check — all passing. Given
`MOVE.L D2,($0100).W` with `D2 = 0x12345678`, the long value
`0x12345678` is stored at address `0x00000100` and `pc` advances by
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

As R0001-R0045: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W (xxx).W,Dn / Dn,(xxx).W (byte/word waves). Absolute long,
PC-relative, and immediate addressing modes. JMP, JSR. Any other
memory-addressing-mode form of anything. No odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`/
`am_memory.*`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.B/W
(xxx).W,Dn` (the byte/word read wave, mirroring R0025->R0027's own
pattern); `MOVE.B/W Dn,(xxx).W` (the byte/word write wave); or
beginning Absolute Long addressing (a natural sibling reusing this
mechanism's own no-register-operand shape at a wider extension word).
The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0045:

```
releases/
└── R0046_CPU_Move_Absolute_Short_Write/
    ├── R0046_CPU_Move_Absolute_Short_Write.md   (this document)
    ├── specs/
    │   ├── move_dn_aw_semantics.md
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
