# R0363 — Technical Specification

## 1. Build-configuration detection

`tests/execution/am68k_timed_check.c` derives its configuration from
the compiler rather than being told:

- `__OPTIMIZE__` — defined by GCC and Clang at `-O1` and above.
- `NDEBUG` — defined by CMake's `Release` and `RelWithDebInfo`.

Three reported states: `UNOPTIMISED (-O0, the CMake Debug default)`,
`optimised`, `optimised, NDEBUG`.

## 2. Reporting rule

The Amiga-time-to-wall-clock ratio is printed on the same line as the
configuration that produced it, always. When the build is unoptimised
an explicit NOTE follows, naming `-DCMAKE_BUILD_TYPE=Release` as the
way to obtain a figure that means something about Aminds.

The ratio remains REPORTED, never asserted: it is a property of the
host and the build, not of the machine model, and a test that failed on
it would fail for reasons that have nothing to do with historical
fidelity.

## 3. Zero-diff

Expected non-empty: `tests/execution/am68k_timed_check.c`, this release
folder, the milestone state file. Zero-diff: the entire machine model,
`CMakeLists.txt`, every test suite, every other release folder.
