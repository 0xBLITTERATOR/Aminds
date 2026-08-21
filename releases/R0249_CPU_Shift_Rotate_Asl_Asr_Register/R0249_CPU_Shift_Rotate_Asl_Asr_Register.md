# Release R0249
## CPU Shift/Rotate: ASL.L/ASR.L Dx,Dy (register-count)

**Release ID:** R0249
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0249 opens the register-count Shift/Rotate form: `ASL.L`/
`ASR.L Dx,Dy`, where the shift count comes from a Dn register's own
low 6 bits (`Dx & 0x3F`, range 0-63) instead of the quick-count
family's own fixed 1-8 immediate (R0245-R0248, now 100% complete for
`.L`-size Dn-destination). This is the tenth Release executed under
the CPU Architecture Release Optimization Protocol, and — per the
Protocol's own "scope conservatively when genuinely new architecture
is introduced" guidance — is deliberately scoped to ONLY the two ASx
mnemonics, not all eight register-count Shift/Rotate mnemonics at
once.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
Same `1110 ccc d ss i tt rrr` table shape the quick-count family
established, with bit 5 (`i`) now `1` (register count) instead of `0`
(quick count); bits 11-9 (`ccc`) are now the SOURCE register holding
the count, not a data field. `MASK = 0xF1F8` unchanged (bit 5 is
INCLUDED in the mask, so quick-count and register-count opcodes can
never collide by construction — re-confirmed by direct bit inspection
of the mask, not merely assumed). `MATCH` is each mnemonic's own
quick-form MATCH with bit 5 set: `AM_CPU_OPCODE_ASL_L_DN_R_MATCH =
0xE1A0`, `AM_CPU_OPCODE_ASR_L_DN_R_MATCH = 0xE0A0`. Cross-checked
against a well-known real-hardware opcode value: `ASL.L D1,D0 =
(0xE1A0 | (1 << 9)) = 0xE3A0`.

**Why this Release is scoped conservatively, unlike R0240's own
aggressive batching**: the register-count form introduces genuinely
new architecture relative to the quick-count family it reuses the
table shape from. Re-derived directly from Musashi's own `asl,32,r`/
`asr,32,r` reference handlers, which branch THREE ways on the count
(impossible for the quick-count form, whose field is always 1-8):

1. **`count == 0`**: the destination is left COMPLETELY UNCHANGED, `C`
   is CLEARED, but `X` IS NOT TOUCHED AT ALL — the only case in the
   entire Shift/Rotate family where a Shift instruction does not set
   `X = C` together. `N`/`Z` are still freshly computed from the
   (unchanged) value; `V` is unconditionally cleared.
2. **`1 <= count < 32`**: reuses the quick-count form's own proven
   result/`C`/`X`/`V` formulas unchanged.
3. **`count >= 32`** (a range the quick-count form's own 1-8 field can
   never reach): the result collapses to a fixed value — `0` for ASL,
   and for ASR either `0` or `0xFFFFFFFF` depending on the original
   value's own sign bit. `C`/`X` and `V` diverge genuinely between the
   two mnemonics here: ASL's own `C`/`X` depend on `count == 32`
   EXACTLY (reading bit 0 of the original value only at that one
   count, clearing unconditionally for every larger count), while
   ASL's own `V` collapses to a simple "original value nonzero" test.
   ASR's own `C`/`X`, by contrast, depend ONLY on the original value's
   sign bit, for EVERY count >= 32 alike — a genuinely different shape
   from ASL's own count-sensitive behavior, confirmed by a dedicated
   test using a count above 32 with a zero low bit.

Both formulas independently verified via a standalone 1152-case
numeric cross-check (all 64 possible `count` values 0-63, times 9
representative 32-bit operand patterns, times both directions) against
an independently-coded bit-by-bit reference implementation — zero
mismatches, performed BEFORE any handler code was written.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for `0xE1A0`/`0xE0A0`. Found
ZERO existing constants or handlers in this range.

`tests/machine/test_cpu_asl.c` and `test_cpu_asr.c` are EXTENDED IN
PLACE (not forked) — same mnemonic, same file, matching the project's
own "one file per mnemonic, extended across releases" convention
already established by, e.g., `test_cpu_and.c` across R0016/R0019.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that shift a 32-bit
Dn register by a count read from a SECOND Dn register's own low 6
bits, correctly branching across the three genuinely distinct
behaviors the count's own range implies, with no Memory access at all.

---

# 4. Scope

### Included

- Two new `AM_CPU_OPCODE_{ASL,ASR}_L_DN_R_MASK`/`MATCH` constant pairs
- Two new private handlers: `handle_asl_l_dn_r`, `handle_asr_l_dn_r`
- Two new table rows in `k_opcode_table`
- `tests/machine/test_cpu_asl.c`/`test_cpu_asr.c` extended in place —
  no new executables
