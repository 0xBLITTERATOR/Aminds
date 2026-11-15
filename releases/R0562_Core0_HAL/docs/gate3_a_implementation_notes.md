# R0562 proposal A - Gate 3 implementation notes (the record digests computed only while a line is attached; ADR-0066 Amendment A2 [the draft's letter])

**Model in force: Claude Sonnet 5.5** (`claude-sonnet-5-5`), Gate 3 on Sonnet as the draft's escalation line says (proven pattern). No fallback observed. **Bounds:** `docs/adr_0066_a2_digest_draft.md` revision 3, **RATIFIED** by Francesco 2026-11-16: *"R0562 A: ratifico"* (as received); `docs/domande_ratifica.md` Q3 a sets the proofs. **Branch** `r0562-a-gate3`, worktree `/home/francesco/aminds-build/r0562a-wt`; build trees and scratch under `/home/francesco/aminds-build/r0562a-*`, TMPDIR `/home/francesco/aminds-build/r0562a-tmp`. **The unchanged machine** for every comparison is `ee466a89` (the branch's head at Gate 3's start; `git archive` in `r0562a-base-src`, built in `r0562a-base`, Release). Nothing is tagged, merged or frozen; nothing was run on the board; nothing was written to `/home/francesco/aminds-target-images/`; `reference/` is untouched.

@@COMMITS@@

## 1. What was built

`src/machine/am_bus.c`: `bus_rec_close(am_bus_t *bus, am_den_record_t *rec)` is now exactly `if (bus->den_retain) { am_den_record_close(rec); am_pa_record_close(rec); } else { am_den_record_seal(rec); }`; its two callers (`bus_den_close`, `am_bus_den_machine_reset_begin`) pass the bus. `src/machine/am_denise.c`: `am_den_record_seal(rec)`, whole body `rec->closed = 1u;`, placed after `am_den_record_close`; `include/aminds/am_denise.h`: its declaration. Nothing else in `src/` or `include/` changed except comments: `am_bus.c` (the hand-over comment, `digests final`), `am_cores.c:32` (`digests included`), `am_bus.h` (`nothing is hashed`), reworded as the draft's item 7 requires. `am_den_record_close`, `am_pa_record_close`, the record's layout (`sizeof(am_den_record_t)` = 6,680, `offsetof(digest)` = 32: the `_Static_assert` at `am_denise.h:245` holds unchanged), the Reference and the HAL are not touched.

## 2. The tests, first (D: "Proofs owed")

@@TESTSFIRST@@

## 3. Amended where they live, and the pins

@@AMENDED@@

## 4. Mutants

@@MUTANTS@@

## 5. Proofs

@@PROOFS@@

## 6. Deviations, and what is not established

@@DEVIATIONS@@
