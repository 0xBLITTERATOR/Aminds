# Release R0056
## CPU Move: PC-Relative Indexed Byte/Word

**Release ID:** R0056
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0056 decodes and executes `MOVE.B (d8,PC,Xn),Dn` and
`MOVE.W (d8,PC,Xn),Dn` — R0055's own byte/word second wave for the
(only) read direction, mirroring R0025->R0027/R0045->R0047/
R0049->R0051/R0053->R0054's own analogous patterns. Since PC-relative
Indexed addressing has no write direction at all (confirmed R0055),
completing this Release closes PC-relative Indexed's own ENTIRE
addressing-mode coverage — all three MOVE sizes, permanently
read-only.

The effective address computation is byte-for-byte identical to
R0055's own: `(cpu->pc + 2) + Xn(sign-extended per its own W/L bit) +
sign-extend(8-bit displacement)`, reused unchanged, with only the
fetched value's own width and the destination's own narrow-write
handling differing by size.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
reusing R0055's own exact MASK shape (`0xF1FF`) with only the size
field substituted. `AM_CPU_OPCODE_MOVE_B_PCIX_DN_MATCH = 0x103B`,
`AM_CPU_OPCODE_MOVE_W_PCIX_DN_MATCH = 0x303B` (from R0055's own
`0x203B`).

**No new ADR is introduced** — the 51st consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

This Release re-confirms, rather than assumes, that PC-relative
Indexed's own first byte-sized Release introduces no new machinery —
checking the actual facts (`am_memory_read8`/`read16` already exist;
the mixed A7-aliasing case established at R0055 is entirely
size-independent) rather than pattern-matching R0054's own "no new
mechanism" conclusion, reached for a DIFFERENT mechanism (PC-relative
Displacement, which has no index register at all).

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0055+R0056 joint ownership), with 64 new tests
including the project's FIRST nine-sibling non-collision proof against
the byte/word-READ sibling set (R0027/R0031/R0035/R0039/R0043's own
five siblings, plus R0047's Absolute Short, R0051's Absolute Long, and
R0054's PC-relative Displacement byte/word-read rows).

One test-authoring bug was caught and fixed during Gate 4 (not a
production bug): the dedicated "base is exactly pc+2" test at byte
size initially asserted the wrong overlapping byte value (see Section
9 and `specs/move_pcix_dn_semantics_bw.md` for detail).

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte, word) that
read a 16-bit brief extension word, decode its own index register/
size/displacement sub-fields (R0041's own machinery), compute the
effective address as `(pc+2) + Xn(sign-extended) + sign-extend(disp8)`,
fetch a narrow value from that address into a destination Dn
(preserving its own stale upper bits) — correctly advancing `pc` by 4
and leaving `cpu` completely unmodified on either of the two possible
read failures, at each size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_B_PCIX_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_PCIX_DN_MASK`/`MATCH` — public constants,
  reusing R0055's own `0xF1FF` MASK shape
- `handle_move_b_pcix_dn`, `handle_move_w_pcix_dn` — two new private
  handlers, reusing R0055's own extension-word-decode/three-term-sum
  computation and `am_memory_read8`/`read16` unchanged
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 64 new tests / 112 new checks added
  to `tests/machine/test_cpu_move.c` (extended, not forked)

### Excluded

- `MOVE.B/W Dn,(d8,PC,Xn)` — **permanently out of scope**, same
  hardware-construction reasoning as R0055's own finding, re-confirmed
  at these sizes
- Immediate addressing (mode 111/100) — the tenth and final MOVE
  addressing-mode sub-form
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
two-sided partial-width write idiom. R0027/R0031/R0035/R0039/R0043
(frozen) — five of the eight sibling rows checked in this Release's
own non-collision proof. R0041 (frozen) — the brief-extension-word
decode, three-term sum, and A7-as-index finding, reused unchanged.
R0047/R0051 (frozen) — Absolute Short's and Absolute Long's own
byte/word-read rows, two more sibling rows. R0055 (frozen) — the
`cpu->pc + 2` base value, the `0xF1FF` MASK shape, and the extension-
word-decode/three-term-sum computation, all reused unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Musashi's own opcode-table source (`m68k_in.c`) — the general
  "move 8/16 d ." catch-all rows, and every `pcix` occurrence
  (re-checked for the absence of a destination role, at every size)

