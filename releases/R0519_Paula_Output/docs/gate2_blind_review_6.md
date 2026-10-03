# ADR-0067 revision 7 — blind Gate 2, attempt 6

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, frontmatter
default; effort not read; no fallback observed), blind, 2026-10-03, against
revision 7, its release document and spec, attempts 1–5 and their
dispositions, register rows R-DN1, R-DN4, R-DN7, R-DN8, R-PA1, R-PA3, R-PA4,
E-0063-D1.2, the Manifest, the Roadmap, ADR-0029/0041/0045/0046/0054/0056/
0063/0064/0066, R0518's spec and frozen test, R0517's release document and
the code. Every finding is recorded with its evidence and fix, followed by
the dispositions.

---

**Verdict: FAIL.** One finding is BLOCKING: the ADR applies its rule for when Paula's output may read the bus process's entries in two inconsistent ways, and the alternative it withdrew (revision 6) was rejected on the stricter of the two. The ADR has to adopt one rule and re-decide revisions 6 and 7 under it. Otherwise sound: every sample bit-identical, every path through `am_machine_line` delivers by the same step boundary, the hash schedule-independent, R0518's frozen test untouched, every citation opened carries its claim.

**What is genuinely new:** a second consumer of the per-line record with no machine-visible output; the first consumer of a still-open record (its prefix processed at the barrier); the sink call moved to ring delivery; the filter state's owner changed; a persistent machine-level reset-only digest list. A new ADR is required (§7.5, §6.3, §14.4).

**Dispositions of attempts 1–5:** attempts 1–4 applied; attempt 5 #1 and #3–#16 applied; #2 only partly (A3.5 amended, A3.1 not; R-PA1's triggers do not fire on a board reading before R0520 — finding 2); the revision 6 withdrawal is what finding 1 contests.

**Answers.** (1) Inputs and arithmetic (`am_chipset.h:1867`, `:1825`; `am_chipset.c:7717–7750`, `:7662–7710`; state `am_chipset.h:2881–2882` zeroed only by `am_chipset_reset`, `am_chipset.c:683–697`, called only at `am_machine.c:179`, `:521`, each preceded by a reset append `:173`, `:520`); TAP at the Reference's point (`am_bus.c:107`, `:154–160`, `:189–193`, `:240`), at hpos 0 in record N+1 (`:98–105`); wrap step, k-line step, machine reset (nested reset reads `cck` 20 at `:240`), RESET instruction, attach/detach (`am_bus.c:862–885`), no sink, deferred (`am_bus_den_defer` copies the record including Paula's list, `am_bus.c:1183–1194`; slot guard `:1136–1141`) — all exact. Board: drives `am_machine_step` (`guest.c:515–522`, `:828–853`), samples in `gov_present_and_track` (`main.c:1249–1252`), sees 0–4 pairs fewer; 39→43, 46→50 right but incomplete as a declaration (finding 2). (2) 4 TAPs + ⌈227/66⌉ = 4 RESET (`am_cpu.c:1302`) + 1 = 9 against 16; flag `am_chipset.h:2755`, set `am_bus.c:1136–1141`, `:1221–1223`; ring 8; persistent list corrects `am_machine.c:886`, `:942`. (3) Digest as `am_den_record_close` (`am_denise.c:1997–2016`); order deterministic, schedule-independent. (4) Every quoted clause matches its source (ADR-0046 `:84–99`, `:86–87`, `:119–121`, `:210–215`, `:223–224`, `:233`; ADR-0045 `:85–110`, `:111–120`, `:266–270`, `:331–341`; ADR-0063 `:36`, `:51–52`, `:58–60`, `:83`, `:99`, `:100`, `:124`, `:181`, `:203`; ADR-0064 `:44–47`; ADR-0066 `:53`, `:101`, `:127`; ADR-0056 `:1807–1808`, `:1825`); undeclared: ADR-0056 A3.1, A3.2(1), A3.5's restated figures (finding 2), ADR-0063 D2 (e)'s "`am_bus_t` … by value" (note 7); R0518's frozen signatures unchanged (`test_denise_process.c:144`, `:256`, `:249`, `:251`; `CMakeLists.txt:2147–2148`). (5) Citations carry (Manifest §17.3 `:1970–1976`, §17.6 `:2032`, §13.5 `:1536–1544`, §28.3 `:2744`, §36.2 `:3737ff`; Roadmap 290; R0517 doc 77–78; R0518 spec §1, §2, §6 T5, §8); register mostly accurate (notes 9–11); §17.3 see finding 1; ownership correct.

## Findings

