# R0561 - response to the blind Gate 2, attempt 1 (BLOCKED; `gate2_review_1.md`)

Sonnet 5.5. Attempt 1 read draft revision 1 and returned BLOCKED on B1-B4, with C1-C17 non-blocking. This is **revision 2** of the draft. The mechanism was found sound; every finding below is a text, citation or harness fix. Nothing under `src/`, `reference/` or `tests/` changed. The only code touched is the Gate 0 research harness, `docs/research/r0561_lazy_cia/evidence/tools/cia_diff.c` (revision 2). R0559 was read at head `e106a949` of `r0559-gate0`; its `src/` and `include/` are identical to `7bb9df81` (`git diff --stat 7bb9df81 e106a949 -- src include` is empty). Scratch under `/home/francesco/aminds-build/r0561-rev-1/` and `r0561-rev-tmp/` was deleted at the end.

Locations: `D:N` is `releases/R0561_Lazy_CIA/docs/adr_0022_a1_draft.md` line N; `F:N` is `docs/research/r0561_lazy_cia/gate0_findings.md`; `R:N` is `releases/R0561_Lazy_CIA/R0561_Lazy_CIA.md`; `Q:N` is `releases/R0561_Lazy_CIA/docs/domande_ratifica.md`; `E:` is `docs/research/r0561_lazy_cia/evidence/`.

## The harness re-run (B2, C2, C11)

One run of `cia_diff.c` revision 2, **alone** (prototype c1 on `ea11ce18`) and **stacked on R0559's real code** (`7bb9df81`, the four lazy fields contiguous at the tail, the tail `_Static_assert` restated for them), against the Reference build (`E:diff_harness_result_rev2.txt`):

| run | seeds x clocks | digests vs the Reference | observations | I1 / I2 / I3 / I4 / I5 violations |
|---|---|---|---|---|
| alone | 400 x 400,000 | 400 of 400 IDENTICAL | 159,275,040 | 0 / 0 / 0 / 0 / 0 |
| stacked on R0559 | 400 x 400,000 | 400 of 400 IDENTICAL | 159,275,040 | 0 / 0 / 0 / 0 / 0 |
| dense, alone | 100 x 200,000 | IDENTICAL | 19,663,066 | 0 / 0 / 0 / 0 / 0 |
| dense, stacked | 100 x 200,000 | IDENTICAL | 19,663,066 | 0 / 0 / 0 / 0 / 0 |

