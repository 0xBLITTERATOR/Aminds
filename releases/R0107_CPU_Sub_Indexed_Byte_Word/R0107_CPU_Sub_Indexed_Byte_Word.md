# Release R0107
## CPU Sub: Indexed Byte/Word

**Release ID:** R0107
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0107 decodes and executes `SUB.B (d8,An,Xn),Dn` and
`SUB.W (d8,An,Xn),Dn` — Indexed's own byte/word second wave for the
READ direction, mirroring R0089's/R0092's/R0097's/R0101's own
analogous byte/word waves for the prior mechanisms, and ADD's own
R0074 establishment pattern for Indexed specifically (though ADD
bundled both directions into one release; SUB's own established
convention — consistently applied at every prior mechanism,
R0087-R0102 — splits byte/word into a separate read-direction and
write-direction release, and this Release follows SUB's own
precedent, not ADD's).

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as every SUB row so far. Opmode field's own
top nibble changes: `000`=byte, `001`=word (vs `010`=long, R0105),
ea-mode stays `110` (indexed). `MATCH = 0x9030` (byte, from R0089's
own `0x9010`) and `MATCH = 0x9070` (word, from R0089's own `0x9050`),
via the established `+0x20` ea-mode step R0105 already used deriving
`0x90B0` from `0x9090`.

**No new ADR is introduced** — the 106th consecutive Release reaching
this determination.

This Release combines R0105's own Indexed address-computation
machinery (brief extension-word fetch, three-term effective-address
sum) with R0089's own narrow-read finding (genuine `m68ki_read_8`/
`_16` at the effective address, not a wider read masked down) — a
data-flow-level composition of two already-proven mechanisms.

`tests/machine/test_cpu_sub.c` is **extended in place** with 48 new
tests (24 per size), combining R0101's own byte/word CCR-completeness
template with R0105's own Indexed-specific structural tests
(address-register-as-index, base and index left unchanged, A7
aliasing for both roles independently).

All 48 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte and word
sizes, read direction) that each fetch a 16-bit brief extension word,
compute the effective address as base + index + displacement, read a
narrow value from that address, and subtract it from a destination
Dn's own low byte/word.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_IX_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_SUB_W_IX_DN_MASK`/`MATCH` — public constants
- `handle_sub_b_ix_dn`, `handle_sub_w_ix_dn` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and eleven
  entries)
- Host-Side Automated Validation: 48 new tests / 94 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.B/W Dn,(d8,An,Xn)` (the byte/word write-direction wave, closing
  SUB's own Indexed mechanism entirely)
- Every other SUB addressing-mode mechanism beyond Indexed (Absolute
  Short, Absolute Long, PC-relative Displacement, PC-relative Indexed,
  Immediate)
- Scale factors beyond `*1` — the plain MC68000 has none (bits 10-8 of
  the extension word are always zero); this is a 68020+ feature,
  explicitly out of scope for this project's own MC68000 target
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

R0089 (frozen) — SUB's own byte/word narrow-read finding and CCR
formula. R0105 (frozen) — SUB's own Indexed address-computation
machinery, reused unchanged. R0101 (frozen) — SUB's own byte/word
Displacement-read test template, adapted here for Indexed.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 8/16 er .` catch-all rows' own allowed-ea legend (`X` confirms
  `(d8,An,Xn)` as a legal source class at these sizes too)

---

# 7. Outputs

- Two new table entries correctly decoding `SUB.B (d8,An,Xn),Dn` and
  `SUB.W (d8,An,Xn),Dn`, including correct `pc+=4` advancement, the
  three-term effective-address sum, genuine narrow reads, and a
  non-collision proof against SUB.L (d8,An,Xn),Dn (R0105) and SUB.B/W
  (An),Dn (R0089)
- `tests/machine/test_cpu_sub.c` extended with 48 new tests / 94 new
  checks (1343 total in this suite)
- SUB's own Indexed mechanism now complete at all three sizes for the
  READ direction; write direction's own byte/word wave remains

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B_IX_DN/SUB_W_IX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_ix_dn, handle_sub_w_ix_dn, 2 table rows)

tests/machine/
    test_cpu_sub.c   (sub_b_ix_opcode()/sub_w_ix_opcode() helpers,
                       48 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0107 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0107 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1343 checks, including R0011's/
  R0014's/R0087's-R0102's/R0105's-R0106's own 1249 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0107 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- an address register is confirmed usable as the index at both sizes;
- both the base and index address registers are confirmed left
  completely unchanged at both sizes;
- a negative 8-bit displacement is confirmed to sign-extend correctly
  at both sizes;
- narrow reads are confirmed genuine (destination's own upper bits
  preserved) at both sizes;
- both fallible reads (extension word, effective address) are
  confirmed independently at both sizes;
- full A7/usp/ssp aliasing is confirmed for BOTH the base role and the
  index role, in both privilege modes, at both sizes;
- a four-quadrant V/C (borrow/overflow) boundary matrix is confirmed
  at both sizes, plus the dedicated ordinary-borrow CCR test SUB's own
  byte/word template requires;
- non-collision is confirmed against SUB.L (d8,An,Xn),Dn (R0105, the
  same ea-mode at a different opmode) and SUB.B/W (An),Dn (R0089, the
  same opmode at a different ea-mode).

---

# 10. Observable Result

Given `SUB.B (4,A0,D1.L),D2` at `pc=0x10` with `A0=0x100`, `D1=8`,
`D2=30`, and Memory[0x10C]=20, `D2`'s own low byte becomes `10`,
`A0`/`D1` stay unchanged, and `pc` advances by exactly 4.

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
  Target Not Applicable to this Release)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0106: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.B/W Dn,(d8,An,Xn)` (the byte/word write-direction wave). Scale
factors (68020+ feature, not applicable to the plain MC68000). Every
other SUB addressing-mode mechanism beyond Indexed. CMP/AND/OR/EOR's
own `<ea>` support. Every other non-MOVE/non-ADD instruction family's
own addressing-mode support. JMP, JSR. No odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`/
`am_memory.*`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `SUB.B/W
Dn,(d8,An,Xn)` (Indexed's own byte/word write-direction wave,
combining R0106's own read-modify-write shape with this Release's own
narrow-read/write finding), closing SUB's own Indexed mechanism
entirely at all three sizes, both directions — the FIFTH of SUB's own
ten mechanisms to reach full completion. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0107_CPU_Sub_Indexed_Byte_Word/
    ├── R0107_CPU_Sub_Indexed_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_ix_dn_semantics_bw.md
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
