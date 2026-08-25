# Specification — Re-Deriving a Timing Constant

## S-1 — A source table, once confirmed, retires every constant drawn from it

A hand-transcribed constant is a claim. Once the table it came from is
confirmed, the constant stops being a claim and becomes a **derivation**
that a check can reproduce.

Table 8-5 is confirmed (37/37, two independent records). Table 8-1 is
confirmed by clean extraction plus R0388's independent corroboration —
CHK's eleven no-trap cells equal 10 + EA in every mode. Every immediate
constant therefore has a reproducible derivation, and
`tests/check_immediate_timing_derivation.py` reproduces all 202.

## S-2 — Normative: an exhaustive check must reject the unclaimed, not only the wrong

A check that only compares constants it recognises silently passes
every constant it does not.

**A constant matching the family pattern that no source cell claims is
a failure.** That rule found the six `to CCR` / `to SR` forms, which
share a mnemonic with Table 8-5's rows but belong to Table 8-12 and had
no recorded provenance of their own.

## S-3 — Provenance travels with the check

The check's own docstring records where each table came from, when, by
whom, and how it was corroborated — including the extraction artefact
that made one column unreadable and the reasoning that resolved it.

A checked-in number whose basis lives only in a release document is one
document away from being magic (§7.2).

## S-4 — Two confirmed asymmetries in Table 8-5, not to be "corrected"

- `ADDQ.W #imm,An` = **4 (1/0)\*** while `SUBQ.W #imm,An` = **8
  (1/0)\***, same operation shape, adjacent rows.
- `ANDI.L #imm,Dn` = **14 (3/0)** while ADDI/EORI/ORI/SUBI Long read
  **16 (3/0)** (CMPI.L also reads 14).

Both confirmed by two records. The reference corpus disagrees with both
— 118 and 19 cases — and the manual stands (R0367 S-6). Anyone tempted
to align them with their siblings should read this specification first.

The asterisk's footnote text was not transcribed and is therefore NOT
relied on anywhere. The absence of a byte-size `An` form rests instead
on the manual's own statement, quoted at R0386: *"Address registers do
not support byte-sized operands."*
