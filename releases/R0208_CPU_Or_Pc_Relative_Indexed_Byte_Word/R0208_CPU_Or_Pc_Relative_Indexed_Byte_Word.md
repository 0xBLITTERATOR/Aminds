# Release R0208
## CPU Or: PC-Relative Indexed, Byte/Word

**Release ID:** R0208
**Status:** FROZEN (2026-08-20 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0208 decodes and executes `OR.B (d8,PC,Xn),Dn` and
`OR.W (d8,PC,Xn),Dn` — PC-relative Indexed's own byte/word wave, its
own only direction, mirroring ADD's own R0084/AND's own R0174
establishment pattern at the identical mechanism. This closes OR's own
PC-relative Indexed mechanism completely — all three sizes, its own
ONLY direction — the NINTH OR addressing-mode mechanism to reach full
completion.

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as R0207. Opmode field's own top nibble
changes: `000`=byte, `001`=word (vs `010`=long, R0207), ea-mode/
sub-mode stay `111`/`011`. `MATCH = 0x803B` (byte, from R0207's own
`0x80BB`, subtracting the `010` opmode's own `0x80` contribution) and
`MATCH = 0x807B` (word, minus `0x40`), cross-checked against ADD's own
identical opmode-substitution step (`AM_CPU_OPCODE_ADD_B_PCIX_DN_MATCH
= 0xD03B`, `AM_CPU_OPCODE_ADD_W_PCIX_DN_MATCH = 0xD07B`) and AND's own
actual `AM_CPU_OPCODE_AND_B_PCIX_DN_MATCH = 0xC03B` /
`AM_CPU_OPCODE_AND_W_PCIX_DN_MATCH = 0xC07B`.

**No new ADR is introduced.**

Base/index formula unchanged from R0207's own `.L` finding:
`(cpu->pc + 2) + Xn(sign-extended per its own W/L bit) +
sign-extend(disp8)`, narrowed to genuine byte/word reads at the
resulting effective address, combined with R0179's own two-sided
partial-width OR idiom. `read_address_register` is NOT called for the
base at any size, but IS still called for the INDEX role, exactly as
R0207's own `.L` finding already established.

Only TWO new rows, not four — the same structural consequence already
established at R0205-R0207's own precedent: since PC-relative Indexed
has no write direction at any size (confirmed at R0207), this
byte/word wave has no write-direction counterpart to also add.

`tests/machine/test_cpu_or.c` is **extended in place** with 37 new
tests, applying R0207's own already-proven overlap-avoidance discipline
proactively: every new test's own target address is deliberately
chosen well clear of the opcode/extension-word region (`0x10`-`0x13`),
using a fixed `0x20` displacement (target `0x32`) for handler-level
tests and a computed per-iteration displacement (target `0x220`) for
the repeated-execution tests.

All 37 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a 16-bit
brief extension word, decode an index register and an 8-bit signed
displacement from it, compute the effective address as `(pc+2) +
index(sign-extended per its own W/L bit) + displacement`, fetch a
byte/word value from that address, OR it with a destination Dn's own
low byte/word — correctly advancing `pc` by 4 at both sizes and
leaving `cpu` completely unmodified on either of the two possible read
failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_B_PCIX_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_OR_W_PCIX_DN_MASK`/`MATCH` — public constants
- `handle_or_b_pcix_dn`, `handle_or_w_pcix_dn` — two new private
  handlers, reusing `am_memory_read16`/`read8` and
  `am_memory_read16`/`read16`, `read_address_register` for the index
  role only (not the base)
- Two new table rows in `k_opcode_table` (now three hundred and
  sixty-one entries)
- Host-Side Automated Validation: 37 new tests / 67 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked)

### Excluded

- `OR.L/B/W Dn,(d8,PC,Xn)` — **permanently out of scope**: real
  MC68000 hardware does not permit PC-relative addressing as a
  destination `<ea>` for any instruction
- Immediate addressing (mode 111/100, the tenth and final mechanism)
- Every other addressing mode for OR (already complete: plain
  indirect, postincrement, predecrement, displacement, indexed,
  absolute short, absolute long, PC-relative displacement, PC-relative
  indexed at `.L`)
- EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction
  family's own addressing-mode support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind (`src/hal/rpi4/`
  untouched)

---

# 5. Dependencies

R0019 (frozen) — the OR.B/W CCR formula. R0179 (frozen, OR) — the
byte/word plain-indirect two-sided partial-width idiom used for one
non-collision test. R0207 (frozen, OR) — the `.L`-size PC-relative
Indexed base/index formula, reused unchanged. R0084 (frozen, ADD) /
R0174 (frozen, AND) — the byte/word wave establishment pattern at the
identical mechanism.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_B_PCIX_DN_MASK`/
  `MATCH` and `AM_CPU_OPCODE_AND_W_PCIX_DN_MASK`/`MATCH`, and
  `src/machine/am_cpu.c`'s own `handle_and_b_pcix_dn`/
  `handle_and_w_pcix_dn` — the byte/word PC-relative Indexed template,
  confirmed by direct inspection this Release
- The cached Musashi opcode-table source (`m68k_in.c`) — the `or
  8/16 er .` catch-all rows

---

# 7. Outputs

- Two new table entries correctly decoding `OR.B (d8,PC,Xn),Dn` and
  `OR.W (d8,PC,Xn),Dn`, including correct `pc+=4` advancement at both
  sizes and misdecode regression against R0207's own `.L` row, each
  other's own new sibling row, R0179's own byte/word plain-indirect
  row, `OR.B/W Dn,Dn` (R0019), and DIVU.W's own opmode-011 shape
- `tests/machine/test_cpu_or.c` extended with 37 new tests / 67 new
  checks (1954 total in this suite)
- *** OR's own PC-Relative Indexed mechanism reaches 100% COMPLETION
  at every size, its own only direction — the NINTH of OR's own ten
  addressing-mode mechanisms to reach that full state. ***

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_B_PCIX_DN / OR_W_PCIX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_or_b_pcix_dn, handle_or_w_pcix_dn, 2 table rows)

tests/machine/
    test_cpu_or.c   (or_b_pcix_opcode()/or_w_pcix_opcode()
                      helpers, 37 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0208 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0208 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (1954 checks, including R0016's/
  R0019's/R0177-R0207's own 1887 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0208 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- narrow reads are confirmed at both sizes;
- full isolation confirms every A register is completely untouched —
  there is no base register at all;
- both independent failure points are confirmed per handler
  (extension-word read, effective-address read);
- misdecode regression against R0207's own `.L` row, each other's own
  new sibling row, R0179's own byte/word plain-indirect row,
  `OR.B/W Dn,Dn` (R0019), and DIVU.W's own opmode-011 shape is
  confirmed.

---

# 10. Observable Result

Given `OR.B (0x20,PC,D0.L),D1` at `pc=0x10` with `D0=0`, `D1=0x00`,
and the byte value `0x0F` stored at address `0x32` (`pc+2+0x20`),
`D1`'s own low byte becomes `0x0F` and `pc` advances by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_or` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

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

As R0001-R0207: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`OR.L/B/W Dn,(d8,PC,Xn)` — permanently out of scope, not merely
deferred. Immediate addressing. Every other addressing mode for OR.
EOR's own `<ea>` support. Every other non-MOVE/non-ADD/non-SUB/
non-CMP/non-AND instruction family's own addressing-mode support. JMP,
JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With PC-relative Indexed now 100%
complete at every size, its own only direction, the natural candidate
is OR's own TENTH and FINAL addressing-mode mechanism, Immediate
(`OR.L #imm,Dn`), mirroring ADD's own R0085/SUB's own R0121/AND's own
R0175 establishment pattern — expected to also permanently have no
write direction, for a different underlying reason than the
PC-relative family (an immediate value has no address to write back to
at all), to be re-verified fresh not assumed. Completing Immediate
would close OR's own entire addressing-mode surface — the SECOND of
the CPU Architecture milestone's own logical-mnemonic phases (after
AND) to reach that state. The choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0208_CPU_Or_Pc_Relative_Indexed_Byte_Word/
    ├── R0208_CPU_Or_Pc_Relative_Indexed_Byte_Word.md   (this document)
    ├── specs/
    │   ├── or_pcix_dn_semantics_bw.md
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
