# R0328 — Release-Specific Documentation

R0328 is the second Release of the data-rollout campaign ADR-0014
scheduled: batch B2, Table 8-4's "ADD/ADDA" row composed with Table
8-1. Like R0327, it introduces no new mechanism, no new CPU state, and
no ADR.

## Why this batch is ADD/ADDA alone, not all of Table 8-4

Table 8-4 covers nine mnemonics across 343 dispatch rows. This
Release's own Gate 0 surveyed the actual handler count per mnemonic
before scoping anything, and found the full table far too large for one
Release under Roadmap Sec 10 (one architectural concept, human-scale
increments). ADD/ADDA was chosen as the first slice because it shares
exactly one printed table row (both mnemonics have identical timing),
making it the smallest coherent unit that still proves the
base+EA composition mechanism in full — including the genuinely tricky
part, the `**` register-direct/immediate bump at Long size.

## A footnote resolved by evidence, not by assumption

Table 8-4's `**` footnote is textually ambiguous on a casual read: does
"the base time... is increased to eight" mean the effective-address time
is still added afterward, or does the bump replace it? The footnote's
own parenthetical ("effective address time should also be added")
settles it textually, and this Release did not stop at the text: it
traced `handle_add_l_dn_dn` and `handle_add_l_imm_dn`'s own actual
memory accesses and found they match the "bump, then still add EA"
reading exactly (1 and 3 real bus cycles respectively) and would
contradict the alternative reading. Recorded in
`specs/instruction_timing_add_semantics.md` Sec 5 as the third of three
independent verifications, per this project's own escalating standard
of evidence (Manifest Sec 6.4).

## A genuine encoding difference from MOVE, found and fixed

R0327's own opcode-construction convention (register field position
swaps between a form's source and destination sides) is specific to
MOVE's own instruction format. ADD's format is simpler but different:
the register operand is fixed at bits 11-9 regardless of direction. A
first draft of this Release's test suite imported R0327's convention
wholesale and failed 12 of its 154 checks on the first run — caught
before anything was reported passing, traced to the actual handler
code, and fixed by correcting the test generator, never by adjusting
an expected value. Recorded in full in
`specs/instruction_timing_add_semantics.md` Sec 6 and
`host/validation_report_template.md`.

## Model-policy note

`.claude/settings.json` and `CLAUDE.md` were found modified on disk
during this Release's own Gate 4 (a repository-wide, versioned
autonomous model-pin mechanism for the Machine Timing design phase,
plus a standing "model changes are never a reason to stop" rule) — a
change made outside this Release's own scope, by another process. It
required no change to this Release's own plan: B2 is an ordinary data
batch, correctly on Sonnet under the Gate Model Policy's rule 11
default regardless of the design-phase pin, and this session was
already running as Sonnet by Francesco's own explicit choice. Not
reverted, not bundled into this Release's commits — left for whoever
manages that change to commit under its own message.
