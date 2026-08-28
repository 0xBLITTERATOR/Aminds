Execution complete. All 25 named items checked against the current text, against the DiagROM primary sources, and against git. No repository file was modified (`git status --porcelain` empty at entry and exit).

---

# R0417 — Serial UART — Gate 2 Architecture Review (attempt 3, SCOPED)

**Model:** Opus 5, via this subagent's frontmatter default (`.claude/agents/gate-architecture-review.md`: `model: opus`). Read, not assumed: `/home/francesco/projects/Aminds/.claude/settings.json` carries a `permissions` block and **no model pin**; `/home/francesco/.claude/settings.json` carries `"model": "claude-fable-5[1m]"`, `"effortLevel": "xhigh"` — subagent frontmatter takes precedence over the session model. The Machine Timing design-phase override is CLOSED (2026-08-24) and the active milestone is Custom Chipset, so rule-13 escalation governs and no `model` override was passed for this invocation. **No fallback observed in context.**

## VERDICT: **PASS WITH CONDITIONS** — recommended to Francesco, not enacted

Findings numbered continuing attempt 2's sequence: **B-28, M-29, M-30, m-31…m-34.**

**24 of the 25 named repairs landed, and I verified each mechanically rather than reading for them.** Revision 3 is a different quality of application from revision 2: the research record was actually opened this time (git-proven), the retired paraphrase is gone from all four artifacts under flattened search, and the DiagROM correction is not merely present but *correct against the primary sources* — I re-derived it from `earlystart.s`, `initcode.c` and `amiga.c` rather than trusting the citation.

