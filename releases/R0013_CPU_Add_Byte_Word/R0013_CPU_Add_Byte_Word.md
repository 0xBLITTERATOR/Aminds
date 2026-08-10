# Release R0013
## CPU Arithmetic: ADD.B/W Dn,Dn

**Release ID:** R0013
**Status:** FROZEN (2026-08-10 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0013 decodes and executes ADD.B Dn,Dn and ADD.W Dn,Dn — the deferred
"second wave" R0010's own Release Document named, and R0012 named
again as a still-open candidate. Francesco confirmed (via
AskUserQuestion this session) ADD.B/W over SUB.B/W and CMP.B/W as
R0013.

This combines, for the first time in one handler, three previously
separate idioms: two-sided partial-width read/write (MOVE.B/W, R0009),
widen-for-flags-only N/Z (EXT.W, R0007), and real V/C/X computation
(ADD.L, R0010) — now computed at the narrower width itself, not
derived from a 32-bit computation. No prior Release computed carry/
overflow narrower than 32 bits.

It continues the Roadmap's CPU Architecture milestone's Arithmetic
family, building on R0010.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
Combining three existing idioms in one handler body is a data-flow/
instruction-semantics detail (`specs/add_semantics_bw.md`), not an
architectural boundary change per Manifest §7.5. **No new ADR is
introduced** — the 8th consecutive Release reaching this
determination, each reasoned fresh. ADR-0007 already settles "no
shared/branching handlers" for the three ADD size-form handlers'
independence. See `docs/README.md`.

**A concrete, real consequence**: `tests/machine/test_cpu_add.c`
(R0010) already defines opcodes `0xD000`/`0xD040` (dst=src=D0) as
misdecode-regression opcodes asserting `AM_ERROR_OPCODE_NOT_IMPLEMENTED`.
Both are now real, legal `ADD.B D0,D0`/`ADD.W D0,D0` encodings. The two
corresponding tests are **updated in place** (same names, same
purpose, new assertion) — the exact pattern `test_cpu_swap.c` used for
EXT's opcodes in R0007, but *planned and Gate-0-anticipated* here,
unlike R0007's unplanned Gate-4 discovery. See `docs/README.md`.

`tests/machine/test_cpu_add.c` is **extended in place**, not forked:
ADD.B/W Dn,Dn is the same mnemonic that file already owns, mirroring
`test_cpu_move.c`'s R0008→R0009 precedent exactly.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that correctly add
a byte/word slice between two registers — discarding the source's
stale upper bits, preserving the destination's stale upper bits, and
computing N/Z/V/C/X from the narrow slice's own arithmetic, not a
32-bit computation — while correctly excluding ADDA.W (ADDA.B doesn't
exist).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_B_DN_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_DN_DN_MASK`/`MATCH` — public constants
- `handle_add_b_dn_dn`, `handle_add_w_dn_dn` — two new private
  handlers
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 89 new checks added to
  `tests/machine/test_cpu_add.c` (extended, not forked), including two
  planned corrections to R0010's own now-invalidated regression tests

### Excluded

- SUB.B/W, CMP.B/W — natural "second waves" for their own mnemonics,
  not this Release's
- ADDA.B (does not exist on real hardware) and ADDA.W (a different
  mnemonic) — both correctly excluded by the masks, verified by a
  dedicated regression test for ADDA.W (no equivalent test is possible
  for ADDA.B, since no such opcode exists to construct)
- `ADDX` — uses X as an input, not just an output; a genuinely
  different mechanism
- Any memory-addressing-mode form of ADD.B/W — Dn-direct only, both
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

R0010 (frozen) — the dispatch table (ADR-0007), ADD.L Dn,Dn's V/C/X
computation shape, and `test_cpu_add.c`'s existing test surface
(including the two opcodes this Release's own new instructions make
real).

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0010's frozen state (ADD.L Dn,Dn, `add_semantics.md`) as the
  concrete constraint this Release builds on, including its own
  already-fetched opmode table (reused directly, no new web search)
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- Two new table entries correctly decoding ADD.B Dn,Dn and ADD.W
  Dn,Dn, including two-sided partial-width handling, narrow-width
  V/C/X computation, and the ADDA.W exclusion
- `tests/machine/test_cpu_add.c` extended with 89 new checks (139
  total in this suite, 552 across all twelve suites); R0010's own 20
  test functions remain textually present, with two updated in place
  (their premise invalidated by this Release's own opcodes) and the
  rest unmodified in logic (only the opcode-helper call sites
  mechanically renamed)
- All eleven other pre-R0013 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_B_DN_DN / ADD_W_DN_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_add_b_dn_dn, handle_add_w_dn_dn, 2 table rows)

tests/machine/
    test_cpu_add.c   (extended: generalized add_opcode(), 2 tests updated
                       in place, ~40 new test functions grouped by size,
                       updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and the eleven other pre-R0013 test files
are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0013 is considered complete when:

- `aminds_machine` and all twelve test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (including R0010's original 50, now
  139 total) passes;
- all eleven other prior test suites continue to pass unchanged,
  including SUB's own still-unimplemented `0x9000`/`0x9040` regression
  opcodes correctly remaining `AM_ERROR_OPCODE_NOT_IMPLEMENTED`;
- `git diff --stat` on the eleven other pre-R0013 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- both boundary matrices (byte and word) in `specs/add_semantics_bw.md`
  are independently re-verified by hand (or script) before the test
  suite is trusted;
- the two updated tests assert ADD.B's/ADD.W's real effect, not merely
  "no longer NOT_IMPLEMENTED" — a weakened test would be worse than no
  test.

### Note: `test_cpu_add.c`'s two updated tests are not a
regression-discipline violation

Unlike R0007's necessary, unplanned correction to `test_cpu_swap.c`
(an unrelated mnemonic's test, discovered false only at Gate 4),
R0013's update to two of `test_cpu_add.c`'s own tests is a **planned,
Gate-0-anticipated correction to this Release's own mnemonic's own
prior test file** — known in advance because R0010's own test file
named these opcodes as its own future. See Section 2 above and
`docs/README.md`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0012's checks, `test_cpu_add`'s now-139-check total
(552 across all twelve suites), and the static allocation check — all
passing. Given `D0 = 0x12345678`, `ADD.B D0,D1` (`D1` starting at 0)
sets `D1 = 0x00000078` (only the low byte participates, doubled from
whatever D1's low byte started at, here just copied since D1 started
at 0); given `0x7F + 0x01` at byte width, `V=1, C=0` — the same
positive-overflow shape ADD.L demonstrated at 32 bits, now proven
correct at 8 bits too.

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

As R0001-R0012: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

SUB.B/W, CMP.B/W. ADDA.B (doesn't exist)/ADDA.W. ADDX. No
memory-addressing forms of ADD.B/W. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts,
DMA, bus arbitration, or cycle timing. No historical Amiga memory map.
No Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The ADD Dn,Dn family is now complete
for all three sizes. Candidates: SUB.B/W (SUB's own "second wave,"
mirroring this Release for ADD); CMP.B/W (same, for CMP); or the
deferred Raspberry Pi 4 Platform Bring-Up once the ordered hardware
arrives. The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0012:

```
releases/
└── R0013_CPU_Add_Byte_Word/
    ├── R0013_CPU_Add_Byte_Word.md   (this document)
    ├── specs/
    │   ├── add_semantics_bw.md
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
