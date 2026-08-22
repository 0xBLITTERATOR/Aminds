# R0284 — Release-Specific Documentation

R0284 introduces **no new ADR**. Twelve more `k_opcode_table` rows,
reusing MOVEA's own already-established source-`<ea>` decode
mechanism unchanged.

## Why this Release's own scope is exactly what R0283's own Gate 0 proposed

R0283's Release Document, Section 15, laid out a concrete three-
Release plan for the remaining `MOVE to/from SR/CCR` forms and gave
the reasoning for the ordering (unprivileged form first, its privileged
sibling kept adjacent, the structurally-riskiest form last). This
Release executes exactly the first step of that plan without
revisiting the ordering decision - the research was already done, the
call was already made, re-litigating it here would add nothing.

## Why copy-adaptation from MOVEA, not from the CCR-immediate forms

R0268's own CCR-immediate handlers are the closer semantic match (both
write only CCR's own low byte), but MOVEA's own handlers are the
closer STRUCTURAL match (both read from a general twelve-mode source
`<ea>`). This Release's own handlers borrow the addressing-mode
decode entirely from MOVEA and the low-byte-write-into-sr idiom
entirely from the CCR-immediate forms - taking the right piece from
each precedent rather than forcing a single "closest" template to fit
both dimensions.

## The "replace, not combine" risk, tested explicitly

A CCR-immediate-shaped instinct (AND/OR/XOR the new value with the
old CCR) would be WRONG here - MOVE loads CCR directly, discarding
whatever was there before. This is exactly the kind of subtle
semantic mismatch a naive "this looks like the CCR forms" adaptation
could introduce silently. A dedicated test
(`test_move_ccr_ai_replaces_not_combines`) uses non-overlapping bit
patterns specifically so a wrongly-combined result would produce a
visibly different (and clearly wrong) CCR value, not one that happens
to coincide with the correct answer by chance.

## A build bug, not a design bug

The only surprise this Release encountered was in `CMakeLists.txt`,
not in `am_cpu.c`/`am_cpu.h`: a literal `<ea>` in a shell-executed
`echo` string broke the build via shell redirection, entirely
unrelated to the instruction's own correctness. Caught and fixed
immediately on the first `verify` attempt, documented explicitly per
this project's own standing practice of recording build/test-run
surprises rather than silently patching past them.

See `specs/move_ccr_semantics.md` for the full instruction-semantics
treatment, and the Release Document's own Section 15 for the
unchanged remainder of R0283's own three-Release plan.
