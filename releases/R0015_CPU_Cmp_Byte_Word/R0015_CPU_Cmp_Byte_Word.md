# Release R0015
## CPU Arithmetic: CMP.B/W Dn,Dn

**Release ID:** R0015
**Status:** FROZEN (2026-08-10 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0015 decodes and executes CMP.B Dn,Dn and CMP.W Dn,Dn — the last
remaining "second wave" among the three original arithmetic mnemonics
(ADD, SUB, CMP), named by both R0013 and R0014. With this Release, ADD,
SUB, and CMP Dn,Dn are all complete at all three sizes (.B/.W/.L),
mirroring MOVE's own R0008→R0009 completion.

It continues the Roadmap's CPU Architecture milestone's Arithmetic
family, building on R0012.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
**No new ADR is introduced** — the 10th consecutive Release reaching
this determination. ADR-0007 already settles "no shared/branching
handlers" for the three CMP size-form handlers' independence. See
`docs/README.md`.

**The third occurrence of the "own regression opcodes now real"
pattern**: `tests/machine/test_cpu_cmp.c` (R0012) already defines
opcodes `0xB000`/`0xB040` (dst=src=D0) as misdecode-regression opcodes
asserting `AM_ERROR_OPCODE_NOT_IMPLEMENTED`. Both are now real, legal
`CMP.B D0,D0`/`CMP.W D0,D0` encodings. Following R0013/R0014's own
established precedent: both tests are **updated in place**. The
result is the sharpest version of this pattern: `D0` compared to
itself sets `Z` and modifies **nothing at all** - not even a computed
value the way ADD's self-doubling or SUB's always-zero cases still
involved a write. See `docs/README.md`.

`tests/machine/test_cpu_cmp.c` is **extended in place**, not forked,
mirroring `test_cpu_add.c`'s and `test_cpu_sub.c`'s own precedent
exactly.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that correctly
compare a byte/word slice between two registers — computing N/Z/V/C
from the narrow slice's own arithmetic using SUB.B/W's borrow/overflow
formulas, leaving X untouched, and never writing any register — while
correctly excluding CMPA.W (CMPA.B doesn't exist).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_B_DN_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_CMP_W_DN_DN_MASK`/`MATCH` — public constants
- `handle_cmp_b_dn_dn`, `handle_cmp_w_dn_dn` — two new private
  handlers
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 75 new checks added to
  `tests/machine/test_cpu_cmp.c` (extended, not forked), including two
  planned corrections to R0012's own now-invalidated regression tests

### Excluded

- CMPA.B (does not exist on real hardware) and CMPA.W (a different
  mnemonic) — both correctly excluded, verified by a dedicated
  regression test for CMPA.W
- CMPM (memory-to-memory, restricted addressing, different mnemonic)
- CMPI (immediate compare)
- Any memory-addressing-mode form of CMP.B/W — Dn-direct only, both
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

R0012 (frozen) — the dispatch table (ADR-0007), CMP.L Dn,Dn's
never-stores/X-unaffected shape, and `test_cpu_cmp.c`'s existing test
surface. R0014 (frozen) — SUB.B/W's own borrow/overflow formulas at
narrow width, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0012's frozen state (CMP.L Dn,Dn, `cmp_semantics.md`) and R0014's
  frozen state (SUB.B/W Dn,Dn, `sub_semantics_bw.md`) as the concrete
  constraints this Release builds on - no new web search needed
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- Two new table entries correctly decoding CMP.B Dn,Dn and CMP.W
  Dn,Dn, including narrow-width V/C computation (SUB.B/W's formulas),
  X left unaffected, and the CMPA.W exclusion
- `tests/machine/test_cpu_cmp.c` extended with 75 new checks (116
  total in this suite, 712 across all twelve suites); R0012's own 20
  test functions remain textually present, with two updated in place
- All eleven other pre-R0015 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_B_DN_DN / CMP_W_DN_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_b_dn_dn, handle_cmp_w_dn_dn, 2 table rows)

tests/machine/
    test_cpu_cmp.c   (extended: generalized cmp_opcode(), 2 tests updated
                       in place, ~40 new test functions grouped by size,
                       updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and the eleven other pre-R0015 test files
are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0015 is considered complete when:

- `aminds_machine` and all twelve test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (including R0012's original 41, now
  116 total) passes;
- all eleven other prior test suites continue to pass unchanged;
- `git diff --stat` on the eleven other pre-R0015 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- both boundary matrices (byte and word) in `specs/cmp_semantics_bw.md`
  are independently re-verified by hand (or script) before the test
  suite is trusted;
- the two updated tests assert the real always-Z/never-modifies
  effect, not merely "no longer NOT_IMPLEMENTED";
- `X` is confirmed genuinely unaffected at both widths, both starting
  states, not assumed to carry over from CMP.L.

### Note: `test_cpu_cmp.c`'s two updated tests are not a
regression-discipline violation

Third occurrence of the category R0013 established — a planned,
Gate-0-anticipated correction to this Release's own mnemonic's own
prior test file, not an unplanned Gate-4 discovery on an unrelated
mnemonic (R0007's case). See Section 2 above and `docs/README.md`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0014's checks, `test_cpu_cmp`'s now-116-check total
(712 across all twelve suites), and the static allocation check — all
passing. Given `D1 = 3` and `D0 = 5` at byte width, `CMP.B D0,D1`
leaves `D1` unchanged while setting `V=0, C=1` (a borrow would occur,
"as if" 3-5 were computed). Given `CMP.B D0,D0`, `Z` is always set and
`D0` is never modified, regardless of its value.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_cmp` (see Section 9)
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

As R0001-R0014: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

CMPA.B (doesn't exist)/CMPA.W. CMPM. CMPI. No memory-addressing forms
of CMP.B/W. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With ADD, SUB, and CMP Dn,Dn all
complete at every size, the natural CPU Architecture candidates shift
to a new instruction family: memory-addressing modes (a genuinely
larger architectural step, likely needing a new ADR for effective-
address computation), branch instructions (Bcc, first PC-relative /
condition-reading mechanism), or logical instructions (AND/OR/EOR
Dn,Dn, which would reuse the register-direct/CCR mechanics already
established but with their own flag rules). Alternatively, the
deferred Raspberry Pi 4 Platform Bring-Up, once the ordered hardware
arrives. The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0014:

```
releases/
└── R0015_CPU_Cmp_Byte_Word/
    ├── R0015_CPU_Cmp_Byte_Word.md   (this document)
    ├── specs/
    │   ├── cmp_semantics_bw.md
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
