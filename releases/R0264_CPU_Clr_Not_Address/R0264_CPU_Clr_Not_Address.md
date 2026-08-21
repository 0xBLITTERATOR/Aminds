# Release R0264
## CPU Clr/Not Memory Forms: CLR.B/.W/.L <ea> and NOT.B/.W/.L <ea>

**Release ID:** R0264
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0264 closes CLR's and NOT's own long-standing Dn-only gap (R0006,
R0104): real MC68000 hardware supports the full data-alterable `<ea>`
set for both mnemonics — (An), (An)+, -(An), (d16,An), (d8,An,Xn),
(xxx).W, (xxx).L — despite both mnemonics reading as long-frozen
"done" families in a release-count view. This gap was explicitly
flagged by this session's own comprehensive status assessment (see
`CPU_MILESTONE_STATE.md`) as ≈15% of CLR's/NOT's own real addressing
surface having been covered until now. This is the twenty-fifth
Release executed under the CPU Architecture Release Optimization
Protocol.

---

# 2. Architectural Rationale

CLR/NOT are pure single-operand instructions — unlike MOVEA/ADDA/
SUBA/CMPA (R0261-R0263), there is no separate source register field
anywhere in the opcode. The already-existing Dn-form MATCH values
(`0x4200`/`0x4240`/`0x4280` for CLR.B/W/L, `0x4600`/`0x4640`/`0x4680`
for NOT.B/W/L) already fix mode=000 in bits 5-3; substituting the SAME
+0x008-per-mode offset ladder R0261's own MOVEA first established
(the mode field occupies the identical bit position, bits 5-3, in
both instruction shapes) gives every memory form directly: AI=+0x10,
PI=+0x18, PD=+0x20, DI=+0x28, IX=+0x30, then mode=111: AW=+0x38,
AL=+0x39. MASK=0xFFF8 for the five register-bearing forms; MASK=0xFFFF
for AW/AL, matching PEA's own R0021 precedent (no separate register
field survives once mode=111 and the sub-mode is fixed).

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all forty-two of this
Release's own new MATCH values. Found ZERO existing constants or
handlers in this range. The `SS=11` sub-range at both mnemonics' own
top byte is real hardware's own MOVE-to-SR/reserved territory —
already structurally excluded by this Release's own MASK fixing the
SS field to `00`/`01`/`10`.

**CCR: IDENTICAL to the already-implemented Dn forms at every size** —
confirmed against Musashi's own `clr`/`not` memory-form handlers, not
assumed to transfer automatically. CLR: N=0, Z=1, V=0, C=0
unconditionally; NOT: N/Z from the complemented result, V=C=0. X
unaffected by either mnemonic, at any destination kind.

**Architectural decision, the genuinely new question this Release
answers: CLR's own memory destination performs a discarded READ before
the WRITE, deliberately deviating from Musashi.** Musashi's own
`clr,N,.,.` memory-form handlers issue a bare write with no read at
all — Musashi is a functional-correctness core and does not model
this. Real MC68000 silicon DOES perform a read cycle before the write
for CLR's own memory (not Dn) destination — a well-documented
microcode quirk (the same modify-cycle sequence is reused across every
single-operand instruction in this family, and CLR simply never uses
the read result). This has genuine historical significance for Amiga
preservation specifically: clearing a memory-mapped hardware register
with CLR can trigger that register's own read side effects, a real,
documented gotcha for 68000 systems programming. Given the Manifest's
own "Historical Accuracy Over Convenience" priority (Sec 4.2) and the
Motorola manual's own status as Authorized Technical Ground Truth
(Sec 4.3.1, outranking Musashi, an approved secondary cross-check
reference only), this Release's own CLR memory handlers deliberately
issue a read (discarding the value) before the write. CLR's own Dn
form is correctly NOT changed to match (register reads have no
observable side effect to model).

**Known limitation, documented rather than overclaimed**: this
project's own `am_memory_read8`/`am_memory_write8` share an identical
bounds check (same valid-address range for both), so no black-box test
against this Release's own `am_memory_t` model can empirically
distinguish "a genuine read occurred and failed" from "a bare write
would have failed at the same address anyway." The read-before-write
claim is therefore a source-level architectural guarantee (verifiable
by reading `handle_clr_b_ai`'s own body, which calls
`am_memory_read8` before `am_memory_write8`), not independently
observable through the current test harness. It will become
empirically testable once a memory-mapped I/O device model with
distinguishable read/write failure or side-effect behavior exists.

**No pre-existing regression tests required updating** — an exhaustive
grep across the entire test tree for all forty-two of this Release's
own new MATCH values found zero collisions with any existing test's
own literal opcode construction, unlike R0261-R0263 which each needed
tens of legacy regression-test updates. Two long-standing legacy
regression tests (`test_clr_l_does_not_misdecode_memory_destination_
form`, `test_not_l_does_not_misdecode_memory_destination_form`) probe
mode=001 (An-direct) specifically — a mode that remains illegal for
both mnemonics on real hardware (CLR/NOT never support An as a
destination, on any Motorola silicon) and was never in this Release's
own scope; both continue to correctly assert rejection, unchanged.

---

# 3. Engineering Goal

Extend the opcode dispatch table with forty-two handlers (2 mnemonics
× 3 sizes × 7 addressing forms) that write a computed value (zero for
CLR, the bitwise complement of the destination for NOT) to any legal
data-alterable memory destination, with CLR additionally performing a
discarded read first to match real hardware's own microcode behavior.

