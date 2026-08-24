# R0365 — Release-Specific Documentation

## What the gate was for

Two independent reviews, the second blind and prototyping. Both said
PASS WITH CONDITIONS, and the architecture stood. What did not stand
was four of my own claims — and the pattern in them is worth more than
the fix.

**I measured the wrong thing and concluded from it.** The ADR said the
memory path costs 3.1 ns per opcode fetch and therefore "is not the
problem". That measurement was taken with no bus attached. With the bus
attached — the only way the machine actually runs — it is **10.4 ns**.
The linear scan was still the problem and removing it was still right,
but the fetch was never eliminated as a candidate; it was mis-measured,
and it becomes ~90% of the cost the instant the scan is gone. A number
measured in a posture the system never occupies is not evidence.

**I published a ratio without its workload, one release after building
the machinery to stop exactly that.** R0363 exists because a
performance figure without its build configuration is an anecdote. My
"~70x" came from R0362's delay loop, which uses `SUBQ` (row 767) and
`BNE` (row 1,341) — the two deepest hot rows in the table, the most
scan-favourable-to-my-argument workload the repository contains. The
measured figure is **16.8x on that guest**; a MOVE-heavy mix gains
less. The discipline was one release old and I did not apply it to
myself.

**I named the wrong ADR as amended.** The decision actually in force
was ADR-0017 Decision 6 — written the same week, ratified in writing.
Amending only ADR-0007 would have let one approval do two jobs
silently: the U16 shape a previous Gate 2 already caught in this
project.

**And I argued §15.6 while the boundary being crossed was §16.3.** The
index is genuinely not machine state, and the reviews agreed. But it is
the machine model's **first file-scope mutable object** — verified,
there were zero — and §16.3 names global mutable state by phrase. The
defence exists and is good; I simply had not made it.

## The measurement that settles "the most efficient and modern possible"

After the index:

```
indexed dispatch of an unimplemented opcode : 11.04 ns
am_memory_read16 through the bus-charged path: 10.40 ns
  => the dispatch mechanism itself:            ~0.6 ns
```

Dispatch is now **about 5% of per-instruction cost, and the bus-charged
opcode fetch about 90%**. Threaded dispatch would attack a fraction of
0.6 ns; a JIT cannot skip the fetch at all, because ADR-0015 requires
every access to charge the bus and that charging *is* the 10.4 ns.

So the honest completion of the answer Francesco asked for: a direct
index is the fastest possible **decode** — there is nothing below one
load — and after it, **dispatch has stopped being where the time goes**.
The next performance question this project faces is a bus question.

## The proof that mattered more than the speed

`k_opcode_table` is byte-identical. Every one of the 65,536 opcodes
dispatches to the same handler, returns the same status, and leaves
the same bytes in `am_cpu_t` and in all three storage windows. R0362's
timed guest runs 26,916,013 instructions and 134,782,605 colour clocks
— **bit-identical** before and after.

And the tests were written before the implementation existed, then
deliberately broken three ways to prove they could fail. The mutant
worth remembering: a row with `match` bits outside its `mask` is dead
code under a linear scan and **live dispatch** under an index. Zero
such rows exist today. Without the guard ADR-0018 Decision 6 requires,
the first one added would have silently implemented an illegal opcode —
and nothing in the suite would have noticed.
