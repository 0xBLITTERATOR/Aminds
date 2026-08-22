# R0293 — Release-Specific Documentation

R0293 introduces **no new ADR**. Four more `k_opcode_table` rows,
reusing R0291's own sticky-Z helper and R0292's own full-atomicity
predecrement discipline, combined with a fresh (but hand-verified)
BCD decimal-correction algorithm.

## The first architecturally undefined CCR fields in this codebase

Every prior flag-setting instruction in this project has a fully
specified CCR effect - even the "unusual" cases (CLR's fixed result,
NEGX's sticky Z) are precisely defined by the Motorola manual. ABCD
and SBCD are the first instructions where the manual itself declines
to specify two of the five flags: N and V are both listed as
"Undefined." This is architecturally different from "unaffected" or
"cleared" - it means different real 68000 silicon revisions may
legitimately disagree, and no single correct answer exists to
replicate.

Given the project's own "No Magic" principle (Manifest Sec 7.2 - an
undocumented-reason workaround is exactly what that principle flags),
attempting to copy some specific bit-trick from a secondary reference
without being able to verify it against the actual primary source
would itself be a violation: it would present an unverified claim as
if it were confirmed real-hardware behavior. Instead, this Release
makes its own choice and documents it as exactly that - a choice, not
a fact about real silicon:

- **N** is computed from the result's own sign bit, matching every
  other flag-setting instruction in this codebase. This keeps the
  emulator's own behavior internally consistent and fully
  reproducible, even though it makes no claim about any specific real
  chip revision.
- **V** is unconditionally cleared. This is the more conservative,
  "we admit we do not know" choice, rather than deriving V from some
  formula whose correctness cannot be confirmed against the Motorola
  manual (the project's own Authorized Technical Ground Truth, per
  Manifest Sec 4.3.1).

A dedicated test
(`test_abcd_v_unconditionally_cleared_and_n_from_result_sign`) encodes
both halves of this choice explicitly, so a future reader immediately
sees it is deliberate, not an oversight.

## Why NBCD is deliberately deferred

NBCD shares ABCD's/SBCD's own decimal-correction mechanism (it is
architecturally "0 -BCD operand -BCD X", the same relationship NEGX
has to ADDX/SUBX), so bundling it here would have been mechanically
straightforward. It was deferred anyway for a concrete, practical
reason: NBCD's own real opcode (`0x4800`) is ALREADY used as a
canary-opcode replacement value in two pre-existing test files
(`test_cpu_instruction_cycle.c`, `test_cpu_exception.c`), a fact this
codebase has tracked explicitly in `CPU_MILESTONE_STATE.md` since
R0280. Implementing NBCD for real requires correcting those two
existing regression tests first - the same "own regression opcode now
real" pattern this codebase has hit before (R0018, R0280, R0287) - a
distinct, separable piece of work from ABCD/SBCD's own clean encoding
space, better handled in its own dedicated Release.

See `specs/abcd_sbcd_semantics.md` for the full instruction-semantics
treatment, including every hand-verified worked example.
