# Release R0261
## CPU Move Address: MOVEA.W/.L <ea>,An

**Release ID:** R0261
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0261 opens a new mnemonic — `MOVEA.W/.L <ea>,An` — the second
Release following this session's own comprehensive status assessment,
alongside TST (R0260) one of the highest-frequency real-world 68000
opcodes and entirely unimplemented until now. Unlike TST, MOVEA is
structurally COUPLED to the already-frozen MOVE opcode surface (211
existing constants): it shares MOVE's own top-level format, requiring
careful Gate 0 verification of that interaction before scoping — R0260's
own Release Document explicitly flagged this. This is the
twenty-second Release executed under the CPU Architecture Release
Optimization Protocol.

---

# 2. Architectural Rationale

MOVEA is distinguished from ordinary MOVE purely by its own
destination-mode field (bits 8-6) = `001` (An direct) — the exact
"MOVEA-style adjacency hazard" every one of MOVE's own R0009/
R0025-R0058 releases already anticipated and excluded by construction
(their own MASK values never match destination-mode-`001`; documented
at nearly every MOVE definition site in `am_cpu.h`). Re-confirmed here
by direct bit-level review of every existing MOVE constant before
writing any new code: ZERO collision risk, independently re-verified,
not merely trusted from those prior comments.

**Size field**: `11` = word, `10` = long — MOVE's own established,
if unusual, ordering, confirmed against the already-frozen
`AM_CPU_OPCODE_MOVE_L_DN_DN_MATCH = 0x2000` / `MOVE_W_DN_DN_MATCH =
0x3000`. No byte form exists on real hardware (an address register
cannot hold a byte-sized quantity).

**CCR**: MOVEA sets NO FLAGS AT ALL — confirmed directly from
Musashi's own `movea,16,.,.`/`movea,32,.,.` handlers, which contain
zero `FLAG_*` writes of any kind. Simpler than TST (R0260), which at
least computes N/Z.

