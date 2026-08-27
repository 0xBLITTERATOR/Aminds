<!-- R0410 Gate 2, first attempt - verdict FAIL (six blockers incl. the sixth completeness erratum, the failed hires DDF anchor, two unthreaded bus entry points, the unmasked pointer, the unlabelled phase anchor with its failed sprite-7 cross-check). Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-28. Archived verbatim; the fifteen conditions are applied as ADR-0026 revision 2. -->

I have everything I need. Here is the review.

---

# ADR-0026 — Gate 2 Architecture Review

## Verdict

**FAIL**

## Summary

The architecture is right and the sources support it, but three of the ADR's own load-bearing claims are false against evidence I executed. The DDF→CCK rule in design §4 does **not** reproduce the hires numeric example it explicitly says it was tested against ($3C/$D4 yields 39 words under the stated rule, not 40). The threaded-storage enumeration in D4 misses two public entry points into `enter_one_cck` — `am_bus_settle` and `am_bus_instruction_boundary` — which would leave the fetch engine silently dark for a large, instruction-dependent share of machine time and contradict ADR-0015 D5(iii)'s normative text. The register sweep was *counted*, not *executed*: `node0092` and `node0085` matched the ADR's own greps and were never read, and `node0085` states the very hardware limits CC-15 declares unstated — the sixth occurrence of the completeness family, and the second in which the corrective's form was published without its substance. Two further defects follow from that gap: without the $18/$D8 clamp a legal register write puts `am_bus.c`'s denial loop into an unbounded spin, and the "infallibility" Consequence is false because `bpl_pt` is never re-masked to 18 bits after `+= 2` or a signed modulo add. Decision 3's cell pattern and parity reading are **exactly** right against the figures — I re-read the ASCII cells and the `+`/`*` column alignment and they confirm the theft model — but the phase anchor is unsourced, and the one falsification test the sources offer (F-BP6's sprite-7 sentence) comes out one sprite wrong under the project's own grid. None of this requires abandoning the design; D1, D2, D4's *mechanism*, D6's shape and D7 all survive.

## Findings

**F-1 — BLOCKING — Design §4's DDF→CCK rule fails the numeric example the design says it was tested against.**

*Claim:* "Each claim in this paragraph is tested against F-BP2's own numeric examples: $38/$D0 lores → 20 units → 20 words per plane per line; $3C/$D4 hires → 40 words." The stated rule is "unit length (8 lores / 4 hires) … DDFSTOP names the LAST unit's start … the window extends through `ddfstop_value` plus the completing unit."

*Evidence (arithmetic executed):*

| case | AHRM | F-BP2's formula | design §4's rule | 8-CCK-block rule |
|---|---|---|---|---|
| lores std $38/$D0 | 20 | 20 | 20 ✓ | 20 ✓ |
| **hires std $3C/$D4** | **40** | **40** | **39 ✗** | **40 ✓** |
| lores hw-limit $18/$D8 | 25 | 25 | 25 ✓ | 25 ✓ |
| hires hw-limit $18/$D8 | 49 | 50 | 49 ✓ | 50 |
| lores scroll $30/$D0 | 21 | 21 | 21 ✓ | 21 ✓ |

`node0072` verbatim: *"DDFSTRT = DDFSTOP - (8 * (word count - 1)) for low resolution; DDFSTRT = DDFSTOP - (4 * (word count - 2)) for high resolution."* The `- 2` is the whole point: hires fetches one unit **past** DDFSTOP, which the design's single unified rule cannot express. The test was not run.

*What resolves it:* adopt the rule both figures actually show. `node012B` labels the "timing cycle" **T…T+7 in Figure 6-11 and Figure 6-12 alike** — eight CCK in *both* modes; hires simply runs `[4,2,3,1]` twice inside it. So: fetch proceeds in **8-CCK blocks anchored at the masked DDFSTRT; the last block is the one whose start ≤ DDFSTOP; lores yields one word per plane per block, hires two.** That reproduces three of the four AHRM anchors exactly, and the fourth (hires at the $D8 hardware limit, 49 not 50) is explained by the AHRM itself — `node0085`: *"the rightmost limit remains ($D8) and only one word is fetched at this limit"* — which is a nameable convention rather than a silent miss.

**F-2 — BLOCKING — D4 enumerates the callers incompletely; two public entry points would leave the fetch engine dark.**

*Claim:* design §6 — "Signatures: `am_bus_cpu_cycle(...)`, `am_bus_elapse(...)`, `enter_one_cck(...)`, `am_chipset_tick(...)`. Callers: memory's accessors …; `am_machine_step`/`elapse` …; tests …".

*Evidence:* `enter_one_cck` is reachable from **four** public entry points, not two. `src/machine/am_bus.c:327` `am_bus_settle` → `settle_debt` → `enter_one_cck`; `src/machine/am_bus.c:453` `am_bus_instruction_boundary` → `am_bus_settle` **and** `am_bus_elapse(bus, documented_cck - granted_cck)` at line 498. Neither is in D4's list. `src/machine/am_machine.c` calls `am_bus_settle` at lines 303, 362, 442, 464 and `am_bus_instruction_boundary` at 168, 322, 477 — i.e. on every step and every reset. Left unthreaded, those sites must pass NULL, and D4's own NULL rule then means *"fetches nothing"* — not a bench posture but a live machine skipping fetches during every instruction's boundary remainder and every end-of-instruction settle. That also contradicts ADR-0015 Decision 5(iii) verbatim: *"charge the boundary remainder … through the same catch-up loop (idle CCKs tick Timing and participants; no arbiter test)."*

*What resolves it:* thread the storage view through `am_bus_settle` and `am_bus_instruction_boundary` as well, and say so in D4 and in Consequences (the API change is four public signatures, not two).

**F-3 — BLOCKING — The sweep was counted, not executed. Two on-point nodes the ADR's own greps returned were never read.**

*Claim (record, first line):* "the register sweep was executed FIRST, and is shown." Counts published: BPLCON0 → 27, DDFSTRT → 13, DDFSTOP → 14, DIWSTRT → 15, DIWSTOP → 14, BPL1MOD → 11, BPL2MOD → 9, BPLEN → 4, etc.

*Evidence:* I re-ran all twelve greps over the 745-node cache. **Every count matches exactly.** But the counts point at nodes the record never opened:

- **`node0092` ("Summary of Playfield Registers")** appears in *eight* of the twelve hit lists and is unread. It carries the DDFSTRT/DDFSTOP bit layout: *"Bits 7-2 - pixel position H8-H3 (bit H3 only respected in Hires Mode.) Bits 1-0 - not used."* This is the **hardware** source for the masking rule design §4 instead attributes to F-BP2's *recommendation* ("It is recommended that data-fetch start values be restricted to…"). A hardware masking rule sourced to a programming recommendation is a §6.4 problem when the hardware statement is in the cache.
- **`node0085` ("Maximum Display Window Size")**, in the DDFSTRT/DDFSTOP hit lists, unread: *"Strictly speaking, the hardware sets a rightmost limit to DDFSTOP of ($D8) and a leftmost limit to DDFSTRT of ($18). This gives a maximum of 25 words fetched in low resolution mode. In high resolution mode the maximum here is 49 words, because the rightmost limit remains ($D8) and only one word is fetched at this limit. … In addition, it should be noted that using a data-fetch start earlier than ($38) will disable some sprites."*
- **`node002C` was cited** (F-BP1) but mined only for one function-column sentence. It contains the same bit table **and** the four standard DDFSTRT values and three standard DDFSTOP values, whose decode I verified: $28 / $30 / $38 / $40 and $C8 / $D0 / $D8 — an independent confirmation that the register value read as an 8-bit number *is* the CCK index, and evidence that **two documented standard DDFSTRT values sit below $38**.
- **`node0072` was quoted** but its two most load-bearing sentences were not: *"When the end-of-line condition is reached (defined by the data-fetch register, DDFSTOP) the modulo is added to the bitplane pointers"* and *"once the data fetch begins, the pointers are continuously incremented … (data is fetched two bytes at a time)"* and *"the pointers always contain an even number."*
- **`node012B` was quoted** (F-BP3) but dropped *"80 cycles for bitplane DMA (**even- or odd-numbered slots according to the display size used**)"* — the parenthetical is D3's parity model, in the source's own words — and *"bitplane DMA takes precedence over sprite DMA"*, which is the rule that resolves the collision D5 banks.
- **`node008A`** (BPLxMOD hit list) unread: *"As always, the modulo is two counts less than the difference between the address of the next word you want to fetch and the address of the last word that was fetched"* — the actual definition of the modulo semantics D2 asserts.

This is the **sixth** occurrence of the completeness family and the second in which the corrective's form (publish the counts first) was delivered without its substance (read what the counts point at). R0409's own corrected posture sentence is on the record: *"a complete cache guarantees nothing about coverage; every register-level claim must be swept for ALL nodes naming its register or bits."*

**F-4 — BLOCKING — CC-15 declares a silence the sources do not have, and the resulting design admits an unbounded loop in the machine's hottest path.**

*Claim:* D5, CC-15 — "a DDF window whose mapped range exits the line or inverts (STOP < START) claims exactly the slots its arithmetic names within the line and nothing more … **the real hardware's behaviour is unstated** and known-pathological."

*Evidence:* `node0085` states the hardware limits explicitly (DDFSTRT ≥ $18, DDFSTOP ≤ $D8). The premise is false. And the consequence is not merely documentary: `src/machine/am_bus.c:234` is

```c
while (!cpu_slot_is_eligible(bus)) {
    status = enter_one_cck(bus);
    ...
    waits++;
}
```

With D3's hires clause ("hires pattern claims all cells"), a DDF window covering the whole line, BPU=4, and a vertical window covering every line — VSTART=$00 with VSTOP=$17F is legal per `node0071`'s Table 3-9, and 383 > 312 PAL lines — **no even slot is ever CPU-eligible and this loop never terminates.** All four values are ordinary CPU or Copper writes. Enforcing the sourced $18/$D8 clamp makes the hang unreachable: the window then always leaves hpos 0…23's twelve even slots free every line.

*What resolves it:* replace CC-15's fabricated silence with `node0085`'s stated limits, model the clamp, and re-scope CC-15 to what genuinely remains unstated (an inverted window after clamping).

**F-5 — BLOCKING — The "infallibility rule" Consequence is false: `bpl_pt` is never re-masked.**

*Claim:* Consequences — "the infallibility rule holds (storage reads on a validated view cannot fail…)".

*Evidence:* design §3 says `bpl_pt[plane-1] += 2;` and "add `bpl1mod` to odd planes' pointers" with no masking step. `include/aminds/am_memory.h` states the sextet's contract: *"DEVICE / UNMAPPED windows: ANY access returns `AM_ERROR_INVALID_ARGUMENT`."* `src/machine/am_memory.c`'s `k_window_table` maps chip as `{0x000000, 0x07FFFF}` and leaves `$080000-$0FFFFF` explicitly UNMAPPED. A pointer at $7FFFE incrementing by 2 lands at $80000 → UNMAPPED → the read fails. Worse, a **negative** `bpl1mod` — which design §7 test 4 explicitly exercises — underflows `uint32_t`, and `resolve_cycle`'s 24-bit mask lands the result in the **ROM** window, which *is* storage-readable: the fetch would silently latch ROM bytes into BPLxDAT with no error at all. Hardware's pointer is an 18-bit counter (`node0024`: *"the 18-bit pointer to the address of bitplane x"*), so masking to bits 18:1 after **every** update is both the faithful model and what makes the Consequence true.

**F-6 — BLOCKING — D3's phase anchor is unsourced, and its only available falsification test disagrees with the source by one sprite.**

*Claim:* D3 — "the fetch unit repeats every 8 CCK (lores) / 4 CCK (hires), **phase-anchored at the mapped DDFSTRT**". Design §8 lists this under "cycle-accurate in machine time", not as an interpretation.

*Evidence:* nothing in `node0072`, `node012B`, `node002C` or `node0092` states the phase. Figure 6-11/6-12's axis is a relative "T … T+7". The anchor is a sound *inference* from F-BP2's word-count relation (which only holds if units are spaced from DDFSTRT), but it is presented as read. That would be a provenance-labelling condition on its own — except that the sources offer exactly one falsifiable cross-check on it, F-BP6, and it fails. Running the anchor against `am_chipset_slot_class`'s grid (sprites = the sixteen odd positions of $18-$37, two words each) with DDFSTRT = $30, lores, BPU = 4:

- claimed odd slots: $31, $33, $35, $37 → **sprite 6 *and* sprite 7**.

`node0089` says: *"the data fetch must start one word sooner (DDFSTRT = $0030). Incidentally, this will disable **sprite 7**."* — one sprite, not two. (`node012B`'s *"one or more of the highest-numbered sprites"* and `node0085`'s *"some sprites"* are compatible with two; `node0089`'s specific sentence is not.) Either the anchor is off, or the per-sprite slot assignment is not the ascending one the header comment implies — and R0395 never decided it, `am_chipset_slot_class` returning only `AM_SLOT_CLASS_SPRITE` for the whole range. D5 *banks* this collision rather than running it, which is precisely what keeps the contradiction invisible.

*What resolves it:* label the anchor as the inference it is, with F-BP2's relation as its stated derivation; run the F-BP6 check explicitly and record its outcome — either as a confirmation (if the anchor or the sprite assignment is adjusted) or as a numbered F-13-class source discrepancy with an owner and a trigger.

**F-7 — CONDITION — The "five/seven equality helper files" count is wrong, and the code already says so.**

Alternatives (A) says "breaks **five** memcmp determinism suites"; Consequences says "the **five/seven** equality-and-wiring helper files". I ran it: **eight** files define `machine_state_equal` and all eight `memcmp` `am_chipset_t` — `test_machine_cia.c`, `test_machine_interrupts.c`, `test_timing_master_clock.c`, `test_machine_timed_bus.c`, `test_machine_boundary_poll.c`, `test_machine_skeleton.c`, `test_esync_access.c`, `test_agnus_skeleton.c`. `src/machine/am_chipset.c:192` already carries the correction *and its history*: *"the **EIGHT** test files' cross-instance memcmp … (R0406 wrote 'four' and its own new suite was the fifth; R0407 corrected it to five in place; R0408's and R0409's own suites are the seventh and eighth …)"*. The ADR regressed a count the code had already fixed one release earlier.

**F-8 — CONDITION — D5's CC-14 convention contradicts design §3's stated rule, and design §7's hires test asserts something false.**

Design §3 step 4: "fetch iff `plane != 0 && plane <= BPU`". With BPU = 111 = 7, every plane 1…6 satisfies `plane <= 7`, so the rule fetches **all six planes** — the opposite of CC-14's "fetches nothing, like BPU=000". CC-14 needs an explicit clause the design does not have.

Separately, design §5 says "any hires cell iff BPU>=1 … hires pattern claims all cells" and §7 test 3 asserts "Hires: **BPU=1..4** claims every cell in the window; the CPU is locked out for the window's whole span". Against Figure 6-12's cells `[4,2,3,1]`: BPU=1 claims cell 3 only; BPU=2 claims cells 1 and 3 — both at **odd** hpos with an even anchor, so hires with two planes steals *nothing* from the CPU. The lockout is F-AG2's sentence about *four* hires bitplanes and holds at BPU=4 only. The acceptance test as specified would fail against the design's own rule.

**F-9 — CONDITION — ADR D2 and design §3 disagree about when the modulo is added, and the source settles it against both readings of "line wrap".**

D2: "at the line's **fetch end** it adds the plane's modulo." Design §3: "At the **line wrap** with `bpl_line_active`: add `bpl1mod`…". `src/machine/am_chipset.c:609` defines the line wrap as post-tick `hpos == 0`. `node0072` and `node0080` both say the modulo is added *"when the end-of-line condition is reached (**defined by the data-fetch register, DDFSTOP**)"*, with Figure 3-10/3-15's caption *"fetch stops (DDFSTOP) … after the last word on the line has been fetched"*. The two points are ~20-50 CCK apart, and the difference is observable the moment the Copper exists — ADR-0026's own Future Implications name the Copper as the next component, and a Copper MOVE to BPLxPT landing between DDFSTOP and hpos 0 would be overwritten by the model and not by the hardware.

**F-10 — CONDITION — The threaded call now *creates* the `Memory → Bus → Chipset → Memory` chain that two headers say is impossible; the §24.2 disclosure is missing.**

`include/aminds/am_bus.h` (structural rules block): *"they are what breaks the Memory -> Bus -> Chipset -> Memory call cycle"*. `include/aminds/am_memory.h`: *"a path that cannot re-enter the bus is what makes Memory -> Bus -> Chipset -> Memory **impossible**."* After R0410 that exact chain is the normal path; what the sextet actually guarantees is that it **terminates**, not that it cannot form. D4 papers over this by adding a qualifier ADR-0015 does not contain — "forbid … cycles **through stored wiring**". The mechanism is legal (see A4), but the redefinition must be declared, and both header sentences amended, exactly as the ADR declares its ADR-0015 D4 and ADR-0016 D1 amendments.

Note also that D4's mechanism is not new architecture at all: ADR-0015 Alternative E3, **adopted as decision text**, already says *"chipset participants, when they exist, receive storage access by parameter and use the storage sextet, which cannot re-enter the bus."* D4 should be framed as discharging that provision, which strengthens it.

**F-11 — CONDITION — 25 new selects are routed through a function whose documented contract is the SET/CLR protocol, unweighed.**

Design §2 routes BPLCON0, twelve pointer halves, two modulos, DDF, DIW and six BPLxDAT through `am_chipset_custom_write`. That function's header states: *"`reg` must be a WRITE select (AM_CHIPSET_CUSTOM_INTENA/INTREQ/DMACON). F-II2 verbatim: bit 15 decides, the written 1-bits are set or cleared."* R0409 added **one** register there and argued it explicitly in ADR-0025's Consequences, including that *"a DMACON write therefore runs the interrupt-level derivation at the switch's tail … a new CALLER … NOT a new derivation point."* ADR-0026 adds twenty-five and weighs nothing — no alternative in its Alternatives section addresses it. §16.3 requires the coupling to be explicit and traceable.

**F-12 — CONDITION — I-6 has no register row to re-anchor, and the LACE deferral's §24.3 impact statement is missing.**

D6: "its **register row** re-anchors from 'the bitplane-DMA release' to the interlace-timing release." I grepped both state files: `CUSTOM_CHIPSET_MILESTONE_STATE.md` §2's live register contains **no I-6 row** (nor I-7), and `CORRECTNESS_CAMPAIGN_STATE.md` has none either. ADR-0025's own header confirms only *"I-8's two residuals, CC-13"* were added at ratification. So D6 must specify a row **addition**, not an edit. Separately, §24.3 requires explanation, **impact** and resolution path; D6 gives the explanation and the path but never states the impact.

**F-13 — CONDITION — The arbiter predicate reverses a recorded performance decision without saying so, and the idle-cost claim is under-scoped.**

D3 exposes `am_chipset_slot_claimed(chipset, timing)` and design §5 has `cpu_slot_is_eligible` consult it. `include/aminds/am_chipset.h:325` states why `AM_SLOT_CPU_ELIGIBLE` is a macro: *"because the bus evaluates it inside its denial loop, the hottest path in the machine; a cross-module call per iteration is a real cost on the bare-metal target."* D3 puts a cross-TU call there. The ADR's cost claim — "the idle machine pays one AND per CCK" — is true of the *tick* and silent about the *denial loop and every ARBITRATED cycle*.

**F-14 — CONDITION — `waits` folds theft and mis-phase into one counter, which is the discrimination H-3 needs.**

`include/aminds/am_bus.h:243`: `uint16_t waits; /* CYCLE: CCK spent denied before the grant */`. Design §5 folds theft denials in. The definition stays literally true, but the milestone state file's plan is *"the bus trace instrument (R0396) — how contention gets observed; point it at H-2/H-3 first"*, and after folding, a trace cannot distinguish "waited because mis-phased" (H-3's subject) from "waited because Agnus stole the slot". R0408 faced the identical question and answered it by adding `e_wait` rather than folding. The record has a `uint16_t reserved` field that is always 0, so the sibling treatment costs nothing in record size.

**F-15 — OBSERVATION — Three F-BP paraphrase/attribution errata, none load-bearing.**

(i) F-BP5 says *"interlace doubles the modulo"*. `node0074` and `node0077` say the non-interlaced modulo is **0** and the interlaced one is **40**; doubling 0 gives 0. The correct statement is that interlace adds one line's byte count. (ii) D4 attributes the sextet's DMA rationale to "ADR-0015 D13"; that text is Decision 3 / Alternative A3 — D13 is the Gate-obligation decision behind `check_bus_discipline.sh`. (iii) The reset-zero choice for BPLCON0 is called "CC-13's regime" when `node0022` sources three of its bits outright: *"LPEN =Light pen enable (**reset on power up**)"*, likewise LACE and ERSY — a convention that could be a fact, and a sentence R0409's own archived Gate 2 report already flagged as available.

**F-16 — OBSERVATION — An AHRM internal inconsistency on the six-plane slot count is unrecorded.**

`node012B` says *"During the display time for a six bitplane display (low resolution, 320 pixels wide), **160 time slots** will be taken by bitplane DMA for each horizontal line"*, while its own allocation list says *"80 cycles for bitplane DMA"* and Figure 6-11's arithmetic gives 6 planes × 20 words = **120**. The model is forced to 120. This is exactly the F-13 discipline's subject and should be named in the record with the reading taken and why.

**F-17 — OBSERVATION — Two things the design gets right and does not say, both of which a Gate 3 implementer could "helpfully" break.**

(i) `src/machine/am_memory.c:156` — *"the storage sextet keeps calling `resolve_cycle` directly and never sees [the overlay] (U10)"*. That is exactly correct for a DMA participant: OVL is a decode property of the processor's address space, and Agnus's fetch must be blind to it. Neither ADR nor design records this, and it is precisely the kind of behaviour §7.2 requires to trace to a written reason. (ii) The re-entrancy question is safe but unargued: `am_memory_storage_read16` is `const` on `am_memory_t`, touches only `initialized` and `chip[]`, and ADR-0015 D2's ordering ("all validation before the first bus cycle"; grant before transfer) means the nested fetch cannot observe a partial accessor. R0406 established the precedent for writing such an argument down — `am_chipset.c`'s *"THE STATUS OF EVERY CALL BELOW IS DISCARDED DELIBERATELY, and the reason is structural rather than convenient"*. Relatedly, design §3's pseudocode `bpl_dat[...] = am_memory_storage_read16(storage, ...)` assigns an `am_status_t` to a `uint16_t`; the real signature takes an out-parameter.

## Area-by-area

**A1 — Source fidelity + the sweep: FAIL.**
Every verbatim quotation I checked is accurate. F-BP1's addresses are all correct ($100/$102/$104, $0E0-$0F6, $108/$10A, $092/$094, $08E/$090, $110-$11A) and its BPLCON0 bit list is complete against `node0022`. F-BP2's quotations from `node0072` are exact, including "4.5 color clocks", both word-count relations and all four standard values. F-BP4's "111 Value not used" is exact. F-BP6 is exact. F-BP7's four DIW quotations are exact. **The figure adjudication is exact and I confirm it independently:** computing cell centres from the box-rule columns (bars at 2,10,…,66 → centres 6,14,22,30,38,46,54,62), Figure 6-11 reads `[-,4,6,2,-,3,5,1]` and Figure 6-12 reads `[4,2,3,1,4,2,3,1]`. The `+`/`*` marks sit at columns 6, 22, 38, 54 — **exactly the even cells 0, 2, 4, 6, and nowhere else** — with `+` on the two blank cells and `*` on the two carrying planes 6 and 5. That is the source's own visual statement that the even cells are the 68000's four and that two of them are stolen, and it corroborates the parity reading on which Decision 3 rests. The ADR's reading survives scrutiny completely; the ADR never cites the marks, which is a missed strengthener rather than an error. What fails is the sweep: the counts reproduce exactly (all twelve), and the nodes they point at were not read — F-3.

**A2 — The slot map (D3): CONDITIONAL, with one failed cross-check.**
The cell pattern and the parity reading are sound (above). The fixed-grid interaction is real and understated: `node002C`'s own DDFSTRT table lists **$28 "Extra wide (max)"** and **$30 "Wide"**, and `node0085` generalises F-BP6 to *"a data-fetch start earlier than ($38) will disable some sprites"* — so sub-$38 windows are documented normal configurations, not the one-off scrolling case D5 banks. Running D3's map at DDFSTRT $28 claims sprites 4, 5, 6 and 7's slots; at $18 (the hardware floor) all eight. The arbiter is unaffected (those are odd slots the CPU never had), but `am_chipset_slot_class` and the fetch engine can now name the same CCK for two owners with nothing in the code recording it — and `node012B`'s *"bitplane DMA takes precedence over sprite DMA"* is the unquoted sentence that resolves it. The phase anchor is unsourced and its one falsification test fails by one sprite (F-6). **The NTSC long line is survived**: `am_timing.h` gives 227/228, the normal window ends at $D8+8 = 224 < 227, and `cell = (hpos − ddf_start) % unit` has no line-length dependence; the only 227-vs-228 asymmetry lives in the pathological windows that F-4's clamp removes.

**A3 — The DDF→CCK mapping (design §4): FAIL.** F-1. The direct interpretation is *correct* and is independently confirmed by `node002C`/`node0092`'s bit layout (bits 7-2 = H8-H3 ⇒ register value = pixel/2 = CCK index; H3 hires-only ⇒ lores mask $F8, hires mask $FC — the numbers design §4 asserts from a recommendation). The masking rule is right; the window-extent rule is wrong, and it is wrong on the standard hires configuration.

**A4 — The threaded storage path (D4): CONDITIONAL — mechanism right, enumeration wrong.**
The mechanism is not merely legal, it is what ADR-0015 Alternative E3 already decided (F-10). It satisfies the structural rules as written: `am_bus.h` gains a third forward declaration and no include, nothing is stored, `am_machine_init` remains the only wiring site, and `check_bus_discipline.sh`'s two greps are genuinely unaffected — check (1) scans `src/machine/am_cpu.c` only, check (2) scans the participant TUs for `am_cpu` and a `struct am_memory *` parameter adds none. Using the UNTIMED sextet is exactly consistent with ADR-0015 Decision 3's stated user list ("DMA participants … their slot is already granted by the arbiter"). **ESYNC nests correctly and desirably:** R0408's settle-before-transfer runs `settle_debt` → `enter_one_cck` → `am_chipset_tick` for the whole 5…9-CCK E wait, so with the argument threaded the fetch engine *does* run during a CPU's CIA wait — which is what hardware does. No re-entrancy hazard exists (F-17), but it is asserted rather than argued. The failures are F-2 (two unenumerated public callers), F-5 (infallibility false without an 18-bit re-mask) and F-10 (undeclared redefinition).

**A5 — Per-slot enables and CC-13/CC-14/CC-15: PARTIAL.**
Per-slot evaluation is the right reading and is honestly justified ("the only reading the per-CCK tick can honestly give"); it is deterministic and CC-13's trigger genuinely fires — the state file's row says *"trigger: **the bitplane-DMA release** — the first where the enables become load-bearing"*. CC-13 is genuinely silent ("verified twice"). CC-14 is genuinely silent — both `node0068` and `node0092` say only "not used" — but its convention contradicts §3's own rule (F-8) and, unlike R0395's H-M8 precedent, states no rejected alternative (clamp-to-6). **CC-15 is not a silence at all** (F-4). Row obligations: adding CC-14/CC-15 at ratification follows the standing rule correctly; the H-2/H-3 updates are asserted without their new text; I-6 has no row (F-12); and the fetch-vs-fixed-grid overlap gets prose banking where CC-14/CC-15 get rows — an inconsistency in the ADR's own discipline.

**A6 — I-6 re-anchoring and the LACE deferral (D6): SHAPE CORRECT, EXECUTION INCOMPLETE.**
Deferring LACE's timing effect because no consumer can observe it is right under §6.5, and **naming a new release as the resolution path is the correct §24.3 shape** — §24.3 requires "possible resolution path", and the milestone file's own H-6 row already uses exactly this form ("a dedicated entry-timing release reusing the ESYNC mechanism"). Recording this release as LACE's carrier is honest. What is wrong: the row being "re-anchored" does not exist (F-12), the §24.3 impact clause is missing, and the state-file updates are named but not specified — for H-2, H-3, I-6, I-7 and the two new conventions, this ADR should state the exact replacement text, as ADR-0025's condition pass established.

**A7 — Manifest compliance.**
- **§7.5** — satisfied structurally: problem, alternatives (five, genuinely weighed), decision, consequences, future implications all present; numbering correct, no collision. **A new ADR is unambiguously required** and this is not a default: R0410 introduces ~18 new chipset state fields and 25 new claimed register addresses (§15.6 state ownership), a new component relationship (Chipset→Memory, §16.3), and a changed public bus API. No prior ADR establishes any of the three.
- **§15.6** — satisfied. Bitplane pointers, modulos, DDF/DIW and the BPLxDAT latches are "custom registers / DMA state / video state", which §15.6 assigns to the chipset outright. The fetch reads memory contents through memory's own API and never owns them.
- **§14.2** — satisfied. The chipset calls `am_memory_storage_read16`, memory's public interface; it does not reach `memory->chip[]`. No layer is bypassed.
- **§14.3** — not touched. No platform detail enters the model.
- **§16.2** — satisfied, with a caveat: the chipset remains independently testable through the NULL-storage bench posture, and D4's parameter is an explicit dependency rather than a hidden one.
- **§16.3** — satisfied by D4's mechanism (every Chipset→Memory edge is visible at its call site — this is the design's strongest property) but violated by F-11's unweighed 25-select routing and by F-2's unenumerated callers, which are hidden couplings by omission.
- **§17.6** — the design has the classification table, but two rows are wrong as stated: "Slot map & theft … phase-anchored at mapped DDFSTRT" is classified as cycle-accurate when the anchor is an unlabelled inference (F-6), and "DDF mapping … tested against F-BP2's own numeric examples" is classified cycle-accurate on a test that fails (F-1).
- **§6.4** — violated at CC-15 (F-4), at the masking rule's provenance (F-3), and at F-15's interlace paraphrase.
- **§6.5** — respected: no incidental refactoring; the signature threading is mechanical and semantics-preserving, and D4(D) correctly declines BPLCON1/2.
- **§7.2** — violated where a stated reason is not the real one: the masking rule's citation, CC-15's premise, the "five/seven" count, and the untold overlay-blindness.
- **§7.3** — the priority order is respected where it is exercised: D4 chooses Architectural Correctness over Development Convenience (threading over a stored pointer), and D2's per-slot enables choose Historical Fidelity over the simpler batch model. F-13 is the one place where a Performance decision the project already made is silently reversed.
- **§24.2** — the ADR-0015 D4 and ADR-0016 D1 amendments are correctly declared; the ADR-0015 D1/D3 structural-rule redefinition and the ADR-0023 D2 contract change are not (F-10, F-11).
- **§24.3** — F-12.
- **§11.1** — the ADR and the design contradict each other on the modulo point (F-9); the ADR wins on authority, but Gate 3 implements from the design.

