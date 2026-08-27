<!-- R0409 Gate 2, first attempt - verdict FAIL. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-28. Archived verbatim; the ten conditions are applied as ADR-0025 revision 2 (LOF reversed to 0 on the sources; six unread nodes read as F-AG10-15; the third completeness-family erratum recorded as reading-selection). -->

I have completed my verification. Here is the review.

---

# ADR-0025 — Gate 2 Architecture Review

*Model in force: Opus (claude-opus-5), effort Max. The Machine Timing design-phase override (`CLAUDE.md`) is CLOSED and does not apply; this Gate runs on its ordinary frontmatter default per `CONCURRENT_RELEASE_PROTOCOL.md` rules 11–13. No fallback was observed. Gate 0's escalation finding (new chipset state + a new memory attach) is accepted, not re-litigated.*

## Verdict

**FAIL**

## Summary

The architecture ADR-0025 proposes is sound: the beam registers reading the master clock through an explicit const attach rather than duplicating state is the right answer to §15.6, the DMACON semantics are correctly transcribed from Table 7-6, the VERTB wiring reuses R0407's latch/gate model correctly, and Decision 6's structural claim — that the fixed channels occupy odd slots the parity rule already denies the CPU — is **TRUE against R0395's grid constants**, which I verified line by line. What fails is the ground truth beneath two decisions. The research record's posture is that a complete 745-node cache makes omission impossible; the remaining failure mode was reading selection, and it occurred: **six on-topic nodes were never read** (node004C, node004D, node015E, node018A, node0048, node0022), one of which (node018A) states the opposite of a decided bit layout and another of which (node004D) inverts I-6's stated justification. This is the **third consecutive occurrence** of the completeness-claim failure mode (R0404, R0407 erratum, now R0409). Separately, the release the milestone state file names as **H-1's discharge trigger** neither discharges nor re-defers it, while proposing an acceptance test that would silently pin H-1's convention as checked data. Three checkable statements in the ADR's own Consequences are false against the repository ("none is known", "the five equality helpers", and, for the beam, the reachability of the `hpos = 227` case through the bus). None of this requires redesign — D1, D2's composition, D3, D4, D5 and D6 all survive — but Gate 2 cannot pass an ADR whose stated reasons are inventions in the two places it labelled as interpretations.

## Findings

**F-1 — BLOCKING — The record's completeness posture is fetch-completeness, not reading-completeness, and six on-topic nodes went unread.**

*Claim:* `research_agnus_ground_truth.md` asserts "Nothing below can be missing for format, link-graph, or adjacency reasons," and ADR-0025 inherits it ("the three standing correctives structurally satisfied for this source"). Every node below is in the cache, bears directly on the beam counters, DMACON or the arbiter, and appears nowhere in F-AG1…F-AG9.

*Verified evidence* (all read from the HTML at `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/ahrm_full/`):

- **node018A** (`8 / / Reading A Light Pen / Reading the Light Pen Registers`) — the beam registers' *second* bit-level documentation:
  > `VPOSR:     Bit 15       Long frame/short frame.  0=short frame`
  > `           Bits 14-1    Chip ID code.  Do not depend on value!`
  > `           Bit 0        V8 (most significant bit of vertical position)`

  It also independently confirms the ADR's composition — "compare it with the hex value of `$10500` (V = 261)" decomposes exactly to VPOSR=$0001 (V8=1), VHPOSR=$0500 (V7-V0=$05), 256+5=261 — and gives a third source for the H unit ("Horizontal 2 low resolution pixels in either high or low resolution").
- **node004C** (`2 / The WAIT Instruction / Horizontal Beam Position`) — "The horizontal beam position has a value of $0 to $E2." and "All lines are not the same length in NTSC. Every other line is a long line (228 color clocks, 0-$E3), with the others being 227 color clocks long. **In PAL, they are all 227 long.**" This is the node that answers the record's own open question 3 and settles the `hpos = 227` reachability question.
- **node004D** (`2 / The WAIT Instruction / Vertical Beam Position`) — "there are also long and short fields (**interlace only**). In NTSC, the fields are 262, then 263 lines and in PAL, **312, then 313 lines**."
- **node015E** (`7 System Control Hardware / Beam Position Detection`) — named in the review brief and cited nowhere: "when you are using a light pen, this same address is used to read the light pen position rather than the beam position."
- **node0048** (`2 Coprocessor Hardware / About the Copper`) — the F-13 outlier, verbatim: "The Copper … requests the bus only during **odd**-numbered memory cycles. This prevents collision with audio, disk, refresh, sprites, and most low resolution display DMA access, all of which use only the **even**-numbered memory cycles."
- **node0022** (BPLCON0) — "LACE =Interlace enable (**reset on power up**)"; "LPEN =Light pen enable (reset on power up)". This is the node that would have *sourced* I-6's constancy.