---

# 4. Scope

### Included

- 42 new `AM_CPU_OPCODE_{CLR,NOT}_{B,W,L}_{AI,PI,PD,DI,IX,AW,AL}_
  MASK`/`MATCH` constant pairs
- 42 new private handlers
- 42 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_clr.c` extended in place — 20 new tests
- `tests/machine/test_cpu_not.c` extended in place — 20 new tests
- No new CMake executables (existing `test_cpu_clr`/`test_cpu_not`
  already wired into `verify`)

### Excluded

- CLR/NOT An-direct (mode=001) — illegal on real hardware for both
  mnemonics; the pre-existing legacy regression tests probing this
  mode correctly continue to assert rejection, unchanged
- CLR/NOT PC-relative or immediate forms — not legal data-alterable
  destinations on real hardware
- Empirical (black-box) proof of CLR's own discarded-read behavior —
  documented as a known limitation of the current memory model, not
  achievable until a memory-mapped I/O device model exists
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0059-R0122 (frozen) — ADD's/SUB's own complete read-modify-write
memory-destination addressing computation, reused verbatim as the
addressing-fetch template for both mnemonics' own seven forms. R0261
(frozen) — the +0x008-per-mode offset ladder MOVEA first established,
directly reused for CLR's/NOT's own encoding derivation. R0021
(frozen) — PEA's own `MASK=0xFFFF` precedent for the register-field-
free mode-111 sub-forms.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- This session's own comprehensive status assessment, explicitly
  flagging CLR's/NOT's own Dn-only scope as a long-standing gap
- A Gate 0 research subagent's own recommendation, independently
  re-verified by direct bit-level derivation of all 42 MASK/MATCH
  pairs, a collision-check grep, and direct Musashi cross-check
  (including the genuinely new CLR read-before-write architectural
  question) before any code was written
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `clr`/`not` memory-form reference handlers, consulted
  directly for the CCR findings and the read-before-write divergence

---

# 7. Outputs

- 42 new table entries correctly decoding `CLR.B/.W/.L <ea>` and
  `NOT.B/.W/.L <ea>` across all seven legal data-alterable destination
  forms
- `tests/machine/test_cpu_clr.c` — 20 new tests, all passing
- `tests/machine/test_cpu_not.c` — 20 new tests, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 42 opcode constant pairs)

src/machine/
    am_cpu.c        (add 42 handlers, 42 table rows)

tests/machine/
    test_cpu_clr.c     (20 new tests, EXTENDED IN PLACE)
    test_cpu_not.c     (20 new tests, EXTENDED IN PLACE)

CMakeLists.txt   (verify target COMMENT/echo wording updated only)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0264 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0264 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 40 new checks-worth of tests (20 in `test_cpu_clr`, 20 in
  `test_cpu_not`) pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to the two extended test files
  among test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms CLR's own memory forms clear regardless
  of the prior memory value, with N/Z/V/C matching the Dn forms;
- a dedicated test confirms NOT's own memory forms complement the
  destination correctly, with N/Z from the result and V/C cleared;
- a dedicated test confirms CLR's own read failure (at an out-of-range
  address) leaves both cpu and memory completely unchanged, honestly
  documenting the black-box observability limit described above;
- a dedicated test confirms neither mnemonic disturbs memory outside
  its own destination width;
- the two pre-existing legacy regression tests probing the illegal
  An-direct mode continue to pass, unchanged.

### Note: twenty-fifth consecutive Release, clean on first run

All new tests in both `test_cpu_clr` and `test_cpu_not` passed on the
first build/test run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_clr`'s/`test_cpu_not`'s
own extended totals, all passing. Given a memory long word at `(A0)`
holding `0x0F0F0F0F` and `NOT.L (A0)` executed, the memory location
becomes `0xF0F0F0F0`, N is set (top bit of the complement), Z and V/C
are clear, and `A0` itself is unchanged. Given the same memory
location holding any value and `CLR.L (A0)` executed instead, the
location becomes `0x00000000` unconditionally, Z is set, N/V/C are
clear, and a genuine (discarded) read of the prior value occurs before
the write, matching real MC68000 microcode behavior.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_clr`, `test_cpu_not`
  (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a background research subagent's own
  recommendation independently re-verified via direct bit-level
  derivation of all 42 MASK/MATCH pairs, a proactive collision-check
  grep, and direct Musashi cross-check for the CCR shape and the
  genuinely new CLR read-before-write architectural question, all
  performed before any code was written)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run, zero pre-existing regression-test updates required
  (confirmed via exhaustive collision grep, a genuine departure from
  R0261-R0263's own pattern)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

CLR/NOT An-direct and PC-relative/immediate forms (illegal on real
hardware). Empirical proof of CLR's own read-before-write behavior
(documented limitation of the current memory model). Odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates: the immediate-to-
`<ea>` family (ADDI/SUBI/CMPI/ANDI/ORI/EORI, plus ANDI/ORI/EORI to
CCR/SR), Shift/Rotate's own Memory `<ea>` forms, MULU/MULS/DIVU/DIVS,
ABCD/SBCD/NBCD, CMPM (a structurally distinct, still-unscoped
mnemonic), or — the comprehensive status assessment's own single
highest-significance finding — beginning general exception/interrupt
architecture (currently ≈2% complete).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0264_CPU_Clr_Not_Address/
    ├── R0264_CPU_Clr_Not_Address.md
    ├── specs/
    │   ├── clr_not_ea_semantics.md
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
