# R0362 — Source Changes

No machine-model changes at all. This release reads the model's clock;
it does not alter it.

- `tests/execution/rulez.c` — the timed guest.
- `tests/execution/am68k_timed_check.c` — the checking harness.
- `CMakeLists.txt` — the `am68k_timed_check` host tool, the guest build
  command, and the `timed68k` target.

Zero-diff: `src/**`, `include/**`, `tests/machine/**`, every other
release folder.
