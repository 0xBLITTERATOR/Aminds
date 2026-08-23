# R0341 — Release-Specific Documentation

R0341 is batch B8's own fourth slice, Table 8-6's "Scc" row — the
campaign's first Release run under an explicit "burden of proof
reversed" protocol, at Francesco's own instruction: assume the
existing architecture is sufficient, and prove it holds rather than
assuming a gap and proving the gap.

## Why the reversed protocol mattered here specifically

Every prior batch in this campaign has approached its own Gate 0 by
asking "does the composition formula match real behaviour?" — a
forward question, answered by reading handler code and checking. Scc's
own printed row (two values depending on outcome) could have tempted a
different kind of question: "does this need a new mechanism?" — and
answering THAT question by assuming yes, then designing a solution,
would have been backwards from how this campaign has worked at every
prior step. Running Gate 0 explicitly in reverse — assume the existing
Classes are sufficient, and only escalate if the assumption
demonstrably breaks — kept this Release honest to the same discipline
every other batch already followed, just stated as its own instruction
this time.

## The finding that mattered: not the outcome-dependence, but the missing memory forms

Read narrowly, this Release's own question was "does Scc's own
outcome-dependent Register cost fit an existing ADR-0014 Class?" — and
the answer turned out to be almost anticlimactic: yes, trivially, via
the same mechanism Bcc/STOP/DIVU already use, because the real code
performs zero memory access regardless of outcome. The `n` differs;
the `r`/`w` never do. No new Class was even close to necessary.

The genuinely significant discovery came from reading `resolve_scc` in
full rather than stopping once the outcome question was answered: this
model implements ONLY the register-direct form of Scc, for all 16
conditions, with no memory-form addressing at all anywhere in the
dispatch table. Table 8-6's own Memory column — printed, real, and
identical across both outcomes — simply has nowhere to attach. This is
not a timing-data question this batch could resolve by choosing a
convention; it is a CPU-implementation gap, out of scope for a
data-rollout Release by the project's own Smallest Correct Change
discipline (Manifest Sec 6.5), and it is disclosed here rather than
silently narrowing this Release's own scope without saying so.

## The TST placeholder reservation, made now rather than under pressure

R0338's own disclosed correction moved a "still un-attached form"
placeholder from `CLR.W` to `TST.W`, anticipating that TST itself
would eventually need attaching and the placeholder would need to move
again. This Release's own Gate 0, run in parallel per Francesco's own
instruction, surveyed ahead rather than waiting for that moment to
arrive: Table 8-7's own memory-form shift/rotate instructions have
fixed, non-count-dependent timing (unlike their own Register column,
which varies with shift count) — a clean, simple successor. `ASL.W
(An)` was confirmed to exist, be currently un-attached, and require no
special setup. This reservation is recorded here and in the milestone
state file now, not discovered under time pressure when TST's own
slice actually opens.
