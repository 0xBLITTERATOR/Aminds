Execution complete. Every rev-2 repair checked against the primary corpus, the DiagROM sources, the model's code and git history. No repository file was modified (`git status --porcelain` empty at entry and exit).

---

<!-- R0417 Gate 2, attempt 2 (SCOPED) - verdict FAIL. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-28. B-15: the Gate 0 research record was NEVER OPENED in rev 2 (git-proven) - B-1's record half, M-9's record half and m-12 entirely unlanded; F-SR1 still states App A's losing STP-DB8 label as the release's own finding, F-SR4 still carries SRC-8 as an open residual against the ADR's "RESOLVED". B-16: B-2's repair missed the design's THREE copies of "only-the-final-1" plus the SRC-8 row - R0416's B-12 recurrence exactly. B-17: the DiagROM justification names the WRONG BIT - DiagROM never polls TSRE anywhere; its TX wait is btst #5,$dff018 = bit 13 = TBE (primary sources read). The decision survives; the claim does not - and the corrected version is DECISIVE external corroboration for SRC-8. M-18..M-21 (the move condition unstated, "idle" bound to two predicates - one reading deadlocks TX; CC-28 carries two conventions and the design's row carries one; owner/trigger owed; the decline's recording states its reasons but not what it declined). m-22..m-27. The ADR's own arithmetic - all four TX anchors, the TSRE reset predicate, CC-28's 1.5-interval instant, the eleven-row table - VERIFIED CORRECT. -->

# R0417 — Serial UART — Gate 2 Architecture Review (attempt 2, SCOPED)

**Model:** Opus 5, via this subagent's frontmatter default (`.claude/agents/gate-architecture-review.md`: `model: opus`). Read, not assumed: `/home/francesco/projects/Aminds/.claude/settings.json` carries a `permissions` block and **no model pin**; `/home/francesco/.claude/settings.json` carries `"model": "claude-fable-5[1m]"`, `"effortLevel": "xhigh"` — subagent frontmatter takes precedence over the session model. The Machine Timing design-phase override is CLOSED, so rule-13 escalation governs. **No fallback observed in context.**

## VERDICT: **FAIL** — recommended to Francesco, not enacted

Findings numbered from where attempt 1 stopped: **B-15…B-17, M-18…M-21, m-22…m-27.**

Attempt 1's §5 verified-clean list is not re-litigated, and the invoking session's TX-only decline is not re-litigated (its recording is checked, at M-21).

**This is a narrow FAIL, and the reason matters.** Every architectural *decision* in ADR-0032 rev 2 is now right, and I verified the arithmetic behind each one myself rather than reading it: the four TX anchors, the TSRE reset predicate, CC-28's sampling instant, the eleven-row table, the break-loopback consequence. Nothing needs re-deciding. What fails is the same thing that failed R0416 three consecutive times, and its Gate 2 attempt 3 called it in these words: *"a correction that reached the artifacts it was named against and stopped one copy short."* Here it is worse than one copy — **an entire artifact was never opened.** Rev 2's two commits (`272a49d`, `07a872b`) touched the ADR, the design and the release document. The Gate 0 research record's last commit is `b4ccd53`, Gate 0 itself. Three of attempt 1's repairs live wholly or partly in that file, and none of them landed.

And the repair introduced one new defect of the exact family attempt 1's M-6 named: a claim dressed as sourced — this time about the release's own headline instrument, and this time falsifiable from sources already sitting in the session's scratchpad.

If Francesco prefers to run this as a diff-verified conditions list rather than a third attempt, the list in §8 is complete and mechanical enough to serve as one. That is his call, not mine.

---

## 1. What was executed

