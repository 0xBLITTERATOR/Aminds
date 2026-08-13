# Release R0058
## CPU Move: Immediate Byte/Word

**Release ID:** R0058
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0058 decodes and executes `MOVE.B #imm,Dn` and `MOVE.W #imm,Dn` —
R0057's own byte/word second wave for the (only) read direction,
mirroring R0025->R0027/R0045->R0047/R0049->R0051/R0053->R0054/
R0055->R0056's own analogous patterns. Since Immediate addressing has
no write direction at all (confirmed R0057), completing this Release
closes MOVE's own ENTIRE addressing-mode surface — all TEN
mechanisms, at every size each supports, for the first time in the
CPU Architecture milestone's history.

Unlike every recent mode-111 sub-form's own byte/word wave, this
Release genuinely introduces one new fact: the byte-sized immediate
must be read via `am_memory_read16` (a full 16-bit extension word)
and masked to its own low byte, per Musashi's own `m68ki_read_imm_8`
— not via `am_memory_read8` at an effective address, the pattern
every other byte-sized MOVE handler follows.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
reusing R0057's own exact MASK shape (`0xF1FF`) with only the size
field substituted. `AM_CPU_OPCODE_MOVE_B_IMM_DN_MATCH = 0x103C`,
`AM_CPU_OPCODE_MOVE_W_IMM_DN_MATCH = 0x303C` (from R0057's own
`0x203C`).

**No new ADR is introduced** — the 53rd consecutive Release reaching
this determination, despite the genuinely new byte-read-width fact.
Full reasoning in `docs/README.md`.

The byte-immediate read-width fact was re-verified fresh against
Musashi's own `m68ki_read_imm_8` (`MASK_OUT_ABOVE_8(m68ki_read_imm_16())`)
before writing any code — not assumed to still be accurate from
R0057's own byproduct citation, per "reuse findings, but re-verify
before trusting."

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0057+R0058 joint ownership — the LAST Release to
extend it for a MOVE addressing-mode reason), with 47 new tests
including the project's FINAL non-collision proof for MOVE's own
addressing-mode surface (nine siblings against the byte/word-READ
set).

All 47 new tests passed on the first full build/test run — no
test-authoring bugs this time, since the zero-offset-overlap
self-check (R0057's own newly-caught lesson) was applied proactively
to the PC-relative-family misdecode tests from the start.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte, word) that
read the immediate value from the extension word following the
opcode — the byte form via a full 16-bit read masked to the low byte,
the word form via a direct 16-bit read — storing it into a destination
Dn (preserving its own stale upper bits) — correctly advancing `pc` by
4 and leaving `cpu` completely unmodified on the single possible read
failure, at each size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_B_IMM_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_IMM_DN_MASK`/`MATCH` — public constants,
  reusing R0057's own `0xF1FF` MASK shape
- `handle_move_b_imm_dn`, `handle_move_w_imm_dn` — two new private
  handlers, reusing `am_memory_read16` unchanged
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 47 new tests / 89 new checks added
  to `tests/machine/test_cpu_move.c` (extended, not forked)

### Excluded

- `MOVE.B/W Dn,#imm` — **permanently out of scope**, not even
  semantically well-formed, same reasoning as R0057's own `.L` finding
- JMP, JSR
- Any other memory-addressing-mode form of anything
- Every non-MOVE instruction family's own addressing-mode support —
  the milestone's own next phase, opening with R0059
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0004 (frozen) — `am_memory_read16`. R0027/R0031/R0035/R0039/R0043
(frozen) — five of the nine sibling rows checked in this Release's
own non-collision proof. R0047/R0051/R0054/R0056 (frozen) — the four
already-real mode-111 sub-forms' own byte/word-read rows, the
remaining four sibling rows. R0057 (frozen) — the `0xF1FF` MASK
shape, the low-3-bit substitution pattern, and the byte-immediate
read-width byproduct citation, all reused/re-verified.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Musashi's own opcode-table source (`m68k_in.c`) — the general
  "move 8/16 d ." catch-all rows
- Musashi's own CPU core source (`m68kcpu.h`) — `m68ki_read_imm_8`,
  re-fetched and re-verified fresh

---

# 7. Outputs

- Two new table entries correctly decoding `MOVE.B #imm,Dn` and
  `MOVE.W #imm,Dn`, including correct `pc+=4` advancement and a
  nine-sibling non-collision proof per size
- `tests/machine/test_cpu_move.c` extended with 47 new tests / 89 new
  checks (2219 total in this suite)
- All nineteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- MOVE's own addressing-mode surface now 100% COMPLETE — all ten
  mechanisms, every size each supports

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_B_IMM_DN / MOVE_W_IMM_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_move_b_imm_dn, handle_move_w_imm_dn, 2 table rows)

tests/machine/
    test_cpu_move.c   (extended: move_b_imm_opcode()/move_w_imm_opcode()
                        helpers, 47 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all nineteen other pre-R0058 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0058 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (2219 checks, including R0008's
  through R0057's own 2130 unchanged) passes;
- all nineteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all nineteen other pre-R0058 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the byte form is confirmed to read a full 16-bit word and mask to
  the low byte, not `am_memory_read8`;
- full isolation is confirmed across all seven A registers, at each
  size;
- R0027's own already-frozen `MOVE.B/W (An),Dn`, R0031's own
  already-frozen `MOVE.B/W (An)+,Dn`, R0035's own already-frozen
  `MOVE.B/W -(An),Dn`, R0039's own already-frozen
  `MOVE.B/W (d16,An),Dn`, R0043's own already-frozen
  `MOVE.B/W (d8,An,Xn),Dn`, R0047's own already-frozen
  `MOVE.B/W (xxx).W,Dn`, R0051's own already-frozen
  `MOVE.B/W (xxx).L,Dn`, R0054's own already-frozen
  `MOVE.B/W (d16,PC),Dn`, and R0056's own already-frozen
  `MOVE.B/W (d8,PC,Xn),Dn` are ALL NINE confirmed to still decode to
  their own real effects, unaffected by this Release's own two new
  rows, at each size.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0057's checks, `test_cpu_move`'s extended 2219-check
suite, and the static allocation check — all passing. Given
`MOVE.B #$3C,D1` at `pc=0x10` (with the immediate extension word
`0xFF3C`, high byte `0xFF` deliberately non-zero), `D1`'s own low byte
becomes `0x3C` (the high byte discarded, upper 24 bits of D1
preserved) and `pc` advances by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_move` (see Section 9)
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
  Target Not Applicable to this Release, per Section 11)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0057: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W Dn,#imm — permanently out of scope, not even semantically
well-formed. Every non-MOVE instruction family's own addressing-mode
support. JMP, JSR. Any other memory-addressing-mode form of anything.
No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. With MOVE's own addressing-mode
surface now 100% complete, R0059 should open Gate 0 for the FIRST
non-MOVE instruction family's own `<ea>` support — a genuinely new
phase of the CPU Architecture milestone. The specific starting
mnemonic is an explicitly open Gate-0 decision for R0059, not to be
defaulted — natural candidates include ADD/SUB/CMP/AND/OR/EOR's own
`<ea>`-as-source forms (their own Dn,Dn forms are already complete),
or building out a single mnemonic's own complete addressing-mode
matrix first, mirroring how MOVE itself was developed.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0057:

```
releases/
└── R0058_CPU_Move_Immediate_Byte_Word/
    ├── R0058_CPU_Move_Immediate_Byte_Word.md   (this document)
    ├── specs/
    │   ├── move_imm_dn_semantics_bw.md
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
