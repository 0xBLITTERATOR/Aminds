# Release R0228
## CPU Arithmetic: SUBQ.B/W #<data>,Dn

**Release ID:** R0228
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0228 decodes and executes SUBQ.B #<data>,Dn and SUBQ.W #<data>,Dn —
the deferred "second wave" R0227's own Release Document named,
mirroring ADDQ.L Dn's own R0225→R0226 precedent exactly.

This combines, for the first time in SUBQ's own handlers, two
previously separate idioms: two-sided partial-width read/write
(established for SUB.B/W at R0014) and SUBQ's own quick-data-field
extraction (established at R0227) — now computed at the narrower
width itself, not derived from a 32-bit computation.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
Combining two existing idioms in one handler body is a data-flow/
instruction-semantics detail (`specs/subq_semantics_bw.md`), not an
architectural boundary change per Manifest §7.5. **No new ADR is
introduced.**

**A concrete, real consequence, caught this time on the FIRST full
`verify` run rather than left for a later Gate 4 surprise** (per
R0227's own Gate 0 note to check proactively): TWO existing
regression opcodes needed updating in place, not one:

- `tests/machine/test_cpu_subq.c` (R0227) already defined
  `OPCODE_SUBQ_B_SHAPE`/`OPCODE_SUBQ_W_SHAPE` (`0x5100`/`0x5140`) as
  misdecode-regression opcodes asserting
  `AM_ERROR_OPCODE_NOT_IMPLEMENTED`. Both are now real, legal
  `SUBQ.B #8,D0`/`SUBQ.W #8,D0` encodings.
- `tests/machine/test_cpu_addq.c` (R0226) ALSO defined its own
  SUBQ.B/W-shaped misdecode-regression opcodes (`0x5300`/`0x5340`,
  data field=1) for the SAME underlying reason — proving ADDQ's own
  mask doesn't misdecode SUBQ-shaped opcodes. This second
  invalidation was NOT caught until the full `verify` target actually
  ran (R0227's own proactive-check note named the risk in the abstract
  but did not enumerate every file that might be affected).

Both pairs of tests are **updated in place** (same names, same
purposes, new assertions) — the same pattern used for every prior
"opcode became real" correction in this project.

`tests/machine/test_cpu_subq.c` is **extended in place**, not forked:
SUBQ.B/W #<data>,Dn is the same mnemonic that file already owns,
mirroring `test_cpu_addq.c`'s R0225→R0226 precedent exactly.

**GENUINELY NEW research question resolved this Release**: does the
"SUBQ to An" adjacency exist at BYTE width? Re-derived from the
Motorola PRM/Musashi source rather than assumed from ADDQ.B's own
R0226 finding: NO — address registers cannot hold byte quantities on
real MC68000 hardware, the identical underlying fact ADDQ.B's own
mode-001 slot already relied on. SUBQ.B's own mode-001 slot is
therefore also a RESERVED/ILLEGAL pattern, not a real adjacent
mnemonic.

**Re-verified, not assumed**: the "V and C can never both be set"
structural finding from R0227 (`.L` size) holds at byte/word width
too — re-proven by two additional dedicated boundary-sweep regression
tests, one per size.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that correctly
subtract a 3-bit quick-data value (1-8) from the low byte/word of a
data register — preserving the destination's stale upper bits, and
computing N/Z/V/C/X from the narrow slice's own arithmetic — while
correctly excluding both SUBQ-to-An forms (byte: reserved/illegal;
word: a real, different, no-CCR-effect mnemonic).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUBQ_B_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_W_DN_MASK`/`MATCH` — public constants
- `handle_subq_b_dn`, `handle_subq_w_dn` — two new private handlers
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 51 new checks added to
  `tests/machine/test_cpu_subq.c` (extended, not forked), including
  two planned corrections to R0227's own now-invalidated regression
  tests
- Two planned corrections to `test_cpu_addq.c`'s own now-invalidated
  SUBQ.B/W-shaped misdecode regressions (a cross-file consequence,
  the second Gate-discovered correction from this same underlying
  cause)

### Excluded

- SUBQ to An at either size (byte: reserved/illegal; word: a
  different, no-CCR-effect mnemonic) — both correctly excluded by the
  masks, verified by two dedicated regression tests
- Any memory-addressing-mode form of SUBQ.B/W — Dn-direct only
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0227 (frozen) — the dispatch table (ADR-0007), SUBQ.L's own
quick-data-field extraction shape, and `test_cpu_subq.c`'s existing
test surface. R0014 (frozen) — SUB.B/W Dn,Dn's own partial-width CCR
computation shape, reused unchanged. R0226 (frozen) —
`test_cpu_addq.c`'s own SUBQ.B/W-shaped regression opcodes, this
Release's second correction target.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0227's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Cached Musashi source (`m68k_in.c`) — re-consulted to confirm the
  byte-width "SUBQ to An" reserved/illegal fact, not assumed from
  ADDQ.B's own finding

---

# 7. Outputs

- Two new table entries correctly decoding SUBQ.B #<data>,Dn and
  SUBQ.W #<data>,Dn
- `tests/machine/test_cpu_subq.c` extended with 51 new checks (94
  total in this suite)
- `tests/machine/test_cpu_addq.c`: two tests updated in place (their
  premise invalidated by this Release's own opcodes)
- All other pre-R0228 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUBQ_B_DN / SUBQ_W_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_subq_b_dn, handle_subq_w_dn, 2 table rows)

tests/machine/
    test_cpu_subq.c   (extended: 2 tests updated in place, ~26 new test
                        functions grouped by size, updated main())
    test_cpu_addq.c   (2 tests updated in place)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `CMakeLists.txt`, and every other pre-R0228
test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0228 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_subq` (including R0227's original 43, now
  94 total) passes;
- `test_cpu_addq`'s two updated tests assert SUBQ.B's/SUBQ.W's own
  real effect, not merely "no longer NOT_IMPLEMENTED";
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0228 test file EXCEPT
  `test_cpu_addq.c` and `test_cpu_subq.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c`, and `CMakeLists.txt` is empty;
- the byte/word V-and-C-never-both-set boundary sweeps both pass,
  re-confirming R0227's own `.L`-size finding at narrower widths.

### Note: two files needed correction, not one

Unlike R0226's own single-file correction (`test_cpu_addq.c` only,
since ADDQ.B/W's own opcodes only collided with ADDQ.L's own
regression file), R0228's own new opcodes collide with TWO existing
regression files: `test_cpu_subq.c` (this mnemonic's own "not yet
implemented" placeholders) AND `test_cpu_addq.c` (which independently
defined the same SUBQ.B/W-shaped opcodes as its own misdecode
regressions, for the symmetric reason: proving ADDQ's own mask doesn't
misdecode SUBQ). Both are planned, Gate-4-caught corrections to
prior Releases' own prior mnemonics' test files, not regression-
discipline violations — see `docs/README.md`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_subq`'s now-94-check
total, all passing. Given `D0 = 0xDEADBEEF`, `SUBQ.B #3,D0` sets
`D0 = 0xDEADBEEC` (only the low byte participates, upper 24 bits
preserved unchanged); given `0x84 - 8` at byte width, `V=1, C=0` — the
same negative-destination-overflow shape SUBQ.L demonstrated at 32
bits (R0227), now proven correct at 8 bits too.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_subq` (see Section 9)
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
  Target Not Applicable to this Release, per Section 11) — surfaced
  BOTH the `test_cpu_subq.c` and `test_cpu_addq.c` corrections via the
  full `verify` target
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

SUBQ to An at either size. No memory-addressing forms of SUBQ.B/W. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. Both ADDQ's and SUBQ's own
Dn-direct families are now complete for all three sizes. Candidates:
the ADDQ/SUBQ-to-An forms (this project's first-ever address-
register-destination arithmetic implementation); or ADDQ/SUBQ's own
`<ea>` memory-destination form. The choice is made by that Release's
own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0228_CPU_Subq_Byte_Word/
    ├── R0228_CPU_Subq_Byte_Word.md   (this document)
    ├── specs/
    │   ├── subq_semantics_bw.md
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
