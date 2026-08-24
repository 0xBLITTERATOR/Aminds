# R0357 — Release-Specific Documentation

The overlay closes the Memory System milestone's three-release split:
the machine now performs the historical reset sequence end to end —
vectors fetched from the ROM image through the timed path, overlay
dismissed by software, RESET instruction re-asserting it.

## The pair remedy, and what it flushed out

ADR-0016's Gate 2 corrected the composed-suite remedy to a PAIR
(synthetic image + post-reset dismissal) because clearing the overlay
before the reset would be undone by it. Executing that remedy across
the four affected suites flushed out a real hidden coupling:
boundary_poll's two-machine determinism comparison only ever passed
because chip vector seeding incidentally erased an earlier phase's
leftovers. The suite now says what it means. Migrations that delete a
side effect find the tests that were leaning on it — R0355's
Address-Error discovery made the same point from another angle, and it
is worth keeping as a standing expectation for future decode changes.

## What the overlay is NOT

It is not a window-table row (it is a decode override consulted only
by the timed path), it is not visible to the storage sextet (U10 - so
tests can seed and observe the chip RAM the program cannot see), and
it is not yet wired to the CIAA PRA bit that flips it on real hardware
(node012E) - callers dismiss it directly, a disclosed bypass the CIA
milestone will retire.

## Gate 3 model deviation (rule 14)

Third window in a row: three consecutive 529s on the recorded Opus
subagent, tree verified untouched each time, main-session fallback on
claude-fable-5 (effort max). The pattern is environmental, not
architectural; the recommendation to retry the subagent first stands
for the next release that needs one.
