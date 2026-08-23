# R0349 — Release-Specific Documentation

R0349 closes Table 8-12 and, with it, R0326 Sec 8.3's quarantine list.
Three things are worth keeping.

## A flag raised on meaning, settled by the code

R0326's quarantine held four cells. Three were flagged because they
broke a column pattern — a neighbour had `2n` where they had `n`, or a
printed `4n` where `4+n` was evidently meant. RTR was different: R0326
flagged it because the value could not be **true**. RTR must read at
least four words — the opcode, the CCR word, and two for the 32-bit
PC — so a printed `r = 2` is not a suspicious figure, it is an
impossible one.

That difference in the *kind* of flag turned out to determine how it
could be settled. A column-pattern flag can only be resolved against
the page image or by convention, because the argument is about what the
manual says. A semantic flag can be resolved against the implementation,
because the argument is about what the instruction must do — and
`handle_rtr` performs exactly the four reads R0326 predicted.

The corroboration goes further. Under the printed value the model would
perform **more** bus cycles than documented, which prefetch cannot
produce: prefetch raises the documented count above the real one, never
below. Under the registered 20(5/0), RTR shows the same −1 as RTS
16(4/0) and RTE 20(5/0) — its two structural siblings, measured in the
same run. That is three independent reasons pointing the same way.

## An asymmetry R0326 noticed, now explained rather than re-noted

R0326 saw that Table 8-12 prints MOVE to CCR as `12(1/0)` beside MOVE
to SR `12(2/0)`, called it odd, and decided the cell was possible enough
to roll out as printed with the asymmetry noted. That was a judgement
made without evidence either way — the honest position at the time.

Measuring all 24 forms supplies the evidence: MOVE to CCR matches this
model at **every one** of its twelve addressing modes; MOVE to SR is one
read higher at **every one** of its twelve. The split is perfectly
clean, which rules out a transcription slip — a typo does not land on
exactly one of two adjacent rows and all of its modes.

The explanation is behavioural. MOVE to SR can change the S and T bits,
so real hardware refills the prefetch queue afterwards; MOVE to CCR
touches only condition codes and has no reason to. The printed
asymmetry is recording a real hardware distinction. R0326's instinct to
leave it alone was right, and this batch can now say *why* instead of
repeating the observation.

## The campaign found a bug in the CPU model

MOVE from SR to memory documents `8(1/1)` — a read and a write, the
read-modify-write shape CLR shares. R0338 confirmed this model
implements that shape for CLR: `handle_clr_w_ai` performs a real read
into a variable named `discarded`, with a comment citing real hardware
for why the read must happen even though the value is thrown away.

`handle_move_sr_dest_*` do not. All seven memory forms write without
reading first.

So two handlers in this codebase, documenting the identical bus shape,
behave differently — and only the timing campaign's instrumented
cross-check would have surfaced it, because nothing else compares a
handler's real bus traffic against what the manual says it should be.
That is a side benefit of the campaign worth naming: it is a
differential test of the CPU implementation against Section 8, not only
a data-attachment exercise.

It is recorded as S-4 with its own exception entry and its own helper —
folding it into S-1's prefetch wording would have put a false cause in
the permanent record — and deliberately **not** repaired. Making the
handlers consistent is CPU-architecture work, outside a data batch's
scope, and it goes to the gaps registry the same way Scc's missing
memory forms did at R0341.

## Postscript: two placement errors, both caught by tests

TRAPV's publish landed on the trap path when the documented row is the
no-trap cost. And CHK's — placed before a shared helper's tail call,
which looked right for both outcomes — was refuted by a frozen R0326-era
test asserting the CPU is byte-for-byte unchanged on CHK's *failure*
path. `last_instruction_timing` is part of `am_cpu_t`, so an early
publish breaks that invariant.

Neither would have been found by reading the code carefully; both were
found by running it. That is the second time a frozen whole-struct
comparison has caught a publication-placement mistake in this campaign,
and it is the argument for their maintenance cost.
