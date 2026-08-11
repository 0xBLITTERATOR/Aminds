# Release R0040
## CPU Move: Displacement Write Byte/Word

**Release ID:** R0040
**Status:** FROZEN (2026-08-12 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0040 decodes and executes `MOVE.B Dn,(d16,An)` and
`MOVE.W Dn,(d16,An)` — R0038's own byte/word "second wave," completing
Displacement addressing's own write side at every MOVE size.

Completing this Release closes the **full read/write × byte/word/long
matrix** for Displacement addressing — the FOURTH addressing-mode
mechanism to reach this state, after plain indirect (R0025-R0028),
postincrement (R0029-R0032), and predecrement (R0033-R0036).

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
derived by substituting the byte/word size markers into R0038's own
already-verified `.L` write formula (`0x2140`) — the same algebra
R0028/R0032/R0036 each used for their own mechanism's write-direction
byte/word waves. `MASK = 0xF1F8` at both sizes, `MATCH = 0x1140`
(byte), `MATCH = 0x3140` (word). Both genuinely explicitly named by
Musashi's own generator (`move 8 di d`/`move 16 di d`, already fetched
during R0039's own Gate 0 research and reused here).

**No new ADR is introduced** — the 35th consecutive Release reaching
this determination. `handle_move_b_dn_di` and `handle_move_w_dn_di`
combine three already-proven pieces — R0038's own extension-word/
sign-extension mechanism, `am_memory_write8`/`write16`, and R0028's
own source-side narrowing idiom — with no new mechanism of its own,
confirmed by explicitly re-checking the write-specific facts rather
than assuming R0039's own read-direction finding carries over
automatically. Full reasoning in `docs/README.md`.

Two sequential fallible Memory operations reapply, with the second one
a WRITE, at both narrow widths.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+R0009+
R0025 through R0039+R0040 joint ownership), with 48 new tests
including dual three-sibling non-collision proofs (against R0028's
plain indirect, R0032's postincrement, and R0036's predecrement
byte/word write rows).

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a 16-bit
signed displacement extension word, sign-extend it, add it to a
destination address register's own value (without modifying that
register), and write a source Dn's own low byte/word to the resulting
effective address — correctly advancing `pc` by 4 at each size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_B_DN_DI_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_DN_DI_MASK`/`MATCH` — public constants
- `handle_move_b_dn_di` and `handle_move_w_dn_di` — two new private
  handlers, reusing `read_address_register`, `am_memory_write8`, and
  `am_memory_write16` unchanged (no new helper, no new Memory
  primitive)
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 88 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including
  dual three-sibling non-collision proofs and dual failure-point
  coverage at each size

### Excluded

- Indexed addressing `(d8,An,Xn)`, absolute short/long, PC-relative,
  and immediate addressing modes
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

R0004 (frozen) — `am_memory_write16`. R0025 (frozen) —
`read_address_register`. R0028 (frozen) — `am_memory_write8`, and the
byte/word MASK-derivation algebra this Release's own encoding reuses.
R0032/R0036 (frozen) — the two additional sibling rows this Release's
own non-collision tests check against. R0037/R0038 (frozen) — the
extension-word-read-then-sign-extend-then-add mechanism, reused
unchanged at narrower widths. R0039 (frozen) — the "does a byte-sized
wave need new machinery" question, re-asked here for the write side.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi 68000 core's own opcode-table source (`m68k_in.c`) — the
  `move 8 di d`/`move 16 di d` rows, already fetched during R0039's
  own Gate 0 research, genuinely explicitly name this write direction
- Direct algebraic substitution of R0038's own already-verified `.L`
  write formula with the byte/word size markers

---

# 7. Outputs

- Two new table entries correctly decoding `MOVE.B Dn,(d16,An)` and
  `MOVE.W Dn,(d16,An)`, including sign-extension, `pc+=4`, and dual
  three-sibling non-collision proofs
- `tests/machine/test_cpu_move.c` extended with 88 new checks (982
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- The FULL read/write × byte/word/long matrix now complete for
  Displacement addressing

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_B_DN_DI / MOVE_W_DN_DI opcode constants)

src/machine/
    am_cpu.c      (add handle_move_b_dn_di, handle_move_w_dn_di,
                    2 table rows)

tests/machine/
    test_cpu_move.c   (extended: move_b_dn_di_opcode()/
                        move_w_dn_di_opcode() helpers, 48 new test
                        functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all eighteen other pre-R0040 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0040 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (982 checks, including R0008's
  through R0039's own 894 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0040 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- `pc` is confirmed to advance by exactly 4 at both sizes;
- sign-extension is confirmed by direct positive/negative displacement
  contrast on the write side at both sizes;
- both independent failure points are confirmed at each size — the
  extension-word read failing, and the extension word succeeding but
  the effective-address WRITE failing — each leaving `cpu` AND
  `memory` completely unmodified;
- A7 aliasing is confirmed in both user mode and supervisor mode, with
  no new A7-specific exception;
- BOTH R0028's own already-frozen `MOVE.B/W Dn,(An)`, R0032's own
  already-frozen `MOVE.B/W Dn,(An)+`, AND R0036's own already-frozen
  `MOVE.B/W Dn,-(An)` are ALL THREE confirmed to still decode to their
  own real effects at each size, unaffected by this Release's own new
  rows;
- the full read/write × byte/word/long matrix is confirmed complete
  for Displacement addressing.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0039's checks, `test_cpu_move`'s extended 982-check
suite, and the static allocation check — all passing. Given
`MOVE.B D0,(4,A1)` with `A1 = 0x00000100` and `D0`'s low byte `0x5A`,
the byte `0x5A` is stored at address `0x00000104` and `pc` advances by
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

As R0001-R0039: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Indexed, absolute, PC-relative, and immediate addressing modes. JMP,
JSR. Any other memory-addressing-mode form of anything. No odd-address
checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not prescribed by this document. With the full read/write ×
byte/word/long matrix now complete for plain indirect, postincrement,
predecrement, AND Displacement addressing, natural candidates include:
beginning Indexed addressing `(d8,An,Xn)`; absolute short/long
addressing; or beginning a non-MOVE instruction family's own
address-register-indirect support. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0039:

```
releases/
└── R0040_CPU_Move_Displacement_Write_Byte_Word/
    ├── R0040_CPU_Move_Displacement_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── move_dn_di_semantics_bw.md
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
