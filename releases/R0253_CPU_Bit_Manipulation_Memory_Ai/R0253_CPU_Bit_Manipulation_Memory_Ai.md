# Release R0253
## CPU Bit Manipulation: BTST/BCHG/BCLR/BSET Dn,(An) (Memory Address Register Indirect)

**Release ID:** R0253
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0253 opens `BTST`/`BCHG`/`BCLR`/`BSET Dn,(An)` — the FIRST Memory
`<ea>` destination form for Bit Manipulation. Every prior Bit
Manipulation Release (R0243 register bit-number, R0244 immediate
bit-number) targeted a Dn destination only. This Release moves the
milestone's focus away from the now-complete Shift/Rotate family
(R0245-R0252) onto a different mnemonic family, following the CPU
Architecture Release Optimization Protocol's own scope determination
by actual repository state. This is the fourteenth Release executed
under that Protocol.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: four more table rows.
Reuses the exact same `0000 sss 1 tt mmm rrr` table shape R0243's own
register-bit-number form established, with `mmm` (mode) changed from
`000` (Dn) to `010` (Address Register Indirect) - `rrr` is now the
address register `An` (wildcarded) instead of a data register.

`AM_CPU_OPCODE_{BTST,BCHG,BCLR,BSET}_AI_MASK = 0xF1F8` - the SAME mask
shape R0243's own Dn form used. `MATCH` is each mnemonic's own Dn-form
MATCH with the mode field changed: `BTST_AI_MATCH = 0x0110`,
`BCHG_AI_MATCH = 0x0150`, `BCLR_AI_MATCH = 0x0190`, `BSET_AI_MATCH =
0x01D0`. Cross-checked against a well-known real-hardware opcode
value: `BTST D1,(A0) = (0x0110 | (1 << 9)) = 0x0310`.

Re-derived directly from Musashi's own `btst,8,r`/`bchg,8,r`/
`bclr,8,r`/`bset,8,r` reference handlers, revealing what is genuinely
new relative to every prior Bit Manipulation Release:

- **Bit number modulo 8, not modulo 32** (`mask = 1 << (DX & 7)` in
  Musashi's own source) - since the destination is now a single BYTE
  in memory, not a 32-bit register. Re-confirmed, not assumed to
  transfer merely because the source-register-holds-the-bit-number
  mechanic is otherwise identical to R0243's own Dn form.
- **The FIRST fallible operation in BTST's own history** - its Dn
  form (R0243) never touched Memory at all; reading the destination
  byte can now fail.
- **BCHG/BCLR/BSET now perform a genuine Memory read-modify-write**,
  reusing the exact same "read destination, compute, write
  destination, commit only after both succeed" idiom ADDQ's/SUBQ's
  own R0230 `<ea>` Releases established (`handle_addq_b_ai`'s own
  shape), applied here to a bit-test-and-modify operation instead of
  an arithmetic one.
- **Address computed via `read_address_register` alone, no extension
  word** - Address Register Indirect's own simplest addressing shape,
  matching LEA's/PEA's own AI submode and ADDQ's/SUBQ's own Ai form.

Every other fact re-confirmed unchanged from R0243's own
establishment: Z is set from the tested bit's own PRE-modification
value (reusing `set_z_flag_from_tested_bit` unchanged, now sourced
from the Memory byte read rather than a register read); N/V/C
unaffected.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for `0x0110`/`0x0150`/
`0x0190`/`0x01D0`. Found ZERO existing constants or handlers in this
range.

`tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/`test_cpu_bclr.c`/
`test_cpu_bset.c` are EXTENDED IN PLACE (not forked), matching R0244's
own extension convention for this same family.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers that test/modify a
single bit (number = source Dn's own value modulo 8) in a byte located
via Address Register Indirect addressing, correctly handling the new
fallible Memory operation this destination form introduces while
reusing every other already-proven Bit Manipulation and Memory `<ea>`
mechanism unchanged.

---

# 4. Scope

### Included

- Four new `AM_CPU_OPCODE_{BTST,BCHG,BCLR,BSET}_AI_MASK`/`MATCH`
  constant pairs
- Four new private handlers: `handle_btst_ai`, `handle_bchg_ai`,
  `handle_bclr_ai`, `handle_bset_ai`
- Four new table rows in `k_opcode_table`
- `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/
  `test_cpu_bclr.c`/`test_cpu_bset.c` extended in place - no new
  executables
- Host-Side Automated Validation: 72 new checks across 35 new tests
  (18 checks/8 tests BTST; 18 checks/9 tests each BCHG/BCLR/BSET)

### Excluded

- Every other Memory `<ea>` addressing mode for Bit Manipulation
  (Post-Increment, Pre-Decrement, Displacement, Indexed, Absolute
  Short/Long) - deferred to future Release(s), following the same
  incremental-addressing-mode rollout ADDQ/SUBQ's own R0230+ Releases
  established
- The immediate-bit-number form's own Memory `<ea>` destination
  (`BTST #<data>,(An)` etc.) - deferred; this Release covers only the
  register-bit-number source paired with the new destination mode
- `.W`/`.L` sizes for the Memory `<ea>` destination form (the
  destination is always a single BYTE for every Memory form, by
  definition of the MC68000's own Bit Manipulation instruction set -
  not a size choice this Release makes, but worth stating explicitly)
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0243 (frozen) - the register-bit-number source mechanic, the table
shape, and the Z-from-pre-modification-value convention, reused
unchanged. R0230 (frozen) - ADDQ's own Address Register Indirect
Memory `<ea>` read-modify-write idiom, reused unchanged for
BCHG/BCLR/BSET's own destination access.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0252's frozen state as the concrete constraint this Release builds
  on (the prior Release, closing the entire Shift/Rotate register-
  count family)
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `btst,8,r`/`bchg,8,r`/`bclr,8,r`/`bset,8,r` reference
  handlers, consulted directly for the modulo-8 bit-number formula
- Francesco's own CPU Architecture Release Optimization Protocol
  (2026-08-21), consulted directly to determine this Release's own
  scope

---

# 7. Outputs

- Four new table entries correctly decoding `BTST`/`BCHG`/`BCLR`/
  `BSET Dn,(An)`
- `tests/machine/test_cpu_btst.c` — extended, 18 new checks across 8
  new tests
- `tests/machine/test_cpu_bchg.c` — extended, 18 new checks across 9
  new tests
- `tests/machine/test_cpu_bclr.c` — extended, 18 new checks across 9
  new tests
- `tests/machine/test_cpu_bset.c` — extended, 18 new checks across 9
  new tests
- All other pre-R0253 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add 4 opcode constant pairs)

