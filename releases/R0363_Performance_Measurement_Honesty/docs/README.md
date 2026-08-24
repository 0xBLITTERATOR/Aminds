# R0363 — Release-Specific Documentation

## A number that answered the wrong question

R0362 reported, accurately, that this host ran the model at 0.469x real
Amiga speed. Every digit was correct and the conclusion a reader would
draw from it was wrong, because the measurement was taken on a build
compiled with no optimisation — which is what this repository selects
by default.

The corrected figure is **2.477x**, and the correction is larger than
the thing being measured: 5.3x from the compiler alone, confirmed at
5.1x on an unrelated workload.

The lesson is not "remember to build with -O2". It is that **a
performance number without its build configuration is not a
measurement, it is an anecdote** — and this project's whole discipline
is built on the difference. The fix is therefore not a note in a
document that someone might read; it is code, in the harness, that
cannot emit the ratio without emitting the configuration beside it.

## Why the number is still only half an answer

Two things remain honestly unknown, and saying so is more useful than
a reassuring figure:

**The Raspberry Pi 4 is the reference target and nobody has measured
it.** Everything here is a development host. The target's figure is
Francesco's to obtain, on hardware only he touches.

**The machine is a quarter built.** A CPU, a clock, a bus and a memory
map run at 2.477x. Chipset DMA, video, audio and the blitter are not
written yet, and they will spend that headroom. The right reading of
2.477x is "comfortable today, re-measure as the machine grows", not
"performance is solved".

## The optimisation deliberately not done

The dispatcher scans up to 1,394 rows linearly per instruction, and the
timed guest's own two instructions sit at rows 767 and 1,341. A
first-nibble index would remove that cost almost entirely.

It stays undone on purpose. §7.3 ranks Performance fifth of six;
nothing is currently too slow; and R0361's Gate 2 already disclosed and
accepted this exact cost when it moved MOVE's rows to the front. What
R0363 adds is the measurement, on the record, so that the day it does
matter the work starts from a number instead of a suspicion.
