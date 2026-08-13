# Release R0078
## CPU Add: Absolute Long

**Release ID:** R0078
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0078 decodes and executes `ADD.L (xxx).L,Dn` — the SEVENTH ADD
addressing-mode mechanism, Absolute Long, mirroring MOVE's own R0049
establishment pattern. Deliberately scoped to `.L` size, read direction
only. This is the SECOND ADD mechanism living in MC68000 addressing
mode 111 (after Absolute Short, R0075-R0077), using sub-mode `001`
instead of `000`.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row.
Same MASK shape as Absolute Short (`0xF1FF`); MATCH derived by flipping
bit 0 of R0075's own `0xD0B8` to select sub-mode `001` instead of
`000`: `AM_CPU_OPCODE_ADD_L_AL_DN_MATCH = 0xD0B9`.

**No new ADR is introduced** — the 77th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

**RE-VERIFIED, NOT ASSUMED: a single 32-bit read suffices, no separate
word-order assembly needed.** Reused directly from MOVE's own R0049
finding: `am_memory_read32` already reads its own four bytes
most-significant-byte-first, exactly the real MC68000's own big-endian
instruction-stream convention for a 32-bit value spanning two
consecutive extension words. This means Absolute Long's own handler
has only TWO fallible Memory operations for the read direction (the
address-word read, then the effective-address read) — the SAME count
as every prior ADD read-direction mechanism with an extension word
(R0069/R0072/R0075), NOT three. An earlier speculation in this
project's own `CPU_MILESTONE_STATE.md` (written at R0077's own freeze,
before this Release's own Gate 0 directly inspected MOVE's own R0049
handler) assumed three fallible reads would be needed; this is
corrected explicitly.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0078 joint ownership), with 19 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the TWENTIETH consecutive Release to leave it
untouched.

One test-authoring bug was caught and fixed during Gate 4 (see Section
9's own note).

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads a 32-bit
absolute address directly with a single `am_memory_read32` call at
`pc+2`, reads the 32-bit value at that address, adds it to a
destination Dn, and advances `pc` by 6 — leaving `cpu` completely
unmodified if EITHER Memory read fails.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_L_AL_DN_MASK`/`MATCH` — public constants
- `handle_add_l_al_dn` — one new private handler, reusing
  `am_memory_read32` (twice) and R0010's own CCR formula, all
  unchanged
- One new table row in `k_opcode_table` (now one hundred and
  sixty-five entries)
- Host-Side Automated Validation: 19 new tests / 37 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.L Dn,(xxx).L` (the write-direction mirror, next Release)
- `ADD.B/W (xxx).L,Dn` / `Dn,(xxx).L` (byte/word waves — note:
  Absolute Long has no meaningful byte/word size distinction on real
  hardware since the address itself is always 32 bits, but the
  operand size still varies; confirm this fresh when reached)
- PC-relative displacement/indexed, Immediate — the remaining three
  mode-111 sub-forms
- Every other addressing mode for ADD (already complete: plain
  indirect, postincrement, predecrement, displacement, indexed,
  absolute short)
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

R0010 (frozen) — the ADD.L CCR formula. R0049 (frozen, MOVE) — the
single-32-bit-read Absolute Long formula and the two-fallible-read
shape for the read direction. R0075 (frozen) — the mode-111
`0xF1FF` MASK shape and no-register-operand finding.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 32 er .` catch-all row's own legend (`L` = absolute long)

---

# 7. Outputs

- One new table entry correctly decoding `ADD.L (xxx).L,Dn`, including
  correct `pc+=6` advancement and correct 32-bit direct-address
  arithmetic
- `tests/machine/test_cpu_add.c` extended with 19 new tests / 37 new
  checks (1695 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own Absolute Long mechanism now established at `.L` size, read
  direction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_L_AL_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_al_dn, 1 table row)

tests/machine/
    test_cpu_add.c   (extended: add_l_al_opcode() helper,
                       19 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0078 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (1695 checks, including R0010's/
  R0013's/R0059's-R0077's own 1658 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0078 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- no sign-extension occurs (confirmed via a directed test using a
  32-bit value with its own top bit set, distinguishing this from
  Absolute Short's own sign-extension finding);
- a zero-address case is confirmed;
- no register operand at all is confirmed — every A register, including
  A7 (usp/ssp), is left completely untouched;
- a full four-quadrant V/C boundary matrix is confirmed;
- TWO distinct failure-point tests are confirmed via dedicated tests
  (the address-word read, and the effective-address read after the
  address word already succeeded — `pc` NOT advanced in either case),
  confirming the two-fallible-read count rather than three;
- misdecode regression against R0075's own already-frozen
  `ADD.L (xxx).W,Dn` (same opmode, different sub-mode), R0059's own
  already-frozen `ADD.L (An),Dn`, `ADD.L Dn,Dn` (R0010), and ADDA.L's
  own opmode-111 shape.

**Errors and fixes (Gate 4):** one failing check was caught on the
first `verify` run —
`test_add_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged`
initially used address `0x000003FC` (1020) for the effective-address
failure, reasoning "+4 exceeds Memory's own 1024-byte range" — but
`0x3FC` through `0x3FF` (1020-1023) are ALL valid addresses, so the
4-byte read at `0x3FC` actually succeeds. Fixed by using `0x00000400`
(1024, genuinely one past the end) instead. WORTH REMEMBERING (a
restatement of R0077's own lesson, now confirmed to apply beyond
byte/word narrowing too): boundary-address arithmetic must be
re-derived explicitly for the EXACT access width in play, not
approximated by "near the edge."

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0077's checks, `test_cpu_add`'s extended 1695-check
suite, and the static allocation check — all passing. Given
`ADD.L (0x00000100).L,D1` with `D1` holding `10` and Memory at `0x100`
holding `20`, `D1` becomes `30` and `pc` advances by exactly 6.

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

As R0001-R0077: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`ADD.L Dn,(xxx).L` (write-direction mirror). ADD's own byte/word
absolute-long waves. PC-relative, immediate (the remaining mode-111
sub-forms). Every other addressing mode for ADD. SUB/CMP/AND/OR/EOR's
own `<ea>` support. Every other non-MOVE instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `ADD.L
Dn,(xxx).L` (R0079, the write-direction mirror, expected to be a
read-modify-write like every ADD write direction so far, combined with
Absolute Long's own single-32-bit-read address formula — verify fresh
via the cached Musashi opcode-table source rather than assuming). The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0077:

```
releases/
└── R0078_CPU_Add_Absolute_Long/
    ├── R0078_CPU_Add_Absolute_Long.md   (this document)
    ├── specs/
    │   ├── add_al_dn_semantics.md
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
