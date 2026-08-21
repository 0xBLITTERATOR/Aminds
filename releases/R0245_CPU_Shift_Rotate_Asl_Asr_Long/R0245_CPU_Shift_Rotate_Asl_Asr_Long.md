# Release R0245
## CPU Shift/Rotate: ASL.L/ASR.L #<data>,Dn (quick-immediate count)

**Release ID:** R0245
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0245 decodes and executes `ASL`/`ASR #<data>,Dn` — the quick-
immediate count, Dn-destination, `.L`-size-only form — opening the
Shift/Rotate family, the largest remaining unscoped mnemonic family in
this milestone. This is the sixth Release executed under the CPU
Architecture Release Optimization Protocol, and the second genuinely
new instruction family (after Bit Manipulation) this milestone has
opened under it.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
Scoped conservatively per the Release Optimization Protocol: shift/
rotate CCR rules are genuinely more complex than any prior mnemonic's
own V/C formula (V depends on a multi-bit "did the sign change during
the shift" check for ASL, not a simple two-operand comparison), so
this Release mirrors ADDQ's own R0225 precedent of opening with `.L`
size, quick-immediate count, Dn destination only - byte/word and the
register-count form are both deliberately deferred.

Encoding `1110 ccc d ss i tt rrr` — cross-checked against two
well-known real-hardware opcode values with the quick-count field set
to 1: `ASL.L #1,D0 = 0xE380`, `ASR.L #1,D0 = 0xE280`. `MASK = 0xF1F8` —
the same wildcard shape used throughout this project, re-confirmed
rather than assumed for this genuinely different opcode class
(`1110`-prefixed, never used before).

CCR formulas were re-derived directly from Musashi's own `asl,32,s`/
`asr,32,s` handlers (the "static"/quick-count form), not assumed from
any prior arithmetic mnemonic's own shape: `X = C` = the last bit
shifted out; ASL's own `V` is set unless the top `(data+1)` bits of
the ORIGINAL value are all identical (the sign changed at some point
during the shift); ASR's own `V` is ALWAYS CLEAR (arithmetic right
shift can never overflow). Since the quick count is always 1-8 (never
0), neither handler needs the "shift count is 0" special case the
general register-count form requires.

**A genuine bug caught and fixed during Gate 4**: the initial `MATCH`
constants were derived with the quick-count field already baked in
(`data=1`) instead of wildcarded to `0` — the convention every other
quick-data `MATCH` constant in this project uses (e.g.
`AM_CPU_OPCODE_ADDQ_L_DN_MATCH`). This caused the opcode builder's own
`MATCH | (field << 9) | dst` step to double-count the count field,
producing an opcode that never matched the dispatch table at all
(`am_cpu_execute_instruction` returned `AM_ERROR_OPCODE_NOT_
IMPLEMENTED` for every test). Diagnosed via a standalone scratch C
reproduction that isolated the failure to the dispatch table lookup
itself (not the handler body); fixed by re-deriving `MATCH` as the
correct field=0 base (`0xE180`/`0xE080`) and updating the doc comment
to state the convention explicitly, so a future Release opening a new
quick-data family does not repeat this exact mistake.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for this Release's own two new
opcode values. Found ZERO existing constants or handlers in this
range.

`tests/machine/test_cpu_asl.c` and `test_cpu_asr.c` are **new files**,
matching the "new mnemonic, new file" precedent.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that shift a
32-bit Dn register by a quick immediate count (1-8), computing full
N/Z/V/C/X per Musashi's own re-derived formulas, with no Memory
access at all.

---

# 4. Scope

### Included

- Two new `AM_CPU_OPCODE_{ASL,ASR}_L_DN_MASK`/`MATCH` constant pairs
- Two new private handlers: `handle_asl_l_dn`, `handle_asr_l_dn`
- Two new table rows in `k_opcode_table`
- Two new files, two new executables (CMakeLists.txt)
- Host-Side Automated Validation: 39 checks across 22 tests (21 ASL,
  18 ASR)

### Excluded

