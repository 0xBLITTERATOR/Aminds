# Release R0055
## CPU Move: PC-Relative Indexed

**Release ID:** R0055
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0055 decodes and executes `MOVE.L (d8,PC,Xn),Dn` — the project's
NINTH addressing-mode mechanism, Program Counter Indirect with Index
(8-Bit Displacement). It combines two previously-separate,
independently-proven pieces of machinery for the first time: R0041's
own brief-extension-word decode and three-term sum (Indexed
addressing), and R0053's own program-counter-as-base finding
(PC-relative Displacement addressing), with `cpu->pc + 2` substituted
for `read_address_register(cpu, reg_an)` as the base.

Like PC-relative Displacement, this mechanism has no write direction
on real MC68000 hardware — confirmed fresh via Musashi's own opcode
table, not assumed to transfer from R0053's own finding merely because
both mechanisms are "PC-relative."

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
reusing R0053's own exact MASK shape (`0xF1FF`) with only the fixed
low-3-bit sub-mode selector changed. `AM_CPU_OPCODE_MOVE_L_PCIX_DN_MATCH
= 0x203B` (from R0053's own `0x203A`, changing bits 2-0: `010` ->
`011`).

**No new ADR is introduced** — the 50th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

The base value (`cpu->pc + 2`) was re-verified fresh against Musashi's
own `m68ki_get_ea_pcix`, which calls the same `m68ki_get_ea_ix`
function R0041's own handler is grounded in, passing `REG_PC` by value
— captured before the extension word's own read advances it,
independently confirming the identical base-capture pattern R0053
already found, from a second, separate Musashi function. The index
decode was confirmed identical to R0041's own by direct inspection of
`m68ki_get_ea_ix`'s own body, which never lets the base influence the
extension word's own bit layout.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0053+R0054+R0055 joint ownership), with 32 new
tests including the project's FIRST nine-sibling non-collision proof
(against R0025/R0029/R0033/R0037/R0041/R0045/R0049/R0053's own eight
already-real sibling rows).

