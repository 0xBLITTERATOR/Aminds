# Release R0041
## CPU Move: Indexed

**Release ID:** R0041
**Status:** FROZEN (2026-08-12 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0041 decodes and executes `MOVE.L (d8,An,Xn),Dn` — the project's
FIFTH addressing-mode mechanism, Address Register Indirect with Index
(8-Bit Displacement), MC68000 mode 110. Establishes the mechanism
first at `.L` size, read direction, mirroring
R0025/R0029/R0033/R0037's own "establish the mechanism first" pattern
for every prior mechanism.

The effective address is `An + Xn(sign-extended per its own size bit)
+ sign-extend(d8)` — a three-term sum, computed from a "brief format"
extension word whose own bits must be decoded into four sub-fields
(index register type, index register number, index size, 8-bit
displacement), the first extension word in this project requiring
such decoding rather than being read as one atomic value.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
its `MATCH` (`0x2030`) derived by substituting source mode `110` for
R0037's own already-verified source mode `101` (`0x2028`), verified
independently against Musashi's own raw opcode-table row (the
explicitly-named WRITE-direction row `move 32 ix d`, decoding to
`0x2180` and independently confirming the dest-mode-step arithmetic
R0038 established).

**No new ADR is introduced** — the 36th consecutive Release reaching
this determination, reasoned fresh despite this being, by a wide
margin, the most instruction-level-complex Release since predecrement
or displacement themselves. Full reasoning in `docs/README.md`: the
extension-word sub-field decoding is new INSTRUCTION SEMANTICS
complexity, living entirely within one handler's own body, not a new
architectural boundary — ADR-0005 and ADR-0007 are both unaffected.

The brief-extension-word bit layout was verified against TWO
independent sources before implementation: a web-search summary of the
Motorola PRM's own prose, and Musashi's own `m68ki_get_ea_ix` C
function (specifically its `CPU_TYPE_IS_010_LESS` branch, the one
applicable to this project's own real MC68000/A500 target — not the
68020+ full-extension-format branches, explicitly out of scope).

