# R0273 — Release-Specific Documentation

R0273 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: twenty-one more rows, using an already-proven offset ladder
applied to EORI's own Dn-form base.

## Why this Release closes the family rather than opening a new question

ADDI's own R0269 opened the five-mnemonic immediate memory-form
effort by proving, for the first time, that the extension-word
ordering and a genuine write-back compose safely. SUBI's own R0270,
ANDI's own R0271, and ORI's own R0272 each re-proved that composition
for their own operator, with progressively smaller transformations
(SUBI substituted an arithmetic formula, ANDI deleted arithmetic logic
entirely, ORI substituted a single operator). This Release's own
transformation is the same shape as ORI's own (`|` → `^`), and it
closes the family rather than opening anything new: there is no sixth
mnemonic in this immediate-instruction group to consider next. The
same verification discipline applied throughout the family - the
transformation script asserting the absence of leftover
`handle_ori_`/`a | b` tokens before any line reached `am_cpu.c` - was
applied here without relaxation, on the same reasoning R0272's own
docs/README.md already stated: a small transformation is not a safe
transformation merely because it is small.

## Why no batching decision needed to be made or defended this time

R0269 through R0272 each had to reason explicitly about NOT batching
with a specific named sibling mnemonic still waiting its own turn
(SUBI for ADDI, ANDI/ORI for SUBI, ORI/EORI for ANDI, EORI for ORI).
This Release has no such sibling — EORI is the last mnemonic in the
family. Its own Release Document therefore states this explicitly
rather than silently omitting the discussion the other four Releases
each included, so a reader scanning the family's own five Release
Documents in sequence sees the reasoning terminate cleanly rather than
appearing to have been forgotten.

## What the closed family enables next

With ADDI/SUBI/ANDI/ORI/EORI all now at full addressing-mode parity,
the largest remaining gap specifically WITHIN the immediate-
instruction family is the still-deferred `ANDI/ORI/EORI #imm,SR`
forms (register-direct only; there is no `<ea>,SR` form on real
hardware for any of the three) - each blocked since R0268 pending
real privilege-checking machinery. That gap is now the single most
significant unfinished piece of this specific family, though it
remains secondary to the assessment's own project-wide highest-
significance finding (general exception/interrupt architecture, of
which privilege checking is one component).

See `specs/eori_address_semantics.md` for the full instruction-
semantics treatment.
