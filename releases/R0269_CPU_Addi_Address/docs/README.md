# R0269 — Release-Specific Documentation

R0269 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: twenty-one more rows, using an already-proven offset ladder
applied to ADDI's own Dn-form base.

## Why this Release is not "just CMPI with a write instead of a compare"

CMPI's own R0267 and this Release share almost their entire
addressing surface: the same seven forms, the same offset ladder, the
same extension-word-fetch-before-ea-extension-word ordering. It would
have been easy to treat R0269 as a near-copy of R0267 with the flag-
only compute step swapped for a write-back one. That framing is not
wrong exactly, but it understates what changed: CMPI's own forms never
had to prove anything about WRITE FAILURE, in-place memory mutation,
or a same-address read-then-write sequence, because CMPI never writes
anything. This Release is the first to combine the proven extension-
word ordering with a proven read-modify-write idiom, and while neither
piece needed re-deriving, the COMBINATION still needed to be checked
for any interaction the two pieces individually never had reason to
consider — in the end there was none, but that conclusion came from
checking, not from noticing the strong resemblance to CMPI and
assuming it would just work.

## Why a representative sample of the generated code was read before wiring anything

R0267's own Release Document already contains the concrete lesson:
a generator script can look successful (compiles, all handlers
present) while still containing a structural bug in a subset of the
generated functions, specifically the register-field-free AW/AL forms
where the code-generation logic diverges most from the common case.
Rather than treat that as a one-time incident specific to CMPI, this
Release applied the same check proactively: five of the twenty-one
generated handlers (AI, PI, AW, AL, DI — one from each structurally
distinct category) were read in full before the table was wired,
specifically to catch the same class of interleaving bug before it
could reach a compiled build.

## Why ADDI was kept solo rather than batched with SUBI

SUBI's own Dn-only forms already exist and are structurally identical
to ADDI's modulo the subtraction operator — by the same reasoning that
justified batching ADDA and SUBA together in R0262, batching ADDI and
SUBI's own memory forms here would have been defensible. It was not
done, because the milestone tracking file had already flagged the
full five-mnemonic memory-form effort as too large for one Release,
and ADDI's own 21 write-back handlers are already the largest
write-back batch attempted in this project's history. Adding SUBI's
own 21 on top would have doubled that size in a single Release for
the sake of matching a batching precedent that was itself calibrated
for a smaller mechanism (ADDA/SUBA's own no-write-back address-
register accumulation, not a full memory read-modify-write). SUBI's
own turn comes next, on its own.

See `specs/addi_address_semantics.md` for the full instruction-
semantics treatment.
