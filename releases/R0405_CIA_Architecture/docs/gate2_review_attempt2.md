<!-- R0405 Gate 2, re-attempt - verdict PASS WITH CONDITIONS. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-26. Archived verbatim as release evidence; the ten conditions are applied as the rev 2 condition pass recorded in the release document. -->

# ADR-0022 rev 2 — Gate 2 Re-attempt Review

**Reviewer context, per §7.2.** The Machine Timing design-phase pin is closed. `/home/francesco/projects/Aminds/.claude/settings.json` carries `permissions` only — no `model`/`fallbackModel`. The user-level `/home/francesco/.claude/settings.json` carries `"model": "claude-fable-5[1m]"` and `"effortLevel": "xhigh"`; this Gate ran on the `gate-architecture-review` frontmatter default (Opus), which takes precedence over the session model and is what was actually in force. No rule-14 substitution to record. *(Aside, outside R0405's scope: `CLAUDE.md` states the user-level file "already forces `effortLevel: max` globally"; the file actually reads `xhigh`.)*

**Verification posture.** No repository file was read-modified. All probes and builds went to the session scratchpad. Every quotation below was re-verified against the cached HTML directly, not against R0404's or revision 2's transcription.

---

## Verdict

**PASS WITH CONDITIONS**

Recommendation for Francesco's approval, not a completed gate-pass. Final authority over architecture and release approval is his (Manifest, *Human and AI Collaboration*; Roadmap §3).

All three blocking findings are genuinely discharged — not name-checked. F-1's wrong reset value is replaced by node0153 as transcription; F-3's obligation is discharged by a real re-route with `handle_reset`'s direct call removed and the **Amends** header corrected; F-4's non-existent routing path is replaced by an explicit attach whose direction I traced and confirmed acyclic. The architecture is sound and demonstrably implementable: the draft compiles clean under `-Wall -Wextra -Werror` and passes 86/86 (re-run and confirmed).

Nine new findings remain. None moves any of the seven decisions, which is why this is not a second FAIL. Three of them change *asserted behaviour* and must be applied to the ADR and design **before Gate 3 opens**, not left for Gate 3 to discover.

---

## Condition-by-condition

**1. Fetch/read nodes 014F–0153, sweep the appendix's link graph, re-derive Decisions 3/5/6/7, record the R0404 erratum — DISCHARGED.**

All five leaves are read and *used*: 0153 drives Decision 5's reset transcription, 0151 CC-1's restatement, 0152 the `/IRQ` open-drain idle, 0150 the register-map delegation. (014F contributes nothing substantive — correctly, it says only that R/W selects direction.) The erratum is recorded in `/home/francesco/projects/Aminds/releases/R0405_CIA_Architecture/R0405_CIA_Architecture.md` §3 and in `CUSTOM_CHIPSET_MILESTONE_STATE.md` §1; `git status` confirms the frozen R0404 folder is untouched (§11.2).

**I verified the sweep independently** by extracting every `nodeXXXX.html` reference from the 38 cached Appendix F files (012E–0153). Outbound references, with their referrers:

| node | referred from | cached? |
|---|---|---|
| 0102, 0106, 0110, 0114, 0172, 01AA | node014A signal names (`ack*`, `CTS*`, `MTR*`, `SEL0*`, `KCLK/KDAT`, `RDY*/TK0*/WPRO*`) | no — connector/interface pinouts |
| 01A0 | node013E, "Paula chip" | no — chapter 8 cross-reference |
| 0240 | every page's nav bar | no — master index |
| 0154 | n0153 nav | yes |
| 02E1 | node014A, "8520_timing.asm" | yes |

The claim holds as stated ("every remaining uncached reference is an outbound cross-reference (connector pinouts, the master index) or is node02E1"). One imprecision: node01A0 is an outbound cross-reference but is neither a connector pinout nor the index, so the parenthetical is incomplete. Substance unaffected — node01A0 is Paula's RS-232 port, which node013E itself puts outside the CIA. Also verified: no Appendix F node in 012E–0153 is referenced-but-uncached.

**2. Delete CC-4; transcribe node0153; add node0136's toggle rule; number only genuine residue — PARTIALLY DISCHARGED.**

CC-4 is gone from ADR §5 and design §4; node0153 is quoted verbatim and matches `g2/n0153.html` word for word, including "the timer latches to all ones"; node0136's "set high whenever the timer is started, and set low by RES" is carried and matches `ahrm/node0136.html` verbatim. The TOD-runs-at-reset residue is correctly labelled "an **inference, not a convention**".

What is missing is the *second* residue. Both documents assert "the **one** genuine residue". There is a second one, and it is observable — see **NF-2**.

**3. Resolve the OVL authorship; route RESET through a CIA reset; correct the Amends header — DISCHARGED.**

`handle_reset`'s `am_memory_set_overlay(memory, 1)` (`/home/francesco/projects/Aminds/src/machine/am_cpu.c:51427`) is removed, not kept as a second writer. The **Amends** header now reads "**ADR-0016 Decision 5 — discharged**", which is exactly right: ADR-0016 D5 recorded "Alternative E … routing this through a reset-line abstraction was considered and rejected — … with no CIA there is nothing to route through", and ADR-0022 adopts that rejected alternative now that the CIA exists. Power-on ordering is written down and matches the code I traced (`am_machine.c`: timing → chipset → memory → bus → cpu). The mechanism gap is **NF-4**, not a failure of the condition.

**4. Explicit memory→CIA routing decision — DISCHARGED.**

`am_memory_attach_chipset(am_memory_t *, struct am_chipset *)`, forward-declared, wired only in `am_machine_init` (ADR-0015 D1). I traced the direction: Memory → Chipset → CIA, with the CIA calling nothing. `am_bus.h`'s structural rules exist to break `Memory → Bus → Chipset → Memory`; the new edge is Memory → Chipset directly and the Chipset still calls nobody, so the graph stays acyclic. The OVL inversion is real, not cosmetic: `am_cia_write` returns effects, `am_memory.c` applies them to its own `overlay`. Bench posture stated (NULL pointer → DEVICE placeholder). The no-pointer-in-`am_chipset_t` constraint is stated *with* its reason; `am_cia_t` as drafted contains only scalars, so it holds. Two consequences the ADR does not name are in **NF-5** and **NF-9**.

**5. Restate CC-1 on node0151's footing; cover the wrong-parity byte — DISCHARGED.**

node0151 verified verbatim ("These pins are high impedance inputs unless CS is low and R/W and 02 are high"). The discharge trigger is correctly re-pointed at A500 bus-buffer behaviour rather than the 8520. The wrong-parity byte case is stated explicitly in both ADR D3 and design §2. The "zero new code" claim is verified: `path_word_read` (`src/machine/am_memory.c:171-179`) does compose a word from two independently resolved byte reads, and DEVICE bytes resolve to `0x00`.

**6. Complete the enumerated semantics; add the partiality rule — PARTIALLY DISCHARGED.**

Every item the condition named is present and verbatim-correct: node0137's one-shot auto-start, node0146/0148's START auto-clear and LOAD read-back-zero, node0131's read-the-pins rule. CC-5 exists. The node02E1 corroboration is genuine — I read the listing: it masks START away (`and.b #%11000000` then `or.b #%00001000`), writes TALO then TAHI, and busy-waits, which only works under node0137.

But revision 2 claims the enumeration is "**complete against the full appendix**", and it is not. See **NF-1** (node0135) and **NF-8** (node0132's PC pin). CC-5's own integrity is **NF-7**.

**7. Restate node014B as a paired label transposition — DISCHARGED, and independently confirmed.**

I decoded the strings myself. CIAA's printed `101x xxxx xx01 rrrr xxxx xxx0` gives A13=0, A12=1, A0=0; $BFD000 gives exactly A13=0, A12=1, A0=0 — i.e. CIAB. CIAB's printed string gives A13=1, A12=0, A0=1; $BFE001 gives exactly that — i.e. CIAA. The transposition is a clean pair, the rescue works, and node014A's "(A12\*)" / "(A13\*)" rows are verbatim as quoted. The statement that **A0-in-select rests on the rescued strings** is correct and correctly qualified: node0150 names RS3–RS0 only, and node014A's `BFEr01`/`BFDr00` fix A0's *value* without establishing it is decoded.

**8. §17.6 classifications + §24.3 impact — DISCHARGED.** Present in both documents, with the impact statement the condition asked for. One label quibble in **NF-10**.

**9. Resolve the CNT/SDR inconsistency; state SP and FLAG unreachable — PARTIALLY DISCHARGED.**

SP and FLAG are stated unreachable with triggers ✓. The CNT deferral is stated — but the statement is factually wrong for one of the four INMODE combinations, and the draft implements the wrong version. See **NF-3**. The pull-up citation is also overstated: **NF-6**.

**10. Name the `check_bus_discipline.sh` extension — DISCHARGED.** ADR Consequences and design §7 both name it, correctly scoped to "every participant translation unit". I confirmed the script's check (2) is a file-scoped `grep -n 'am_cpu' src/machine/am_chipset.c`.

**11. Release Definition Document + markers; state Gate 2 inheritance — DISCHARGED as to artifacts.**

`R0405_CIA_Architecture.md`, `specs/README.md`, `tests/README.md`, `target/NOT_APPLICABLE.md`, `host/validation_report.md` all exist on R0404's precedent. Inheritance is stated. The *content* of the inheritance claim conflicts with the Gate Model Policy — **NF-11**.

**12. Correct the ownership justification; add the peer alternative — DISCHARGED.**

Verified against the Manifest: §15.6 does separate "Chipset subsystem" from "Device subsystems own: peripheral-specific state"; §19.1's enumeration is Agnus/Denise/Paula/DMA/Copper/Blitter/display/audio with no CIA; `grep -n "8520\|CIA"` over the Manifest returns zero hits. The ADR's Context now says all three plainly and argues placement rather than citing. Alternative (E) — peer `am_cia_pair` owned by `am_machine_t` — is present with a real cost argument (three new seams).

**13. Small precision items — PARTIALLY DISCHARGED.**

- E formula: **fixed and correct.** `E = CPU/10 = 2·CCK/10 = CCK/5`; 3,546,895 × 2 / 10 = 709,379 exactly, matching node014D and node02E1's own comment block, both verified.
- CC-2 beam-lock: **correct.** 3,546,895 / 70,824 = 50.0804 Hz; `AM_TIMING_CCK_PER_FRAME_PAL` is 70824.
- Roadmap v1.3-normative / v1.4-for-ordering: **fixed** in ADR Context and release doc §1.
- "Floating input" reasoning: replaced, but **overshoots** — **NF-6**.
- Affected test assertions: **named, and named wrongly** — **NF-5**.

**14. Re-scope Decision 7's successor — DISCHARGED.** Two releases, each with one source (ch.7 + node0164/0036; Figure 10-6), and Alternative C's argument is no longer self-contradicted. One ordering observation in **NF-12**.

---

## New findings

**NF-1 — CONDITION. The design and the draft both assert the sources are silent about the PBON/DDRB interaction. node0135 states it explicitly, and is not cited anywhere.**

*Falsifiable claim.* `releases/R0405_CIA_Architecture/docs/cia_architecture.md:148-151` reads: "PB6/PB7 carry the timer output when PBON is set … **the sources do not state the DDR interaction, so under CC-5** the timer output simply replaces the bit's read value while PBON is set." `src/machine/am_cia.c:199-201` repeats it verbatim in `port_read`'s doc comment.

*Evidence.* `ahrm/node0135.html`, cached since before this review, verbatim:

> "A control bit (CRx1) allows the timer output to appear on a port B output line (PB6 for timer A and PB7 for timer B). **This function overrides the DDRB control bit and forces the appropriate PB line to become an output.**"

`grep` over `docs/adr/0022-cia-8520-pair.md`, the design, and all three draft files: node0135 appears in none of them.

*Why it matters, and why it is a CONDITION not a BLOCK.* Behaviourally the two readings coincide — I probed it (`P5`): PBON with DDRB=0 gives PB6 = the timer output either way. So no wrong behaviour ships. But this is the *identical* §6.4 pattern attempt 1 blocked on in F-1 — a claim of documentary silence over a node that states the answer — occurring in a revision whose headline is "complete against the full appendix". It also spends CC-5 where CC-5 does not apply.

*Resolves it.* Cite node0135, delete the CC-5 invocation, and state the behaviour as transcription.

**NF-2 — CONDITION. The timer counter's reset value is an unstated, observable interpretation, and the draft's own comment misdescribes what it does.**

*Falsifiable claim.* Both documents say the node0153 reset is a transcription with "the one genuine residue" being TOD-runs-at-reset. There is a second residue: node0153 says "the timer latches to all ones. All other registers are reset to zero", and node0133 makes the counter a distinct, register-readable entity ("a 16-bit read-only timer counter and a 16-bit write-only timer latch"). Whether the counter falls under "all other registers" (→ 0) or reloads with the latch (→ $FFFF) is genuinely ambiguous in the text, and the two readings are observably different.

*Evidence.* `am_cia_init` (`src/machine/am_cia.c:20-42`) memsets, then sets only the latches to $FFFF — counter = 0. My probe:

```
P1 reset counter TALO=00 TAHI=00
P1 after 1 E tick: ICR_DATA=01 (TA=1)  counter=FFFF
```

A timer started without a period write underflows on the **first** E period, then runs 65536-E cycles. `include/aminds/am_cia.h:93-96` describes this as "a timer started without setting a period counts a full 65536-E cycle, not underflow-per-E" — which omits the immediate first underflow entirely, and attributes the observable to the latch when the first underflow is governed by the counter. `tests/machine/test_cia_core.c` never asserts the counter's reset value: line 84 issues a LOAD strobe first, so the choice is untested as well as unstated.

*Resolves it.* Name the counter's reset value as a numbered interpretation of node0153 in Decision 5 (the same treatment TOD-runs-at-reset already gets), state its observable, and correct the header comment. Note that $FFFF is the reading under which the header comment as written would be true — if that is the intended behaviour, the code is wrong; if 0 is intended, the comment is.

**NF-3 — CONDITION. CRB INMODE=11 is documented, reachable this release, asserted by both documents to be unreachable, and implemented as unreachable.**

*Falsifiable claim.* ADR D7 and design §3 both say "CNT-clocked timer modes are decoded but cannot fire: the CNT pin idles high … and nothing drives an edge." node0148's mode 11 does not need an edge — it needs a *level*.

*Evidence.* `ahrm/node0148.html`, verbatim: "`1 1  Timer B counts Timer A underflow pulses while CNT pin is held high.`" The design itself establishes that CNT idles **high**. Therefore mode 11 should behave identically to mode 10. `src/machine/am_cia.c:150-157` falls through on `AM_CIA_CRB_INMODE_CNT_TA` and never counts. Probe:

```
P2 INMODE=11 after 8 E: ICR TA=1 TB=0  tb.counter=0001
P2 INMODE=10 after 8 E: ICR TA=1 TB=1  tb.counter=0001
```

*Why this one has teeth.* It is one write to CRB away, it is a documented behaviour modelled wrongly, and the ADR text would have Gate 3 write an acceptance test *asserting* the error. That is the specific failure Gate 2 exists to intercept.

*Resolves it.* Correct Decision 7 and design §3: mode 01 cannot fire (no edges); mode 11 fires exactly as mode 10 *because* CNT idles high. Fix the one branch. If the project prefers to defer mode 11 rather than model it, that is a §24.3 debt with an impact statement, not "cannot fire".

**NF-4 — CONDITION. `am_cpu_t.reset_line` is new CPU state with no stated writer discipline, and the precedent it cites forbids the mechanism it needs.**

*Falsifiable claim.* ADR D6 says the RESET instruction "latches a CPU-visible effect (`am_cpu_t.reset_line`, the `stopped`-flag pattern), which `am_machine_step` … **consumes**". `stopped` is not that pattern.

*Evidence.* `include/aminds/am_cpu.h:19284-19312`, verbatim, on `stopped`:

> "CPU-owned EXECUTION STATE (Manifest Sec 15.6), with **exactly two writers, both inside the CPU module** … **THE MACHINE LOOP NEVER WRITES IT.** am_machine_step READS it … and writes nothing: the CPU module remains the only writer of CPU state."

`stopped` is a *level* set and cleared by the CPU. `reset_line` is an *event* that must be cleared by someone, and the ADR names no one. Three outcomes follow from the three possible readings: machine clears it (§15.6 invariant broken — the invariant `stopped`'s own documentation calls load-bearing); CPU clears it on the next instruction (a different mechanism, unstated); nobody clears it (the CIAs reset on every subsequent step). Nor does the ADR say **where** in `am_machine_step` the consumption sits — clause (5) through (7) all `return`, so the insertion point is a real decision. And `am_cpu_reset` explicitly clears `stopped` (`src/machine/am_cpu.c`, `cpu->stopped = 0;` with its own comment); the analogous obligation for `reset_line` is unstated.

This is the one finding that is architecture rather than transcription, and new CPU state is the very trigger that escalated this Gate.

*Resolves it.* Name the writer(s), the clearing point, the position within `am_machine_step`, and the `am_cpu_init`/`am_cpu_reset` obligations. If the machine is to clear it, say so as a deliberate, argued exception to the invariant `stopped`'s documentation states — do not call it "the `stopped`-flag pattern", because it is not.

**NF-5 — CONDITION. The named existing-test casualties are wrong, and they are wrong by the ADR's own bench posture.**

*Falsifiable claim.* ADR Consequences: "four assertions in `tests/machine/test_memory_map.c` (lines 116, 121, 326-329, 561) assume the placeholder and **invert** — after this release a CIAA PRA read at reset returns $FF". None of the four inverts.

*Evidence.* Lines 116 and 121 sit inside `test_window_decode_one_probe_per_normative_row`, which opens with `am_memory_init(&mem)` (line 80) — a **bench** memory. Lines 326-329 sit inside `test_device_and_unmapped_conventions`, likewise `am_memory_init(&mem)` (line 322). Under Decision 3's own stated bench posture — "with no chipset attached … CIA-window accesses fall back to the DEVICE placeholder exactly as today" — all three still read `$00`. Line 561 does use a composed machine (`m.memory`) but asserts only `AM_OK` and a 2-CCK cost into a scratch variable; it never checks the value.

Line 715's RESET-overlay test is the one genuinely affected assertion, and it is correctly named.

*Second-order point the ADR should raise.* If the bench posture holds, then after this release the map's CIA rows have **two** behaviours depending on attachment, and the existing "one probe per normative row" test covers only the unattached one. That coverage gap belongs in design §7's validation strategy.

*Resolves it.* Correct the casualty list to line 715 plus whatever machine-level assertions the implementing release actually adds, and name the two-behaviour coverage obligation.

**NF-6 — CONDITION. node0141 does not document a pull-up on CNT.**

*Falsifiable claim.* ADR D7: "the CNT pin idles high by its **documented pull-up** (node0141 — open drain **with pull-ups**)". Design §3 and `src/machine/am_cia.c:134-135` repeat it.

*Evidence.* `ahrm/node0141.html`, complete relevant text: "Both CNT and SP outputs are open drain to allow such a common bus." No pull-up is stated for CNT anywhere in Appendix F. Pull-ups *are* documented for the ports (node0131) and for the TOD pin (node013C) — which is precisely what makes the CNT claim look sourced when it is not.

Attempt 1's condition 13 asked for the "floating input does nothing" reasoning to be replaced; it was replaced with a different unsourced claim. The modelled behaviour is unchanged either way.

*Resolves it.* Either state the CNT idle level as an inference from "open drain implies a pulled-up bus" (node0141) — which is honest and adequate — or make it a numbered convention. Do not call it documented.

**NF-7 — CONDITION. CC-5 is being used as a catch-all for documented-but-deferred behaviour, which makes it unfalsifiable and hides §24.3 debt.**

*Falsifiable claim.* CC-5 as written covers "any 8520 behaviour it does not state". It is invoked three times for behaviour the appendix *does* state:

- node0135's DDRB override (NF-1);
- ADR D7: "The internal SDR-output→CNT loop (**node0140**) arrives with SDR shifting, and its absence until then **falls under CC-5's stated rule**" — node0140 states it explicitly ("The clock signal derived from Timer A appears as an output on the CNT pin");
- design §6: SP, FLAG and the CNT modes are "a coherent deferral **under CC-5**" — all three are documented (nodes 013E–0141, node0132, node0146/0148).

*Two structural problems.* First, a source-coverage convention and a deferral-of-documented-behaviour are different kinds: the latter is a §24.3 limitation needing explanation, **impact** and resolution path per item. Second, CC-5 carries no enumeration — "each such absence sits behind this one named rule" with no list is not auditable, and it is weaker than this project's own practice everywhere else (CC-1/2/3, H-M1…H-M8 are all individually named and tracked).

*Resolves it.* Restrict CC-5 to genuine silences and enumerate the ones it currently covers; move documented-but-deferred behaviour to a named deferral list with §24.3's three fields each.

**NF-8 — CONDITION. node0132's PC handshake output is documented, unmodelled, and unnamed.**

*Evidence.* `ahrm/node0132.html`: "Handshaking occurs on data transfers using the PC output pin and the FLAG input pin. **PC will go low on the third cycle after a port B access.**" node014A assigns CIAA PC = `drdy*` (Centronics) and CIAB PC = "not used". Neither the ADR, the design, nor the draft mentions PC anywhere. It is defensible to omit it — nothing reads it, and there is no intra-chip PC→FLAG loop on the A500 (CIAA F = `ack*`, CIAB F = `INDEX*`). But it is documented, so it is a deferral, not a silence, and it belongs on NF-7's list.

*Resolves it.* One line in the deferral list.

**NF-9 — CONDITION. The node0137 / node0139 conflict for a *running* one-shot timer is resolved silently.**

*Falsifiable claim.* Design §4 lists both rules as separate bullets without stating which governs where they overlap. They do overlap: node0139 says "If the timer is **running**, a write to the high byte will load the timer latch but **not** the counter"; node0137 says "In **one-shot** mode, a write to timer-high will transfer the timer latch to the counter and initiate counting regardless of the start bit." A running one-shot timer receiving a TAHI write is covered by both, contradictorily.

*Evidence.* `timer_write_high` (`src/machine/am_cia.c:335-347`) resolves it in node0137's favour. Probe:

```
P3 one-shot running, counter=000C before TAHI write
P3 after TAHI write while RUNNING one-shot: counter=0010
```

The counter is reloaded — node0139's "not the counter" is overridden. That is a defensible resolution (node0137 is the more specific rule) but it is an unstated interpretation with an observable consequence, in a §11.1 authority order where the implementer follows the approved spec.

*Resolves it.* State the precedence explicitly in Decision 5, as the design already does for TOD-alarm writes and for ICR's level reading.

**NF-10 — OBSERVATION. "Not modelled" is not one of §17.6's three classes.**

§17.6 (`Aminds_Development_Manifest_v1.3.md:1985-1999`) offers cycle accuracy, event accuracy, functional accuracy. The register-access-timing row is labelled "Not modelled — a live, disclosed fidelity debt". The disclosure is excellent and better than a mislabel would be; the table just should not present a non-class as a §17.6 classification. "Functional accuracy, with the timing debt classified under §24.3" would be both.

**NF-11 — CONDITION. The Gate 2 inheritance claim mis-states the Gate Model Policy for the implementing releases' Gate 3.**

*Falsifiable claim.* The ADR header and release document §Status say the implementing releases inherit R0405's Gate 2 and that "the implementing releases' own Gates 3-5 follow the policy's **ordinary rules**".

*Evidence.* `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, rule 13, verbatim: "**Escalation: decided once at Gate 0, applied across Gates 2–4.** … Gate 2 (Architecture Review) and **Gate 3 (Acceptance Tests + Implementation) run on Opus**." Rule 10 makes the decision per *release*, at that release's own Gate 0. `CLAUDE.md` restates it: "`gate-new-mechanism-implementation` (Opus) — Gate 3, same trigger, after Gate 2 passes", and the Machine Timing section's own reasoning turns on "the Gate Model Policy already trusts **Opus** with Gate 3 for every other escalated release."

The implementing release introduces `am_cpu_t.reset_line` — new CPU state by the ADR's own words — so its own Gate 0 will make the escalation finding, and rule 13 then assigns its Gate 3 to Opus. "Ordinary rules" reads as Sonnet. Separately, "Gate 2 inheritance" is a construct the policy does not provide for; it may well be the right call, but it is a policy extension and should be recorded as one rather than asserted.

*Resolves it.* State plainly: the implementing releases are singletons (rule 3), their Gate 0 escalation finding is anticipated here, their Gate 3 runs on Opus via `gate-new-mechanism-implementation`, and the Gate 2 inheritance is a deliberate extension of rule 10 recorded for Francesco's approval.

**NF-12 — OBSERVATION. Two small residues, and one ordering note on the successor split.**

- ADR D3 attributes "register select = A11-A8" to node0150. node0150 says only "The address inputs select the internal registers as described by the register map" — RS3–RS0, the chip's own pins. The A11–A8 mapping is node014B's (and F-CC7's, which the design cites correctly). Re-point the citation.
- `tests/machine/test_cia_core.c:255` still reads `"TOD runs from reset (CC-4)"` — a convention revision 2 deleted. Cosmetic, but it is the kind of stale cross-reference R0400 existed to remove.
- The successor order puts interrupt integration before E-synchronized access. That means the interrupt-integration release lands observable IACK/CIA-access timing that is knowingly wrong and then changes, so its own acceptance tests will encode timings the following release invalidates. The ADR's one-source-per-release reasoning is coherent and I would not reverse the order on it, but the consequence is worth one sentence beside the accuracy classification.

*(Also noted, not a finding: `machine_state_equal` compares `am_memory_t` field-by-field with the bus pointer excluded — see `tests/machine/test_machine_timed_bus.c:108-125` and the three near-copies — so the new `chipset` pointer in `am_memory_t` does not break equality. It does need adding to `machine_wiring_is_sound` (line 151-157) in all four files, which the ADR's Consequences do not name. And `am_cia_t` as drafted contains only scalars, so the no-pointer constraint on `am_chipset_t` holds as designed.)*

---

## Conditions for approval

Applied to ADR-0022 and `docs/cia_architecture.md` **before freeze**; conditions 1–3 also **before Gate 3 opens**, because they change asserted behaviour or the ownership of new CPU state.

1. **Settle `am_cpu_t.reset_line`'s writer discipline** (NF-4): who clears it, at which point in `am_machine_step`, and the `am_cpu_init`/`am_cpu_reset` obligations. Stop citing the `stopped` pattern, or state explicitly why this deviates from the invariant `stopped`'s documentation declares.
2. **Correct CRB INMODE=11** (NF-3): with CNT idling high it fires exactly as mode 10. Fix Decision 7, design §3, and `am_cia.c`'s Timer B branch — or reclassify it as a named §24.3 deferral, not as "cannot fire".
3. **Name the timer counter's reset value as a numbered interpretation of node0153** (NF-2), state its observable (immediate first underflow vs. a full 65536-E period), correct `am_cia.h`'s struct comment, and add a test that asserts it. Delete "the one genuine residue".
4. **Cite node0135 and delete the CC-5 invocation for PBON/DDRB** (NF-1) in the design and in `am_cia.c`'s `port_read` comment.
5. **Restrict CC-5 to genuine silences, enumerate them, and open a separate named list of documented-but-deferred behaviour** with §24.3's explanation/impact/resolution per item — SDR shifting, SP, FLAG, node0140's CNT-output loop, node0132's PC pin (NF-7, NF-8).
6. **Correct the existing-test casualty list** to line 715 and whatever the implementing release actually adds, and record the new two-behaviour coverage obligation for the CIA map rows (NF-5).
7. **State the node0137-over-node0139 precedence** for a running one-shot timer (NF-9).
8. **Re-word the CNT idle level as an inference**, not as node0141-documented (NF-6).
9. **Correct the Gate Model Policy statement** for the implementing releases: Gate 3 on Opus per rule 13, and Gate 2 inheritance recorded as a deliberate extension for Francesco's approval (NF-11).
10. **Small precision** (NF-10, NF-12): re-point the A11–A8 citation to node014B/F-CC7; retire the stale `(CC-4)` label in the draft test; add `machine_wiring_is_sound` to the Consequences' list of what the new `am_memory_t` pointer touches; either reclass the third §17.6 row or note that "not modelled" sits outside §17.6's three levels.

---

## Closing question, answered explicitly

**"What is the most likely way revision 2 causes trouble later, and is that acceptable?"**

Not the overlay this time. Decision 6 genuinely closes attempt 1's worst case: after a RESET instruction the CIAs and the overlay agree by construction, and the derivation flows one way. I traced it and I believe it.

The most likely trouble is **`reset_line`**, and it will present as a determinism or reproducibility bug rather than a fidelity one. The ADR introduces new CPU state and does not say who clears it. Whoever implements it at Gate 3 will pick the easy answer — the machine reads the flag and clears it in place — because that is three lines and the alternative requires touching `am_cpu.c`. That silently makes `am_machine_step` a writer of CPU state, breaking the invariant `am_cpu.h` states as the reason `stopped` is safe, and it does so in a file that no structural guard covers (`check_bus_discipline.sh` greps `am_chipset.c` for `am_cpu`, not `am_machine.c`). Nothing will fail. Some releases later, Paula and Agnus acquire their own machine-level effects, someone copies the pattern because it is now precedent, and §15.6's single-owner rule has quietly become advisory. The symptom, when it finally arrives, will be a state-ownership argument nobody can settle because the code already votes both ways.

The second-most-likely trouble is **CC-5**. As written it absorbs three documented behaviours and enumerates none. A convention that can absorb anything stops being falsifiable, and the project's whole disclosure discipline — H-M1…H-M8, CC-1/2/3, every numbered hypothesis in the milestone register — depends on absences being individually named so they can individually discharge. If CC-5 ships as a blanket, the Custom Chipset milestone will accumulate silences that nobody can list, three components before anyone notices.

Both are acceptable **only because they are being caught now**, and both are text edits plus one branch of code. Neither requires any of the seven decisions to move. That asymmetry — cheap today, structural later — is what makes PASS WITH CONDITIONS the right recommendation here, where attempt 1's three findings made FAIL the right one. The work in revision 2 is genuinely good: every quotation I checked was verbatim, the node014B rescue is correct and I re-derived it independently, the routing is acyclic, the arithmetic is exact, and the draft runs. What it still carries is the same completeness habit that failed once already, one level further down.

---

**Files referenced (absolute paths):**

- `/home/francesco/projects/Aminds/docs/adr/0022-cia-8520-pair.md`
- `/home/francesco/projects/Aminds/releases/R0405_CIA_Architecture/docs/cia_architecture.md`
- `/home/francesco/projects/Aminds/releases/R0405_CIA_Architecture/R0405_CIA_Architecture.md`
- `/home/francesco/projects/Aminds/releases/R0405_CIA_Architecture/docs/gate2_review_attempt1.md`
- `/home/francesco/projects/Aminds/releases/R0405_CIA_Architecture/{specs,tests,target,host}/`
- `/home/francesco/projects/Aminds/include/aminds/am_cia.h`, `/home/francesco/projects/Aminds/src/machine/am_cia.c`, `/home/francesco/projects/Aminds/tests/machine/test_cia_core.c`
- `/home/francesco/projects/Aminds/include/aminds/am_cpu.h` (lines 19284-19312, the `stopped` contract), `/home/francesco/projects/Aminds/src/machine/am_cpu.c` (`handle_reset`, line 51427; `am_cpu_reset`'s `stopped = 0`)
- `/home/francesco/projects/Aminds/src/machine/am_memory.c` (`path_word_read` 171-179; window table 56-65; `am_memory_init` 209-217), `/home/francesco/projects/Aminds/include/aminds/am_memory.h`
- `/home/francesco/projects/Aminds/src/machine/am_machine.c`, `/home/francesco/projects/Aminds/src/machine/am_bus.c`, `/home/francesco/projects/Aminds/src/machine/am_chipset.c`, `/home/francesco/projects/Aminds/include/aminds/am_bus.h`, `/home/francesco/projects/Aminds/include/aminds/am_chipset.h`
- `/home/francesco/projects/Aminds/tests/check_bus_discipline.sh`, `/home/francesco/projects/Aminds/tests/machine/test_memory_map.c`, and the four `machine_state_equal` helpers in `tests/machine/test_machine_timed_bus.c`, `test_machine_boundary_poll.c`, `test_timing_master_clock.c`, `test_machine_skeleton.c`
- `/home/francesco/projects/Aminds/docs/adr/0015-timed-bus-path.md`, `/home/francesco/projects/Aminds/docs/adr/0016-historical-address-map.md` (Decision 5, lines 190-217)
- `/home/francesco/projects/Aminds/Aminds_Development_Manifest_v1.3.md` (§15.6 line 1786, §17.6 line 1985, §19.1 line 2101, §24.3 line 2455), `/home/francesco/projects/Aminds/docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` (rules 10-15, lines 107-195)
- `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md`
- Primary sources re-verified: `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/ahrm/node012E…node014E.html` and `.../scratchpad/g2/n014F.html`, `n0150.html`, `n0151.html`, `n0152.html`, `n0153.html`, `n02E1.html`
- This review's probes: `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/probe_cia.c` and `.../scratchpad/g2b_cia`