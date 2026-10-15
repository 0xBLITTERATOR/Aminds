# R0546 - the picture flip at the display's vertical blank, from a free core (R0510-B reopened)

**STATUS: GATE 0 WRITTEN 2026-10-15 (Sonnet 5.5, `claude-sonnet-5-5`), questions to Francesco (Q1-Q10). Runs after R0544 (Cores Acceptance, at Gate 2) and before *Components on Cores*' closure.** The eighth release of the milestone (`COMPONENTS_ON_CORES_MILESTONE_STATE.md`, ledger row R0546), on `main` at `d5be7717`. **Francesco's decision, 2026-10-15, verbatim: "R0510-B: riapri come R0546, prima della chiusura."** It supersedes his R0544 Q7 (a), "parked". **Gate 0 is research only:** no `src/`, `include/`, `tests/`, `tools/`, `CMakeLists.txt`, `reference/`, `docs/adr/`, Manifest or Roadmap change; R0544's files untouched; nothing committed, pushed or tagged; **the board was not touched**. Evidence: `docs/gate0_research.md` (cited "G0 n"), `docs/sources/verify_quotes.sh` (**159 checks**, "ALL QUOTATIONS PRESENT"; git facts pinned to `d5be7717` and `d45232f4`) and `display_sweep.sh` (the datasheet and firmware-wiki sweep, with its output), `docs/q_domande.md` (the questions in plain Italian). Scratch under `/home/francesco/projects/r0546-g0-scratch/` was deleted.

His words after R0543, as received: *"I kernerl F erano visivamente più gluidi e l'audio non era mai calante. Persiste il tearing.."* and *"R0543: tearing uguale a prima, nessun peggioramento."* The tearing is the old R0510-B problem, not a regression.

## Release definition (Manifest section 28.3), for the recommended option

