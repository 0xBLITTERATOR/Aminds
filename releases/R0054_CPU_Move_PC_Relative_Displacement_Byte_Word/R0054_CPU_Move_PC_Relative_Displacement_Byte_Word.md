# Release R0054
## CPU Move: PC-Relative Displacement Byte/Word

**Release ID:** R0054
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0054 decodes and executes `MOVE.B (d16,PC),Dn` and
`MOVE.W (d16,PC),Dn` — R0053's own byte/word second wave for the
(only) read direction, mirroring R0025->R0027/R0045->R0047/
R0049->R0051's own analogous patterns. Since PC-relative addressing
has no write direction at all (confirmed R0053), completing this
Release closes PC-relative Displacement's own ENTIRE addressing-mode
coverage — all three MOVE sizes, permanently read-only.

The effective address computation is byte-for-byte identical to
R0053's own: `(cpu->pc + 2) + sign-extend(16-bit displacement)`,
reused unchanged, with only the fetched value's own width and the
destination's own narrow-write handling differing by size.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
reusing R0053's own exact MASK shape (`0xF1FF`) with only the size
field substituted. `AM_CPU_OPCODE_MOVE_B_PCDI_DN_MATCH = 0x103A`,
`AM_CPU_OPCODE_MOVE_W_PCDI_DN_MATCH = 0x303A` (from R0053's own
`0x203A`).

**No new ADR is introduced** — the 49th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

This Release re-confirms, rather than assumes, that PC-relative
Displacement's own first byte-sized Release introduces no new
machinery — checking the actual facts (`am_memory_read8`/`read16`
already exist; no A7 exception applies since the base is the program
counter) rather than pattern-matching R0047's/R0051's own "no new
mechanism" conclusions, reached for DIFFERENT mechanisms.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0053+R0054 joint ownership), with 42 new tests
including the project's FIRST eight-sibling non-collision proof
against the byte/word-READ sibling set (R0027/R0031/R0035/R0039/
R0043's own byte/word-READ rows, plus R0047's own Absolute Short and
R0051's own Absolute Long byte/word-read rows).

R0053's own newly-caught test-authoring lesson (a zero displacement
makes the effective-address read overlap the extension-word read) was
applied proactively from the first test written — all 42 new tests
passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte, word) that
read a 16-bit displacement extension word, compute the effective
address as `(pc+2) + sign-extend(displacement)`, fetch a narrow value
from that address into a destination Dn (preserving its own stale
upper bits) — correctly advancing `pc` by 4 and leaving `cpu`
completely unmodified on either of the two possible read failures, at
each size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_B_PCDI_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_PCDI_DN_MASK`/`MATCH` — public constants,
  reusing R0053's own `0xF1FF` MASK shape
- `handle_move_b_pcdi_dn`, `handle_move_w_pcdi_dn` — two new private
  handlers, reusing `am_memory_read8`/`read16` unchanged (no new
  helper, no new Memory primitive, no `read_address_register` call)
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 42 new tests / 84 new checks added
  to `tests/machine/test_cpu_move.c` (extended, not forked)

### Excluded

- `MOVE.B/W Dn,(d16,PC)` — **permanently out of scope**, same
  hardware-construction reasoning as R0053's own `.L` finding
- `MOVE.L (d8,PC,Xn),Dn` (PC-relative Indexed, the ninth mechanism)
- Immediate addressing (mode 111/100)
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
row this Release's own non-collision tests check against.
R0031/R0035/R0039/R0043 (frozen) — the four additional sibling rows.
R0047/R0051 (frozen) — Absolute Short's and Absolute Long's own
byte/word-read rows, the two additional siblings that make this the
project's first eight-sibling proof on the byte/word-read side. R0053
(frozen) — the `pc+2`-relative address computation, reused byte-for-
byte unchanged, and the `0xF1FF` MASK shape reused with only the size
field substituted.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Musashi's own opcode-table source (`m68k_in.c`) — the general
  "move 8/16 d ." catch-all rows, and every `pcdi` occurrence
  (re-checked for the absence of a destination role)

---

# 7. Outputs

- Two new table entries correctly decoding `MOVE.B (d16,PC),Dn` and
  `MOVE.W (d16,PC),Dn`, including correct `pc+=4` advancement and an
  eight-sibling non-collision proof per size
- `tests/machine/test_cpu_move.c` extended with 42 new tests / 84 new
  checks (1920 total in this suite)
- All nineteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- PC-relative Displacement addressing's own ENTIRE addressing-mode
  coverage, now complete

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_B_PCDI_DN / MOVE_W_PCDI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_move_b_pcdi_dn, handle_move_w_pcdi_dn, 2 table rows)

tests/machine/
    test_cpu_move.c   (extended: move_b_pcdi_opcode()/move_w_pcdi_opcode()
                        helpers, 42 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all nineteen other pre-R0054 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0054 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (1920 checks, including R0008's
  through R0053's own 1836 unchanged) passes;
- all nineteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all nineteen other pre-R0054 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- both independent failure points are confirmed (extension-word read,
  effective-address read), each leaving `cpu` completely unmodified,
  at each size;
- R0027's own already-frozen `MOVE.B/W (An),Dn`, R0031's own
  already-frozen `MOVE.B/W (An)+,Dn`, R0035's own already-frozen
  `MOVE.B/W -(An),Dn`, R0039's own already-frozen
  `MOVE.B/W (d16,An),Dn`, R0043's own already-frozen
  `MOVE.B/W (d8,An,Xn),Dn`, R0047's own already-frozen
  `MOVE.B/W (xxx).W,Dn`, and R0051's own already-frozen
  `MOVE.B/W (xxx).L,Dn` are ALL SEVEN confirmed to still decode to
  their own real effects, unaffected by this Release's own two new
  rows, at each size.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0053's checks, `test_cpu_move`'s extended 1920-check
suite, and the static allocation check — all passing. Given
`MOVE.B (16,PC),D2` at `pc=0x10` with the byte value `0x7A` stored at
address `0x22` (`pc+2+16`), `D2`'s own low byte becomes `0x7A` (upper
bits preserved) and `pc` advances by exactly 4.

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

As R0001-R0053: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W Dn,(d16,PC) — permanently out of scope, not merely deferred
(real MC68000 hardware forbids PC-relative destinations). MOVE.L
(d8,PC,Xn),Dn (PC-relative Indexed). Immediate addressing. JMP, JSR.
Any other memory-addressing-mode form of anything. No odd-address
checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. With PC-relative Displacement's own
addressing-mode coverage now fully complete, natural candidates:
`MOVE.L (d8,PC,Xn),Dn` (PC-relative Indexed, the ninth mechanism,
reusing R0041's own Indexed arithmetic with `pc+2` substituted for
`An`); or beginning Immediate addressing (mode 111/100, likely the
simplest remaining addressing-mode Release). The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0053:

```
releases/
└── R0054_CPU_Move_PC_Relative_Displacement_Byte_Word/
    ├── R0054_CPU_Move_PC_Relative_Displacement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── move_pcdi_dn_semantics_bw.md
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
