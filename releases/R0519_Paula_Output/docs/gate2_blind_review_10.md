# ADR-0067 revision 11 — blind Gate 2, attempt 10

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, frontmatter
default; effort "high" read from the user-level settings' per-model entry,
the project settings setting none; no fallback observed; its agent file
still names Manifest v1.3, and it judged against v2.1 with Performance third
in §7.3), blind, 2026-10-03, against revision 11, its release document and
spec, attempts 1–9 and their dispositions, the register rows, the Manifest,
the Roadmap, the ADRs, R0518's spec and frozen test and the code. Every
finding is recorded with its evidence and fix, followed by the dispositions.

---

**Verdict: PASS WITH CONDITIONS.** Nothing blocking. Revision 11 can go to Francesco once two conditions are applied: condition 1 rewords the framing of Decision (1), condition 2 closes a gap in how `am_bus_den_wait` delivers samples. The design is exact: every sample bit-identical; on the host every tap's sample delivered by the end of the step that ran it, for every step-driven driver; the hash schedule-independent; R0518's frozen signatures unchanged; ADR-0056 untouched. Decision (2) ratifiable as framed.

**What is genuinely new:** a second consumer of the per-line record with no machine-visible output; the first model-path reader of a still-open record (clause (b)); the sink call moved to ring delivery; the filter's new owner; a persistent reset-only list correcting R-DN7. A new ADR is required (§7.5, §6.3, §14.4). §7.3: Historical Fidelity met (exporter partition unchanged; the board's queue as in the Reference); Architectural Correctness met apart from conditions 1–2; Performance one cursor compare per step plus delivery; Maintainability record machinery reused; Reproducibility bus-computed digest; §4.4 holds. Boundaries: §14.2/§14.3 kept; §14.4 declared; §15.6 correct (Paula: slots, write index, `ring_overflow`, cursor, filter; bus: read index, delivering flag); §16.2 accessor named and const; §16.3 declared.

**Attempt 9's dispositions:** all applied (#1 lines 124–128, swept; #2 141–150, 543–553; #3 245–251; #4 413–419, 261–264, 484–486; #5 152–158 and the row; #6 501–502 and register row 94; #7–#17 checked). Attempts 6–8 spot-checked and holding. Caveat: the `am_bus_den_wait` sentence (attempt 9 note 9) is applied as worded but incomplete (condition 2).