- **Objective.** Take the presentation's flip off the machine's core and issue it from a free core at the display's vertical blank, so that the frame is never switched in the middle of a scan; optionally switch buffers at the field marker so that a presented frame never holds rows of two fields. Remove R0510-B's tearing as Francesco sees it.
- **Expected outcome.** ADR-0084 ratified; a flip worker on core 2 that predicts the vertical blank from the system counter (anchored by the firmware's vsync tag) and owns the property mailbox; a single-writer cell and three (or four) frame buffers; an instrument on the status line; a calibration image and Francesco's calibration sitting (photographs of a swept seam); a product image and his sitting on the three titles; the shipped image flipped to the new option on a pass; R0510-B's dormant code deleted.
- **Affected subsystems.** `src/hal/rpi4/` only (the framebuffer driver, the governor in `main.c`, a new secondary-core worker, the build options); the checks and tests that name them. **Nothing in `src/machine`, `include/` or `reference/`** (a diff check proves it).
- **Excluded.** Presentation's drain and draw on a core (option C; E-PRES-FULL's replacement is stated, not built); Paula's output and the HAL halves; the GIC; any display-hardware register (unsourced, G0 3.2); a fixed-lag smoothing queue; core 2 doing the cache clean; the prefetch measurement; the Roadmap and the Manifest (his).
- **Validation expectations.** Host: the cell and buffer protocol with threads, an exhaustive interleaving check and mutants; the F-rule ELF checker with `--selftest`; the frozen checks; the host diff proving no `src/machine` or `include/` change; the rule script with a second reader. Board: **Bare-Metal Target Validation by Francesco alone** (CLAUDE.md): sitting (a), the calibration (measurement, nothing judged), and sitting (b), the product (judged, with his statement); the session stops and hands off at each.
- **Creation criteria (section 28.3):** a milestone-level decision of his (reopening a parked row); a placement (a process on a core); a ratified reading reopened by annotation (ADR-0072 Q7's C-PRES-PICT, if Q2 is yes; ADR-0079 D3 W1).

## Result of Gate 0 (details and evidence: `docs/gate0_research.md`)

1. **Two different tears, one of which a flip core does not touch** (G0 2.4). T1: the flip lands mid-scan (R0510's diagnosis). T2: the presented frame holds rows of two fields because the drain draws the new field's top rows into the buffer before the flip (C-PRES-MIX; host-measured on *State of the Art*: 1,029 of 12,800 flips, upper half, none on the other two titles; ADR-0072 Q7 kept it as Form H). *Capricorn One* and *Workbench 1.3* have no T2: any tear there is T1 alone. No board record counts either; the release carries a counter (`mix`) so his statement can be attributed. [read, inferred]
2. **Core 0 cannot hit the blanking because of the step, not the poll** (G0 2.3): a step lasts up to 12.7 ms in the shipped image (45,210 cck) and 14.4 ms in R0510-B against an 800 us blanking; the flip blocked core 0 up to 1,846 us once; R0510-B measured 4,678 of 12,527 flips more than 500 us late, the worst 19,996 us. [read, computed]
3. **The vertical blank without the GIC rests on the system counter [read, DDI 0487 D12] and the firmware's vsync tag [hypothesis-grade, measured: blocks about one period]** (G0 3). **Every display-hardware register is unsourced and BLOCKING:** the BCM2711 datasheet names the HVS and the Pixel Valves only as interrupt names (a reproducible sweep, G0 3.2). The tag's phase against the physical vertical sync is an inference: **only a seam you can see settles it** (G0 5.2).
4. **Recommended design:** a flip worker on core 2; a single-writer `pending`/`shown` cell; three (or four) buffers (a deferred flip needs a buffer that is neither on the screen, nor in flight, nor waiting, nor being drawn); core 0 cleans and publishes without waiting; the property mailbox has one owner after the handover; the cut at the marker behind its own switch (G0 4).
5. **Measurable end:** an instrument (flip issue against target, round trip, tag latency, anchor error, drops, repeats, `mix`), a pass rule declared before any capture (F1-F7, numbers by Gate 1 after sitting (a)), a stop rule if the landing's spread exceeds the blanking, and his statement as the deciding layer (G0 5).
6. **Scope:** one release, Gate 3 in two parts, two sittings, ADR-0084, nothing in `src/machine` (G0 6.1). **Escalation decision, once (rule 13): Gates 2-3 on Opus; Gates 0, 1, 4, 5 on Sonnet; Fable only for a named finding** (G0 6.4).
7. **Interactions:** R0544 proceeds, its closure audit waits for this release and this release's sitting (b) is the shipped image's closing reading; **E-PRES-FULL is not fired by the recommended scope**; G-GIC stays trigger-only; R-CORES-STALEDIR gets a third witness (G0 7).
8. **Both protocol families applied** (G0 section 1): the search table, the not-read list, the source weighting; section 8 lists what is unsourced or unverified (eleven items).

## Gates

| Gate | state | model | evidence |
|---|---|---|---|
| **0** - research | **DONE 2026-10-15**; questions to Francesco | Sonnet 5.5 | `docs/gate0_research.md`, `docs/sources/` (`verify_quotes.sh`, `display_sweep.sh`), `docs/q_domande.md` |
| 1 - specification + ADR-0084 draft | not started (waits for the answers) | Sonnet | |
| 2 - review (blind) and ratification | not started; amends ADR-0079 D3 (W1) and, if Q2 is yes, ADR-0072 (C-PRES-PICT, R16-R19) by annotation | **Opus** (rule 13, decided once at Gate 0) | |
| 3 - acceptance tests and implementation | not started: Part A (protocol, worker, instrument, calibration image), sitting (a), Part B (integration, product image), sitting (b) | **Opus** (`gate-new-mechanism-implementation`) | |
| 4 - validation | not started; the board parts are **Francesco's alone** | Sonnet (Fable only for a named finding) | |
| 5 - freeze | not started; the default flip merges at the freeze only on a pass | Sonnet | |

## Questions for Francesco

Each has its explanation and a line to copy in `docs/q_domande.md`. The recommendations are the session's, not decisions.

**Q1 - The mechanism.** (a) a **flip worker on core 2**: the drain, the draw and the clean stay on core 0; core 2 posts the flip at the predicted vertical blank; (b) the **whole presentation** (drain, draw, audio sink) on core 2 (option C: E-PRES-FULL fires and is replaced by a wait of the Denise queue's kind; two releases); (c) leave it parked. **Recommendation: (a).** Reason: it is the mechanism you asked for ("presentation on another core ... flip by polling the counter"); (b) moves the audio sink and 5 % of core 0's line for no tearing benefit (a) plus Q2 does not give; (c) leaves the tearing.

**Q2 - The cut at the field marker (T2).** The picture on 1,029 of *State of the Art*'s 12,800 frames (the upper rows of the new field over the old) is a host artefact you chose to keep on 2026-10-06 (ADR-0072 Q7, Form H). It sits where you see the tearing. (a) switch buffers at the marker, behind its own switch, so a presented frame is one field; (b) keep Form H. **Recommendation: (a).** Reason: it is free once the flip is decoupled, and without it a perfect flip may leave the tearing you see; the counter `mix` tells which one remains. It reopens a convention of yours (C-PRES-PICT), so it is yours to give.

**Q3 - The sources.** (a) the counter and the firmware's vsync tag only (what the project already has and measured); (b) admit now a source for the display hardware's registers (for example the Linux `vc4` driver, hypothesis-grade, pinned, quoted never copied: a ruling of the kind ADR-0073 made). **Recommendation: (a).** Reason: the sourced mechanisms are enough to try, and sitting (a) measures whether they are; (b) can be asked later, with the measurement in hand, and the stop rule returns it to you.

**Q4 - The sequence.** One release: Part A (protocol, worker, instrument, calibration image), then **sitting (a)** (a measurement, fifteen minutes, photographs of a swept seam, nothing judged), then Part B (integration, product image), then **sitting (b)** (the product, judged). Stop rule: if sitting (a) shows no offset can land every flip in the blanking, the release stops and returns to you. Or two releases. **Recommendation: one release, as described.** Reason: the unknowns are numbers (buffers, phase), not a second architecture; a second ADR cycle buys nothing.

**Q5 - The picture's extra delay.** A flip at the vertical blank shows each field on average half a period (10 ms) later than today, at most one (20 ms), against the audio. It is a Platform Output convention (ADR-0052's). Accept? **Recommendation: yes.** Reason: it is the price of a tear-free flip and is far below lip-sync tolerance; the elastic audio's tracking is unchanged.

**Q6 - The calibration sitting and the pass rule.** (i) Can you photograph the screen (a phone, an exposure of at least a frame) in sitting (a), or would you rather describe the seam in words (in the picture: top, middle, bottom, or none)? (ii) Is the pass rule's structure right: the instrument's rule F1-F6, the stop rule, and **your statement as the deciding layer on the named scenes** (*State of the Art* t = 155-190, the dancers' finale, the words at the start; *Capricorn One* and *Workbench 1.3* at the desktop and in motion)? **Recommendation: yes to (ii); photographs if easy, words if not.** Reason: the instrument shows when the flip was asked, only the display shows where it landed.

**Q7 - Who fixes the numbers after sitting (a).** The buffer count (3 or 4), the phase offset and the rule's thresholds are measurements. (a) the session fixes them inside the ADR's stated ranges, annotates ADR-0084, and puts them in sitting (b)'s run sheet before you boot (you can veto there); (b) each comes back to you for a ratification. **Recommendation: (a).** Reason: they are not architecture; (b) adds a round trip per number.

**Q8 - The default.** (a) the shipped image gets the flip core ON at the freeze, merged to `main` only if sitting (b) passes and you say picture and sound were as usual (ADR-0082 D3's rule); (b) a separate flip release afterwards, as R0543 followed R0542. **Recommendation: (a).** Reason: the product sitting boots the shipped configuration, so a pass is already the evidence; a failed sitting leaves it OFF and the branch as evidence.

**Q9 - R0544 and the rest of the register.** (a) R0544 continues; its closure audit waits for this release and for sitting (b) as the shipped image's closing reading; **E-PRES-FULL stays, unfired** (the drain stays on core 0); G-GIC stays trigger-only; R0544's owner is asked to put a scope word on two sentences of its draft ADR-0083 (D3 "R0546 is the release expected to fire it", D4 "Q7 superseded by R0546"). (b) something else. **Recommendation: (a).** Reason: it is what the evidence says and what R0544's draft already expects, except for E-PRES-FULL, which only option C fires.

**Q10 - Scope, ADR, model.** One short ADR-0084 (D1-D11, G0 6.1), Gates 0, 1, 4, 5 on Sonnet, **Gates 2 and 3 on Opus** (rule 13: genuinely new architecture, as R0542), Fable only for a named finding; nothing in `src/machine`, `include/` or `reference/`; the sittings are yours alone. **Recommendation: yes.** Reason: a second secondary-core worker whose rules are the inverse of Denise's, a mailbox changing owner, a lock-free buffer protocol; R0542 escalated for the same kind of finding.

## Next

Francesco answers Q1-Q10; then Gate 1 (the ADR-0084 draft and the specification, on Sonnet), Gate 2 (blind, Opus). R0544 is not blocked by this release; its closure audit is.

## Francesco's answers (2026-10-15)

Verbatim: **"R0546: Q1 a; Q2 a; Q3 a; Q4 una release; Q5 sì; Q6 sì, foto; Q7 a; Q8 a; Q9 sì; Q10 sì, ADR-0084, Opus."** Every answer is the recommendation:
- **Q1 (a):** a flip worker on core 2; core 0 keeps the drain, the draw and the cache clean and publishes the finished buffer; core 2 flips at the predicted vertical blank.
- **Q2 (a):** the buffer switch moves to the field marker (behind its own switch), curing T2 (mixed fields); it reopens his ADR-0072 Q7 convention (C-PRES-PICT) by his decision; a `mix` counter reports any remaining mixed fields.
- **Q3 (a):** sources limited to the system counter and the firmware vsync tag; no display-hardware register (HVS, Pixel Valve) is used; the stop rule returns the release to him if they do not suffice.
- **Q4:** one release in two parts with two sittings: (a) calibration (a seam swept across flip phases; a measurement, nothing judged) and (b) the product sitting (judged by a rule declared before capture, his statement deciding), with the stop rule; sitting (b) also carries R0544's deferred acceptance sittings (ADR-0083, A4 b).
- **Q5 yes:** the picture's extra latency (mean half a field, at most one field) is accepted.
- **Q6 yes, photos:** the success rule as proposed; at the calibration sitting he photographs the seam.
- **Q7 (a):** the numbers fixed by sitting (a) (buffer count, flip phase, thresholds) are set by the session within the bounds ADR-0084 writes, annotated, and put in run sheet (b) before he boots.
- **Q8 (a):** the flip core goes ON in the shipped image at the freeze only if sitting (b) passes and he reports picture and sound as usual (ADR-0082 D3's rule).
- **Q9 yes:** R0544 stands (frozen); E-PRES-FULL does not fire (the drain stays on core 0); G-GIC stays trigger-only.
- **Q10:** ADR-0084; Gates 2-3 on Opus, Gates 0, 1, 4, 5 on Sonnet.

**Next: Gate 1** (Sonnet): the ADR-0084 draft and the specification.

