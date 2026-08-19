# Release R0173
## CPU And: PC-Relative Indexed

**Release ID:** R0173
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0173 decodes and executes `AND.L (d8,PC,Xn),Dn` — the NINTH AND
addressing-mode mechanism, Program Counter Indirect with Index (8-Bit
Displacement), MC68000 mode 111 with register-field sub-selector
`011`. Mirrors MOVE's own R0055/ADD's own R0083 establishment pattern.
Established first (and, per real MC68000 hardware, ONLY — see below)
at `.L` size, read direction.

Combines R0160's own Indexed index-decode machinery unchanged with
R0172's own program-counter-as-base machinery (`cpu->pc + 2`
substituted for `read_address_register(cpu, reg_an)` as the base term
only — the index term still reads a real register).

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
`MATCH = 0xC0BB`, derived by continuing the sub-mode-increments-by-1
arithmetic already confirmed at the MOVE, ADD, and AND mnemonic
boundaries, cross-checked against the cached Musashi opcode-table
source's own `and 32 er .` catch-all row (lowercase `x` confirms
PC-relative indexed as a legal source class).

**No new ADR is introduced** — the thirtieth consecutive Release in
AND's own fresh sub-streak (50th overall since R0123's own ADR-0008).
Full reasoning in `docs/README.md`.

The base value — `cpu->pc + 2`, IDENTICAL to R0172's own PC-relative
Displacement base — is reused directly from R0172's own finding
(itself reused from MOVE's own R0055/ADD's own R0083), since this is a
property of PC-relative addressing in general, not specific to
Displacement vs. Indexed. The index decode (brief extension word: bit
15 = index type Dn/An, bits 14-12 = index register, bit 11 = index
size word/long, bits 7-0 = 8-bit signed displacement) is reused
directly from R0160's own Indexed formula, confirmed at MOVE's own
R0055/ADD's own R0083 to be decoded identically regardless of what the
base itself is. This is the first AND mechanism to combine "no
register base" with "a real register index" in one handler.

Also confirmed during Gate 0, and documented explicitly rather than
silently deferred: this mechanism has NO write direction on real
MC68000 hardware, re-verified fresh (not assumed) via direct inspection
of ADD's own R0083 finding and Musashi's own opcode table — no
`and ... pcix x`-shaped destination row exists anywhere. This mechanism
shares R0172's own just-confirmed finding, re-verified independently
rather than assumed to transfer merely because PC-relative Displacement
already confirmed it for AND.

`tests/machine/test_cpu_and.c` is **extended in place**, with 24 new
tests, including AND's own first EIGHT-sibling non-collision proof
(against R0144/R0156/R0160/R0164/R0168/R0016's own already-frozen rows,
R0172's own sibling PC-relative Displacement row, plus MULU.W's own
opmode-011 shape).

