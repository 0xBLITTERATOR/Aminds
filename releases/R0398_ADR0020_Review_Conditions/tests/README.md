# R0398 — Tests

Two added to `test_timing_master_clock.c`:

- **an out-of-range `video_standard` in a caller-supplied profile** -
  refused, machine not initialized, `profile` NULL, step and reset both
  refusing, and a retry with a valid profile composing normally. This is
  the test that kills the mutant which survived the entire suite, and
  **the kill was verified** by re-introducing the mutant and watching it
  fail on exactly this assertion.
- **a NULL machine** on the profile entry point.
