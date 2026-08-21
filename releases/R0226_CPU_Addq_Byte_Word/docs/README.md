# R0226 — Release-Specific Documentation

R0226 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: two more rows. Combining ADD.B/W Dn,Dn's own R0013
partial-width idiom with ADDQ's own R0225 quick-data-field extraction
is a data-flow/instruction-semantics detail (documented in
`specs/addq_semantics_bw.md`), not a dispatch-mechanism or
module-boundary change. ADR-0005 (CPU↔Memory direct call) is
unaffected — ADDQ.B/W #<data>,Dn touches no memory. ADR-0006
(execution stays a CPU-local primitive) is unaffected.

## Why the byte-width "ADDQ to An" fact needed its own re-derivation

R0225's own docs established the word-width "ADDQ to An" adjacency as
a real, different, no-CCR-effect mnemonic, deliberately deferred
(mirroring MOVEA/ADDA's own posture). It would have been tempting to
assume the same "real mnemonic, deferred" framing applies at byte
width too — but this project's own discipline (re-verify per mnemonic
and per size, never assume from analogy alone) caught that address
registers cannot hold byte quantities on real MC68000 hardware at all,
the same fact MOVE.B's own R0009 and ADD.B's own R0013 each already
established for their own mnemonics. Both cases still surface
identically as `AM_ERROR_OPCODE_NOT_IMPLEMENTED` in this project
(neither Illegal Instruction trapping nor MOVEA/ADDA/ADDQA
implementation exist yet), but the underlying fact differs and is now
documented precisely for ADDQ too, closing a gap that would otherwise
have silently mis-stated a real hardware fact.

## Why the V/C boundary-sweep tests were duplicated per size rather than parameterized

`test_addq_l_v_and_c_are_never_both_set` (R0225) and its two new
byte/word siblings share the same shape (sweep every quick-data value
across the tightest positive-overflow boundary) but operate on
genuinely different opcode helpers, boundary constants, and width
masks. A shared parameterized helper was considered and rejected for
now: three call sites is exactly the threshold where a helper starts
to look justified (Manifest Sec 4.6's "no speculative abstraction
ahead of a second caller" reasoning permits, but does not mandate, one
at exactly two), and the three tests' own boundary constants
(`0x7FFFFFF8`, `0x78`, `0x7FF8`) are different enough in shape (not a
single formula parameterized cleanly by width alone, since each width
also needs its own truncation mask) that inlining stays clearer than a
parameterized helper would be at this size. Revisit if a fourth
site ever needs the identical shape.

See `specs/addq_semantics_bw.md` for the full instruction-semantics
treatment.
