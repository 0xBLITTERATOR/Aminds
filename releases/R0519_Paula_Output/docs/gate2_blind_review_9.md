# ADR-0067 revision 10 — blind Gate 2, attempt 9

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, frontmatter
default; it reports effort "high" read from the user-level settings file's
per-model entry, the project settings setting none; no fallback observed;
it notes that its agent file still names Manifest v1.3 and that it judged
against v2.1 as instructed), blind, 2026-10-03, against revision 10, its
release document and spec, attempts 1–8 and their dispositions, register
rows R-DN1, R-DN4, R-DN7, R-DN8, R-PA1, R-PA3, C-0067-CORES, A-0067-AUDIT,
E-0063-D1.2, the Manifest, the Roadmap, the ADRs, R0518's spec and frozen
test, R0517's release document and the code. Every finding is recorded with
its evidence and fix, followed by the dispositions. (The harness marked the
output because it named the user settings file; it contained no
instruction.)

---

**Verdict: FAIL.** One BLOCKING finding under §6.4: one sentence describes ratified ADR-0066's method in terms ADR-0066 does not support — the same kind of defect as attempts 7 and 8. The design is exact: every sample bit-identical; on the host every tap's sample delivered by the end of the step that ran it, for every step-driven driver; the hash schedule-independent; R0518's frozen signatures unchanged; ADR-0056 untouched. Five conditions, eleven notes; nothing sends the release back to Gate 0; with finding 1 fixed and conditions 2–6 applied the reviewer expects PASS WITH CONDITIONS.

**What is genuinely new:** a second consumer of the per-line record with no machine-visible output; the first model-path consumer of entries of a still-open record (host: every step end, attach/detach, reset — clause (b)); the sink call moved to ring delivery; the filter's owner changed; a persistent machine-level reset-only list correcting two latent R0518 defects. A new ADR is required (§7.5, §6.3, §14.4). §7.3: Historical Fidelity met (exporter partition unchanged; the board's queue as in the Reference, ADR-0056 A3.5's premise holds); Architectural Correctness met apart from findings 1–6; Performance one cursor compare per step plus delivery; Maintainability record machinery reused; Reproducibility bus-computed digest; §4.4 holds. Boundaries: §14.2/§14.3 kept; §14.4 declared; §15.6 correct; §16.2 the accessor named and const; §16.3 declared.

**Dispositions:** attempts 1–7 applied or dissolved by revision 10's narrowing as their tables say; attempt 8 #1, #3–#7, #10–#16 applied as worded, #2 resolved by narrowing, #8–#9 moot; revision 9's ADR-0063 D1 (1) amendment rightly dropped (no wait on a single-threaded schedule).

**The narrowing is legitimate:** Roadmap §9B line 290 "Single core, deliberately"; *Components on Cores* allocation "an implementation decision per release (Manifest §13.5)"; nothing requires the cores schedule decided in the Skeleton. Two amended ratified clauses still depend on cores (ADR-0066 D2 "Records in flight", R-DN4), routed to C-0067-CORES; one consequence for R-DN4 unstated (finding 4).

