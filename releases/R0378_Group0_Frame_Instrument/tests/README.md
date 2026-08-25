# R0378 — Tests

No test is added to `verify`. The instrument runs outside it, because
the corpus is ~138 MB of third-party data deliberately not committed.

Reading its output: the SSW's defined and undefined bits are **always**
reported on separate lines. A run that shows the instruction register,
the program counter and the undefined SSW bits differing in 100% of
cases is showing the expected, deliberate, manual-grounded state of the
model — not a regression.