| check | result |
|---|---|
| `git log` on each of the four artifacts | **the research record has NOT been modified since Gate 0** (`b4ccd53`); rev 2 = `272a49d` (ADR only) + `07a872b` (ADR, design, release doc). Confirmed independently by mtime: record 20:33, the other three 20:59 |
| D1 scalar table row count, extracted mechanically (`grep -c -E '^ *\| \`ser_[a-z_]+\` \|'`) | **exactly 11**; `ser_tx_started` absent from the table; `ser_rx_prev` present |
| nonzero resets extracted from the table | **three**: `ser_tsr` $0001, `ser_rxd` 1, `ser_rx_prev` 1 |
| TSRE at reset through the **full** predicate | `(0x0001 == 0x0001) && (0 == 0)` → **1**. B-3(b) holds |
| **TX walk, all four ADR anchors, under D2's prepend rule + check-before order** | **all four exact** — see the table in §2/B-16 |
| CC-28's `floor(3·(RATE+1)/2)` sanity-check | **correct**: start bit spans [0, R+1), data bit 0 spans [R+1, 2(R+1)), its midpoint is 1.5(R+1). Subsequent samples at +(R+1) put data bit 7 at 8.5 and the stop bit at 9.5 intervals — inside the stop bit. LONG=1 extends to 10.5, giving 11 bit times, matching D3's own "11 at LONG" |
| `node01A3` Table 8-9 re-transcribed (`LC_ALL=C /bin/grep -a`) | bit 9 `STP  Stop bit if 9 data bits are specified for receive.`; bit 8 `STP … OR … DB8  9th data bit if 9 bits are specified` — **SRC-9's composition matches the winning source exactly** |
| flattened corpus-style grep for `twelve\|TWELVE\|twelfth` across all four artifacts | literal "twelve/TWELVE" **gone**; **one survivor**: `the twelfth…` inside D1's `ser_rx_prev` row (m-22) |
| flattened grep `only.the.final.1` | **3 hits in the design** (§3, test 2, §17.6 row); 2 in the record (transcription, position clause kept) — B-16 |
| flattened grep `alias`, `nine`, `false positive` across all four artifacts | **zero hits** — m-12 did not land anywhere |
| flattened grep `MANDATORY` | **zero** — m-10 landed |
| flattened grep `STP-DB8` | **1 hit, in the record's F-SR1**, as the release's own finding, no retraction, no SRC-9 — B-15 |
| flattened grep `reconciliation` | design §17.6 `SRC-8 \| reconciliation recorded` and record F-SR4's open residual — both contradict ADR D4's "RESOLVED" |
| **DiagROM sources, read** (`srcs/asm/earlystart.s`, `srcs/c/initcode.c`, `srcs/c/amiga/amiga.c`) | **DiagROM never polls TSRE (bit 12) anywhere in the tree.** Every `$dff018` access enumerated below — B-17 |
| SRC-9 / CC-28 next-free numbering, repo-wide census | **both free and correctly taken** (SRC-1…8, CC-1…27 in use) |
| ADR D1's "CIA $FFFF precedent" | **real** — `src/machine/am_cia.c:36-37`, `cia->ta.latch = 0xFFFFu` |
| ADR Consequences "THIRTEEN `machine_state_equal`" | **13** definitions under `tests/` — the new suite is correctly the fourteenth |
| Alternative E's precedent | **real** — `include/aminds/am_cia.h:149-150`, `port_a_input` / `port_b_input` |
| m-14(e)'s shared SET/CLR tail | **real and correctly characterised** — `src/machine/am_chipset.c:1263-1281`, one tail, `derive_ipl` at its end |
| byte-width read of $DFF018 (DiagROM's actual access) | **already supported** — `src/machine/am_memory.c:543-549`, `timed_byte_read` resolves the custom window and returns `(address & 1) == 0 ? word >> 8 : word & 0xFF`. Nothing must change; nothing asserts it either (m-25) |
| milestone conformance | `CUSTOM_CHIPSET_MILESTONE_STATE.md`, "Next action: THE SERIAL RELEASE … SERDAT/SERDATR/SERPER — TX first" — within the named next action |

---

## 2. Blockers

### B-15 (BLOCKER — Family A + Family B, `GATE0_RESEARCH_PROTOCOL.md`). The Gate 0 research record was never opened. Three of attempt 1's repairs are unlanded there, and the record now states the *loser* of SRC-9 as the release's own finding.

Proven from git, not inferred: `releases/R0417_Serial_UART/docs/research_serial_uart_ground_truth.md` was last written at `b4ccd53` — "R0417 Gate 0 research record". Neither rev-2 commit touches it.

Consequences, each verified by flattened grep:

**(a) B-1's record half.** F-SR1 still reads `… TSRE 12, RXD 11 …, STP 9, STP-DB8 8, DB7-0 …`. That is App A's condition-free label — the reading that **lost** SRC-9 on three grounds — presented as the release's own finding, with no condition, no winner, and no occurrence of "SRC-9" anywhere in the record. The project has a precedent for exactly this and the protocol cites it as a founding corrective: R0410's SRC-1 retraction was required to be written **into the record** (`research_bitplane_dma_ground_truth.md:152-173`, "the retraction as attempt 4 verified it"). R0416's own record shows the house shape, both in the node line and in the finding text: *"node0030 prints a TWO-WAY mirror omitting DSKEN — SRC-7, the chapter table wins"*.

**(b) M-9's record half.** F-SR4 still reads *"a reconciliation stated, the residual recorded; trigger: hardware evidence; owner: the milestone release flow"* — while ADR D4 says *"SRC-8 RESOLVED with a winner … rev 1's open residual retired"*. Two artifacts of the same release, opposite statuses, on the same question. The design's §17.6 row (B-16) takes the record's side.

**(c) m-12 entirely.** `alias`, `nine`, `false positive`: zero occurrences across all four artifacts. A-i still asks for the aliases to be shown; attempt 1 ran the widened sweep and dispositioned all nine hits as false positives, and that result exists nowhere in the repository.

**(d) An unnoticed consequence.** B-3(c)'s buffer clause — the two convergent sources (`node01A3` "after **both** the word currently in the shift register **and** the word placed into SERDAT have been transmitted"; `node003D` "Reset by loading into buffer") — appears in the ADR and in **no** record finding. F-SR2 transcribes only `node01A4`. The ADR's own TSRE predicate therefore has no ground-truth artifact behind half of itself, which is the shape A-v exists to prevent.

The record is not incidental documentation here. It is precisely the artifact this project's own Gate 0 protocol says Gate 2 checks Family A and Family B against ("a reviewer at Gate 2 checks A-i…A-v and B-i…B-iv against artifacts in the record"), and it is the permanent source-truth artifact at freeze.

### B-16 (BLOCKER — §7.2 No Magic; R0416's B-12 recurrence). B-2's repair reached the ADR and stopped three copies short, and the copies it missed are the ones Gate 3 and the freeze read.

The design still carries the exact paraphrase B-2 proved corrupting, in three places:

- §3: `TSRE = only-the-final-1`
- §4 test 2: `TSRE's only-the-final-1 idle rule`
- §5 §17.6: `| TX idle rule | behaviorally sourced | TSRE's only-the-final-1 |`

None of the three carries the position clause (`== 0x0001`, never popcount), none carries the buffer clause (`ser_dat == 0`), and none carries the evaluation order. The §17.6 row additionally classifies it "behaviorally sourced" using the wording Gate 2 attempt 1 ruled inadequate — and §17.6 rows are lifted into the milestone register at freeze, which is the propagation attempt 1 named at M-6 and which would now carry the retired paraphrase into permanent history. The same row block carries `| SRC-8 | reconciliation recorded | level vs edge |`, contradicting D4.

**Stated honestly: this is a documentary blocker, not a behavioural one.** Design test 2 enumerates the $00 case ($0100, ten bit times) and the degenerate $0001 (2 bit times, terminates) explicitly, so an implementer following the acceptance shape cannot ship the corruption — the test would fail loudly. That mitigation is why it is B-16 and not a re-derivation of B-2. It does not make the surviving copies acceptable in the artifact that becomes the register row.

**The walk the scope asked for, executed against D2's prepend rule (`ser_tsr := word << 1`), one shift per bit boundary, predicate checked before each shift:**

| SERDAT | `ser_tsr` at move | TXD sequence | TSRE fires when | bit times |
|---|---|---|---|---|
| `$01AB` | `$0356` | 0, 1,1,0,1,0,1,0,1, 1 | `ser_tsr == $0001` after 9 shifts | **10** ✓ |
| `$0100` (the byte $00) | `$0200` | 0, 0,0,0,0,0,0,0,0, 1 | after 9 shifts | **10** ✓ |
| `$03AB` (two stop bits) | `$0756` | 0, 1,1,0,1,0,1,0,1, 1, 1 | after 10 shifts | **11** ✓ |
| `$0001` (degenerate, legal) | `$0002` | 0, 1 | after 1 shift | **2, terminates** ✓ |

Start bit first (prepended 0), D0…D7 LSB-first, stop bit(s), predicate firing at the boundary **after** the final stop bit has held the line for its full bit time, the 1 remaining as both last stop bit and idle mark. **All four ADR anchors are arithmetically exact.** The ADR's numbers are right; the design's words about them are the retired ones.

### B-17 (BLOCKER — §6.4 No Fabricated Knowledge). The DiagROM justification names the wrong bit, in all three documents. DiagROM never polls TSRE.

Rev 2 promoted attempt 1's *hazard* into a *fact*, three times:

- ADR D2: "At reset the predicate reads 1 (idle) — **the posture DiagROM's register-polling loop requires** (B-3b)."
- design test 8: "TSRE reads 1 at reset — **DiagROM's own polling posture**, B-3b"
- release document: "TSRE reads 1 at reset — **DiagROM's own polling posture**"

DiagROM's sources are in the same scratchpad the release already used for the binary. Every `$dff018` access in the tree, enumerated:

```
srcs/asm/earlystart.s:1051   btst  #5,$dff018    ; check if byte is transmitted   (DumpSerial9600)
srcs/asm/earlystart.s:1081   btst  #5,$dff018    ; check if byte is transmitted   (DumpSerial)
srcs/c/initcode.c:222        if (*(volatile uint16_t *)0xdff018 & (1u << 13)) break;
srcs/c/initcode.c:258        if (*(volatile uint16_t *)0xdff018 & (1u << 14)) break;
srcs/c/amiga/amiga.c:193     if (custom->serdatr & (1 << 13))   // Check TBE bit (bit 13)
srcs/c/amiga/amiga.c:213     else if (!(serdatr & (1 << 14)))   // Check RBF bit (bit 14)
srcs/asm/othertest.s:887     move.w SERDATR(a6),d0              (display, not a poll)
```

`BTST #imm,<memory ea>` is a **byte** operation on the 68000. $DFF018 is even, so it reads bits 15-8; bit 5 of that byte is **bit 13 of the word = TBE**. DiagROM's own code agrees with that reading twice over: the C path's inline comment says "Check TBE bit (bit 13)", and the asm path clears INTREQ `$0001` immediately after each write, commented "turn off the TBE bit". **Bit 12 (TSRE) is polled nowhere.** (`amiga.c:185`'s block comment says "Wait for TSRE (bit 13)" — DiagROM's own conflation of the two names; the *bit* it then tests is 13.)

What DiagROM's polling loop actually requires is **TBE = 1 at reset**, and the model delivers it — but through D4's SRC-8 resolution (bit 13 = the level `ser_dat == 0`, which is 1 at reset), not through the TSRE reset posture. The B-3(b) decision itself is unaffected: `ser_tsr = $0001` is grounded on `node003D` and `node01A3` independently, and stands.

**The correction is worth more than the claim it replaces, and this is the part the release should want.** Under App A's losing "TBE (mirror)" reading, SERDATR bit 13 at reset would read INTREQ bit 0 = 0, and `DumpSerial` would spin its full 30,000-iteration timeout for every character; each timeout increments an error counter, and at 40 it branches to `.onetoomany`, which sets bit 31 of the carried flag word — and `DumpSerial`'s own entry test (`btst #31,d7 / bne .nomore`) then makes **every subsequent call return immediately: serial output permanently disabled for the rest of the run.** The release's headline instrument is silently dependent on SRC-8 being resolved the way D4 resolves it. That is exactly the independent corroboration B-i asks for on a single-source claim, it is executable rather than argued, and it belongs in the record.

Why this is a blocker rather than a major: it is attempt 1's M-6 family — a claim dressed as sourced — recurring *one revision later, in the same release, introduced by the repair itself*, and asserted in three documents. §6.4 is a CLAUDE.md non-negotiable. A fourth instance in this release should end the attempt on its own.

---

## 3. Major findings

### M-18. The TX move condition is unstated, and D2 binds the word "idle" to two different predicates — one available reading deadlocks the transmitter.

D2 says *"when the shifter is idle, the word moves"*, and later *"At reset the predicate reads 1 (**idle**)"* — where "the predicate" is `(ser_tsr == 0x0001) && (ser_dat == 0)`. The manual uses the same word for the same register (`node01A3`: "the register is now idle"). An implementer who reads "idle" consistently across D2 gates the move on the full predicate — and since a pending word makes `ser_dat != 0`, the predicate is false exactly when a move is wanted: **no word ever moves, TBE never rises, and DiagROM times out forever.**

The correct condition is the shifter half alone, `ser_tsr == 0x0001`, and the ADR should also state the instant, because the arithmetic is not free either:

- **Back-to-back:** at the boundary where `ser_tsr == 0x0001` and `ser_dat != 0`, the load must **replace** the shift (`ser_tsr := ser_dat << 1`). Shifting instead would take `$0001 → $0000` and drive a 0 that happens to look like a start bit while the queued word is lost; loading one boundary *earlier* would truncate the stop bit to zero bit times and put a 9-bit-time frame on the wire.
- **From stopped:** the bit counter is not running, so the write itself restarts it. Deterministic either way, but it needs one clause — attempt 1 flagged "the write→move instant" as an open §16.4 ordering question and rev 2 did not answer it.

Both readings are visible in one paragraph, and they differ observably. §16.4 asks for the ordering rule; §7.2 asks that one word not do two jobs.

### M-19. CC-28 carries two unrelated conventions, and the design's §17.6 row carries only one — so the overwrite decision disappears at freeze.

ADR D3 decides the overrun overwrite ("the new word is present, the unread one destroyed") and files it *"in CC-28's row"*. The ADR's Consequences agrees: "**CC-28** (the sampling phase + the overrun-overwrite choice)". The design's §17.6 row names only the sampling phase. Since the register is populated from §17.6 at freeze, the overwrite convention would be lost — and it is a genuine behavioural choice about destroyed data, not a note.

Two unrelated conventions cannot share one number cleanly in any case: the register's rows carry one trigger and one owner each. Give the overwrite **CC-29** (next free, verified) with its own trigger and owner, or state both explicitly in one row.

### M-20. Owner and trigger are owed on the new rows.

The standing rule (this repository's own live register, and the R0416 precedent row `**SRC-7** … | three-way modelled, R0416 | trigger: hardware evidence; owner: the milestone release flow`) is that every residual, deviation and convention carries an owner and a concrete reopening trigger — including *resolved* divergences. CC-28's sampling-phase half has both. **SRC-9, SRC-8-as-resolved, and the overwrite convention have none anywhere.** The ADR's Consequences names the freeze rows but not their triggers.

### M-21. The decline's recording states its reasons but not what it declined — and it omits the strongest argument in its own favour, which I found while checking it.

The release document is honest about the fact and the authority (declined by the orchestrating session; reasons given; "Francesco may override at ratification"), and both reasons check out. What it does not state is the reviewer's **ground** for offering the option: that B-1, M-5, M-6 and most of B-4 were RX-only, so TX-only was the near-source-clean path. Francesco cannot weigh an override he is shown only one side of (this is the standing "explain it at the moment you hand it over" rule).

**And the decline is better-founded than its own recording says.** `srcs/c/initcode.c:206-260` is DiagROM's `realLoopbackTest`: it writes `$0100 | char` to SERDAT and then **waits on RBF (bit 14)** for the character to come back. A TX-only R0417 could not run it. That is a concrete instrument-side reason to keep RX in this release, it is primary evidence, and it is not in any artifact.

---

## 4. Minor findings

- **m-22. "the twelfth…" survives in D1's `ser_rx_prev` row** — an eleven-row table containing a row that calls itself the twelfth. Literal "twelve/TWELVE" is gone from all four artifacts (flattened check); this fragment is what is left of it. It reads as a half-deleted callback to attempt 1's "which may be the missing twelfth".
- **m-23. Design §1 says two scalars reset nonzero; three do** — `ser_tsr` $0001, `ser_rxd` 1, **`ser_rx_prev` 1**. The ADR's table is right (and `ser_rx_prev = 1` is the coherent choice: a 0 there with an idle-1 pin would be harmless but would mean the reset state describes a line transition that never happened).
- **m-24. Design §3 still says "mid-bit sampling" unqualified**, in the engine paragraph Gate 3 reads, with no reference to CC-28. §5 has it right. One cross-reference.
- **m-25. Assert the byte read.** DiagROM's actual TX poll is `btst #5,$dff018` — a **byte** access. The model already answers it correctly through the existing lane rule (`am_memory.c:543-549`, even byte → `word >> 8`, itself grounded on node02D3's `MOVE.B VHPOSR(a0),d6`), so **nothing must change**. But the release's headline instrument depends on it and design test 1 asserts only "the three selects; W/R-only placeholders". One clause: a byte read at $DFF018 returns bits 15-8, and bit 5 of it is TBE.
- **m-26. Correcting attempt 1, per B-iv.** Its motivating sentence for B-2 — "DiagROM's own output stream will contain NUL padding" — is falsified by the source: `DumpSerial`'s loop terminates *on* the NUL (`cmp.b #0,(a0) / beq .nomore`), so DiagROM never transmits `$0100`. B-2's substance is untouched: `$0100` is a legal write, the predicate must be right for it, and rev 2 correctly does not repeat the DiagROM attribution. Recorded so a corrected record does not inherit a reviewer's error.
- **m-27. Two SERDATR bits read 0 by choice, not by transcription.** `node01A3` assigns bit 9 only "if 9 data bits are specified" and calls bit 10 "Not used at this time"; reading them as 0 is the window-placeholder posture (CC-1's family), not something the manual states. Given M-6's whole lesson, one word — "conventional, on the placeholder precedent" — closes it.

---

## 5. Verified clean at rev 2 — the repairs that are real, stated so they are not re-checked

- **B-4 closes.** Eleven rows, counted mechanically; every scalar has a stated role; `ser_tx_started` is gone from the table (surviving only in its own retraction line and the release document's history). `ser_rx_prev`'s edge-detection role is stated, edge-hunting is chosen **with its reason**, and the consequence is coherent: a sustained break gives a 1→0 edge once, one character of `$00`, then `ser_rx_prev` stays 0 and no further edge exists — one character then silence, exactly as design test 8 asserts. Level-hunting would churn; the ADR says why it did not choose it.
- **B-3 closes.** `ser_rxd = 1`, `ser_tsr = $0001`, and TSRE reads 1 at reset **through the full predicate** — I evaluated both conjuncts, not the first one. The nonzero-reset precedent cited is real (`am_cia.c:36-37`).
- **B-2's substance closes in the ADR.** The position clause is kept (`== 0x0001`, "never popcount"), the buffer clause is added with both convergent sources, the evaluation order is stated, and all four worked anchors are arithmetically exact under the prepend rule (§2/B-16's table). The prepend rule itself is a good simplification — it removes the need for a start-bit phase flag, which is why the table stays at eleven.
- **B-1's substance closes in the ADR and the design.** SRC-9's per-mode composition matches `node01A3`'s Table 8-9 verbatim, the three grounds are all stated, and design test 4 now points at Table 8-9 with "NOT node003D, whose bit-8 gloss lost at Gate 2".
- **CC-28's instant is right.** `floor(3·(RATE+1)/2)` is the first *data* bit's midpoint, not the start bit's — a better choice than attempt 1's suggested `(RATE+1)/2`, and the downstream cadence lands data bit 7 at 8.5 and the stop bit at 9.5 intervals. The odd-interval floor rule is stated. Sampling resumes hunting half a bit before the earliest possible next start edge, so gap=0 arrival is catchable.
- **M-5 lands**: labelled an inference, the manual's window explained as the back-to-back worst case, LONG=1's 11 noted, the overwrite decided, and design test 5 pins gap=0 for the boundary case and asserts the INTREQ-bit-11-only clear.
- **M-7 lands** as D9, in ADR-0029 D8's shape, including the observation that the bare-metal serial console is ADR-0008's founding case.
- **M-8 lands** as Alternative E, honestly — it says the CIA field shape is *closer* here than at R0416 and was **substantially adopted**, rather than manufacturing a rejection.
- **M-9's substance lands in the ADR**: SRC-8 resolved with the winner, the composition spelled bit by bit (15 = `ser_ovrun`; 14 = INTREQ bit 11 true mirror; **13 = the level `ser_dat == 0`, not INTREQ bit 0**; 12 = the TSRE predicate; 11 = `ser_rxd`; 9-0 per SRC-9), the phantom-OVRUN-mirror note present, the bit-14 typo note present. B-17's DiagROM evidence independently confirms the winner.
- **m-10, m-11, m-13, m-14(a)-(e) all land.** "MANDATORY" is gone; the TX poll phase is per-CCK after the tick with TXD stable across the bit, and the harness rate is SERPER-derived; zero-is-empty is labelled a convention and no TBE edge is raised on a zero write; all five m-14 clauses are present and correctly stated.
- **SRC-9 and CC-28 are the next free numbers**, verified by repo-wide census.
- **Milestone conformance** unchanged and correct.

---

## 6. Family A and Family B, at rev 2

**Family A** is where it was at attempt 1: the 65-node sweep, the full disposition table and the 11 USED nodes still stand and are still the best in the corpus — but **A-i's one gap is untouched** (m-12), because the record was never opened.

**Family B is still the failing family, and for a new reason on top of the old one.** B-ii/B-iv now fail *at the record specifically*: SRC-9's resolution exists in three documents and not in the one the protocol says Gate 2 checks, while that document states the losing reading as its finding; and SRC-8's resolution and its residual-with-trigger coexist in the same release. Attempt 1 named a divergence recorded as an unresolvable residual; rev 2 resolved it in one place and left the residual standing in two. B-i improves in one direction — D4's argument is good — and B-17 supplies the external corroboration that would make it airtight, once recorded.

---

## 7. Priority order (§7.3) and boundaries — delta only

**§7.3.** Historical Fidelity is materially stronger than at attempt 1: every rank-1 defect attempt 1 named is correctly decided in the binding artifact. It is not yet *clean*, because B-15 leaves the ground truth stating the loser and B-17 leaves a fabricated attribution in three documents — and rank 1 is where this project does not trade. Architectural Correctness is now strong throughout: ADR-0008 is dispositioned (M-7 closed), the seam is a seam, the tail's first engine-state write is named. Maintainability: B-4's table closes; M-18's ambiguity is the one implementability gap left. Reproducibility: the reset postures are right and the fourteenth `machine_state_equal` covers the new state. Performance and Development Convenience unchanged and correctly last.

**Boundaries.** No boundary judgement from attempt 1 changes. §14.4 moves from **UNDISCHARGED to DISCHARGED** (D9). §16.4 remains **partially satisfied**: the seam's poll phase and non-derivation are now stated (m-11, m-14d), and the write→move instant is still not (M-18). §16.3's new coupling is named and now correctly keyed on INTREQ bit 11 alone. §15.6 State Ownership is satisfied: the table closes, the seam writes `ser_rxd` and the chipset still owns it, and edge detection is inside the tick rather than at the seam call — which was the ownership question in disguise, and it is answered.

---

## 8. What must change before Gate 2 can be re-attempted

1. **B-15 — open the research record.** SRC-9 written in, with the winner and the three grounds, in F-SR1 *and* in `node003D`'s disposition line (R0416's SRC-7 shape); F-SR4 rewritten to SRC-8 RESOLVED with its winner; m-12's widened alias sweep and its nine-node false-positive disposition added; F-SR2 given B-3(c)'s two convergent sources for the buffer clause.
2. **B-16 — the design's four copies.** The three "only-the-final-1" occurrences replaced by the predicate as ADR D2 spells it, and the §17.6 `SRC-8 | reconciliation recorded` row replaced by the resolution.
3. **B-17 — correct the DiagROM claim in all three documents.** State what is true: the reset posture is grounded on `node003D` + `node01A3`; DiagROM's own polling loop requires **TBE (bit 13)** to read 1 at reset, via `btst #5,$dff018` in `earlystart.s:1051/1081` (a byte read of the high lane), corroborated by `initcode.c:222` and `amiga.c:193`; and record the corroboration that under App A's losing SRC-8 reading DiagROM would disable its own serial output after 40 characters.
4. **M-18** — the move condition given as `ser_tsr == 0x0001` with its instant, so "idle" stops doing two jobs.
5. **M-19, M-20** — the overwrite convention given its own number (CC-29) or stated in the design's row; owner and trigger on SRC-9, SRC-8-resolved, and the overwrite.
6. **M-21** — the decline's recording completed with what it declined and with the `realLoopbackTest` evidence that supports it.
7. **m-22 through m-27** — one clause each.

None of this reopens a decision. All of it is transcription into two artifacts plus five clauses.

---

## 9. Authority boundary

This is a recommendation for Francesco's approval, not a completed gate-pass. I have no authority to move R0417 past Gate 2, and I edited no repository file — `git status --porcelain` was empty at entry and at exit. The verdict, the three blockers, the choice between a third attempt and a diff-verified conditions list, and the standing TX-only override are all his.

**Archive path for this review:** `/home/francesco/projects/Aminds/releases/R0417_Serial_UART/docs/gate2_review_attempt2.md`

---

### Files and artifacts referenced

- Reviewed: `/home/francesco/projects/Aminds/docs/adr/0032-serial-uart.md`, `/home/francesco/projects/Aminds/releases/R0417_Serial_UART/docs/serial_uart_design.md`, `/home/francesco/projects/Aminds/releases/R0417_Serial_UART/docs/research_serial_uart_ground_truth.md`, `/home/francesco/projects/Aminds/releases/R0417_Serial_UART/R0417_Serial_UART.md`
- Primary sources: `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/ahrm_full/node01A3` (Table 8-9); DiagROM sources at `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/diagrom/srcs/` — `asm/earlystart.s:1035-1102`, `c/initcode.c:206-260`, `c/amiga/amiga.c:178-215`
- Code verified: `/home/francesco/projects/Aminds/src/machine/am_memory.c:512-558` (`timed_byte_read`'s lane rule), `/home/francesco/projects/Aminds/src/machine/am_chipset.c:1263-1281` (the shared SET/CLR tail), `/home/francesco/projects/Aminds/src/machine/am_cia.c:36-37` (the $FFFF reset precedent), `/home/francesco/projects/Aminds/include/aminds/am_cia.h:149-150`
- Precedent consulted: `/home/francesco/projects/Aminds/docs/guides/GATE0_RESEARCH_PROTOCOL.md`, `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/docs/research_disk_dma_ground_truth.md` (SRC-7's record shape), `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/docs/gate2_review_attempt3.md`, `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md`