**Answers.** (1) Bit-identical (`am_chipset.h:1867`, `:1825`; `am_chipset.c:7717–7750`, `:7662–7710`; state `am_chipset.h:2881–2882`, the struct's last members, zeroed only in `am_chipset_reset`, `am_chipset.c:683–697`, called only at `am_machine.c:179`, `:521`, each preceded by a reset append `:173`, `:520`); tap at `am_bus.c:240` after `:107`, `:154–160`, `:189–193`; close/open before the tick (`:98–105`); a CPU write at h lands after `enter_one_cck(h)`; RESET (132 CPU clocks, `am_cpu.c:1302`) appended at its last grant's clock. Exporter `refexport.c:313`, `:145`, `:319–336`; board `guest.c:515`, `:828`, `:519–522`, `:850–853`, `main.c:1249–1252`, /KBRST `main.c:2390–2423`; nested reset exact (`am_machine.c:224–230`). Deferred exact for samples and hashes (finding 3, note 9). Non-stepping drivers at line closes and (iii)/(iv), R-PA1; tone stage `main.c:3128–3131` in R-PA2. (2) 9 against 16; flag `am_chipset.h:2755`, the new check after Denise's (`am_bus.c:110`); ring 8 by alternation incl. the hpos-0 failure path; free-slot count by value; the list corrects `am_machine.c:886`, `:942`, 128 chosen (R-PA3); accessor `am_status_t`, no TAP on failure as `am_bus.c:243`; re-entrancy refused (note 1). (3) Fully specified, schedule-independent; order fits between `am_machine.c:866` and `:867`; `am_paula_t`, cursor, `paula_ring_r`, the delivering flag outside. (4) Every quoted clause matches; no undeclared change apart from R-DN4's consequence (finding 4, note 4); R0518 signatures unchanged (`test_denise_process.c:144`, `:255`; `CMakeLists.txt:2147–2148`); ADR-0056 untouched. (5) Citations carry except finding 1 (Manifest §13.5, §17.3, §17.6, §28.3, §36.2; Roadmap 290, 296, 298; R0517 doc 76–79; ADR-0054 D5 `:617–619`; ADR-0056 A3.5 `:1808–1812`); owners and triggers present except conditions 5, 6, notes 5, 6; §17.3 condition 2, §17.6 condition 3, §28.3 Decision (2), §36.2 R-PA2 and the extension-note precedent (`e9217bda`); §15.6 correct; Decision (1) ratifiable once finding 1 and condition 2 are applied, Decision (2) as framed.

## Findings

**1. BLOCKING (§6.4):** ADR-0067 lines 124–127, "That paragraph is also ADR-0066's method: a single-threaded schedule meets Manifest v2.1 §17.3 by being equivalent, in everything published and hashed, to **a schedule that reads only published state**." ADR-0066's paragraph (`0066:162–167`) compares the host's replay with "**a core's replay later**", which runs "whenever Denise's process reaches record N" (`0066:78`) — any time after the close, possibly before barrier N, while under §17.3 the bus "publishes … its line record" only at the barrier; so ADR-0066's comparison schedule reads closed records that are immutable but not yet published. ADR-0066 meets §17.3's line-start clause otherwise: "§17.3's line-start clause is met because Denise publishes only at barrier N+1" (`0066:147`). The phrase is neither stated in ADR-0066 nor true of its comparison schedule, and clause (b) builds on it (line 139). **Fix:** "That paragraph is ADR-0066's method: the host schedule is shown to be §17.3's by being identical, in rows, delta and hash, to a cores schedule that replays each closed record later, and §17.3's line-start clause is met because Denise publishes only at barrier N+1 (ADR-0066 §Amends, D1 (3))"; sweep the release document, spec and state file.

**2. CONDITION (§6.3, §11.1, §17.3):** clause (b) is a reading of the Manifest ratified inside "D1–D5": the ADR-0063 D5 amendment (lines 372–376) gives Paula a fifth admitted input beyond "§17.3's four", "admitted by equivalence" — an interpretation only Francesco can accept — yet Decision (1) (line 510) reads only "ratify D1–D5 and the Amends". Line 145, "on cores the published-state contract binds, and clause (b) is not available", can be read as exempting single-threaded schedules from §17.3; §13.5 constrains *parallel execution*, §17.3 applies on any schedule. **Fix:** Decision (1) names clause (b) as this ADR's reading of §17.3 adopted for the Skeleton, with the rejected alternative (the strict reading: consumers re-partition by stamp and ADR-0056 A3.1/A3.5 are amended, attempt 6 finding 2); line 145 → "§17.3 is met by equivalence on any schedule where Paula reads only appended entries while the bus process is stopped; §13.5 forbids the read wherever it would run in parallel with the bus process, which on one thread it never does; on cores, C-0067-CORES."

**3. CONDITION (§17.6):** lines 232–236 claim the deferred schedule produces "by the boundary of the step that executed it", but it produces at `am_machine_line`'s boundary (lines 211–215): earlier steps' taps later than their own step's boundary, and inside a k-line step (ADR-0066 D2: ≥ 577 line ends) record S up to k−1 lines after its close, exceeding "one line behind" for k > 2. **Fix:** "deferred: at the first `am_machine_line` boundary at or after the tap's line end — up to one line and a step later, and more inside a k-line step; that exceeds §17.6's 'one line' only on this test-only schedule, which changes no sample."

**4. CONDITION (§6.3):** R-DN4 (`0066:211`) offers "the depth covers a maximal step's line ends (≥ 577) **or records without entries are compact**"; TAPs are unconditional (A1.D1; D2 (a)), so every record carries 3–4 Paula entries and none is empty; the compaction branch no longer exists as written; the amendment (lines 393–396) and row R-DN4 say only "covers both consumers". **Fix:** state in the amendment, C-0067-CORES and Consequences that the compaction branch must compact records holding only TAPs or fall away — a consequence of the same-record choice (line 423).

**5. CONDITION:** Roadmap line 298, "the component observes nothing outside Manifest §17.3's rule (a)–(d) — **a structural check, not a test**"; ADR lines 148–151 and row A-0067-AUDIT say the audit "applies … by equivalence" — an argument about outputs, not a structural check, and the qualifier dropped; an ADR deciding how a later milestone's criterion is passed. **Fix:** quote the qualifier; rephrase the row as an open question for *Independent Components* (whether Paula's open-record reads on the host pass its structural check, or Paula's host schedule moves to closed records with re-partition by stamp); name it to Francesco under Decision (1).

**6. CONDITION:** R-PA1's trigger is "consuming samples **by stamp**" in the ADR (line 472), "**on a core schedule**" in the register (line 94); the ring slot carries `{frame, vpos, serial, hpos}` (spec §1) and the owner is told to key a partition on the step boundary after the wrap, but no stamp records a tap's step or the barrier's boundary clock (`on_barrier` passes frame, vpos, serial, hash). **Fix:** one trigger in both places; the owner also needs the boundary's clock or a per-sample step index; cross-reference C-0067-CORES's second option.

**7. NOTE:** the re-entrancy rule (line 192) must mean *sample* delivery (inside `on_sample`), since (iv) relies on a reset from `on_frame` during *row* delivery; spec §1 omits the delivering flag — state it is zero at every barrier (outside the hash) and untouched by `am_bus_reset`.

**8. NOTE:** `am_machine_step` has three successful tail returns (`am_machine.c:394`, `:422`, `:617`), `am_machine_reset` one (`:230`); spec §2: (ii) and (iv) on every successful return.

**9. NOTE:** `bus_den_open` guards a slot only against Denise's pending count (`am_bus.c:1139–1144`); `am_bus_den_wait` is public and R0518's frozen test calls it at `:255`; stepping directly on the deferred schedule then waiting can free slots holding Paula's unprocessed entries. Fix: Paula processes up to the same serial inside `am_bus_den_wait` when deferred, or the guard extends to Paula's cursor.

**10. NOTE:** the ADR-0063 D1 (4) and ADR-0064 D2 amendments (lines 349–352, 360–364) replace "one line behind" for cores with only "C-0067-CORES"; prefer "on cores, at most one line behind (§17.6), its timing C-0067-CORES".

**11. NOTE:** R0518 spec §1 defines `reset_only` as "its only effective entry is the reset" — no longer true of the whole record; the extension note limits it to Denise's list.

**12. NOTE:** row R-DN4 states ADR-0067's extension without "(proposed)".

**13. NOTE:** Roadmap line 296 gives *Independent Components* "the copy discipline that lets the record cross a core"; name its Gate 0 as a second trigger for slot reuse gated on both consumers.

**14. NOTE (§7.5):** no "Future implications" section; one sentence pointing to C-0067-CORES and A-0067-AUDIT.

**15. NOTE (spec):** §2 gives the accessor without its `am_status_t`; §1 should state Paula's initialisation (filter zeroed, cursor at serial 1 entry 0, ring empty); T6's "129th reset-only digest" and "65th reset-closed record" are the same event — keep one.

**16. NOTE (§14.4):** declare the ADR-0046 D2 amendment "under §6.3 and §14.4", as ADR-0066 did for ADR-0044 D2 (`0066:156`).

**17. NOTE:** Gate 3 stays escalated (`gate-new-mechanism-implementation`, Opus); record it in the Gate 3 row.

To re-attempt: finding 1 and sweep; conditions 2–6 (2 reframes Decision (1), 5 rephrases A-0067-AUDIT, 6 aligns R-PA1); notes 7–17. For Francesco once repaired: Decision (1) including clause (b) as the Skeleton's reading of §17.3 on one thread; Decision (2) as framed.

---

## Dispositions (applied in revision 11)

| # | disposition |
|---|---|
| 1 | Accepted as worded; swept |
| 2 | Accepted: Decision (1) now names clause (b) as this ADR's reading of §17.3 on one thread, with the rejected strict alternative; the sentence at line 145 replaced as worded |
| 3 | Accepted as worded |
| 4 | Accepted: stated in the R-DN4 amendment, C-0067-CORES and Consequences |
| 5 | Accepted: the qualifier quoted; A-0067-AUDIT an open question for *Independent Components*; named under Decision (1) |
| 6 | Accepted: one trigger; the boundary's clock or a per-sample step index named; cross-reference to C-0067-CORES |
| 7–17 | Accepted as worded (the agent file's Manifest v1.3 reference is reported to Francesco, not changed) |
