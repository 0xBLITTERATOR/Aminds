# Release R0262
## CPU Add/Sub Address: ADDA.W/.L <ea>,An and SUBA.W/.L <ea>,An

**Release ID:** R0262
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0262 opens two new mnemonics — `ADDA.W/.L <ea>,An` and `SUBA.W/.L
<ea>,An` — batched together since they share an identical shape.
R0261's own Release Document explicitly flagged address-register
arithmetic as newly relevant now that MOVEA had proven the
"An-as-destination, reuse MOVE-family addressing" pattern; this
Release directly reuses that same proof for ADD's and SUB's own
families. This is the twenty-third Release executed under the CPU
Architecture Release Optimization Protocol.

---

# 2. Architectural Rationale

ADDA/SUBA each live under their own already-frozen family's top
nibble (ADD = `0xD`, SUB = `0x9`), distinguished from every
already-implemented Dn-destination opmode (`000`/`001`/`010`) and
memory-destination opmode (`100`/`101`/`110`) by opmode field (bits
8-6) = `011` (word) or `111` (long) — values ADD's/SUB's own
R0059-R0122 releases never used. Re-confirmed by direct review of
ADD's/SUB's own existing constants before writing any code, mirroring
R0261's own MOVEA-adjacency re-verification discipline: ZERO
collision.

**CCR: ADDA/SUBA set NO FLAGS AT ALL** — confirmed directly from
Musashi's own `adda,16/32,.,d/a/.`/`suba,16/32,.,d/a/.` handlers, each
a bare `*r_dst = MASK_OUT_ABOVE_32(*r_dst +/- src)` with zero `FLAG_*`
writes — the SAME "no flags" shape MOVEA (R0261) already established.
This was independently RE-CONFIRMED, not assumed to transfer
automatically, since ADDA/SUBA are genuinely different mnemonics from
MOVEA and could plausibly have had a different CCR shape (CMPA,
deliberately excluded from this Release's own scope, is exactly that
case: it DOES set N/Z/V/C like ordinary CMP, confirmed via Musashi's
own `cmpa,16/32,.,.` handlers — deferred to its own future Release
precisely because its own CCR shape needs its own dedicated
derivation).

**Unlike MOVEA's own word-form sign-extension** (applied to the moved
VALUE before overwriting An entirely), **ADDA.W/SUBA.W sign-extend
only the SOURCE OPERAND** before combining it with An's own EXISTING
value — confirmed via Musashi's own `MAKE_INT_16(src)` appearing
INSIDE the addition/subtraction expression itself, not applied to the
final result. This is a genuine accumulation (`An = An +/-
sign_extend(source)`), not an overwrite — An's own prior value is a
real operand, unlike MOVEA where it is discarded entirely. No `.B`
form exists for either mnemonic on real hardware, the same fact
MOVEA's own non-existent byte form already established.

