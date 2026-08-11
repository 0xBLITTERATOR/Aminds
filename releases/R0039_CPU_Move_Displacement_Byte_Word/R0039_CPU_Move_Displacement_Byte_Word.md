# Release R0039
## CPU Move: Displacement Byte/Word

**Release ID:** R0039
**Status:** FROZEN (2026-08-12 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0039 decodes and executes `MOVE.B (d16,An),Dn` and
`MOVE.W (d16,An),Dn` — R0037's own byte/word "second wave," completing
Displacement addressing's own read side at every MOVE size.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
derived by substituting the byte/word size markers into R0037's own
already-verified `.L` formula — the same algebra R0027/R0031/R0035
each used for their own mechanism's byte/word read waves.
`MASK = 0xF1F8` at both sizes, `MATCH = 0x1028` (byte),
`MATCH = 0x3028` (word).

**No new ADR is introduced** — the 34th consecutive Release reaching
this determination. This Release explicitly examined whether being a
"first byte-sized Release in its own family" (a shape that introduced
new machinery for R0027 and R0031) applies here, and found it does
not: `am_memory_read8` already exists (R0027), and Displacement
addressing has no A7 exception at any width (An is never written back,
confirmed R0037/R0038). Full reasoning in `docs/README.md`.

`handle_move_b_di_dn` and `handle_move_w_di_dn` combine three already-
proven pieces — R0037's own extension-word/sign-extension mechanism,
R0027's/R0004's own `am_memory_read8`/`read16`, and R0009's own
two-sided partial-width write idiom — jointly exercised for the first
time, but none individually new.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0038+R0039 joint ownership), with 48 new tests
including dual three-sibling non-collision proofs (against R0027's
plain indirect, R0031's postincrement, and R0035's predecrement
byte/word read rows, one check per size).

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a 16-bit
signed displacement extension word, sign-extend it, add it to a source
address register's own value, fetch a byte/word value from the
resulting effective address, and write it into only the destination
Dn's own low bits — correctly advancing `pc` by 4 at each size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_B_DI_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_DI_DN_MASK`/`MATCH` — public constants
- `handle_move_b_di_dn` and `handle_move_w_di_dn` — two new private
  handlers, reusing `read_address_register`, `am_memory_read8`, and
  `am_memory_read16` unchanged (no new helper, no new Memory primitive)
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 80 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including
  dual three-sibling non-collision proofs and sign-extension contrast
  coverage at each size

### Excluded

- `MOVE.B/W Dn,(d16,An)` (the write direction's own byte/word second
  wave)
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

R0004 (frozen) — `am_memory_read16`. R0009 (frozen) — the two-sided
partial-width write idiom. R0025 (frozen) — `read_address_register`.
R0027 (frozen) — `am_memory_read8`, and the byte/word MASK-derivation
algebra this Release's own encoding reuses. R0031/R0035 (frozen) — the
two additional sibling rows this Release's own non-collision tests
check against. R0037 (frozen) — the extension-word-read-then-sign-
extend-then-add mechanism, reused unchanged at narrower widths.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi 68000 core's own opcode-table source (`m68k_in.c`), fetched
  directly and grepped — the general `move 8 d .`/`move 16 d .`
  catch-all rows' own legend confirms displacement as a legal source
  letter at both sizes
- Direct algebraic substitution of R0037's own already-verified `.L`
  formula with the byte/word size markers

---

# 7. Outputs

- Two new table entries correctly decoding `MOVE.B (d16,An),Dn` and
  `MOVE.W (d16,An),Dn`, including sign-extension, `pc+=4`, and dual
  three-sibling non-collision proofs
- `tests/machine/test_cpu_move.c` extended with 80 new checks (894
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- Displacement addressing's own READ direction now complete at every
  MOVE size

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_B_DI_DN / MOVE_W_DI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_move_b_di_dn, handle_move_w_di_dn,
                    2 table rows)

tests/machine/
    test_cpu_move.c   (extended: move_b_di_opcode()/move_w_di_opcode()
                        helpers, 48 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all eighteen other pre-R0039 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0039 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (894 checks, including R0008's
  through R0038's own 814 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0039 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- `pc` is confirmed to advance by exactly 4 at both sizes;
- sign-extension is confirmed by direct positive/negative displacement
  contrast at both sizes;
- both independent failure points are confirmed at each size;
- A7 aliasing is confirmed in both user mode and supervisor mode, with
  no new A7-specific exception;
- BOTH R0027's own already-frozen `MOVE.B/W (An),Dn`, R0031's own
  already-frozen `MOVE.B/W (An)+,Dn`, AND R0035's own already-frozen
  `MOVE.B/W -(An),Dn` are ALL THREE confirmed to still decode to their
  own real effects at each size, unaffected by this Release's own new
  rows.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0038's checks, `test_cpu_move`'s extended 894-check
suite, and the static allocation check — all passing. Given
`MOVE.B (4,A0),D1` with `A0 = 0x00000100` and the byte `0x5A` stored
at address `0x00000104`, `D1`'s low byte becomes `0x5A` and `pc`
advances by exactly 4.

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

As R0001-R0038: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W Dn,(d16,An) (write direction's own byte/word second wave).
Indexed, absolute, PC-relative, and immediate addressing modes. JMP,
JSR. Any other memory-addressing-mode form of anything. No odd-address
checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.B/W
Dn,(d16,An)` (Displacement's own write-direction byte/word second
wave, mirroring R0028's own pattern, closing the full read/write x
byte/word/long matrix for Displacement addressing — the FOURTH
mechanism to reach this state, after plain indirect, postincrement,
and predecrement); or beginning Indexed addressing `(d8,An,Xn)`. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0038:

```
releases/
└── R0039_CPU_Move_Displacement_Byte_Word/
    ├── R0039_CPU_Move_Displacement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── move_di_dn_semantics_bw.md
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
