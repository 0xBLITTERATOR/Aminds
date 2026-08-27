<!-- R0409 Gate 2, re-attempt - verdict FAIL. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-28. One blocker: the record's own register-sweep corrective was written but not executed; node00A2 resolves I-8 with per-profile sourced values. Archived verbatim; the twelve conditions are applied as the rev 3 pass. -->

I have everything I need. Here is the review.

---

# ADR-0025 rev 2 — Gate 2 Re-attempt Review

*Model in force: **Opus (claude-opus-5)**, invoked at this subagent's ordinary frontmatter default. Read from settings rather than assumed: `/home/francesco/projects/Aminds/.claude/settings.json` carries a `permissions` block and **no model pin**; `/home/francesco/.claude/settings.json` carries `model: claude-fable-5[1m]`, `effortLevel: xhigh`, which the subagent frontmatter overrides for model. The Machine Timing design-phase override is CLOSED (`CLAUDE.md`) and does not apply. No fallback observed. One honest note on effort: the user-level setting reads `xhigh`, not `max` — `CLAUDE.md`'s claim that the user settings "already force `effortLevel: max` globally" is stale; attempt 1's "effort Max" header was therefore also an assumption rather than a reading.*

*Method note: the `Read` tool served me a **pre-HEAD copy** of `research_agnus_ground_truth.md` and `R0409_Agnus_Beam_And_Arbiter.md` (the text before commit `1cb4cd1`). I caught it against `git show` and re-verified **every** quotation in this report through the shell. The parent session should assume the same hazard.*

*Baseline: `verify` is green at **26,040 PASS / 0 FAIL** on a clean tree at `1cb4cd1`.*

## Verdict

**FAIL**

One blocker, of the same family the release was correcting. Ten conditions are substantially applied and the architecture is unchanged and sound — D1–D6 all survive again, and the LOF reversal is right. What fails is that **the corrective revision 2 wrote was not executed**: the record's new posture sentence commits the project to sweeping *every* node naming a register or its bits, and running exactly that sweep turns up four more unread on-topic nodes, one of which (node00A2) resolves I-8's "source conflict" outright and falsifies the ADR's chosen value on the NTSC profile the release's own acceptance suite uses.

## Condition-by-condition

**1. Reading pass over the six nodes; F-AG10…; erratum in release doc + state file; correct the posture sentence. — PARTIALLY**

Discharged in substance, incomplete in three places.

- All six nodes read and quoted **verbatim-accurate**. I re-verified each against the HTML: node018A's `Bit 15 Long frame/short frame.  0=short frame` / `Bits 14-1    Chip ID code.  Do not depend on value!`, the `$10500 (V = 261)` worked example, `Horizontal    2 low resolution pixels in either high or low resolution`, and `the value in VPOSR is frozen`; node004C's `In PAL, they are all 227 long.`; node004D's `In NTSC, the fields are 262, then 263 lines and in PAL, 312, then 313 lines.`; node0022's `LACE =Interlace enable (reset on power up)`; node0048's odd/even reversal; node015E's light-pen sentence and node012B's Figure 6-10 labels `odd cycle, / assigned to / other devices | even cycle, / available to / the 68000`. No transcription defects found.
- Erratum recorded in the release document (§2 gate history) and in `CUSTOM_CHIPSET_MILESTONE_STATE.md` lines 96–110 ✓.
- The **research record's** posture sentence is corrected ✓.
- **Not corrected:** ADR-0025 lines 22–25 still read *"research record **F-AG1…F-AG9**… the COMPLETE AHRM cache (745 nodes, closure verified — the **three standing correctives structurally satisfied** for this source)"* — the exact posture the erratum retired, now wrong twice over (the record runs to F-AG15; there are four correctives, and the fourth is the one this release breached). `agnus_skeleton_design.md` line 4 likewise: *"Ground truth: the research record F-AG1…F-AG9 (complete-cache posture)."*
- **Not corrected:** ADR line 8 still says *"the completeness family's **third** occurrence"*. Commit `1cb4cd1` fixed the release doc and the record to FOURTH and did not touch the ADR.
- And see **NF-1**: the sweep the corrected posture prescribes was not run.

