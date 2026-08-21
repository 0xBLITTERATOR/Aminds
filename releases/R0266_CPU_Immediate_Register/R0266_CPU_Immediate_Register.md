# Release R0266
## CPU Immediate Register: ADDI.B/.W/.L, SUBI.B/.W/.L, ANDI.B/.W/.L, ORI.B/.W/.L, EORI.B/.W/.L Dn

**Release ID:** R0266
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0266 batches five mnemonics aggressively behind R0265's own now-proven
immediate-group opcode-shape pattern (top nibble `0000`): `ADDI`,
`SUBI`, `ANDI`, `ORI`, and `EORI`, all `#imm,Dn`, all three sizes each
(15 handlers total). R0265's own explicit purpose was to isolate the
one genuinely new question — the opcode shape and immediate-fetch
sequencing — from everything already proven elsewhere; this Release
is the direct payoff of that isolation, since every one of these five
mnemonics' own write-back and CCR behavior was already independently
proven by their own existing Dn,Dn register forms. This is the
twenty-seventh Release executed under the CPU Architecture Release
Optimization Protocol.

---

# 2. Architectural Rationale

Each mnemonic occupies its own top byte within the immediate-group
nibble, spaced by `0x02` and matching the real MC68000 opcode map
exactly: `ORI=0x00, ANDI=0x02, SUBI=0x04, ADDI=0x06`, [`0x08` = Bit
Manipulation's own immediate forms, R0254-R0257, already occupied],
`EORI=0x0A`, [`0x0C` = CMPI, R0265, already implemented]. Size field
(`ss`, bits 7-6) and mode field (bits 5-3, fixed `000` for this
Release's own Dn-only scope) occupy the identical position CMPI's own
R0265 already established.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree AND the entire test tree for
all fifteen of this Release's own new MATCH values. Found ZERO
existing constants, handlers, or literal test opcodes in this range —
confirmed directly, including a specific concern that opcode `0x0000`
(ORI.B D0) is an extremely common data-value literal throughout the
test tree; a full `verify` run after implementation confirmed no
pre-existing test's own use of that literal value was ever executed
as a dispatched opcode.

**CCR: two distinct, independently-proven formulas, neither
re-derived from scratch, each verified by direct reading of its own
mnemonic's existing Dn,Dn register-form handler before being reused**:
ADDI/SUBI compute N/Z/V/C from the full add/sub with X MIRRORING C
exactly (confirmed against `handle_add_l_dn_dn`/`handle_sub_l_dn_dn`,
R0010/R0011); ANDI/ORI/EORI set N/Z from the result with V and C
UNCONDITIONALLY CLEARED and X UNTOUCHED (confirmed against
`handle_and_l_dn_dn`/`handle_or_l_dn_dn`/`handle_eor_l_dn_dn`,
R0016/R0017).

**EORI is a GENUINELY NEW capability, not a second route to an
already-reachable effect** — confirmed in R0265's own research and
re-verified here before implementation: EOR's own general opcode is
one-directional (Dn is always the source, never able to accept an
immediate the way ADD's/SUB's/AND's/OR's own general opcodes already
do via their own immediate-mode EA slot), so EORI is the FIRST way to
XOR an immediate into a register at all in this codebase's own
history. A dedicated test (`test_eori_l_is_first_way_to_xor_
immediate_into_a_register`) makes this concrete rather than leaving it
as prose alone.

**The only mechanically new piece — writing the immediate-derived
result back to Dn — is a trivial composition of two already
independently-proven idioms** (CMPI's own immediate fetch + each
mnemonic's own already-proven Dn,Dn register-form write-back), not new
architecture. For byte/word sizes, this reduces to a SINGLE-sided
partial-width write (source and destination are the same register,
Dn itself), a strict subset of the already-proven two-sided case
ADD.B/W Dn,Dn (R0013) established — confirmed, not merely assumed, by
tracing through the reduction explicitly before generating code.

---

# 3. Engineering Goal

Extend the opcode dispatch table with fifteen handlers (5 mnemonics ×
3 sizes, Dn-only) that fetch an immediate operand, combine it with a
data register using each mnemonic's own already-proven operation and
CCR formula, and write the result back to that same register.

---

# 4. Scope

### Included

- 15 new `AM_CPU_OPCODE_{ADDI,SUBI,ANDI,ORI,EORI}_{B,W,L}_DN_MASK`/
  `MATCH` constant pairs
- 15 new private handlers
- 15 new table rows in `k_opcode_table`
- 5 new test files (one per mnemonic): `test_cpu_addi.c`,
  `test_cpu_subi.c`, `test_cpu_andi.c`, `test_cpu_ori.c`,
  `test_cpu_eori.c` — 13 tests each, 65 tests total
- 5 new `test_cpu_{addi,subi,andi,ori,eori}` CMake executables, wired
  into the `verify` target

### Excluded

- ADDI/SUBI/ANDI/ORI/EORI's own memory `<ea>` destination forms —
  deferred to a future Release
- ANDI/ORI/EORI to CCR/SR — a smaller, self-contained mechanism with
  its own privilege considerations, deferred
- CMPI's own memory `<ea>` forms — deferred
- CMPM — a structurally distinct, still-unscoped mnemonic
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0265 (frozen) — CMPI's own proof of the immediate-group opcode shape
and immediate-fetch sequencing, reused verbatim. R0010/R0011/R0016/
R0017 (frozen) — ADD's/SUB's/AND's/OR's own Dn,Dn register-form CCR
formulas, reused verbatim. R0017's/R0224's own EOR family — confirming
EOR's own one-directional general-opcode shape, the basis for this
Release's own "EORI is genuinely new" finding.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0265's own Release Document, explicitly recommending this batch as
  the natural next step once CMPI's own opcode-shape groundwork was
  proven
- A Gate 0 research subagent's own recommendation, independently
  re-verified by direct bit-level derivation of all 15 MASK/MATCH
  pairs, direct reading of each mnemonic's own existing Dn,Dn CCR
  formula, and a proactive collision-check grep across both the source
  tree and the entire test tree, all performed before any code was
  written
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- 15 new table entries correctly decoding `ADDI/SUBI/ANDI/ORI/EORI
  .B/.W/.L #imm,Dn`
- 5 new test files, 65 tests total, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 15 opcode constant pairs)

src/machine/
    am_cpu.c        (add 15 handlers, 15 table rows)

tests/machine/
    test_cpu_addi.c    (NEW FILE, 13 tests)
    test_cpu_subi.c    (NEW FILE, 13 tests)
    test_cpu_andi.c    (NEW FILE, 13 tests)
    test_cpu_ori.c     (NEW FILE, 13 tests)
    test_cpu_eori.c    (NEW FILE, 13 tests)

CMakeLists.txt   (five new test executables, verify target wiring)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0266 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0266 is considered complete when:

- `aminds_machine` and all test executables (including the five new
  ones) build successfully under the same warnings-as-errors
  configuration established in R0001;
- all 65 new tests across the five new files pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to the five new test files
  among test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per arithmetic mnemonic (ADDI/SUBI) confirms X
  mirrors C, reusing each mnemonic's own already-established V/C
  boundary;
- a dedicated test per logical mnemonic (ANDI/ORI/EORI) confirms V/C
  are unconditionally cleared and X is left untouched;
- a dedicated test confirms EORI genuinely introduces a new
  capability rather than duplicating an existing effect;
- a dedicated test per mnemonic confirms it never misdecodes as its
  own structurally adjacent immediate-group neighbor.

### Note: twenty-seventh consecutive Release, clean on first run

All 65 tests across all five new files passed on the first build/test
run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus all five new suites' own totals, all
passing. Given `D4 = 0x0F0F0F0F` and `EORI.L #$FFFFFFFF,D4` executed,
`D4` becomes `0xF0F0F0F0` — every bit inverted, a capability that did
not exist anywhere in this codebase before this Release, since EOR's
own general opcode never accepts an immediate operand at all.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_addi`, `test_cpu_
  subi`, `test_cpu_andi`, `test_cpu_ori`, `test_cpu_eori` (see Section
  9) and the full regression suite, plus `check_no_dynamic_
  allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a background research subagent's own
  recommendation independently re-verified via direct bit-level
  derivation of all 15 MASK/MATCH pairs, direct reading of each
  mnemonic's own existing CCR formula, and a proactive collision-check
  grep across both the source tree and the entire test tree, all
  performed before any code was written)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run, zero pre-existing regression-test updates required
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ADDI/SUBI/ANDI/ORI/EORI's own memory `<ea>` forms. ANDI/ORI/EORI to
CCR/SR. CMPI's own memory `<ea>` forms. CMPM. Odd-address checking.
No change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates: ADDI/SUBI/ANDI/ORI/
EORI's own memory `<ea>` forms (a CLR/NOT-style gap-closing Release),
CMPI's own memory `<ea>` forms, ANDI/ORI/EORI to CCR/SR (a small,
self-contained mechanism), Shift/Rotate's own Memory `<ea>` forms,
MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, CMPM, TST's own still-open Memory
`<ea>` forms, or — the comprehensive status assessment's own single
highest-significance finding — beginning general exception/interrupt
architecture (currently ≈2% complete).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0266_CPU_Immediate_Register/
    ├── R0266_CPU_Immediate_Register.md
    ├── specs/
    │   ├── immediate_register_semantics.md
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
