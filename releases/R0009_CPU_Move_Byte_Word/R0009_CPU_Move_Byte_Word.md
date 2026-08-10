# Release R0009
## CPU Move Byte/Word

**Release ID:** R0009
**Status:** FROZEN (2026-08-10 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0009 decodes and executes MOVE.B Dn,Dn and MOVE.W Dn,Dn — the
deferred "second wave" R0008's own Release Document (Section 15)
explicitly named. Both introduce two-sided partial-width handling:
reading only the low byte/word of the SOURCE register (discarding its
stale upper bits without letting them leak into the copied value or
N/Z) while writing that same low byte/word into the DESTINATION
register (preserving the destination's own stale upper bits) — a
combination neither R0007 (single register, EXT.W read-and-wrote the
same one) nor R0008 (full 32-bit only) has exercised.

It continues the Roadmap's CPU Architecture milestone, building on
R0008's MOVE.L Dn,Dn.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more rows,
mechanically the same "N+1th row" every Release since R0005 has
added. The new thing is a handler body combining two already-existing
idioms in the same function — EXT.W's masked-preserve store (R0007),
applied to the destination; EXT.W's widen-for-flags-only trick,
applied to a value read from the source. This is a data-flow detail,
not an architectural-boundary change per Manifest §7.5. **No new ADR
is introduced.** There was no prior speculation to reverse here
either — R0008 named the deferral reason but never claimed it would
need its own ADR — making this determination more clear-cut than
R0007's and R0008's, the 4th consecutive Release reaching it. See
`docs/README.md`.

`tests/machine/test_cpu_move.c` is **extended in place**, not forked:
MOVE.B/W Dn,Dn is the same mnemonic that file already owns. This is a
planned, Gate-0-anticipated *addition* of this Release's own opcodes
to this Release's own mnemonic's continuation file — categorically
different from R0007's unplanned *correction* to `test_cpu_swap.c`
(an unrelated mnemonic's test, discovered false only at Gate 4). The
zero-diff regression discipline's purpose ("proving unrelated
instructions' behavior wasn't disturbed") doesn't apply to a
mnemonic's own file being extended by that mnemonic's next wave, the
same way `am_cpu.c`/`am_cpu.h` are extended every Release without
being a violation.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that correctly
copy a byte/word slice between two registers — discarding the
source's stale upper bits, preserving the destination's stale upper
bits, and computing N/Z from the narrow slice, not the full 32-bit
register — while correctly rejecting the two distinct, real
destination-mode-`001` adjacency hazards (reserved/illegal for `.B`,
legitimate MOVEA.W for `.W`).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_B_DN_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_MOVE_W_DN_DN_MASK`/`MATCH` — public constants
- `handle_move_b_dn_dn`, `handle_move_w_dn_dn` — two new private
  handlers, reusing `set_nz_flags` and the EXT.W-established idioms
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 65 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked — see
  Section 2)

### Excluded

- Any memory-addressing-mode form of MOVE.B/W — Dn-direct only, both
  sides
- MOVEA.B (does not exist on real hardware) and MOVEA.W (a different
  mnemonic) — both correctly excluded by the masks, verified by
  dedicated regression tests
- `AM_CPU_SR_X` — no instruction in this Release touches it (5th
  consecutive deferral, R0003-R0009)
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0008 (frozen) — the dispatch table (ADR-0007), CCR masks, MOVE.L
Dn,Dn, and `test_cpu_move.c`'s existing test surface, which this
Release extends.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0008's frozen state (MOVE.L Dn,Dn, `move_semantics.md`) as the
  concrete constraint this Release builds on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — encoding/CCR facts
  reused directly from R0008's already-verified derivation; the
  MOVE.B/MOVEA.B illegal-adjacency fact freshly verified this session
  via web search

---

# 7. Outputs

- Two new table entries decoding MOVE.B Dn,Dn and MOVE.W Dn,Dn
  correctly, including two-sided partial-width handling and both
  distinct adjacency exclusions
- `tests/machine/test_cpu_move.c` extended with 65 new checks (339
  total across all ten suites); R0008's own 29 checks remain
  textually present and passing, verified by inspection (the diff
  contains no deletions of R0008 test logic — only the header
  comment, a generalized `move_opcode()` helper signature, and
  `main()`'s call list)
- All six pre-R0008 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_B_DN_DN / MOVE_W_DN_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_move_b_dn_dn, handle_move_w_dn_dn, 2 table rows)

tests/machine/
    test_cpu_move.c   (extended: generalized move_opcode(), 38 new test
                        functions grouped by size, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and the six pre-R0008 test files are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0009 is considered complete when:

- `aminds_machine` and all nine test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (including R0008's original 29 and
  R0009's new 65) passes;
- all seven prior test suites continue to pass unchanged;
- `git diff --stat` on the six pre-R0008 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c` and
  `include/aminds/am_machine.h` is empty.

### Note: `test_cpu_move.c`'s extension is not a regression-discipline violation

Unlike R0007's necessary correction to `test_cpu_swap.c` (an
unplanned fix to an unrelated mnemonic's test, logged as a deviation),
R0009's edit to `test_cpu_move.c` is a **planned, same-mnemonic
addition** anticipated in R0008's own Section 15 and confirmed at
Gate 0 of this Release. It corrects nothing that was true and is now
false. See Section 2 above and `docs/README.md`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0008's checks, `test_cpu_move`'s now-94-check total
(339 across all ten suites), and the static allocation check — all
passing. Given `D0 = 0x12345678`, `MOVE.B D0,D1` copies only `0x78`
into D1's low byte (preserving D1's upper 24 bits), `MOVE.W D0,D1`
copies `0x5678` into D1's low word (preserving D1's upper 16 bits),
and `MOVE.L D0,D1` copies the entire value — the first time Aminds
demonstrates that three sibling instructions sharing one mask shape
correctly dispatch to three different, size-appropriate behaviors.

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

As R0001-R0008: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

No memory-addressing forms of MOVE.B/W. No MOVEA.B/MOVEA.W. No
`AM_CPU_SR_X`. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The MOVE Dn,Dn family is now
complete for all three sizes. Candidates include further CPU
Architecture work (arithmetic, branches, memory-addressing modes) or
the deferred Raspberry Pi 4 Platform Bring-Up once the ordered
hardware arrives. The choice is made by that Release's own Research
and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0008:

```
releases/
└── R0009_CPU_Move_Byte_Word/
    ├── R0009_CPU_Move_Byte_Word.md   (this document)
    ├── specs/
    │   ├── move_semantics_bw.md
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
