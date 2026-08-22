# R0290 — Release-Specific Documentation

R0290 introduces **no new ADR**. Twenty-four more `k_opcode_table`
rows, reusing CLR's/NOT's own already-established opcode ladder and
clean-write memory-form template, combined with SUB's own
already-proven borrow/overflow/X flag formula.

## Why this Release needed no background Gate 0 research agent

Every prior Release in this milestone that introduced genuinely new
architecture (privilege checking, the MOVE SR/CCR family's discarded-
read question, the `An == A7` self-referential case) dispatched a
dedicated background research pass before implementation. NEG needed
none: its encoding is a direct, mechanical cross-check against two
already-frozen sibling constants (CLR, NOT) in the SAME opcode-map
row, and its CCR formula is SUB's own already-proven formula with the
minuend fixed at a constant. Nothing about this Release required
deriving a new mechanism from first principles — it is a
recombination of two already-verified pieces, the same reasoning
class R0287's own CMPM Release (reusing CMP's flag formula) already
established, but one step more mechanical still, since NEG additionally
reuses CLR's/NOT's own already-proven memory-form template verbatim
rather than needing any new addressing-mode logic at all.

## Why NEGX was deliberately left out

NEGX shares NEG's own opcode row shape (`0100 000 0`, the one
remaining unclaimed slot in this four-mnemonic family) but is
architecturally different in a way that matters: NEGX consumes the
INCOMING X flag as part of its own computation (`result = 0 - operand
- X`), making it the first "extend" instruction this codebase would
implement — the same family ADDX/SUBX/ABCD/SBCD/NBCD all belong to.
Bundling it here would have meant introducing that entirely new
"consumes X as an input, not just a mirror of C on output" mechanism
under cover of what is otherwise a purely mechanical batching
Release. Per the CPU Release Optimization Protocol's own "scope
conservatively when genuinely new architecture is introduced" clause,
NEGX is deliberately deferred to its own dedicated Release, where its
own Gate 0 can treat the X-as-input mechanism as the central question
it deserves — the same discipline that kept LINK/UNLK (R0289) separate
from JMP/JSR (R0288) despite superficially similar "Program Control"
framing.

See `specs/neg_semantics.md` for the full instruction-semantics
treatment.
