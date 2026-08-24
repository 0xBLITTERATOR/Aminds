# R0361 — Test Strategy

New suite `tests/machine/test_cpu_move_matrix.c` (1,656 lines):

1. **The 280-cell sweep** — every legal cell executes, lands the right
   value at the right effective address, advances pc by
   `2 + ext(src) + ext(dst)`, and publishes EXACT (279) or UNAVAILABLE
   (1, the quarantined cell). The 8 illegal byte-size An-source cells
   still return NOT_IMPLEMENTED with the CPU unchanged.
2. **H-EA1's untested combinations** — `MOVE.L -(An),(An)`,
   `MOVE.L (An)+,-(An)`, `MOVE.L -(An),-(An)` same register, and
   memfault-armed destination failures with consuming sources at both
   `(An)+` and `-(An)`.
3. **The field-order trap** — the destination register is bits 11-9,
   the source is bits 2-0.
4. Masked-preserve and widen-for-flags-only at byte and word.
5. `(xxx).W` sign extension; the byte immediate's full extension word.
6. Address Error on an odd destination, asserting the pushed PC.
7. The three timing cross-checks (62/62 frozen MOVE constants, 24/24
   MOVEA, 215/216 additive invariant with a one-entry exception list
   that the test asserts *is* the quarantined cell) and the
   whole-table disjointness assertion.

Extended: `test_cpu_move.c` (six frozen assertions rewritten in place,
positively, R0345 precedent), `test_cpu_timing_move.c` (the
UNAVAILABLE assertion), `test_cpu_timing_access_count.c`
(`test_match_rows_r0361`, the `--wrap` batch).

Independent Gate 4 verification, run in the orchestrating session
rather than trusted from the report: clean from-scratch build, 0
warnings; `verify` 119/119, 25,336 checks, 0 failures; a full 65,536-
opcode disjointness scan finding 0 opcodes matched by more than one
row; 280 rows on the generic handler with exactly 1 ungated; 0 MOVEA
encodings captured; both R0359 binaries byte-identical to golden with
0 undecoded instructions.