**2. Re-derive I-6 (LOF) — DISCHARGED** (with NF-3 as a residual)

LOF is reversed to **0**. Constancy is genuinely sourced (F-AG13's `LACE =Interlace enable (reset on power up)` + node0045's `LOF=Long frame (auto toggle control bit in BPLCON0)` — both verified verbatim). The value's direction is right and is *better* supported than the ADR itself argues: see NF-3.

**3. Dispose of H-1 explicitly; forbid the suite from asserting the phase; update the state file row. — DISCHARGED** (with NF-7)

ADR D7 bullet 1 narrows H-1 to the phase; design §5.1 makes the long-line expectation derive rather than assert; state file line 172 updated. I verified the disposal is *implementable*: `am_timing_line_length()` (`am_timing.c:121`) is the public face of the static `current_line_length()`, so a test can derive the length without naming a vpos parity. I also verified **no proposed assertion leaks the phase** — test 1 searches for a long line, test 5 is determinism, and the even-hpos observable is parity-of-hpos, not parity-of-vpos. And H-1 genuinely survives: sweeping the whole cache for `long line|228|LOL` yields node0042, node004C, node004D, node00A2, node00A7 and index entries — none states which vpos parity is long.

**4. Relabel VPOSR bits 14-1 as an interpretation over a source conflict. — DISCHARGED as asked, SUPERSEDED in substance**

I-8 exists, both nodes are quoted correctly, the observable and a discharge trigger are named. But the trigger — *"ECS/Agnus-ID documentation or hardware evidence (an ECS milestone concern)"* — points at a document **already in the cache and still unread**. See NF-1.

**5. Correct the beam acceptance suite; add the even-hpos observable. — DISCHARGED**

Design §5.1 names the NTSC profile and the direct-call path. I verified both bounds independently:
- `am_machine_profile_a500_ntsc` exists (`src/machine/am_machine.c:25`); the reference machine is PAL (`am_machine.h:73`); `current_line_length()` returns 228 only for `NTSC && (vpos & 1)`, so PAL never reaches `hpos = 227`.
- The new observable is **true**: `am_memory_read16` calls `bus_cycle(...)` *before* `path_word_read(...)`, and `am_bus_cpu_cycle`'s ARBITRATED branch spins `while (!cpu_slot_is_eligible(bus))` — `AM_SLOT_CPU_ELIGIBLE(cck)` being `((cck) & 1u) == 0u` — then transfers at that CCK with the 2-CCK cost deferred as debt. Every CPU-visible beam read therefore lands on an even `hpos`.

**6. Name H-M7; restate ADR-0023 D7's rider in a form the beam suite can honour. — DISCHARGED**

ADR D7 bullet 2 and design §6's accuracy row. The restated rider is **implementable exactly as written**: because the grant's 2-CCK debt is unpaid when `am_memory_read16` returns, a test can read `m.timing.vpos/hpos` immediately after and assert the composition. I checked that `bus_read16` in `test_machine_interrupts.c:118` contains no settle, so the pattern holds with the existing helpers.

**7. Correct the three false Consequences. — DISCHARGED**

I re-verified every number.
- Four casualty sites, line numbers still exact: `test_machine_interrupts.c:79` (`#define REG_UNCLAIMED_R  0x00DFF002u`), `:457` (`"an UNCLAIMED window address ($DFF002, DMACONR) still reads the placeholder $0000 - four registers were claimed, not the window (H-M2)"`), `test_memory_map.c:155`, `:333`, `:634`. Documentary-casualty status is right; numeric survival is right.
- The enumeration is also **complete**: `grep` for `DFF004|DFF006` across `tests/ src/ include/` returns nothing, so the beam addresses have no casualties at all.
- **Seven** files define `machine_wiring_is_sound` — confirmed by grep. The obligation is now stated by predicate, which is the right fix.
- `machine_state_equal` verified: memory compared field-by-field (`initialized`, `overlay`, `chip`, `rom`, `slow`), no pointers; chipset by `memcmp`, so `uint16_t dmacon` is covered free.