`read_address_register` is reused unchanged at a genuinely NEW third
role this Release: the INDEX register (in addition to its own
already-proven base-register role) — A7 aliasing is verified at this
new role explicitly, in both privilege modes, not assumed to "just
work" because the helper worked elsewhere.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0040+R0041 joint ownership), with 30 new tests
including the project's FIRST four-sibling non-collision proof (against
R0025's plain indirect, R0029's postincrement, R0033's predecrement,
and R0037's displacement `.L` read rows).

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a "brief
format" extension word, decodes its own index-register/size/
displacement sub-fields, computes a three-term effective address
(base + sign-extended index + sign-extended 8-bit displacement)
without modifying either register, fetches a long value from that
address into a destination Dn — correctly advancing `pc` by 4 and
leaving `cpu` completely unmodified on either of the two possible read
failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_IX_DN_MASK`/`MATCH` — public constants
- `handle_move_l_ix_dn` — one new private handler, reusing
  `read_address_register`, `am_memory_read16`, and `am_memory_read32`
  unchanged (no new helper, no new Memory primitive)
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 52 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including
  index-size directed-contrast tests (for both Dn and An indexes),
  8-bit-displacement sign-extension coverage, A7-as-index coverage in
  both privilege modes, and a four-sibling non-collision proof

### Excluded

- `MOVE.L Dn,(d8,An,Xn)` (the write direction)
- `MOVE.B/W (d8,An,Xn),Dn` and `MOVE.B/W Dn,(d8,An,Xn)` (the byte/word
  waves, both directions)
- Absolute short/long addressing, PC-relative addressing (including
  `(d8,PC,Xn)`, which would reuse this Release's own index-decoding
  machinery), and immediate addressing
- The 68020+ full extension word format (scale field, memory
  indirection, base/index suppression) — out of scope for this
  project's own real MC68000/A500 target, permanently, not merely
  deferred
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
`int64_t`-widen-then-truncate signed-arithmetic idiom, extended here
to a three-term sum. R0025 (frozen) — `read_address_register`, the
`0x2010` base MATCH this Release's own encoding is algebraically
derived from (via R0037's own `0x2028`), and the two-sided A7-aliasing
resolution now reused at a third role. R0027 (frozen) — the ground-
truth citation-precision discipline reapplied. R0029/R0033/R0037
(frozen) — the three additional sibling rows this Release's own
non-collision tests check against; R0037 specifically for the
extension-word-read-then-effective-address-read two-step discipline,
reused unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — Address Register
  Indirect with Index (8-Bit Displacement) mode's own brief-extension-
  word format
- Musashi 68000 core's own `m68kcpu.h` (`m68ki_get_ea_ix`, the
  `CPU_TYPE_IS_010_LESS` branch), fetched directly — the working,
  well-tested ground-truth decode logic this Release's own handler
  mirrors
- Musashi's own opcode-table source (`m68k_in.c`) — the `move 32 ix d`
  row and the general `move 32 d .` catch-all's own `x` legend letter
- Direct algebraic substitution of R0037's own already-verified `.L`
  formula with the Indexed source-mode marker

---

# 7. Outputs

- One new table entry correctly decoding `MOVE.L (d8,An,Xn),Dn`,
  including correct brief-extension-word sub-field decoding, correct
  three-term effective-address computation, correct `pc+=4`
  advancement, and a four-sibling non-collision proof
- `tests/machine/test_cpu_move.c` extended with 52 new checks (1034
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_IX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_move_l_ix_dn, 1 table row)

tests/machine/
    test_cpu_move.c   (extended: move_l_ix_opcode()/ix_extension_word()
                        helpers, 30 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all eighteen other pre-R0041 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0041 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (1034 checks, including R0008's
  through R0040's own 982 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0041 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- **the index register's own W/L size bit is confirmed via a directed
  success/failure contrast**: the SAME register value, with only the
  size bit flipped, succeeds at W size (only the low 16 bits used) and
  fails at L size (the full 32-bit value pushes the effective address
  out of range) — proven for both a data-register index and an
  address-register index;
- **the 8-bit displacement's own sign-extension is confirmed** by
  direct positive/negative contrast;
- **A7 aliasing is confirmed at all four call sites**: base register
  in user mode, base register in supervisor mode, index register in
  user mode, index register in supervisor mode;
- both independent failure points are confirmed (extension-word read,
  effective-address read), each leaving `cpu` completely unmodified;
- R0025's own already-frozen `MOVE.L (An),Dn`, R0029's own
  already-frozen `MOVE.L (An)+,Dn`, R0033's own already-frozen
  `MOVE.L -(An),Dn`, and R0037's own already-frozen
  `MOVE.L (d16,An),Dn` are ALL FOUR confirmed to still decode to their
  own real effects, unaffected by this Release's own new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0040's checks, `test_cpu_move`'s extended 1034-check
suite, and the static allocation check — all passing. Given
`MOVE.L (4,A0,D1.L),D2` with `A0 = 0x00000100`, `D1 = 0x00000008`, and
the long value `0x12345678` stored at address `0x0000010C`, `D2`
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

As R0001-R0040: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.L Dn,(d8,An,Xn) (write direction). MOVE.B/W (d8,An,Xn),Dn /
Dn,(d8,An,Xn) (byte/word waves). Absolute, PC-relative, and immediate
addressing modes. The 68020+ full extension word format (permanently
out of scope for this project's own real MC68000/A500 target). JMP,
JSR. Any other memory-addressing-mode form of anything. No odd-address
checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.L
Dn,(d8,An,Xn)` (the write direction, mirroring R0025→R0026's own
pattern); `MOVE.B/W (d8,An,Xn),Dn` (the byte/word read wave); or
beginning absolute short/long addressing (a simpler mechanism, no base
register at all). The choice is made by that Release's own Research
and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0040:

```
releases/
└── R0041_CPU_Move_Indexed/
    ├── R0041_CPU_Move_Indexed.md   (this document)
    ├── specs/
    │   ├── move_ix_dn_semantics.md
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
