# Release R0254
## CPU Bit Manipulation: BTST/BCHG/BCLR/BSET Dn,<ea> (remaining data-alterable Memory submodes)

**Release ID:** R0254
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0254 batches the six remaining data-alterable Memory `<ea>` submodes
(Post-Increment, Pre-Decrement, Displacement, Indexed, Absolute Short,
Absolute Long) across all four Bit Manipulation mnemonics — 24
handlers in one Release. This is the fifteenth Release executed under
the CPU Architecture Release Optimization Protocol, and applies its
own "batch aggressively once a pattern is proven" guidance directly:
R0253's own Address Register Indirect submode already proved the
"combine Bit Manipulation's own register-bit-number source with
ADDQ's own Memory `<ea>` read-modify-write idiom" pattern with zero
test-authoring bugs, so the remaining six submodes are opened together
rather than one at a time — matching R0240's own aggressive ADDQ/SUBQ
`<ea>` batching precedent.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: 24 more table rows.
Reuses ADDQ.B's/SUBQ.B's own already-frozen R0230-R0240 mode-field
values and MASK shapes verbatim (the mode field lives at the same bit
position, 5-3, in both instruction families): `PI = 011`, `PD = 100`,
`DI = 101`, `IX = 110`, `AW = 111` with `rrr = 000` (`MASK = 0xF1FF`,
no register field wildcarded), `AL = 111` with `rrr = 001` (`MASK =
0xF1FF`). `MATCH` for each submode/mnemonic pair is that mnemonic's
own Dn-form MATCH with the mode field's own bit pattern ORed in,
exactly as R0253's own AI submode derived `0x0010`. Cross-checked
against a well-known real-hardware opcode value: `BTST D1,(A0)+ =
(0x0100 | 0x0018 | (1 << 9)) = 0x0318`.

Only two facts needed ANY re-derivation beyond R0253's own
establishment, and both were already fully proven there - the
addressing computation itself (base address, displacement,
extension-word layout, index scaling, absolute address width) and the
"read destination, compute, write destination, commit only after both
succeed" idiom are copied VERBATIM from ADDQ.B's own R0230-R0240
handlers for the corresponding submode, substituting the
bit-test-and-modify computation for the arithmetic one. Bit number
remains modulo 8 (R0253's own finding, unchanged - the destination is
still always a single byte for every submode). Z continues to be set
from the tested bit's own PRE-modification value; N/V/C unaffected.

PC-relative control addressing (`(d16,PC)`, `(d8,PC,Xn)`) is
explicitly EXCLUDED from this batch, matching ADDQ's/SUBQ's own
scope - those modes are read-only and cannot serve as a
BCHG/BCLR/BSET destination at all (only BTST could theoretically use
them, since it never writes back), and are deliberately left for a
future Release's own dedicated Gate 0 rather than assumed safe to
batch here without independent verification.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all 24 of this Release's
own new opcode values. Found ZERO existing constants or handlers in
this range.

No new files - `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/
`test_cpu_bclr.c`/`test_cpu_bset.c` are EXTENDED IN PLACE again,
matching R0253's own extension convention.

---

# 3. Engineering Goal

Extend the opcode dispatch table with 24 handlers (6 submodes × 4
mnemonics) that test/modify a single bit (number = source Dn's own
value modulo 8) in a byte located via each of the six remaining
data-alterable Memory `<ea>` addressing modes, reusing ADDQ's/SUBQ's
own proven addressing-mode computations and read/write sequencing
verbatim.

---

# 4. Scope

### Included

- 24 new `AM_CPU_OPCODE_{BTST,BCHG,BCLR,BSET}_{PI,PD,DI,IX,AW,AL}_
  MASK`/`MATCH` constant pairs
- 24 new private handlers
- 24 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/
  `test_cpu_bclr.c`/`test_cpu_bset.c` extended in place - no new
  executables
- Host-Side Automated Validation: 116 new checks across 48 new tests
  (29 checks/12 tests per mnemonic)

### Excluded

- PC-relative control addressing (`(d16,PC)`, `(d8,PC,Xn)`) - deferred;
  cannot serve as a BCHG/BCLR/BSET destination at all
- The immediate-bit-number form's own Memory `<ea>` destinations
  (`BTST #<data>,<ea>` etc., any submode) - deferred; this Release
  covers only the register-bit-number source