**8. Move DMACON's reset into the ADR as a numbered convention. — DISCHARGED** (with NF-10)

CC-13 is in ADR D3 and design §2; "safe power-on posture" is retired and said to be retired. CC-13 is the next free convention number (CC-12 is the high-water mark, ADR-0024). I re-ran attempt 1's silence check my own way — every node containing `DMACON` or `DMA control`, grepped for reset/power-up language — and confirm the cache states **no** power-on value for DMACON. The silence is genuine.

**9. Restate D6 separating checked / convention / dissent. — DISCHARGED**

Verified against the constants, not the prose: `am_chipset_slot_class` opens `if ((cck & 1u) == 0u) { *out_class = AM_SLOT_CLASS_FREE; ... }`; disk is `(cck <= 0x0Du) ? DISK : FREE` carrying the explicit `CONVENTION H-M8` comment; `AM_SLOT_CPU_ELIGIBLE` is the exact complement. D6's three-way split matches the code and R0395's record.

**10. The small repairs. — PARTIALLY**

Nine of ten verified applied: F-AG4's node012E→node012B (and the paraphrase replaced with node012B's verbatim `If the 68000 is unsatisfied for three consecutive memory cycles, the blitter will release the bus for one cycle`); DMACONR's chip column corrected to `A   P` (verified against node002F); the VPOSW/VHPOSW quotation split (verified — Table 7-5 attaches the test-pattern note to VHPOSW only); the light-pen deferral; the DMAEN-does-not-gate-VERTB derivation; Alternative F; DMACONR bit 15 under CC-8; the first-frame VERTB gap (arithmetic checked: 312 × 227 = 70,824, reset ends at cck 20, so 70,804 ✓). **Not applied:** the derivation-ordering repair landed in the ADR but the design's own table still contradicts it — NF-6. And the same document acquired a new mis-citation — NF-5.

## New findings

**NF-1 — BLOCKING — The register-level sweep the corrected posture prescribes was not executed, and one of the nodes it would have found resolves I-8 and falsifies its value on the NTSC profile.**

The record's new posture sentence is the strongest of the four standing correctives: *"a complete cache guarantees nothing about coverage; every register-level claim must be swept for ALL nodes naming its register or bits, chapter exclusions notwithstanding."* I ran that sweep. `grep -l VPOSR *.html` returns twelve nodes; `grep -l DMACON` returns twenty-five. Four bear directly on decided values and are cited **nowhere** in ADR-0025, the design, or the record:

- **node00A2** (`C / ECS Hardware and the Graphics Library / Determining Chip Revisions`) — a **third** bit-level documentation of VPOSR, and the one that settles I-8:
  > ```
  >  Bit   15 14 13 12 11 10 09 08  07 06 05 04 03  02 01 00
  >  Use  LOF I6 I5 I4 I3 I2 I1 I0 LOL -- -- -- -- v10 v9 V8
  > ```
  > "I0-I6 (bits 8-14) provide the chip identification… 8361 (regular NTSC) or 8370 (fat NTSC) = 10 for NTSC Agnus; 8367 (regular PAL) or 8371 (fat PAL) = 00 for PAL Agnus"

  Three consequences. (i) The chip ID is **bits 14-8**, not 14-1 — node018A's extent is the imprecise one, and the ADR inherited it. (ii) For the **reference PAL machine** the documented ID is **00**, so `bits 14-8 = 0` is *sourced*, not a deterministic pick over a standoff — and it is a Historical Fidelity gain the ADR is currently leaving on the table, because reading 0 is exactly how a PAL Agnus identifies itself. (iii) For **NTSC** the documented value is `10`; with I0–I6 at bits 8–14 the natural reading is `(VPOSR >> 8) & 0x7F == 0x10`, i.e. bit 12 set. The model ships `am_machine_profile_a500_ntsc`, and **design §5.1's own beam test composes it**, while §5.1 also asserts "bits 14-1 read 0". The ADR's flat value is profile-blind and, for one of the two shipped profiles, contradicted by the cache. (I state the bit alignment as the natural reading, not as settled — pinning it is the reading pass's job, not mine.)