Conversely, **node012B's own Figure 6-10 ASCII** — "odd cycle, assigned to / other devices | even cycle, available to / the 68000" — is a fourth statement supporting Decision 6 and sits inside a node the record already quotes twice, unquoted.

*What resolves it:* re-open Gate 0 for a bounded reading pass over these six nodes, add them as F-AG10…, and record the erratum in `R0409_Agnus_Beam_And_Arbiter.md` and `CUSTOM_CHIPSET_MILESTONE_STATE.md` the way R0407's was (§30.9 precedent), naming this as the third occurrence and the first where the cause was reading rather than fetching. The record's exclusion list ("audio/disk DMA content (ch.5/8)") is what swallowed node018A: the beam registers' bit table lives in chapter 8 because of the light pen. A chapter-level exclusion cannot be applied to a register-level claim.

---

**F-2 — BLOCKING — I-6's stated justification is fabricated, and the value it produces is probably inverted.**

*Claim:* ADR-0025 D2 reads "the reference configuration's timing is non-interlaced (312 lines fixed, R0325), **whose steady state is the long frame**" ⇒ LOF reads constant 1.

*Verified evidence:* nothing in the cache says a 312-line PAL field is the long frame. node004D says the opposite ordering — "in PAL, 312, then 313 lines", the base count being 262/312 ("There are actually 262 NTSC (312 PAL) possible vertical positions") — so 312 is the *first*, short field and 313 the long one. node018A gives the only polarity statement in the cache: "Bit 15 Long frame/short frame. **0=short frame**." Under those two together, a model whose PAL frame is exactly `AM_TIMING_LINES_PER_FRAME_PAL = 312` should read **LOF = 0**, not 1. The inference "312 fixed ⇒ long frame" is an invention (§6.4).

Note what *is* sourceable and was missed: node0022's "LACE = Interlace enable (reset on power up)" together with node0045's "LOF=Long frame (auto toggle control bit in BPLCON0)" gives a clean, primary-source argument for LOF being **constant** in this model — which is the half of I-6 that matters architecturally. Only the value is unsourced.

*What resolves it:* re-derive I-6 against node018A and node004D. Either adopt LOF = 0 with node018A's polarity as its reason, or keep 1 and state explicitly that it contradicts the cache's only polarity statement and why (e.g. observed OS behaviour) — which, absent evidence, §6.4 does not permit. Source the constancy from node0022 + node0045. Keep the discharge trigger (BPLCON0/LACE at the playfield releases).

---

**F-3 — BLOCKING — H-1 is open, this release is its named trigger, and the design would pin it as checked data.**

*Claim:* `CUSTOM_CHIPSET_MILESTONE_STATE.md` line 167: `| **H-1** (NTSC long-line phase) | open | Agnus beam counter work |`. `src/machine/am_timing.c`'s own comment carries H-1's verification trigger in force:

> "VERIFICATION TRIGGER: the Custom Chipset milestone's Agnus/beam-counter work, or any primary-source statement of the phase, must confirm or correct this before anything depends on it".

*Verified evidence:* ADR-0025 does not mention H-1. `agnus_skeleton_design.md` §5 test 1 proposes asserting "`hpos = 227` on a long line" — a value reachable only when `current_line_length()` returns 228, i.e. only on NTSC with **odd vpos**, which *is* H-1's convention. VHPOSR is precisely the register that makes the phase externally observable for the first time, so "anything depends on it" becomes true at this release. node004C, unread, is the primary-source statement the trigger asks for on the *lengths* (it still does not state the phase — so H-1 likely survives, but that has to be a recorded finding, not a silence).

*What resolves it:* ADR-0025 must dispose of H-1 explicitly — discharge it if node004C plus a further reading settles the phase, or re-defer it with a named trigger and forbid the acceptance suite from asserting the phase as fact. Update the state file's H-1 row either way.

---

**F-4 — CONDITION — VPOSR bits 14-1: the cache disagrees with itself and the ADR quotes only one side.**

*Claim:* D2 says "bits 14-1 read 0 (unused — the R0407 precedent)". F-AG7 sources this to node015F Table 7-5's "Bits 14-1 Unused".

*Verified evidence:* node018A says those same bits are "**Chip ID code. Do not depend on value!**". Two primary statements, in conflict — structurally identical to F-13, which R0395 handled correctly by recording the outlier and the resolution. Reading 0 is very likely right for OCS Agnus and is the deterministic choice, but "unused ⇒ 0" is not what the sources jointly say.

*What resolves it:* relabel as a numbered interpretation over a **source conflict** (not a silence), quote both nodes, state the observable (a guest reading $DFF004 sees $0000/$8000 in bits 15-1), note that node018A itself forbids software from depending on the value, and assign the discharge trigger (ECS/Agnus-ID documentation or hardware evidence).

---

**F-5 — CONDITION — The `hpos = 227` acceptance case is unreachable through the machine, and PAL has no long lines at all.**

*Claim:* D2: "The long line's `hpos = 227` encodes without special-casing… Pinned by test on both line lengths." Design §5.1: "including `hpos = 227` on a long line".

