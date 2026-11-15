# R0561 Gate 2 - Architecture Review, attempt 3 (blind delta)

**Under review:** ADR-0022 Amendment A1, draft revision 3 (`releases/R0561_Lazy_CIA/docs/adr_0022_a1_draft.md`), with `docs/gate2_response_2.md`, the Release Document, `docs/domande_ratifica.md` and `docs/research/r0561_lazy_cia/`.

**Trees read:**
- R0561: `/home/francesco/aminds-build/r0561-wt`, branch `r0561-gate0`, head `c5940da2`. `git diff --stat ea11ce18 HEAD -- src include tests tools` is empty, so its code is `ea11ce18`'s. Revision 3 changes six text files only (`git diff --stat 293751d1 c5940da2`).
- R0559: `/home/francesco/aminds-build/r0559-wt`, branch `r0559-gate0`, head **`9d66c5b8`**. This is one commit past the `e106a949` the draft cites. `9d66c5b8` commits the two runner edits that were uncommitted at `e106a949` (`mutate_smp_bar.sh`, `mutate_default_flip.sh`). `src/` and `include/` still equal `7bb9df81`. `adr_0041_a1_draft.md` was last changed at `66f718b9`, an ancestor of `e106a949`, so the quoted lines are the same at both heads. R0559's Gate 3 is still open: its evidence and notes are untracked.
- Also read: R0562 A's branch `r0562-a-gate3` at `75acaac2` (for R3-C5), and `main` at `e898b787` (the ledger).

**Reviewer:** `gate-architecture-review` on Opus 5.5, the frontmatter default. The Machine Timing override does not apply. The effort level cannot be observed from inside the subagent.
**Method:** reading only. Nothing was built or run, nothing was committed, and no ROM or ADF byte was read. `D:N` is the draft at line N, `R:N` the Release Document, `Q:N` the domande, `F:N` the findings.
**Authority:** this is a recommendation to Francesco. Gate 2 approval is his.

---

## 1. Verdict

**PASS (recommended).** There are no blocking findings and eight non-blocking ones (R3-C1 to R3-C8):
- R3-C1 and R3-C8 should be fixed before he answers Q4 and Q1.
- R3-C2 to R3-C4 should be fixed before ratification.
- R3-C5 should be added to the Gate 3 bounds.
- R3-C6 and R3-C7 are record and precision.

Attempt 2's two blocking findings are resolved in the tree. Revision 3 adds no design change, and I found no new error that changes an invariant, a payment point, an observation point or a proof.

## 2. Attempt-2 findings, verified against the trees

