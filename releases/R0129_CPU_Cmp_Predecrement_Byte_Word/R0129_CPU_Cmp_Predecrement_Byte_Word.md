# Release R0129
## CPU Cmp: Predecrement Byte/Word

**Release ID:** R0129
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0129 decodes and executes `CMP.B -(An),Dn` / `CMP.W -(An),Dn` —
Predecrement's own byte/word wave, CMP's own only direction at this
mechanism, mirroring ADD's own R0067-R0068/SUB's own R0097
read-direction pattern. With this pair, CMP's own Predecrement
mechanism reaches 100% completion — the THIRD of CMP's own ten
addressing-mode mechanisms to do so.

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as R0128 — only the opmode field's own top
nibble changes: `000`=byte, `001`=word (vs `010`=long, R0128), mode
stays `100` (Predecrement). `MATCH = 0xB020` (byte) and `MATCH =
0xB060` (word), the established opmode-weight step from R0128's own
`0xB0A0`.

**No new ADR is introduced** — the 6th consecutive Release reaching
this determination since R0123's own ADR-0008 reset the count.

**Decrement-amount-by-size rule re-confirmed**: byte uses the
established `predecrement_byte_amount()` helper (the A7 exception —
`-2` instead of `-1` for stack alignment when the address register is
`A7`), word uses a flat `-2` (already even, no A7 exception needed).
Both re-confirmed via dedicated tests, not merely assumed to transfer
from R0128's own `.L`-size finding.

**RELEASE GRANULARITY**: byte and word bundled into ONE Release as
CMP's own structural guarantee.

`handle_cmp_b_pd_dn`/`handle_cmp_w_pd_dn` combine SUB's own R0097
narrow-read Predecrement address-computation shape (decrement computed
first, `An` write committed only on success) with CMP's own
compute-but-never-store, X-never-touched CCR shape.

`tests/machine/test_cpu_cmp.c` is **extended in place** with 39 new
tests (20 byte, 19 word). All 39 passed on the first full build/test
run — zero test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte, word — CMP's
own only direction at either size) that each decrement an address
register by the appropriate amount (with the A7 stack-alignment
exception at byte size), read a narrow value from the resulting (new)
address, compute destination-minus-source purely to set N/Z/V/C, and
store the comparison result nowhere.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_B_PD_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_CMP_W_PD_DN_MASK`/`MATCH` — public constants
- `handle_cmp_b_pd_dn`, `handle_cmp_w_pd_dn` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  forty-three entries)
- Host-Side Automated Validation: 39 new tests / 77 new checks added
  to `tests/machine/test_cpu_cmp.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist for CMP at any mechanism)
- Every other CMP addressing-mode mechanism beyond Predecrement (now
  100% complete at this one)
- AND/OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB instruction family's own
  addressing-mode support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind (`src/hal/rpi4/`
  untouched)

---

# 5. Dependencies

R0125 (frozen, CMP) — CMP.B/W (An),Dn's own CCR formula, restated at
Predecrement. R0097 (frozen, SUB) — the byte/word Predecrement
narrow-read machinery and the `predecrement_byte_amount()` A7
exception. R0128 (frozen, CMP) — the `.L`-size Predecrement base
finding.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — re-confirmed
  no `re` row exists for CMP at the Predecrement mechanism, byte/word
  size; CMPM's own opcode space (mode `001`, opmode `100`-`110`)
  confirmed disjoint from this Release's own rows (mode `100`, opmode
  `000`/`001`) — no adjacency hazard

---

# 7. Outputs

- Two new table entries correctly decoding `CMP.B -(An),Dn` and
  `CMP.W -(An),Dn`, including correct `pc+=2` advancement, correct
  decrement amounts (with the A7 exception at byte size), and a
  non-collision proof against CMP.L -(An),Dn (R0128), CMP.B/W (An)+,Dn
  (R0127), and CMP.B vs CMP.W's own cross-size non-collision
- `tests/machine/test_cpu_cmp.c` extended with 39 new tests / 77 new
  checks (468 total in this suite)
- **CMP's own Predecrement mechanism 100% COMPLETE — the THIRD of
  CMP's own ten mechanisms to reach that state**

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_B/W_PD_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_b_pd_dn, handle_cmp_w_pd_dn,
                    2 table rows)

tests/machine/
    test_cpu_cmp.c   (cmp_b_pd_opcode()/cmp_w_pd_opcode() helpers,
                       39 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0129 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0129 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (468 checks, including R0012's/R0015's/
  R0124's-R0128's own 391 unchanged) passes;
- all other prior test suites continue to pass unchanged (8424 total
  checks across twenty suites);
- `git diff --stat` on every other pre-R0129 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the decrement amounts are confirmed correct at both sizes, including
  the A7 stack-alignment exception at byte size;
- the comparison result is confirmed NEVER stored at either size;
- X is confirmed NEVER touched at either size;
- non-collision is confirmed against CMP.L -(An),Dn (R0128), CMP.B/W
  (An)+,Dn (R0127), and CMP.B vs CMP.W's own cross-size non-collision.

---

# 10. Observable Result

Given `CMP.B -(A0),D1` at `pc=0x10` with `A0=0x101`, `D1=12`, and
Memory[0x100]=7, `D1` remains `12` (unchanged), `Z` is clear (12 ≠ 7),
`A0` becomes `0x100`, and `pc` advances by exactly 2. Identically for
`CMP.W` at word width (`A0` becomes `0x100` from `0x102`).

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_cmp` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0128: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for CMP). Every other CMP
addressing-mode mechanism. AND/OR/EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB instruction family's own addressing-mode
support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is CMP's own
FOURTH addressing-mode mechanism — Displacement (`CMP.L (d16,An),Dn`,
mirroring ADD's own R0069/SUB's own R0099) — continuing CMP's own
addressing-mode surface toward its full ten-mechanism matrix. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0129_CPU_Cmp_Predecrement_Byte_Word/
    ├── R0129_CPU_Cmp_Predecrement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── cmp_pd_dn_semantics_bw.md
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
