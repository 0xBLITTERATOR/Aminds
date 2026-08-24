# R0359 — Source Changes

Zero changes to the machine model - the point of the release.

- tests/execution/** (new): link.ld, crt0.s, smoke.s,
  cpu_test_suite.c, runtime68k.c, am68k_host_run.c, the two goldens.
- CMakeLists.txt: the guarded R0359 block (am68k_host_run built
  unconditionally; the two guest images and the execution68k target
  defined only when an m68k cross compiler is found).

Zero-diff: src/machine/**, include/aminds/**, src/hal/**,
src/bootstrap/**, tests/machine/**, every other release folder.
(The decoder extension this Release's audit required is R0360's, in
its own frozen Release.)