**A genuinely new correctness question this Release had to resolve**:
for the `(An)+`/`-(An)` source forms, when the source and destination
register happen to COINCIDE (e.g. `ADDA.L (A0)+,A0`), does the
accumulation use the PRE- or POST-adjusted value of An? This question
does not arise for MOVEA (which overwrites An entirely, never reading
its own prior value) — it is genuinely new here, since ADDA/SUBA's own
destination write depends on the destination's CURRENT value.
Confirmed against Musashi's own C evaluation order — `uint src =
M68KMAKE_GET_OPER_AY_32;` (which both reads the memory value AND
performs the postincrement side effect) completes BEFORE `*r_dst` is
dereferenced in the following statement — that the POST-adjusted
value is the one used. This matches this Release's own generated
handler code exactly (mechanically derived from MOVEA's own
already-correct postincrement-then-write ordering), and is proven with
a dedicated same-register test for both mnemonics rather than merely
assumed correct because the code happened to compile.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all forty-eight of this
Release's own new MATCH values. Found ZERO existing constants or
handlers in this range.

**Fifty pre-existing regression tests across `test_cpu_add.c` (25) and
`test_cpu_sub.c` (25)** — which asserted an ADDA/SUBA-shaped opcode
was rejected as not-implemented, correct at the time they were written
— required updating, not deleting, mirroring the precedent R0261
already established for `test_cpu_move.c`'s own equivalent 21 tests.
Some of these are confusingly named "misdecode_movea" in
`test_cpu_add.c` — a copy-paste naming artifact from when that file's
own test-writing convention borrowed from `test_cpu_move.c`'s own — but
each was confirmed, by reading its own opcode constant directly (not
by trusting its own function name), to genuinely test ADDA's own
encoding.

---

# 3. Engineering Goal

Extend the opcode dispatch table with forty-eight handlers (2
mnemonics × 2 sizes × 12 source addressing forms) that read a source
operand via any legal ADD/SUB addressing mode and accumulate it onto
(ADDA) or subtract it from (SUBA) An's own existing value,
sign-extending the source at `.W`, touching no CCR flags at either
size.

---

# 4. Scope

### Included

- 48 new `AM_CPU_OPCODE_{ADDA,SUBA}_{W,L}_{DN,AN,AI,PI,PD,DI,IX,AW,AL,
  PCDI,PCIX,IMM}_MASK`/`MATCH` constant pairs
- 48 new private handlers
- 48 new table rows in `k_opcode_table`
- New `tests/machine/test_cpu_adda.c` — 95 checks across 35 tests
- New `tests/machine/test_cpu_suba.c` — 95 checks across 35 tests
- New `test_cpu_adda`/`test_cpu_suba` CMake executables, wired into
  the `verify` target
- 25 pre-existing regression tests in `tests/machine/test_cpu_add.c`
  updated (not deleted)
- 25 pre-existing regression tests in `tests/machine/test_cpu_sub.c`
  updated (not deleted)

### Excluded

- **CMPA** — deliberately deferred to its own future Release: unlike
  ADDA/SUBA, CMPA DOES set CCR flags (N/Z/V/C, like ordinary CMP),
  a genuinely different derivation this Release's own scope
  deliberately does not conflate with ADDA's/SUBA's own no-flags shape
- ADDA.B/SUBA.B — do not exist on real hardware (address registers
  cannot hold a byte)
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0261 (frozen) — MOVEA's own proof that "An-as-destination, reuse
MOVE-family addressing computation" is a safe, correct pattern, and
its own precedent for updating (not deleting) legacy not-yet-
implemented regression tests once their own premise becomes false.
R0059-R0122 (frozen) — ADD's/SUB's own complete addressing-mode
computation surface, reused verbatim for ADDA's/SUBA's own source-side
reads. R0022 (frozen) — `read_address_register`/
`write_address_register`'s own A7/USP-SSP alias resolution.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0261's own Release Document, explicitly flagging ADDA/SUBA/CMPA as
  the natural next candidate now that MOVEA has proven the pattern
- A Gate 0 research subagent's own recommendation, independently
  re-verified by direct bit-level review of ADD's/SUB's own existing
  constants, a collision-check grep, and direct Musashi cross-check
  (including the genuinely new same-register-source-and-destination
  ordering question) before any code was written
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `adda,16/32,.,d/a/.`/`suba,16/32,.,d/a/.` reference
  handlers, consulted directly for the CCR, sign-extension, and
  same-register-ordering findings

---

# 7. Outputs

- 48 new table entries correctly decoding `ADDA.W/.L <ea>,An` and
  `SUBA.W/.L <ea>,An` across all twelve legal source addressing forms
- New `tests/machine/test_cpu_adda.c`/`test_cpu_suba.c` — 95 checks
  each across 35 tests each
- `tests/machine/test_cpu_add.c`/`test_cpu_sub.c` — 25 tests updated
  in place each
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 48 opcode constant pairs)

src/machine/
    am_cpu.c        (add 48 handlers, 48 table rows)

tests/machine/
    test_cpu_adda.c    (NEW FILE)
    test_cpu_suba.c    (NEW FILE)
    test_cpu_add.c     (25 tests UPDATED IN PLACE)
    test_cpu_sub.c     (25 tests UPDATED IN PLACE)

CMakeLists.txt   (two new test executables, verify target wiring)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0262 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0262 is considered complete when:

- `aminds_machine` and all test executables (including the two new
  ones) build successfully under the same warnings-as-errors
  configuration established in R0001;
- all 95 new checks in `test_cpu_adda` and all 95 new checks in
  `test_cpu_suba` pass;
- all 50 updated checks across `test_cpu_add`/`test_cpu_sub` pass,
  confirming ADDA's/SUBA's own real effect where a rejection was
  previously, correctly, asserted;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to the two new test files and
  the two updated test files among test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per mnemonic confirms NO CCR flags are touched,
  using an operand pair that WOULD set flags under ordinary ADD's/
  SUB's own rule;
- a dedicated test per mnemonic confirms the SOURCE, not the result,
  is sign-extended before combining with An's own existing value;
- a dedicated test per mnemonic confirms the same-register
  source/destination `(An)+` case uses the POST-adjusted value as the
  accumulator base, matching Musashi's own evaluation order;
- a dedicated test per mnemonic confirms A7 aliasing resolves
  correctly for BOTH source-An and destination-An roles, in both
  privilege modes.

### Note: twenty-third consecutive Release, one own arithmetic slip caught on first run

94 of 95 new checks in `test_cpu_suba` passed on the first build/test
run; the single failure was my own hand-computed subtraction result in
`test_suba_w_does_not_misdecode_l_shape_or_ordinary_sub` — a
test-authoring arithmetic error (`0x10000 - 0xBEEF` miscalculated as
`0x1111` instead of the correct `0x4111`), not a handler defect. All
95 checks in `test_cpu_adda` passed on the absolute first run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_adda`'s/`test_cpu_suba`'s
own new totals, plus `test_cpu_add`'s/`test_cpu_sub`'s own updated
totals, all passing. Given `A1 = 0xFFFFFFFF` and `D3 = 1`, `ADDA.L
D3,A1` sets `A1 = 0x00000000` and leaves every CCR bit exactly as it
was — the identical operand pair would set both Z and C under
ordinary ADD's own rule, positively demonstrating ADDA's own
no-flags-at-all behavior.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_adda`,
  `test_cpu_suba`, `test_cpu_add`, and `test_cpu_sub` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a background research subagent's own
  recommendation independently re-verified via direct bit-level
  review of ADD's/SUB's own existing constants, a proactive
  collision-check grep, and direct Musashi cross-check for the CCR
  shape, sign-extension formula, and the genuinely new same-register
  ordering question, all performed before any code was written)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — one own
  arithmetic slip caught and fixed on first run, plus 50 pre-existing
  regression tests correctly identified and updated across two files
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

CMPA (deliberately deferred to its own future Release — genuinely
different CCR shape). ADDA.B/SUBA.B (do not exist on real hardware).
Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates: **CMPA** (this
Release's own explicitly deferred sibling — now with ADDA/SUBA's own
addressing pattern proven twice over, only its own genuinely different
flag-setting CCR shape needs its own dedicated derivation), CLR's/
NOT's own memory-operand forms, the immediate-to-`<ea>` family
(ADDI/SUBI/CMPI/ANDI/ORI/EORI), Shift/Rotate's own Memory `<ea>`
forms, MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, or beginning general
exception/interrupt architecture (currently ≈2% complete, the
assessment's own single highest-significance finding).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0262_CPU_Add_Sub_Address/
    ├── R0262_CPU_Add_Sub_Address.md
    ├── specs/
    │   ├── adda_suba_semantics.md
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
