# R0342 — Release-Specific Documentation

R0342 is batch B8's own fifth and final slice, Table 8-6's "TST" row —
closing the table entirely.

## Why TST's own composition shape is worth noting

Every prior Table 8-6 mnemonic this campaign attached (CLR, NEG, NEGX,
NOT, NBCD) doubles its own Register value from `4(1/0)` to `6(1/0)`,
and its own Memory base from `8(1/1)+` to `12(1/2)+`, at Long — the
"double for Long" pattern reflecting the extra write cost a 32-bit
result requires. TAS breaks the pattern differently, being Byte-only.
TST breaks it a third way: printing exactly the same `4(1/0)` /
`4(1/0)+` pair at every size, with Memory numerically equal to
Register before EA composition. This is the direct, printed
consequence of TST performing no write at all — read-only mnemonics
have nothing to double. Confirmed directly against `handle_tst_b`,
`handle_tst_l`, `handle_tst_b_ai`, and `handle_tst_l_al` before any
constant was written, rather than assumed by analogy to CLR/NEG's own
already-established shape.

## The double-entry verification's own second leg, reused from the codebase itself

Every batch this campaign has computed its own timing constants two
independent ways before writing implementation code. For TST, the
second leg took an unusual form: rather than hand-typing Table 8-1's
own EA additions a second time, they were re-derived directly from
R0338's own already-Gate-4-verified `k_timing_clr_*` constants in
`am_cpu.c` — regex-parsed from source, with CLR's own printed base
subtracted out. Both legs (the manual's own hand-typed table, and the
codebase's own already-proven constants) produced byte-for-byte
identical results across all 24 cells. This is a genuinely independent
cross-check, not a restatement of the same source twice: one leg
traces to the M68000 manual, the other traces to R0338's own Gate
4-passed implementation.

## The placeholder-swap obligation, discharged a third time

R0327 first disclosed this pattern (`MOVE.L (An),Dn` retired once B1
attached it); R0338 repeated it (`CLR.W` → `TST.W`); R0341 reserved
this Release's own successor in advance (`ASL.W (An)`). This Release
discharges the obligation by the same "fail first, understand why,
fix, re-verify" sequence R0338 established: implement TST's own rows
completely, run Gate 4, observe the predicted failure directly (3 of 4
call sites hard-fail; the fourth's own comment goes stale without
failing, exactly as before), THEN swap and re-verify. See
`host/validation_report_template.md` for the full before/after
evidence — necessity and sufficiency are both demonstrated, not
assumed.

## Table 8-6 is now closed

With TST attached, every mnemonic in Table 8-6 publishes real timing
data across its own existing dispatch-table surface. The table's one
remaining gap — Scc's own seven missing memory-form addressing modes,
disclosed in full at R0341 — is a pre-existing CPU-implementation
matter, not unfinished timing-data business. The next slice opens
Table 8-7 (Shift/Rotate), whose own Register column introduces a
genuinely new axis this campaign has not yet attached: a count-
dependent formula (`6+2n`/`8+2n`), similar in kind to MULU/MULS's own
`38+2n` at Table 8-4 but requiring its own verification of whether the
model's own shift/rotate handlers compute a variable count the same
way before the formula can be assumed to compose cleanly.
