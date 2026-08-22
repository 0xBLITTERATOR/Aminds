# Release R0293
## CPU Arithmetic: ABCD and SBCD, Dy,Dx AND -(Ay),-(Ax)

**Release ID:** R0293
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0293 implements `ABCD` and `SBCD`, each across `Dy,Dx` and
`-(Ay),-(Ax)` forms — packed binary-coded-decimal (BCD) addition and
subtraction, the remaining "extend" family members after R0292's own
ADDX/SUBX. Genuinely different from binary extend arithmetic (decimal
correction, not a plain carry chain), so deliberately NOT bundled with
ADDX/SUBX itself — the same "split when a genuinely new mechanism is
introduced" reasoning R0290/R0291's own NEG/NEGX split established.
Bundled with EACH OTHER, since SBCD introduces no mechanism beyond
ABCD's own, mirroring ADDX/SUBX's own pairing. This is the fifty-
fourth Release executed under the CPU Release Optimization Protocol.

---

# 2. Architectural Rationale

**BCD arithmetic is always byte-sized** — no size field exists in
either mnemonic's own opcode, unlike every other arithmetic family in
this codebase.

**Encoding occupies AND's/OR's own top-nibble rows**: `oooo xxx 1
0000 R yyy`, `oooo` = `1100` (ABCD, AND's own row) or `1000` (SBCD,
OR's own row) — mirroring exactly how ADDX/SUBX (R0292) occupy ADD's/
SUB's own rows. The bit-3 R/M position is the identical derivation
R0292's own Gate 0 established for ADDX/SUBX, confirmed collision-free
here the same way: `AM_CPU_OPCODE_ABCD_PD_MATCH = 0xC108` does NOT
collide with the REAL, already-implemented `AND.B Dn,-(An)`
(`0xC120`), since bit 3 alone (mode=`001`, An-direct) is always
excluded from AND's own memory-alterable destination set.

**Decimal-correction algorithm, hand-verified before being trusted**:
a two-nibble adjustment shape both mnemonics share (see
`specs/abcd_sbcd_semantics.md` for the full worked traces). Verified
by hand against four known decimal examples before any handler code
was written: 15+27=42 (no correction needed beyond the low nibble),
99+1=100 (wraps to 00 with carry), 42-27=15 (no correction), 10-11=-1
(wraps to 99 with borrow) — each independently re-derived and
cross-checked against the algorithm's own arithmetic before trusting
it.

**A genuinely new resolution question this Release had to make
explicitly**: the Motorola manual defines `X`/`Z`/`C` exactly (the
same rules R0291's own NEGX and R0292's own ADDX/SUBX already
established) but defines BOTH `N` and `V` as "Undefined" — the first
architecturally undefined CCR fields this codebase has encountered.
Rather than attempt to bit-precisely replicate an unspecified real-
silicon quirk with no primary-source-confirmed formula (itself exactly
the kind of undocumented-reason "magic" Manifest Sec 7.2 flags), this
Release makes a deliberate, DOCUMENTED, deterministic choice: `N` is
computed from the result's own sign bit (the same rule every other
flag-setting instruction in this codebase already uses, for
consistency and reproducibility, not a claim about real hardware);
`V` is unconditionally CLEARED (the honest "we do not claim to know
the real undefined value" choice). This is this Release's own single
most significant judgment call.

**NBCD deliberately deferred**: unlike ABCD/SBCD, NBCD's own opcode
(`0x4800`) is ALREADY referenced as a canary-opcode replacement in two
pre-existing test files (`test_cpu_instruction_cycle.c`,
`test_cpu_exception.c`, flagged since R0280) — its own Release needs
the "own regression opcode now real" correction this codebase has
applied before (R0018, R0280, R0287), a distinct concern from ABCD/
SBCD's own clean encoding space.

---

# 3. Engineering Goal

Add four new opcode rows (`ABCD`/`SBCD` × `Dy,Dx`/`-(Ay),-(Ax)`)
computing packed BCD addition/subtraction with a hand-verified
decimal-correction algorithm and a documented resolution of the
Motorola manual's "Undefined" N/V status.

---

# 4. Scope

### Included

- 4 new opcode constant pairs (`AM_CPU_OPCODE_ABCD_MASK`/`MATCH`
  through `AM_CPU_OPCODE_SBCD_PD_MASK`/`MATCH`)
- 4 new private handlers
- 4 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_abcd_sbcd.c` (44 checks)

### Excluded

- `NBCD` — the single-operand sibling, deliberately deferred (see
  Section 2's own reasoning: its opcode is already a canary-opcode
  replacement in two pre-existing test files)
- Address Error, Interrupts/autovectoring — ADR-0009's own two
  remaining named candidates, unaffected by this Release
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0291 (NEGX) — `set_negx_nz_flags` reused verbatim for the sticky-Z
rule. R0292 (ADDX/SUBX) — the bit-3 R/M position derivation and the
full-atomicity predecrement register-commit discipline, both reused
verbatim. R0016/R0019 (AND/OR) — confirms the top-nibble rows ABCD/
SBCD occupy and their own already-implemented `Dn,-(An)` memory
forms, used to rule out the R/M-position collision.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (ABCD/SBCD/
  NBCD named explicitly as the remaining extend-family members after
  R0292)
- Direct cross-check against AND's/OR's own already-frozen opcode
  constants, mirroring R0292's own ADD/SUB cross-check
- Hand-verification of the decimal-correction algorithm against four
  known decimal examples
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — including its own
  explicit "Undefined" designation for N/V, which this Release
  resolves deterministically rather than attempting to replicate
  unverifiable real-silicon behavior

---

# 7. Outputs

- `ABCD` and `SBCD` correctly decoded and wired across `Dy,Dx` and
  `-(Ay),-(Ax)`, with a hand-verified decimal-correction algorithm and
  a documented, deterministic resolution of N/V
- `tests/machine/test_cpu_abcd_sbcd.c` — 44 checks, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 4 opcode constant pairs, inserted after
                     ADDX/SUBX's own block, before EXT.W/EXT.L)

src/machine/
    am_cpu.c        (add 4 handlers adjacent to ADDX/SUBX's own
                     handlers; 4 table rows; entry-count comment bump
                     1051 -> 1055)

tests/machine/
    test_cpu_abcd_sbcd.c    (NEW FILE, 44 checks)

CMakeLists.txt   (new test_cpu_abcd_sbcd executable + verify target
                  wiring; COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0293 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0293 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 44 new checks pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- dedicated tests confirm the decimal-correction algorithm against
  known decimal examples (both low-nibble correction and full decimal
  carry/borrow wraparound, for both mnemonics);
- a dedicated test confirms X is consumed as a genuine decimal input;
- dedicated tests confirm the sticky-Z rule for both mnemonics;
- a dedicated test confirms this Release's own documented N/V
  resolution (N from result sign bit, V unconditionally cleared);
- a dedicated regression test confirms ABCD's own predecrement form
  does NOT collide with AND's own real `Dn,-(An)` memory-destination
  opcode — the load-bearing encoding check, mirroring R0292's own;
- dedicated tests confirm the predecrement forms' own full-atomicity
  register-commit discipline.

### Note: fifty-fourth consecutive Release, first architecturally undefined CCR fields

The N/V resolution is this Release's own single most significant
judgment call — an explicit, documented choice rather than an
unverifiable attempt to replicate real-silicon behavior the Motorola
manual itself declines to specify. All 44 checks passed on the first
run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_abcd_sbcd`'s own 44
checks, all passing. Given `cpu->d[1] = 0x15` (BCD 15), `cpu->d[2] =
0x27` (BCD 27), `X=0`: executing `ABCD D2,D1` leaves `cpu->d[1] =
0x42` (BCD 42, decimal 15+27=42). Given `cpu->d[1] = 0x99`,
`cpu->d[2] = 0x01`: executing `ABCD D2,D1` leaves `cpu->d[1] = 0x00`
with `C=1`, `X=1` (decimal 99+1=100, wraps mod 100).

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_abcd_sbcd` (see
  Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct cross-check against AND's/OR's
  own already-frozen opcode constants; hand-verification of the
  decimal-correction algorithm against four known decimal examples;
  explicit resolution of the Motorola manual's "Undefined" N/V status)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — all 44
  checks passed on the first test run; full `verify` target confirmed
  zero regressions across every other prior suite
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

NBCD. Address Error, Interrupts/autovectoring. Odd-address checking.
No change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA,
bus arbitration, or cycle timing beyond what already exists. No
historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: `NBCD`
(the deferred single-operand sibling, requiring the "own regression
opcode now real" correction to two pre-existing test files),
MULU/MULS/DIVU/DIVS, `RESET`/`STOP` as real instructions (privileged,
ready to reuse R0281's own helper), MOVEM/MOVEP/EXG, TAS, RTR/TRAPV/
CHK, Address Error (vector 3), Interrupts/autovectoring (blocked
until the Machine Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0293_CPU_Abcd_Sbcd_Byte/
    ├── R0293_CPU_Abcd_Sbcd_Byte.md
    ├── specs/
    │   ├── abcd_sbcd_semantics.md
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
