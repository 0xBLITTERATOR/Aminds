# Release R0207
## CPU Or: PC-Relative Indexed

**Release ID:** R0207
**Status:** FROZEN (2026-08-20 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0207 decodes and executes `OR.L (d8,PC,Xn),Dn` — the NINTH OR
addressing-mode mechanism, Program Counter Indirect with Index (8-Bit
Displacement), MC68000 mode 111 with register-field sub-selector
`011`. Mirrors MOVE's own R0055/ADD's own R0083/AND's own R0173
establishment pattern. Established first (and, per real MC68000
hardware, ONLY — see below) at `.L` size, read direction.

Combines R0193's own Indexed index-decode machinery unchanged with
R0205's own program-counter-as-base machinery (`cpu->pc + 2`
substituted for `read_address_register(cpu, reg_an)` as the base term
only — the index term still reads a real register).

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
`MATCH = 0x80BB`, derived by continuing the sub-mode-increments-by-1
arithmetic already confirmed at the MOVE, ADD, AND, and OR mnemonic
boundaries, cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_PCIX_DN_MATCH = 0xC0BB`.

**No new ADR is introduced.**

The base value — `cpu->pc + 2`, IDENTICAL to R0205's own PC-relative
Displacement base — is reused directly from R0205's own finding
(itself reused from MOVE's own R0055/ADD's own R0083/AND's own
R0172-R0173), since this is a property of PC-relative addressing in
general, not specific to Displacement vs. Indexed. The index decode
(brief extension word: bit 15 = index type Dn/An, bits 14-12 = index
register, bit 11 = index size word/long, bits 7-0 = 8-bit signed
displacement) is reused directly from R0193's own Indexed formula,
confirmed at MOVE's/ADD's/AND's own equivalent Releases to be decoded
identically regardless of what the base itself is. This is the first
OR mechanism to combine "no register base" with "a real register
index" in one handler.

Also confirmed during Gate 0, and documented explicitly rather than
silently deferred: this mechanism has NO write direction on real
MC68000 hardware, re-verified fresh (not assumed) via direct inspection
of AND's own R0173 finding and Musashi's own opcode table — no
`or ... pcix x`-shaped destination row exists anywhere. This mechanism
shares R0205's own just-confirmed finding, re-verified independently
rather than assumed to transfer merely because PC-relative Displacement
already confirmed it for OR.

`tests/machine/test_cpu_or.c` is **extended in place**, with 25 new
tests, including OR's own first EIGHT-sibling non-collision proof
(against R0177/R0189/R0193/R0197/R0201/R0016's own already-frozen rows,
R0205's own sibling PC-relative Displacement row, plus DIVU.W's own
opmode-011 shape).

**Zero test-authoring bugs** — the AND R0173 test-authoring hazard
flagged in advance in `CPU_MILESTONE_STATE.md`'s own Gate 0 research
(a destination write colliding with and corrupting the extension word
at the same address if the effective address is not deliberately
offset clear of it) was successfully avoided from the outset, applying
the fix (nonzero displacement placing the effective address away from
the extension word) proactively rather than discovering it via a
failing first run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 16-bit
brief extension word, decodes an index register (type/number/size) and
an 8-bit signed displacement from it, computes the effective address as
`(pc+2) + index(sign-extended per its own W/L bit) + displacement`,
fetches a long value from that address, ORs it with a destination Dn —
correctly advancing `pc` by 4 and leaving `cpu` completely unmodified
on either of the two possible read failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_L_PCIX_DN_MASK`/`MATCH` — public constants
- `handle_or_l_pcix_dn` — one new private handler, reusing
  `am_memory_read16`/`read32` unchanged, `read_address_register` for
  the index role only (not the base)
- One new table row in `k_opcode_table` (now three hundred and
  fifty-nine entries)
- Host-Side Automated Validation: 25 new tests / 43 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked), including
  an eight-sibling non-collision proof

### Excluded

- `OR.L Dn,(d8,PC,Xn)` — **permanently out of scope**: real MC68000
  hardware does not permit PC-relative addressing as a destination
  `<ea>` for any instruction
- `OR.B/W (d8,PC,Xn),Dn` (the byte/word read waves)
- Immediate addressing (mode 111/100, the tenth and final mechanism)
- Every other addressing mode for OR (already complete: plain
  indirect, postincrement, predecrement, displacement, indexed,
  absolute short, absolute long, PC-relative displacement)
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

R0016 (frozen) — the OR.L CCR formula, further specialized by R0177's
own AND-Register-Indirect formula. R0193 (frozen, OR) — the Indexed
index-decode machinery, reused directly. R0205 (frozen, OR) — the
PC-relative base formula (`pc+2`) and the "no write direction exists"
finding, both reused directly. R0055 (frozen, MOVE) / R0083 (frozen,
ADD) / R0173 (frozen, AND) — the establishment pattern for combining
the two. R0177/R0189/R0197/R0201 (frozen, OR) — four further sibling
rows this Release's own non-collision tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — Program Counter
  Indirect with Index (8-Bit Displacement) addressing mode
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_L_PCIX_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_and_l_pcix_dn` — the
  PC-relative Indexed template, confirmed by direct inspection this
  Release
- The cached Musashi opcode-table source (`m68k_in.c`) — the legend
  defining `x` as PC-relative indexed, and the absence of any
  `pcix`-destination OR row

---

# 7. Outputs

- One new table entry correctly decoding `OR.L (d8,PC,Xn),Dn`,
  including correct three-term-sum effective-address computation,
  correct `pc+=4` advancement, and an eight-sibling non-collision proof
- `tests/machine/test_cpu_or.c` extended with 25 new tests / 43 new
  checks (1887 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- Explicit re-confirmation that this mechanism has no write direction,
  by real hardware construction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_L_PCIX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_or_l_pcix_dn, 1 table row)

tests/machine/
    test_cpu_or.c   (or_l_pcix_opcode() helper, 25 new test
                      functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0207 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0207 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (1887 checks, including R0016's/
  R0019's/R0177-R0206's own 1844 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0207 test file shows zero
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
- R0177's own already-frozen `OR.L (An),Dn`, R0189's own already-frozen
  `OR.L (d16,An),Dn`, R0193's own already-frozen `OR.L
  (d8,An,Xn),Dn`, R0197's own already-frozen `OR.L (xxx).W,Dn`,
  R0201's own already-frozen `OR.L (xxx).L,Dn`, R0205's own
  already-frozen `OR.L (d16,PC),Dn`, `OR.L Dn,Dn` (R0016), and
  DIVU.W's own opmode-011 shape are ALL confirmed to still decode to
  their own real effects, unaffected by this Release's own new row.

---

# 10. Observable Result

Given `OR.L (4,PC,D2.L),D1` at `pc=0x10` with `D2=8`, `D1=0xFF000000`,
and the long value `0x00FF0000` stored at address `0x1E`
(`pc+2+D2+4`), `D1` becomes `0xFFFF0000` and `pc` advances by exactly
4.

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

As R0001-R0206: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`OR.L Dn,(d8,PC,Xn)` — permanently out of scope, not merely deferred
(real MC68000 hardware forbids PC-relative destinations). `OR.B/W
(d8,PC,Xn),Dn` (byte/word waves). Immediate addressing. Every other
addressing mode for OR. EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `OR.B/W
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
└── R0207_CPU_Or_Pc_Relative_Indexed/
    ├── R0207_CPU_Or_Pc_Relative_Indexed.md   (this document)
    ├── specs/
    │   ├── or_pcix_dn_semantics.md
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