**Answers.** (1) Bit-identical (`am_chipset.h:1825`, `:1867`; `am_chipset.c:7717–7750`, `:7662–7710`; state `am_chipset.h:2881–2882` zeroed only at `am_chipset.c:683–697`, called at `am_machine.c:179`, `:521` each preceded by a reset append `:173`, `:520`; tap at `am_bus.c:240` after `:107`, `:154–160`, `:189–193`; close/open `:98–105`; CPU write at h after `enter_one_cck(h)`; RESET 132 CPU clocks `am_cpu.c:1302`; nested reset `cck` 20 at `:240`). Step-driven drivers exact (`refexport.c:145`, `:313`, `:318–336`; `guest.c:515–522`, `:828–853`; `main.c:1249–1252`, `:2390–2423`; tools R-PA2). Deferred exact at `am_machine_line` boundaries, unspecified for `am_bus_den_wait` after direct steps (condition 2). Non-stepping drivers at line closes and (iii)/(iv) (R-PA1); tone stage (`main.c:3128–3131`) in R-PA2. (2) 9 against 16; flag `am_chipset.h:2755`, the new check needed (Denise's at `am_bus.c:110` precedes it); ring 8 by alternation on host and deferred boundary incl. the hpos-0 failure path, not inside `am_bus_den_wait` (condition 2); free-slot count by value; persistent list corrects `am_machine.c:886`, `:942`, 128 chosen (R-PA3); accessor `am_status_t`, no TAP on failure as `am_bus.c:243`; re-entrancy refused from `on_sample` only, `on_frame` reset admitted and exact; slot reuse: deferred guard (`am_bus.c:1137–1144`) sufficient while Paula is at or ahead of Denise, host unguarded after a ring overflow (note 5). (3) FNV-1a 64 as `am_den_record_close` (`am_denise.c:1997–2016`), fields as specified, order fitting between `am_machine.c:866` and `:867`, schedule-independent; spec gap note 3. (4) Every quoted clause matches (ADR-0046 `:83–87`, `:99`, `:102–103`, `:118–124`, `:223–224`, `:233–234`; ADR-0045 `:99–103`, `:111–120`, `:268–270`, `:331–341`; ADR-0063 `:51–52`, `:58–59`, `:83`, `:99`, `:100`, `:124`, `:130–131`, `:181`, `:203`; ADR-0064 `:44–47`; ADR-0066 `:53`, `:75`, `:78`, `:85–88`, `:100–101`, `:127`, `:147`, `:162–167`, `:211`); undeclared, minor: the delivering flag's exclusions (note 9) and ADR-0063 D1 (2)'s "nothing is added" (note 10); R0518 signatures unchanged (`test_denise_process.c:144`, `:255`; `CMakeLists.txt:2147–2148`), its deferred run ending in a wait with nothing left for Paula; ADR-0056 untouched (A3.1 `0056:1433–1435`, A3.5 `:1809–1812` hold). (5) Citations carry (Manifest §13.5 `:1544`, §17.3 `:1970–1976`, §17.6 `:2034`, §28.3, §36.2 `:3737ff` with `e9217bda`; Roadmap 290, 296, 298; R0517 doc; R0518 spec §1, §2, §6 T5, §8; ADR-0054 D5 `:617–619`); two framing defects (condition 1), one wording (note 1); register rows with owners and triggers, A-0067-AUDIT missing a consequence (note 6), R-PA1's owner may freeze before its trigger (note 7); §15.6 correct.

## Findings

**1. CONDITION (§6.4, §11.1, §6.3):** the framing of Decision (1) is correct in substance but incomplete. Correct: clause (b) labelled as this ADR's reading, ADR-0066's method as ADR-0066 states it, §13.5 correctly quoted. (a) The text being read is never quoted: §17.3 `:1972` says Paula's output runs "beside them **from published state**", and `:1970` "At line start each process receives … Denise and Paula's output the bus process's line record"; line 136 paraphrases "runs Paula's output beside the bus process, feeding nothing into it", dropping "from published state", the strongest textual counter to (b). What makes (b) a reading rather than a deviation needing an erratum like E1 is §17.3's rule form, "any deterministic function of (a)–(d)" (`:1972`): record N's samples equal a function of record N as published at barrier N, which line N+1 may consume under (a) — ADR-0066's footing. (b) The rejected alternative is mislabelled: "the strict reading — only closed records" (line 548) is not §17.3's letter; closed records are unpublished until their barrier, admitted only by ADR-0066's equivalence (`:147`, `:162–167`); the literal publication reading cannot work for the board (attempt 6, option (B)) and is not offered; "…amended …, **or** consumers re-partition by stamp" should be **and** (under closed records the exporter's wrap-step tail taps move to the next field and the board loses up to four pairs; attempt 6 finding 2 also names A3.2(1)'s margin). (c) Line 147, "on **any schedule** where Paula reads only appended entries while the bus process is stopped", also covers a cores barrier read, pre-deciding C-0067-CORES's first option. **Fix:** quote `:1970` and `:1972` in clause (b) and state that the rule's function form makes equivalence a reading; line 548 → "the closed-records reading — ADR-0066's ratified equivalence applied to Paula's entries, unextended — under which the exporter must re-partition samples by stamp (R-PA1) **and** the board's queue misses up to four pairs at its field sample, so ADR-0056 A3.1/A3.5 must be amended and A3.2(1)'s margin reassessed (attempt 6, finding 2)", adding "§17.3's literal publication reading is unworkable for the board, which has no barriers, and is not offered"; line 147 "on any schedule" → "on a single-threaded schedule", the cores barrier read C-0067-CORES's question.

**2. CONDITION (D3, spec §2):** lines 226–229 have Paula "process every closed record up to the same serial before Denise's slots are freed", but `am_bus_den_wait` is missing from the delivery points (lines 206–209) and spec §2 says "processes" only; after direct steps up to 63 pool records can be pending (`g_pool[64]`, `test_denise_process.c:144`); without per-record delivery the 8-slot ring fills after two records, Paula stops before the entry, and `am_bus_den_wait` (`am_bus.c:1196–1207`) frees Denise's slots anyway — the slot later reused over Paula's unprocessed entries, unreported since the function is `void` (`am_bus.h:647`, frozen). **Fix:** on the deferred schedule `am_bus_den_wait` processes *and delivers* each record's samples before that record's row, alternating per record, and stops freeing slots if `ring_overflow` is set (the sticky flag returned by the next step or line); list it among the delivery points and in the ring-depth argument; a T5 sub-case: direct steps on the deferred schedule, then a wait.

**3. NOTE (spec §2):** `pa_digest` finalised at every close, including the reset-closed close in `am_bus_den_machine_reset_begin` (`am_bus.c:1229–1233`) before `bus_den_closed_push` copies it; state the overflow checks after both reset appends.

**4. NOTE (D5, R-PA2):** ten shared suites compare chipsets through `am_chipset_state_equal` (`test_disk_fifo`, `test_denise_sprites`, `test_timing_master_clock`, `test_ports`, `test_machine_interrupts`, `test_machine_cia`, `test_blitter`, `test_machine_skeleton`, `test_audio_sink`, `test_serial_uart`) and lose filter coverage silently once `aud_flt_*` leaves the chipset; name them in R-PA2 or provide a machine-level equality.

**5. NOTE (host slot reuse):** the host pool has two slots and `bus_den_open` guards only Denise's deferred pending count (`am_bus.c:1139–1144`); continuing after a ring-overflow `AM_ERROR_CAPACITY` can open a slot over Paula's unprocessed entries; guard on Paula's cursor or state that continuing after `AM_ERROR_CAPACITY` is unsupported, and have `am_paula_process` refuse a record ahead of an unfinished cursor record.

**6. NOTE:** A-0067-AUDIT's closed-records option should name the board consequence (ADR-0056 A3.1/A3.5 amendments).

**7. NOTE:** R-PA1's trigger can only fire after R0521 has frozen; name a successor owner (the milestone that adopts the stamp consumer).

**8. NOTE (lines 140–141):** "Paula, like Denise, publishes nothing the bus process consumes at the line's start" can read as false of Denise (her delta consumed at barrier N+1); tighten to "Denise publishes record N's one output only at barrier N+1 (ADR-0066 §Amends, D1 (3)); Paula publishes nothing."

**9. NOTE:** the delivering flag (lines 202–204) is in neither the ADR-0063 D2 (e) nor the ADR-0066 D1 amendment; add it to both, or hash it.

**10. NOTE:** annotate ADR-0063 D1 (2)'s "nothing is added" (a step-end delivery now exists); keep ADR-0046 D2's "never a hardcoded channel list" true by mixing through the moved side table.

**11. NOTE:** on the deferred schedule an attach or detach from `on_line` sends later records' samples to the old sink; state that (iii)'s sink attribution is exact on the host only.

**12. NOTE:** record why §17.3's rule (d), "processes scheduled before it in the line", is not invoked (§17.3 places Paula "beside them") — relevant to A-0067-AUDIT.

**13. NOTE (spec §4):** tests that `on_sample` calling attach, detach or reset returns `AM_ERROR_INVALID_ARGUMENT`, and condition 2's case.

Decision (1) ratifiable once condition 1 is applied (condition 2 and the notes are specification-level); Decision (2) ratifiable as framed. Nothing sends the release back to Gate 0; Gate 3 stays escalated.

---

## Dispositions (applied in revision 12)

| # | disposition |
|---|---|
| 1 | Accepted as worded: §17.3 `:1970` and `:1972` quoted in clause (b) with the rule's function form; line 548's alternative relabelled, "or" → "and", A3.2(1) named, the literal publication reading stated as unworkable and not offered; line 147 "on a single-threaded schedule" |
| 2 | Accepted as worded; T5 sub-case added |
| 3–13 | Accepted as worded (note 5: `bus_den_open` guarded on Paula's cursor too; note 9: the flag added to both amendments; note 7: successor owner the milestone that adopts a stamp consumer) |
