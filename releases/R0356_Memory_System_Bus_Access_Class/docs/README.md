# R0356 — Release-Specific Documentation

One enum, one conditional, one table column — and three things worth
keeping.

## The expiry trail worked again

R0355 asserted 3 CCK for odd-slot ROM and CIA cycles and named, in the
assertion messages themselves, the exact release that would change
them. R0356 changed them, kept the R0355 wording beneath the update,
and added the two ARBITRATED pins (chip, custom registers) beside them
so the class boundary is visible as a four-way matrix in one test.
This is R0326's quarantine discipline doing its job a second time:
scheduled expiries are cheap to write and easy to ignore, and the
record only has value because the arriving release honoured it.

## U5 is observable at the machine level, and now pinned there

The union's most consequential condition — UNCONDITIONED grants count
in `cpu_word_cycles` — is not an accounting nicety. The instruction
boundary charges `published_n/2 − 2·granted_word_cycles`; a
non-counting class leaves `granted` at zero and charges the remainder
on top of the cycle's own two CCK. The new machine-level test executes
NOP fetched FROM ROM and asserts the step costs 2 CCK, not 4 — the
double-charge defect expressed as a single number.

## H-M7 now has an observable

The custom-register window is ARBITRATED by inference (node0005
addresses only chip/slow/ROM/fast — ADR-0016 C8), not by source text.
That inference is now pinned by a test that will FAIL if the Custom
Chipset milestone's real sources prove the window unconditioned — the
correct way for a labelled inference to wait: with an alarm attached,
not a comment.

## Gate 3 model deviation (rule 14)

Three consecutive 529 Overloaded terminations on the recorded Opus
subagent (the third after 46 tool calls of reading, tree verified
untouched each time) confirmed unavailability for the window; the
release fell back to main-session implementation on claude-fable-5
(effort max), per the plan recorded at R0355's deviation. Two releases,
two windows, same transient cause — R0357 retries the subagent first,
same as this release did.