*Verified evidence, two independent bounds:*
1. `/home/francesco/projects/Aminds/src/machine/am_timing.c` — `current_line_length()` returns `AM_TIMING_LINE_CCK_LONG` **only** when `standard == AM_TIMING_STANDARD_NTSC && (vpos & 1) != 0`. The reference machine is PAL (`am_machine.h`: "THE REFERENCE MACHINE. PAL, confirmed by Francesco on 2026-08-22"), so under `am_machine_init` `hpos` never exceeds 226. The test requires `am_machine_init_with_profile(&m, &am_machine_profile_a500_ntsc)`.
2. `/home/francesco/projects/Aminds/src/machine/am_bus.c:78` — `cpu_slot_is_eligible()` is `AM_SLOT_CPU_ELIGIBLE(bus->timing->hpos)`, i.e. even, and the `$DFF000` row is `AM_BUS_ACCESS_ARBITRATED` (`am_memory.c:98`). For an ARBITRATED cycle the transfer happens **at the granted CCK**. Therefore **every CPU-visible VHPOSR read in this machine lands on an even `hpos`**, and 227 (odd) can never be observed through `bus_read16`. The case is reachable only by calling `am_chipset_beam_read` directly.

*What resolves it:* say which path the test uses and on which profile; and — this is the more valuable half — **pin the emergent property the ADR missed**: the low bit of VHPOSR's H field is always 0 as the 68000 sees it, because the 68000 only ever gets even cycles. That is historically correct, falls straight out of F-AG3, and is the single most interesting new observable this release creates. `am_timing.h`'s bound (`AM_TIMING_LINE_CCK_LONG = 228`) confirms no aliasing at `hpos & $FF`: 227 < 256, so the composition is lossless. **A3's arithmetic is otherwise correct.**

---

**F-6 — CONDITION — H-M7 is not mentioned, and ADR-0023 D7's rider is now breached.**

*Claim:* The state file, line 178: `| **H-M7** (custom-reg ARBITRATED…) | open — promoted at R0407 … | Agnus work exercises the 3-CCK pin |`. ADR-0023 D7's rider is "interrupt suites assert ordering, never CCK totals resting on it."

*Verified evidence:* `tests/machine/test_memory_map.c:634` already pins the 3-CCK ARBITRATED cost through `$DFF002` — the exact address R0409 claims. Worse, VHPOSR is the first register in the project whose **value is a function of when the cycle is granted**: every beam assertion rests on the arbitration timing H-M7 hypothesises. The rider's premise ("no test depends on it") stops being true at this release, and ADR-0025 is silent.

*What resolves it:* a Decision or Consequence naming H-M7, stating that R0409 converts it from an inference with one timing observable into the substrate of every beam value, and restating the rider in the form the beam suite can honour.

---

**F-7 — CONDITION — Three checkable statements in the Consequences are false against the repository.**

*Verified evidence:*
- *"any existing test probing those addresses for $0000 is a casualty (Gate 3 sweeps; **none is known**)"* — four sites exist: `tests/machine/test_machine_interrupts.c:79,457` (`REG_UNCLAIMED_R 0x00DFF002`, asserting "an UNCLAIMED window address ($DFF002, DMACONR) still reads the placeholder $0000 - four registers were claimed, not the window (H-M2)"), and `tests/machine/test_memory_map.c:155,333,634`. All four survive *numerically* (dmacon resets to 0; `$096` is write-only so reads fall to the placeholder; the map probes use bench memories or an unwritten DMACON) — but three of them carry assertion text and comments that become **false** the moment $002/$096 are claimed. Under the R0400 documentary-consistency precedent that is a casualty. "None is known" is luck presented as a sweep.
- *"the five equality helpers"* / *"`machine_wiring_is_sound` learns the new attach in all five"* — there are **seven**: `test_machine_cia.c`, `test_timing_master_clock.c`, `test_machine_interrupts.c`, `test_machine_timed_bus.c`, `test_machine_boundary_poll.c`, `test_machine_skeleton.c`, `test_esync_access.c`. Four of them still carry a stale R0406 comment saying "all **four** helpers", so the count has drifted before. An ADR that quotes this number will produce an incomplete Gate 3 sweep; it should say "every file that defines `machine_wiring_is_sound`" and let Gate 3 derive it. (The claim that `machine_state_equal` is unaffected **is** correct — I verified it compares `memory.initialized/overlay/chip/rom/slow` only, no pointers.)
- Design §5.6's *"casualty sweep … (none known — verify)"* inherits the same error.

---

**F-8 — CONDITION — DMACON's reset value is an unsourced convenience justification.**

*Claim:* `agnus_skeleton_design.md` §2: "Reset: `dmacon = 0` (all disabled — **the safe power-on posture**…)".

