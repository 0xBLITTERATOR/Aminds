# R0340 — Release-Specific Documentation

R0340 is batch B8's own third slice, Table 8-6's "TAS" row — the first
Release in the entire Machine Timing campaign whose central act was
not composing a formula and confirming a match, but discovering,
confirming, and disclosing a genuine mismatch between documented
historical timing and this model's own simplified bus behaviour.

## Why this Release didn't just pattern-match

By R0340, eight prior batches had established a comfortable rhythm for
single-operand and near-single-operand mnemonics: read the printed
`Register`/`Memory` row, compose the `Memory` column with Table 8-1,
verify against real handler code, done. TAS's own printed `Memory`
base (`14(2/1)`) is visibly higher than CLR/NEG/NEGX/NOT/NBCD's own
shared base (`8(1/1)`) — six clocks and one read higher. It would have
been easy to compose it the same way regardless, trust the pattern
that had held for eight straight batches, and move on; the arithmetic
alone gives no warning that anything is different.

This Release's own Gate 0 did not do that. It read every one of TAS's
own seven memory-form handlers in full before writing a single
constant, and found each one performs the exact same plain
read-then-write pair CLR's own handlers do — no extra access, no
special-casing, nothing that would explain a higher base on its own.
That is the moment this Release stopped being an ordinary data batch:
the documented figure and the real implementation genuinely disagree,
and the discipline this project holds (No Fabricated Knowledge, verify
before publishing) does not permit silently forcing a match or
silently picking whichever number is more convenient.

## Finding the explanation already sitting in the repository

Rather than treat the disagreement as this Release's own problem to
solve from scratch, its own Gate 0 checked whether this milestone's
already-completed, Gate-2-reviewed research had anything relevant —
and it did. R0325's own Research record already carries, as finding
F-6, a direct quote from the Amiga Hardware Reference Manual warning
Amiga programmers away from TAS specifically because its own
"indivisible read-modify-write cycle... will not fit into a DMA memory
access slot." That sentence was captured during R0325's own research
phase for an entirely different purpose (understanding Amiga DMA
arbitration priorities) — nobody transcribing it at the time was
thinking about Table 8-6's own TAS row. Finding it here, months later
in the campaign, answering a completely different question, is exactly
what a well-kept primary-source research record is for: the same fact,
captured once and carefully, turns out to answer a question nobody
knew to ask when it was written down.

## Using the framework that was already built for this

R0326's own specification for the timing-exposure mechanism — written
before a single data batch had been attached — already anticipated
this exact situation. Its own Class P framework closes with a
sentence naming the case directly: "single-operand forms join only if
their handler's access pattern... is traced to differ." TAS is the
first single-operand mnemonic to actually trigger that clause. This
Release's own resolution (publish the documented value faithfully;
disclose and independently test the real shortfall; give the
divergence a name) is not a new invention — it is R0326's own
already-approved mechanism, applied to a new instance, extended with
one new simplification label (S-2, distinct from S-1's fetch-ahead)
and one new exception-list entry (X-P7). R0326's own frozen
specification document is not edited to record this — Manifest Sec
11.2 forbids editing frozen release documents — so this Release's own
specs carry the new registration, cross-referencing R0326's framework
by name and section number.

## What "confirmed on the first run" actually means here

Every check in this Release's own new test suites passed on the very
first Gate 4 run, with zero corrections. That is worth stating plainly
because it is the strongest available evidence that the reasoning
above was right before the tests ever ran: the hypothesis (a uniform,
mode-independent one-read shortfall, present in every memory form and
absent from the register form) was formed entirely from reading
handler code and a primary-source quote, then checked against real
instrumented bus behaviour — and it matched exactly, seven times, on
the first attempt.
