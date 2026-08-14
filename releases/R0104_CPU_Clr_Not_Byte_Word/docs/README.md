# Docs — R0104

## No new ADR

Reasoned fresh: this Release completes an already-`.L`-established
mnemonic pair's own byte/word size coverage, reusing the identical
dispatch mechanism (ADR-0007, four more rows) and the identical
two-sided partial-width idiom MOVE's own R0009 and ADD's own R0013
already proved. No genuinely new architectural pattern is introduced.

## Origin: the 2026-08-14 architecture review

This is the second and final of two items APPROVED, for opportunistic
non-blocking scheduling, by the independent architectural review
Francesco requested (see `aminds_dev_process.md` for the full review).
The review explicitly reclassified this item away from the original
proposal's own "architectural debt" framing: CLR.L/NOT.L being `.L`
-only is not debt, it is simply unfinished ISA breadth — the exact
same situation MOVE.L Dn,Dn and ADD.L Dn,Dn were in before their own
R0009/R0013 byte/word waves. Scheduled immediately after R0103 (the
first approved item, const-correctness) landed, both now complete
before SUB's own `<ea>` sequence resumes with Indexed (R0105).