- `.B`/`.W` sizes — deferred to a future "second wave" Release
  (byte size's own static-count form has a genuine width-overflow
  edge case at `shift == 8` that `.L` size never hits, requiring its
  own dedicated Gate 0)
- The register-count form (`ASL/ASR Dx,Dy`) — introduces its own
  "shift count 0" special case, deferred
- LSL/LSR, ROXL/ROXR, ROL/ROR — every other Shift/Rotate type,
  entirely unscoped
- Every Memory `<ea>` destination form (word-only, shift-by-1 only on
  real hardware) — entirely unscoped
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

None — this Release introduces a genuinely new CCR shape, re-derived
directly from Musashi's own reference handlers rather than any prior
mechanism in this codebase.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0244's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `asl,32,s`/`asr,32,s` reference handlers (secondary
  cross-check reference per the project's own Emu68/Musashi reference
  policy), consulted directly for the CCR formulas rather than assumed
- Francesco's own CPU Architecture Release Optimization Protocol
  (2026-08-21), consulted directly to determine this Release's own
  conservative scope

---

# 7. Outputs

- Two new table entries correctly decoding `ASL.L`/`ASR.L
  #<data>,Dn`
- `tests/machine/test_cpu_asl.c` — new file, 21 checks across 11 tests
- `tests/machine/test_cpu_asr.c` — new file, 18 checks across 11 tests
- All other pre-R0245 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add 2 opcode constant pairs)

src/machine/
    am_cpu.c      (add 2 handlers, 2 table rows)

tests/machine/
    test_cpu_asl.c   (NEW FILE)
    test_cpu_asr.c   (NEW FILE)

CMakeLists.txt   (2 new executables, verify target wiring)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0245 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0245 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in the two new suites (21/18) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0245 test file shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms the quick-count "field 0 means 8"
  convention;
- a dedicated test confirms V and C CAN both be set together for ASL
  (unlike ADDQ, where they structurally never can);
- a dedicated test confirms V is ALWAYS CLEAR for ASR;
- a dedicated test confirms ASR's own sign-extension on a negative
  value;
- dedicated non-collision regressions confirm ASL's own and ASR's own
  real opcodes each decode through their own handler, not misrouted
  into each other (they differ only in bit 8).

### Note: a genuine bug caught and fixed during Gate 4

See Section 2 for the full account of the MATCH-constant bug
(quick-count field baked in instead of wildcarded to 0) caught by the
first test run and fixed via a standalone scratch reproduction before
the release's own clean run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both new suites' own totals, all
passing. Given `D0 = 0x80000000`, `ASL.L #1,D0` produces `D0 = 0`,
setting Z, C, X, AND V simultaneously (the sign changed from negative
to zero during the single-bit shift) — a combination ADDQ's own quick
data can never produce.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_asl`, `test_cpu_asr`
  (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (proactive collision search performed
  before any code was written; found zero collisions; Musashi's own
  reference handlers consulted directly for CCR formulas; scope
  determined per the Release Optimization Protocol — conservative,
  isolated new architecture)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — ONE genuine
  bug caught (the MATCH-constant field-baking mistake) and fixed
  before the clean run
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`.B`/`.W` sizes. The register-count form. LSL/LSR, ROXL/ROXR, ROL/ROR.
Every Memory `<ea>` destination form. Odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts,
DMA, bus arbitration, or cycle timing. No historical Amiga memory map.
No Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time — candidates include ASL/ASR's
own byte/word "second wave" (with the genuinely new width-overflow
edge case at `shift == 8` for `.B` size), LSL/LSR (Logical Shift, a
simpler V-always-clear CCR shape), ROL/ROR (Rotate, no X involvement),
MULU/MULS/DIVU/DIVS, or the immediate-to-`<ea>` forms.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0245_CPU_Shift_Rotate_Asl_Asr_Long/
    ├── R0245_CPU_Shift_Rotate_Asl_Asr_Long.md
    ├── specs/
    │   ├── asl_asr_semantics.md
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
