# Release R0014
## CPU Arithmetic: SUB.B/W Dn,Dn

**Release ID:** R0014
**Status:** FROZEN (2026-08-10 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0014 decodes and executes SUB.B Dn,Dn and SUB.W Dn,Dn — the deferred
"second wave" R0013's own Release Document named as the direct mirror
of R0013 for SUB. Francesco confirmed (via AskUserQuestion this
session) SUB.B/W over CMP.B/W as R0014.

This Release is architecturally a near-exact mirror of R0013: the same
three-idiom combination (two-sided partial-width, widen-for-flags-only
N/Z, real V/C/X computation at narrow width) applied to SUB instead of
ADD, reusing SUB.L's (R0011) already-established, formula distinct
from ADD.L's.

It continues the Roadmap's CPU Architecture milestone's Arithmetic
family, building on R0011.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
**No new ADR is introduced** — the 9th consecutive Release reaching
this determination. ADR-0007 already settles "no shared/branching
handlers" for the three SUB size-form handlers' independence. See
`docs/README.md`.

**The same concrete consequence R0013 hit, now for SUB**:
`tests/machine/test_cpu_sub.c` (R0011) already defines opcodes
`0x9000`/`0x9040` (dst=src=D0) as misdecode-regression opcodes
asserting `AM_ERROR_OPCODE_NOT_IMPLEMENTED`. Both are now real, legal
`SUB.B D0,D0`/`SUB.W D0,D0` encodings. Following R0013's own
established precedent exactly: both tests are **updated in place**
(same names, same purpose, new assertion). The result is clean: since
source equals destination, the result is always exactly zero
regardless of D0's value — the same fact `SUB.L D3,D3` already
established (R0011), the sharp contrast with R0013's ADD.B/W
self-doubling case. See `docs/README.md`.

`tests/machine/test_cpu_sub.c` is **extended in place**, not forked,
mirroring `test_cpu_add.c`'s R0010→R0013 precedent exactly.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that correctly
subtract a byte/word slice between two registers — discarding the
source's stale upper bits, preserving the destination's stale upper
bits, and computing N/Z/V/C/X from the narrow slice's own arithmetic
using SUB.L's borrow/overflow formulas — while correctly excluding
SUBA.W (SUBA.B doesn't exist).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_DN_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUB_W_DN_DN_MASK`/`MATCH` — public constants
- `handle_sub_b_dn_dn`, `handle_sub_w_dn_dn` — two new private
  handlers
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 85 new checks added to
  `tests/machine/test_cpu_sub.c` (extended, not forked), including two
  planned corrections to R0011's own now-invalidated regression tests

### Excluded

- CMP.B/W — the remaining "second wave" for the third arithmetic
  mnemonic, not this Release's
- SUBA.B (does not exist on real hardware) and SUBA.W (a different
  mnemonic) — both correctly excluded, verified by a dedicated
  regression test for SUBA.W
- `SUBX` — uses X as an input, not just an output
- Any memory-addressing-mode form of SUB.B/W — Dn-direct only, both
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

R0011 (frozen) — the dispatch table (ADR-0007), SUB.L Dn,Dn's V/C/X
computation shape and formulas, and `test_cpu_sub.c`'s existing test
surface (including the two opcodes this Release's own new
instructions make real). R0013 (frozen) — the exact precedent for how
to structure this Release, including the "planned correction" pattern.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0011's frozen state (SUB.L Dn,Dn, `sub_semantics.md`) and R0013's
  frozen state (ADD.B/W Dn,Dn, `add_semantics_bw.md`) as the concrete
  constraints this Release builds on - no new web search needed
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- Two new table entries correctly decoding SUB.B Dn,Dn and SUB.W
  Dn,Dn, including two-sided partial-width handling, narrow-width
  V/C/X computation (SUB.L's formulas), and the SUBA.W exclusion
- `tests/machine/test_cpu_sub.c` extended with 85 new checks (132
  total in this suite, 637 across all twelve suites); R0011's own 20
  test functions remain textually present, with two updated in place
- All eleven other pre-R0014 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B_DN_DN / SUB_W_DN_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_dn_dn, handle_sub_w_dn_dn, 2 table rows)

tests/machine/
    test_cpu_sub.c   (extended: generalized sub_opcode(), 2 tests updated
                       in place, ~40 new test functions grouped by size,
                       updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and the eleven other pre-R0014 test files
are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0014 is considered complete when:

- `aminds_machine` and all twelve test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (including R0011's original 47, now
  132 total) passes;
- all eleven other prior test suites continue to pass unchanged,
  including CMP's own still-unimplemented `0xB000`/`0xB040`
  regression opcodes correctly remaining
  `AM_ERROR_OPCODE_NOT_IMPLEMENTED`;
- `git diff --stat` on the eleven other pre-R0014 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- both boundary matrices (byte and word) in `specs/sub_semantics_bw.md`
  are independently re-verified by hand (or script) before the test
  suite is trusted;
- the two updated tests assert the real always-zero effect, not
  merely "no longer NOT_IMPLEMENTED."

### Note: `test_cpu_sub.c`'s two updated tests are not a
regression-discipline violation

Same category R0013 established for `test_cpu_add.c` — a planned,
Gate-0-anticipated correction to this Release's own mnemonic's own
prior test file, not an unplanned Gate-4 discovery on an unrelated
mnemonic (R0007's case). See Section 2 above and `docs/README.md`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0013's checks, `test_cpu_sub`'s now-132-check total
(637 across all twelve suites), and the static allocation check — all
passing. Given `D1 = 3` and `D0 = 5` at byte width, `SUB.B D0,D1` sets
`D1`'s low byte to `0xFE` (-2), `V=0, C=1` — the same borrow shape
SUB.L demonstrated at 32 bits, now proven correct at 8 bits too. Given
`SUB.B D0,D0`, the result is always exactly `0`, regardless of D0's
starting value.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_sub` (see Section 9)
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

As R0001-R0013: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

CMP.B/W. SUBA.B (doesn't exist)/SUBA.W. SUBX. No memory-addressing
forms of SUB.B/W. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The SUB Dn,Dn family is now complete
for all three sizes, matching ADD's own R0010→R0013 completion.
Candidates: CMP.B/W (the last remaining arithmetic mnemonic's "second
wave," mirroring this Release and R0013 exactly); or the deferred
Raspberry Pi 4 Platform Bring-Up once the ordered hardware arrives.
The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0013:

```
releases/
└── R0014_CPU_Sub_Byte_Word/
    ├── R0014_CPU_Sub_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_semantics_bw.md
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