**1. BLOCKING (§17.3, §13.5, ratified ADR-0066; §7.3): the rule for when Paula may read the record is applied inconsistently.** Revision 6 was withdrawn because "between barriers the open record is state no barrier has published" (ADR:361–363; Status). Revision 7 does what that forbids: (i) processes record N at its close, before barrier N publishes it (ADR:122–123; `am_bus.c:98–105`); the board has no barriers (ADR:34–35), so every board sample comes from an unpublished record; on the host (iii) and (iv) read the open record between barriers (ADR:129–135; the board detaches mid-line between steps, `guest.c:538`, `:669`, `:415`, and resets in `ks_field`, `main.c:2390–2423`); ADR:181–182 ("On cores, as on the host, … reads the open record only at a barrier's step boundary") is false for the host. Ratified ADR-0066 justifies the host replay at the line's close by equivalence, not publication: "Record N cannot change after its close; … rows go to presentation, which is outside the published state" (`0066:162–167`); §17.3's line-start clause met "because Denise publishes only at barrier N+1" (`0066:147`). The same equivalence covers entries already appended to an open record: immutable once appended (ADR:167–169, fact 5), the bus process stopped at every host step boundary, Paula publishes nothing back (§17.3 `:1976`), delivery is presentation. Applied literally, revision 7's rejection reason would forbid ADR-0066's host replay too. The choice decides whether ratified ADR-0056 A3.5 is relaxed and A3.2(1) eroded; under §7.3 Historical Fidelity (the board's queue exact at the field sample) ranks above Performance (one cursor compare per step); Decision (3) asks for a narrower reading than the rule the design depends on. **Fix:** one rule for (i)–(iv), the cores paragraph and the Alternatives — (A) ADR-0066's rule: on the host Paula may process any entry already appended wherever the bus process is stopped; on cores the open record only at a barrier; under (A) revision 6's per-step production is admissible on the host and should be re-weighed (recommended: it removes the A3.5 amendment and R-PA1's board half), Decision (3) staying as the cores and exporter reading; or (B) a strict publication rule, unworkable for the board until it runs on barriers. Correct ADR:181 and re-frame Decision (3).

**2. CONDITION (§6.3, §11.1), if revision 7's board timing is kept:** A3.1's premises become false ("At that instant the tap has produced audio up to the field's end in Amiga time, within one 64-CCK tap", `0056:1433–1437`; "At the sample instant production is `cck_now` / 64 by construction", `:1490–1492`); A3.2(1) is binding on the scale and R-PO, 65,508 ≤ `rs_step_end` ≤ 65,561 (`:1558–1563`), its floor 2.9 units under the nominal equilibrium (`:1596–1601`); the controller moves 41/64 = 0.64 units per pair (`am_audio_rpi4.c:779–794`; `0056:1441–1443`), so a last-field shortfall of up to 4 pairs moves `rs_step_end` by up to ≈ 2.6 units — most of the margin; R0454 froze with it holding six of six (`PLATFORM_OUTPUT_MILESTONE_STATE.md:83`); A3.5 restates 39/46 at `:1848–1851` and `:1858`. Fix: amend A3.1, assess A3.2(1), amend every restatement, give R-PA1 a board trigger. Disappears under option (A).

**3. NOTE (D5):** pin the TAP append after the hpos-0 delivery (`am_bus_deliver_samples`, then `am_bus_deliver_rows`) — the Reference's order (`am_bus.c:189–193`, then `:240`), on which the nested reset's exactness rests.

**4. NOTE (D3):** the deferred schedule "skips (i) and (ii)" (ADR:175) then processes the open prefix at the boundary, which is (ii); spec §2 says "(both schedules)". Fix: "skips (i); (ii) without the S+k−2 lag".

**5. NOTE (fact 5, ADR:38):** "no state between taps" contradicts fact 1; say "the stage's state changes only at taps".

**6. NOTE (§17.6, `Manifest:2032`):** Paula's samples disclosed as "synthesised one line behind"; state the ADR is within it, read as an upper bound.

**7. NOTE (ADR-0063 D2 (e), `0063:100`):** "`am_bus_t` … by value" with exceptions; `paula_ring_r` lives in `am_bus_t`; add it to the exception list in §Amends (the code hashes by name, `am_machine.c:855–878`); state that `am_machine_reset` leaves the persistent list untouched.

**8. NOTE (ADR-0046 D2, "a faulting cycle publishes no sample"):** a failed hpos-0 clock now also leaves earlier taps' samples undelivered (ADR:205–206); add to §Amends.

**9. NOTE (R-DN8):** R-DN4's own word is "mid-step" (`0066:211`), not "inside `on_frame`".

**10. NOTE (E-0063-D1.2):** add a fallback owner (the Scanline Skeleton milestone).

**11. NOTE (R-PA1):** name ADR-0069's release as R0521 (R0517 release document, line 78).

To re-attempt: resolve finding 1 with one rule, re-deciding revision 6 against 7 under §7.3 with Decision (3) re-framed; then finding 2 if revision 7's board timing is kept, and notes 3–11. Nothing sends the release back to Gate 0. Gate 3 stays escalated under the Gate Model Policy.

---

## Dispositions (applied in revision 8)

| # | disposition |
|---|---|
| 1 | **Accepted, option (A)**: one rule, ADR-0066's equivalence rule — on the host and deferred schedules Paula may process any entry already appended at any point where the bus process is stopped; on cores the open record only at a barrier's step boundary. Under it revision 6's per-step production is admissible on the host and ranks higher under §7.3 (the board's queue exact, no relaxation of ADR-0056); revision 8 adopts it. Revision 6's withdrawal reason is retracted in the Status and Alternatives. Decision (3) is re-framed to the cores reading only |
| 2 | Disappears under option (A): ADR-0056 is not amended; R-PA1 loses its board half |
| 3, 5–11 | Accepted as worded |
| 4 | Dissolved rather than applied as worded: revision 8 redefined (ii) as the end of every step, so the deferred schedule skips (i) and that (ii), and processes at the boundary (review 7, note 10) |
