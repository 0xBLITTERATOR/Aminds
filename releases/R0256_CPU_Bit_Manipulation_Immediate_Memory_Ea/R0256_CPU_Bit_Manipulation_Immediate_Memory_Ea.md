# Release R0256
## CPU Bit Manipulation: BTST/BCHG/BCLR/BSET #<data>,<ea> (remaining data-alterable Memory submodes)

**Release ID:** R0256
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0256 batches the six remaining data-alterable Memory `<ea>` submodes
(Post-Increment, Pre-Decrement, Displacement, Indexed, Absolute Short,
Absolute Long) for the immediate bit-number Bit Manipulation form — 24
handlers in one Release. **With this freeze, Bit Manipulation's own
immediate-bit-number source is complete across EVERY data-alterable
destination mode**, mirroring R0254's own equivalent completion for
the register-bit-number source. This is the seventeenth Release
executed under the CPU Architecture Release Optimization Protocol.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: 24 more table rows.
Reuses the SAME mode-field offsets R0254's own register-form batch
established, applied to the immediate form's own Dn-base MATCH values
instead. `MASK = 0xFFF8` for PI/PD/DI/IX (only the destination
register field is wildcarded); `MASK = 0xFFFF` for AW/AL (fully
fixed, no bit-number-source register field to wildcard for the
immediate form at all).

