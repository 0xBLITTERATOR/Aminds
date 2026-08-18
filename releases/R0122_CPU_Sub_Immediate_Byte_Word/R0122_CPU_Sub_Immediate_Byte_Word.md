# Release R0122
## CPU Sub: Immediate Byte/Word

**Release ID:** R0122
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0122 decodes and executes `SUB.B/W #imm,Dn` — Immediate's own
byte/word wave for the read direction, the ONLY remaining wave for
this mechanism, since it has no write direction to wave either (an
immediate value has no address at all to write back to, independently
re-confirmed for SUB at R0121). Mirrors ADD's own R0086 establishment
pattern at this same mechanism.

**WITH THIS RELEASE, SUB'S OWN ADDRESSING-MODE SURFACE IS 100%
COMPLETE — ALL TEN MECHANISMS, EVERY SIZE, EVERY DIRECTION THAT EXISTS
ON REAL HARDWARE.** This is the THIRD multi-mnemonic `<ea>` surface to
close entirely in this milestone's history, after MOVE's own
(R0025-R0058) and ADD's own (R0059-R0086).

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as R0121 — only the opmode field's own top
nibble changes: `000`=byte, `001`=word (vs `010`=long, R0121),
ea-mode/sub-mode stay `111`/`100`. `MATCH = 0x903C` (byte, from
R0121's own `0x90BC`, subtracting the `010` opmode's own `0x80`
contribution); `MATCH = 0x907C` (word, subtracting the `001` opmode's
own `0x40` contribution). Verified via direct bit construction,
cross-checked against ADD's own identical opmode-substitution step at
this same mechanism (`AM_CPU_OPCODE_ADD_B_IMM_DN_MATCH = 0xD03C`,
`AM_CPU_OPCODE_ADD_W_IMM_DN_MATCH = 0xD07C`) and the cached Musashi
opcode-table source (the general `sub 8/16 er .` catch-all rows,
allowed-ea legend includes uppercase `I` for immediate at both sizes
too — independently re-checked, not assumed from the `.L`-size R0121
finding).

**No new ADR is introduced** — the 121st consecutive Release reaching
this determination.

**THE KEY BYTE-SIZE QUIRK**, reused directly from ADD's own R0086/
MOVE's own R0058 finding: the byte-size extension word is STILL read
as a FULL 16-bit `am_memory_read16` and then masked to the low 8
bits — never a direct `am_memory_read8` — since real MC68000 hardware
always fetches extension words at 16-bit width, even when only the low
byte is semantically real data. `pc += 4` for BOTH byte and word (a
genuinely different advancement than `.L`'s own `pc += 6`, since only
ONE 16-bit extension word follows the opcode at either narrow size).
ONE fallible Memory operation only at each size (the immediate read
itself) — no "effective address read failure" category exists for
this mechanism, reused unchanged from R0121's own finding. A7 aliasing
does not arise at all — no register operand of any role whatsoever,
not even an index.

**RELEASE GRANULARITY**: unlike every prior SUB mechanism with a write
direction, this mechanism has no write direction to split against —
byte and word are bundled into ONE Release, mirroring ADD's own R0086
(the identical situation at the identical mechanism) and SUB's own
R0118/R0120 precedent (the identical situation at SUB's own sibling
PC-relative mechanisms).

`tests/machine/test_cpu_sub.c` is **extended in place** with 26 new
tests (13 per size), adapting ADD's own R0086 test template for SUB's
own subtraction semantics and non-commutative operand order. **Zero
test-authoring bugs — all 26 new tests passed on the first full
build/test run.**

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte, word — the
mechanism's own only direction at either size) that each read a single
16-bit extension word at `pc+2` as the immediate value itself (masked
to the low byte for the byte form), and subtract it from a destination
Dn's own low byte/word, preserving the untouched upper bits.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_IMM_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUB_W_IMM_DN_MASK`/`MATCH` — public constants
- `handle_sub_b_imm_dn`, `handle_sub_w_imm_dn` — two new private
  handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  thirty-four entries)
