# Release R0047
## CPU Move: Absolute Short Byte/Word

**Release ID:** R0047
**Status:** FROZEN (2026-08-12 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0047 decodes and executes `MOVE.B (xxx).W,Dn` and `MOVE.W (xxx).W,Dn`
— R0045's own byte/word second wave for the read direction, mirroring
R0025->R0027/R0037->R0039/R0041->R0043's own analogous patterns.

The effective address computation is byte-for-byte identical to
R0045's own: sign-extend(16-bit extension word) to 32 bits, reused
unchanged, with only the fetched value's own width and the
destination's own narrow-write handling differing by size.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
reusing R0045's own exact MASK shape (`0xF1FF`) with only the size
field substituted - the standard top-nibble substitution kind already
used five times before (R0027, R0031, R0035, R0039, R0043).
`AM_CPU_OPCODE_MOVE_B_AW_DN_MATCH = 0x1038`,
`AM_CPU_OPCODE_MOVE_W_AW_DN_MATCH = 0x3038` (from R0045's own
`0x2038`).

**No new ADR is introduced** — the 42nd consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

This Release re-confirms, rather than assumes, that Absolute Short's
own first byte-sized Release introduces no new machinery — checking
the actual facts (`am_memory_read8` already exists since R0027; no A7
exception applies since there's no register operand at all) rather
than pattern-matching R0039's/R0043's own "no new mechanism"
conclusions, each reached for a DIFFERENT mechanism.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0046+R0047 joint ownership), with 42 new tests
including the project's FIRST five-sibling non-collision proof against
the byte/word-READ sibling set (R0027/R0031/R0035/R0039/R0043) - a
DIFFERENT set than R0045's own `.L`-read five-sibling proof.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte, word) that
read a 16-bit extension word, sign-extend it to a 32-bit effective
address with no register of any kind, fetch a narrow value from that
address into a destination Dn (preserving its own stale upper bits) —
correctly advancing `pc` by 4 and leaving `cpu` completely unmodified
on either of the two possible read failures, at each size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_B_AW_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_AW_DN_MASK`/`MATCH` — public constants,
  reusing R0045's own `0xF1FF` MASK shape
- `handle_move_b_aw_dn`, `handle_move_w_aw_dn` — two new private
  handlers, reusing `am_memory_read8`/`read16` unchanged (no new
  helper, no new Memory primitive, no `read_address_register` call)
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 42 new tests / 80 new checks added
  to `tests/machine/test_cpu_move.c` (extended, not forked)

### Excluded

- `MOVE.B/W Dn,(xxx).W` (the write-direction byte/word wave)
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

R0004 (frozen) — `am_memory_read8`/`read16`. R0009 (frozen) — the
two-sided partial-width write idiom. R0027 (frozen) —
`am_memory_read8`, reused unchanged, and the byte/word-read sibling
row this Release's own non-collision tests check against. R0031/R0035/
R0039/R0043 (frozen) — the four additional sibling rows. R0045
(frozen) — the sign-extend-then-use-as-address computation, reused
byte-for-byte unchanged, and the `0xF1FF` MASK shape reused with only
the size field substituted.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — Absolute Short
  Addressing mode's own sign-extension behavior, reused from R0045
- Musashi's own opcode-table source (`m68k_in.c`) — the general
  "move 8/16 d ." catch-all rows
- Direct size-marker substitution applied to R0045's own already-
  verified `0x2038` MATCH

---

# 7. Outputs

- Two new table entries correctly decoding `MOVE.B (xxx).W,Dn` and
  `MOVE.W (xxx).W,Dn`, including correct sign-extension of the 16-bit
  absolute address, correct `pc+=4` advancement, and a five-sibling
  non-collision proof per size
- `tests/machine/test_cpu_move.c` extended with 42 new tests / 80 new
  checks (1465 total in this suite)
- All nineteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_B_AW_DN / MOVE_W_AW_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_move_b_aw_dn, handle_move_w_aw_dn, 2 table rows)

tests/machine/
    test_cpu_move.c   (extended: move_b_aw_opcode()/move_w_aw_opcode()
                        helpers, 42 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all nineteen other pre-R0047 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0047 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (1465 checks, including R0008's
  through R0046's own 1385 unchanged) passes;
- all nineteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all nineteen other pre-R0047 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- **sign-extension is re-confirmed at both byte and word size** via
  directed failure;
- both independent failure points are confirmed (extension-word read,
  effective-address read), each leaving `cpu` completely unmodified,
  at each size;
- R0027's own already-frozen `MOVE.B/W (An),Dn`, R0031's own
  already-frozen `MOVE.B/W (An)+,Dn`, R0035's own already-frozen
  `MOVE.B/W -(An),Dn`, R0039's own already-frozen
  `MOVE.B/W (d16,An),Dn`, and R0043's own already-frozen
  `MOVE.B/W (d8,An,Xn),Dn` are ALL FIVE confirmed to still decode to
  their own real effects, unaffected by this Release's own two new
  rows, at each size.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0046's checks, `test_cpu_move`'s extended 1465-check
suite, and the static allocation check — all passing. Given
`MOVE.B ($0100).W,D2` with the byte value `0x7A` stored at address
`0x00000100`, `D2`'s own low byte becomes `0x7A` (upper bits
preserved) and `pc` advances by exactly 4.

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

As R0001-R0046: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W Dn,(xxx).W (write-direction byte/word wave). Absolute long,
PC-relative, and immediate addressing modes. JMP, JSR. Any other
memory-addressing-mode form of anything. No odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`/
`am_memory.*`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.B/W
Dn,(xxx).W` (the write-direction byte/word wave, mirroring
R0026->R0028's own pattern, closing the FULL read/write x byte/word/
long matrix for Absolute Short - the SIXTH mechanism to reach that
state); or beginning Absolute Long addressing. The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0046:

```
releases/
└── R0047_CPU_Move_Absolute_Short_Byte_Word/
    ├── R0047_CPU_Move_Absolute_Short_Byte_Word.md   (this document)
    ├── specs/
    │   ├── move_aw_dn_semantics_bw.md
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
