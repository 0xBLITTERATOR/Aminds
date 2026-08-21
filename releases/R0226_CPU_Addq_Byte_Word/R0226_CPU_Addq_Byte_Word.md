# Release R0226
## CPU Arithmetic: ADDQ.B/W #<data>,Dn

**Release ID:** R0226
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0226 decodes and executes ADDQ.B #<data>,Dn and ADDQ.W #<data>,Dn —
the deferred "second wave" R0225's own Release Document named,
mirroring ADD.L Dn,Dn's own R0010→R0013 precedent exactly.

This combines, for the first time in ADDQ's own handlers, two
previously separate idioms: two-sided partial-width read/write
(established for ADD.B/W at R0013) and ADDQ's own quick-data-field
extraction (established at R0225) — now computed at the narrower
width itself, not derived from a 32-bit computation.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
Combining two existing idioms in one handler body is a data-flow/
instruction-semantics detail (`specs/addq_semantics_bw.md`), not an
architectural boundary change per Manifest §7.5. **No new ADR is
introduced.**

**A concrete, real consequence**: `tests/machine/test_cpu_addq.c`
(R0225) already defines opcodes `0x5200`/`0x5240` (data=1, dst=D0) as
misdecode-regression opcodes asserting `AM_ERROR_OPCODE_NOT_IMPLEMENTED`.
Both are now real, legal `ADDQ.B #1,D0`/`ADDQ.W #1,D0` encodings. The
two corresponding tests are **updated in place** (same names, same
purpose, new assertion) — the exact pattern `test_cpu_add.c` used for
R0013's own equivalent correction, *planned and Gate-0-anticipated*
here, not an unplanned Gate-4 discovery.

`tests/machine/test_cpu_addq.c` is **extended in place**, not forked:
ADDQ.B/W #<data>,Dn is the same mnemonic that file already owns,
mirroring `test_cpu_add.c`'s R0010→R0013 precedent exactly.

**GENUINELY NEW research question resolved this Release**: does the
"ADDQ to An" adjacency exist at BYTE width? Re-derived from the
Motorola PRM/Musashi source rather than assumed from the `.W` case:
NO — address registers cannot hold byte quantities on real MC68000
hardware (the same fact MOVE.B's own R0009 and ADD.B's own R0013 each
already established for their own mnemonics), so ADDQ.B's own mode-001
slot is a RESERVED/ILLEGAL pattern, not a real adjacent mnemonic. Both
cases (byte-reserved, word-real-ADDA) surface identically as
`AM_ERROR_OPCODE_NOT_IMPLEMENTED` here, but the underlying fact
differs and is documented precisely.

**Re-verified, not assumed**: the "V and C can never both be set"
structural finding from R0225 (`.L` size) holds at byte/word width too
— re-proven by two additional dedicated boundary-sweep regression
tests, one per size, not just argued by analogy.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that correctly add
a 3-bit quick-data value (1-8) into the low byte/word of a data
register — discarding nothing (there is no source register to leave
unchanged), preserving the destination's stale upper bits, and
computing N/Z/V/C/X from the narrow slice's own arithmetic — while
correctly excluding both ADDQ-to-An forms (byte: reserved/illegal;
word: a real, different, no-CCR-effect mnemonic).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADDQ_B_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADDQ_W_DN_MASK`/`MATCH` — public constants
- `handle_addq_b_dn`, `handle_addq_w_dn` — two new private handlers
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 51 new checks added to
  `tests/machine/test_cpu_addq.c` (extended, not forked), including
  two planned corrections to R0225's own now-invalidated regression
  tests

### Excluded

- SUBQ.B/W — a natural "second wave" for its own mnemonic, not this
  Release's
- ADDQ to An at either size (byte: reserved/illegal; word: a
  different, no-CCR-effect mnemonic) — both correctly excluded by the
  masks, verified by two dedicated regression tests
- Any memory-addressing-mode form of ADDQ.B/W — Dn-direct only
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0225 (frozen) — the dispatch table (ADR-0007), ADDQ.L's own
quick-data-field extraction shape, and `test_cpu_addq.c`'s existing
test surface (including the two opcodes this Release's own new
instructions make real). R0013 (frozen) — ADD.B/W Dn,Dn's own
partial-width CCR computation shape, reused unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0225's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Cached Musashi source (`m68k_in.c`) — re-consulted to confirm the
  byte-width "ADDQ to An" reserved/illegal fact, not assumed from the
  word case

---

# 7. Outputs

- Two new table entries correctly decoding ADDQ.B #<data>,Dn and
  ADDQ.W #<data>,Dn, including partial-width handling, narrow-width
  V/C/X computation, and both ADDQ-to-An exclusions
- `tests/machine/test_cpu_addq.c` extended with 51 new checks (95
  total in this suite); R0225's own test functions remain textually
  present, with two updated in place (their premise invalidated by
  this Release's own opcodes) and the rest unmodified in logic
- All pre-R0226 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADDQ_B_DN / ADDQ_W_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_addq_b_dn, handle_addq_w_dn, 2 table rows)

tests/machine/
    test_cpu_addq.c   (extended: 2 tests updated in place, ~26 new test
                        functions grouped by size, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `CMakeLists.txt`, and every pre-R0226 test
file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0226 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_addq` (including R0225's original 44, now
  95 total) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0226 test file shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c`, and `CMakeLists.txt` is empty;
- the two updated tests assert ADDQ.B's/ADDQ.W's real effect, not
  merely "no longer NOT_IMPLEMENTED";
- the byte/word V-and-C-never-both-set boundary sweeps both pass,
  re-confirming R0225's own `.L`-size finding at narrower widths.

### Note: `test_cpu_addq.c`'s two updated tests are not a
regression-discipline violation

R0226's update to two of `test_cpu_addq.c`'s own tests is a **planned,
Gate-0-anticipated correction to this Release's own mnemonic's own
prior test file** — known in advance because R0225's own test file
named these opcodes as its own future, the same posture R0013's own
equivalent correction to `test_cpu_add.c` took.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_addq`'s now-95-check total,
all passing. Given `D0 = 0xDEADBEEF`, `ADDQ.B #3,D0` sets
`D0 = 0xDEADBEF2` (only the low byte participates, upper 24 bits
preserved unchanged); given `0x7C + 8` at byte width, `V=1, C=0` — the
same positive-overflow shape ADDQ.L demonstrated at 32 bits (R0225),
now proven correct at 8 bits too, including the "V and C never both
set" structural fact.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_addq` (see Section 9)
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

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

SUBQ.B/W. ADDQ to An at either size. No memory-addressing forms of
ADDQ.B/W. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The ADDQ Dn-direct family is now
complete for all three sizes. Candidates: SUBQ.L/B/W (the mirrored
instruction); the ADDQ/SUBQ-to-An forms (this project's first-ever
address-register-destination arithmetic implementation); or ADDQ/SUBQ's
own `<ea>` memory-destination form. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0226_CPU_Addq_Byte_Word/
    ├── R0226_CPU_Addq_Byte_Word.md   (this document)
    ├── specs/
    │   ├── addq_semantics_bw.md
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
