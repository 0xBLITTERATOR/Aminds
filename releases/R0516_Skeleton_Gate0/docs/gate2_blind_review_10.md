# Manifest v2.1 + Roadmap v2.1 + ADR-0063/0064/0065 revision 10 — blind Gate 2, attempt 10 (2026-10-02): PASS WITH CONDITIONS

Reviewer: a tenth subagent (Opus), asked to verify the ninth review's
findings in the text and to sweep the whole package once more. Verdict:
**PASS WITH CONDITIONS, no blocking finding** — *"The design is unchanged
and holds against the Reference's code. Every finding from attempt 9 is
met where it was aimed."* Seven conditions (five leftover phrases beside
the fixed ones, the hash list in ADR-0063 D5, and one new gap: a reset
between a collision and its barrier), seven minors — all applied the same
day as **revision 11**, which is what goes before Francesco.

## Dispositions (the author's, 2026-10-02) → revision 11

| condition | disposition |
|---|---|
| C1 §17.3 "the HAL-side models their line signals" | applied — per-line collision deltas; host-facing halves' events; the machine-facing steps publish nothing |
| C2 "HAL-side models" without the split (§13.5 ¶4, ADR-0063 Status and Context) | applied |
| C3 "two lines" in the revision entry and the covering note | applied — "late by up to one line and a step (§17.6)" |
| C4 ADR-0063 D5's hash list omitted the slow-RAM and medium streams | applied — D5 now refers to D2 (e)'s definition |
| C5 ADR-0063 Consequences "instruction boundaries" | applied — step boundaries |
| C6 a reset between a collision and its barrier: the delta would be ORed in after the reset, which the Reference clears | applied — each delta bit carries the clock of its last production; the merge drops bits older than a reset carried in the records; D4 (c) names the /KBRST exception and the Reference's order (Denise first, then the reset) and stamps a barrier reset at the head of the next line's record; carried to R-SK7. Masking chosen over a §17.6 residual: it keeps "nothing else" true at no cost |
| C7 Roadmap §9B's italic line said v2.0 governs | applied |
| minors | applied (§15.6 wording in D1 (4); the Blitter named in the DTP slack sentences; "27.3 %"; the diagram and table say host-facing halves; ADR-0064/0065 Status lines carry attempts 9–10; R-SK2's trigger aligned to the exact window) |

---

## The report, verbatim
VERDICT: PASS WITH CONDITIONS

The design is unchanged and holds against the Reference's code. Every finding from attempt 9 is met where it was aimed. Seven sentences survive that contradict the design: five are leftovers next to the fixed ones, and two point at the hash and reset handling (C4, C6). None of them is blocking under §6.4, and none changes the decision. One gap is new: collision bits produced before a reset reach `CLXDAT` after it (C6).

MANIFEST V2.1: needs these changes.
- §17.3, "At the barrier", first sentence: "— Denise her collision bits for the line before, the HAL-side models their line signals." becomes "— Denise her per-line collision deltas for the line before, the HAL-side models' host-facing halves the events they gathered (the machine-facing steps publish nothing; they run in the bus process's context, below)." This is the twin of T1's §15.6 phrase and was not swept with it. (C1)
- §13.5, paragraph 4: "Denise, Paula's output, the HAL-side models and presentation are the others" becomes "Denise, Paula's output, the HAL-side models' host-facing halves and presentation are the others". (C2)
- Revision entry: "whose only remaining blind spot — `CLXDAT` two lines late through Denise's lag — no title of the set reads" becomes "whose only remaining blind spot — `CLXDAT` late by up to one line and a step through Denise's lag (§17.6) — no title of the set reads". (C3)
- Everything else verified: the section list matches the diff exactly (30 hunks map to §1.7, §4.4, §4.5.1, §13.5, §15.6, §16.4, §17.2, §17.3, §17.5–17.8, §18.3, §19.1, §19.2, §19.5, §19.6, §20.3, §20.4, §34.6, App. A); §15.6 carries T1's text word for word; §17.6 carries S4's residual; "step boundary" is in §17.3, §17.6 and §17.8. Once C1–C3 are in, it is sound to put before Francesco.

ROADMAP V2.1: needs one change.
- §9B, the italic opening line (l. 274): "*Manifest v2.0 governs.*" becomes "*Manifest v2.1 governs once ratified (v2.0 until then).*" The §9B text below it is written on v2.1. (C7)
- Verified: the banner (S5); the §7 diagram, "exact under v2.1"; the Blitter's 14.3–15.85 % and 0.55 % (R0485 `host_profile_after_r0484.md:18`, R0500 `demo_reprofile.md:23`, `workbench_profile.md:48`); the Amdahl figures and their arithmetic; "Capricorn One and the Workbench boot; State of the Art has no Denise profile yet".

PRIOR FINDINGS:

| attempt 9 | status | evidence |
|---|---|---|
| T1 §15.6 ownership | MET | §15.6 para 2 is the reviewer's text verbatim; ADR-0063 D3 corrected. The same phrase survives in §17.3 → C1 |
| T2 R0493 citation | MET | ADR-0063 D2: ADR-0054 D1, R0492 row "the Denise pipeline (run + landing log, R0446)" (l.112), R0499 Q7 (l.828 "Denise (a line), the blitter (a run), Paula audio (64 clocks)"); R0493 §2.3 "Class D on the representation; not recommended" |
| S1 HAL split, board change | MET | ADR-0063 D1(5). Checked: `am_pointing_post` only accumulates (`am_pointing_model.c:285-331`); `ks_drain` calls `kbd_input_poll` (`main.c:2128-2132`) |
| S2 hash state completed | MET in D2(e) | `am_timing_t`, overlay, the models' state, the medium's identity. D5 restates it incompletely → C4 |
| S3 step boundary | MET at every listed site | §17.3, §17.6, §17.8, ADR-0063 D1(1)/D4(b), ADR-0064 D3, ADR-0065 D2(c). One site was not listed: ADR-0063 Consequences, "on instruction boundaries" → C5 |
| S4 exact `CLXDAT` residual | MET in §17.6, R-SK2, ADR-0065 D2(a) | The revision entry and the covering note still say "two lines" → C3 |
| S5 Roadmap banner | MET | line 4 |
| S6 k-barrier wait | MET | ADR-0063 D1(1) last sentence |
| S7 DTP attribution | MET | §13.5 cites R0499 Q7, R0493 §2.4 and the Blitter clause. The revision entry and the covering note use "slack mapped" without the Blitter → minor |
| m: covering note "Oracle's tools" | MET | "Unchanged: … the Oracle's tools" |
| m: six `bpl_dat` words | MET | ADR-0063 D2(a); `den_defer_load_dat[64][6]` exists (`am_chipset.h:2843`) |
| m: release document wording | MET | "the HAL-side models' host-facing halves and presentation" |
| m: "Three things cross the barrier" | MET | ADR-0065 D2 |
| m: §17.8 live input at barrier grain | MET | §17.8 Input bullet |
| (also in its MANIFEST/ROADMAP lists: §1.7/§18.3 host-facing; §17.8 audio "where a machine admits a latency"; Roadmap diagram; Blitter share; profiled titles) | MET | lines 308, 2117, 2058; Roadmap l.229, l.306 |

BLOCKING FINDINGS:
(none)

CONDITIONS:

C1. **Manifest §17.3, "At the barrier": "the HAL-side models their line signals."** Replace as given under MANIFEST.

C2. **"HAL-side models" without the split, in three places:**
- Manifest §13.5 para 4: text as under MANIFEST.
- ADR-0063 Status: "with Denise, Paula's output, the HAL-side models and presentation as line-granular processes" becomes "… the HAL-side models' host-facing halves and presentation …".
- ADR-0063 Context: "what Denise, Paula's output and the HAL-side models consume" becomes "… and the HAL-side models' host-facing halves consume".

C3. **"Two lines" survives S4 in two places:**
- Manifest revision entry: text as under MANIFEST.
- Covering note: "the `CLXDAT` two-line latency disclosed" becomes "the `CLXDAT` latency disclosed (late by up to one line and a step, §17.6)".

C4. **ADR-0063 D5's hash list contradicts D2(e).** It omits the slow-RAM stream and the medium's write stream. Replace "over the line's chip-RAM write stream, the scalar state of D2 (e) with host pointers excluded, Denise's and the HAL-side models' publications" with "over the state D2 (e) defines — the line's chip- and slow-RAM write stream, the medium's write stream and the named scalar state — and Denise's and the host-facing halves' publications".

C5. **ADR-0063 Consequences, first bullet:** "a line loop on instruction boundaries" becomes "a line loop on step boundaries (D1)".

C6. **A reset between a collision and its barrier is not handled, and D4(c)'s "disjoint state" claim is false for it.**
- **The facts:** `am_chipset_reset` zeroes `clxdat` (`am_chipset.c:932`). It runs on machine reset, on the `RESET` instruction (`am_machine.c` clause 5b, R0407), and on the board's /KBRST, which D1(5) makes a machine-facing step at the barrier.
- **The gap:** in the Reference, a collision at clock c is cleared by a reset at r > c. As written, the delta is ORed in at barrier N+1, after the reset. So the first read after the reset returns bits the Reference would not, unless they recur. §17.6 says "disclosed here in full … Nothing else" and does not list this case.
- **No acceptance-set impact:** `CLXDAT` is read 0 times (`register_access_counts/README.md:13`). Determinism is not affected.
- **Fix, ADR-0063 D4(b)** — this keeps §17.6 exact: "Denise publishes with each delta bit the clock of its last production in the line; the merge drops a bit whose last production precedes a reset carried in line N's or line N+1's record (D2 (b)), so a reset clears pending bits as in the Reference."
- **Fix, ADR-0063 D4(c):** replace "touch disjoint state, so their mutual order is immaterial and fixed only for the hash" with "touch disjoint state except the board's /KBRST machine reset, which zeroes `CLXDAT`; Denise first, then the reset, is the Reference's order. A reset executed at the barrier is stamped at the head of the next line's record for Denise and Paula's output."
- **Carry** to R-SK7 (ADR-0066/0067/0068).
- **Alternative:** if Francesco prefers not to mask, add the case to §17.6's residual instead.

C7. **Roadmap §9B italic line:** text as under ROADMAP.

MINOR:
- ADR-0063 D1(4): "(§15.6: no duplicated bus state)". §15.6 says "one owner" and does not use those words. Write "(§15.6: one owner, the bus process)".
- Revision entry and covering note: "the slack the DTP research mapped (Denise a line, audio 64 colour clocks, presentation)" leaves out the Blitter, which R0499 Q7 also maps ("the blitter (a run)"). Add "the Blitter's, also mapped, stays in the bus process" as §13.5 does.
- Roadmap §9B SMP: "against Denise at 27.3" needs "%".
- Roadmap §7 diagram (l.235) and §8 table (l.261): "HAL-side models" becomes "the HAL-side models' host-facing halves". In the table, the machine-facing steps are not "detached".
- ADR-0064 and ADR-0065 Status lines record attempts 7 and 8 but not attempt 9's outcome (ADR-0063's does).
- ADR-0063 R-SK2's trigger, "within two lines of the collision", is conservative against the exact window ("one line and a step"). This is acceptable as a trigger; optionally align it.
- Grep sweep: every other hit for estimat/budget/debt/line-start/cross-core/interleav/opportunit/closed-form/buffered/"one barrier behind" is a v2.0-history note, a withdrawal, the §17.3 (c) rule, or unrelated (Roadmap l.474 "budget" is a performance cadence; l.284 is the closed Perceptual Oracle milestone's own text). There are no hits for "several writers", "the one wait" outside §15.6's withdrawal note, "not modelled" or "Denise worker". "peripheral" hits are generic Manifest text.
- Checked and sound: the exporter's order (events at the loop head, then step, then tick and pointing at `field_done`; `refexport.c:276-304`) matches "tick, pointing, events"; the `am_pointing_post`/`am_pointing_model_field` split; `aud_flt_*` int32 (no floating-point in the published state); R0462 per-CCK drive; `docs/research/blit_start_rate/` exists; the 664 / 0 / 0 / 0 counts and "no input script" (`register_access_counts/README.md:7-15`).

This is a recommendation for Francesco's approval, not a gate pass. No repository file was modified.