- **node0123** (`6 Blitter Hardware / Blitter Done Flag`) — *"A blitter done flag, also called the blitter busy flag, is provided as DMAF_BLTDONE (bit 14) in DMACONR. This flag is set when a blit is in progress."* This **sources** I-7's BBUSY half, which the ADR currently carries as an inference ("honest — no blitter exists to be busy").
- **node0126** (`6 Blitter Hardware / Zero Flag`) — *"The Zero flag is only valid after the blitter has completed its operation."* Stronger than node0170's conditional definition, and the exact citation I-7's "genuine silence" claim wants.
- **node02CD** (`Hard_examples/hires_playfield.asm`) — *"you check the LOF (long frame) bit in VPOSR. If LOF = 0, this is a short frame… If LOF = 1, then this is a long frame"* — an independent, worked-code corroboration of the polarity the whole I-6 reversal rests on.

(Also unread, lower stakes: **node00A7**, BEAMCON0, bit 11 `LOLDIS  Disable long line/short line toggle` — the ECS half of the long-line story, and part of the same "ECS/Agnus-ID documentation" I-8 defers to.)

What makes this blocking rather than a condition is not the count. It is that the ADR asserts, as I-8's discharge trigger, that the answer awaits *"ECS/Agnus-ID documentation or hardware evidence (an ECS milestone concern)"* — while that documentation sat in the same cache, in the appendix named after it, unread, at the moment the sentence was written. That is the same shape attempt 1 called blocking ("the decisions are right and the reasons are invented"), in a milder form: the value is right for the reference machine, and the stated reason about the evidence is false.

**NF-2 — CONDITION — ADR-0025 and the design still carry the retired posture, and the third/fourth numbering is incoherent across four artifacts.**

Release doc: FOURTH ✓. Research record: FOURTH ✓. State file: "Four errata" ✓. **ADR-0025 line 8: "third occurrence"** ✗. Plus the ADR's ground-truth bullet ("F-AG1…F-AG9", "the three standing correctives structurally satisfied") and design line 4 ("complete-cache posture"). Under §11.1 the ADR outranks the release document, so the *authoritative* artifact is the one still carrying the retired claim.

On the state file itself (your item f): the block **is** accurate. It says "Four errata", the parenthetical names three (R0404, R0407, R0408) and R0409's is named at the end of the corrective list; counting the correctives gives four — link-graph diff, adjacency, page-count-vs-text-layer, coverage-vs-cache. Coherent, if awkward to read: "Four" immediately followed by three names invites exactly the miscount attempt 1 made.

**NF-3 — CONDITION — The LOF reversal is right, but it uses the weaker of two available arguments and does not name its residual.**

Your item (a), answered directly. **Is LOF = 0 the right reading?** Yes. node018A gives the only polarity statement (`0=short frame`), node02CD's example code corroborates it twice, and node004D's ordering makes 312/262 the first-listed field with 313/263 the long one — the 4-field pattern in the same node (`short field ending on short line` first, alternating) confirms 262 = short. NTSC's "262, then 263" supports 262 = short exactly as PAL's does. The direction is sound.

**Is the derivation honest about its residual?** Only partly. node004D scopes long/short **fields** to `(interlace only)` — the record bolds it, the ADR does not carry it forward. Applying a field polarity the source restricts to interlace onto a non-interlaced fixed frame *is* the interpretive step, and the ADR describes it only as "the cache's own polarity statement applied to the model's fixed frame". Say it plainly.

