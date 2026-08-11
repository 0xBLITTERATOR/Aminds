# Release R0023
## CPU Program Control: Scc (16 conditions)

**Release ID:** R0023
**Status:** FROZEN (2026-08-11 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0023 decodes and executes the sixteen Scc (Set according to
Condition) mnemonics — ST, SF, SHI, SLS, SCC, SCS, SNE, SEQ, SVC, SVS,
SPL, SMI, SGE, SLT, SGT, and SLE — reusing the same sixteen condition
values Bcc's own `cccc` field uses (R0021), applied here to a
completely different effect: setting a data register's own low byte
to `0xFF` or `0x00`, with no branching, no extension word, and no
Memory access at all — the simplest instruction shape the Program
Control family has.

It continues the Roadmap's CPU Architecture milestone's Program
Control family, building on R0020-R0022.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: sixteen more table
rows, one per condition, the same "row per condition, condition value
baked into that row's own MATCH" shape Bcc's own fourteen rows
established (R0021) — not a single shared row decoding `cccc` at
runtime, which would violate ADR-0007's "no shared/branching
handlers." **No new ADR is introduced** — the 18th consecutive
Release reaching this determination.

**A real correctness bug, found and fixed during this Release's own
Gate 4, is the most important fact in this document.** The initial
implementation used `MASK = 0xF1F8` for all sixteen Scc rows — copied,
without re-derivation, from the two-operand Dn,Dn instructions' own
mask shape (which wildcards a 3-bit *register* field at bits 11-9
while fixing bit 8 as part of an opmode/size field). Scc's own bits
11-8 are the *entire* condition value, not a register-plus-opmode
split — `0xF1F8` left bit 8 of the condition field spuriously fixed,
causing roughly half of all condition pairs (whichever share bit 8's
own value) to have an *earlier* row's mask/match pair silently
intercept a *later* condition's own opcode in the dispatch table's
linear scan. This was caught by this Release's own exhaustive
truth-table testing (the same discipline R0021's Bcc introduced) —
130 of the (initially 224 planned) truth-table checks failed on the
first build, in a pattern (failures clustering wherever two
conditions' own opcodes happened to collide under the wrong mask) that
directly pointed at the mask itself rather than any individual
condition's own formula. A first attempted fix (`0xF0F8`, wildcarding
the condition field entirely) was **also wrong** — appropriate only
for a hypothetical single-shared-row design this Release does not use
— and was itself caught by the same re-run before being corrected to
the true fix, `0xFFF8` (fix the entire condition field per row,
wildcard only the 3-bit register field). See `docs/README.md` and
`specs/scc_semantics.md` for the full account.

`tests/machine/test_cpu_scc.c` is a **new file** covering all sixteen
mnemonics (mirroring R0021's own Bcc bundling: one shared mechanism,
`resolve_scc`, each condition contributing only its own one-line
test), with the same exhaustive 16-combination-per-condition
truth-table rigor R0021 established — the discipline that caught this
Release's own mask bug in the first place.

---

# 3. Engineering Goal

Extend the opcode dispatch table with sixteen handlers that read the
CCR, evaluate their own fixed condition, and set the destination Dn's
own low byte to `0xFF` (true) or `0x00` (false) — preserving the upper
three bytes, touching no other register, no Memory, and no CCR bit at
all.

---

# 4. Scope

### Included

- Sixteen `AM_CPU_OPCODE_S<cc>_MASK`/`MATCH` constant pairs — public
  constants
- `resolve_scc` — one new private shared helper
- Sixteen new private handlers (`handle_st` through `handle_sle`)
- Sixteen new table rows in `k_opcode_table`
- Host-Side Automated Validation: `tests/machine/test_cpu_scc.c`, a
  new file with 20 `CHECK` call sites, including sixteen exhaustive
  16-combination truth tables (256 individual assertions)

### Excluded

- DBcc (shares Scc's own top nibble and opmode-11 slot, but with a
  distinct `11001` marker and a genuinely different decrement-and-
  branch effect — deferred to its own future Release, R0024)
- The full-EA (non-Dn-direct) form of Scc (`Scc <ea>` for memory
  destinations) — Dn-direct only, this project's own consistent
  posture since R0008
- Any other memory-addressing-mode form of anything
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0021 (frozen) — the sixteen condition values and their boolean
formulas (fourteen shared with Bcc directly; T and F are new to this
Release, Bcc's own reserved BRA/BSR slots), and the exhaustive
truth-table testing discipline that caught this Release's own mask
bug.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Ground-truth-verified via the Musashi 68000 core's own opcode table
  (`scc 8 . d 0101....11000...`), the same higher-rigor cross-check
  technique R0016 established for EOR's own ambiguity - used here
  specifically because an initial WebFetch-summarized source gave an
  internally inconsistent bit-layout that disagreed with independent
  derivation, and was correctly distrusted rather than taken at face
  value

---

# 7. Outputs

- Sixteen new table entries correctly decoding ST through SLE,
  including the masked-preserve partial-width store and the DBcc
  non-hazard exclusion
- `tests/machine/test_cpu_scc.c`: new file, 20 `CHECK` call sites
  (1210 total across all nineteen suites), including 256
  individually-verified N/Z/V/C-per-condition combinations
- All seventeen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- A corrected, precisely-documented `MASK` derivation for all sixteen
  Scc opcode constants, including an honest account of the two wrong
  values tried before the correct one was found

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add sixteen Scc opcode constant pairs)

src/machine/
    am_cpu.c      (add resolve_scc, 16 handlers, 16 table rows)

tests/machine/
    test_cpu_scc.c   (new file, 20 CHECK call sites)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and all seventeen other pre-R0023 test
files are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0023 is considered complete when:

- `aminds_machine` and all nineteen test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_scc` passes, including all sixteen
  exhaustive truth tables (256 individual N/Z/V/C combinations
  verified, zero exceptions);
- all seventeen other prior test suites continue to pass unchanged;
- `git diff --stat` on all seventeen other pre-R0023 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- the `MASK` derivation is confirmed correct by re-deriving it from
  the bit layout directly (not merely by the tests passing) - given
  this Release's own two prior wrong attempts, passing tests alone are
  treated as necessary but not sufficient without the hand re-
  derivation also matching.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0022's checks, `test_cpu_scc`'s suite (including 256
individually-printed and verified N/Z/V/C combinations across sixteen
truth tables), and the static allocation check — all passing (1210
total `CHECK` call sites). Given `SEQ D0` with `Z` set, `D0`'s low
byte becomes `0xFF`; with `Z` clear, `0x00`. Given `SGE D0` (a
condition R0023's own mask bug specifically broke during development)
with `N=1, V=1`, `D0`'s low byte correctly becomes `0xFF` (N==V,
condition holds) — and with `N=0, V=1`, correctly `0x00` (N!=V) - both
now correctly reaching `handle_sge` instead of being silently
intercepted by an earlier row.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_scc` (see Section 9)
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
  Target Not Applicable to this Release, per Section 11) — this
  Release's own Gate 4 caught and corrected a real mask-derivation bug
  before freeze, exactly the purpose this Gate exists to serve
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0022: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

DBcc (deferred to R0024). The full-EA form of Scc. Any other memory-
addressing-mode form of anything. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts,
DMA, bus arbitration, or cycle timing. No historical Amiga memory map.
No Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document, but strongly indicated: DBcc
(R0024), the last remaining condition-code-consuming mnemonic in the
Program Control family, combining a decrement-loop mechanism with the
same sixteen condition formulas this Release and R0021 both already
established. Its own `MASK` derivation must use the same corrected
"fix the full condition field per row, wildcard only the register"
shape this Release's own bug-fix established (`0xFFF8`-style, NOT the
`0xF0F8` shape briefly and incorrectly considered here) - a direct,
load-bearing lesson from this Release into the next one.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0022:

```
releases/
└── R0023_CPU_Program_Control_Scc/
    ├── R0023_CPU_Program_Control_Scc.md   (this document)
    ├── specs/
    │   ├── scc_semantics.md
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
