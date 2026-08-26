# R0401 — Source Changes

- `src/machine/am_cpu.c` — five comment sites; figures replaced by a
  reference to the one place that asserts them, plus a `_Static_assert`
  for the row-count cap. **One site preserved as a historical citation**
  and marked so.
- `src/bootstrap/amcheck.c` — rewritten. Reports computed figures
  instead of a release string that was stale for 400 releases.
- `CMakeLists.txt` — `amcheck` links the model; the oracle disclosure;
  the COMMENT enumeration replaced.

**No dispatch row, handler or assertion changed.** Machine behaviour is
untouched.