A NEW test-authoring lesson was discovered and fixed during Gate 4:
the `repeated_n_times_is_reproducible` test's first draft tried to
carry the per-iteration offset in the 8-bit signed displacement field
(mirroring R0053's own 16-bit-displacement approach), but the required
offset does not fit `int8_t`'s range at this project's own test
addresses — fixed by carrying the varying term in the index register
instead (a full 32-bit value). See `specs/move_pcix_dn_semantics.md`
for full detail.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size) that
reads a 16-bit brief extension word, decodes its own index
register/size/displacement sub-fields (R0041's own machinery), computes
the effective address as `(pc+2) + Xn(sign-extended per its own W/L
bit) + sign-extend(disp8)`, fetches a 32-bit value from that address
into a destination Dn — correctly advancing `pc` by 4 and leaving
`cpu` completely unmodified on either of the two possible read
failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_PCIX_DN_MASK`/`MATCH` — public constants,
  reusing R0053's own `0xF1FF` MASK shape
- `handle_move_l_pcix_dn` — one new private handler, combining R0041's
  own extension-word decode/three-term-sum with R0053's own `pc+2`
  base
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 32 new tests / 55 new checks added
  to `tests/machine/test_cpu_move.c` (extended, not forked)

### Excluded

- `MOVE.L Dn,(d8,PC,Xn)` — **permanently out of scope**, same
  hardware-construction reasoning as R0053's own finding, confirmed
  fresh for this mechanism
- `MOVE.B/W (d8,PC,Xn),Dn` (byte/word waves) — deferred, natural next
  candidate
- Immediate addressing (mode 111/100) — the final remaining MOVE
  addressing-mode sub-form
- JMP, JSR
- Any other memory-addressing-mode form of anything
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0004 (frozen) — `am_memory_read16`/`read32`. R0009 (frozen) — the
two-sided partial-width write idiom (not directly used at `.L` size,
but part of the shared family). R0025/R0029/R0033/R0037 (frozen) —
four of the nine sibling rows checked in this Release's own
non-collision proof. R0041 (frozen) — the brief-extension-word decode,
three-term sum, `read_address_register` reused for the index role, and
the A7-as-index finding, all reused unchanged. R0045/R0049 (frozen) —
Absolute Short's and Absolute Long's own `.L`-read rows, two more
sibling rows. R0053 (frozen) — the `cpu->pc + 2` base value, the
`0xF1FF` MASK shape, and the eighth sibling row (PC-relative
Displacement), all reused/checked unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Musashi's own opcode-table source (`m68k_in.c`) — the general
  "move 32 d ." catch-all row's own legend, and every destination
  spec-ea column (checked for the absence of `pcix`)
- Musashi's own CPU core source (`m68kcpu.h`) — `m68ki_get_ea_pcix`
  and `m68ki_get_ea_ix`, fetched directly to resolve the base-value and
  index-decode questions

---

# 7. Outputs

- One new table entry correctly decoding `MOVE.L (d8,PC,Xn),Dn`,
  including correct `pc+=4` advancement and a nine-sibling
  non-collision proof
- `tests/machine/test_cpu_move.c` extended with 32 new tests / 55 new
  checks (1975 total in this suite)
- All nineteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- The project's second structurally read-only addressing mechanism,
  confirmed and documented explicitly

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_PCIX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_move_l_pcix_dn, 1 table row)

tests/machine/
    test_cpu_move.c   (extended: move_l_pcix_opcode() helper,
                        32 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all nineteen other pre-R0055 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0055 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (1975 checks, including R0008's
  through R0054's own 1920 unchanged) passes;
- all nineteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all nineteen other pre-R0055 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- both independent failure points are confirmed (extension-word read,
  effective-address read), each leaving `cpu` completely unmodified;
- the effective-address base is confirmed to be EXACTLY `pc+2`;
- data-register and address-register index roles are confirmed at
  both W and L size, via R0041's own directed-failure contrast idiom;
- sign-extension of the 8-bit displacement is confirmed;
- A7-as-index is confirmed in both user and supervisor mode;
- R0025's own already-frozen `MOVE.L (An),Dn`, R0029's own
  already-frozen `MOVE.L (An)+,Dn`, R0033's own already-frozen
  `MOVE.L -(An),Dn`, R0037's own already-frozen `MOVE.L (d16,An),Dn`,
  R0041's own already-frozen `MOVE.L (d8,An,Xn),Dn`, R0045's own
  already-frozen `MOVE.L (xxx).W,Dn`, R0049's own already-frozen
  `MOVE.L (xxx).L,Dn`, and R0053's own already-frozen
  `MOVE.L (d16,PC),Dn` are ALL EIGHT confirmed to still decode to
  their own real effects, unaffected by this Release's own new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0054's checks, `test_cpu_move`'s extended 1975-check
suite, and the static allocation check — all passing. Given
`MOVE.L (4,PC,D1.L),D2` at `pc=0x10` with D1 holding `8` and the
32-bit value `0x12345678` stored at address `0x1E` (`pc+2+8+4`), `D2`
becomes `0x12345678` and `pc` advances by exactly 4.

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

As R0001-R0054: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.L Dn,(d8,PC,Xn) — permanently out of scope, not merely deferred
(real MC68000 hardware forbids PC-relative destinations). MOVE.B/W
(d8,PC,Xn),Dn (byte/word waves). Immediate addressing. JMP, JSR. Any
other memory-addressing-mode form of anything. No odd-address
checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.B/W
(d8,PC,Xn),Dn` (PC-relative Indexed's own byte/word read wave,
completing this mechanism's own coverage since there is no write
direction to wait for); or beginning Immediate addressing (mode
111/100, the final remaining MOVE addressing-mode sub-form). The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0054:

```
releases/
└── R0055_CPU_Move_PC_Relative_Indexed/
    ├── R0055_CPU_Move_PC_Relative_Indexed.md   (this document)
    ├── specs/
    │   ├── move_pcix_dn_semantics.md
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