Counts that revision 1 did not have (400-seed run, alone; the stacked run reads the same):
- **I5** (both fields 0 and both CIAs equal `am_cia_init`'s state after a bare `am_chipset_reset` or after `am_machine_init`): **26,806 checks**, 0 violations (dense 12,362).
- **I1 across `am_machine_reset`** (the tracker based at (0, 0); the sequence ends at `cck` 20, so (debt, left) = (3, 252) on return): **19,638 checks**, 0 violations (dense 9,279).
- **I2 with H defined independently** of `am_cia_horizon` (a copy of the exact CIA stepped with the reference `am_cia_e_tick`): recomputed at 6,031,480 observations and carried across skipped ticks, 0 violations.
- **Coverage of the deferred path**: 164,972 evaluated E ticks; **301,849 skipped ticks that were an underflow of a disabled source; 25,816 chain feeds inside a skipped tick; 32,369 one-shot stops inside a skipped tick.**
- 73 % of observations with the stored CIAs different from the exact ones (116,876,159), as in revision 1.

Mutants re-read with revision 2 (100 seeds x 300,000, `E:mutants_rev2.txt`): **M12** 0 seeds differing, **I5 4,720 and I1 8,279**; **M2** 11 seeds, **I2 92,570** (I4 445); **M19** 58 seeds, **I2 469,181** (I4 22,481). M2 and M19 now violate invariant 2 itself, as C2 (a) required.

## Blocking findings

| item | disposition |
|---|---|
| **B1** stacked `am_chipset_state_equal` compared R0559's representation fields | **Fixed.** D5 O6 (`D:85`) states the stacked form exactly: ranges `[0, aud_percnt_stored)`, `[after aud_percnt_stored, cia_a)`, `[after cia_b, den_rec)`, `[after den_rec, aud_lazy_debt)`; the four exact audio counters through `am_chipset_aud_percnt`; the two exact CIAs of each side through `am_chipset_cia_exact`; **nothing after `aud_lazy_debt`**, and `cia_lazy_*` named nowhere in the function. The alone form is dropped: the draft says it states no form for a tree without R0559 (`D:3`, `D:33`). The tail assertion is restated to **pin adjacency** of the four fields (`D:33`); R0559's own pin is replaced, not rewritten around. D7.5 (iii) (`D:114`) corrected: R0559's level (a) counts for `am_machine.c` **stay**; level (d)'s `am_chipset_state_equal` row and a new `am_chipset_cia_exact` `memcpy` row change. D6 (a) (`D:95`) and (d) (`D:101`) follow. T3 M15 (`D:122`) gains the stacked positive case; T4 gains (o) and (p) (`D:106`). Findings 10.1: `F:280-281`. The stacked prototype in the re-run uses exactly this tail and assertion. |
| **B2** invariant 5 false after `am_machine_reset`; harness did not check it; evidence said it did | **Fixed.** Invariant 5 restated (`D:49`): it holds after `am_chipset_reset` and `am_chipset_init`; across `am_machine_reset` the fields are (3, 252) on return, which invariant 1 gives from (0, 0), and that is checked by invariant 1 and the Reference digest (your second form). Invariant 1 carries the sentence (`D:45`). T2 (`D:121`) binds the checks as restated, each with its own counter, and says I1 at a read or write is checked as `debt == 0` (C10). The harness has an invariant-5 counter and an I1 check at `am_machine_reset` (counts above). Evidence sentences corrected: findings 0.2 (`F:12`), the section 6 row (`F:211`), M12's row and text (`F:237`, `F:246`), the risk-8 sentence that said the defect was answered from the start (`F:298`), and the T3 M12 text (`D:122`): M12's catch is now attributed to I5 and I1, and revision 1's attribution is labelled as wrong. Disposition (iii) renamed **(iii-CIA)** and restated (`D:101`): no CIA timer started, so the stored CIAs equal the exact ones and the fields lie after `clxdat`; `test_timing_master_clock.c:921` has (3, 252) and (43, 212) at its two ends, and the draft says so. |
| **B3** claims that their citations do not carry | **Fixed, each item.** (a) `Q:7` rewritten: this release's PC figures (+2.3 / +2.1 / -1.4 / +2.1 %; 0.7-2.9 points stacked), and the -4.4 to -5.7 % labelled as R0545's P1 on another host. (b) D10 (`D:135`): R0545's P1 figure named as such, cited to findings **5.6**, not 5.5. (c) Risk 1 (`F:291`) brought to section 8's figures (about 7 of ~667 instructions, about 1.0 %, 1.55 IPC, about 1.0 k cycles) and cited to 5.6. (d) A1.3 (E) (`D:149`): 40.9 accesses a field on *Capricorn One* from `counters.txt`, with R0545's 24.5 labelled; findings 2 (`F:42`), 5.5 (`F:188`) and risk 7 (`F:297`) likewise. (e) `F:183`: five repetitions (the run was planned for seven and cut at five). (f) `F:181`: "about 1.0 %". (g) `F:253`: says no gain for the design alone and 0.7-2.9 points stacked. (h) `R:45`: "not distinguishable from zero alone, 0.7-2.9 points on top of R0559's prototype". (i) risk 7 cites 5.5; the host-load caveat cites 5.4 and "4 to 24" (`F:308`). A check of the other figures in section 5.4 against `ab_summary.txt` and `ab2_summary.txt` found no further mismatch. |
| **B4** "Q3 b" rendered as a quotation he never gave | **Fixed.** Quoted in full: his answer *"R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"* and option b of R0559's Q3, labelled as the session's text chosen by his letter, *"Ti porto i numeri della seduta e decidi tu cosa viene dopo (CIA, governatore, altro)."*, from `r0559-wt/releases/R0559_Lazy_Audio/docs/domande_ratifica.md:43` and `:52`. Applied in the draft (`D:8`, and D10 `D:135`), the Release Document (`R:17`) and the questions (`Q:11`). R0561's Q1 is framed as his decision under that clause: "Se il CIA viene dopo è quindi una tua decisione; questa domanda è quella decisione". The paraphrase "if rule L still fails, bring me the numbers" is removed everywhere (grep: none left outside the review and this file). |

## Non-blocking findings

| item | disposition |
|---|---|
| **C1** name the departure from A1.5 (1) | **Fixed.** D1 (`D:27`) states that this amendment defers *events* (a disabled source's underflow with all its effects), why it is licensed, that section 17.3's "exact colour clock" is met for every source that can raise `/IRQ`, that a masked source's data bit is set at the payment under his R0545 Q1, and carries R-LC-TIMER-OUT's trigger into D1. Findings 5.3 (`F:162`). |
| **C2** invariant 2's H | **Fixed, option (a).** H defined independently in D2 (`D:46`); D3's parenthesis rewritten (`D:60`); the harness steps a copy of the exact CIA with the reference tick. M2 and M19 now violate I2 (counts above). T3 names it (`D:122`). |
| **C3** the `am_chipset_cia_exact(` count | **Fixed.** `D:97`: five textual sites in three functions, counted unrolled: `am_chipset_disk_drive_pins` 1, `line_barrier` 2, `am_chipset_state_equal` 2 (one loop over `which`), defined once; the script says loop or unrolled. |
| **C4** D6 (a)'s allow-list | **Fixed.** `D:95` lists `am_chipset_init`, `am_chipset_reset`, `am_chipset_custom_write`'s INTREQ tail, `am_chipset_disk_sense`, `am_chipset_disk_drive_pins`, `am_chipset_disk_index`, `am_chipset_fire_pins`, `am_chipset_tick`'s CIA block, TOD and INTREQ latch, `machine_step`'s RESET overlay read (`am_machine.c:740`), `line_barrier`, `guest.c`, `main.c` and, outside `src/`, `refexport.c:440`. |
| **C5** D6 (d)'s prefix dispositions | **Fixed.** `D:101`: R0559's list is extended, not restarted; REF added (and W(i), C), with `test_denise_collisions.c` linking `aminds_reference` (`CMakeLists.txt:2833`); (iii)'s reason corrected (B2). |
| **C6** places in R0559's real code R0561 must restate | **Fixed as text.** D7.5 (v) (`D:114`) and T6 (`D:125`): "every file that pins it, found by grep": `check_smp_barrier.sh` B12, R0532's `mutate_tier_check.sh`, R0543's `mutate_default_flip.sh`, `tests/r0542_frozen_view.py`, `CMakeLists.txt:163`, and the others. "Unchanged" is stated as a possible measured result, with the measurement on this host: stacked on R0559's code `sizeof(am_chipset_t)` 568 -> 576 and `sizeof(am_machine_t)` stays 1,486,048 (`F:283`). |
| **C7** the cap's reason | **Fixed.** `D:40`: a latch of 0 underflows on every tick (`am_cia.c:107-109`), so a payment can contain 255 underflow ticks per running timer, at most 510 calls of `am_cia_e_tick` for the pair. |
| **C8** O7 against D6 (a)/(c) | **Fixed.** `D:86`: `am_chipset_init`'s zero is its `memset` (`am_chipset.c:251`); `D:95` names the file-scope tail `_Static_assert` among the admitted sites of the lazy fields. |
| **C9** `unsigned which` instead of a pointer | **Adopted.** `D:69-70`: both entries take `which` (< 2), as `am_chipset_cia_exact` does; `cia_for_cycle` (`am_memory.c:250-271`) is changed at Gate 3 to return the index, its follow-up tests (`:611`, `:703`, `:731`) become index tests. The aliasing blind spot is removed from D6 (`D:104`) and T4 gains (q) (`D:106`). |
| **C10** I1 at reads and writes | **Fixed.** `D:121` states the check's form (`debt == 0`) and why; `F:211` too. |
| **C11** coverage of the new path | **Fixed and measured.** The harness now counts disabled underflows, chain feeds and one-shot stops (numbers above); `F:199`, `F:211` say revision 1 did not count them. `D:121` binds them. |
| **C12** L1's generality | **Fixed.** L1 stated once for every n and every state (`D:59`, `F:154`); M20 cites it (`D:122`). |
| **C13** Q3 (b)'s reason | **Fixed.** `Q:36`: S1 on (1) and (3) gives R0560 and R0561 together; attributing R0561 alone needs S1 on (2) too, which is option a. |
| **C14** the store-to-load stall upside | **Fixed.** Named as an unestimated upside, not a floor, in findings 8 (`F:254`) and A1.4 (`D:156`). |
| **C15** ADR-0022 D4's "adds no resettable state" | **Fixed.** Amends bullet (5) (`D:5`): the phase stays stateless; the new state is representation (D2). |
| **C16** process history in the ratifiable text | **Fixed.** Removed from `D:3`, `D:10`, `D:17` and D6's introduction (`D:93`); the history is in this file. |
| **C17** M20's sentence | **Fixed.** The composition argument f∘f^n = f^n∘f = f^(n+1), by L1 (`D:122`). |

## Also changed, not asked for
- Draft A1.1 (`D:17`) said the amendment was "the ratifiable form of R0545's prototype P1", which contradicts A1.3 (A) (the form is call-counted, not P1). Reworded to R0545's candidate C1 in a call-counted form.
- The first M18 build read 0 of 100 seeds (`E:mutants.txt:18`). The reason is **not recorded and was not reconstructed**; `F:241` and `F:309` say so (review Q3 asked that it be recorded).
- `E:diff_harness_result.txt` carries a one-line note that it is revision 1's result.

## Noted, no text change
- The review's recommendation that the ledger count a ratified amendment as an architectural decision record, and its scope note (SIMD Paths' objective is Denise and Paula; R0561 rides under R-SPEED-SPOOKY by his decisions), are for the closure audit.

## Not done (carried to Gate 3 and Gate 4, as the draft's bounds paragraph says)
- The Oracle, the barrier stream with groups and the bus trace on a build stacked on R0559's **real code**: they were run on the stack with R0559's prototype E2 in Gate 0 (`F:207`, said so). Only the differential harness was run on the real code.
- The cores schedule, *Spooky Town*'s `oracle frames`/`oracle audio` on the final form, M15 and its stacked positive case, the machine-level STOP-and-write case, `check_cia_lazy_structure.sh` as a script, the list of suites that read a CIA directly, and the board.
- Only M12, M2 and M19 were re-run with revision 2 of the harness; the other mutants keep revision 1's table rows.
