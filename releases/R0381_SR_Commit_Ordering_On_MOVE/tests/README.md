# R0381 — Tests

**None added, none changed.** There is no behaviour change to test.

Worth recording: nothing in `verify` could have caught this, and nothing
should have. The divergence is only observable when an access faults,
and what it concerns - condition-code state at a group-0 fault - the
manual does not specify at all.
