# Release R0076
## CPU Add: Absolute Short Write

**Release ID:** R0076
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0076 decodes and executes `ADD.L Dn,(xxx).W` — R0075's own write-
direction mirror. Like every prior ADD write direction, this is NOT a
plain write — it is a read-modify-write PLUS the extension-word fetch
R0075 already established, but with NO base register at all (the
sign-extended extension word directly IS the address). With this
Release, ADD's own Absolute Short mechanism is fully complete at `.L`
size, both directions — the SIXTH ADD addressing-mode mechanism to
reach that state.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
combining R0060's own opmode (`110`, long `Dn,<ea>`) with R0075's own
ea-mode/sub-mode (`111`/`000`, absolute short). `AM_CPU_OPCODE_ADD_L_DN_AW_MATCH
= 0xD1B8`.

**No new ADR is introduced** — the 75th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

**RE-VERIFIED, NOT ASSUMED: the MASK shape stays IDENTICAL between
read and write direction.** Unlike MOVE's own write-direction Absolute
Short constant (`AM_CPU_OPCODE_MOVE_L_DN_AW_MASK = 0xFFF8`, a
COMPLETELY DIFFERENT mask from MOVE's own read direction), ADD's write
direction reuses R0075's own `0xF1FF` mask unchanged — only the opmode
nibble in MATCH changes (`0xD0B8` → `0xD1B8`), the same pattern
R0060/R0067/R0070/R0073 already established for every prior ADD
mechanism. This is because MOVE's own opcode format packs TWO
independent addressing fields (source AND destination) into one
opcode word, while ADD only ever has ONE `<ea>` field plus a single Dn
field, in either direction. This distinction was checked explicitly
during Gate 0, not assumed from surface similarity to MOVE's own
finding.

The ordering — extension word read first, then the destination
read-modify-write at the resulting effective address — combines
R0060's own read-modify-write shape with R0075's own extension-word-
first, no-base-register ordering. THREE fallible Memory operations
appear in this handler (extension word, destination read, destination
write).

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0076 joint ownership), with 24 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the EIGHTEENTH consecutive Release to leave it
untouched.

All 24 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads a 16-bit
extension word, sign-extends it directly to the effective address (no
register read at all), reads the destination's own current 32-bit
value there, adds a source Dn to it, writes the sum back to that same
effective address, then advances `pc` by 4 — leaving `cpu` and Memory
completely unmodified if ANY of the three Memory operations fails.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_L_DN_AW_MASK`/`MATCH` — public constants
- `handle_add_l_dn_aw` — one new private handler, a read-modify-write
  plus extension-word fetch with no base register, reusing
  `am_memory_read16`/`read32`/`write32` and R0010's own CCR formula,
  all unchanged
- One new table row in `k_opcode_table` (now one hundred and sixty
  entries)
- Host-Side Automated Validation: 24 new tests / 44 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.B/W (xxx).W,Dn` / `Dn,(xxx).W` (byte/word waves)
- Absolute Long, PC-relative displacement/indexed, Immediate — the
  remaining four mode-111 sub-forms
- Every other addressing mode for ADD (already complete: plain
  indirect, postincrement, predecrement, displacement, indexed)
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

R0010 (frozen) — the ADD.L CCR formula. R0060 (frozen) — the
read-modify-write handler shape. R0075 (frozen) — the extension-word-
first, no-base-register ordering and the `0xF1FF` mask shape.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 32 re .` catch-all row's own legend (`W` = absolute short)

---

# 7. Outputs

- One new table entry correctly decoding `ADD.L Dn,(xxx).W`, including
  correct `pc+=4` advancement and correct three-operation ordering
- `tests/machine/test_cpu_add.c` extended with 24 new tests / 44 new
  checks (1572 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own Absolute Short matrix now 100% COMPLETE at `.L` size, both
  directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_L_DN_AW opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_dn_aw, 1 table row)

tests/machine/
    test_cpu_add.c   (extended: add_l_dn_aw_opcode() helper,
                       24 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0076 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (1572 checks, including R0010's/
  R0013's/R0059's-R0075's own 1528 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0076 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the read-modify-write-plus-extension-word fact is confirmed via
  dedicated tests;
- the source register is confirmed unchanged, sign-extension into a
  high address is confirmed via a directed failure test, and a
  zero-address case is confirmed;
- no register operand at all is confirmed — every A register,
  including A7 (usp/ssp), is left completely untouched;
- a full four-quadrant V/C boundary matrix is confirmed;
- THREE failure-point tests are confirmed (extension word, destination
  read, and the documented "read implies write" success confirmation
  is folded into the write-sum test);
- misdecode regression against R0075's own new read-direction row
  PLUS every other ADD write-direction sibling (`ADD.L Dn,(An)`
  R0060, `ADD.L Dn,(An)+` R0064, `ADD.L Dn,-(An)` R0067,
  `ADD.L Dn,(d16,An)` R0070, `ADD.L Dn,(d8,An,Xn)` R0073),
  `ADD.L Dn,Dn` (R0010), and ADDA.L's own opmode-111 shape.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0075's checks, `test_cpu_add`'s extended 1572-check
suite, and the static allocation check — all passing. Given
`ADD.L D1,(0x100).W` (extension word `0x0100`) with `D1` holding `5`
and Memory at `0x100` holding `7`, that Memory location becomes `12`,
`D1` stays `5`, and `pc` advances by exactly 4.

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

As R0001-R0075: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ADD.B/W absolute-short byte/word waves. Absolute long, PC-relative,
immediate (the remaining mode-111 sub-forms). Every other addressing
mode for ADD. SUB/CMP/AND/OR/EOR's own `<ea>` support. Every other
non-MOVE instruction family's own addressing-mode support. JMP, JSR.
No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `ADD.B/W
(xxx).W,Dn`/`Dn,(xxx).W` (R0077, the byte/word absolute-short waves,
mirroring MOVE's own R0045+ byte/word pattern and ADD's own
established practice of following each `.L`-complete mechanism with
its byte/word wave). The choice is made by that Release's own Research
and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0075:

```
releases/
└── R0076_CPU_Add_Absolute_Short_Write/
    ├── R0076_CPU_Add_Absolute_Short_Write.md   (this document)
    ├── specs/
    │   ├── add_dn_aw_semantics.md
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
