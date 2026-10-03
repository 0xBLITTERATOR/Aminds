# ADR-0067 revision 9 — blind Gate 2, attempt 8

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, frontmatter
default; effort not read; no fallback observed), blind, 2026-10-03, against
revision 9, its release document and spec, attempts 1–7 and their
dispositions, register rows R-DN1, R-DN4, R-DN7, R-DN8, R-PA1, R-PA3, R-PA4,
E-0063-D1.2, D-0067-3, the Manifest, the Roadmap, ADR-0029/0041/0045/0046/
0054/0056/0063/0064/0066, R0518's spec and frozen test, R0517's release
document and the code. Every finding is recorded with its evidence and fix,
followed by the dispositions.

---

**Verdict: FAIL.** One BLOCKING finding under §6.4: the release document still credits the per-step reading of the open record to ratified ADR-0066 — the defect attempt 7 failed on, fixed in the ADR but not there. The design is exact: every sample bit-identical; on the host every tap's sample delivered by the end of the step that executed it for every step-driven driver; the deferred schedule matches the host; the hash schedule-independent; R0518's frozen signatures unchanged; ADR-0056 untouched; every citation opened in the ADR carries. Six conditions, eleven notes. Nothing sends the release back to Gate 0.

**What is genuinely new:** a second consumer of the per-line record with no machine-visible output; the first model-path consumer of entries of a still-open record (host: every step end, attach/detach, reset — clause (b); cores: at a barrier under Decision (3)); the sink call moved to ring delivery; the filter's owner changed; a persistent reset-only list correcting R-DN7. A new ADR is required (§7.5, §6.3, §14.4).

**§7.3:** Historical Fidelity met (exporter partition, the board's per-field queue and stamps as in the Reference; ADR-0056's premise intact); Architectural Correctness met apart from findings 1–7; Performance one cursor compare per step plus delivery; Maintainability shared machinery; Reproducibility bus-computed digest. §4.4 holds. Boundaries: §14.2/§14.3 kept; §14.4 declared (ADR-0046 D2/D6); §15.6 correct, input interface incomplete (finding 5); §16.2 Paula's processing inputs misstated (finding 5); §16.3 coupling declared.