Two strengtheners the ADR misses, both of which shrink that residual almost to nothing:
1. The **residual-free argument**: LOF's own definition is "long frame" — one extra line. The model's PAL frame is 312 lines, not 313. A machine reading LOF = 1 would be telling the guest it has a line it does not have. That argument never invokes the interlace-only field vocabulary at all.
2. The **project's own prior record**: `include/aminds/am_timing.h:86-89` has said since R0325 that *"Interlaced long fields (313 / 263 lines, the Agnus LOF bit) are chipset state and are out of scope"*. The repository already classified 313/263 as the long fields. Revision 1's LOF = 1 contradicted the project's own header; revision 2 agrees with it and does not notice.

**NF-4 — CONDITION — The reversal makes VPOSR indistinguishable from the placeholder for most of a frame, and no test can currently fail on it.**

With LOF = 0 and bits 14-1 = 0, `VPOSR` reads **$0000** for every `vpos < 256` — byte-identical to the DEVICE placeholder the address returned before R0409. Under rev 1's LOF = 1 it read $8000 and was self-evidently live. So: "the register is claimed" and "the bench posture returns the placeholder" are both **unobservable at $DFF004** through 256 of 312 lines. The acceptance suite must distinguish deliberately (drive `vpos >= 256`, or prove liveness through VHPOSR), and the bench-posture assertion needs to be one that can actually fail. This is a real, checkable consequence of condition 2, and no artifact mentions it.

**NF-5 — CONDITION — Design §3 mis-cites the byte-lane rule.**

*"Byte reads: the **ADR-0024** lane rule applies…"*. The lane rule is **ADR-0023 D2** — `docs/adr/0023-interrupt-backbone.md:103-108`, and `src/machine/am_memory.c`'s `timed_byte_read` says so in the code: *"R0407, clause (2): the LANE RULE (ADR-0023 D2)"*. `grep -n lane docs/adr/0024-*.md` returns nothing. ADR-0024 is E-Synchronized Access. A Gate 3 implementer following the design is sent to the wrong ADR.

**NF-6 — CONDITION — Design §2's VERTB row contradicts ADR D5's own repair.**

