# Release R0292
## CPU Arithmetic: ADDX.B/.W/.L and SUBX.B/.W/.L, Dy,Dx AND -(Ay),-(Ax)

**Release ID:** R0292
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0292 implements `ADDX.B/.W/.L` and `SUBX.B/.W/.L`, each across their
own `Dy,Dx` and `-(Ay),-(Ax)` forms — the natural next step after
R0291's own NEGX established the extend-arithmetic mechanism
(X consumed as a genuine input, sticky Z flag). Bundled together
following the AND/OR (R0016/R0019) and CLR/NOT precedent of pairing
two mnemonics that share an IDENTICAL mechanism — unlike NEG/NEGX
(R0290/R0291), which were deliberately split because NEGX introduced
a genuinely new mechanism relative to NEG, ADDX and SUBX both reuse
R0291's own extend-arithmetic shape verbatim and differ only in
add vs. subtract, the same relationship ADD/SUB already have. This is
the fifty-third Release executed under the CPU Release Optimization
Protocol.

---

# 2. Architectural Rationale

**Encoding**: `oooo xxx 1 ss 00 R yyy`, where `oooo` = `1101` (ADDX)
or `1001` (SUBX), `xxx`/`yyy` are the destination/source registers,
`ss` is size, and `R` (bit 3) selects `Dy,Dx` (0) or `-(Ay),-(Ax)`
(1). Cross-checked bit-for-bit against ADD's/SUB's own already-frozen
`Dn,Dn` constants (identical `oooo xxx 1 ss` prefix shape).

**The one genuinely load-bearing derivation choice this Release
made**: the R/M bit's own position. A naive first guess (bit 5,
adjacent to the size field) would have placed the predecrement form's
own encoding at a bit pattern that collides with the REAL, already-
implemented `ADD.B Dn,-(An)` memory-destination form
(`AM_CPU_OPCODE_ADD_B_DN_PD_MATCH = 0xD120`). Deriving from the real
Motorola opcode tables and confirming directly against `am_cpu.h`'s
own already-frozen `ADD_*_DN_PD` constants shows the correct position
is bit 3, which places ADDX's own predecrement form at the `<ea>` mode
value corresponding to An-direct — a mode ALWAYS excluded from ADD's
own memory-alterable destination set, so genuinely never claimed by
anything else. Confirmed by a proactive header-wide grep before any
code was written (zero collisions) and encoded as a permanent
regression test (`test_addx_l_does_not_misdecode_size_or_subx`'s own
load-bearing check).