**Dispositions:** attempts 1–6 applied (attempt 6 note 5's wording imprecise, note 10). Attempt 7: #1 applied in the ADR, not in the release document (finding 1); #2 partly — clause (c) conditional and D-0067-3 present, the condition not carried into §Amends, the §17.6 paragraph, the cores attach/detach rule, R-PA4 or the release document (finding 2); #3–#10 applied; #11 the register's R-PA1 row not (note 15); #12 the formula not carried into §Amends' closing paragraph (note 15).

**Answers.** (1) Yes on every path: inputs `am_chipset.h:1825`, `:1867`; clamp and side map `am_chipset.c:7717–7750`; filter `:7662–7710`; state `am_chipset.h:2881–2882`, zeroed only in `am_chipset_reset` (`am_chipset.c:683–697`), called only at `am_machine.c:179`, `:521`, each preceded by a reset append (`:173`, `:520`); the tap at `am_bus.c:240` after `:107`, `:154–160`, `:189–193`; close and open before the tick (`:98–105`), an hpos-0 TAP in record N+1; order relative to `on_line`/`on_frame` kept; a CPU write at clock h lands after `enter_one_cck(h)`, so the TAP at h records the old volume as the Reference's tap; RESET instruction and nested reset exact. Exporter `refexport.c:145`, `:313–336`, `am_machine.c:901–908`; board `guest.c:828–853`, field sample `main.c:1249–1252`, `audio_on_sample` reads no machine state (`am_audio_rpi4.c:423–440`), ADR-0056 A3.5's premise (`0056:1807–1810`) holds; exception the bring-up tone stage (finding 6). Deferred: `am_bus_den_defer` copies the open record (`am_bus.c:1183–1194`); guard `:1137–1143` sufficient. Cores exact under (c), fallback incomplete for attach/detach (finding 2). (2) 9 against 16 (`am_cpu.c:1302`); sticky flag `am_chipset.h:2755`, the new check well placed; ring 8 correct by alternation on host and deferred, including the hpos-0-failure path (4 + 4); 4 × (Q + 1) on cores; the persistent list corrects `am_machine.c:886`/`:942`, 128 a choice (R-PA3), also correcting a second unnamed R0518 defect (finding 4); the accessor named and checked, return type and failure behaviour unspecified (note 10); Paula's processing needs the bus's read index (finding 5). (3) Fully specified, schedule-independent (FNV-1a 64 native LE as `am_denise.c:1997–2016`; order serial, reset-only digests, Denise's, Paula's, mask; cursor, `am_paula_t`, `paula_ring_r` outside); kind values unstated (note 10). (4) Every quoted clause matches (ADR-0046 `:84–99`, `:96`, `:111–117`, `:223–224`, `:233`; ADR-0045 `:99–103`, D4, `:268–270`, `:331–341`; ADR-0063 `:51–52`, `:58–60`, `:83`, `:99`, `:100`, `:124`, `:181`, `:203`; ADR-0064 `:44–47`; ADR-0066 `:53`, `:75–80`, `:100–101`, `:127`, `:147`, `:162–167`); undeclared ADR-0063 D5's "§17.3's four" for Paula's host reads (finding 3), ADR-0066 D2 "Records in flight" and R-DN4 (finding 7); conditional amendments stated unconditionally (finding 2); R0518 signatures unchanged (`test_denise_process.c:144`, `:256`; `CMakeLists.txt:2147–2148`); ADR-0056 untouched. (5) Citations carry (Manifest §17.3 `:1966–1982`, §17.6 `:2032`, §13.5 `:1534–1544`, §28.3 `:2744`, §36.2 `:3737ff`; Roadmap 290, 296; R0517 doc 78–79; R0518 spec §1, §2, §6 T5, §8; ADR-0054 D5 `:616–619`; ADR-0056 A3.5) except the release document (finding 1); R-PA1 (note 15), R-PA4 (finding 2), R-DN4 (finding 7) stale; §28.3 incomplete (finding 4); Decisions: (1) once findings 1–3 are fixed, (2) needs finding 4, (3) needs findings 2–3.

## Findings

**1. BLOCKING (§6.4):** `R0519_Paula_Output.md:60–63` reads "ADR-0067 has Paula process the open record at the end of every step on the host, which ratified ADR-0066's equivalence rule admits"; ADR-0066 states its equivalence only for closed records ("Record N cannot change after its close", `0066:162`; "after record N has closed", `0066:75`) — the claim attempt 7 ruled blocking. Fix: "…which this ADR's clause (b) admits (D3), extending ADR-0066's rule for closed records"; sweep the release document, spec and state file (history lines may stay).

**2. CONDITION (§6.3; attempt 7 #2 partly applied):** clause (c)'s conditionality on Decision (3) is not carried into §Amends for ADR-0063 D1 (1) (`:331–333`), ADR-0063 D1 (4) and ADR-0064 D2 ("by the next barrier on cores", `:328–330`, `:341–346`), the §17.6 paragraph (`:226–229`), R-PA4 (ADR `:468–470`; register line 95) or the release document (lines 20–21, 52); the cores attach/detach/reset rule, "By this decision" (`:213`), is tied to (3) and unspecified without it; under the fallback, attach/detach on cores cannot deliver the open prefix to the old sink, so "the sink attached at a tap's clock receives it" (`:167–169`) fails (a reset unaffected). Fix: make each conditional, state the fallback in each, the fallback for cores attach/detach, update R-PA4's row.

**3. CONDITION (§11.1, §6.3; ADR-0063 D5):** clause (b)'s relation to §17.3 stated two contradictory ways — "the host needs no reading of §17.3" (`:132–133`) yet the audit applies "under clause (b), not under Manifest §17.3 (a) read literally" (`:142–144`); (b)'s three premises (entries immutable, nothing published back, delivery presentation) hold equally at a cores barrier with the bus stopped, so either (b) needs the same reading as (c) or (c) needs none; the separating premise is unnamed — candidate §13.5 (`:1544`), "Parallel execution is … allowed by construction wherever the barrier contract holds, and forbidden wherever a component would read another's unpublished, non-derivable state between barriers"; ADR-0063 D5's "§17.3's four" (`0063:130–133`) not amended for Paula's host reads; the Roadmap's audit cites "(Manifest §17.3 (a)–(d))" (line 296, criterion line 298) and the sentence commits a future milestone without a register row. Fix: "meets §17.3 by equivalence, ADR-0066's method extended to open records"; name the separating premise (§13.5); amend ADR-0063 D5; cite "(a)–(d)"; a register row for the audit (owner *Independent Components*, trigger its Gate 0); re-word Decision (3)'s host sentence.

**4. CONDITION (§28.3):** D4 silently corrects a second latent R0518 defect: `am_machine.c:942`, `if (n_reset < 64u) reset_digests[n_reset++] = c.digest;`, dropping reset-only digests past 64; the comment at `:939` ("At most one machine reset happens per step, so 64 pending digests cannot be exceeded") is false when an API caller resets more than 64 times between two `am_machine_line` calls (the ADR's own R-PA3 scenario, `:464–467`); contrary to ADR-0066 D6 and R-DN1; Decision (2) (`:472–481`) and R-DN7 (register line 90) name only the trailing-digest defect. Fix: name both corrections in Decision (2) and R-DN7.

**5. CONDITION (§15.6, §16.2; ADR-0063 D5):** D3 stops Paula "before the entry" when the ring is full (`:152–154`) with the read index in `am_bus_t` (`:186–187`; spec §1), yet says Paula's function "takes only `am_paula_t` and a const record" (`:238–240`; spec §3), claiming ADR-0063 D5's assertion met structurally; detecting a full ring needs the read index; R0518 keeps Denise's read index in `am_denise_t` (`am_denise.h:105`). Fix: the read index or a free-slot count as an explicit by-value input to `am_paula_process`, or move it; restate the claim and spec §3.

**6. CONDITION (R-PA2; Consequences):** the board's R0438/R0447 tone stage (`src/hal/rpi4/main.c:3128–3129`, under `AMINDS_BRINGUP_STAGES`, off by default, `src/hal/rpi4/CMakeLists.txt:182–186`) refills with `while (am_audio_rpi4_ring_free(&g_audio) >= 2u) (void)am_bus_elapse(&g_machine.bus, 64u, …)`, assuming one sample per 64-clock elapse; under D3 up to four samples arrive in one elapse, overrunning the ring by up to two pairs, counted as drops (`am_audio_rpi4.c:431–433`); contradicts "for every driver" (`:162–164`, `:418–419`); not in R-PA2. Fix: add to R-PA2 (refill on ≥ 4 or step-driven); "every step-driven driver".

**7. CONDITION (§6.3):** ADR-0066 D2 "Records in flight" (`0066:85–88`), "a queue whose depth bounds how far the bus process may run ahead of Denise", and R-DN4: ADR-0067 (`:222–224`) makes Paula a second consumer gating slot reuse; neither in §Amends; register R-DN4 (line 93) names only Denise. Fix: amend both, update the row.

**8. NOTE (§17.6):** "on cores by the next barrier" (`:228–229`) can be many lines in a k-line step; say so.

**9. NOTE:** under Decision (3), barrier N's published state includes record N+1 entries hashed only in N+1's digest; state that ADR-0063 D5's check covers them at N+1.

**10. NOTE:** fact 5 "changes only at taps" (`:39–41`) — RESET entries zero it; "only at its entries"; `am_chipset_audio_inputs`'s return type and failure behaviour (mirror the Reference: no TAP on a non-`AM_OK` read); the TAP/RESET kind values; define "bus process stopped" to cover calls nested in the hpos-0 hook.

**11. NOTE:** `on_sample` may call attach, detach or reset, re-entering `am_bus_deliver_samples` through (iii)/(iv); forbid, or define nested delivery.

**12. NOTE:** an `am_machine_reset` that fails before its end skips (iv); add to D3's error paths.

**13. NOTE (D5):** add `am_paula.c` to `tests/check_bus_discipline.sh:106`, `:145`; limit "`aud_flt_*` appears nowhere outside" to `src/machine`.

**14. NOTE (spec §4 T6):** name the test-only append path and the ring-guard path as test-only surface, confined by a D5 check, as ADR-0066 named its continuation (D7, R-DN2).

**15. NOTE:** R-PA1's row (line 94) — add `am_bus_cpu_cycle` and `am_bus_settle`; carry "The text below is R0518's as frozen" into §Amends' closing paragraph.

**16. NOTE:** state the order of `on_sample` and `on_line` at the deferred boundary (each record's samples before its row).

**17. NOTE:** Gate 3 stays escalated (`gate-new-mechanism-implementation`, Opus).

To re-attempt: repair finding 1 and sweep; conditions 2–7 (spec §1–§3 for finding 5); notes 8–16. Then Decision (1) as reworded under finding 3, Decision (2) covering both corrections, Decision (3) with its fallback stated everywhere.

---

## Dispositions (applied in revision 10)

| # | disposition |
|---|---|
| 1 | Accepted: the release document reworded and swept |
| 2 | **Resolved by narrowing the decision's scope**: revision 10 decides the single-threaded schedules only — the Scanline Skeleton is "single core, deliberately" (Roadmap v2.1 §9B) — and passes the cores schedule's open-record timing, the cores attach/detach/reset, the ring's depth and slot reuse to *Components on Cores* as C-0067-CORES; clause (c), Decision (3), R-PA4 and D-0067-3 leave the ADR and the register |
| 3 | Accepted: clause (b) "meets §17.3 by equivalence, ADR-0066's method extended to open records"; the separating premise is §13.5; ADR-0063 D5 amended; the audit cited at Roadmap line 298 with "(a)–(d)"; register row A-0067-AUDIT |
| 4 | Accepted: both corrections named in Decision (2), R-DN7 and Consequences |
| 5 | Accepted: `am_paula_process` takes the ring's free-slot count by value; the structural claim restated |
| 6 | Accepted: the tone stage in R-PA2 and D3; "every step-driven driver" |
| 7 | Accepted: ADR-0066 D2 "Records in flight" and R-DN4 amended (via C-0067-CORES); the R-DN4 row updated |
| 8, 9 | Moot under disposition 2 (cores out of scope) |
| 10–16 | Accepted as worded (kinds TAP 1, RESET 2; `am_status_t` accessor; "bus process stopped" covers the hpos-0 hook; re-entrancy refused; the reset error path; the participant loops; `am_paula_test_append` and `am_paula_test_shrink_ring`; R-PA1's row; the formula; the deferred boundary order) |
