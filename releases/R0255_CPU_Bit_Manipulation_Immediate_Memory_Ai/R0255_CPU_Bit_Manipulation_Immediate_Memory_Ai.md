# Release R0255
## CPU Bit Manipulation: BTST/BCHG/BCLR/BSET #<data>,(An) (immediate bit-number, Memory Address Register Indirect)

**Release ID:** R0255
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0255 opens `BTST`/`BCHG`/`BCLR`/`BSET #<data>,(An)` — the first
Release combining Bit Manipulation's own immediate-bit-number
mechanic (R0244) with its own Memory `<ea>` destination mechanic
(R0253). This is the sixteenth Release executed under the CPU
Architecture Release Optimization Protocol, scoped CONSERVATIVELY to
ONLY the Address Register Indirect submode, per the Protocol's own
"scope conservatively when genuinely new architecture is introduced"
guidance.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: four more table rows.
Reuses the exact same `0000 1000 tt mmm rrr` fixed pattern R0244's own
Dn form established (no bit-number-source register field exists for
the immediate form at all), with the mode field (bits 5-3) now `010`
(Address Register Indirect) instead of `000` (Dn).
`AM_CPU_OPCODE_BTST_IMM_AI_MATCH = 0x0810`, `BCHG_IMM_AI_MATCH =
0x0850`, `BCLR_IMM_AI_MATCH = 0x0890`, `BSET_IMM_AI_MATCH = 0x08D0`.
`MASK = 0xFFF8` - the SAME mask R0244's own Dn form used.

Re-derived directly from Musashi's own `btst,8,s`/`bchg,8,s`/
`bclr,8,s`/`bset,8,s` reference handlers, revealing what is genuinely
new relative to every prior Bit Manipulation Release:

- **TWO extension words, in a specific order.** `OPER_I_8()` (the
  bit-number extension word) is read BEFORE `M68KMAKE_GET_OPER_AY_8`
  (the `<ea>` computation) in every one of the four Musashi handlers -
  standard MC68000 convention that immediate data always immediately
  follows the opcode word, before any other extension words.