---

# 7. Outputs

- Two new table entries correctly decoding `MOVE.B (d8,PC,Xn),Dn` and
  `MOVE.W (d8,PC,Xn),Dn`, including correct `pc+=4` advancement and a
  nine-sibling non-collision proof per size
- `tests/machine/test_cpu_move.c` extended with 64 new tests / 112 new
  checks (2087 total in this suite)
- All nineteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- PC-relative Indexed addressing's own ENTIRE addressing-mode
  coverage, now complete

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_B_PCIX_DN / MOVE_W_PCIX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_move_b_pcix_dn, handle_move_w_pcix_dn, 2 table rows)

tests/machine/
    test_cpu_move.c   (extended: move_b_pcix_opcode()/move_w_pcix_opcode()
                        helpers, 64 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all nineteen other pre-R0056 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0056 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (2087 checks, including R0008's
  through R0055's own 1975 unchanged) passes;
- all nineteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all nineteen other pre-R0056 test files shows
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
- the effective-address base is confirmed to be EXACTLY `pc+2` at each
  size (one test-authoring bug caught and fixed here during Gate 4 —
  the initial assertion picked the wrong overlapping byte value at
  byte size, corrected to the extension word's own high byte per
  `am_memory_write16`'s own big-endian storage);
- data-register and address-register index roles are confirmed at
  both W and L size, at each size, via R0041's own directed-failure
  contrast idiom;
- A7-as-index is confirmed in both user and supervisor mode, at each
  size;
- R0027's own already-frozen `MOVE.B/W (An),Dn`, R0031's own
  already-frozen `MOVE.B/W (An)+,Dn`, R0035's own already-frozen
  `MOVE.B/W -(An),Dn`, R0039's own already-frozen
  `MOVE.B/W (d16,An),Dn`, R0043's own already-frozen
  `MOVE.B/W (d8,An,Xn),Dn`, R0047's own already-frozen
  `MOVE.B/W (xxx).W,Dn`, R0051's own already-frozen
  `MOVE.B/W (xxx).L,Dn`, and R0054's own already-frozen
  `MOVE.B/W (d16,PC),Dn` are ALL EIGHT confirmed to still decode to
  their own real effects, unaffected by this Release's own two new
  rows, at each size.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0055's checks, `test_cpu_move`'s extended 2087-check
suite, and the static allocation check — all passing. Given
`MOVE.B (4,PC,D0.L),D1` at `pc=0x10` with D0 holding `100` and the
byte value `0x11` stored at address `0x76` (`pc+2+100+4`), `D1`'s own
low byte becomes `0x11` (upper bits preserved) and `pc` advances by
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

As R0001-R0055: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W Dn,(d8,PC,Xn) — permanently out of scope, not merely deferred
(real MC68000 hardware forbids PC-relative destinations). Immediate
addressing. JMP, JSR. Any other memory-addressing-mode form of
anything. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. With PC-relative Indexed's own
addressing-mode coverage now fully complete, MOVE's own addressing-
mode surface is down to its FINAL sub-form: Immediate addressing (mode
111/100), likely the simplest addressing-mode Release in the entire
project (no effective-address computation at all — the extension
word(s) themselves ARE the source operand). Completing it will satisfy
the EXPLICIT SEQUENCING DECISION's own precondition and open the
milestone's next phase: the first non-MOVE instruction family's own
`<ea>` support.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0055:

```
releases/
└── R0056_CPU_Move_PC_Relative_Indexed_Byte_Word/
    ├── R0056_CPU_Move_PC_Relative_Indexed_Byte_Word.md   (this document)
    ├── specs/
    │   ├── move_pcix_dn_semantics_bw.md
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
