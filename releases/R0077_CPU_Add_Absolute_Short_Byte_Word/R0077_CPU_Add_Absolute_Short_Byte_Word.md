# Release R0077
## CPU Add: Absolute Short Byte/Word

**Release ID:** R0077
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0077 decodes and executes `ADD.B (xxx).W,Dn`, `ADD.W (xxx).W,Dn`,
`ADD.B Dn,(xxx).W` and `ADD.W Dn,(xxx).W` — R0075's/R0076's own
byte/word second wave. Mirroring R0061's/R0065's/R0068's/R0071's/
R0074's own analogous waves for the prior five mechanisms, this
Release confirms — explicitly, not by silent omission — that Absolute
Short's own lack of any register operand means there is no A7
involvement whatsoever, at either size, in either direction. With this
Release, ADD's own Absolute Short mechanism is fully complete at all
three sizes, both directions — the SIXTH ADD addressing-mode mechanism
to reach that state at every size it supports.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: four more table rows,
combining R0061's/R0062's own opmode substitution with R0075's/R0076's
own ea-mode/sub-mode `111`/`000`. `AM_CPU_OPCODE_ADD_B_AW_DN_MATCH =
0xD038`, `ADD_W_AW_DN_MATCH = 0xD078`, `ADD_B_DN_AW_MATCH = 0xD138`,
`ADD_W_DN_AW_MATCH = 0xD178`.

**No new ADR is introduced** — the 76th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

No new helper is introduced — the byte/word handlers narrow the width
of the already-proven `.L` Absolute Short shape (R0075/R0076), with no
register read to reconsider at any size, in either direction.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0077 joint ownership), with 48 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the NINETEENTH consecutive Release to leave it
untouched.

All 48 new tests passed on the first full build/test run, after
correcting two test-authoring bugs caught during Gate 4 (see Section
9's own "Errors and fixes" note in `docs/README.md`).

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers covering the
byte/word Absolute Short matrix for ADD: two pure-read handlers
(reusing R0075's own shape, narrowed) and two read-modify-write
handlers (reusing R0076's own shape, narrowed), each with no register
read at any size, in either direction.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_B_AW_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_AW_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_B_DN_AW_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_DN_AW_MASK`/`MATCH` — public constants
- `handle_add_b_aw_dn`, `handle_add_w_aw_dn`, `handle_add_b_dn_aw`,
  `handle_add_w_dn_aw` — four new private handlers, reusing
  `am_memory_read8`/`read16`/`write8`/`write16` and R0013's own
  byte/word CCR formula, all unchanged
- Four new table rows in `k_opcode_table` (now one hundred and
  sixty-four entries)
- Host-Side Automated Validation: 48 new tests / 86 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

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

R0013 (frozen) — the ADD.B/W CCR formula. R0061/R0062 (frozen) — the
byte/word narrow-read/write finding for plain indirect. R0075/R0076
(frozen) — the Absolute Short mechanism and no-base-register ordering
at `.L` size.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 8/16 er .` / `add 8/16 re .` catch-all rows' own legend
  (including `W` for absolute short at both sizes, both directions)

---

# 7. Outputs

- Four new table entries correctly decoding `ADD.B/W (xxx).W,Dn`/
  `Dn,(xxx).W`, including correct `pc+=4` advancement
- `tests/machine/test_cpu_add.c` extended with 48 new tests / 86 new
  checks (1658 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own Absolute Short matrix now 100% COMPLETE at all three
  sizes, both directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_B/W_AW_DN, ADD_B/W_DN_AW opcode constants)

src/machine/
    am_cpu.c      (add handle_add_b_aw_dn, handle_add_w_aw_dn,
                    handle_add_b_dn_aw, handle_add_w_dn_aw,
                    4 table rows)

tests/machine/
    test_cpu_add.c   (extended: add_b_aw_opcode()/add_w_aw_opcode()/
                       add_b_dn_aw_opcode()/add_w_dn_aw_opcode()
                       helpers, 48 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0077 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (1658 checks, including R0010's/
  R0013's/R0059's-R0076's own 1572 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0077 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- narrow reads (read direction) and read-modify-write (write
  direction) are both re-confirmed via dedicated tests at both sizes;
- no register operand at all, no A7 involvement whatsoever, is
  confirmed explicitly at every size, in both directions;
- misdecode regression against R0061's/R0062's own byte/word
  plain-indirect rows, R0075's/R0076's own `.L` absolute-short rows,
  and each other's own new sibling rows within this Release.

**Errors and fixes (Gate 4):** two failing checks were caught on the
first `verify` run — both `_source_read_failure_leaves_cpu_completely_unchanged`/
`_destination_read_failure_leaves_cpu_completely_unchanged` byte-sized
tests initially used extension-word address `0x03FF`, which is the
LAST valid byte offset in this project's own 1024-byte interim Memory
(valid indices `0..1023`), so the read actually SUCCEEDED rather than
failing as intended — a copy-paste artifact from the `.L`-size
version's own out-of-range address, which needed 4 bytes of headroom
and so correctly failed at that same offset. Fixed by using `0x0400`
(1024, genuinely one past the end) for both byte-sized failure tests.
The `.W`-sized equivalents were unaffected (a 2-byte read at `0x03FF`
already extends one byte past the end). WORTH REMEMBERING: an
out-of-range address chosen for a wider size does not automatically
stay out-of-range when narrowed to a smaller size — re-verify the
boundary arithmetic explicitly per size rather than reusing the same
literal.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0076's checks, `test_cpu_add`'s extended 1658-check
suite, and the static allocation check — all passing. Given `ADD.B
(0x0100).W,D1` with `D1` holding `4` and Memory at `0x100` holding `1`,
`D1`'s own low byte becomes `5` and `pc` advances by exactly 4.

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

As R0001-R0076: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Absolute long, PC-relative, immediate (the remaining mode-111
sub-forms). Every other addressing mode for ADD. SUB/CMP/AND/OR/EOR's
own `<ea>` support. Every other non-MOVE instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. With ADD's own Absolute Short
mechanism now fully complete, the natural candidate is `ADD.L
(xxx).L,Dn` (R0078+, Absolute Long, sub-mode `001`), the next mode-111
sub-form, expected to reuse Absolute Short's own "extension word IS
the address, no register read at all" shape but with a 32-bit
(two-word) extension instead of a 16-bit sign-extended one — to be
verified fresh via MOVE's own Absolute Long finding rather than
assumed. The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0076:

```
releases/
└── R0077_CPU_Add_Absolute_Short_Byte_Word/
    ├── R0077_CPU_Add_Absolute_Short_Byte_Word.md   (this document)
    ├── specs/
    │   ├── add_aw_dn_semantics_bw.md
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
