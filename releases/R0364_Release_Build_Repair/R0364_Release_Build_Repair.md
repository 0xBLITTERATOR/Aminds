# Release R0364
## Release Build Repair

**Release ID:** R0364 · **Status:** FROZEN (Gate 5, 2026-08-24)
**Manifest** 1.3 · **Roadmap** 1.3
**Authority:** found by both independent Gate 2 reviews of ADR-0018,
which needed a Release build to measure on and could not produce one.

# 1. The defect

`cmake -S . -B build -DCMAKE_BUILD_TYPE=Release` did not compile on a
pristine tree:

```
tests/machine/test_cpu_move_matrix.c:1396:13: error: 'strncpy' output may be
  truncated copying 63 bytes from a string of length 63
  [-Werror=stringop-truncation]
```

GCC 14 at `-O3` cannot see, through `sscanf`'s `%63s`, that the source
string is already bounded to 63 characters, so it rejects the `strncpy`
form under `-Werror`.

# 2. Why it survived R0361

`verify` — the project's mandatory gate — builds `Debug`, which
`CMakeLists.txt` line 12 selects when no build type is given. The
warning only fires at `-O3`. So R0361 was fully verified, 119/119, with
a Release build that did not exist.

**This is the second time in three releases that the Debug default has
hidden something.** R0363 found it hiding a 5.3x performance figure;
R0364 finds it hiding a broken build. The decision R0363 left open for
Francesco — whether this repository should keep defaulting to `Debug` —
now has a second piece of evidence behind it.

# 3. The fix

One site. The parse has already bounded the string; the copy is now a
`memcpy` of that measured length, with an explicit (unreachable)
length guard so the bound is stated rather than assumed. The comment
records why the obvious `strncpy` form is not used.

# 4. Scope

Deliberately its own release rather than folded into R0365's dispatch
work: a pre-existing build defect and a new architecture are two
different things, and §6.5 says so. R0365 needs this fixed to measure
at all, which is why it comes first.

# 5. Gate trail

Gate 0/1: this document. Gate 2: N/A (no new mechanism, one statement
changed). Gate 3: main session. Gate 4: Release build compiles clean
and passes 119/119; `verify` (Debug) unchanged at 119/119. Gate 5:
frozen 2026-08-24. Target: N/A.
