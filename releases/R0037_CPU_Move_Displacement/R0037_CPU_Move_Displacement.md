# Release R0037
## CPU Move: Displacement

**Release ID:** R0037
**Status:** FROZEN (2026-08-12 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0037 decodes and executes `MOVE.L (d16,An),Dn` — the project's FIRST
Address Register Indirect with Displacement instruction. This is a
genuinely new addressing-mode mechanism, distinct from plain indirect,
postincrement, and predecrement (R0025-R0036), none of which consume
a second extension word for address computation.

The effective address is computed by reading a 16-bit signed
displacement from the extension word immediately following the
opcode, sign-extending it to 32 bits, and adding it to the value held
in An (read via `read_address_register`, unchanged). An itself is
never modified — Displacement addressing has no auto-modifying side
effect, unlike postincrement/predecrement.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
its `MATCH` derived by substituting source mode `101` into R0025's own
already-verified `0x2010` formula (`0x2010 + (0b101-0b010)*8 =
0x2028`), independently cross-checked against Musashi's own raw
opcode-table source (fetched directly via `curl`, not trusted from an
AI-mediated summary that proved internally inconsistent on inspection
— see `specs/validation_strategy.md`).

**No new ADR is introduced** — reasoned fresh against Manifest Sec 7.5
(not defaulted, since `CPU_MILESTONE_STATE.md` explicitly flagged this
Release as a candidate to break the 31-consecutive-release streak).
Full reasoning in `docs/README.md`: the extension-word-as-address-
input pattern is a new DATA-FLOW role for an already-proven mechanism
(`am_memory_read16` at `pc+2`, established by BRA/R0020, reused by
Bcc/DBcc), not a new architectural boundary — ADR-0005 (CPU-Memory
interaction) and ADR-0007 (dispatch table) are both unaffected. The
32nd consecutive Release reaching a "no new ADR" determination.

Three genuinely new facts are introduced at the instruction-semantics
level: (1) `pc` advances by 4 instead of 2, the first two-word MOVE
addressing-mode instruction; (2) the displacement is sign-extended
before being added to An — the first data-dependent SIGNED addressing
arithmetic in this project; (3) the handler has TWO sequential
fallible Memory reads (extension word, then effective address), each
independently tested to leave `cpu` completely unmodified on failure.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0036+R0037 joint ownership), with 23 new tests
including a THREE-sibling non-collision proof (against R0025's plain
indirect, R0029's postincrement, and R0033's predecrement `.L` read
rows) — the first Release in this project needing a three-way check.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 16-bit
signed displacement extension word, sign-extends it, adds it to a
source address register's own value (without modifying that
register), fetches a long value from the resulting effective address,
and writes it into a destination Dn — correctly advancing `pc` by 4
and leaving `cpu` completely unmodified on either of the two possible
read failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_DI_DN_MASK`/`MATCH` — public constants
- `handle_move_l_di_dn` — one new private handler, reusing
  `read_address_register`, `am_memory_read16`, and `am_memory_read32`
  unchanged (no new helper, no new Memory primitive)
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 40 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including
  dedicated sign-extension contrast coverage, two independent
  failure-point tests, and a three-sibling non-collision proof

### Excluded

- `MOVE.L Dn,(d16,An)` (the write direction of Displacement addressing)
- `MOVE.B/W (d16,An),Dn` (the byte/word second wave)
- Indexed addressing `(d8,An,Xn)`, absolute short/long, PC-relative,
  and immediate addressing modes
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

R0004 (frozen) — `am_memory_read16`. R0020 (frozen) — the extension-
word-read-at-pc-plus-2 primitive and int64_t-widen-then-truncate
signed-arithmetic idiom this Release's own sign-extension reapplies.
R0025 (frozen) — `read_address_register` and `am_memory_read32`,
both reused unchanged, plus the `0x2010` base MATCH this Release's own
encoding is algebraically derived from. R0027 (frozen) — the ground-
truth citation-precision discipline (Musashi row column order) applied
again during this Release's own Gate 0. R0029/R0033 (frozen) — the two
prior sibling addressing modes this Release's own non-collision tests
check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — Address Register
  Indirect with Displacement addressing mode's own effective-address
  formula (An + sign-extended d16)
- Musashi 68000 core's own opcode-table source (`m68k_in.c`), fetched
  directly and grepped rather than trusted via an AI-mediated summary
  — confirms the general `move 32 d .` catch-all row's own `d` legend
  letter permits displacement as a legal source at this size
- Direct algebraic substitution of R0025's own already-verified `.L`
  formula with the displacement source-mode marker

---

# 7. Outputs

- One new table entry correctly decoding `MOVE.L (d16,An),Dn`,
  including correct sign-extension, correct `pc+=4` advancement, and
  a three-sibling non-collision proof
- `tests/machine/test_cpu_move.c` extended with 40 new checks (770
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_DI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_move_l_di_dn, 1 table row)

tests/machine/
    test_cpu_move.c   (extended: move_l_di_opcode() helper, 23 new
                        test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all eighteen other pre-R0037 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0037 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (770 checks, including R0008's
  through R0036's own 730 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0037 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- **`pc` is confirmed to advance by exactly 4** (opcode word plus
  displacement extension word), distinct from every prior addressing-
  mode instruction's own `+=2`;
- **sign-extension is confirmed by direct positive/negative
  displacement contrast** within the same suite, not asserted in
  isolation;
- **both independent failure points are confirmed**: the extension-
  word read failing, and the extension word succeeding but the
  effective-address read failing — each leaving `cpu` completely
  unmodified (full `memcmp`);
- A7 aliasing is confirmed in both user mode (`usp`) and supervisor
  mode (`ssp`), with no new A7-specific exception (An is never written
  back);
- R0025's own already-frozen `MOVE.L (An),Dn`, R0029's own already-
  frozen `MOVE.L (An)+,Dn`, and R0033's own already-frozen
  `MOVE.L -(An),Dn` are ALL THREE confirmed to still decode to their
  own real effects, unaffected by this Release's own new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0036's checks, `test_cpu_move`'s extended 770-check
suite, and the static allocation check — all passing. Given
`MOVE.L (4,A0),D1` with `A0 = 0x00000100` and the long value
`0x12345678` stored at address `0x00000104`, `D1` becomes `0x12345678`
and `pc` advances by exactly 4.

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

As R0001-R0036: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.L Dn,(d16,An) (write direction). MOVE.B/W (d16,An),Dn (byte/word
second wave). Indexed, absolute, PC-relative, and immediate addressing
modes. JMP, JSR. Any other memory-addressing-mode form of anything.
No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.L
Dn,(d16,An)` (the write direction of Displacement addressing,
mirroring R0025→R0026's own pattern); `MOVE.B/W (d16,An),Dn` (the
byte/word second wave); or beginning Indexed addressing
`(d8,An,Xn)`. The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0036:

```
releases/
└── R0037_CPU_Move_Displacement/
    ├── R0037_CPU_Move_Displacement.md   (this document)
    ├── specs/
    │   ├── move_di_dn_semantics.md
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