- `.W`/`.L` sizes - the destination is always a single BYTE for every
  Memory form, by definition of the MC68000's own Bit Manipulation
  instruction set
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0253 (frozen) - the Memory `<ea>` destination form's own table shape,
modulo-8 bit-number formula, and Z-from-pre-modification-value
convention, reused unchanged. R0230-R0240 (frozen) - ADDQ.B's own
addressing-mode computations and read/write sequencing for each of
the six submodes, reused verbatim.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0253's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- ADDQ.B's own already-frozen R0230-R0240 handlers, consulted directly
  for each submode's own addressing computation
- Francesco's own CPU Architecture Release Optimization Protocol
  (2026-08-21), consulted directly to determine this Release's own
  scope

---

# 7. Outputs

- 24 new table entries correctly decoding `BTST`/`BCHG`/`BCLR`/
  `BSET Dn,<ea>` for all six remaining data-alterable submodes
- `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/
  `test_cpu_bclr.c`/`test_cpu_bset.c` — each extended, 29 new checks
  across 12 new tests
- All other pre-R0254 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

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

CMakeLists.txt   (verify target echo-string wording only - no new executables)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0254 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0254 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every new check across all four extended suites (116/116) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0254 test file OTHER than the four
  Bit Manipulation files shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per submode per mnemonic confirms the addressing
  computation is correct (Post-Increment/Pre-Decrement update the
  address register only AFTER a successful read; Displacement/Indexed
  compute the correct effective address from their own extension
  word; Absolute Short/Long read the correct address width);
- a dedicated test per submode per mnemonic confirms the new failure
  path (Post-Increment/Pre-Decrement: destination read failure leaves
  the address register uncommitted; Displacement/Indexed/Absolute
  Short/Long: extension-word or address-word read failure leaves the
  cpu completely unchanged).

### Note: zero test-authoring bugs, fifteenth consecutive clean Release

All 116 new checks passed on the first build/test run across all four
extended files.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus all four extended suites' own new
totals, all passing. Given `A0 = 0x300` and a memory byte at `0x310`
holding `0x00`, `BCHG D1,(16,A0)` (with `D1 = 2`, a displacement of
`16` in the extension word) complements bit 2 of the byte at `0x310`
(`A0 + 16`), leaving it at `0x04` - the SAME addressing computation
ADDQ.B's own R0233 Displacement handler established, now driving a
bit-test-and-modify operation instead of an arithmetic one.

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
  before any code was written; found zero collisions; ADDQ.B's own
  R0230-R0240 handlers consulted directly for each submode's own
  addressing computation; scope determined per the Release
  Optimization Protocol - batching all six remaining submodes given
  R0253's own proof that the pattern is safe to reuse)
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

PC-relative control addressing. The immediate-bit-number form's own
Memory `<ea>` destinations. `.W`/`.L` sizes (not applicable to Bit
Manipulation's own Memory form). Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. With this Release's own freeze,
Bit Manipulation's own register-bit-number source now supports EVERY
data-alterable destination mode (Dn plus all seven Memory `<ea>`
submodes). Candidates: the immediate-bit-number form's own Memory
`<ea>` destinations (mirroring this Release's own batch, now that both
the AI-first-then-batch-the-rest pattern AND the modulo-8 formula are
proven), the byte/word "second wave" for either Shift/Rotate count
form, MULU/MULS/DIVU/DIVS, or the immediate-to-`<ea>` forms
(ANDI/ORI/EORI/CMPI).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0254_CPU_Bit_Manipulation_Memory_Ea/
    ├── R0254_CPU_Bit_Manipulation_Memory_Ea.md
    ├── specs/
    │   ├── bit_manipulation_memory_ea_semantics.md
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