ADR D5 (condition 10's derivation-ordering fix): *"the VERTB set **folds into the tick's existing `changed` flag**, so exactly one level derivation runs per CCK."* Design §2 still says: *"at the existing `hpos==0 && vpos==0` observation: `intreq |= BIT5`, **then derive**."* Those are different implementations — the design's produces a second `derive_ipl` in any CCK that also carries a CIA edge, which is what D5 forbids. The structural fact behind it, verified: `am_chipset_tick`'s frame-wrap block is lines 401–410, and `changed` is declared inside a *later* nested block at line 436, so the fold is a small real restructuring, not a no-op. §11.1 makes the ADR win, but the design is what Gate 3 reads.

**NF-7 — CONDITION — H-1's new provenance is false, and the design names an unreachable symbol.**

ADR D7: *"`am_timing.c`'s verification trigger is updated to record 'lengths sourced at R0409 (F-AG11); phase still conventional'."* The lengths were **not** sourced at R0409. `src/machine/am_timing.c:9-12` has carried node004C's sentence verbatim since R0325 — *"Every other line is a long line (228 color clocks, 0-$E3), with the others being 227 color clocks long. In PAL, they are all 227 long."* — and already scoped H-1 to the phase: *"Which of the two an NTSC frame starts with is not stated in the primary source."* Applying D7 as worded would write false provenance into production source. R0409 **re-confirms** the lengths from the cache; it does not source them. The state file's H-1 row ("narrowed at R0409") inherits the same overstatement.

Separately: design §5.1 says the expectation "derives from `current_line_length()`" — that symbol is `static` (`am_timing.c:31`) and unreachable from a test TU. The public face is `am_timing_line_length()`.

**NF-8 — CONDITION — The ADR and the Roadmap disagree about which component owns bitplane DMA, and I-6's discharge trigger is anchored to that disagreement.**

Roadmap v1.4, Custom Chipset, "Already in hand": *"Bitplane DMA is deliberately absent, being conditional on the display window, `DDFSTRT`/`DDFSTOP` and resolution — that is **Agnus's first real piece of work**"*, and *"The Blitter sits late because it is **the first real competitor** with the CPU for arbitrated slots."* ADR-0025's Future implications: *"The playfield releases bring BPLCON0, discharge I-6 (LOF), and make BPLEN steal even slots — **the first real arbiter change**."* If "the playfield releases" are Denise's (position 6), the Roadmap is right about the Blitter and the ADR is wrong; if bitplane fetch is Agnus's own next work (position 2), the ADR is right and the Roadmap's Blitter sentence is. It matters concretely here: **three** of this ADR's discharge triggers — I-6 (LOF), the light-pen latch, and BPLCON0 generally — are anchored to "the playfield releases", so their position in the component order is currently ambiguous by four slots. This is the one finding that touches Gate 0's scope rather than Gate 2's record, and it is cheap to settle in one sentence.

**NF-9 — OBSERVATION — The stale-comment count in the Consequences understates.**

Rev 2 says "four still carry a stale 'four' in their own comments" — true (`test_timing_master_clock.c:218`, `test_machine_skeleton.c:98`, `test_machine_boundary_poll.c:199`, `test_machine_timed_bus.c:161`). It omits that **six** files also carry a stale *"all five"* (`…:209`, `…:87`, `test_machine_cia.c:187`, `test_machine_boundary_poll.c:186`, `test_machine_timed_bus.c:146`, `test_machine_interrupts.c:993`). Harmless, because the obligation is now stated by predicate — but it is a count, in the sentence that argues against counts.

**NF-10 — OBSERVATION — CC-13's citation does less work than the sentence implies.**

node0171 is about the memory map, the overlay and AUTOCONFIG; its one quotable line — *"The 68000 RESET instruction works much like external reset or power on"* — establishes that a reset exists, not that custom registers have power-on state. The stronger citation is already in the record: F-AG13's `LACE =Interlace enable (reset on power up)` / `LPEN =Light pen enable (reset on power up)` is direct evidence that custom-register bits *do* have documented power-up values. CC-13's convention framing carries the weight either way, so this is a strengthening, not a defect.

**NF-11 — OBSERVATION — Two small couplings the implementation will inherit, worth saying (§7.2).**

`am_chipset_custom_write` ends with an unconditional `derive_ipl(chipset)` ("Decision 3's second deterministic derivation point"). Adding DMACON to that switch means **a DMA-register write runs interrupt-level derivation**. It is idempotent and harmless, and ADR-0023 D3's "two derivation points" statement stays literally true (a new caller, not a new point) — but it should be stated rather than discovered. Likewise the SET/CLR bit constant is `AM_CHIPSET_INT_SETCLR`; DMACON sharing an interrupt-named constant is fine and should be named.

**NF-12 — OBSERVATION — The attach's real hazard is divergence, not NULL; the precedent already closes it.**

After R0409 the same `am_timing_t` is reachable as `memory->timing` and as `memory->bus->timing`, with nothing enforcing agreement. The ADR names only the NULL hazard ("chipset attached, timing NULL"). The existing helpers already assert pointer **identity** (`m->bus.timing == &m->timing`, `test_machine_cia.c:195-202`), and the comment there records that memory's pointers are excluded from `machine_state_equal` *because* the wiring helper checks them — so "every file defining `machine_wiring_is_sound` learns the new attach" will produce the right assertion by pattern. Worth one clause so it is chosen rather than inherited.

**NF-13 — OBSERVATION — Process.** Francesco's standing requirement is that this review be persisted in the release's `docs/` before Gate 2 is carried to him. Attempt 1's is (`docs/gate2_review_attempt1.md`); this one must be, by the parent session, since I am under a no-report-files constraint. Also: the state file's H-1 row already asserts "narrowed at R0409" while R0409 is unapproved and open.

## Conditions for approval

1. **Run the sweep the record's own posture sentence prescribes**, for VPOSR, VHPOSR, DMACON and DMACONR, over every node naming those registers or their bits — not a bounded re-read of a named list. At minimum add node00A2, node0123, node0126, node02CD (and node00A7 for the ECS boundary). Record this as a **second erratum against R0409's own Gate 0**, in the release document and the state file: the fourth occurrence's corrective was written and not executed at its first application. (NF-1)
2. **Re-derive I-8 on node00A2.** State the field's real extent (ID at bits 14-8; bit 7 LOL and bits 2-1 v10/v9 are ECS-only and read 0 in an OCS model); source the PAL reference machine's `00` rather than choosing it; and decide explicitly what the **NTSC profile** reads — either model the documented `10` per profile, or keep 0 for both and record it as a knowing §24.3 deviation with its trigger. Retire the "an ECS milestone concern" discharge, which points at evidence now in hand. (NF-1)
3. **Re-source I-7** on node0123 (BBUSY "set when a blit is in progress") and node0126 ("only valid after the blitter has completed"), replacing the two inferences with citations. The values do not change. (NF-1)
4. **Correct ADR-0025's own header and the design's**: ground truth `F-AG1…F-AG15`; "fourth occurrence"; four standing correctives; and delete the "structurally satisfied / complete-cache posture" sentences from both. (NF-2)
5. **Name I-6's residual in one clause** — node004D scopes long/short fields to interlace, so mapping a non-interlaced 312-line frame onto "the short field" is the interpretive step — and add the two strengtheners: LOF = 1 would assert a 313th line the model does not have, and `am_timing.h:86-89` has classified 313/263 as the long fields since R0325. Cite node02CD as the second polarity corroboration. (NF-3)
6. **Record the placeholder-collision consequence** of LOF = 0 (VPOSR reads $0000 for `vpos < 256`) and make design §5.1's liveness and bench-posture assertions ones that can fail. (NF-4)
7. **Fix design §3's lane-rule citation** to ADR-0023 D2. (NF-5)
8. **Make design §2's VERTB row match ADR D5** — fold into `changed`, not "then derive" — and note that `changed` is currently scoped below the frame-wrap block. (NF-6)
9. **Fix H-1's provenance**: R0409 re-confirms the lengths from the cache; `am_timing.c` has quoted node004C since R0325 and already scoped H-1 to the phase. Reword D7 and the state file's H-1 row accordingly, and have the design name `am_timing_line_length()`. (NF-7)
10. **Settle where BPLCON0 and bitplane DMA live** in the component order, since I-6's, the light pen's and BPLCON0's discharge triggers all point at it, and the Roadmap and the ADR currently name different components as the arbiter's first perturber. If this changes what R0409 promises its successors, it is a Gate 0 amendment, not a Gate 2 edit. (NF-8)
11. **Say the two small couplings out loud** (DMACON writes running `derive_ipl`; the interrupt-named SET/CLR constant) and **assert pointer identity, not non-NULL**, in the wiring predicate. (NF-11, NF-12)
12. **Persist this review** as `releases/R0409_Agnus_Beam_And_Arbiter/docs/gate2_review_attempt2.md` before Gate 2 goes to Francesco. (NF-13)

Conditions 4–12 are documentary or one-line. Conditions 1–3 are a bounded reading pass over four nodes already in the cache. **Nothing here requires redesign**: D1–D6 stand, the attach shape stands, the arbiter confirmation stands, and the LOF reversal stands.

I record explicitly that I considered **PASS WITH CONDITIONS** and rejected it. Ten of ten conditions are honestly attempted and eight are cleanly discharged; the temptation to pass a well-repaired document is real. But the single thing revision 2 exists to prove is that the reading-selection failure has been closed, and the evidence says it has been *described* and not closed. Passing it would ratify a corrective the release itself did not follow, which is worse for the project than the original omission — a corrective that has once been visibly optional is not a corrective.

## Closing question, answered explicitly

> *"What is the most likely way revision 2 causes trouble later, and is that acceptable?"*

Not LOF. That is now correct, triple-corroborated, and — more reassuringly — it agrees with a classification the repository has carried in `am_timing.h` since R0325, which is the sort of independent agreement a wrong answer rarely produces. Not the attach, the arbiter, or the beam arithmetic: I checked those against the constants and the code paths, and they hold.

The most likely trouble is that **the corrective becomes ceremonial**. R0409 authored the sharpest of the four standing correctives — a complete cache guarantees nothing about coverage; sweep every node that names the register — and then did not run it, in the same document, in the same hour, against the same registers. The next release inherits a rule together with a worked example of not obeying it, and a rule in that condition decays faster than no rule at all. Four errata have now been recorded on one failure mode; this would be the first evidence that recording them is not working.

The concrete carrier is I-8. Today it is one literal and unobservable. But the ADR tells its successors that the ID field's value is unknowable until an ECS milestone, when the cache answers it per chip variant; and the model can be composed NTSC, where the documented answer is not the one the model gives. So the eventual failure arrives twice: once when someone opens the ECS scope and finds the "future evidence" was always present, and once — earlier and more confusingly — if any NTSC-profile guest code ever identifies the Agnus. The second-order cost is the one that matters: the record will say the question was never answerable, which is the specific claim this project's discipline exists to prevent.

That is not acceptable, and it is cheap: one sweep of four cached nodes, one rewritten interpretation, one profile decision. The **second**, milder trouble is acceptable and worth taking knowingly — making VHPOSR live turns H-M7 from an inference into the substrate of every beam value guest software will ever read. Revision 2 names that squarely and restates the rider in a form I verified the suite can honour. If H-M7 is wrong, the correction will change what programs *read*, not merely what they wait. That is exactly the failing observable H-M7 has needed since R0356, and R0409 is the right place to give it one.

**Recommendation to Francesco: FAIL, with the twelve conditions above — one blocker (NF-1) and eleven repairs, none requiring redesign.** Gate 2 can be re-attempted as soon as the four-node reading pass and the I-8/I-7 re-derivations land; R0409's scope needs no re-cutting at Gate 0 except for the one-sentence component-order clarification in condition 10. Final approval authority is yours.

**Files referenced (absolute paths):**
- `/home/francesco/projects/Aminds/docs/adr/0025-agnus-skeleton.md`
- `/home/francesco/projects/Aminds/releases/R0409_Agnus_Beam_And_Arbiter/docs/agnus_skeleton_design.md`
- `/home/francesco/projects/Aminds/releases/R0409_Agnus_Beam_And_Arbiter/docs/research_agnus_ground_truth.md`
- `/home/francesco/projects/Aminds/releases/R0409_Agnus_Beam_And_Arbiter/docs/gate2_review_attempt1.md`
- `/home/francesco/projects/Aminds/releases/R0409_Agnus_Beam_And_Arbiter/R0409_Agnus_Beam_And_Arbiter.md`
- `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md` (lines 96–110, 172, 183–184)
- `/home/francesco/projects/Aminds/Aminds_Strategic_Roadmap_v1.4.md` (§ Custom Chipset, lines 263–300)
- `/home/francesco/projects/Aminds/src/machine/am_timing.c`, `/home/francesco/projects/Aminds/include/aminds/am_timing.h`
- `/home/francesco/projects/Aminds/src/machine/am_bus.c`, `/home/francesco/projects/Aminds/src/machine/am_memory.c`, `/home/francesco/projects/Aminds/src/machine/am_chipset.c`, `/home/francesco/projects/Aminds/src/machine/am_machine.c`
- `/home/francesco/projects/Aminds/include/aminds/am_chipset.h`, `/home/francesco/projects/Aminds/include/aminds/am_machine.h`
- `/home/francesco/projects/Aminds/tests/machine/test_machine_interrupts.c`, `test_memory_map.c`, `test_machine_cia.c`, `test_timing_master_clock.c`, `test_machine_timed_bus.c`, `test_machine_boundary_poll.c`, `test_machine_skeleton.c`, `test_esync_access.c`
- `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/ahrm_full/` — nodes verified this session: 0022, 002F, 0030, 0036, 0042, 0044, 0045, 0048, 004C, 004D, 0057, **00A2**, **00A7**, 0123, 0126, 012B, 015E, 015F, 016F, 0169, 0170, 0171, 0189, 018A, 0192, **02CD**