**One item did not land, and it is the same one.** B-17's correction reached the ADR and the design and stopped one document short: the release document still asserts `TSRE reads 1 at reset — DiagROM's own polling posture`. Attempt 2 enumerated that exact string as one of three instances and its §8 said "all three documents." It is the fourth consecutive occurrence in this release of the family R0416's Gate 2 attempt 3 named — *"a correction that reached the artifacts it was named against and stopped one copy short."*

**Why this is PASS WITH CONDITIONS and not FAIL, stated so the judgement is auditable.** Every architectural decision in ADR-0032 is right, was verified right at attempt 2, and is untouched. B-17 is closed in both *binding* artifacts; the survivor sits in a gate-history narration. The remaining conditions are transcription and labelling with zero decision content. R0416 reached PASS WITH CONDITIONS at its own attempt 4 from a comparable posture. A fourth FAIL would be disproportionate to the architectural risk actually present.

**But the condition is not soft, and the reason is this release's own record.** Twice now a named, explicit, enumerated condition list was reported applied and was not. Condition 1 must be closed by **diff verification, not self-attestation** — that is precisely what failed at revisions 2 and 3. If Francesco reads the recurrence pattern as the more important signal than the residual's size, converting this to FAIL is a defensible call and it is his.

---

## 1. What was executed

| check | result |
|---|---|
| `git log` on each of the four artifacts | **the record WAS opened this time** — `f0f05c9` ("rev 3") and `3a5608b` touch `research_serial_uart_ground_truth.md`; its Gate 0 commit `b4ccd53` is no longer its last. B-15's precondition satisfied |
| flattened sweep, all four artifacts, for `only.the.final` | **zero hits.** B-16's transcription half fully landed |
| flattened sweep for `twelve\|twelfth\|TWELVE` | **zero.** m-22 landed |
| flattened sweep for `overrun.overwrite choice` | **zero.** CC-28 no longer carries two conventions |
| flattened sweep for `MANDATORY` | **zero.** m-10 still clean |
| flattened sweep for `mid.bit` | **one hit, correct** — the ADR's own M-6 retraction ("'mid-bit' appears NOWHERE in the corpus"). The design's unqualified use is gone; m-24 landed |
| flattened sweep for `DiagROM.s own polling posture` | **ONE SURVIVOR — the release document, line 28.** B-28 |
| D1 scalar row count, extracted mechanically | **exactly 11**; nonzero resets extracted: **three** (`ser_tsr` $0001, `ser_rxd` 1, `ser_rx_prev` 1), matching the design's §1 "three, m-23" |
| **DiagROM sources re-read and every `$dff018` access re-enumerated** | the corrected claim is **exact** — see §3 |
| `CC-29` / `SRC-9` / `CC-30` / `SRC-10` repo-wide census excluding R0417 | **zero hits — both correctly free and correctly taken** |
| CC-28 / CC-29 contexts, flattened, ADR + design | CC-28 = sampling phase only, both artifacts; CC-29 = the overwrite, both artifacts, each with trigger and owner. M-19/M-20 discharged |
| revision labels across all four | **incoherent** — ADR and design say "revision 2"; the record says "rev 3" twice; the ADR's body discusses rev 2 in the past tense. M-29 |
| R0416 release doc gate-history precedent | records **every** attempt (1, 2, 3, 4) with verdict and blockers. R0417 records only attempt 1. M-30 |
| `git status --porcelain` at entry and exit | empty both times |

---

## 2. B-15, B-16, M-18…M-21, m-22…m-27 — verified landed

Stated so they are not re-checked at a fourth pass.

**B-15 closes, all four sub-items.** F-SR1 now carries SRC-9's per-mode composition (LONG=0: DB7-0 at 7-0, STP at 8, bit 9 reads 0; LONG=1: DB7-0 at 7-0, DB8 at 8, STP at 9) and all three grounds, with trigger and owner; the losing App A label is explicitly named as the reading that lost. `node003D`'s disposition line carries the winner in the R0416 SRC-7 house shape. F-SR4 is rewritten to SRC-8 RESOLVED with the DiagROM corroboration and the m-26 correction of attempt 1's NUL claim. The m-12 alias sweep is in §A-i with the nine nodes and their false-positive grounds (`BLTxDAT`/`SPRxDATB`/`POTxDAT` matching "TXD", `MTRXD-` matching "RXD"). F-SR2's buffer clause names both convergent sources, in the finding body *and* in `node01A4`'s disposition line. One observation, non-blocking: the record *names* `node01A3` + `node003D` where the ADR *transcribes* their words — the record is the transcription artifact, so the quotes would sit better there than the citation does; the requirement as attempt 2 stated it is met either way.

**B-16 closes.** Zero survivors under flattening. The design's §3, test 2 and §17.6 row all carry `(ser_tsr == $0001) && (ser_dat == 0)` with check-before, and the §17.6 class column is now qualified with what it is sourced on ("node01A4's position clause + the two-source buffer clause") rather than the bare wording attempt 1 ruled inadequate. The §17.6 SRC-8 row reads **RESOLVED**.

**M-18 closes.** ADR D2 gives the move condition as `ser_tsr == 0x0001` — "the SHIFTER half ALONE" — with the deadlock reason stated, the replace-not-shift instant stated with *both* failure modes (shifting emits a phantom start bit; loading a boundary early truncates the stop bit), and the restart-from-stopped clause. The flattened `idle` sweep shows the word now bound to one job each time: the pin's MARK level (D1), the shift register's reset posture (D1), and `node01A3`'s idle *wording* as a grounding citation (D2). "At reset the predicate reads 1" no longer carries the parenthetical "(idle)" that created the second binding.

**M-19 / M-20 close.** CC-29 exists with its own trigger and owner in the ADR's freeze-rows list and in the design's §17.6; D3's overwrite pointer says "CC-29's own row (M-19)"; CC-28 is the sampling phase alone everywhere. SRC-9 and SRC-8-as-resolved both carry trigger and owner in the ADR's freeze list and in the record.

**M-21 closes.** The release document's decline paragraph now states the reviewer's ground (B-1, M-5, M-6 and most of B-4 were RX-only, making TX-only the near-source-clean path) *and* the `realLoopbackTest` evidence against it. I re-read the function: `initcode.c` writes `0x0100u | testChar` to SERDAT and then spins on `*(volatile uint16_t *)0xdff018 & (1u << 14)` — RBF. A TX-only R0417 genuinely could not run it. The evidence is correctly characterised.

**m-22 through m-26 close** (m-27 partially — see m-32). The twelfth fragment is gone; the design says three nonzero resets; §3 cross-references CC-28; test 1 asserts the byte read of $DFF018 and that bit 5 of the high lane is TBE; m-26's correction is in the record.

---

## 3. B-17 verified against the primary sources — and the correction is exact

This is the check the scope asked for, and it matters more than a citation match, so I re-derived rather than compared.

Every `$dff018`/SERDATR access in the DiagROM tree, re-enumerated: `earlystart.s:1051` and `:1081` (`btst #5,$dff018`), `initcode.c:222` (bit 13), `:236`/`:258` (bit 14), `amiga.c:193` (bit 13), `:213` (bit 14), `othertest.s:887` (display only). **Bit 12 — TSRE — is polled nowhere in the tree.** The corrected claim is right.

