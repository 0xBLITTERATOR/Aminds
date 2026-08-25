# R0373 — Documentation

## No new ADR

A correctness fix inside existing handlers. No mechanism, no boundary,
no CPU state, no dispatch change. Two constants and thirty masked
writes.

## How this was found

Not by MCL68 and not by a reading of the code, but by the **breadth** of
the reference-vector sweep: forty-four families measured at once put
`ORItoCCR` at 324/2500 and `EORItoCCR` at 311/2500 next to `ANDItoCCR`
at 2500/2500. Three sibling instructions, one of them perfect — and the
asymmetry is the whole clue, because AND cannot set a bit that OR and
EOR can.

That is an argument for sweeping everything periodically rather than
only chasing the instrument that shouted last.
