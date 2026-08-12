# Release R0042
## CPU Move: Indexed Write

**Release ID:** R0042
**Status:** FROZEN (2026-08-12 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0042 decodes and executes `MOVE.L Dn,(d8,An,Xn)` — the reverse
direction of R0041's own `MOVE.L (d8,An,Xn),Dn`, completing the
`.L`-size read/write pair for Indexed addressing (mirrors
R0025→R0026's own pattern).

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
its `MATCH` (`0x2180`) already independently derived and confirmed
during R0041's own Gate 0 research (both algebraically, from R0038's
own `0x2140 + 0x40` dest-mode-step formula, and by direct decode of
Musashi's own explicitly-named `move 32 ix d` row) — reused here,
independently re-verified rather than re-derived from scratch.

**No new ADR is introduced** — the 37th consecutive Release reaching
this determination. `handle_move_l_dn_ix` is a pure combination of
R0026's own write-path discipline and R0041's own extension-word-
decode-plus-three-term-sum mechanism, confirmed explicitly during
Gate 0 — the "first vs mirror" pattern R0026/R0030/R0034/R0038/R0040
each already established for their own mechanism's write-direction
release, now a sixth time. This Release explicitly names the
distinction between MECHANISM complexity (R0041's own, already fully
solved) and DIRECTION (which has never independently required new
machinery in this project) — see `docs/README.md`.

Two sequential fallible Memory operations reapply, with the SECOND one
now a WRITE instead of a READ, mirroring R0038's own discipline
combined with R0041's own three-term address computation.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+R0009+
R0025 through R0041+R0042 joint ownership), with 31 new tests
including the project's SECOND four-sibling non-collision proof
(against R0026's plain indirect, R0030's postincrement, R0034's
predecrement, and R0038's displacement `.L` write rows).

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a brief-
format extension word, decodes its own index-register/size/
displacement sub-fields, computes a three-term effective address
(base + sign-extended index + sign-extended 8-bit displacement)
without modifying either register, and writes a source Dn's own long
value to that address — correctly advancing `pc` by 4 and leaving
`cpu` AND `memory` completely unmodified on either of the two possible
failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_DN_IX_MASK`/`MATCH` — public constants
- `handle_move_l_dn_ix` — one new private handler, reusing
  `read_address_register`, `am_memory_read16`, and `am_memory_write32`
  unchanged (no new helper, no new Memory primitive)
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 55 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including
  index-size directed-contrast tests, 8-bit-displacement sign-
  extension coverage, A7-as-index coverage in both privilege modes,
  and a four-sibling non-collision proof

### Excluded

- `MOVE.B/W (d8,An,Xn),Dn` and `MOVE.B/W Dn,(d8,An,Xn)` (the byte/word
  waves, both directions)
- Absolute short/long addressing, PC-relative addressing (including
  `(d8,PC,Xn)`), and immediate addressing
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

R0004 (frozen) — `am_memory_write32`. R0022 (frozen) — handler-
initiated Memory write discipline. R0025 (frozen) —
`read_address_register`. R0026 (frozen) — the write-path discipline
this Release's own handler reuses. R0038 (frozen) — the immediate
step-value predecessor for the dest-mode arithmetic. R0041 (frozen) —
the extension-word-decode-plus-three-term-sum mechanism reused
unchanged, and the write-direction MATCH value already derived during
its own Gate 0.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi 68000 core's own opcode-table source (`m68k_in.c`) — the
  `move 32 ix d` row, already fetched and confirmed during R0041's own
  Gate 0 research
- Direct algebraic substitution of R0038's own already-verified `.L`
  write-direction formula with the correct destination-mode step size

---

# 7. Outputs

- One new table entry correctly decoding `MOVE.L Dn,(d8,An,Xn)`,
  including correct brief-extension-word sub-field decoding, correct
  three-term effective-address computation, correct `pc+=4`
  advancement, and a four-sibling non-collision proof
- `tests/machine/test_cpu_move.c` extended with 55 new checks (1089
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- The `.L`-size read/write pair for Indexed addressing now complete

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_DN_IX opcode constants)

src/machine/
    am_cpu.c      (add handle_move_l_dn_ix, 1 table row)

tests/machine/
    test_cpu_move.c   (extended: move_l_dn_ix_opcode() helper, 31 new
                        test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all eighteen other pre-R0042 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0042 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (1089 checks, including R0008's
  through R0041's own 1034 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0042 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- `pc` is confirmed to advance by exactly 4;
- the index register's own W/L size bit is confirmed via a directed
  success/failure contrast on write-back, for both a data-register and
  an address-register index;
- the 8-bit displacement's own sign-extension is confirmed on
  write-back by direct positive/negative contrast;
- A7 aliasing is confirmed at all four call sites (base/user,
  base/supervisor, index/user, index/supervisor);
- both independent failure points are confirmed — the extension-word
  read failing, and the extension word succeeding but the effective-
  address WRITE failing — each leaving `cpu` AND `memory` completely
  unmodified;
- R0026's own already-frozen `MOVE.L Dn,(An)`, R0030's own already-
  frozen `MOVE.L Dn,(An)+`, R0034's own already-frozen
  `MOVE.L Dn,-(An)`, and R0038's own already-frozen
  `MOVE.L Dn,(d16,An)` are ALL FOUR confirmed to still decode to their
  own real effects, unaffected by this Release's own new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0041's checks, `test_cpu_move`'s extended 1089-check
suite, and the static allocation check — all passing. Given
`MOVE.L D0,(4,A1,D2.L)` with `A1 = 0x00000100`, `D2 = 0x00000008`, and
`D0 = 0x12345678`, the long value `0x12345678` is stored at address
`0x0000010C` and `pc` advances by exactly 4.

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

As R0001-R0041: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W (d8,An,Xn),Dn / Dn,(d8,An,Xn) (byte/word waves, both
directions). Absolute, PC-relative, and immediate addressing modes.
The 68020+ full extension word format. JMP, JSR. Any other memory-
addressing-mode form of anything. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not prescribed by this document. With the `.L`-size read/write pair
now complete for Indexed addressing, natural candidates include:
`MOVE.B/W (d8,An,Xn),Dn` (the byte/word read wave, mirroring R0025→
R0027's own pattern); beginning absolute short/long addressing (a
simpler mechanism, no base or index register at all); or beginning a
non-MOVE instruction family's own address-register-indirect support.
The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0041:

```
releases/
└── R0042_CPU_Move_Indexed_Write/
    ├── R0042_CPU_Move_Indexed_Write.md   (this document)
    ├── specs/
    │   ├── move_dn_ix_semantics.md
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
