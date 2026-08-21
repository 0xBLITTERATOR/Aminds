# Release R0229
## CPU Arithmetic: ADDQ.W/L #<data>,An, SUBQ.W/L #<data>,An

**Release ID:** R0229
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0229 decodes and executes ADDQ.W #<data>,An, ADDQ.L #<data>,An,
SUBQ.W #<data>,An, and SUBQ.L #<data>,An — this project's **first-ever
address-register-destination arithmetic implementation**. Selected at
R0228's own Gate 0 as one of two remaining viable candidates (the
other being ADDQ/SUBQ's own `<ea>` memory-destination phase, a
substantially larger-scope option deferred for a future Release).

MOVEA and ADDA have both been deliberately deferred since R0008/R0010
and remain unimplemented (re-confirmed via direct `grep` before this
Release began, not assumed to still hold). This Release does NOT
change that posture for MOVEA/ADDA/SUBA specifically, but DOES finally
implement the structurally simpler "quick" (embedded-immediate)
address-register-destination forms, whose source operand is a 3-bit
quick-data field rather than a full `<ea>`.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: four more table rows.
The new mechanism is entirely a data-flow/instruction-semantics
matter (documented in `specs/addq_subq_an_semantics.md`): a completely
flag-untouched write path, and a full-32-bit update regardless of
size field. **No new ADR is introduced** — reasoned fresh, since no
existing architectural boundary moves (ADR-0005's CPU↔Memory scope is
unaffected; ADR-0007's dispatch table gains ordinary rows).

**Two mnemonics bundled together**, the same "one shared mechanism,
each contributing its own one-line arithmetic operator" pattern R0016
(AND.L+OR.L) and R0019 (AND.B/W+OR.B/W) established: ADDQ-to-An and
SUBQ-to-An share the identical new mechanism (flag-untouched, full-32-
bit write via `read_address_register`/`write_address_register`),
differing only in `+`/`-`.

**Word and long sizes bundled together too**, a genuinely justified
departure from every prior ADDQ/SUBQ Release's own `.L`-then-`.B/W`
sequencing: confirmed via direct Musashi inspection that the `.W` and
`.L` forms compute IDENTICALLY (both update the full 32-bit register;
the size field only selects which opcode dispatches, not a difference
in arithmetic width). Splitting them into separate Releases would have
been artificial isolation of two forms with zero semantic difference
between them - unlike every prior byte/word split, where the narrower
sizes genuinely computed differently (partial-width reads/writes,
narrower CCR arithmetic).

**A proactive cross-file check performed BEFORE writing any code**,
learning directly from R0228's own two Gate-4-caught corrections:
`grep`'d across `test_cpu_addq.c` and `test_cpu_subq.c` for every
existing "ADDQ/SUBQ-to-An" misdecode-regression test (by CONCEPT, not
just specific hex literals, per R0228's own documented lesson) BEFORE
implementation began. Found FOUR such tests across both files (two
per mnemonic: the byte-reserved-shape tests, which remain correctly
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`, and the word/`.L`-shape tests,
which this Release's own new opcodes make real) and updated all four
in place as part of this same Release, rather than discovering them
reactively via a failing `verify` run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers that correctly
add/subtract a 3-bit quick-data value (1-8) to/from a FULL 32-bit
address register — writing zero flag bits (the CCR is completely
untouched, the first such handler in this project's own history) —
while correctly excluding the byte-width form (reserved/illegal on
real hardware) and correctly resolving A7's own usp/ssp aliasing.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADDQ_W_AN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADDQ_L_AN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_W_AN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_L_AN_MASK`/`MATCH` — public constants
- `handle_addq_w_an`, `handle_addq_l_an`, `handle_subq_w_an`,
  `handle_subq_l_an` — four new private handlers
- Four new table rows in `k_opcode_table`
- Host-Side Automated Validation: 26 new checks in `test_cpu_addq.c`
  (including 2 planned corrections), 22 new checks in
  `test_cpu_subq.c` (including 2 planned corrections)

### Excluded

- ADDQ.B/SUBQ.B to An — does not exist on real hardware at all
  (address registers cannot hold byte quantities), re-confirmed via
  the Motorola PRM/Musashi source, not a new exclusion this Release
  introduces
- MOVEA, ADDA, SUBA — still deliberately deferred, unchanged posture
  since R0008/R0010
- Any memory-addressing-mode form of ADDQ/SUBQ — Dn-direct and
  An-direct only
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0225-R0228 (frozen) — the dispatch table (ADR-0007), and every
existing ADDQ/SUBQ Dn-direct constant/handler this Release's own doc
comments cross-reference. R0025/R0029 (frozen) — `read_address_register`/
`write_address_register`, reused unchanged for correct A7/usp/ssp
aliasing.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0228's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Cached Musashi source (`m68k_in.c`) — `M68KMAKE_OP(addq, 16/32, .,
  a)` and the `subq` equivalents, consulted directly to confirm the
  full-32-bit-update fact and the complete absence of any `FLAG_*`
  write

---

# 7. Outputs

- Four new table entries correctly decoding ADDQ.W/L and SUBQ.W/L
  `#<data>,An`, including the flag-untouched write path and correct
  A7 aliasing
- `tests/machine/test_cpu_addq.c` extended with 26 new checks (120
  total), including 2 planned corrections
- `tests/machine/test_cpu_subq.c` extended with 22 new checks (116
  total), including 2 planned corrections
- All other pre-R0229 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADDQ_W_AN / ADDQ_L_AN / SUBQ_W_AN / SUBQ_L_AN
                    opcode constants)

src/machine/
    am_cpu.c      (add handle_addq_w_an, handle_addq_l_an,
                    handle_subq_w_an, handle_subq_l_an, 4 table rows)

tests/machine/
    test_cpu_addq.c   (extended: 2 tests updated in place, new An-
                        destination test section, updated main())
    test_cpu_subq.c   (extended: 2 tests updated in place, new An-
                        destination test section, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `CMakeLists.txt`, and every other pre-R0229
test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0229 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_addq` (120 total) and `test_cpu_subq` (116
  total) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0229 test file EXCEPT
  `test_cpu_addq.c` and `test_cpu_subq.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c`, and `CMakeLists.txt` is empty;
- a dedicated test proves the CCR is COMPLETELY untouched (not just
  that N/Z happen to be correct) even when the underlying arithmetic
  would set every flag on a Dn destination;
- a dedicated test proves the word-size form updates the full 32-bit
  register, not just the low 16 bits;
- A7's own usp/ssp aliasing is exercised in both privilege modes.

### Note: a test-authoring bug caught immediately, unrelated to the new mechanism itself

The first draft of this Release's own new tests used memory addresses
in the `0x400`-`0x4C0` range, exceeding `AM_MEMORY_INTERIM_SIZE`
(1024 bytes, valid range `0x000`-`0x3FF`). Every new test failed with
`AM_ERROR_INVALID_ARGUMENT` from the opcode fetch itself
(`am_memory_read16` rejecting the out-of-bounds address) - NOT an
instruction-decode or CCR bug. Diagnosed via a standalone scratch
reproduction isolating the exact failure point, then fixed by moving
every new test's addresses into the valid, already-established
`0x000`-`0x0D0` range (safe to reuse across different test functions,
since each allocates its own fresh `am_memory_t` instance).

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both suites' new totals, all
passing. Given `A0 = 0x0000FFFF`, `ADDQ.W #1,A0` sets
`A0 = 0x00010000` (carrying into the high 16 bits, unlike any
Dn-destination `.W` form) with the CCR completely unchanged - the
first instruction in this project's own history to leave every flag
bit untouched.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_addq` and
  `test_cpu_subq` (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (proactive cross-file opcode-concept
  search performed before any code was written, per R0228's own
  lesson)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — caught and
  fixed the out-of-bounds test-address bug before the full `verify`
  target was ever run clean
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ADDQ.B/SUBQ.B to An (doesn't exist on real hardware). MOVEA, ADDA,
SUBA (still deferred). Any memory-addressing form of ADDQ/SUBQ. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With R0229's own freeze, BOTH
ADDQ's and SUBQ's own Dn-direct AND An-direct forms are complete.
The only remaining unstarted ADDQ/SUBQ surface is the `<ea>`
memory-destination form (the largest-scope candidate, deferred at
R0226's own Gate 0). Also viable: pivoting to a fresh unscoped
instruction family entirely (shifts/rotates, bit manipulation,
MULU/MULS/DIVU/DIVS, LEA/PEA, LINK/UNLK, MOVEM/MOVEP, the
immediate-to-`<ea>` forms, TRAP/TRAPV/CHK, RTE). The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0229_CPU_Addq_Subq_To_An/
    ├── R0229_CPU_Addq_Subq_To_An.md   (this document)
    ├── specs/
    │   ├── addq_subq_an_semantics.md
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
