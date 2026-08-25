# R0379 — Tests

One §24.2 redefinition, named in the release document:
`expect_move_from_sr_missing_read` asserted the deviation X-P14 and now
asserts equality, in place and positively.

No test was added. The behaviour this release fixes was already covered
by R0349's own access-count assertions — they were pinning the defect
rather than the correctness, which is exactly what a registered
deviation is for.
