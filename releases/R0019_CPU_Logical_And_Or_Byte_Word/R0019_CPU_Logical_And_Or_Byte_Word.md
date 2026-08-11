# Release R0019
## CPU Logical: AND.B/W Dn,Dn, OR.B/W Dn,Dn

**Release ID:** R0019
**Status:** FROZEN (2026-08-11 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0019 decodes and executes AND.B Dn,Dn, AND.W Dn,Dn, OR.B Dn,Dn, and
OR.W Dn,Dn — each mnemonic's own "second wave" deferred since R0016,
bundled together in one Release the same way R0016 itself bundled
AND.L and OR.L (two mnemonics, zero new mechanism between them).
Francesco explicitly requested both be included together. With this
Release, AND and OR reach the same all-three-sizes-complete state
ADD, SUB, CMP, and EOR already hold.

It continues the Roadmap's CPU Architecture milestone's Logical
family, building on R0016 and R0018.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: four more table rows.
**No new ADR is introduced** — the 14th consecutive Release reaching
this determination. Combining the already-proven two-sided
partial-width idiom (MOVE.B/W, R0009; ADD.B/W, R0013) with AND/OR's
own already-proven forward register roles and fixed V/C-clear CCR
shape (their own `.L` forms, R0016) is a data-flow detail, not a
boundary change. Unlike EOR.L (R0017) or EOR.B/W (R0018), no genuinely
new mechanism is introduced here — AND and OR were never reversed-role
the way EOR is. See `docs/README.md`.

**No cross-mnemonic correction needed this time.** Checked directly
(`grep` across all `tests/machine/*.c` for `0xC000`/`0xC040`/
`0x8000`/`0x8040`): no existing regression-opcode constant in any
other file collides with these four new matches. Unlike R0018's EOR.B
correction to `test_cpu_cmp.c`, this Release is a clean "own file, own
mnemonic" pure addition for both AND and OR. See
`specs/logical_and_or_semantics_bw.md`.

`tests/machine/test_cpu_and.c` and `tests/machine/test_cpu_or.c` are
each **extended in place**, not forked — same mnemonic, joint R0016+
R0019 ownership, mirroring `test_cpu_add.c`'s and `test_cpu_sub.c`'s
own precedent exactly, now applied to two files in one Release the
same way R0016 touched two files in one Release.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers that correctly
AND/OR a byte/word slice from one data register into another, using
AND/OR's own forward register roles (destination in bits 11-9, source
in bits 2-0 — never reversed) combined with the two-sided
partial-width idiom (source's stale upper bits discarded on read,
destination's stale upper bits preserved on write) — computing N/Z
from the narrow result, unconditionally clearing V/C, leaving X
untouched — while correctly excluding MULU.W-shaped and DIVU.W-shaped
opcodes at each new size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_B_DN_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_AND_W_DN_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_OR_B_DN_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_OR_W_DN_DN_MASK`/`MATCH` — public constants
- `handle_and_b_dn_dn`, `handle_and_w_dn_dn`, `handle_or_b_dn_dn`,
  `handle_or_w_dn_dn` — four new private handlers
- Four new table rows in `k_opcode_table`
- Host-Side Automated Validation: `tests/machine/test_cpu_and.c` and
  `tests/machine/test_cpu_or.c`, each extended in place (77 new checks
  per file, 113 total in each)

### Excluded

- ANDI/ORI (immediate forms)
- EOR.B/W's own family — already complete (R0017/R0018)
- MULU/MULS/DIVU/DIVS (distinct mnemonics sharing AND/OR's own top
  nibble at different opmode values — correctly excluded but not
  implemented)
- Any memory-addressing-mode form of AND/OR — Dn-direct only, both
  sides
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0016 (frozen) — the dispatch table (ADR-0007), AND.L/OR.L's own
forward-role, fixed-V/C-clear CCR shape, and both test files' existing
test surface. R0013 (frozen) — the two-sided partial-width idiom
(source's stale bits discarded on read, destination's stale bits
preserved on write), reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0016's frozen state (AND.L/OR.L, `logical_semantics.md`) and
  R0013's frozen state (ADD.B/W, `add_semantics_bw.md`) as the
  concrete constraints this Release builds on - no new web search
  needed
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- Four new table entries correctly decoding AND.B/W and OR.B/W Dn,Dn,
  including the two-sided partial-width read/write, the fixed
  V/C-clear CCR computation, and the MULU.W/DIVU.W exclusions
- `tests/machine/test_cpu_and.c` extended with 77 new checks (113
  total in this suite)
- `tests/machine/test_cpu_or.c` extended with 77 new checks (113
  total in this suite)
- 1072 checks total across all fifteen suites
- All thirteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_B/W_DN_DN, OR_B/W_DN_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_and_b/w_dn_dn, handle_or_b/w_dn_dn, 4 table rows)

tests/machine/
    test_cpu_and.c   (extended: generalized and_opcode(), new .B/.W
                       sections, one cross-size test, updated main())
    test_cpu_or.c    (same treatment, OR instead of AND)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and all thirteen other pre-R0019 test files
are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0019 is considered complete when:

- `aminds_machine` and all fifteen test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (113 checks) and `test_cpu_or` (113
  checks) passes;
- all thirteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all thirteen other pre-R0019 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- the partial-width read/write shape is sanity-traced by hand for at
  least one new handler during Gate 4 (no boundary-matrix
  hand-verification needed — V/C are unconditionally cleared, not
  data-dependent).

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0018's checks, `test_cpu_and`'s 113-check suite,
`test_cpu_or`'s 113-check suite, and the static allocation check — all
passing (1072 total). Given `AND.B D0,D1` with `D1 = 0x000000F0` and
`D0 = 0x0000003C`, `D1` becomes `0x00000030`. Given `OR.B D0,D1` with
`D1 = 0x0000000F` and `D0 = 0x000000F0`, `D1` becomes `0x000000FF`. In
both cases only the low byte of `D1` changes; its upper 24 bits and
`D0` (the source) are untouched.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_and` and `test_cpu_or`
  (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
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

As R0001-R0018: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ANDI/ORI (immediate forms). MULU/MULS/DIVU/DIVS. No memory-addressing
forms of AND/OR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With ADD, SUB, CMP, AND, OR, and EOR
all complete at every size, the CPU Architecture milestone's
register-direct Dn,Dn instruction set is now fully saturated for these
six mnemonics. Candidates: Bcc (branch instructions, still not yet
built — first PC-relative/condition-reading mechanism); memory-
addressing modes (a genuinely larger architectural step, likely
needing a new ADR for effective-address computation); or the deferred
Raspberry Pi 4 Platform Bring-Up once the ordered hardware arrives.
The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0018:

```
releases/
└── R0019_CPU_Logical_And_Or_Byte_Word/
    ├── R0019_CPU_Logical_And_Or_Byte_Word.md   (this document)
    ├── specs/
    │   ├── logical_and_or_semantics_bw.md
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
