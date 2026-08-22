# R0312 — Release-Specific Documentation

R0312 introduces **no new ADR** - it reuses ADR-0011 (R0311) unchanged,
applying the same wrapper mechanism to 92 more call sites.

## Why a script, not 64 manual edits

The conversion is entirely mechanical and entirely determined by two
facts already established by the codebase's own existing structure:
which `am_memory_*` calls exist in a handler, and whether each one's
address argument is `cpu->pc`-literal (excluded) or something else
(included). Hand-editing 64 functions individually would cost far
more effort for the same result and carry a higher risk of a copy-
paste mistake going unnoticed in one of the 92 call sites. Writing a
small, targeted script and PROVING it correct on a scratch copy first
- checked by hand against representative handlers before being
trusted against the real file - is both faster and more reliable for
a transform this repetitive. This mirrors the same judgment call
this project's own history has made before when a task is genuinely
mechanical (e.g. the proactive whole-suite `grep` scans R0263/R0310
each used to find every instance of a pattern, rather than manually
re-reading every test file).

## Proving generalization, not just repetition

R0311's own slice (plain AI only) left one open question: does the
wrapper correctly handle a handler that ALSO reads an extension word
- where two different `am_memory_*` calls in the same function need
opposite treatment? R0312's own choice to specifically hand-verify a
DI and a PCDI handler during script development, and to write
dedicated tests confirming the fault address reflects the COMPUTED
address rather than the extension word's own address, closes that
question for the rest of the rollout campaign - every remaining
addressing mode's own extension-word-then-operand shape is now known
to convert correctly.

## The first Gate Model Policy decision

Per the Concurrent Release Protocol's new addendum (rules 10-15, see
`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`), this Release's Gate 0
recorded an explicit model decision: Sonnet for every Gate, since
R0312 reuses R0311's own established pattern and introduces no new
architecture or CPU state (the same finding that also keeps it
outside the concurrent-batch machinery's escalation path, per rule
12). This is the first Release in the codebase's history to record
this decision explicitly, though it reflects the same posture every
prior "extend a proven mechanism" Release has implicitly held.

See `specs/data_access_alignment_semantics.md` for the full wrapper
mechanism and the DI/PCDI proof.
