# R0308 — Release-Specific Documentation

R0308 introduces **no new ADR**. Fourteen more `k_opcode_table` rows,
reusing the already-proven dispatch mechanism (ADR-0007) unchanged.

## The first MOVEM Release to batch rather than split

R0306 and R0307 deliberately split the word-size mechanism across two
Releases, specifically because predecrement's own reversed-bit-order
sub-mechanism was genuinely unproven at the time and deserved its own
dedicated verification. This Release makes the opposite call for the
identical reason the earlier split was correct: the mechanism is now
PROVEN (twice, at word size, in both directions), and extending it to
`.L` size introduces no new architectural question - confirmed by
direct inspection of Musashi's own long-size handlers before writing
any code, not assumed from the word-size precedent. This is the CPU
Release Optimization Protocol working as intended: split when a
mechanism is genuinely new and unproven, batch aggressively once it
is proven.

## A recalled fact vindicated by a verified derivation

Earlier in this session (R0304), an unverified recollection of a
MOVEM opcode value (`0x4880`) was caught and discarded because it
could not be confirmed at the time and turned out to collide with
EXT.W. This Release's own independent derivation of `0x48E7`
(`MOVEM.L D0-D7/A0-A6,-(SP)`, a genuinely well-known real-world
constant) through the `mode << 3` + `size` formula, cross-checked
directly against Musashi's own table, confirms that the ORIGINAL
intuition behind the discarded guess was pointing at something real -
just not derivable safely from memory alone at the time. The lesson
from R0304 (verify before writing a permanent claim) is what allowed
this Release to arrive at the correct value confidently rather than
by chance.

## A precisely targeted test, not a general assertion

The split-word write ORDER (low word first, high word second) could
easily have been left unverified - a test that only checks the
OVERALL failure status on a partial write would pass regardless of
which word was attempted first. This Release's own dedicated test
instead places the failure boundary at exactly the low word's own
address while leaving the high word's own address independently
valid, then inspects that specific memory location directly to
confirm it was never touched. This is the same "verify what actually
matters, not just what's easy to assert" discipline this project has
applied consistently (e.g., R0298's CHK trap tests, R0304's overflow-
boundary tests).

See `specs/movem_long_semantics.md` for the full derivation and the
split-word write mechanics.
