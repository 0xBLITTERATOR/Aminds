# R0334 — Release-Specific Documentation

R0334 is batch B7's own second slice, Table 8-5's "ANDI", "EORI", and
"ORI" rows — the direct continuation of R0333's own first slice
(ADDI/SUBI), sharing the same composition shape.

## The ANDI discrepancy, and how it was actually resolved

R0333's own closing section flagged, but deliberately did not resolve,
a question: does ANDI's own Long `#,Dn` value genuinely differ from
EORI/ORI's (and ADDI/SUBI's), or was that an artifact of an earlier
session's own summary transcription? This Release's own Gate 0 treated
that flag as a real open question, not a settled fact carried forward
by assumption — the same discipline this campaign applied to CMP/CMPA's
own "no bump" claim at R0332/B6.

Two checks, both before any constant was written: re-reading Table
8-5's own transcribed text confirmed the ANDI row genuinely prints
`14(3/0)` at Long size, distinct from EORI's and ORI's own `16(3/0)`
printed immediately adjacent in the same table — not a parsing
artifact. Then `handle_andi_l_dn` was read in full and found to perform
exactly the same single immediate-word read as its EORI/ORI siblings,
with no conditional logic distinguishing it — the real bus-access
count (`r=3`) matches every sibling form's own `r` exactly, even though
the documented total cycle count (`n`) differs. This settles the
question the same way this campaign settled Table 8-4's own `**`-bump
cases: the difference is a genuine, printed fact about the M68000's own
documented cycle timing, with no corresponding difference in bus
behaviour, and ADR-0014's own contract (publish `n` as documented,
cross-check `r`/`w` against real access counts) handles it without any
special-casing in the implementation.

## The Table 8-12 CCR/SR forms, confirmed excluded rather than assumed absent

ANDI, EORI, and ORI each turned out to have two more handlers than
their own 8-mode grid predicts. Rather than assume these were a
counting mistake or silently include them in this batch's own scope,
this Release's own Gate 0 read Table 8-12 directly and confirmed all
six forms ("ANDI to CCR", "ANDI to SR", and the EORI/ORI counterparts,
all sharing the identical printed value `20(3/0)`) belong to a
genuinely different table — Miscellaneous, not Immediate Instructions
— despite sharing the mnemonic name with this Release's own scope.
They are left `UNAVAILABLE`, a disclosed and deliberate boundary, not
an oversight.
