# R0394 — Tests

Three sites updated in `test_timing_master_clock.c` (the removed macro),
and two tests added:

- **an NTSC machine composes end to end** - the test that could not be
  written before, asserting the difference reaches
  `am_timing_lines_per_frame` through the COMPOSED machine rather than
  the clock's own unit boundary;
- **a NULL profile is refused**, never defaulted, and leaves the machine
  untouched.