- **For the AI submode specifically** (no addressing-mode extension
  word of its own, matching R0253's own AI finding), this collapses to
  exactly ONE extension word total: `pc += 4`, the SAME advancement
  R0244's own Dn form used - a coincidence of AI's own lack of
  addressing extension words, NOT evidence that the two-extension-
  word ordering itself has been exercised. That ordering fact only
  becomes independently observable once a submode with its OWN
  extension word (Displacement, Indexed, Absolute Short/Long) is
  implemented - deliberately deferred to a future Release rather than
  assumed correct by extrapolation from AI's own degenerate case.
- **Two INDEPENDENT fallible steps, proven as genuinely separate
  points of failure**: the bit-number extension-word read can fail
  (before the destination address is even used), and the destination
  byte read/write can fail SEPARATELY (after the extension-word read
  has already succeeded) - proven with two dedicated tests per
  mnemonic using different invalid-address placements to isolate each
  failure point independently.

Bit number remains modulo 8 (R0253's own finding, unchanged). Z
continues to be set from the tested bit's own PRE-modification value;
N/V/C unaffected. The address itself is computed via
`read_address_register` alone, matching R0253's own AI finding
exactly.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for `0x0810`/`0x0850`/
`0x0890`/`0x08D0`. Found ZERO existing constants or handlers in this
range.

No new files - `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/
`test_cpu_bclr.c`/`test_cpu_bset.c` are EXTENDED IN PLACE again.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers that test/modify a
single bit (number = a 16-bit extension word's own low byte, modulo 8)
in a byte located via Address Register Indirect addressing, correctly
sequencing the two required extension-word reads and their own
independent failure paths.

---

# 4. Scope

### Included

- Four new `AM_CPU_OPCODE_{BTST,BCHG,BCLR,BSET}_IMM_AI_MASK`/`MATCH`
  constant pairs
- Four new private handlers: `handle_btst_imm_ai`, `handle_bchg_imm_ai`,
  `handle_bclr_imm_ai`, `handle_bset_imm_ai`
- Four new table rows in `k_opcode_table`
- `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/
  `test_cpu_bclr.c`/`test_cpu_bset.c` extended in place - no new
  executables
- Host-Side Automated Validation: 65 new checks across 36 new tests

### Excluded

- The remaining six Memory `<ea>` submodes for the immediate-bit-
  number form (Post-Increment, Pre-Decrement, Displacement, Indexed,
  Absolute Short/Long) - deferred; DI/IX/AW/AL specifically will
  exercise the two-extension-word ordering this Release could not
  independently observe, and deserve their own dedicated Gate 0
  re-derivation rather than assumed-safe batching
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

R0244 (frozen) - the immediate-bit-number extension-word mechanic,
reused unchanged. R0253 (frozen) - the Memory `<ea>` AI destination
mechanic and modulo-8 bit-number formula, reused unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0254's frozen state as the concrete constraint this Release builds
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

- Four new table entries correctly decoding `BTST`/`BCHG`/`BCLR`/
  `BSET #<data>,(An)`
- `tests/machine/test_cpu_btst.c` — extended, 17 new checks across 9
  new tests
- `tests/machine/test_cpu_bchg.c`/`test_cpu_bclr.c`/`test_cpu_bset.c`
  — each extended, 16 new checks across 9 new tests
- All other pre-R0255 test files requiring zero source edits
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

CMakeLists.txt   (verify target COMMENT wording only - no new executables)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0255 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0255 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every new check across all four extended suites (65/65) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0255 test file OTHER than the four
  Bit Manipulation files shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per mnemonic confirms the bit-number extension-word
  read fails INDEPENDENTLY of, and BEFORE, the destination address is
  ever used;
- a dedicated test per mnemonic confirms the destination byte
  read/write can ALSO fail, separately, after the extension-word read
  has already succeeded;
- dedicated non-collision regressions confirm the register-bit-number
  AI form's own real opcode (R0253) still decodes through its own
  handler (advancing pc by only 2, not 4), and that the Dn-destination
  immediate form's own real opcode (R0244) still decodes through its
  own handler (never touching Memory).

### Note: zero test-authoring bugs, sixteenth consecutive clean Release

All 65 new checks passed on the first build/test run across all four
extended files.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus all four extended suites' own new
totals, all passing. Given `A0` pointing at a valid memory byte and an
extension word supplying bit number `3`, `BSET #3,(A0)` sets bit 3 of
that byte and advances `pc` by exactly 4 - the SAME `pc` advancement
`BSET #3,D0` (R0244's own Dn form) uses, since AI's own addressing
computation needs no extension word of its own.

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
  consulted directly for the two-extension-word ordering; scope
  determined per the Release Optimization Protocol - conservatively
  limited to AI only, since DI/IX/AW/AL will exercise the ordering
  this submode's own degenerate case cannot independently prove)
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

The remaining six Memory `<ea>` submodes for the immediate-bit-number
form. BTST's own PC-relative control addressing. `.W`/`.L` sizes. Odd-
address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. The remaining six Memory `<ea>`
submodes for the immediate-bit-number form are the natural next
candidate - DI/IX/AW/AL specifically should re-derive (not assume) the
two-extension-word ordering this Release's own AI submode could not
independently observe, since AI's own lack of an addressing extension
word made the ordering question moot here. Alongside that: the
byte/word "second wave" for either Shift/Rotate count form,
MULU/MULS/DIVU/DIVS, or the immediate-to-`<ea>` forms
(ANDI/ORI/EORI/CMPI).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0255_CPU_Bit_Manipulation_Immediate_Memory_Ai/
    ├── R0255_CPU_Bit_Manipulation_Immediate_Memory_Ai.md
    ├── specs/
    │   ├── bit_manipulation_immediate_memory_ai_semantics.md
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
