# R0361 — Technical Specification: MOVE over the Layer

Binding on Gate 3. Read `effective_address_layer.md` first.

## 1. The handler

One handler for all 280 legal cells. It decodes size, source
mode/reg and destination reg/mode from the opcode (layer spec §2),
calls `ea_read` at `ext_pc = pc + 2`, then `ea_write` at
`ext_pc = pc + 2 + src_ext_bytes`, sets flags, advances pc, publishes.

Order, normative:
1. `ea_read` source. On non-AM_OK → return it, cpu untouched. On
   `trapped` → return AM_OK, publish nothing.
2. `ea_write` destination. Same two early returns; the source's side
   effect stays committed (layer spec §6).
3. Flags: N/Z from the moved value at its own width, V and C cleared,
   X untouched.
4. `pc += 2 + src_ext + dst_ext`.
5. `timing_publish_cell(EXACT, &table[class][src][dst])` — exactly
   once, on the success path only.

## 2. Dispatch rows

280 rows, generated ONCE by `tools/gen_move_rows.py` and committed as
ordinary source, expressed in terms of the **retained** 62 public
`AM_CPU_OPCODE_MOVE_*` constants where those exist and new constants
of the same shape where they do not. Placed at the FRONT of
`k_opcode_table`. Every row `publishes_timing = 1` except the one in §5.

A new test asserts **disjointness over the whole table**: no two rows
match the same 16-bit opcode. This must land before the rows are
reordered.

## 3. Timing tables

`k_timing_move_bw[12][8]` and `k_timing_move_l[12][8]`, indexed by the
canonical EA index. Values from `docs/timing_tables_evidence.md`.

Three test-enforced cross-checks (ADR-0017 D7): equality with the 62
frozen MOVE constants; equality with MOVEA's 24 constants on the `An`
column; and the additive invariant
`n = 4 + s[src] + d[dst]`, `r = 1 + sr[src] + dext[dst]`,
`w ∈ {0,1,2}`, with an exception list of exactly one entry (§5).

**`d[-(An)] ≠ s[-(An)]`** — a destination predecrement is charged as
`(An)`. Do not collapse the two vectors.

## 4. The migration

- Retire the 62 handlers; **retain the 62 public opcode constants**.
- Rewrite in place, positively, the six frozen assertions that become
  false: `test_move_w_{ai,pi,pd}_dn_does_not_misdecode_an_direct_source_shape`
  (0x3008) and `test_move_{l,w,b}_dn_ai_does_not_misdecode_memory_to_memory_shaped_opcode`
  (0x2090, 0x3090, 0x1090). Keep each original comment and append the
  R0361 update beneath it (R0345 precedent). Never delete.
- Every other MOVE assertion must pass unchanged. If one does not, that
  is a defect in the layer, not a migration item.

## 5. The quarantined cell

`MOVE.L (d16,PC),(xxx).L` (opcode 0x23FA family): its row carries
`publishes_timing = 0`, so the dispatcher publishes UNAVAILABLE. No
timing value is written for it. A test asserts exactly this, citing
ADR-0014 Decision 5 and F-10.

## 6. Acceptance tests

1. **The 280-cell sweep:** every legal cell executes (never
   NOT_IMPLEMENTED), publishes EXACT (except §5, UNAVAILABLE), and
   advances pc by `2 + ext(src) + ext(dst)`.
2. **H-EA1's untested combinations:** `MOVE.L -(An),(An)`,
   `MOVE.L (An)+,-(An)`, `MOVE.L -(An),-(An)` same register, plus a
   destination-write failure (memfault-armed) with a consuming source
   at each of `(An)+` and `-(An)`.
3. **The field-order trap:** a cell whose source and destination
   registers differ, asserting the destination is bits 11-9.
4. **Masked-preserve and widen-for-flags-only** at byte and word.
5. **`(xxx).W` sign extension** and the byte immediate's full word.
6. **Address Error** on an odd destination, asserting the pushed PC is
   the instruction's own (layer spec §9).
7. The three timing cross-checks and the disjointness assertion.
8. `--wrap` access-count batch: every source mode, every destination
   mode, both memory-to-memory extremes.

## 7. Documentation inventory (the named list ADR-0017 requires)

Each item must appear in the layer's or handler's comments, with its
Release cited, and be pinned by a test:

| Finding | Origin | Lives in |
|---|---|---|
| A7 ±2 byte exception, both directions, and why two helpers | R0031/R0035 | layer §4 |
| PC-relative base = extension-word address + Musashi cross-check | R0053 | layer §4 |
| Widen-for-flags-only; stored value NOT sign-extended | R0009 | layer §8 |
| Masked-preserve on partial-width `Dn` writes | R0009 | layer §7 |
| Brief-extension-word layout and index sign-extension | R0041 | layer §4 |
| `(xxx).W` sign extension | **R0045** (corrected at Gate 4 from R0053, which introduced the same sign-extension for the PC-relative *displacement*; the code comment cites both) | layer §4 |
| Source-before-destination extension ordering | R0360 | layer §3 |
| Value-before-decrement (`MOVE.L An,-(An)`) | R0360 | layer §6 |
| Per-operand commit (`MOVE.L (An)+,(An)+`) | R0360 | layer §6 |
| The `out_trapped` three-line pattern | ADR-0011 | layer §5 |

The ~14 frozen `specs/*.md` the retired handlers cite are NOT edited
(§11.2); the layer's comments carry forward references to them.

## 8. Zero-diff for Gate 4

Expected non-empty: `include/aminds/am_cpu.h`, `src/machine/am_cpu.c`,
`tools/gen_move_rows.py` (new), `tests/machine/test_cpu_move.c`,
`tests/machine/test_cpu_timing_move.c`,
`tests/machine/test_cpu_timing_access_count.c`, a new
`tests/machine/test_cpu_move_matrix.c`, `CMakeLists.txt` (the new
suite only). Zero-diff: `am_memory.*`, `am_bus.*`, `am_timing.*`,
`am_chipset.*`, `am_machine.*`, `am_status.h`, `src/hal/**`,
`src/bootstrap/**`, `tests/execution/**`, every other release folder.
