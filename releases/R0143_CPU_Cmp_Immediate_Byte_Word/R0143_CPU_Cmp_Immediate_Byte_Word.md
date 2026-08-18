# Release R0143
## CPU Cmp: Immediate, Byte/Word

**Release ID:** R0143
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0143 decodes and executes `CMP.B #imm,Dn` and `CMP.W #imm,Dn` —
Immediate's own byte/word wave, bundled into one Release as CMP's own
structural guarantee. **This Release closes CMP's own Immediate
mechanism (the TENTH and final of ten) and, with it, CMP's own ENTIRE
addressing-mode surface reaches 100% completion** — matching ADD's own
R0059-R0086 and SUB's own R0087-R0122 precedent.

---

# 2. Architectural Rationale

Same opmode-weight step used at every prior CMP mechanism's own
byte/word wave: from `.L`'s own opmode `010` (`MATCH = 0xB0BC`,
R0142), byte is opmode `000` (`MATCH = 0xB03C`, step `-0x80`) and word
is opmode `001` (`MATCH = 0xB07C`, step `-0x40`). `MASK = 0xF1FF`
unchanged (the register field `100` still selects Immediate regardless
of the opmode field), reused directly from ADD's own R0086 finding.

**No new ADR is introduced** — the 20th consecutive Release reaching
this determination since R0123's own ADR-0008 reset the count.

Both sizes read a FULL 16-bit word regardless of width, confirmed by
direct inspection of ADD's own `handle_add_b_imm_dn`: the low byte of
a 16-bit read is used for `.B` (the high byte is padding, per the
68000's own never-odd-length-instruction rule), the full 16-bit read
is used for `.W`. ONE fallible operation per size (the immediate value
itself — no effective-address computation at all, reused from R0142's
own finding). `pc` advances by 4 at both sizes. CCR reuses CMP.B/W
(An),Dn's own R0125 formula (N/Z/V/C from the narrow-width result; X
never touched). No base/index register, nothing to alias A7 against.

`tests/machine/test_cpu_cmp.c` is **extended in place** with 26 new
tests (49 new checks). All 26 passed on the first full build/test
run — zero test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (`.B`, `.W`; CMP's
own only direction) that each read a 16-bit immediate extension word
directly from `pc+2` (using only the low byte for `.B`), compute
destination-minus-source purely to set N/Z/V/C at the narrow width,
and store the comparison result nowhere.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_B_IMM_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_CMP_W_IMM_DN_MASK`/`MATCH` — public constants
- `handle_cmp_b_imm_dn`, `handle_cmp_w_imm_dn` — two new private
  handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  sixty-four entries)
- Host-Side Automated Validation: 26 new tests / 49 new checks added
  to `tests/machine/test_cpu_cmp.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist for CMP at any mechanism,
  and Immediate has no destination form for any instruction)
- AND/OR/EOR's own `<ea>` support — now the natural next work, but
  explicitly not begun by this Release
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

R0142 (frozen, CMP.L #imm,Dn) — the single-fallible-read Immediate
machinery, reused directly. R0125 (frozen, CMP.B/W (An),Dn) — the
narrow-width CCR formula.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_CMP_L_IMM_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_cmp_l_imm_dn` —
  reused directly as the byte/word narrowing template

---

# 7. Outputs

- Two new table entries correctly decoding `CMP.B #imm,Dn` and
  `CMP.W #imm,Dn`, including correct `pc+=4` advancement, correct
  low-byte-only usage at byte width, and non-collision proofs against
  CMP.L #imm,Dn (R0142), CMP.B/W (An),Dn (R0125), and each other
- `tests/machine/test_cpu_cmp.c` extended with 26 new tests / 49 new
  checks (1095 total in this suite)
- **CMP's own entire addressing-mode surface 100% complete — all ten
  mechanisms, every size, its own single (comparison) direction
  throughout**

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_B_IMM_DN, CMP_W_IMM_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_b_imm_dn, handle_cmp_w_imm_dn,
                    2 table rows)

tests/machine/
    test_cpu_cmp.c   (cmp_b_imm_opcode(), cmp_w_imm_opcode() helpers,
                       26 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0143 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0143 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (1095 checks, including R0012's-R0142's
  own 1046 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0143 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the low-byte-only usage at byte width is confirmed via a directed
  test (a high-byte-padding value must not affect the comparison);
- the single fallible read is confirmed at both sizes;
- non-collision is confirmed against CMP.L #imm,Dn (R0142), CMP.B/W
  (An),Dn (R0125), and, for `.W`, the sibling `.B` shape;
- **CMP's own addressing-mode surface is confirmed complete: all ten
  mechanisms (Address Register Indirect, Postincrement, Predecrement,
  Displacement, Indexed, Absolute Short, Absolute Long, PC-relative
  Displacement, PC-relative Indexed, Immediate) each have every size
  CMP itself supports for that mechanism.**

---

# 10. Observable Result

Given `CMP.B #4,D1` at `pc=0x10` with `D1=8`, `D1` remains `8`
(unchanged), `Z` is clear (8 ≠ 4), `N` is clear, and `pc` advances by
exactly 4.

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

As R0001-R0142: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for CMP or for Immediate on
any instruction). AND/OR/EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB instruction family's own addressing-mode
support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With CMP's own entire addressing-mode
surface now complete, the natural candidate is AND's own `<ea>` phase
— its write-direction shape (read-modify-write) was pre-confirmed
against Musashi at R0124's own Gate 0, so its own opening Release can
proceed directly to establishing its first non-Dn,Dn mechanism (Address
Register Indirect), mirroring ADD's/SUB's own establishment sequence.
The choice, and any needed re-scoping of the milestone's remaining
work, is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0143_CPU_Cmp_Immediate_Byte_Word/
    ├── R0143_CPU_Cmp_Immediate_Byte_Word.md   (this document)
    ├── specs/
    │   ├── cmp_imm_dn_semantics_bw.md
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
