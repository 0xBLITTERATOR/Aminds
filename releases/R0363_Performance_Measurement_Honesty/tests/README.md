# R0363 — Test Strategy

No new test. The `timed68k` target's harness now reports its build
configuration alongside the performance ratio, verified by running it
in both configurations:

- Debug: "0.470x real Amiga speed on this host, built UNOPTIMISED
  (-O0, the CMake Debug default)" followed by the explanatory NOTE.
- Release: "2.477x real Amiga speed on this host, built optimised,
  NDEBUG", no NOTE.

All twenty timing assertions pass identically in both builds - the
model's behaviour is bit-identical, only the wall clock differs, which
is itself the point being made.