- Host-Side Automated Validation: 60 new checks across 22 new tests
  (30 ASL, 30 ASR)

### Excluded

- The remaining six register-count Shift/Rotate mnemonics (LSL/LSR,
  ROL/ROR, ROXL/ROXR) — deferred to future Release(s), per this
  Release's own conservative scoping
- `.B`/`.W` sizes for the register-count form — deferred
- Every Memory `<ea>` destination form — entirely unscoped
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0245-R0248 (frozen) — the quick-count family's own table shape,
opcode-derivation discipline, and `1 <= count < 32` result/CCR
formulas reused unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0248's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `asl,32,r`/`asr,32,r` reference handlers, consulted
  directly for the three-way branch and the `count >= 32` degenerate
  formulas
- Francesco's own CPU Architecture Release Optimization Protocol
  (2026-08-21), consulted directly to determine this Release's own
  scope

---

# 7. Outputs

- Two new table entries correctly decoding `ASL.L`/`ASR.L Dx,Dy`
- `tests/machine/test_cpu_asl.c` — extended, 30 new checks across 11
  new tests
- `tests/machine/test_cpu_asr.c` — extended, 30 new checks across 11
  new tests
- All other pre-R0249 test files requiring zero source edits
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
    test_cpu_asl.c   (EXTENDED IN PLACE)
    test_cpu_asr.c   (EXTENDED IN PLACE)

CMakeLists.txt   (verify target echo-string wording only - no new executables)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0249 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0249 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every new check in both extended suites (60/60) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0249 test file OTHER than
  `test_cpu_asl.c`/`test_cpu_asr.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per mnemonic confirms `count == 0` leaves the
  destination completely unchanged, clears `C`, and leaves `X`
  UNTOUCHED (poisoned beforehand to a known value, confirmed
  unchanged afterward) — the only Shift instruction in the family that
  does not set `X = C` together;
- dedicated tests confirm the `count >= 32` degenerate behavior for
  both mnemonics, including the genuine divergence between ASL's own
  count-sensitive `C`/`X` (exactly `32` vs. larger) and ASR's own
  sign-only `C`/`X` (identical for every count `>= 32`);
- a dedicated test confirms the count register's own value is masked
  to its low 6 bits (`& 0x3F`), not used directly or masked to a
  narrower width, using a count register value of 67;
- a dedicated test confirms `ASL.L Dn,Dn`/`ASR.L Dn,Dn` (same register
  for both the count source and the destination) reads the count from
  the register's OWN original value before that register is
  overwritten with the shift result;
- dedicated non-collision regressions confirm a quick-count-shaped
  opcode still decodes as a quick shift (not misread as a
  register-count opcode), and that ASL's own and ASR's own real
  register-count opcodes (differing only in `d`) each decode through
  their own handler.

### Note: zero test-authoring bugs, fifth consecutive application of R0245's own lesson

The MATCH-constant field-baking bug R0245 caught reactively does not
apply here (this Release's own MATCH constants are derived by ORing a
single fixed bit into an already-correct quick-form MATCH, not by
baking in any specific count value), but the same care in verifying
constants by direct arithmetic before writing handler code was applied
regardless. All checks passed on the first build/test run for both
files.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both extended suites' own new
totals, all passing. Given `D0 = 0x80000000`, `D1 = 0` (count register
holding zero), `ASL.L D1,D0` leaves `D0` completely unchanged at
`0x80000000` — a value the quick-count form (whose field is always
1-8) can never produce, since it can never be asked to shift by 0.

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
  reference handlers consulted directly; scope determined per the
  Release Optimization Protocol — conservatively scoped to ONLY
  ASL/ASR given the genuinely new three-way branch architecture;
  result-value formulas independently numerically verified)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — zero
  test-authoring bugs, first clean run for both files
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

The remaining six register-count Shift/Rotate mnemonics. `.B`/`.W`
sizes for the register-count form. Every Memory `<ea>` destination
form. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. With ASL/ASR's own three-way
branch architecture now proven and tested, the remaining six
register-count mnemonics (LSL/LSR, ROL/ROR, ROXL/ROXR) are strong
candidates for a more aggressive batch now that the pattern is
confirmed safe to reuse — alongside the byte/word "second wave" for
the quick-count family, MULU/MULS/DIVU/DIVS, Bit Manipulation's Memory
`<ea>` destination forms, or the immediate-to-`<ea>` forms
(ANDI/ORI/EORI/CMPI).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0249_CPU_Shift_Rotate_Asl_Asr_Register/
    ├── R0249_CPU_Shift_Rotate_Asl_Asr_Register.md
    ├── specs/
    │   ├── asl_asr_register_semantics.md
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
