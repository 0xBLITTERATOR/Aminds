# Technical Specification — Accuracy Classification
Release: R0285_CPU_Move_Sr

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0285 reproduces `MOVE <ea>,SR`'s
correct documented *effect* across all twelve legal source addressing
modes, including correct privilege gating and the correct full-16-bit
write semantics.

## Sec 20.2 — the second step of a plan already made, executed without re-litigating it

R0283's own Gate 0 research laid out a concrete three-Release plan
for the remaining `MOVE to/from SR/CCR` forms and gave the reasoning
for placing `MOVE <ea>,SR` second, adjacent to `MOVE <ea>,CCR`
specifically so the freshly-built pattern would be reused immediately.
This Release executes exactly that step. The reasoning was already
established at R0283's own Gate 0 and reconfirmed at R0284's own
freeze; re-deriving it again here would add nothing.

## Why copy-adaptation from MOVE-CCR (R0284), not from MOVEA directly

R0284 already did the harder work of adapting MOVEA's own twelve-form
source-`<ea>` template into a fixed-destination shape. This Release
builds on THAT adaptation rather than going back to MOVEA directly,
since MOVE-CCR's own handlers are structurally closer (fixed
destination, no `reg_dst` decode) - the remaining two changes
(privilege check, full-word vs low-byte write) are both small and
independently verifiable, the same "concentrate risk into a small,
clearly-stated diff" discipline R0284 itself applied against MOVEA.

## The two real risks in this Release, and how each was tested

1. **Getting the encoding's own single differing bit wrong.** A
   transcription error here would silently produce either a collision
   with the CCR forms or a gap in the SR forms' own coverage. Verified
   via direct cross-check against R0284's own already-frozen
   constants (bit 9 is the only difference) AND against this
   codebase's own independent, already-frozen R0264 doc-comment note
   naming this exact territory - two independent sources agreeing,
   not one assumption repeated. `test_move_sr_ai_does_not_misdecode_
   ccr_shaped_opcode` confirms no collision directly.
2. **Getting the full-word-vs-low-byte write wrong** (e.g.
   accidentally reusing R0284's own byte-masking line unchanged).
   `test_move_sr_ai_touches_full_sr_not_just_ccr` confirms the Trace
   bit is genuinely set by a source value that sets it, which a
   leftover byte-mask bug would silently fail.

## The self-demotion consequence, tested again at this call site specifically

R0282's own `ANDI #imm,SR` already established that a full-`sr`-write
instruction can legitimately demote the CPU out of Supervisor mode as
part of its own effect. This Release re-confirms the same property
holds for `MOVE <ea>,SR` specifically, via its own dedicated test
(`test_move_sr_ai_can_demote_itself_out_of_supervisor_mode`), rather
than assuming the property transfers automatically from one privileged
SR-writing instruction to another without re-verification.

## What remains deferred, stated honestly

- **`MOVE SR,<ea>`.** The last of the three-Release plan; see the
  Release Document's own Section 15 for the specific open question
  (CLR's own discarded-read bus quirk) flagged for that Release's own
  Gate 0.
- **Address Error, Interrupts/autovectoring.** ADR-0009's own two
  remaining named candidates.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. This Release adds twelve internal decode extensions. Re-
verified via an empty `git diff` on `am_machine.c`/`am_machine.h`.

## Sec 20.4 — unchanged

Remains not-yet-applicable.
