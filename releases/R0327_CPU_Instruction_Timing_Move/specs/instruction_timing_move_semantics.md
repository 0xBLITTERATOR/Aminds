# Technical Specification — Batch B1: MOVE/MOVEA Timing Data
Release: R0327_CPU_Instruction_Timing_Move
Authority: ADR-0014 (Accepted, R0326) — this specification introduces
no new decision; it applies ADR-0014's already-Accepted contract to a
named set of rows.

## 1. Objective

Attach real, EXACT timing data (per ADR-0014's `am_cpu_instruction_timing_t`
mechanism) to every MOVE.B/W/L and MOVEA.W/L dispatch row not already
attached by R0326, and prove the attachment correct by two independent
means: transcription cross-check and actual-bus-cycle cross-check.

## 2. Exact scope: the 76 rows

All handlers whose name matches `handle_move_[bwl]_*` or
`handle_movea_[wl]_*`, EXCLUDING `handle_move_l_dn_ai` and
`handle_move_w_ai_dn` (R0326's own proof-set forms, already attached).
Verified count: 78 total handlers in this shape, minus 2 already
attached = 76.

| Family | Count | Table |
|---|---|---|
| MOVEA.L (12 source modes → An) | 12 | 8-3 |
| MOVEA.W (12 source modes → An) | 12 | 8-2 |
| MOVE.B (18 forms: Dn↔8 memory modes, both directions, plus imm/pcdi/pcix as read-only sources) | 18 | 8-2 |
| MOVE.W (18 forms, minus `ai_dn` already done) | 17 | 8-2 |
| MOVE.L (18 forms, minus `dn_ai` already done) | 17 | 8-3 |
| **Total** | **76** | |

No handler in this codebase implements `An` register-direct as a MOVE
(not MOVEA) source or destination with a non-`An` partner — that table
cell exists in the printed source but has no corresponding dispatch
row, so there is nothing to attach for it. MOVEA's own `An→An` form
(`handle_movea_w_an` / `handle_movea_l_an`) is the only place `An`
direct appears in this batch's scope, matching the addressing-mode
surface this codebase has actually implemented for MOVE/MOVEA to date.

## 3. Cell lookup

For every non-`movea` handler, the handler name encodes
`handle_move_<size>_<source-suffix>_<dest-suffix>` (source, then
destination — matching MC68000 assembly operand order). For `movea`
handlers, the destination is always the implicit `An` register; the
suffix names only the source.

Suffix → Table 8-2/8-3 column/row name:

| Suffix | Addressing mode |
|---|---|
| `dn` | Dn |
| `an` | An |
| `ai` | (An) |
| `pi` | (An)+ |
| `pd` | −(An) |
| `di` | (d16,An) |
| `ix` | (d8,An,Xn) |
| `aw` | (xxx).W |
| `al` | (xxx).L |
| `imm` | #\<data\> |
| `pcdi` | (d16,PC) |
| `pcix` | (d8,PC,Xn) |

The cell is `Table[size in {b,w} ? 8-2 : 8-3][source-suffix's mode as
row][dest-suffix's mode as column]` (for MOVE forms) or `Table[...][
source-suffix's mode as row]["An" as column]` (for MOVEA forms).

## 4. Double-entry verification (Manifest Sec 6.4)

All 76 cells were derived twice, independently:

1. A hand-typed Python dictionary of Tables 8-2/8-3, keyed by row name,
   built directly from this specification's own Section 3 table shape.
2. A regex parse of the SAME markdown table text in
   `releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md`
   (finding F-10), via a code path that never touches the hand-typed
   dictionary.

The two passes were diffed against each other before either was used to
generate any implementation or test code. **Result: zero disagreements
across all 76 rows.** This double-entry pass is the batch's own
independent verification, in addition to (not instead of) the test
suite's own separately-written expected values (Section 5).

## 5. Test suite requirements

- `tests/machine/test_cpu_timing_move.c`: one exposure test per form
  (76 forms, 152 checks — execute-succeeds plus timing-matches per
  form), with the expected `n(r/w)` written directly in each test's own
  comment, citing table/row/column, transcribed independently of the
  implementation constants in `am_cpu.c`.
- `tests/machine/test_cpu_timing_access_count.c`, extended: a
  representative sample of at least one form per addressing-mode family
  (12 families) in both directions where the family has one, plus
  MOVEA, using the existing `--wrap` instrument and `expect_match`
  helper (no new documented-value transcription needed here — this
  suite compares actual bus cycles against what the CPU itself
  published, which the exposure suite already independently verified).
  21 forms chosen (Section 9 of this file, "Chosen access-count
  sample").

## 6. Opcode construction convention (test-file-local, not normative)

Both new/extended test files use: register 0 (`D0`/`A0`) for whichever
side of a form needs an effective-address base register or a plain
register-direct value on the "addressing mode" side; register 1
(`D1`/`A1`, or `A1` alone for MOVEA's destination) for the `Dn`-direct
or MOVEA-destination side. An index register inside a `(d8,An,Xn)`
extension word is always `D0`, a field independent of the opcode's own
register selectors. Base address `0x100`, absolute address `0x200` —
both even, both well inside the interim 1024-byte store
(`AM_MEMORY_INTERIM_SIZE`), with room for every access size in either
direction including predecrement's `An−4` and postincrement's `An+4`.
None of these values are timing-significant; only the addressing-mode
SHAPE they exercise is. Value correctness (the data actually moved) and
`pc` advancement are already fully covered by the frozen
`test_cpu_move.c` and are not re-tested here.

## 7. Error contract

Unchanged from ADR-0014. No new `am_status_t` value; no new failure
path; publication remains an unconditional store on the success path
only.

## 8. Chosen access-count sample

`move_b_dn_dn`, `move_b_ai_dn`, `move_b_dn_ai` (register-direct and
`(An)`, both directions); `move_w_pi_dn`/`dn_pi` and
`move_w_pd_dn`/`dn_pd` (postincrement/predecrement, both directions);
`move_l_di_dn`/`dn_di` and `move_l_ix_dn`/`dn_ix` (displacement and
indexed, both directions); `move_b_aw_dn` (absolute short); `move_l_al_dn`
(absolute long, exercising the two-extension-word split);
`move_w_imm_dn` and `move_l_imm_dn` (immediate, one and two extension
words); `move_b_pcdi_dn` and `move_w_pcix_dn` (PC-relative); plus
`movea_l_ai`, `movea_w_an`, `movea_l_aw`, `movea_w_imm` (MOVEA across
four representative source modes). 21 forms in total, covering all
twelve addressing-mode families.

## 9. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
