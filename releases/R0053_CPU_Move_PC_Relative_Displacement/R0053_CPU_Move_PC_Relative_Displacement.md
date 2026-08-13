# Release R0053
## CPU Move: PC-Relative Displacement

**Release ID:** R0053
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0053 decodes and executes `MOVE.L (d16,PC),Dn` — the project's
EIGHTH addressing-mode mechanism, Program Counter Indirect with
Displacement, MC68000 mode 111 with register-field sub-selector 010.
Establishes the mechanism first (and, per real MC68000 hardware,
ONLY — this mechanism has no write direction) at `.L` size, read
direction.

The effective address is `(cpu->pc + 2) + sign-extend(16-bit
displacement)` — reusing R0037's own Displacement arithmetic idiom
with the program counter itself substituted for an address register.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
`MATCH = 0x203A`, derived by substituting source mode-111/register-010
into R0045's/R0049's own already-verified `0xF1FF`-shaped formula,
verified against Musashi's own opcode-table legend (which explicitly
defines lowercase `d` as "program counter indirect with displacement"
and confirms it as a legal source in the general read-direction
catch-all row).

**No new ADR is introduced** — the 48th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

A genuinely new fact was discovered and verified during Gate 0: the
PC-relative base is the address OF THE EXTENSION WORD ITSELF
(`cpu->pc + 2` in this project's own convention), verified by reading
Musashi's own `m68ki_get_ea_pcdi` C implementation directly — `REG_PC`
is captured before the extension-word read advances it.

Also confirmed during Gate 0, and documented explicitly rather than
silently deferred: this mechanism has NO write direction on real
MC68000 hardware. Musashi's own opcode table contains no
`move ... pcdi d`-shaped destination row anywhere — the only
instruction referencing `pcdi` at all is MOVEM, and only as its own
source. Every prior mechanism in this project (R0025-R0052) eventually
received a write-direction mirror Release; this is the first to break
that pattern, permanently.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0052+R0053 joint ownership), with 23 new tests
including the project's FIRST eight-sibling non-collision proof
(against R0025/R0029/R0033/R0037/R0041's own `.L`-read rows, plus
R0045's own Absolute Short and R0049's own Absolute Long rows).

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 16-bit
displacement extension word, computes the effective address as
`(pc+2) + sign-extend(displacement)`, fetches a long value from that
address into a destination Dn — correctly advancing `pc` by 4 and
leaving `cpu` completely unmodified on either of the two possible read
failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_PCDI_DN_MASK`/`MATCH` — public constants
- `handle_move_l_pcdi_dn` — one new private handler, reusing
  `am_memory_read16`/`read32` unchanged (no new helper, no new Memory
  primitive, no `read_address_register` call)
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 23 new tests added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including a
  dedicated test proving the base is exactly `pc+2`, and an
  eight-sibling non-collision proof

### Excluded

- `MOVE.L Dn,(d16,PC)` — **permanently out of scope**: real MC68000
  hardware does not permit PC-relative addressing as a destination
  `<ea>` for any instruction (confirmed via Musashi's own opcode
  table, checked for the absence of any such row)
- `MOVE.B/W (d16,PC),Dn` (the byte/word read waves)
- `MOVE.L (d8,PC,Xn),Dn` (PC-relative Indexed, the ninth mechanism)
- Immediate addressing (mode 111/100)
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

R0004 (frozen) — `am_memory_read16`/`read32`. R0020 (frozen) — the
`int64_t`-widen-then-truncate signed-arithmetic idiom, reused
unchanged with `pc+2` substituted as the base term. R0025/R0029/R0033/
R0037/R0041 (frozen) — five sibling rows this Release's own
non-collision tests check against. R0045/R0049 (frozen) — the two
additional mode-111 sibling rows that make this the project's first
eight-sibling proof.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — Program Counter
  Indirect with Displacement addressing mode
- Musashi 68000 core's own `m68kcpu.h` (`m68ki_get_ea_pcdi`), fetched
  directly — the ground-truth decode logic resolving the "which pc"
  question
- Musashi's own opcode-table source (`m68k_in.c`) — the legend
  defining `d` as PC-relative displacement, and the absence of any
  `pcdi`-destination MOVE row

---

# 7. Outputs

- One new table entry correctly decoding `MOVE.L (d16,PC),Dn`,
  including correct `pc+2`-relative address computation, correct
  `pc+=4` advancement, and an eight-sibling non-collision proof
- `tests/machine/test_cpu_move.c` extended with 23 new tests (1836
  total in this suite)
- All nineteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- Explicit documentation that this mechanism has no write direction,
  by real hardware construction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_PCDI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_move_l_pcdi_dn, 1 table row)

tests/machine/
    test_cpu_move.c   (extended: move_l_pcdi_opcode() helper, 23 new
                        test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all nineteen other pre-R0053 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0053 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (1836 checks, including R0008's
  through R0052's own 1793 unchanged) passes;
- all nineteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all nineteen other pre-R0053 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- **the PC-relative base is confirmed to be EXACTLY `pc+2`**, not
  `pc` and not `pc+4`, via a dedicated test;
- both independent failure points are confirmed (extension-word read,
  effective-address read), each leaving `cpu` completely unmodified;
- R0025's own already-frozen `MOVE.L (An),Dn`, R0029's own
  already-frozen `MOVE.L (An)+,Dn`, R0033's own already-frozen
  `MOVE.L -(An),Dn`, R0037's own already-frozen `MOVE.L (d16,An),Dn`,
  R0041's own already-frozen `MOVE.L (d8,An,Xn),Dn`, R0045's own
  already-frozen `MOVE.L (xxx).W,Dn`, and R0049's own already-frozen
  `MOVE.L (xxx).L,Dn` are ALL SEVEN confirmed to still decode to their
  own real effects, unaffected by this Release's own new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0052's checks, `test_cpu_move`'s extended 1836-check
suite, and the static allocation check — all passing. Given
`MOVE.L (16,PC),D2` at `pc=0x10` with the long value `0x12345678`
stored at address `0x22` (`pc+2+16`), `D2` becomes `0x12345678` and
`pc` advances by exactly 4.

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

As R0001-R0052: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.L Dn,(d16,PC) — permanently out of scope, not merely deferred
(real MC68000 hardware forbids PC-relative destinations). MOVE.B/W
(d16,PC),Dn (byte/word waves). MOVE.L (d8,PC,Xn),Dn (PC-relative
Indexed). Immediate addressing. JMP, JSR. Any other memory-addressing-
mode form of anything. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.B/W
(d16,PC),Dn` (the byte/word read wave, mirroring R0025->R0027's own
pattern); `MOVE.L (d8,PC,Xn),Dn` (PC-relative Indexed, the ninth
mechanism, reusing R0041's own Indexed arithmetic with `pc+2`
substituted for `An`); or beginning Immediate addressing (mode
111/100, likely the simplest remaining addressing-mode Release). The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0052:

```
releases/
└── R0053_CPU_Move_PC_Relative_Displacement/
    ├── R0053_CPU_Move_PC_Relative_Displacement.md   (this document)
    ├── specs/
    │   ├── move_pcdi_dn_semantics.md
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