**CCR formula**: `result = dst + src + X` (ADDX) or `dst - src - X`
(SUBX), reusing ADD's/SUB's own already-proven carry/borrow/overflow
formulas verbatim, extended with the `X` term exactly the way R0291's
own NEGX extended NEG's formula. `Z` is sticky, reusing R0291's own
`set_negx_nz_flags` helper verbatim (not renamed this Release, per
the "don't rename for a future caller until it's actually needed"
discipline — the rename to a family-generic name is a trivial future
follow-up, not a reason to touch R0291's own already-frozen work).

**Register-commit discipline for the predecrement forms deliberately
differs from CMPM's own (R0287) partial-commit-per-successful-read
choice**: ADDX/SUBX commit BOTH address registers only after every
fallible step (both reads AND the write) has succeeded — the same
full-atomicity discipline every single-operand memory-form handler in
this codebase already uses. The deciding factor: ADDX/SUBX, unlike
CMPM, perform a genuine memory write, so a partially-committed
register ahead of a possible write failure would be a materially
larger inconsistency than CMPM's own read-only case ever risked.

---

# 3. Engineering Goal

Add twelve new opcode rows (`ADDX`/`SUBX` × `Dy,Dx`/`-(Ay),-(Ax)` ×
three sizes) computing extended addition/subtraction with a sticky Z
flag, reusing R0291's own extend-arithmetic mechanism verbatim.

---

# 4. Scope

### Included

- 12 new opcode constant pairs (`AM_CPU_OPCODE_ADDX_B_MASK`/`MATCH`
  through `AM_CPU_OPCODE_SUBX_L_PD_MASK`/`MATCH`)
- 12 new private handlers
- 12 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_addx_subx.c` (62 checks)

### Excluded

- ABCD/SBCD/NBCD — the remaining "extend" family members; each is
  its own separate mnemonic-introduction Gate 0 (BCD arithmetic is a
  genuinely different mechanism from binary extend arithmetic)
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

R0010/R0011/R0013/R0014 (ADD/SUB) — the carry/borrow/overflow formula
shape reused verbatim, extended with the X term. R0291 (NEGX) —
`set_negx_nz_flags` reused verbatim for the sticky-Z rule. R0006-
R0264 (CLR/NEG/NOT/NEGX family) — the address-register predecrement
idiom (`read_address_register`/`write_address_register`,
`predecrement_byte_amount`). R0287 (CMPM) — the precedent this
Release deliberately deviates from for register-commit ordering, with
the reasoning stated explicitly.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (`ADDX`/
  `SUBX` named explicitly as R0291's own natural next step)
- Direct cross-check against ADD's/SUB's own already-frozen opcode
  constants and carry/borrow/overflow formulas
- Direct cross-check against ADD's own already-implemented `Dn,-(An)`
  memory-destination form, resolving the R/M bit-position ambiguity
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `ADDX.B/.W/.L` and `SUBX.B/.W/.L` correctly decoded and wired
  across `Dy,Dx` and `-(Ay),-(Ax)`, with genuine extend-arithmetic
  semantics and a sticky Z flag
- `tests/machine/test_cpu_addx_subx.c` — 62 checks, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 12 opcode constant pairs, inserted after
                     NEGX's own memory-form block, before EXT.W/EXT.L)

src/machine/
    am_cpu.c        (add 12 handlers adjacent to NEGX's own memory-
                     form handlers; 12 table rows; entry-count comment
                     bump 1039 -> 1051)

tests/machine/
    test_cpu_addx_subx.c    (NEW FILE, 62 checks)

CMakeLists.txt   (new test_cpu_addx_subx executable + verify target
                  wiring; COMMENT/echo wording updated - also fixed a
                  shell-escaping issue from literal parentheses in the
                  echo string, the same class of bug R0284's own <ea>
                  lesson already flagged)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0292 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0292 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 62 new checks pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms X is consumed as a genuine input for both
  ADDX and SUBX;
- dedicated tests confirm the sticky-Z rule for both mnemonics;
- a dedicated regression test confirms ADDX's own predecrement form
  does NOT collide with ADD's own real `Dn,-(An)` memory-destination
  opcode — the load-bearing encoding check;
- dedicated tests confirm the predecrement forms' own full-atomicity
  register-commit discipline: a source-read failure leaves both
  registers uncommitted, and a destination-read failure (after a
  successful source read) still leaves BOTH registers uncommitted,
  not just the one that hadn't been read yet;
- byte/word upper-bits preservation confirmed for both mnemonics.

### Note: fifty-third consecutive Release, one genuinely load-bearing derivation

The R/M bit-position derivation (bit 3, not the more "natural"-seeming
bit 5) is this Release's own single most consequential correctness
decision — verified by direct cross-check against real, already-
implemented ADD opcode constants rather than trusted from memory
alone, and permanently encoded as a regression test. All 62 checks
passed on the first run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_addx_subx`'s own 62
checks, all passing. Given `cpu->d[1] = 10`, `cpu->d[2] = 20`,
`cpu->sr` with X set: executing `ADDX.L D2,D1` leaves `cpu->d[1] =
31` (the incoming X genuinely added in). Given `cpu->a[2] = 0x204`
(source) and `cpu->a[1] = 0x304` (destination) with `[0x200]=20` and
`[0x300]=10`: executing `ADDX.L -(A2),-(A1)` leaves `[0x300] = 30`,
`cpu->a[2] = 0x200`, `cpu->a[1] = 0x300`.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_addx_subx` (see
  Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct cross-check against ADD's/SUB's
  own already-frozen opcode constants and carry/borrow/overflow
  formula, extended with the X term; the R/M bit-position ambiguity
  was resolved by direct inspection of ADD's own already-implemented
  `Dn,-(An)` constant, not assumed)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — all 62
  checks passed on the first test run; full `verify` target confirmed
  zero regressions across every other prior suite (after fixing an
  unrelated CMakeLists.txt shell-escaping issue caught immediately by
  the first `verify` attempt)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ABCD/SBCD/NBCD. Address Error, Interrupts/autovectoring. Odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`. No DMA, bus arbitration, or cycle timing beyond what
already exists. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: ABCD/SBCD/
NBCD (the remaining "extend" family members; genuinely different BCD
mechanism), MULU/MULS/DIVU/DIVS, `RESET`/`STOP` as real instructions
(privileged, ready to reuse R0281's own helper), MOVEM/MOVEP/EXG, TAS,
RTR/TRAPV/CHK, Address Error (vector 3), Interrupts/autovectoring
(blocked until the Machine Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0292_CPU_Addx_Subx_Byte_Word_Long/
    ├── R0292_CPU_Addx_Subx_Byte_Word_Long.md
    ├── specs/
    │   ├── addx_subx_semantics.md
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
