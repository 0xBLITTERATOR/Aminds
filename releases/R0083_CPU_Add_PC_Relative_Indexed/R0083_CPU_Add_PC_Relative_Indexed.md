# Release R0083
## CPU Add: PC-Relative Indexed

**Release ID:** R0083
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0083 decodes and executes `ADD.L (d8,PC,Xn),Dn` — the NINTH ADD
addressing-mode mechanism, Program Counter Indirect with Index (8-Bit
Displacement). It combines two previously-separate, independently-
proven pieces of machinery for the first time in ADD's own history:
R0072's own brief-extension-word decode and three-term sum (Indexed
addressing), and R0081's own program-counter-as-base finding
(PC-relative Displacement addressing), with `cpu->pc + 2` substituted
for `read_address_register(cpu, reg_an)` as the base.

Like PC-relative Displacement, this mechanism has no write direction
on real MC68000 hardware — reused directly from MOVE's own R0055
finding (itself confirmed fresh there via Musashi's own opcode table,
not assumed to transfer from R0053's own finding merely because both
mechanisms are "PC-relative").

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
reusing R0081's own exact MASK shape (`0xF1FF`) with only the fixed
low-3-bit sub-mode selector changed. `AM_CPU_OPCODE_ADD_L_PCIX_DN_MATCH
= 0xD0BB` (from R0081's own `0xD0BA`, changing bits 2-0: `010` ->
`011`).

**No new ADR is introduced** — the 82nd consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

The base value (`cpu->pc + 2`) and the index decode were both reused
directly from MOVE's own R0055 finding — itself independently
re-verified there against a second, separate Musashi function
(`m68ki_get_ea_pcix`, which delegates to the same `m68ki_get_ea_ix`
R0041's own handler is grounded in), confirming the identical
base-capture pattern R0053 first found. No fresh Musashi inspection
was needed for this fact at ADD's own R0083, since it is a property of
PC-relative Indexed addressing in general, not specific to any one
mnemonic.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0083 joint ownership), with 19 new tests, including ADD's own
first NINE-sibling non-collision proof.