One test-authoring bug was caught and fixed during Gate 4 (see Section
9's own note) — the same class of bug ADD's own R0083 caught at the
identical mechanism, independently re-discovered here rather than
avoided by that prior knowledge, since a fresh mistake in a
newly-written test is not automatically prevented by a lesson recorded
for a different mnemonic's own test file.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 16-bit
brief extension word, decodes an index register (type/number/size) and
an 8-bit signed displacement from it, computes the effective address as
`(pc+2) + index(sign-extended per its own W/L bit) + displacement`,
fetches a long value from that address, ANDs it with a destination Dn —
correctly advancing `pc` by 4 and leaving `cpu` completely unmodified
on either of the two possible read failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_L_PCIX_DN_MASK`/`MATCH` — public constants
- `handle_and_l_pcix_dn` — one new private handler, reusing
  `am_memory_read16`/`read32` unchanged, `read_address_register` for
  the index role only (not the base)
- One new table row in `k_opcode_table` (now three hundred and eight
  entries)
- Host-Side Automated Validation: 24 new tests / 43 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked), including
  an eight-sibling non-collision proof

### Excluded

- `AND.L Dn,(d8,PC,Xn)` — **permanently out of scope**: real MC68000
  hardware does not permit PC-relative addressing as a destination
  `<ea>` for any instruction
- `AND.B/W (d8,PC,Xn),Dn` (the byte/word read waves)
- Immediate addressing (mode 111/100, the tenth and final mechanism)
- Every other addressing mode for AND (already complete: plain
  indirect, postincrement, predecrement, displacement, indexed,
  absolute short, absolute long, PC-relative displacement)
- OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB/non-CMP instruction family's
  own addressing-mode support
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

R0016 (frozen) — the AND.L CCR formula. R0160 (frozen, AND) — the
Indexed index-decode machinery, reused directly. R0172 (frozen, AND) —
the PC-relative base formula (`pc+2`) and the "no write direction
exists" finding, both reused directly. R0055 (frozen, MOVE) / R0083
(frozen, ADD) — the establishment pattern for combining the two.
R0144/R0156/R0164/R0168 (frozen, AND) — four further sibling rows this
Release's own non-collision tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — Program Counter
  Indirect with Index (8-Bit Displacement) addressing mode
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_L_PCIX_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_l_pcix_dn` — the
  PC-relative Indexed template, confirmed by direct inspection this
  Release
- The cached Musashi opcode-table source (`m68k_in.c`) — the legend
  defining `x` as PC-relative indexed, and the absence of any
  `pcix`-destination AND row

---

# 7. Outputs

- One new table entry correctly decoding `AND.L (d8,PC,Xn),Dn`,
  including correct three-term-sum effective-address computation,
  correct `pc+=4` advancement, and an eight-sibling non-collision proof
- `tests/machine/test_cpu_and.c` extended with 24 new tests / 43 new
  checks (1820 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- Explicit re-confirmation that this mechanism has no write direction,
  by real hardware construction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_L_PCIX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_and_l_pcix_dn, 1 table row)

tests/machine/
    test_cpu_and.c   (and_l_pcix_opcode() helper, 24 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0173 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0173 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (1820 checks, including R0016's/
  R0019's/R0144-R0172's own 1777 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0173 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- basic computation, address-register-as-index, and sign-extension of
  a word-sized index are all explicitly confirmed;
- full isolation confirms every A register is completely untouched —
  there is no base register at all;
- A7-as-index is confirmed in both user and supervisor mode;
- both independent failure points are confirmed (extension-word read,
  effective-address read), each leaving `cpu` completely unmodified;
- R0144's own already-frozen `AND.L (An),Dn`, R0156's own already-frozen
  `AND.L (d16,An),Dn`, R0160's own already-frozen `AND.L
  (d8,An,Xn),Dn`, R0164's own already-frozen `AND.L (xxx).W,Dn`,
  R0168's own already-frozen `AND.L (xxx).L,Dn`, R0172's own
  already-frozen `AND.L (d16,PC),Dn`, `AND.L Dn,Dn` (R0016), and
  MULU.W's own opmode-011 shape are ALL confirmed to still decode to
  their own real effects, unaffected by this Release's own new row.

**Errors and fixes (Gate 4):** two failing checks were caught on the
first `verify` run — `test_and_l_pcix_dn_targets_correct_registers_only`
wrote a 32-bit destination value at address `0x12` (the same address
the extension word itself occupies at `0x12`-`0x13`), so the 32-bit
write silently corrupted the extension word before it was ever read.
Fixed by giving the extension word a nonzero 8-bit displacement (`4`)
and moving the destination write to the resulting effective address
(`0x16`), clear of the extension-word region — the same class of
mistake ADD's own R0083 caught (target address overlapping the
opcode/extension-word region), independently re-discovered here since
a lesson recorded for one mnemonic's own test file does not
automatically prevent a fresh instance of the same mistake in a
different mnemonic's own test file. WORTH REMEMBERING (re-confirmed):
whenever a PC-relative-Indexed test's own effective address is
supposed to differ from `pc+2`, the index/displacement combination must
actually resolve away from the extension word's own placement, not
just "any" address.

---

# 10. Observable Result

Given `AND.L (4,PC,D2.L),D1` at `pc=0x10` with `D2=8`, `D1=0xFF00FF00`,
and the long value `0xFFFF0000` stored at address `0x1E`
(`pc+2+D2+4`), `D1` becomes `0xFF000000` and `pc` advances by exactly
4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_and` (see Section 9)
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

As R0001-R0172: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`AND.L Dn,(d8,PC,Xn)` — permanently out of scope, not merely deferred
(real MC68000 hardware forbids PC-relative destinations). `AND.B/W
(d8,PC,Xn),Dn` (byte/word waves). Immediate addressing. Every other
addressing mode for AND. OR/EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB/non-CMP instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `AND.B/W
(d8,PC,Xn),Dn` (the byte/word read wave, mirroring ADD's own R0084
establishment pattern at the identical mechanism); or beginning
Immediate addressing (mode 111/100, the tenth and final mechanism,
likely the simplest remaining, since the source bytes ARE the
extension word(s) themselves — expected to also permanently have no
write direction, for a different reason than the PC-relative family,
to be re-verified not assumed). The choice is made by that Release's
own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0173_CPU_And_Pc_Relative_Indexed/
    ├── R0173_CPU_And_Pc_Relative_Indexed.md   (this document)
    ├── specs/
    │   ├── and_pcix_dn_semantics.md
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