**MOVEA.W's own word form sign-extends into the full 32-bit
destination register** — confirmed via Musashi's own `AX =
MAKE_INT_16(DY)` — unlike ordinary MOVE.W into Dn, which never
sign-extends and always preserves the destination's own upper 16
bits. MOVEA.W's own destination is therefore genuinely different: the
ENTIRE 32-bit register is replaced, not merely its own low word,
because address registers have no "upper bits preserved" concept on
real hardware.

**Scoped to both sizes × all twelve legal MOVE source addressing
forms in ONE Release** (Dn, An, (An), (An)+, -(An), d16(An),
d8(An,Xn), abs.W, abs.L, d16(PC), d8(PC,Xn), #imm) — every one of
these addressing-mode READ computations is already fully proven,
unmodified, by MOVE's own existing handlers (R0025-R0058): this
Release reuses each one verbatim, only changing the destination from
`cpu->d[reg_dst]` to `write_address_register(cpu, reg_dst, ...)` and
adding word-form sign-extension. The Release Optimization Protocol's
own "batch aggressively when a pattern is proven" clause applies at
full strength — there is no genuinely new addressing computation
anywhere in this Release.

**Genuinely new addressing territory despite the above**: source An
DIRECT (mode `001`) has NEVER been implemented for ordinary MOVE in
this codebase (confirmed via `grep` — zero
`AM_CPU_OPCODE_MOVE_*_AN_*` constants exist anywhere). MOVE's own
destination cannot be An (that is exactly MOVEA's own reason to
exist), but MOVE's own SOURCE could legally be An on real hardware,
and this codebase simply never built that source form for MOVE.
MOVEA is therefore the FIRST instruction in this codebase's own
history to read An as a source register via `read_address_register`
(correctly resolving the A7/USP-SSP alias) for the operand's own
value being moved, not a base address being added to.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all twenty-four of this
Release's own new MATCH values. Found ZERO existing constants or
handlers in this range — independently re-confirming the "MOVEA
adjacency hazard already excluded" claim every prior MOVE doc comment
already made.

**Twenty-one pre-existing regression tests in `test_cpu_move.c` — which
asserted a MOVEA-shaped opcode was rejected as not-implemented,
written back when MOVEA genuinely didn't exist — required updating,
not deleting**, mirroring CLR's/NOT's own R0006/R0104 precedent for
this exact situation (a legacy "not yet implemented" regression test
whose own premise becomes false once the adjacent mnemonic is
genuinely built). Each was updated to assert MOVEA's own real effect
(`AM_OK` returned, `pc` advanced by exactly 2) rather than deleted, per
the project's own established discipline for this class of change.

---

# 3. Engineering Goal

Extend the opcode dispatch table with twenty-four handlers (2 sizes ×
12 source addressing forms) that read a source operand via any legal
MOVE addressing mode and write it into An, sign-extending at `.W`,
touching no CCR flags at either size.

---

# 4. Scope

### Included

- 24 new `AM_CPU_OPCODE_MOVEA_{W,L}_{DN,AN,AI,PI,PD,DI,IX,AW,AL,PCDI,
  PCIX,IMM}_MASK`/`MATCH` constant pairs
- 24 new private handlers
- 24 new table rows in `k_opcode_table`
- New `tests/machine/test_cpu_movea.c` — 94 checks across 33 tests
- New `test_cpu_movea` CMake executable, wired into the `verify` target
- 21 pre-existing regression tests in `tests/machine/test_cpu_move.c`
  updated (not deleted) to reflect MOVEA's own real, now-implemented
  effect

### Excluded

- MOVEA.B — does not exist on real hardware (address registers cannot
  hold a byte); confirmed correctly still rejected via the SEPARATE,
  still-passing `test_move_b_*_does_not_misdecode_movea_shaped_opcode`
  tests, which use a genuinely different byte-size-mode-001 constant
  never touched by this Release
  Reserved encoding of any kind
- Ordinary MOVE's own source-An form (mode `001` as a source for
  non-MOVEA MOVE) — a separate, still-unimplemented gap, correctly
  left untouched (confirmed via the still-passing
  `test_move_*_does_not_misdecode_movea_shaped_opcode` tests that use
  `OPCODE_MOVE_L_AN_DIRECT_SHAPE`, a genuinely different constant)
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0009/R0025-R0058 (frozen) — MOVE's own complete addressing-mode
computation surface, reused verbatim for MOVEA's own source-side
reads. R0022 (frozen) — `read_address_register`/`write_address_register`'s
own A7/USP-SSP alias resolution, reused for both MOVEA's own source-An
and destination-An forms. R0006/R0104 (frozen) — the "update, don't
delete, a legacy not-yet-implemented regression test once its own
premise becomes false" precedent, applied here to `test_cpu_move.c`'s
own 21 affected tests.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- This session's own comprehensive status assessment, and R0260's own
  Release Document, both flagging MOVEA as the natural next
  self-contained-vs-coupled candidate
- A Gate 0 research subagent's own recommendation, independently
  re-verified by direct bit-level review of every existing MOVE
  constant, a collision-check grep, and direct Musashi cross-check
  before any code was written
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `movea,16,.,d`/`movea,16,.,a`/`movea,32,.,d`/
  `movea,32,.,a` reference handlers, consulted directly for both the
  sign-extension formula and the "no CCR flags at all" confirmation

---

# 7. Outputs

- 24 new table entries correctly decoding `MOVEA.W/.L <ea>,An` across
  all twelve legal source addressing forms
- New `tests/machine/test_cpu_movea.c` — 94 checks across 33 tests
- `tests/machine/test_cpu_move.c` — 21 tests updated in place
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 24 opcode constant pairs)

src/machine/
    am_cpu.c        (add 24 handlers, 24 table rows)

tests/machine/
    test_cpu_movea.c   (NEW FILE)
    test_cpu_move.c    (21 tests UPDATED IN PLACE)

CMakeLists.txt   (new test_cpu_movea executable, verify target wiring)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0261 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0261 is considered complete when:

- `aminds_machine` and all test executables (including the new
  `test_cpu_movea`) build successfully under the same
  warnings-as-errors configuration established in R0001;
- all 94 new checks in `test_cpu_movea` pass;
- all 21 updated checks in `test_cpu_move` pass, confirming MOVEA's
  own real effect where a rejection was previously (correctly, at the
  time) asserted;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to `test_cpu_movea.c` (new)
  and `test_cpu_move.c` (21 tests updated) among test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms MOVEA sets NO CCR flags at all, using an
  operand value (zero) that WOULD set Z under ordinary MOVE's own
  rule, positively distinguishing "no flags at all" from "flags
  happen to end up correct by coincidence";
- a dedicated test confirms MOVEA.W's own word form replaces the
  ENTIRE destination register, not merely the low word (unlike
  ordinary MOVE.W into Dn);
- a dedicated test confirms A7 aliasing resolves correctly for BOTH
  MOVEA's own source-An and destination-An roles, in both supervisor
  and user mode.

### Note: twenty-second consecutive Release, one own arithmetic slip caught on first run

93 of 94 new checks in `test_cpu_movea` passed on the absolute first
build/test run; the single failure was my own hand-computed
`pc`-advancement expectation in `test_movea_l_al_basic` (`0x188`
instead of the correct `0x186`) — a test-authoring arithmetic error,
not a handler defect (the underlying handler's own `pc += 6u` was
correctly derived from the start). Caught immediately by the `[FAIL]`
output and corrected before proceeding.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_movea`'s own new total,
plus `test_cpu_move`'s own updated total, all passing. Given `D3 =
0x0000BEEF`, `MOVEA.W D3,A1` sets `A1 = 0xFFFFBEEF` (sign-extended)
and leaves every CCR bit exactly as it was beforehand, regardless of
what those bits were set to.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_movea` and
  `test_cpu_move` (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a background research subagent's own
  recommendation independently re-verified via direct bit-level
  review of every existing MOVE constant, a proactive collision-check
  grep, and direct Musashi cross-check for both the sign-extension
  formula and the no-CCR-flags claim, all performed before any code
  was written)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — one own
  arithmetic slip caught and fixed on first run, plus 21 pre-existing
  regression tests correctly identified and updated
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVEA.B (does not exist on real hardware). Ordinary MOVE's own
source-An form. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. With both of this session's own
status-assessment-flagged highest-frequency-opcode gaps (TST, MOVEA)
now closed, candidates include: CLR's/NOT's own memory-operand forms
(closing their own long-standing Dn-only gap), the immediate-to-`<ea>`
family (ADDI/SUBI/CMPI/ANDI/ORI/EORI), address-register arithmetic
(ADDA/SUBA/CMPA — now that MOVEA's own landing has proven the
"An-as-destination" pattern this family would also need), MULU/MULS/
DIVU/DIVS, ABCD/SBCD/NBCD, or beginning general exception/interrupt
architecture (currently ≈2% complete, the assessment's own single
highest-significance finding).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0261_CPU_Movea/
    ├── R0261_CPU_Movea.md
    ├── specs/
    │   ├── movea_semantics.md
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
