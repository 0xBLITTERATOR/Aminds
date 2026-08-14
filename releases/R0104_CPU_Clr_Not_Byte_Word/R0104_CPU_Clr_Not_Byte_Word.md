# Release R0104
## CPU CLR/NOT Byte/Word

**Release ID:** R0104
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0104 decodes and executes `CLR.B Dn`, `CLR.W Dn`, `NOT.B Dn`, and
`NOT.W Dn` — R0006's own byte/word second wave for CLR/NOT,
register-direct only. This is the second and final of the two items
APPROVED, for opportunistic non-blocking scheduling, by the
2026-08-14 independent architectural review (see `docs/README.md`).

---

# 2. Architectural Rationale

R0006 established `CLR.L Dn`/`NOT.L Dn`/`SWAP Dn` with the tightest
possible dispatch wildcard (`MASK = 0xFFF8`, only the 3-bit register
field open), deliberately scoping CLR/NOT to `.L` only at the time.
This Release completes that size coverage the same way MOVE's own
R0009 and ADD's own R0013 completed theirs: same MASK, MATCH derived
from the size field (bits 7-6 in CLR/NOT's own encoding, `0100 0010 SS
mmmrrr` / `0100 0110 SS mmmrrr`) — `00`=byte, `01`=word, `10`=long
(already established).

**No new ADR is introduced.** The architecture review reclassified
this item from its own original "architectural debt" framing:
completing an already-`.L`-established mnemonic's own byte/word
coverage using an already-proven idiom is ordinary ISA breadth, not a
new architectural pattern.

CLR's own result is a fixed literal zero at every width — no
width-specific sign-extension logic is needed, unlike every other
byte/word wave in this project's own history. NOT's own byte/word
forms need genuine narrow bitwise complement plus sign-extension for
N, mirroring ADD.B/W Dn,Dn's own established idiom exactly.

Two pre-existing R0006 regression tests asserted CLR.W/CLR.B/NOT.W/
NOT.B were rejected as not-yet-implemented — genuinely obsolete now.
Updated in place, not deleted, to confirm correct decoding instead.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers (`CLR.B`, `CLR.W`,
`NOT.B`, `NOT.W`, all register-direct) that operate on a destination
data register's own low byte/word only, preserving its upper bits.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CLR_B_MASK`/`MATCH`, `AM_CPU_OPCODE_CLR_W_MASK`/`MATCH`,
  `AM_CPU_OPCODE_NOT_B_MASK`/`MATCH`, `AM_CPU_OPCODE_NOT_W_MASK`/`MATCH`
  — public constants
- `handle_clr_b`, `handle_clr_w`, `handle_not_b`, `handle_not_w` — four
  new private handlers
- Four new table rows in `k_opcode_table` (now two hundred and seven
  entries)
- Host-Side Automated Validation: `tests/machine/test_cpu_clr.c`
  extended with 7 new tests (mirroring the `.L` form's own 11-test
  structure, minus the two Immediate-fetch-shaped Postincrement-only X
  tests which don't apply here) split across CLR.B/CLR.W;
  `tests/machine/test_cpu_not.c` extended with correspondingly more
  tests including complement-correctness and sign-extension coverage,
  for a combined 86 new checks
- Two pre-existing R0006 regression tests updated in place to reflect
  that CLR.W/CLR.B/NOT.W/NOT.B are now implemented

### Excluded

- Memory-destination forms of CLR/NOT (`<ea>` beyond register-direct)
  — remain out of scope until CLR/NOT gain their own addressing-mode
  phase, mirroring the mnemonic-by-mnemonic progression this milestone
  follows for MOVE/ADD/SUB
- Every SUB addressing-mode mechanism (Indexed, Absolute Short,
  Absolute Long, PC-relative Displacement, PC-relative Indexed,
  Immediate) — unrelated, resumes with R0105
- CMP/AND/OR/EOR's own `<ea>` support
- The architecture-review-proposed EA abstraction, PC/transient-state
  restructuring, and `set_nz_flags` size parameterization — all three
  remain deferred with named triggers
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0006 (frozen) — the `.L` forms' own encoding, dispatch shape, and CCR
formula, reused unchanged. R0009 (frozen, MOVE) and R0013 (frozen,
ADD) — the two-sided partial-width byte/word idiom, reused unchanged.
The 2026-08-14 architecture review, which approved this item.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- The Motorola CLR/NOT opcode map (`0100 0010 SS mmmrrr` /
  `0100 0110 SS mmmrrr`), cross-checked against the already-established
  `.L` MATCH values (`0x4280`/`0x4680`) and the `+0x40`-per-step
  arithmetic already proven at every prior byte/word wave

---

# 7. Outputs

- Four new table entries correctly decoding `CLR.B Dn`, `CLR.W Dn`,
  `NOT.B Dn`, `NOT.W Dn`, including correct `pc+=2` advancement and a
  non-collision proof against each other and the `.L` forms
- `test_cpu_clr.c` and `test_cpu_not.c` extended, plus two updated
  legacy regression tests; 86 new checks total (7102 across all twenty
  suites, up from 7016)

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CLR_B/CLR_W/NOT_B/NOT_W opcode constants)

src/machine/
    am_cpu.c      (add handle_clr_b/w, handle_not_b/w, 4 table rows)

tests/machine/
    test_cpu_clr.c   (extended: clr_b/w_opcode() helpers, 7 new tests,
                       1 legacy test updated)
    test_cpu_not.c   (extended: not_b/w_opcode() helpers, 9 new tests,
                       1 legacy test updated)

CMakeLists.txt    (release counters, scope comment)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
every other test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0104 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check passes, with `test_cpu_clr` and `test_cpu_not` growing
  by 42 and 44 checks respectively (86 total), reaching 7102 across
  all twenty suites;
- `git diff --stat` on every other test file shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- CLR's own N/Z-always-fixed behavior is confirmed at both new sizes;
- NOT's own genuine narrow complement and sign-extension are confirmed
  at both new sizes, including boundary cases;
- upper-bits preservation is confirmed for both mnemonics at both
  sizes;
- V/C unconditionally cleared and system-byte-unaffected are confirmed
  at both new sizes for both mnemonics;
- non-collision is confirmed between each new row and every other
  CLR/NOT row (different size field);
- both updated legacy regression tests correctly reflect the new
  decoded behavior rather than the old rejection.

---

# 10. Observable Result

Given `CLR.B D4` with `D4=0x12345678`, `D4` becomes `0x12345600`.
Given `NOT.W D4` with `D4=0x12340000`, `D4` becomes `0x1234FFFF`. Both
advance `pc` by exactly 2.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_clr`, `test_cpu_not`
  (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0103: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Memory-destination forms of CLR/NOT. Every SUB addressing-mode
mechanism. CMP/AND/OR/EOR's own `<ea>` support. The architecture-
review-proposed EA abstraction, PC/transient-state restructuring, and
`set_nz_flags` size parameterization (all deferred with named
triggers). Any change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. Both APPROVED opportunistic
architecture-review items are now DONE (R0103, R0104). The natural
candidate is `SUB.L (d8,An,Xn),Dn` (Indexed, the FIFTH of SUB's own
ten addressing-mode mechanisms, mirroring ADD's own R0072
establishment pattern), resuming the SUB `<ea>` sequence. The choice
is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0104_CPU_Clr_Not_Byte_Word/
    ├── R0104_CPU_Clr_Not_Byte_Word.md   (this document)
    ├── specs/
    │   ├── clr_not_semantics_bw.md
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