**A8 — Anything material.**
Determinism holds: all eight helpers `memcmp` `am_chipset_t` and `memory.chip`, the new fields are scalars, and `am_chipset_init`'s whole-struct memset keeps padding zero. But `am_chipset_reset` **may not memset** — `initialized` must survive — so every one of the ~18 new fields needs an explicit zeroing line there, which neither ADR nor design states; one omission is a non-deterministic machine after a RESET instruction, and it would not be caught by the init-time suites. The idle-cost gate's real price is F-13. `waits` absorbs theft correctly but at the cost of the discrimination H-3 exists to test (F-14). One thing the design gets right and deserves credit for: consulting the chipset predicate **only for even slots** is not just an optimisation, it is correct — odd-slot claims can never change a CPU outcome because the parity rule already denies them — and it keeps the hot path's added work to the dmacon mask test in the common case.

## Conditions for approval

These are what must change before Gate 2 can be re-attempted. Per the standing meta-corrective, each is satisfied only when its execution is *shown* in the artifact, not when it is described.

1. **Re-derive the DDF window rule** so that it reproduces all of F-BP2's and `node0085`'s numeric anchors, with the arithmetic table printed in the design. The 8-CCK-block reading (both figures' own "timing cycle") is the recommended form; if a different rule is chosen, show it against all five cases.
2. **Execute the sweep, don't publish its counts.** Read and quote `node0092`, `node0085`, `node0081`, `node008A`, `node008C`, `node0077`, and re-mine `node002C`, `node0072` and `node012B` for the clauses listed in F-3. Record the sixth completeness erratum explicitly, as R0409 recorded the fourth and fifth.
3. **Replace CC-15** with `node0085`'s stated hardware limits (DDFSTRT ≥ $18, DDFSTOP ≤ $D8), model the clamp, and re-scope CC-15 to what genuinely remains unstated. State in the design that the clamp is what bounds `am_bus.c`'s denial loop, and add an acceptance test that a pathological DDF write cannot deny the CPU for a whole line.
4. **Thread the storage view through `am_bus_settle` and `am_bus_instruction_boundary`** as well, enumerate all four public entry points plus the seven `am_machine.c` call sites in D4 and Consequences, and state the ADR-0015 D5(iii) obligation the threading discharges.
5. **Mask `bpl_pt` to bits 18:1 after every increment and every modulo add**, state it in D1/D2 and in design §3, and only then restate the infallibility Consequence. Add the negative-modulo wrap to the acceptance suite.
6. **Label the phase anchor as an inference** with F-BP2's word-count relation as its derivation, and **run the F-BP6 cross-check** (DDFSTRT $30, lores, BPU 4 → which sprite slots) recording its outcome: either an adjustment that yields "sprite 7 only", or a numbered source-discrepancy residual with owner and trigger. Cite Figure 6-11's `+`/`*` marks as the in-source corroboration of the even-cell parity reading.
7. **Correct the helper-file count to eight**, citing `src/machine/am_chipset.c:192`, which already carries the correction and its drift history.
8. **Reconcile the modulo point** — ADR D2 versus design §3 — on `node0072`/`node0080`'s "end-of-line condition … defined by DDFSTOP", and state the consequence for the Copper release.
9. **Fix CC-14's clause and design §7 test 3**: BPU=111 needs an explicit gate ahead of `plane <= BPU`, and the hires lockout claim holds at BPU=4 only. State the rejected clamp-to-6 alternative for CC-14, per H-M8's precedent.
10. **Declare the §24.2 redefinitions**: amend `am_bus.h`'s and `am_memory.h`'s "makes the cycle impossible" sentences to "makes it terminate", add ADR-0015 D1/D3's structural-rule text and ADR-0023 D2's `am_chipset_custom_write` contract to the Amends block, and weigh the 25-select routing as an alternative (Agnus entry point versus shared switch), as R0409 weighed its one.
11. **Specify the state-file rows verbatim**: the new H-2/H-3 text, an I-6 row *addition* (not a re-anchor) with its §24.3 impact clause, an I-7 disposition, CC-14 and CC-15 rows with owner and trigger, and a row for the fetch-vs-fixed-grid overlap that D5 currently banks in prose.
12. **Settle the arbiter predicate's form** — inline/macro in the header like `AM_SLOT_CPU_ELIGIBLE`, or a stated argument for why a cross-TU call in the denial loop is acceptable here when `am_chipset.h:325` says it is not — and re-scope the idle-cost claim to cover the denial loop and every ARBITRATED cycle, not only the per-CCK tick.
13. **Decide `waits` explicitly**: adopt R0408's sibling treatment (the always-zero `reserved` field is available at no size cost) or state why folding is right and how H-3 stays measurable through the trace.
14. **Add the `am_chipset_reset` obligation** for every new scalar, and the two unstated-but-correct facts of F-17: the fetch's overlay-blindness and its reason, and the re-entrancy argument, written in the R0406 "structural rather than convenient" style.
15. Correct F-15's three errata; record F-16's `node012B` inconsistency under the F-13 discipline with the reading taken.

## Closing question, answered explicitly

**"If this is implemented as decided, what is the most likely way it causes trouble later, and is that acceptable?"**

The most likely way is the **phase anchor**, and it is not acceptable as it stands. Everything else on this list is a defect with a known repair: the DDF arithmetic is a rule substitution, the threading is two more signatures, the mask is one line, the counts are greps. The anchor is different in kind, because it is the one decision here that is not derived from anything and cannot be checked by any test this release can write — the release has no Denise, so a wrong anchor produces a *self-consistent* machine whose pointers advance at the right rate, whose modulos add correctly, and whose CPU wait patterns look entirely plausible. Every acceptance test in design §7 would pass with the anchor off by four CCK. It would be frozen as cycle-accurate, and then the Copper release would build its `WAIT` comparisons on top of it, the sprite release would inherit the collision the anchor determines, and Denise would place pixels against it. The project's stated goal — passing Visual68000-derived cycle-exact bus traces — is precisely where a four-CCK phase error surfaces, years and several components downstream, in a form that looks like a bus bug rather than a 2026 reading of Figure 6-11.

What makes this urgent rather than merely uncomfortable is that the sources *do* offer one check, and it currently fails by one sprite. `node0089`'s "this will disable sprite 7" is a falsifiable prediction about the anchor, the cell pattern and the sprite grid together, and D5 banks it instead of running it. Banking a check is reasonable when it costs something to run; this one costs an afternoon of arithmetic and it is the only evidence available. A design that declines its own single falsification test, and then classifies the untested claim as cycle-accurate, is the exact posture that produced this project's last two Gate 2 failures.

The second-most-likely trouble is quieter and worth naming: **the unthreaded `am_bus_instruction_boundary`**. It would not crash, would not fail a test, and would not look wrong — it would simply make bitplane DMA fetch slightly less often than the hardware does, by an amount that varies with which instructions the guest happens to execute. That is a fidelity error correlated with program content, which is the hardest kind to ever find again. It is acceptable only because it is trivially fixable now, before any test's expected values are written against it.

---

*Presented as a recommendation for Francesco's approval, not as a completed gate-pass. Final authority over architecture and release approval rests with him (Manifest, Human and AI Collaboration; Roadmap §3).*

**Files read for this review (absolute paths):**
`/home/francesco/projects/Aminds/docs/adr/0026-bitplane-dma.md`, `/home/francesco/projects/Aminds/releases/R0410_Bitplane_DMA/docs/bitplane_dma_design.md`, `/home/francesco/projects/Aminds/releases/R0410_Bitplane_DMA/docs/research_bitplane_dma_ground_truth.md`, `/home/francesco/projects/Aminds/releases/R0410_Bitplane_DMA/R0410_Bitplane_DMA.md`, `/home/francesco/projects/Aminds/docs/adr/0015-timed-bus-path.md`, `/home/francesco/projects/Aminds/docs/adr/0022-cia-8520-pair.md`, `/home/francesco/projects/Aminds/docs/adr/0025-agnus-skeleton.md`, `/home/francesco/projects/Aminds/src/machine/am_bus.c`, `/home/francesco/projects/Aminds/include/aminds/am_bus.h`, `/home/francesco/projects/Aminds/src/machine/am_chipset.c`, `/home/francesco/projects/Aminds/include/aminds/am_chipset.h`, `/home/francesco/projects/Aminds/src/machine/am_memory.c`, `/home/francesco/projects/Aminds/include/aminds/am_memory.h`, `/home/francesco/projects/Aminds/src/machine/am_machine.c`, `/home/francesco/projects/Aminds/include/aminds/am_timing.h`, `/home/francesco/projects/Aminds/tests/check_bus_discipline.sh`, `/home/francesco/projects/Aminds/releases/R0395_Fixed_DMA_Slot_Grid/specs/fixed_slot_grid_semantics.md`, `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md`, `/home/francesco/projects/Aminds/Aminds_Development_Manifest_v1.3.md`, and the AHRM cache at `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/ahrm_full/` (nodes 0021, 0022, 0023, 0024, 002C, 002E, 0068, 0070, 0071, 0072, 0073, 0074, 0075, 0077, 0080, 0081, 0085, 0089, 008A, 008C, 0092, 00B1, 012B, 0170, 02CC, 02CD, 005C, 0053).