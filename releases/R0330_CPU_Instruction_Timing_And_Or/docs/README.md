# R0330 — Release-Specific Documentation

R0330 is the fourth Release of the data-rollout campaign: batch B4,
Table 8-4's "AND" and "OR" rows composed with Table 8-1. Like
R0327-R0329, it introduces no new mechanism, no new CPU state, and no
ADR.

## A re-scoping decision made mid-survey, not mid-implementation

The originally-planned B4 (from R0329's own state-file note) grouped
AND, OR and EOR together. Surveying EOR's own 24 handlers before
writing any code found its shape genuinely different from AND/OR's —
every EOR form is `dn_XX` (Dn always the source), with no
`imm`/`pcdi`/`pcix`/`an` forms at all, and Table 8-4's own `***`
footnote for EOR needs a real interpretive decision (does the
`op<ea>,Dn` column's printed cell describe `EOR Dn,Dn` specifically?)
that AND/OR's own shape never raises. Rather than force that decision
under this Release's own time pressure, EOR was deferred to its own
batch, B5, with the interpretive question written down as an explicit
working hypothesis for B5's own Gate 0 to verify against the real
handler code before any timing constant is written — the same
discipline that caught B3's own spurious handler-name match and
confirmed B2's opcode-encoding convention transfers to every later
batch.

## One file for two mnemonics, and why that's not a departure

AND and OR share Table 8-4's two-column shape exactly, with printed
values confirmed byte-for-byte identical between them by two
independent transcription passes. Rather than open two near-identical
files (as ADD and SUB each got their own, matching the pre-existing
`test_cpu_add.c`/`test_cpu_sub.c` one-file-per-mnemonic convention),
this Release puts both mnemonics in one file,
`test_cpu_timing_and_or.c`, because there is genuinely one composition
shape to prove, not two — the same reasoning that let B1 handle MOVE
and MOVEA together.

## Lesson applied again

The opcode-encoding convention (register operand fixed at bits 11-9)
was checked against AND's and OR's own handler code before this
Release's generator was written — five representative handlers, both
mnemonics, both directions — continuing the practice R0329 established
in response to R0328's own first-run failures. Both suites passed on
their first run.
