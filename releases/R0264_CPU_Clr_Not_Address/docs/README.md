# R0264 — Release-Specific Documentation

R0264 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: forty-two more rows, distinguished from CLR's/NOT's own
existing Dn-form rows purely by a mode-field value neither mnemonic
ever used before.

## Why this Release chose hardware fidelity over Musashi parity, and said so explicitly

It would have been easy, and defensible, to implement CLR's own memory
forms as a bare write — Musashi does exactly that, and every test this
project's own memory model can currently construct is unable to tell
the difference. Choosing the harder path (a genuine discarded read
before the write) only makes sense because of what this project
actually is: a historical Amiga preservation platform, where a real
programmer clearing a real chip register with `CLR` on real 1985
silicon genuinely triggered that register's own read side effects,
sometimes to their surprise. Reproducing that microcode fact is worth
doing even though it costs one extra memory access per CLR-to-memory
instruction and even though nothing in today's test suite can prove it
happened. What matters more than the immediate testability is that the
decision itself, and its own honest limits, are written down where a
future Release building the eventual memory-mapped I/O device model
can find them and finally close the gap.

## Why the read-before-write test doesn't claim more than it shows

A test that silently asserted "the read happens" without being able to
back that claim up empirically would be worse than no test at all — it
would look like proof where there is none. `test_clr_l_ai_read_
failure_leaves_cpu_and_memory_completely_unchanged` deliberately says,
in its own check message, exactly what this project's own memory model
can and cannot show: that SOME fallible operation blocks the write at
an invalid address (a real and valuable guarantee, shared with every
other read-modify-write handler in this codebase), while explicitly
declining to claim that this distinguishes "genuine read, then write"
from "a bare write that would have failed anyway." This is the kind of
disclosure the project has applied before (e.g. NOP's own unconfirmed
bus-cycle breakdown in R0004) — stating the limit of what's known
rather than letting a passing test imply more confidence than the
evidence supports.

## Why zero regression-test updates was worth double-checking, not just assuming

R0261 through R0263 each needed a nontrivial number of legacy-test
updates (21, 50, and 34 respectively) because their own new opcode
rows collided with adjacent-mnemonic "does not exist yet" assertions
written years earlier. CLR's and NOT's own new rows turned out to
collide with nothing. That result was not simply assumed on the
strength of a Gate 0 recommendation — an exhaustive grep across the
entire test tree for all forty-two new MATCH values was run before any
test code was written, specifically because R0263's own experience
(Gate 0 missing `test_cpu_eor.c` entirely) showed that a Gate 0
prediction, however careful, is not the same thing as a completed
check. Confirming a negative result this way costs little and avoids
repeating R0263's own discovery-after-the-fact pattern.

See `specs/clr_not_ea_semantics.md` for the full instruction-semantics
treatment.
