# Release R0043
## CPU Move: Indexed Byte/Word

**Release ID:** R0043
**Status:** FROZEN (2026-08-12 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0043 decodes and executes `MOVE.B (d8,An,Xn),Dn` and
`MOVE.W (d8,An,Xn),Dn` — R0041's own byte/word "read wave," completing
Indexed addressing's own read side at every MOVE size.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
derived by substituting the byte/word size markers into R0041's own
already-verified `.L` formula — the same algebra R0027/R0031/R0035/
R0039 each used for their own mechanism's byte/word read waves.
`MASK = 0xF1F8` at both sizes, `MATCH = 0x1030` (byte),
`MATCH = 0x3030` (word).

**No new ADR is introduced** — the 38th consecutive Release reaching
this determination. This Release explicitly re-derived the "does a
byte-sized wave need new machinery" question for Indexed addressing
specifically, rather than treating R0039's own conclusion (for
Displacement, a DIFFERENT mechanism) as automatically transferable:
`am_memory_read8` already exists (R0027), and no A7 exception applies
to Indexed addressing at any width/role (confirmed R0041/R0042). Full
reasoning in `docs/README.md`.

`handle_move_b_ix_dn` and `handle_move_w_ix_dn` combine FOUR already-
proven pieces — R0041's own extension-word/three-term-sum mechanism,
`am_memory_read8`/`read16`, and R0009's own two-sided partial-width
write idiom — jointly exercised for the first time, with no
interaction-effect bugs found (all 104 new checks passed on first
build/test run).

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0042+R0043 joint ownership), with 64 new tests
including dual four-sibling non-collision proofs (against R0027's
plain indirect, R0031's postincrement, R0035's predecrement, and
R0039's displacement byte/word read rows).

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that decode a
brief-format extension word, compute a three-term effective address,
fetch a byte/word value from that address, and write it into only the
destination Dn's own low bits — correctly advancing `pc` by 4 at each
size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_B_IX_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_IX_DN_MASK`/`MATCH` — public constants
- `handle_move_b_ix_dn` and `handle_move_w_ix_dn` — two new private
  handlers, reusing `read_address_register`, `am_memory_read8`, and
  `am_memory_read16` unchanged (no new helper, no new Memory
  primitive)
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 104 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including
  dual four-sibling non-collision proofs, index-size directed-contrast
  coverage, and A7-at-both-roles coverage at each size

### Excluded

- `MOVE.B/W Dn,(d8,An,Xn)` (the write direction's own byte/word wave —
  encodings `0x1180`/`0x3180` already independently derived)
- Absolute short/long addressing, PC-relative addressing, and
  immediate addressing modes
- The 68020+ full extension word format — permanently out of scope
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

R0004 (frozen) — `am_memory_read16`. R0009 (frozen) — the two-sided
partial-width write idiom. R0025 (frozen) — `read_address_register`.
R0027 (frozen) — `am_memory_read8`, and the byte/word MASK-derivation
algebra this Release's own encoding reuses. R0031/R0035/R0039 (frozen)
— the three additional sibling rows this Release's own non-collision
tests check against. R0041 (frozen) — the extension-word-decode-plus-
three-term-sum mechanism, reused unchanged at narrower widths.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi 68000 core's own opcode-table source (`m68k_in.c`) — the
  general `move 8 d .`/`move 16 d .` catch-all rows' own legend
  confirms Indexed addressing as a legal source letter at both sizes
- Direct algebraic substitution of R0041's own already-verified `.L`
  formula with the byte/word size markers

---

# 7. Outputs

- Two new table entries correctly decoding `MOVE.B (d8,An,Xn),Dn` and
  `MOVE.W (d8,An,Xn),Dn`, including correct extension-word decode,
  three-term address computation, `pc+=4`, and dual four-sibling
  non-collision proofs
- `tests/machine/test_cpu_move.c` extended with 104 new checks (1193
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- Indexed addressing's own READ direction now complete at every MOVE
  size

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_B_IX_DN / MOVE_W_IX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_move_b_ix_dn, handle_move_w_ix_dn,
                    2 table rows)

tests/machine/
    test_cpu_move.c   (extended: move_b_ix_opcode()/move_w_ix_opcode()
                        helpers, 64 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all eighteen other pre-R0043 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0043 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (1193 checks, including R0008's
  through R0042's own 1089 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0043 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- `pc` is confirmed to advance by exactly 4 at both sizes;
- the index register's own W/L size bit is confirmed via directed
  success/failure contrast at both sizes, for both a data-register and
  an address-register index;
- the 8-bit displacement's own sign-extension is confirmed at both
  sizes;
- A7 aliasing is confirmed at all four call sites, at both sizes;
- both independent failure points are confirmed at each size;
- BOTH R0027's own already-frozen `MOVE.B/W (An),Dn`, R0031's own
  already-frozen `MOVE.B/W (An)+,Dn`, R0035's own already-frozen
  `MOVE.B/W -(An),Dn`, AND R0039's own already-frozen
  `MOVE.B/W (d16,An),Dn` are ALL FOUR confirmed to still decode to
  their own real effects at each size, unaffected by this Release's
  own new rows.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0042's checks, `test_cpu_move`'s extended 1193-check
suite, and the static allocation check — all passing. Given
`MOVE.B (4,A0,D2.L),D1` with `A0 = 0x00000100`, `D2 = 0x00000008`, and
the byte `0x5A` stored at address `0x0000010C`, `D1`'s low byte
becomes `0x5A` and `pc` advances by exactly 4.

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

As R0001-R0042: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W Dn,(d8,An,Xn) (write direction's own byte/word wave).
Absolute, PC-relative, and immediate addressing modes. The 68020+ full
extension word format. JMP, JSR. Any other memory-addressing-mode form
of anything. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.B/W
Dn,(d8,An,Xn)` (Indexed's own write-direction byte/word wave,
completing the FULL read/write × byte/word/long matrix for Indexed
addressing — the fifth mechanism to reach that state, mirroring
R0028's own pattern); or beginning absolute short/long addressing. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0042:

```
releases/
└── R0043_CPU_Move_Indexed_Byte_Word/
    ├── R0043_CPU_Move_Indexed_Byte_Word.md   (this document)
    ├── specs/
    │   ├── move_ix_dn_semantics_bw.md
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