| item | verified at | state |
|---|---|---|
| **R2-B1** (ADR-0041 A1 sentences) | **D:5 (6)** quotes *"at the end of the struct, after its last member"*. That is a verbatim substring of `r0559-wt/releases/R0559_Lazy_Audio/docs/adr_0041_a1_draft.md:32` (the original continues ", documented beside ..."; the substring is not distorted). **D:5 (7)** quotes *"compares every byte of the chipset except those of `aud_percnt_stored`, `aud_lazy_debt` and `aud_lazy_left` (and `den_rec`, as today) by `memcmp` over the ranges between them"*. That is verbatim from `:82`. The two code statements are cited correctly: the `_Static_assert` and its comment are at `r0559-wt/src/machine/am_chipset.c:5791-5798`, and the message string is quoted exactly. The `state_equal` comment, *"the two representation fields are the struct's last bytes"*, is at `am_machine.c:1588-1596`, verbatim at `:1593`. D:33 now says "superseded", and the self-contradiction is gone. D:160 now says O4 is extended and D2 and O5 are amended. **Q4 (Q:38-50)** tells him in plain words: *"Ratificare R0561 vuol dire modificare anche queste due frasi"*. It quotes both sentences verbatim with file and line, and his R0559 answer verbatim. R:74 carries it. | **Resolved.** There is a completeness residue on further restatements of the same premise: R3-C1 (non-blocking). |
| **R2-B2** (the form without R0559) | R:45 and R:52 now say the proofs run on R0559's code plus R0561, against R0559's code as the unchanged machine, and that no form without R0559 is built. D:124 (T5) says the same. I grepped "alone" in R, D and Q. Every remaining hit describes Gate 0 evidence or the size of the gain (D:122 "the hash alone", D:137, R:45, R:67, Q:5, Q:7, Q:36). None requires a build. | **Resolved.** R3-C5 is a related point about the R0562 A layer. |
| R2-C1 "pure" | D:23 now reads "On a tick with **no underflow**", and the disabled-underflow parenthesis cites `am_cia.c:107-121` (`timer_step`'s underflow branch) correctly. | resolved |
| R2-C2 | D:46 | resolved |
| R2-C3 writer lists | D:99. Every site checks out: `:676`, `:684` (`icr_mask`); `:697`, `:768`, `:580`, `:582`, `:117`, `:119` (`cra`/`crb`); `:104` (decrement), `:109`, `:593`, `:596`, `:691`, `:762` (counters); `:590`, `:618`, `:624`, `:36-37` (latches); and the `memset` at `:20`. | resolved |
| **R2-C4** state after `am_machine_reset` | D:49. `am_timing_reset` zeroes `cck`, `hpos` and `vpos` (`am_timing.c:115-117`), and is called at `am_machine.c:214`. The sequence is `am_machine.c:259-272`, ending at `cck` 20. TOD ticks only at post-tick `hpos == 0` (`am_chipset.c:7807-7814`), and the sequence reaches `hpos` 1..20 with no wrap, so it contains no TOD tick. The first E tick is evaluated (`left` 0 after `am_chipset_reset`), and it arms CAP because both timers are stopped (H = `UINT32_MAX`). The other three are skipped, giving (3, 252). `am_cia_reset` is `am_cia_init` (`am_cia.c:63-64`), and `tod_running = 1` is part of the init state (`:38`). Four E ticks on stopped timers with both pulses 0 only rewrite the pulses to 0 (`:138-139`, then both START tests fail). So "the CIAs equal `am_cia_init`'s state" is true. | **Resolved.** One wording nit: "Both CIAs are stopped, so the E tick at `cck` 5 is evaluated" gives the wrong cause. It is evaluated because `left` is 0; it is armed at CAP because the timers are stopped. |
| R2-C5 | D:120 and D:114 (viii). `r0559-wt/.../bus_trace_r0559.c:122-126` hashes `cia_a.ta`, `.tb` and `.icr_data` stored, as stated. | resolved |
| R2-C6 | D:112: `:7791`, `:8114`, `:8146`, `:8166`, `:8196`, `:8204`. | resolved |
| R2-C7 | D:3: "Every other `file:line` is at `ea11ce18`". | resolved (see R3-C7) |
| **R2-C8** CNT into a timer | D:143. Timer A steps only under `START && INMODE == 0` (`am_cia.c:168-169`). Timer B steps only on INMODE 00, or on 10/11 with `ta_underflowed` (`:182-190`). Neither `timer_step` (`:99-123`) nor `am_cia_e_tick` (`:125-193`) names `cnt_ext`: the grep finds it in `am_cia.c` at `:50`, `:326`, `:329` and `:398` only. The quoted comment is at `:178-179`, inside the cited `:174-180`. `am_cia_cnt_pin` has no caller in `src/` or `tools/` (only `tests/machine/test_cia_serial.c:80,82` and R0419's copy). **So the unreachability argument holds**, and the trigger is recorded in R-LC-OBS (D:161). | **Resolved.** Two wording defects: R3-C2 and R3-C3 (non-blocking). |
| R2-C9 | (a) D:3 and D:127. (b) D:114 (vi): the cited lines `mutate_smp_bar.sh:69-71` and `mutate_default_flip.sh:85-86` are correct at `9d66c5b8`. (c) R0560 is gone from the visit everywhere. | resolved (see R3-C5, R3-C6) |
| **R2-C10** entry contract | D:69-70. `am_cia_read` and `am_cia_write` return `am_status_t` (`include/aminds/am_cia.h:211-212`). `am_memory.c:700-702` is the early return *"no write happened: nothing to re-derive"*, which the overlay (`:703-706`) and pin-event (`:731-733`) follow-ups depend on. `am_cia_write` fails only before any state change (NULL, not initialised, `reg > 0x0F`: `am_cia.c:602-610`), and `cia_for_cycle` masks `reg` to 4 bits (`am_memory.c:260, :267`). | **Resolved.** One precision defect: R3-C4. |
| R2-C11 | R:15 quotes the whole answer, matching `R0558_Spooky_Core0.md:51`. | resolved |
| R2-C12 | Q:3, Q:11, Q:15 are updated for attempt 2. | resolved, and recurs once this attempt runs (R3-C8) |
| R2-C13 | F:14 and F:180 against `r0545_bus_cia/01_findings.md:252` (the -4.4 to -5.7 % serial-run figure and the -7 to -9 % bus-process figure). | resolved |
| R2-C14 | D:114 (vii); `check_audio_lazy_structure.sh:362-371`. | resolved |

## 3. Blocking findings

None.

## 4. Non-blocking findings

- **R3-C1 - The tail premise is stated in more places than the "two" D:5 lists (fix before he answers Q4).**
  - D:5 says *"The two statements of the same premise in R0559's code are annotated with them"*. Q:45 tells him *"Il resto dell'ADR-0041 A1 non cambia"*.
  - R0559's tree states the premise in further places:
    - (a) the header comment at the declaration itself, `r0559-wt/include/aminds/am_chipset.h:2913-2919`: *"They must stay the struct's last bytes: am_chipset_state_equal's ranges (A1 D5 O5) end at aud_lazy_debt"*. Gate 3 will add R0561's two fields directly below it, so the comment becomes false at the place it describes.
    - (b) the label of R0559's structural check, `tests/check_audio_lazy_structure.sh:340`: *"am_chipset.c's assertion that the two representation fields are the struct's last bytes"*; and its comment at `:57-58`, *"it misses the debt at the struct's end"*.
    - (c) the ratified ADR-0041 A1 D6 (d) parenthetical, `adr_0041_a1_draft.md:110`: *"(it misses the debt at the struct's end)"*.
    - (d) R0559's declared patches that carry the same text (`releases/R0559_Lazy_Audio/tests/host/declared/*.patch`), which are re-cut anyway (D:114 (v)).
  - Why it does not block: in (c) the load-bearing claim, that a prefix comparison up to `clxdat` misses the debt, stays true after R0561. The audio debt still lies after the prefix; only the locative gloss loosens. No ratified rule changes beyond D2 and O5.
  - The fix:
    - list (a) and (b) among the code statements annotated at Gate 3;
    - say in D:5 and Q4 that `:110`'s parenthetical stands in substance ("after the prefix"), or annotate it;
    - so that "il resto non cambia" is exact.
- **R3-C2 - D11's "read only by" for `cnt_ext` is not exact (D:143; fix before ratification).**
  - `cnt_ext` is also read by `hash_cia` (`am_machine.c:1226`, `LH(x->cnt_ext)`), and by `memcmp` in `am_chipset_state_equal`.
  - The serial seam's own read is at `am_cia.c:326` (`cnt_old = cia->cnt_ext`). `:346` tests the copy, and `:326-329` is cited as "written" when the write is only `:329`.
  - The conclusion stands, because no code in `timer_step` or `am_cia_e_tick` names it. The hash and `state_equal` read it as machine state, and it is not deferred.
  - Restate the conclusion as "no timer path reads it (`am_cia.c:99-193`)", and drop the exclusive "only".
- **R3-C3 - "A ninth payment point" (D:143) miscounts.**
  - D4 has **three** payment sites (O1-O3; `cia_lazy_pay(` at exactly three sites, D:97) and **eight** observation points (O1-O8).
  - Correcting the CNT model would add a fourth `cia_lazy_pay(` site and a ninth observation point. D6 (b)'s "exactly three sites" count and T4 (d) are what would move.
- **R3-C4 - Two contract imprecisions in D4 (fix before ratification).**
  - (a) D:70: *"re-deriving an unchanged state is the identity"*. That is not true of `left`. After the payment `left` still holds its decremented value, and the re-arm sets it to `min(H-1, CAP)`. The re-arm is **valid** (invariant 1 allows O3 to re-arm, and invariant 2 holds after any re-arm), not the identity. Say "a re-arm of an unchanged state is as valid as after any write".
  - (b) D:69 says all three entries return `AM_ERROR_INVALID_ARGUMENT`. D:72 gives `am_chipset_cia_exact(const am_chipset_t *, unsigned which, am_cia_t *out)` with no return type and calls it "total".
    - State `am_status_t`, and the NULL-`out` case.
    - O5 runs inside `line_barrier` (a `void` function) and O6 inside an `int` predicate, so say what each caller does with a refusal. Structurally it cannot happen, as `which` is a literal or a 0..1 loop.
- **R3-C5 - The middle image is now R0562 A, and its overlap with R0561 is knowable (add to D:127's bounds).**
  - D:114 (ix) and `gate2_response_2.md:40` say R0562 A's files are not known to this branch. They are: `r0562-a-gate3` at `75acaac2` edits, among others:
    - `src/hal/rpi4/main.c`;
    - `src/hal/rpi4/guest.c` (hunks above `:906` and at `:1160`, so D6 (a)'s `guest.c:906, :1166` anchors move);
    - `src/hal/rpi4/CMakeLists.txt`, `include/aminds/am_bus.h` and `src/machine/am_bus.c` (`am_chipset_tick(` stays at `:130`);
    - `tests/check_smp_barrier.sh`, `tests/r0542_frozen_view.py` and `tests/check_cores_default.sh`. All of these are D7.5 (v)'s pin files.
  - It does not edit `am_chipset.c`, `am_machine.c`, `am_cia.c`, `am_memory.c` or `link.ld`, so there is no semantic overlap with the CIA design.
  - But image (3) is R0559 + R0562 A + R0561 (D:137), while T5's unchanged machine is "R0559's code" (D:124).
  - Bind Gate 3/4 to two things:
    - run T5's byte-identity rows against **the tree R0561 actually lands on**: R0559, or R0559 + R0562 A if A lands first;
    - re-measure `sizeof(am_machine_t)` there, since `am_bus.h` moves.
- **R3-C6 - Stale base statements (record).**
  - D:114 (vi) says the runner edits are "uncommitted in R0559's worktree at `e106a949`". They are committed at `9d66c5b8`, with the lines unchanged.
  - The same sentence's paraphrase of the lists misses some entries:
    - "every ratified release's" overclaims;
    - `mutate_smp_bar.sh` also lists R0543;
    - `mutate_default_flip.sh` also lists R0539, R0535 and R0536 (`tests/host`), R0555 and R0558.
  - Gate 3's re-verification "as frozen" (D:3) covers the substance.
- **R3-C7 - Cross-reference and anchor nits (record).**
  - D:5 ends "its D5 O4 is extended (**A1.5**)". This draft has no A1.5 (its sections stop at A1.4), and O4's extension is stated at D:160 (A1.4).
  - O1 is anchored at `am_chipset.c:7798-7805`, which starts inside a comment. D7.3 anchors the same block at `:7791`; use `:7791-7805`.
  - Amends (4) cites `:7782-7790` for the discarded-status comment, which begins at `:7780`.
- **R3-C8 - The domande and the Release Document go stale with this run (fix before he answers).**
  - Q:3 says *"il tentativo 3 non è ancora eseguito"*. Q:11 says *"il tentativo 3 è il passo successivo se non dici di fermarti"*. Q:15, option (c), is *"nessun Gate 2 del terzo tentativo"*.
  - R:3 says "Gate 2 attempt 3 is next". R:78 orders "His answers; Gate 2 attempt 3 ... Not before", but attempt 3 ran before his answers. Q:11 discloses that ordering; R:78 contradicts it.
  - Update all of these with this attempt's outcome, and recast Q1 (c) as "mi fermo dopo questo Gate 2, l'emendamento resta bozza".

**Observations outside R0561 (not findings against it):**
- R0559's ratified text carries both "**RATIFIED 2026-11-15**" and "NOT RATIFIED: nothing here binds until Francesco ratifies it" in its header (`adr_0041_a1_draft.md:3`). R0561 rightly relies on the ratification recorded at `r0559-wt/docs/adr/0041-audio-quiescence-gate.md:206` and in the ledger. R0559 should fix its header at its freeze.
- `main`'s ledger row R0561 (`SIMD_PATHS_MILESTONE_STATE.md:88`) still says "his questions held to go with R0560's", and R0560 has ended.

## 5. New text re-checked (§6.4)

These new citations carry their claims:
- `am_cia.c:107-121`, `:125-196`, `:169`, `:183-188`, `:174-180`, `:50`, `:398`, `:38`, `:20`, `:36-37`, and every D6 (c) site.
- `am_chipset.c:7807`, `:7791`, `:8114`, `:8146`, `:8166`, `:8196`, `:8204`.
- `am_machine.c:212-219`, `:258-271`.
- `am_memory.c:700-702`.
- R0559's `am_chipset.c:5791-5798` and `:5797`, `am_machine.c:1588-1596` and `:1597-1617`, `bus_trace_r0559.c:122-126`, `check_audio_lazy_structure.sh:362-371`, `mutate_smp_bar.sh:69-71`, `mutate_default_flip.sh:85-86`, and `adr_0041_a1_draft.md:32` and `:82`.
- `docs/adr/0022-cia-8520-pair.md:151-152` ("adds no resettable state").
- `R0558_Spooky_Core0.md:51`.
- `r0545_bus_cia/01_findings.md:252`.

Imprecise but carried, non-blocking: `:326-329` and `:346` (R3-C2), `:7798-7805` and `:7782-7790` (R3-C7). **No citation fails to carry its load-bearing claim.**

## 6. The owner's words (the domande)

- **Verbatim, each found in its source:**
  - *"R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"* (`SIMD_PATHS_MILESTONE_STATE.md`, ADR-0041 `:206`);
  - option b, *"Ti porto i numeri della seduta e decidi tu cosa viene dopo (CIA, governatore, altro)."* (r0559 `domande_ratifica.md`), labelled as the session's text chosen by his letter;
  - *"Parallelo Si"* and *"R0560: Q1 c; Q3 a; Q4 a"* (ledger rows R0560 and R0561);
  - *"quando sul PC le immagini sono identiche saltiamo il test sulla board"* (ledger; R0558's sitting files);
  - *"R0558: L1 c0, L2 5, A3 a"* and *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*;
  - R0545's answer *"R0552: Q1 confermo; ...; Q6 sì."* (R0552's `q_domande_it.md`).
- **Q1 is framed as his decision** under his Q3 b (Q:11). Option (a) keeps merge and image (3) behind his numbers, and nothing argues against his words.
- **The visit matches what he set:** (1) R0559; (2) R0559 + R0562 A with R0562's core-0 probe (one *Spooky Town* boot); (3) R0561 only if he decides (Q:13, Q:30, D:137, R:28). No R0560 image remains.
- **Q4 is a real §6.3 consent question** and is honest about what ratifying amends. R3-C1 asks that its "il resto non cambia" be made exact.
- "Oracolo no" is carried and disclosed as carried and reversible (Q:54).

## 7. ADR vehicle, boundaries, Gate 3

- **ADR vehicle:** an amendment to ADR-0022 remains right, and **no new ADR** is needed. The design changes the representation inside ADR-0022's 8520 model and follows ADR-0041 A1.5, which names this amendment as its consumer (`adr_0041_a1_draft.md:174-176`). The two annotated ADR-0041 A1 sentences make this a cross-amendment, still not a new record. The ledger should count the ratified amendment as an architectural decision record.
- **Boundaries:** revision 3 touches none differently from revision 2.
  - Layer Responsibility and No Leakage: the index entries, with no raw CIA pointer beside its owner.
  - ADR-0022 D2: no pointer enters the chipset.
  - State Ownership: no clock copy.
  - Component Isolation: no CIA name in Denise, Paula or the SMP code.
  - No Hidden Coupling: the engine order and the shared tail are named.
- **Gate 3** on `gate-new-mechanism-implementation` (Opus), as decided once (D:9). Add R3-C5 to the bounds paragraph (D:127).

## 8. Recommendation to Francesco

**PASS** at attempt 3, recommended for his approval. R2-B1 and R2-B2 are resolved in the tree and in R0559's code, not only in the response's wording. The CNT argument, the entry contract and the post-reset state are correct in substance.

Before he answers, apply R3-C1 (make Q4's "il resto non cambia" exact) and R3-C8 (the stale lines). The other findings are text for the ratified version or the Gate 3 bounds. Whether to carry R0561 at all, at about 1 % of core 0, remains his Q1 and not this Gate's.