One test-authoring bug was caught and fixed during Gate 4 (see Section
9's own note).

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size) that
reads a 16-bit brief extension word, decodes its own index
register/size/displacement sub-fields (R0072's own machinery), computes
the effective address as `(pc+2) + Xn(sign-extended per its own W/L
bit) + sign-extend(disp8)`, adds it to a destination Dn — correctly
advancing `pc` by 4 and leaving `cpu` completely unmodified on either
of the two possible read failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_L_PCIX_DN_MASK`/`MATCH` — public constants,
  reusing R0081's own `0xF1FF` MASK shape
- `handle_add_l_pcix_dn` — one new private handler, combining R0072's
  own extension-word decode/three-term-sum with R0081's own `pc+2`
  base
- One new table row in `k_opcode_table` (now one hundred and
  seventy-four entries)
- Host-Side Automated Validation: 19 new tests / 33 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.L Dn,(d8,PC,Xn)` — **permanently out of scope**, same
  hardware-construction reasoning as R0081's own finding
- `ADD.B/W (d8,PC,Xn),Dn` (byte/word waves) — deferred, natural next
  candidate
- Immediate addressing (mode 111/100) — the final remaining ADD
  addressing-mode sub-form
- Every other addressing mode for ADD (already complete: plain
  indirect, postincrement, predecrement, displacement, indexed,
  absolute short, absolute long, PC-relative displacement)
- SUB/CMP/AND/OR/EOR's own `<ea>` support
- Every other non-MOVE instruction family's own addressing-mode
  support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0010 (frozen) — the ADD.L CCR formula. R0055 (frozen, MOVE) — the
base value, index decode, and "no write direction" finding, all reused
directly. R0072 (frozen) — the brief-extension-word decode, three-term
sum, `read_address_register` reused for the index role, and the
A7-as-index finding. R0081 (frozen) — the `cpu->pc + 2` base value and
the `0xF1FF` MASK shape. R0059/R0069/R0075/R0078 (frozen) — sibling
rows checked in this Release's own nine-sibling non-collision proof.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 32 er .` catch-all row's own legend (lowercase `x` for
  PC-relative indexed)

---

# 7. Outputs

- One new table entry correctly decoding `ADD.L (d8,PC,Xn),Dn`,
  including correct `pc+=4` advancement and a nine-sibling
  non-collision proof
- `tests/machine/test_cpu_add.c` extended with 19 new tests / 33 new
  checks (1934 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own second structurally read-only addressing mechanism,
  confirmed and documented explicitly

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_L_PCIX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_pcix_dn, 1 table row)

tests/machine/
    test_cpu_add.c   (extended: add_l_pcix_opcode() helper, 19 new
                       test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0083 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (1934 checks, including R0010's/
  R0013's/R0059's-R0082's own 1901 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0083 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- both independent failure points are confirmed (extension-word read,
  effective-address read), each leaving `cpu` completely unmodified;
- data-register and address-register index roles are confirmed,
  including sign-extension of a word-sized index;
- A7-as-index is confirmed in both user and supervisor mode;
- every A register is confirmed completely untouched — there is no
  base register at all;
- R0059's own already-frozen `ADD.L (An),Dn`, R0072's own already-
  frozen `ADD.L (d8,An,Xn),Dn`, R0081's own already-frozen `ADD.L
  (d16,PC),Dn`, `ADD.L Dn,Dn` (R0010), and ADDA.L's own opmode-111
  shape are ALL confirmed to still decode to their own real effects,
  unaffected by this Release's own new row.

**Errors and fixes (Gate 4):** one failing check was caught on the
first `verify` run — `test_add_l_pcix_dn_sign_extends_word_sized_index`
initially placed its own target address (`0x0E`) so close to the
opcode word's own placement (`0x10`) that the 4-byte target write
overlapped and clobbered the opcode word itself, corrupting it before
execution even began (manifesting as `AM_ERROR_OPCODE_NOT_IMPLEMENTED`
rather than the intended arithmetic check). Fixed by choosing a larger
8-bit displacement (`0x20` instead of `4`), moving the target address
to `0x2A`, safely clear of the opcode/extension-word region
(`0x10`-`0x13`). WORTH REMEMBERING: whenever a test's own effective
address is computed from a small base plus a small offset, explicitly
verify the resulting address range does not overlap the opcode's own
placement — not just Memory's own outer bounds.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0082's checks, `test_cpu_add`'s extended 1934-check
suite, and the static allocation check — all passing. Given
`ADD.L (4,PC,D2.L),D1` at `pc=0x10` with `D2` holding `8`, `D1` holding
`10`, and the value `20` stored at address `0x1E` (`pc+2+8+4`), `D1`
becomes `30` and `pc` advances by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_add` (see Section 9)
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

As R0001-R0082: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`ADD.L Dn,(d8,PC,Xn)` — permanently out of scope, not merely deferred
(real MC68000 hardware forbids PC-relative destinations). `ADD.B/W
(d8,PC,Xn),Dn` (byte/word waves). Immediate addressing. Every other
addressing mode for ADD. SUB/CMP/AND/OR/EOR's own `<ea>` support.
Every other non-MOVE instruction family's own addressing-mode support.
JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `ADD.B/W
(d8,PC,Xn),Dn` (PC-relative Indexed's own byte/word read wave,
completing this mechanism's own coverage since there is no write
direction to wait for); or beginning Immediate addressing (mode
111/100, expected to be the SIMPLEST remaining ADD mechanism and the
final remaining addressing-mode sub-form). The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0082:

```
releases/
└── R0083_CPU_Add_PC_Relative_Indexed/
    ├── R0083_CPU_Add_PC_Relative_Indexed.md   (this document)
    ├── specs/
    │   ├── add_pcix_dn_semantics.md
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
