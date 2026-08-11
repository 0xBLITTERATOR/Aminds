# Release R0028
## CPU Move: To Address Register Indirect, Byte/Word

**Release ID:** R0028
**Status:** FROZEN (2026-08-11 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0028 decodes and executes `MOVE.B Dn,(An)` and `MOVE.W Dn,(An)` —
R0026's own byte/word "second wave", completing the full
read/write × byte/word/long matrix for plain Address Register
Indirect MOVE:

|          | Read (`(An),Dn`) | Write (`Dn,(An)`) |
|----------|-------------------|---------------------|
| `.L`     | R0025             | R0026               |
| `.B`/`.W`| R0027             | **R0028**            |

After this Release, every combination of size × direction for this
one addressing mode is complete.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
reusing MOVE's own dest-reg/dest-mode/src-mode/src-reg field layout
(R0008) and R0026's own destination-An-indirect/source-Dn role
assignment exactly - only the size nibble changes, derived by
substituting the byte (`0001`) and word (`0011`) size markers into
R0026's own already-verified formula. `MASK = 0xF1F8` at both sizes.
**No new ADR is introduced** — the 23rd consecutive Release reaching
this determination.

**Ground-truth note**: unlike R0027's own `(An),Dn` direction (which
has no specifically-named Musashi row - see R0027's own
`move_ai_dn_semantics_bw.md` for the full account of that research
finding), this `Dn,(An)` direction genuinely IS explicitly named in
Musashi's own opcode-table generator at every size: `move 8 ai d
0001...010000...` and `move 16 ai d 0011...010000...` decode, with
wildcards zeroed, to exactly this Release's own MASK/MATCH values -
directly confirming both this Release's own encoding and,
retroactively, R0026's own already-frozen `MOVE.L Dn,(An)` encoding at
the row's long-size sibling.

**No new Memory primitive is required.** `am_memory_write8` (added
R0027) and `am_memory_write16` (added R0004) already exist and are
reused unchanged - this is the first MOVE Release in the address-
register-indirect family that adds neither a new opcode-decode
mechanism nor a new Memory accessor, purely combining two already-
proven pieces (R0026's write-path discipline + R0009's source-side
narrowing) at two already-existing widths.

**`read_address_register` (R0025) is reused unchanged** at both sizes,
on the destination side - the fourth and fifth concrete confirmations
of the helper's own general design (after R0026's destination-side
long-size use and R0027's two source-side byte/word uses).

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025+R0026+R0027+R0028 joint ownership, the same mnemonic).

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that extract only
the source Dn's own low byte/word, resolve the destination address
register's own current value (correctly handling A7, reusing
`read_address_register`), and write exactly that many bytes to Memory
- otherwise reusing MOVE.L Dn,(An)'s own N/Z/V/C shape exactly, with
the address register itself left completely unmodified and, on a
failed write, both `cpu` and `memory` left completely unmodified.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_B_DN_AI_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_DN_AI_MASK`/`MATCH` — public constants
- `handle_move_b_dn_ai` and `handle_move_w_dn_ai` — two new private
  handlers (reuse `read_address_register` unchanged; reuse
  `am_memory_write8`/`write16` unchanged, no new Memory primitive)
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 74 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked)

### Excluded

- MOVE.L/B/W (An),(An), MOVE.L/B/W Dn,An reversed forms (memory-to-
  memory addressing, Address Register Direct forms)
- Postincrement, predecrement, displacement, indexed, absolute, and
  PC-relative addressing modes - all deferred to their own future
  Releases, each reusing `read_address_register` where applicable
- JMP, JSR
- Any other memory-addressing-mode form of anything
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified (the
  first MOVE address-register-indirect Release to leave `am_memory.*`
  completely untouched)
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0008 (frozen) — MOVE's own field layout. R0009 (frozen) — the
source-side narrowing idiom. R0025 (frozen) — `read_address_register`,
reused unchanged. R0026 (frozen) — the write-path non-partial-update
discipline and the overall `.L` field-role assignment this Release's
byte/word forms mirror. R0027 (frozen) — `am_memory_write8`, reused
directly for `MOVE.B Dn,(An)`. R0004 (frozen) — `am_memory_write16`,
reused directly for `MOVE.W Dn,(An)`.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi 68000 core's own opcode-table generator (`m68k_in.c`),
  explicitly-named rows `move 8 ai d` and `move 16 ai d`, confirmed
  (per R0027's own research finding) to correctly name this Dn,(An)
  direction, cross-checked against R0026's own already-frozen `.L`
  encoding (`0x2080`) at the row's long-size sibling
- Direct algebraic substitution of R0026's own already-verified
  `MOVE.L Dn,(An)` formula (`0x2080`) with the byte and word size
  markers

---

# 7. Outputs

- Two new table entries correctly decoding `MOVE.B Dn,(An)` and
  `MOVE.W Dn,(An)`, including the A7-aliasing destination address
  resolution, the byte/word Memory store, and the MOVEA/memory-to-
  memory exclusions at both sizes
- `tests/machine/test_cpu_move.c` extended with 74 new checks (294
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- The full read/write × byte/word/long matrix for plain Address
  Register Indirect MOVE now complete

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_B_DN_AI / MOVE_W_DN_AI opcode constants)

src/machine/
    am_cpu.c      (add handle_move_b_dn_ai, handle_move_w_dn_ai, 2 table rows)

tests/machine/
    test_cpu_move.c   (extended: move_b_dn_ai_opcode()/move_w_dn_ai_opcode()
                        helpers, two new misdecode-regression constants,
                        36 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all eighteen other pre-R0028 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0028 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (294 checks, including R0008's,
  R0009's, R0025's, R0026's, and R0027's own 220 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0028 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- `read_address_register`'s own reuse at both sizes, on the
  destination side, is verified in BOTH user mode (`usp`) and
  supervisor mode (`ssp`);
- a failed Memory write is confirmed to leave BOTH `cpu` and `memory`
  completely unmodified (full `memcmp` on each) at both sizes;
- the destination address register itself is confirmed unmodified
  after a successful write at both sizes.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0027's checks, `test_cpu_move`'s extended 294-check
suite, and the static allocation check — all passing. Given
`MOVE.B D0,(A1)` with `A1 = 0x00000100` and `D0 = 0x123456AB`, the
byte `0xAB` is stored at address `0x100` in Memory, `D0` and `A1`
remain unchanged, and `pc` advances by 2.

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

As R0001-R0027: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.L/B/W (An),(An) (memory-to-memory). MOVE.L/B/W Dn,An /
An,Dn-reversed forms. Postincrement, predecrement, displacement,
indexed, absolute, and PC-relative addressing modes. JMP, JSR. Any
other memory-addressing-mode form of anything. No odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`. No interrupts, DMA, bus arbitration, or
cycle timing. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With the full read/write ×
byte/word/long matrix for plain Address Register Indirect MOVE now
complete, natural candidates: postincrement/predecrement addressing
(both directly extend `read_address_register`'s own reuse design, and
are common enough addressing modes to be worth prioritizing);
beginning a new instruction family's own address-register-indirect
support (e.g. ADD/SUB/CMP `<ea>,Dn` forms); or absolute/displacement
addressing. The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0027:

```
releases/
└── R0028_CPU_Move_To_Address_Register_Indirect_Byte_Word/
    ├── R0028_CPU_Move_To_Address_Register_Indirect_Byte_Word.md   (this document)
    ├── specs/
    │   ├── move_dn_ai_semantics_bw.md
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
