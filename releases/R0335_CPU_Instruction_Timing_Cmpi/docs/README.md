# R0335 — Release-Specific Documentation

R0335 is batch B7's own third slice, Table 8-5's "CMPI" row — the
direct continuation of R0333's own ADDI/SUBI slice and R0334's own
ANDI/EORI/ORI slice, but the first of the three to genuinely diverge
in shape rather than just in one printed value.

## The read-only column, confirmed rather than pattern-matched

Every prior Table 8-5 slice this campaign attached (ADDI, SUBI, ANDI,
EORI, ORI) had an `op #,M` column that both read AND wrote — a real
memory-destination form. CMPI's own `op #,M` column still carries the
same `+` marker, inviting the same pattern-matched assumption that it
too writes. This Release's own Gate 0 did not make that assumption: it
read `handle_cmpi_b_ai` in full and found a real destination read
followed by a comparison "computed for flags only — never stored" (the
handler's own comment), with no write call anywhere in the function.
This is exactly the shape CMP itself had at Table 8-4 (R0332/B6), and
recognizing the parallel — rather than either blindly copying the
ADDI-family formula or re-deriving the read-only shape from first
principles — let this Release move quickly to a confirmed, correct
composition formula.

## A coincidence recorded, not explained

CMPI's own Long `op #,Dn` value (`14(3/0)`) is identical to ANDI's own
Long value from R0334. It would have been easy to treat this as
confirmation and skip re-reading CMPI's own row in the primary source
— but the two mnemonics belong to genuinely different families (ANDI
performs a real memory write in its own `#,M` form; CMPI never does),
so there was no architectural reason to expect their register-direct
costs to match. This Release's own Gate 0 re-read CMPI's own printed
row directly rather than reasoning from the coincidence, confirmed the
value independently, and recorded the match as an observed fact with
no claimed explanation — the No Fabricated Knowledge principle applied
to a case where the tempting inference (there must be a reason they
match) had no primary-source support.
