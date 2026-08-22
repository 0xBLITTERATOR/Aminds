# R0277 — Release-Specific Documentation

R0277 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: fourteen more rows, reusing R0275's own already-derived
opcode sub-format unchanged.

## Why this Release chose fresh templates over transforming R0276's own source

R0276 successfully transformed ASL's/ASR's own frozen source into
LSL/LSR because the two families' own CCR-clear masks share the exact
same shape (`V | C | X`, differing only in which flags get
conditionally re-set afterward). This Release considered the same
approach — transforming either ASL's/ASR's or LSL's/LSR's own source
into ROL/ROR — and rejected it for a specific, stated reason: ROL's/
ROR's own CCR mask is not a variation on that shared shape, it is
different in kind. X is omitted from the clear mask entirely for
ROL/ROR, not merely left unset by a conditional the way it would be
for a Shift-family transformation. A transformation script built to
handle "which flags get conditionally re-set" cannot, without a
bespoke special case, also handle "which flags get cleared at all."
Writing that one-off special case into a transformation script used
exactly once would have been more code, and riskier code, than simply
writing the fourteen handlers directly from R0247's own
already-proven Dn-only formula. This is judgment applied deliberately,
not a default: the addressing computation and read-modify-write shape
ARE reused, directly modeled on R0275's own established pattern; only
the two pieces that genuinely differ (the rotate-wrap compute step
and the X-omission in the CCR mask) were written fresh.

## Why the CCR difference matters enough to warrant this caution

Getting X's own handling wrong here would not fail loudly — an
accidentally-retained `AM_CPU_SR_X` in the clear mask would still
compile, still pass every test that doesn't specifically probe X's
own behavior, and would only surface as a silent accuracy regression
the first time a real 68000 program relied on ROL/ROR leaving X alone
(a real and common pattern: X is frequently used to carry a multi-word
rotate's own carry state across successive ROXL/ROXR instructions,
and a program that expects ROL/ROR to leave X undisturbed in between
would behave differently under a subtly wrong emulation). The
dedicated `test_rol_w_ai_x_is_never_touched`/
`test_ror_w_ai_x_is_never_touched` tests exist specifically to catch
this class of error, matching the exact differentiator style
R0268's/R0271's own "CCR forms" and "memory forms" tests already
established for other families' own subtle CCR distinctions.

## Why ROXL/ROXR remains deferred rather than attempted here

ROXL's/ROXR's own rotate-through-extend mechanic is a third, distinct
CCR shape again: X is neither ignored (as here) nor mirrored (as in
ASL/ASR/LSL/LSR), but actively CONSUMED as an input to the rotate
itself (the old X value becomes the new LSB for ROXL, or the new MSB
for ROXR) — a genuinely new mechanic with no memory-form precedent
yet anywhere in this codebase. Attempting it via transformation from
this Release's own source would repeat exactly the same category of
risk this Release just declined to take for ROL/ROR; it is deferred
to its own future Release with its own dedicated derivation.

See `specs/rol_ror_address_semantics.md` for the full instruction-
semantics treatment.