src/machine/
    am_cpu.c      (add 4 handlers, 4 table rows)

tests/machine/
    test_cpu_btst.c   (EXTENDED IN PLACE)
    test_cpu_bchg.c   (EXTENDED IN PLACE)
    test_cpu_bclr.c   (EXTENDED IN PLACE)
    test_cpu_bset.c   (EXTENDED IN PLACE)

CMakeLists.txt   (verify target echo-string wording only - no new executables)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0253 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0253 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every new check across all four extended suites (72/72) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0253 test file OTHER than the four
  Bit Manipulation files shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per mnemonic confirms the bit number is taken
  modulo 8 (not 32), using a bit-number value (9) that only wraps
  meaningfully under the new modulus;
- a dedicated test confirms BTST's own destination BYTE READ can
  fail, and that the cpu is left completely unchanged - its FIRST
  fallible operation ever;
- dedicated tests confirm BCHG/BCLR/BSET each correctly read-modify-
  write the destination byte, leaving every OTHER bit of that byte
  untouched;
- dedicated non-collision regressions confirm a Dn-form-shaped opcode
  (mode = 000) still decodes as the Dn destination form (never
  touching Memory, even when the address register holds a
  deliberately invalid value), and that the Memory-shaped opcode
  (mode = 010) correctly reads/writes Memory rather than the
  destination Dn register.

### Note: zero test-authoring bugs

All 72 new checks passed on the first build/test run across all four
extended files - the fourteenth consecutive Release in this segment
(R0240-R0253) with zero reactive fixes.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus all four extended suites' own new
totals, all passing. Given a memory byte at address `0x200` holding
`0x0F` and `D1 = 3` (bit number), `BCLR D1,(A0)` (with `A0 = 0x200`)
clears bit 3, leaving the byte at `0x07`, and sets `Z` clear (the
tested bit's own pre-modification value, `1`, was not zero) - the same
Z-flag convention R0243's own Dn form established, now sourced from a
Memory byte instead of a register.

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
  `btst,8,r`/`bchg,8,r`/`bclr,8,r`/`bset,8,r` reference handlers
  consulted directly for the modulo-8 formula; scope determined per
  the Release Optimization Protocol - first Memory `<ea>` destination
  form for Bit Manipulation, reusing ADDQ's/SUBQ's own proven Memory
  read-modify-write idiom)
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

Every other Memory `<ea>` addressing mode for Bit Manipulation
(Post-Increment, Pre-Decrement, Displacement, Indexed, Absolute
Short/Long). The immediate-bit-number form's own Memory `<ea>`
destination. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates: the remaining
Memory `<ea>` addressing modes for Bit Manipulation's own register
form (Post-Increment, Pre-Decrement, Displacement, Indexed, Absolute
Short/Long - each following the exact same idiom this Release
established, likely batchable more aggressively now that the pattern
is proven), the immediate-bit-number form's own Memory `<ea>`
destination, the byte/word "second wave" for either Shift/Rotate count
form, MULU/MULS/DIVU/DIVS, or the immediate-to-`<ea>` forms
(ANDI/ORI/EORI/CMPI).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0253_CPU_Bit_Manipulation_Memory_Ai/
    ├── R0253_CPU_Bit_Manipulation_Memory_Ai.md
    ├── specs/
    │   ├── bit_manipulation_memory_ai_semantics.md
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