Each element of the corrected text holds:

- *"a BYTE read of the high lane, bit 5 = word bit 13"* — `BTST #imm,<memory ea>` is a byte operation on the 68000; $DFF018 is even, so it reads bits 15-8; bit 5 of that byte is word bit 13 = TBE. Correct.
- *"DiagROM's own C comment agreeing"* — `initcode.c:216` reads `// Wait for TBE (transmit buffer empty, bit 13 of SERDATR)` and `amiga.c:193` reads `// Check TBE bit (bit 13)`. Correct. (`amiga.c:185`'s block comment says "Wait for TSRE (bit 13)" — DiagROM's own name/bit conflation, which attempt 2 already recorded; the bit actually tested is 13.)
- *"DumpSerial would time out 40 times and latch its own serial output OFF (.onetoomany, bit 31)"* — verified end to end and **correctly attributed to `DumpSerial` specifically**, not to `DumpSerial9600`. Only `DumpSerial` has the `.timeout` path that swaps `d7`, counts to 40 and branches to `.onetoomany`, which does `bset #31,d7 / move.l d7,a7`; and only `DumpSerial` has the entry guard `btst #31,d7 / bne .nomore`. `DumpSerial9600`'s timeout falls straight through to `.timedout` and has no latch. The distinction is real and the ADR gets it right.
- *"TBE reads 1 at reset through D4's SRC-8 resolution"* — under D4, bit 13 is the level `ser_dat == 0`, which is 1 at reset. Coherent.
- *"the reset posture grounded on node003D/node01A3"* — and the predicate at reset evaluates `(0x0001 == 0x0001) && (0 == 0)` → 1, independent of DiagROM. Correct.
- m-26's correction — `DumpSerial`'s `.loop` opens `cmp.b #0,(a0) / beq .nomore`, so the NUL terminates and is never transmitted. Correct.

**No misattribution remains in the ADR or the design.** The corroboration is genuinely decisive external evidence for SRC-8 and the release is right to have recorded it.

---

## 4. Blocker

### B-28 (BLOCKER-grade — §6.4 No Fabricated Knowledge; the fourth "one copy short" in this release). The release document still carries the retired DiagROM claim.

`releases/R0417_Serial_UART/R0417_Serial_UART.md`, in the Gate 2 attempt-1 bullet:

> B-3 the reset postures (RXD idles MARK; TSRE reads 1 at reset —
> **DiagROM's own polling posture**); B-4 the state table closed at ELEVEN

DiagROM has no TSRE polling posture; it polls TBE. The clause is not quoted or attributed as a superseded claim — the release document asserts it in its own voice, as the ground for B-3's reset posture.

**The aggravating fact:** this is the same bullet that was edited in revision 3. The M-21 completion ("Completed per attempt 2's M-21 — what was declined and the evidence both ways…") was appended eight lines below it. The editor was inside this paragraph and passed over the retired claim at its top.

**The mitigating facts, stated so the grading is honest:** the claim is behaviourally inert (nothing implements from a gate-history bullet), the ADR and design both carry the corrected version, and the fix is deleting seven words or replacing them with the true ground. It changes no decision.

---

## 5. Major findings

### M-29. The ADR contradicts itself about which revision it is, and its history omits an entire failed Gate attempt.

The ADR's status line reads **"Proposed, revision 2"**, and the design reads **"design for ADR-0032 revision 2"**. But the record reads "rev 3" twice, the applying commit is titled "ADR-0032 rev 3", and the ADR's own body discusses rev 2 in the past tense as a revision *this text corrects*:

- D2: "M-18: **rev 2 bound "idle" to two predicates**, and the full-predicate reading deadlocks TX"
- D2: "B-17's correction; **rev 2 promoted attempt 1's hazard into a fact with the wrong bit**"

A document whose status line says it is revision 2 while its body corrects revision 2's mistakes is not one machine. Compounding it, the ADR's header narrative stops at rev 1 — "Revision 1 FAILED Gate 2 on four blockers… Rev 2 applies all of it plus M-5…M-9/m-10…m-14" — with no trace of attempt 2's FAIL or its B-15…B-17/M-18…M-21/m-22…m-27. At freeze this header is the ADR's permanent history, and it would record two revisions where three exist and one Gate failure where two occurred. CLAUDE.md's own R0400 note is the governing precedent: *"A document that names [a thing] in two places will eventually disagree with itself, and this one did."*

### M-30. The release document's Gate history has no attempt-2 entry.

It runs: Gate 0 → Gate 1 → **Gate 2 attempt 1: FAIL** (with its blockers) → **"Gate 2, re-attempt: in progress."** Attempt 2's FAIL, its three blockers, and its archived report at `docs/gate2_review_attempt2.md` appear nowhere.

The house shape is explicit and immediately adjacent — R0416's release document records every attempt on its own dated line with verdict and findings: *"Gate 2, attempt 1 (2026-08-28): FAIL — five blockers…"*, *"attempt 2 (2026-08-28, scoped): FAIL — the fold's accounting…"*, *"attempt 3… FAIL — B-11…"*, *"attempt 4… PASS WITH CONDITIONS…"*. R0417's gate history is what the milestone register reads at freeze; as it stands it would record a two-attempt Gate 2 where three occurred.

---

## 6. Minor findings

- **m-31. The retired paraphrase has one survivor in the binding artifact — Alternative C.** `(C) A TX bit counter — rejected: the source's own idle rule (the final 1) makes the data self-terminating`. "The final 1", without the position clause, is the paraphrase family B-2 proved corrupting: for `$0100` (the $00 byte) the shifter loads `$0200`, whose popcount is already 1, so a popcount reading fires immediately instead of after nine shifts. Behaviourally unreachable — D2 says `== 0x0001`, "never popcount", the design carries the full predicate in three places, and design test 2 pins `$0100` at ten bit times — and the rejection argument does not depend on the gloss: the *position* rule makes the data self-terminating just as well. One clause, zero decision risk. Named because it is the third revision in a row on this exact phrase.
- **m-32. m-27's convention label landed in the record only.** The record now says bit 9 reads 0 "(conventional, the window-placeholder precedent — m-27; bit 10 'not used at this time' likewise)". ADR D3 still states "bit 9 reads 0" inside the SRC-9 clause and "Bits 10 and 15-out-of-scope read 0 (m-14a)" with no convention label — in the binding artifact, adjacent to genuinely transcribed Table 8-9 content. That adjacency is exactly M-6's lesson.
- **m-33. The design's §17.6 rows SRC-8 but not SRC-9.** R0416's own §17.6 rows its source divergence alongside its conventions (`| SRC-7 (DMAON: ch.8 three-way vs App A two-way) | three-way modelled | row |`). SRC-9 will not be lost — the ADR's freeze-rows list carries it with trigger and owner — but the two source rows should be symmetric in the table that classifies them. One row.
- **m-34. `node01A3`'s disposition line was not given its sibling's upgrade.** It still reads "TBE (interrupt on becoming empty, not a mirror per ch.8 - App A says mirror: **a divergence to record**)", naming neither SRC-8 nor its winner — while `node003D`'s line was correctly upgraded to "SRC-9, ch. 8 wins (the R0416 SRC-7 shape)" in the same revision. Not contradictory (the divergence *is* recorded, and resolved, in F-SR4), just asymmetric with its own sibling.

---

## 7. Gate 2 substance — delta only

The scope of this attempt is transcription verification, and no architectural decision changed between revisions 2 and 3. For completeness of the Gate:

**What is genuinely new** is unchanged and correctly stated: Paula's UART is the model's first bit-serial machinery — no DMA, no grid slot, no arbiter surface — and the model's first character-stream boundary to the outside world (the RXD/TXD seam). Eleven new scalars of CPU-adjacent chipset state, a new engine class whose clock is the SERPER counter rather than the DMA grid.

**§7.3 Priority Order.** Historical Fidelity: materially stronger than at attempt 2 and now nearly clean — the ground truth states the winners, SRC-8 is resolved with executable external corroboration, and the one fabricated attribution that remains (B-28) is in a narrative bullet rather than in a modelled behaviour. Architectural Correctness, Maintainability, Reproducibility: unchanged and strong; M-18's closure removes the last implementability ambiguity attempt 2 named. Performance and Development Convenience correctly last.

**Boundaries.** No boundary judgement changes from attempt 2. §14.2 respected (byte decode is tools-side). §14.3 no leakage. §14.4 **DISCHARGED** by D9's ADR-0008 disposition. §15.6 State Ownership satisfied — the seam sets `ser_rxd`, the chipset owns it, edge detection lives inside the tick. §16.2 Component Isolation satisfied. §16.3 the new INTREQ coupling is named and correctly keyed on bit 11 alone. §16.4 moves from *partially satisfied* to **satisfied** — M-18's replace-not-shift instant and restart-from-stopped clause are the ordering rule that was owed.

**ADR determination.** ADR-0032 is required and is drafted; no additional ADR is needed. The new conventions are correctly carried as numbered register rows (CC-28 sampling phase, CC-29 overrun overwrite) rather than as separate ADRs, and the two source divergences (SRC-8 resolved, SRC-9 resolved) as source rows — matching R0416's precedent exactly. **No scope (Gate 0) or specification (Gate 1) change is indicated.** Nothing in this attempt sends the release backward.

**Gate 3 escalation** is correctly recorded as Opus per rule 13 (bit-serial timing, a new engine class), in both the ADR and the release document.

---

## 8. Conditions

Diff-verified, not self-attested — that is the point of naming them this way.

1. **B-28 — non-negotiable.** Correct or delete `DiagROM's own polling posture` in `R0417_Serial_UART.md`. The true ground is node003D + node01A3; DiagROM's poll is TBE (bit 13). This is the last instance in the release.
2. **M-29** — the ADR's status line and the design's status line to revision 3; the ADR's header history to record attempt 2's FAIL and what rev 3 applied.
3. **M-30** — a `Gate 2, attempt 2 (2026-08-28, scoped): FAIL` entry in the release document's gate history, in R0416's shape.
4. **m-31 through m-34** — one clause or one row each.

**A process condition, offered because this release's own history justifies it:** before any future "applied" claim on a named findings list, run the flattened retired-phrase sweep over *all* artifacts and paste the result. Two revisions in a row reported an enumerated list applied when it was not, and both times a thirty-second mechanical grep would have caught it. That is a cheaper backstop than a fourth review.

---

## 9. Authority boundary

This is a recommendation for Francesco's approval, not a completed gate-pass. I have no authority to move R0417 past Gate 2, and I edited no repository file — `git status --porcelain` was empty at entry and at exit. His to decide: whether PASS WITH CONDITIONS is the right grading given the fourth recurrence (FAIL is defensible and I have said why I did not choose it), who verifies condition 1's closure, and the standing TX-only override, which remains open and is now recorded with the evidence on both sides.

---

### Files and artifacts referenced

- Reviewed: `/home/francesco/projects/Aminds/docs/adr/0032-serial-uart.md`, `/home/francesco/projects/Aminds/releases/R0417_Serial_UART/docs/serial_uart_design.md`, `/home/francesco/projects/Aminds/releases/R0417_Serial_UART/docs/research_serial_uart_ground_truth.md`, `/home/francesco/projects/Aminds/releases/R0417_Serial_UART/R0417_Serial_UART.md`
- Prior attempt: `/home/francesco/projects/Aminds/releases/R0417_Serial_UART/docs/gate2_review_attempt2.md`
- Primary sources re-read: `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/diagrom/srcs/asm/earlystart.s` (1035-1102), `.../srcs/c/initcode.c` (206-260), `.../srcs/c/amiga/amiga.c` (178-215)
- Precedent consulted: `/home/francesco/projects/Aminds/docs/guides/GATE0_RESEARCH_PROTOCOL.md` (A-iv-ter), `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/R0416_Disk_DMA.md` (multi-attempt gate history), `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/docs/disk_dma_design.md` (§17.6 shape), `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md`

**Archive path for this review:** `/home/francesco/projects/Aminds/releases/R0417_Serial_UART/docs/gate2_review_attempt3.md` (not written by me — I modified no repository file, per the scope's instruction; the invoking session should archive this document there).