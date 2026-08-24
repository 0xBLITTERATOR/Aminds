# R0366 — Release-Specific Documentation

## A trap worth removing before anyone can fall in it

R0365's invariant was real and I checked it carefully: dispatch
requires `initialized`, and only `am_cpu_init` sets it, so the index is
always built. What that reasoning missed is that `initialized` is a
byte in a struct, and a savestate restore is a byte copy. The invariant
holds for every path that exists **today** and fails for the first path
somebody adds tomorrow.

The failure mode is what makes it worth fixing now rather than later:
the machine would not crash, would not report an error, and would not
behave oddly. It would run, and report **every single instruction as
not implemented**, with the CPU dutifully untouched each time. A
correct-looking answer to every question. That is the most expensive
kind of defect to find, and it cost one branch to make impossible.

## The measurement that made it easy

The obvious objection to checking a precondition in the hottest
function in the project is cost. Measured over 26.9 million
instructions: **0.773 s before, 0.755 s after** — the difference is
run-to-run noise, and it fell on the favourable side. A load of a
static that is 1 for the entire life of the process predicts perfectly;
the branch is free.

So the trade everyone expects here — safety versus speed — did not
exist. That is worth recording, because the *assumption* that it exists
is why preconditions get left unchecked.

## The test that can only work alone

A static guard cannot be un-set, so the hole is invisible to any
process that has already called `am_cpu_init` once. The test therefore
had to be its own binary containing exactly one test — and its value
depends entirely on that staying true. A future author adding a second
test to that file, one that happens to call `am_cpu_init` first, would
disarm it completely and see nothing but green.

That constraint is written in the file's own header and in the CMake
comment beside the target, because a test whose correctness depends on
what is *absent* from it needs to say so where someone about to add
something will read it.