- Host-Side Automated Validation: 26 new tests / 49 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist on real hardware for this
  mechanism)
- CMP/AND/OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD instruction family's own addressing-
  mode support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0014 (frozen) — SUB's own byte/word CCR formula. R0121 (frozen) —
SUB's own Immediate mechanism at `.L` size and the independently
re-confirmed "no write direction" finding. ADD's own R0086 (frozen,
itself reusing MOVE's own R0058) — the byte-size full-16-bit-read
quirk and the identical byte/word opmode-substitution step at this
same mechanism.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 8/16 er .` catch-all rows, allowed-ea legend confirming
  immediate as a legal source at both narrow sizes

---

# 7. Outputs

- Two new table entries correctly decoding `SUB.B #imm,Dn` and
  `SUB.W #imm,Dn`, including correct `pc+=4` advancement at either
  size, the byte-size full-16-bit-extension-word-read-then-mask quirk,
  destination-upper-bits preservation, and a non-collision proof
  against SUB.L #imm,Dn (R0121), SUB.B/W (An),Dn (R0089), and SUB.B
  vs SUB.W's own cross-size non-collision
- `tests/machine/test_cpu_sub.c` extended with 26 new tests / 49 new
  checks (2128 total in this suite)
- **SUB's own addressing-mode surface reaches 100% completion — ALL
  TEN mechanisms, every size, every direction that exists on real
  hardware — the THIRD such multi-mnemonic `<ea>` surface to close
  entirely in this milestone's history**

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B/W_IMM_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_imm_dn, handle_sub_w_imm_dn,
                    2 table rows)

tests/machine/
    test_cpu_sub.c   (sub_b_imm_opcode()/sub_w_imm_opcode() helpers,
                       26 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0122 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0122 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (2128 checks, including R0011's/
  R0014's/R0087's-R0121's own 2079 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0122 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the byte-size full-16-bit-extension-word-read-then-mask quirk is
  confirmed;
- destination-upper-bits preservation is confirmed at both sizes;
- full isolation confirms every A register/usp/ssp is completely
  untouched — no register operand of any role whatsoever;
- the SINGLE fallible read (the immediate value itself) is tested at
  each size — no "effective address read failure" category applies;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed at both sizes;
- non-collision is confirmed against SUB.L #imm,Dn (R0121), SUB.B/W
  (An),Dn (R0089), SUB.B #imm,Dn vs SUB.W #imm,Dn's own cross-size
  non-collision, and determinism/reproducibility both hold;
- **SUB's own addressing-mode surface is confirmed 100% complete — all
  ten mechanisms, every size, every direction that exists on real
  hardware.**

---

# 10. Observable Result

Given `SUB.B #8,D1` at `pc=0x10` with `D1=20`, `D1`'s own low byte
becomes `12` (upper 24 bits unchanged), and `pc` advances by exactly
4. Identically for `SUB.W` at word width.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_sub` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release; zero test-authoring bugs)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0121: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for this mechanism). CMP/AND/
OR/EOR's own `<ea>` support. Every other non-MOVE/non-ADD instruction
family's own addressing-mode support. JMP, JSR. No odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`. No interrupts, DMA, bus arbitration, or
cycle timing. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With SUB's own addressing-mode
surface now 100% complete, the natural candidate is the next mnemonic
in this phase — CMP, AND, OR, or EOR — chosen fresh by that
transition's own Gate 0, with CMP's own write-direction absence
confirmed via Musashi's own table BEFORE any CMP `<ea>` code is
written (since it changes that mnemonic's entire addressing-mode
matrix shape from the start). This transition point is also the
recommended moment to revisit the deferred EA abstraction (see
`CPU_MILESTONE_STATE.md`'s own Known Architectural Gaps Registry). The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0122_CPU_Sub_Immediate_Byte_Word/
    ├── R0122_CPU_Sub_Immediate_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_imm_dn_semantics_bw.md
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
