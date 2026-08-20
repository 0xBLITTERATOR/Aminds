# Release R0206
## CPU Or: PC-Relative Displacement Byte/Word

**Release ID:** R0206
**Status:** FROZEN (2026-08-20 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0206 decodes and executes `OR.B (d16,PC),Dn` and `OR.W (d16,PC),Dn` —
R0205's own byte/word second wave. Mirrors ADD's own R0082/SUB's own
R0118/CMP's own R0139 analogous waves at the identical mechanism.
Deliberately does NOT mirror AND's own R0172 transition — AND never
implemented this byte/word wave at all (a genuine gap discovered
during this Release's own Gate 0, tracked in `CPU_MILESTONE_STATE.md`'s
own Known Architectural Gaps Registry). With this Release, OR's own
PC-Relative Displacement mechanism is fully complete — all three
sizes, its own ONLY direction (this mechanism permanently has no write
direction, confirmed at R0205). This is the EIGHTH OR addressing-mode
mechanism to reach full completion.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows
(not four — there is no write-direction pair to add, unlike every
prior byte/word wave), combining R0179's own opmode substitution with
R0205's own ea-mode `111`/sub-mode `010`. `AM_CPU_OPCODE_OR_B_PCDI_DN_MATCH
= 0x803A`, `OR_W_PCDI_DN_MATCH = 0x807A`.

**No new ADR is introduced.**

No new helper is introduced — the byte/word handlers narrow the width
of the already-proven `.L` PC-Relative Displacement shape (R0205),
reusing the identical `pc+2` base formula unchanged, combined with
R0179's own two-sided partial-width OR idiom.

`tests/machine/test_cpu_or.c` is **extended in place**, with 40 new
tests. All 40 passed on the first full build/test run — zero
test-authoring bugs. Every "poisoned register" literal was re-derived
fresh for OR's own `|` semantics, continuing the discipline established
at R0200.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers covering the
byte/word PC-Relative Displacement matrix for OR: two pure-read
handlers (reusing R0205's own shape, narrowed) — there is no
write-direction pair, since this mechanism has none at any size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_B_PCDI_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_OR_W_PCDI_DN_MASK`/`MATCH` — public constants
- `handle_or_b_pcdi_dn`, `handle_or_w_pcdi_dn` — two new private
  handlers, reusing `am_memory_read8`/`read16` and R0019's own
  byte/word CCR formula, all unchanged
- Two new table rows in `k_opcode_table` (now three hundred and
  fifty-eight entries)
- Host-Side Automated Validation: 40 new tests / 67 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked)

### Excluded

- `OR.B/W Dn,(d16,PC)` — **permanently out of scope**, same reason as
  R0205's own `.L`-size write direction (real hardware forbids
  PC-relative destinations)
- `OR.L (d8,PC,Xn),Dn` (PC-relative Indexed, the ninth mechanism)
- Immediate addressing (mode 111/100)
- Every other addressing mode for OR (already complete: plain
  indirect, postincrement, predecrement, displacement, indexed,
  absolute short, absolute long)
- EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction
  family's own addressing-mode support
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

R0019 (frozen) — the OR.B/W CCR formula. R0179 (frozen) — the
byte/word narrow-read two-sided partial-width finding for plain
indirect. R0205 (frozen) — the PC-Relative Displacement mechanism,
`pc+2` base formula, and the "no write direction" finding at `.L`
size. ADD's own R0082/SUB's own R0118/CMP's own R0139 — the
established byte/word-wave-at-this-mechanism pattern OR correctly
follows (unlike AND's own R0172, which skipped it).

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `or 8/16 er .` catch-all rows' own legend (lowercase `d` for
  PC-relative displacement at both sizes)
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_B_PCDI_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_b_pcdi_dn` — the
  byte/word PC-relative Displacement template, confirmed by direct
  inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `OR.B/W (d16,PC),Dn`,
  including correct `pc+=4` advancement
- `tests/machine/test_cpu_or.c` extended with 40 new tests / 67 new
  checks (1844 total in this suite)
- All other prior test files (including `test_cpu_and.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- OR's own PC-Relative Displacement matrix now 100% COMPLETE at all
  three sizes, its own only direction — the EIGHTH of OR's own ten
  addressing-mode mechanisms to reach that full state

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_B/W_PCDI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_or_b_pcdi_dn, handle_or_w_pcdi_dn,
                    2 table rows)

tests/machine/
    test_cpu_or.c   (extended: or_b_pcdi_opcode()/or_w_pcdi_opcode()
                      helpers, 40 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_and.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0206 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (1844 checks, including R0016's/
  R0019's/R0177-R0205's own 1777 unchanged) passes;
- all other prior test suites (including `test_cpu_and`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0206 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- narrow reads are re-confirmed via dedicated tests at both sizes;
- no register operand at all is confirmed explicitly at every size —
  the base is the program counter itself;
- misdecode regression against R0179's own byte/word plain-indirect
  row, R0191's own byte/word Displacement row, R0205's own `.L`
  PC-relative row, R0019's own `Dn,Dn` row, DIVU.W's own opmode-011
  shape, and each other's own new sibling row within this Release.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0205's checks, `test_cpu_or`'s extended 1844-check
suite, and the static allocation check — all passing. Given `OR.B
(16,PC),D1` at `pc=0x10` with `D1` holding `0xF0` and the byte value
`0x0F` stored at address `0x22` (`pc+2+16`), `D1`'s own low byte
becomes `0xFF` and `pc` advances by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_or` (see Section 9)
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

As R0001-R0205: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`OR.B/W Dn,(d16,PC)` — permanently out of scope. `OR.L
(d8,PC,Xn),Dn` (PC-relative Indexed). Immediate addressing. Every
other addressing mode for OR. EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. With OR's own PC-Relative
Displacement mechanism now fully complete, the natural candidate is
`OR.L (d8,PC,Xn),Dn` (R0207, PC-relative Indexed, sub-mode `011`, the
ninth mechanism), or beginning Immediate addressing (mode 111/100,
likely the simplest remaining OR mechanism). The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0205:

```
releases/
└── R0206_CPU_Or_Pc_Relative_Displacement_Byte_Word/
    ├── R0206_CPU_Or_Pc_Relative_Displacement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── or_pcdi_dn_semantics_bw.md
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