*Verified evidence:* I searched every node mentioning DMACON for a reset or power-on statement; the cache is silent (node0171 licenses *that* the chipset resets — "The 68000 RESET instruction works much like external reset or power on" — but states no value; node0056 only says software must initialise the Copper at reset). "Safe posture" is Development Convenience, which §7.3 ranks last and §7.2 calls a defect when it stands in for a reason. ADR-0025 does not mention the reset clause at all.

*What resolves it:* move the reset clause into the ADR, cite node0171 for the *fact* of the reset (R0407's own argument), and number the *value* as a convention over a genuine silence with a discharge trigger — the same shape CC-7 and CC-8 already have.

---

**F-9 — CONDITION — D6's "checked data" overstates R0395's own record.**

*Claim:* "R0395's class grid remains **checked data**."

*Verified evidence:* `src/machine/am_chipset.c:37-60` and `releases/R0395_Fixed_DMA_Slot_Grid/specs/fixed_slot_grid_semantics.md` S-4/S-5 record that (a) Figure 6-9's resolution does not show every index (H-5, answered by arithmetic for refresh/audio/sprite), (b) the **disk** region is `CONVENTION H-M8` — three of four odd positions, "$09/$0B/$0D, leaving $0F free … NOT claimed as read from the figure", still open in the state file, and (c) F-13's parity conflict was resolved 2-to-1, with node0048 recorded as the outlier. D6 mentions none of these while asserting confirmation.

*What resolves it:* D6 should say what is checked (refresh/audio/sprite by count-plus-parity), what is convention (H-M8's disk), and that the confirmation is against ch. 6 with ch. 2 (node0048) still dissenting — which matters *now*, because the Copper is the next component and node0048 is the Copper's own chapter.

---

## Area-by-area

**A1 — Source fidelity: FAIL on selection, PASS on transcription.**

Every F-AG quotation I could locate is verbatim or honestly elided. Verified: F-AG1/F-AG2/F-AG3 against node012B (exact, modulo the source's double spacing); F-AG5's Table 7-6 against node0170 and node002F (bit-for-bit, including "master DMA enable bit. It enables the DMA for all of the channels at bits 8-0"); F-AG5's "Bits written with a zero are unchanged" is genuinely verbatim — from **node002F**, not node0170; F-AG5's node0166 claim is exact ("The interrupt registers, as well as the DMA control register, use a special way…"); F-AG6 against node0170 and node012B (both halves present); F-AG7 against node015F Table 7-5 and nodes 0044/0045 (LOF, bits 14-1, V8, V7-V0, H8-H1, "1/160th of the screen width", "counter synchronization with chip test patterns", the long-word note — all exact); F-AG8 against node0169 (exact); F-AG9 against node0042 (exact).

Three transcription slips, all OBSERVATION-level: (i) **F-AG4 misattributes** the blitter partial-priority rule to "node012E-area, ch.6" — node012E is Appendix F (the 8520 CIAs); the rule is in **node012B**, the node F-AG4 already cites, and reads "If the 68000 is unsatisfied for three consecutive memory cycles, the blitter will release the bus for one cycle" (the record's "yields every fourth consecutive…" is a paraphrase inside a verbatim-posture record). (ii) DMACONR's chip column is **"A   P"**, not "A D P" — Denise does not read it; the record's parenthetical "(all three custom chips consume it)" is wrong for DMACONR. (iii) The "counter synchronization with chip test patterns" note attaches to **VHPOSW only** in Table 7-5; the record and D4 apply it to both.

The reading-selection question is answered in **F-1**: six on-topic nodes unread, one contradicting a decided layout. The posture "the complete cache means nothing can be missing" is true of fetching and false of reading, and the record does not distinguish them.

**A2 — D6's arbiter claim: TRUE against the grid constants, TRUE against ch. 6 twice, FALSE against ch. 2, and overstated as "checked data".**

Against the grid's *data*, not its prose: `am_chipset_slot_class` (`src/machine/am_chipset.c:62-90`) opens with `if ((cck & 1u) == 0u) { *out_class = AM_SLOT_CLASS_FREE; return AM_OK; }` — **no even position is ever claimed by any fixed class**, and refresh = $01/$03/$05/$07, disk = $09/$0B/$0D, audio = $11/$13/$15/$17, sprite = the sixteen odd positions in $19–$37 (4+3+4+16 = 27, matching Roadmap v1.4's "27 fixed slots per line, none of them CPU-eligible"). `AM_SLOT_CPU_ELIGIBLE(cck)` is `(cck & 1) == 0`. The two predicates are exactly complementary. **"Odd slots were never the CPU's" is what the grid says.** I found no even-position fixed slot.

Against the AHRM: node012B's prose ("The 68000 uses only the even-numbered memory access cycles") **and** Figure 6-10's own ASCII labels ("odd cycle, assigned to other devices | even cycle, available to the 68000") both agree — the second is a corroboration the record could have banked and did not. node0048 (ch. 2) states the reverse labelling verbatim and is unmentioned. The forward claim — bitplane DMA steals even slots above four planes — is sourced in the same node ("if there are more than four bitplanes, bitplane DMA will begin to steal cycles from the 68000"; Figure 6-11's six-plane block uses both parities). D6's *substance* is right and its confirmation is stronger than the record shows; its **framing** ("checked data", no H-M8, no F-13) is what needs repair (F-9). I also confirmed D6's premise that the grid has no production consumer: `am_chipset_slot_class` is called only from `tests/machine/test_chipset_slot_grid.c`.

**A3 — The beam composition: arithmetically CORRECT; the surrounding claims are not.**

`VHPOSR = ((vpos & $FF) << 8) | (hpos & $FF)` and `VPOSR = LOF<<15 | ((vpos >> 8) & 1)` are right, and independently confirmed by node018A's own worked example ($10500 ⇒ V=261 ⇒ V8=1, V7-V0=$05). No aliasing is possible: `AM_TIMING_LINE_CCK_LONG = 228` bounds `hpos ≤ 227 < 256`, and `am_timing_tick` restores `hpos < current_line_length()` on every tick with the length taken from the line being *left* (verified — the carry order is correct). V8 covers vpos 256–311 (PAL) / 256–261 (NTSC); the AHRM's 313 is unreachable in a 312-line model, which is fine but worth one line.

The "1/160th of screen width = 280 ns = one CCK" claim is **correct and triple-sourced** — node0044's "RESOLUTION = 1/160 of screen width (280 ns)", node012B's "A memory cycle is approximately 280 ns in duration", and (unread) node018A's "Horizontal 2 low resolution pixels in either high or low resolution". 320 lores pixels ÷ 2 per CCK = 160 CCK across the display width; the identity closes.

Does hpos reach 227 as a value? **Yes on NTSC odd lines, never in PAL** — node004C's "In PAL, they are all 227 long" and `current_line_length()` agree exactly. The long line is 228 positions numbered 0–227 ($0–$E3), matching node004C's "$0 to $E2 … 0-$E3". So the ADR's "encodes without special-casing" is true, but "pinned by test on both line lengths" is reachable only on NTSC and only off the bus (**F-5**).

**A4 — The attach shape: layering SOUND, bench posture COHERENT, obligations MIS-COUNTED.**

`am_memory_attach_timing` + `am_chipset_beam_read(chipset, timing, reg, out)` is architecturally defensible. It keeps ADR-0022 D2's no-pointer constraint on `am_chipset_t` intact (memcmp determinism survives — Alternative B rightly rejected); it avoids the state duplication §15.6 forbids (Alternative C rightly rejected); the arrow is one-way and const, and the attach is confined to `am_machine_init`, the codebase's only wiring site. §15.6 assigns "video state" to the chipset and ADR-0013 assigns machine time to the clock — and `am_timing.h` already anticipated exactly this split ("These are slot/line indices, **not the hardware's VHPOSR register encoding (which is Agnus state - Custom Chipset milestone)**"). The boundary is where the project already said it would be. No §14.3 or §14.4 surface is touched: nothing platform-specific enters the machine model, and no HAL boundary is crossed.

Two gaps. First, **an alternative not considered**: `am_memory_t` already holds `struct am_bus *bus`, and `am_bus_t` already holds `timing` — so beam reads could be resolved without a third attach at all, or resolved by the bus, which already owns both timing and chipset. I believe the ADR's choice is the right one (reaching `memory->bus->timing` is exactly the implicit two-hop path §16.3 prohibits), but §7.5 requires alternatives *actually considered*, and this is the one a reader will ask about first. Second, the new attach creates a wiring state with no hardware analogue — chipset attached, timing NULL, in which $DFF002 answers live while $DFF004 answers a placeholder. That is what `machine_wiring_is_sound` exists to exclude, which makes **F-7's undercount (seven, not five) load-bearing rather than cosmetic**.

Minor: `am_chipset_beam_read`'s `chipset` argument is used for nothing but the initialized check (LOF is a literal, the value comes wholly from timing). That is fine as forward-provision — BPLCON0 and the light-pen latch will both need it — but §7.2 asks that it be *said*. And the second read entry point departs from ADR-0023 D2's "memory decodes an address to a select and calls one of these"; the departure is small and defensible, but D2 should note it as a departure the way ADR-0023 noted its own second resolution level.

**A5 — DMACON semantics: mask CORRECT, I-7 DEFENSIBLE, "gating nothing" HONEST, SET/CLR reuse CONFIRMED.**

Mask $07FF is exactly right against Table 7-6: bits 10–0 are BLTPRI, DMAEN, BPLEN, COPEN, BLTEN, SPREN, DSKEN, AUD3–AUD0 = eleven bits. Bits 12–11 unassigned (node002F: "12 X / 11 X"); bit 15 protocol, never stored (CC-8's precedent); bits 14/13 read-only.

"Gating nothing" is **honest, and I checked**: `grep` across `src/` and `include/` finds no consumer of any DMA enable anywhere — the only DMACON references in the tree are in tests. The one DMA-adjacent production path, `cpu_slot_is_eligible`, is the parity rule and is correctly *not* a DMA enable.

SET/CLR reuse is confirmed twice: node0166 covers "the DMA control register" explicitly, and I traced R0407's existing implementation (`am_chipset_custom_write`) — `if (value & SETCLR) *target |= (value & mask); else *target &= ~value;` — and it behaves correctly for DMACON at mask $07FF with no modification, including for writes touching the read-only bits 14/13. This genuinely is a reuse, not a re-implementation.

I-7 is defensible as stated: BBUSY=0 is a statement of fact given no blitter; BZERO's definition in Table 7-6 is explicitly conditional ("Remains 1 if, **during a blitter operation**, the blitter output was always zero"), so its pre-blit value is a real silence and a deterministic 0 with a named re-derivation trigger is the right shape. Worth adding: the *compatibility* consequence — a `WaitBlit()`-shaped loop polling BBUSY exits immediately, which is correct behaviour for a machine with no blitter. Gaps: DMACONR's bit 15 is never stated (it falls out of the stored mask, but CC-8 should be cited), and the reset value is unsourced (**F-8**).

**A6 — VERTB: instant, level and vector all CORRECT; one disclosure missing.**

"At line 0 (start of vertical blank)" is verbatim node0169, and the model's frame wrap (`timing->hpos == 0 && timing->vpos == 0`, already observed in `am_chipset_tick` for CIA-A TOD) is exactly the first CCK of line 0. Level 3 is verified against node0036's own table (`05 VERTB 3 Start of vertical blank`), and the vector arithmetic closes: level 3 → autovector 27 → $6C, consistent with ADR-0012's $064–$07C range. Latching regardless of INTENA is R0407's model, sourced (F-II1/F-II3); latching regardless of DMAEN is *not* stated in the ADR but is derivable and should be — Table 7-6 enumerates what DMAEN enables ("all of the channels at bits 8-0") and VERTB is not among them, so the beam counter runs regardless of DMACON by the source's own enumeration.

Missing disclosure: `am_chipset_tick`'s comment records that "the first CCK a chipset ever sees is 1 - enter_one_cck ticks the clock first - so cck 0 is never observed", and `am_machine_reset` ends at cck 20 (Table 8-14's RESET row). The machine therefore produces **no VERTB in its first frame**; the first latch is ~70,804 CCK after reset. This is inherited from CC-2 and is small, but an ADR claiming "at line 0" fidelity for a new hardware source should name it (§24.3).

I also verified the surviving-tests claim, and it is looser than stated: `tests/machine/test_machine_interrupts.c` contains **no bit-5 soft-set test today** — its software-request tests use SOFT (bit 2, `0x8004`). D5's "SOFT-set tests of bit 5 remain valid" describes a capability, not an existing suite. The genuine cross-suite risk is different and benign: `tests/machine/test_machine_cia.c:567-579` elapses a full PAL frame and will now latch bit 5, but it asserts only TOD counts and never touches INTENA, so `paula_level` stays 0 and nothing breaks.

**A7 — Manifest compliance, per section:**

| § | Verdict | Evidence |
|---|---|---|
| **6.4 No Fabricated Knowledge** | **FAIL** | I-6's "steady state is the long frame" (F-2); VPOSR bits 14-1 asserted from one of two conflicting statements (F-4). |
| **6.5 Smallest Correct Change** | PASS | Alternative A (full arbiter) correctly rejected on this ground; one scalar, one attach, one tick clause, one entry point. No incidental refactoring. |
| **7.2 No Magic** | CONDITIONAL | `dmacon = 0` justified as "safe power-on posture" (F-8); LOF=1 as a literal without a sourced reason (F-2). Everything else traces. |
| **7.3 Priority Order** | PASS with one exception | Historical Fidelity leads D2/D3/D5; Architectural Correctness settles D2's shape (B and C rejected on §15.6/ADR-0022 grounds, not on convenience). F-8 is the one place Development Convenience appears as a stated reason. |
| **7.5 ADR content** | CONDITIONAL | Problem, alternatives, solution, consequences and future implications are all present and unusually well-formed. Two Consequences are factually false (F-7) and one alternative is missing (A4). |
| **14.2 Layer Responsibility** | PASS | Memory decodes; the chipset holds semantics; the clock owns time. The `am_cia_read`/`am_chipset_custom_read` decode-here/behave-there precedent extends unchanged. |
| **14.3 No Leakage / 14.4 HAL** | PASS, untouched | Nothing platform-specific enters; no HAL surface is involved. ADR-0008's HAL Gate remains at Paula. |
| **15.6 State Ownership** | PASS | The clock keeps hpos/vpos; the chipset gains only `dmacon` (a custom register, which §15.6 assigns to it outright) and the VHPOSR *encoding*. `am_timing.h` pre-declared exactly this boundary. Alternative C rejected on precisely this principle. |
| **16.2 Component Isolation** | PASS | The bench posture keeps `am_chipset_t` and `am_memory_t` independently testable; the beam read is observable in isolation. |
| **16.3 No Hidden Coupling** | PASS | The memory→timing edge is explicit, const, one-way and wired at one site — which is why the seven wiring assertions (F-7) matter: they are what makes the coupling checked rather than assumed. |
| **17.6 Accuracy Classification** | PASS | The design's table is correct and well-justified: cycle-accurate beam (it *is* the clock), functional DMACON (with the gating deferral stated, not silent), event-accurate VERTB. One correction: the beam's cycle-accuracy inherits H-M7 (F-6). |
| **24.3 Debt Management** | CONDITIONAL | I-6, I-7 and D4 carry explanation, impact and resolution path. Missing: H-1, H-M7, the LPEN latch, and the first-frame VERTB gap. |

**A8 — Anything material.** Three further items. (i) **The light-pen deferral is unnamed.** node015E and node018A document that VPOSR/VHPOSR *are* the light-pen registers and that, with BPLCON0 bit 3 set, "the value in VPOSR is frozen … It is impossible to read the current beam location while the VPOSR register is latched," released at V=20. The model's live read is correct for the power-up default (node0022: "LPEN = Light pen enable (reset on power up)"), but a register whose second documented behaviour is unmentioned violates the spirit of H-M2's "documented addresses only". It should join D4's deferral list with the same BPLCON0 trigger as I-6. (ii) **Derivation ordering in the tick is unspecified.** `am_chipset_tick` calls `derive_ipl` only under `if (changed)`; the design says "`intreq |= BIT5`, then derive" without saying where relative to the CIA edge block. D5 should fold VERTB into the existing `changed` flag so exactly one derivation happens per CCK and ADR-0023 D3's "two deterministic derivation points" statement stays true. (iii) **Process:** Francesco's standing requirement is that a new-architecture ADR gets an independent structured review saved in the release's `docs/` before he approves Gate 2. This review was produced under a no-report-files constraint; the parent session should persist it as `releases/R0409_Agnus_Beam_And_Arbiter/docs/gate2_architecture_review.md` before hand-over.

## Conditions for approval

These are the repairs that would turn this into a PASS recommendation. None requires redesign; D1–D6's shapes all survive.

1. **Re-open Gate 0 for a bounded reading pass** over node004C, node004D, node015E, node018A, node0048 and node0022; add them as F-AG10 onward; record the erratum in the release document and `CUSTOM_CHIPSET_MILESTONE_STATE.md` as the **third** occurrence of the completeness-claim failure mode, naming reading selection (not fetching) as this one's cause, and correcting the record's posture sentence so it claims only what it can support. (F-1)
2. **Re-derive I-6 (LOF)** against node018A's "0=short frame" and node004D's "in PAL, 312, then 313 lines"; source LOF's *constancy* from node0022's "LACE = Interlace enable (reset on power up)" plus node0045's "auto toggle control bit in BPLCON0"; either adopt LOF = 0 or state explicitly why 1 stands against the cache's only polarity statement. (F-2)
3. **Dispose of H-1 explicitly** in ADR-0025 — discharge or re-defer with a trigger — and forbid the acceptance suite from asserting the NTSC long-line *phase* as fact. Update the state file's H-1 row. (F-3)
4. **Relabel VPOSR bits 14-1** as a numbered interpretation over a source conflict (node015F "Unused" vs node018A "Chip ID code. Do not depend on value!"), with its observable and discharge trigger. (F-4)
5. **Correct the beam acceptance suite**: name the NTSC profile and the direct-call path for the `hpos = 227` case, and add the missed observable — every CPU-visible VHPOSR read lands on an even `hpos`, because `cpu_slot_is_eligible` grants only even slots in an ARBITRATED window. (F-5)
6. **Name H-M7** in the ADR: R0409 makes it the substrate of every beam value, and restate ADR-0023 D7's rider in a form the beam suite can honour. (F-6)
7. **Correct the three false Consequences**: replace "none is known" with the four enumerated sites and their documentary (not numeric) casualty status; replace "the five equality helpers" with "every file defining `machine_wiring_is_sound`" — there are seven, and four carry a stale "four" in their own comments; propagate to design §5.6. (F-7)
8. **Move DMACON's reset clause into the ADR**, citing node0171 for the reset and numbering the *value* as a convention over a genuine silence with a discharge trigger. Drop "safe power-on posture". (F-8)
9. **Restate D6** to separate checked from conventional: refresh/audio/sprite by count-plus-parity, disk by convention H-M8, the confirmation against ch. 6 twice (including Figure 6-10's own labels), and node0048 still dissenting — the last of which the Copper release inherits directly. (F-9)
10. **Add the small repairs**: F-AG4's node012E → node012B; DMACONR's chip column "A P"; the VPOSW/VHPOSW quotation split; the light-pen deferral; the derivation-ordering clause in D5; the DMAEN-does-not-gate-VERTB derivation from Table 7-6's enumeration; the alternative "reach timing through the already-attached bus" and why it was rejected; DMACONR bit 15 under CC-8; and the first-frame VERTB gap as a §24.3 note.

## Closing question, answered explicitly

> *"If this is implemented as decided, what is the most likely way it causes trouble later, and is that acceptable?"*

The most likely trouble is **not** the beam arithmetic, the attach, or the arbiter — those are correct, and I checked them against the constants rather than the prose. It is that **LOF ships inverted and hardens**. LOF=1 is one literal today, unobservable and harmless. But the Copper release reads the beam, the playfield releases bring BPLCON0 and LACE, and the Historical Boot milestone runs Kickstart 1.3 — whose vertical-blank code reads VPOSR bit 15. By then LOF is not a literal; it is a value that graphics.library has made decisions on, wrapped in a display path, and any correction arrives as a behaviour change in code far from this ADR, at the exact point where "the machine boots but the display is wrong" is hardest to bisect. The same mechanism, one degree weaker, applies to VPOSR bits 14-1: reading 0 is almost certainly right for OCS, but the ADR's reason for it ("unused") is not the reason the sources give, so when ECS-era Agnus-ID code eventually reads those bits, the record will not contain the conflict that would have explained the answer.

That is the general shape of the risk here, and it is worth naming plainly, because it is a *good* ADR failing in a specific way: **the decisions are right and the reasons are invented.** In a project whose central discipline is that every behaviour traces to a documented reason (§7.2) and none is guessed (§6.4), an ADR with sound conclusions and fabricated derivations is more dangerous than one with a visible mistake, because it will be trusted at exactly the moment a successor release needs its reasoning rather than its answer. That is not acceptable, and it is also cheap to fix: every repair above is documentary or one-literal, and the third occurrence of a completeness-claim failure is the point at which the pattern should be named in the state file rather than corrected again in silence.

There is a second, milder trouble worth accepting knowingly. Making VHPOSR live turns H-M7 — an inference about the custom window's access class — into the substrate of every beam value the machine will ever produce. If H-M7 is wrong, the correction will not be a timing adjustment; it will change what guest software *reads*. That is acceptable, and in fact desirable: H-M7 has needed a failing observable since R0356, and this release finally gives it one. It only has to be said out loud, which is condition 6.

**Recommendation to Francesco: FAIL, with the ten conditions above.** Gate 2 can be re-attempted immediately after the Gate 0 reading pass and the two decision repairs (I-6, H-1) land; nothing here calls for re-scoping R0409 at Gate 0 or re-shaping its design at Gate 1. Final approval authority is yours.

**Files referenced (absolute paths):**
- `/home/francesco/projects/Aminds/docs/adr/0025-agnus-skeleton.md`
- `/home/francesco/projects/Aminds/releases/R0409_Agnus_Beam_And_Arbiter/docs/agnus_skeleton_design.md`
- `/home/francesco/projects/Aminds/releases/R0409_Agnus_Beam_And_Arbiter/docs/research_agnus_ground_truth.md`
- `/home/francesco/projects/Aminds/releases/R0409_Agnus_Beam_And_Arbiter/R0409_Agnus_Beam_And_Arbiter.md`
- `/home/francesco/projects/Aminds/src/machine/am_timing.c`, `/home/francesco/projects/Aminds/include/aminds/am_timing.h`
- `/home/francesco/projects/Aminds/src/machine/am_chipset.c`, `/home/francesco/projects/Aminds/include/aminds/am_chipset.h`
- `/home/francesco/projects/Aminds/src/machine/am_memory.c`, `/home/francesco/projects/Aminds/include/aminds/am_memory.h`
- `/home/francesco/projects/Aminds/src/machine/am_bus.c`, `/home/francesco/projects/Aminds/src/machine/am_machine.c`
- `/home/francesco/projects/Aminds/tests/machine/test_machine_interrupts.c`, `/home/francesco/projects/Aminds/tests/machine/test_memory_map.c`, `/home/francesco/projects/Aminds/tests/machine/test_machine_cia.c`, `/home/francesco/projects/Aminds/tests/machine/test_timing_master_clock.c`, `/home/francesco/projects/Aminds/tests/machine/test_machine_timed_bus.c`, `/home/francesco/projects/Aminds/tests/machine/test_machine_boundary_poll.c`, `/home/francesco/projects/Aminds/tests/machine/test_machine_skeleton.c`, `/home/francesco/projects/Aminds/tests/machine/test_esync_access.c`
- `/home/francesco/projects/Aminds/releases/R0395_Fixed_DMA_Slot_Grid/specs/fixed_slot_grid_semantics.md`
- `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md`
- `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/ahrm_full/` (nodes 0022, 002F, 0036, 0037, 0042, 0044, 0045, 0048, 004C, 004D, 012B, 0166, 0169, 0170, 0171, 015E, 015F, 018A)