**This batch genuinely exercises the two-extension-word ORDERING
R0255's own AI submode could not independently prove.** Re-confirmed
directly from Musashi's own `btst,8,s`/`bchg,8,s`/`bclr,8,s`/
`bset,8,s` handlers: the bit-number extension word is read
UNCONDITIONALLY FIRST, at `pc + 2`, before the `<ea>` computation
begins - for every submode in this batch, the addressing-mode's own
extension word(s) begin at `pc + 4`. `pc` advances by `4` for PI/PD
(no addressing extension word, matching AI's own R0255 value), `6`
for DI/IX/AW (one addressing extension word), and `8` for AL (a 32-bit
absolute address).

Proven per submode with a dedicated test using DIFFERENT numeric
values for the bit number (from the FIRST extension word) and the
addressing computation (from the SECOND extension word or beyond),
positively demonstrating the two are correctly kept separate - an
implementation that got the order backward would compute a wrong
address, a wrong bit number, or both.

Every other fact re-confirmed unchanged from R0253's/R0254's/R0255's
own establishment: bit number modulo 8; Z set from the tested bit's
own PRE-modification value; N/V/C unaffected; the addressing
computation and read/write sequencing for each submode copied
verbatim from the corresponding ADDQ.B handler (R0230-R0240), now
preceded by the bit-number extension-word read.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all 24 of this Release's
own new opcode values. Found ZERO existing constants or handlers in
this range.

No new files - `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/
`test_cpu_bclr.c`/`test_cpu_bset.c` are EXTENDED IN PLACE again.

---

# 3. Engineering Goal

Extend the opcode dispatch table with 24 handlers (6 submodes × 4
mnemonics) that test/modify a single bit (number = a 16-bit extension
word's own low byte, modulo 8, read BEFORE any addressing extension
word) in a byte located via each of the six remaining data-alterable
Memory `<ea>` addressing modes.

---

# 4. Scope

### Included

- 24 new `AM_CPU_OPCODE_{BTST,BCHG,BCLR,BSET}_IMM_{PI,PD,DI,IX,AW,AL}
  _MASK`/`MATCH` constant pairs
- 24 new private handlers
- 24 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/
  `test_cpu_bclr.c`/`test_cpu_bset.c` extended in place - no new
  executables
- Host-Side Automated Validation: 120 new checks across 48 new tests
  (30 checks/12 tests per mnemonic)
- **MILESTONE: Bit Manipulation's own immediate-bit-number source is
  now complete across every data-alterable destination mode**

### Excluded

- BTST's own PC-relative control addressing - deferred, per R0254's
  own scope note
- `.W`/`.L` sizes - not applicable to Bit Manipulation's own Memory
  form
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0255 (frozen) - the immediate-bit-number extension-word mechanic and
its own AI submode, whose limitation (unable to prove the two-
extension-word ordering) this Release directly resolves. R0230-R0240
(frozen) - ADDQ.B's own addressing-mode computations for each submode,
reused verbatim.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0255's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `btst,8,s`/`bchg,8,s`/`bclr,8,s`/`bset,8,s` reference
  handlers, consulted directly for the two-extension-word ordering
- Francesco's own CPU Architecture Release Optimization Protocol
  (2026-08-21), consulted directly to determine this Release's own
  scope

---

# 7. Outputs

- 24 new table entries correctly decoding `BTST`/`BCHG`/`BCLR`/
  `BSET #<data>,<ea>` for all six remaining data-alterable submodes
- `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/
  `test_cpu_bclr.c`/`test_cpu_bset.c` — each extended, 30 new checks
  across 12 new tests
- All other pre-R0256 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- **Bit Manipulation's own immediate-bit-number source reaches 100%
  completion across every data-alterable destination mode**

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add 24 opcode constant pairs)

src/machine/
    am_cpu.c      (add 24 handlers, 24 table rows)

tests/machine/
    test_cpu_btst.c   (EXTENDED IN PLACE)
    test_cpu_bchg.c   (EXTENDED IN PLACE)
    test_cpu_bclr.c   (EXTENDED IN PLACE)
    test_cpu_bset.c   (EXTENDED IN PLACE)

CMakeLists.txt   (verify target COMMENT wording only - no new executables)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0256 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0256 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every new check across all four extended suites (120/120) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0256 test file OTHER than the four
  Bit Manipulation files shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per submode per mnemonic confirms the bit number
  (from the FIRST extension word) and the addressing computation
  (from the SECOND extension word or beyond) are correctly kept
  separate, using deliberately different numeric values for each so
  a swapped-order implementation would produce an observably wrong
  result;
- a dedicated test per submode per mnemonic confirms the bit-number
  extension-word read fails independently, before any addressing
  extension word is even read.

### Note: zero test-authoring bugs, seventeenth consecutive clean Release

All 120 new checks passed on the first build/test run across all four
extended files.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus all four extended suites' own new
totals, all passing. Given `A0 = 0x10`, a bit-number extension word of
`2`, and a displacement extension word of `16`, `BCHG #2,(16,A0)`
complements bit 2 (not bit 16, and not some combination) of the byte
at address `0x20` (not address `2`) - the ordering established by
Musashi's own reference handlers is now genuinely exercised, not
merely assumed from AI's own degenerate case.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_btst`, `test_cpu_bchg`,
  `test_cpu_bclr`, `test_cpu_bset` (see Section 9) and the full
  regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (proactive collision search performed
  before any code was written; found zero collisions; Musashi's own
  `btst,8,s`/`bchg,8,s`/`bclr,8,s`/`bset,8,s` reference handlers
  consulted directly; scope determined per the Release Optimization
  Protocol - batching all six remaining submodes now that R0253's/
  R0254's own addressing patterns and R0255's own extension-word
  ordering claim were ready to be genuinely tested together)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — zero
  test-authoring bugs, first clean run for all four files
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

BTST's own PC-relative control addressing. `.W`/`.L` sizes. Odd-
address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. With Bit Manipulation now fully
complete (both bit-number sources, all data-alterable destination
modes), candidates include: BTST's own PC-relative control addressing
(the one remaining Bit Manipulation gap, applicable to BTST alone
since it never writes back), the byte/word "second wave" for either
Shift/Rotate count form, MULU/MULS/DIVU/DIVS, or the
immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0256_CPU_Bit_Manipulation_Immediate_Memory_Ea/
    ├── R0256_CPU_Bit_Manipulation_Immediate_Memory_Ea.md
    ├── specs/
    │   ├── bit_manipulation_immediate_memory_ea_semantics.md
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
