# R0391 — Tests

One check added, three rewritten.

**Added:** `tests/check_move_matrix_derivation.py`, wired into
`verify`. It carries the transcription of both page images and
reconstructs all 216 printed cells from the source - the 192 matrix
cells plus the 24 MOVEA constants that hold the `An` column.

**Rewritten**, each to assert the new true state rather than be
weakened: `test_cpu_timing_move.c` (UNAVAILABLE to EXACT 32(5/2)),
`test_cpu_move_matrix.c` (279+1 to 280+0, and one withheld cell to one
verified violation), `test_cpu_dispatch_index.c` (one gated row to
zero, with the condition that would bring the test back to life).
