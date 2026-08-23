# R0351 — Release-Specific Documentation

R0351 is the instruction-timing data rollout's last batch. Three things
are worth keeping.

## A decision ADR-0014 left open, on purpose

Most of this campaign has been execution: read a table, verify the
handlers, attach the cells. This batch had an actual choice to make, and
ADR-0014 wrote it into Decision 5 twenty-five Releases earlier —
MULS/MULU sit in Class M *"unless their batch adopts the documented
exact formula"*.

The clause is doing real work. It says: do not default to the maximum
just because the cell is starred; look at whether the source gives you
something better, and if it does, take it. F-10 does give it, in full,
for both mnemonics — MULU counts ones, MULS counts 10/01 patterns in
the source concatenated with a zero. Nothing has to be guessed, so
Manifest Sec 6.4 raises no objection and Sec 7.3's priority order
decides: Historical Fidelity first, publish `EXACT`.

The discipline shows in what was *not* extended. DIVU and DIVS carry the
same star and reach the same shared helper, and it would have been easy
to give them the same treatment. The source offers them no formula —
only "less than 10% difference between the best- and worst-case
timings" — so they stay `MAXIMUM`. A batch that adopts a documented
formula where one exists and refuses to invent one where it does not is
applying the same rule in both directions.

## Two counting rules that had to agree, and do

A documented formula and a documented maximum are two descriptions of
the same instruction, so they have to reconcile or one reading is wrong.
They reconcile exactly: MULU's worst case is `$FFFF`, sixteen ones,
giving 38+32 = 70. MULS's worst case is `$5555` — the source names it —
giving sixteen alternations and the same 70. Both land on the printed
starred cell, from rules that count entirely different things.

The suite asserts the cross values too: MULU at `$5555` is 54, MULS at
`$FFFF` is 40. Without those, two formulas that happened to agree
everywhere would have passed as easily as two that are genuinely
distinct. With them, the rules are shown to be different functions that
coincide only where the table says they should.

## The placeholder retires with nowhere to go

Since R0326 this campaign has always kept one deliberately un-attached
opcode as a live demonstration that the row gate really masks missing
data — a test that could only exist while the rollout was incomplete.
It moved six times: `MOVE.L (An),Dn`, `CLR.W`, `TST.W`, `ASL.W (An)`,
`CMPM.W`, `MULU.W (An)`. R0348 chose the last one deliberately for
longevity, so that this hop would be the final one.

It was. There is no seventh placeholder because 1164 of 1164 rows now
publish.

The tests were rewritten rather than retargeted, following R0345's
precedent: when a test's *subject* changes state, the assertion follows
it. The one worth quoting is the access-count test, which used to
measure a form and deliberately assert nothing about a documented cell
because none existed — and now compares the measurement against one.
That is the whole campaign in a single changed line.

The trapped-form test got the better of the two rewrites. Its old
assertion — that a gated-0 row's central publication stays masked —
cannot be exercised any more. Its new one is a fact worth protecting
permanently: an execution consumed by an Address Error publishes the
**entry's** cost, not the instruction's, which is why every handler in
this codebase leaves its publish off the trapped path. That invariant
outlives the rollout that prompted the test.

## What the campaign leaves behind

Twenty-five data batches, 1164 rows, `include/aminds/am_cpu.h` untouched
at every one of them. Five numbered conventions, fourteen Class P
entries, four disclosed simplifications — and two genuine
CPU-implementation gaps the instrumented cross-check surfaced along the
way (Scc's missing memory forms at R0341, and S-4's missing
read-modify-write read at R0349), both recorded for the CPU Architecture
milestone rather than quietly patched here.

What remains in Machine Timing is not data. ADR-0015 must decide the
timed bus path, and that is architectural work requiring Francesco's
approval.
