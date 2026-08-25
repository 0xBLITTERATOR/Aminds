# R0390 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-26.

## V-1 — Table 8-5, two independent records

| | |
|---|---|
| cells in the transcription | 37 |
| cells recovered from the PDF text layer | 37 |
| **agreement** | **37 / 37** |

Eleven apparent differences on the first pass, all the same artefact in
the same column (the empty `op #, An` em-dash corrupting and splitting
the following number). None of the four decisive cells was in the
affected set.

## V-2 — Derivation check

`202 constants re-derived — PASS, every one matches the source tables.`

Breakdown: 168 memory forms (Table 8-5 base + Table 8-1 EA), 28
register forms (Table 8-5 standalone), 6 status forms (Table 8-12).

## V-3 — Full suite

`verify`: **zero FAIL**, with the derivation check included as a step.

## V-4 — What did NOT change

No timing value, no handler, nothing in the machine model. The two
flagged cells closed by confirming the existing values, and the
corpus's disagreement with both is now a settled disclosed deviation
rather than an open question.
