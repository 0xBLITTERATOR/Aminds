<!-- R0412 independent blind second review of ADR-0028 rev 3 - verdict CONCUR WITH NOTES. Reviewer: gate-architecture-review subagent (fresh context, Opus, BLIND: no access to the Gate 2 reports), 2026-08-28. Every check re-executed from sources and frozen code; six state-machine walks including the manual's 13-pair reuse structure reproduced word-for-word. Eleven notes N-1..N-11; ratification recommended conditional on N-1..N-5. Applied as the notes pass. -->

I have completed all checks. Here is the independent review.

---

# Independent Blind Second Review — ADR-0028 (Sprite DMA), revision 3

**Reviewer posture:** independent, blind. I did not open, list or grep `releases/R0412_Sprite_DMA/docs/gate2_review_attempt1.md` or `attempt2.md`, and I did not consult the milestone state file's R0412 entries or git log for prior conclusions. Every number below was re-derived from the AHRM cache and the frozen code. Where the ADR's own prose names a prior reviewer's finding (F-1…F-3, C-1…C-26), I took only the claim as stated in the ADR and re-tested it from sources.

**Verdict up front: CONCUR WITH NOTES.** The architecture is sound and the sourcing is the strongest in the ADR corpus. Eleven notes follow; two of them (N-1, N-2) are inaccuracies in a permanent record and I would fix them before ratification, not after. None changes a decision.

---

## 1. Fidelity to the primary sources, verified verbatim

### 1.1 The sweep and the disposition table (GATE0_RESEARCH_PROTOCOL A-i…A-v)

Re-executed against the 745-node cache. **Every count reproduces exactly:**

```
nodes in cache 745 | sprite 110
SPR0POS|SPRxPOS|SPRPOS 13   SPR.{0,2}POS 14   SPRxPT|SPR0PTH|SPRPT 10   SPR.{0,2}PT 11
SPR.{0,2}CTL 14   SPR.{0,2}DATA 8   SPR.{0,2}DATB 8   SPREN 3
VSTART 15   VSTOP 12   HSTART 14   attach 26
```

Stronger checks, all passing:

- **A-ii, exhaustive.** `diff` of the record's 110 dispositioned nodes against the actual `grep -lai sprite` output: **IDENTICAL**. Not a sample — the set. 48 USED + 62 CONSULTED = 110.
- **The union claim.** The record asserts five register-name nodes and nine "attach" nodes fall outside the sprite-110. Set difference returns exactly `node0070 node0071 node0083 node0084 node0285` and exactly `node0006 node00D7 node00E7 node00F2 node01AB node0211 node0227 node022F node024A`. Exact.
- **A-iii closure.** Extracted every `href` to a `nodeXXXX.html` across the corpus: 743 referenced, **0 missing from cache**. The inherited closure claim holds under my own diff, not just by reference to R0409.
- **A-i probe for unswept terms.** I swept four patterns the record did not (`comparator`, `power up`/`power-up`/`power on`, `automatic mode`, `SPRHDAT`). Everything outside the union is ECS BEAMCON0, two indices, AUTOCONFIG, the keyboard/disk connectors and audio's automatic mode. **The union genuinely covers the release's decision surface.**

This is the most rigorous Gate 0 record in the repository, and it is rigorous in the checkable sense the protocol demands, not the rhetorical one.

### 1.2 The state machine against node00C8 / node00BD / node00C2 / node0040

Every load-bearing sentence checked verbatim. node00C8 supplies, in order: "the pointers write these words into SPRxPOS and SPRxCTL"; "Writing into the SPRxCTL register disabled the sprite"; "wait until the vertical beam counter value is the same as the data in the VSTART (Y value) part of SPRxPOS"; "The first word is stored in SPRxDATA and the second word in SPRxDATB"; "If the count of VSTOP - VSTART equals zero, no sprite output occurs. The next data word pair will be fetched, but it will not be stored into the sprite data registers. It will instead become the next pair of data words for SPRxPOS and SPRxCTL"; and "The fetch and store for each horizontal scan line occurs during a horizontal blanking interval." node0040 supplies "Writing to the A buffer enables (arms) the sprite. Writing to the SPRxCTL register disables the sprite." node00BD supplies the VSTOP→control-pair rule and "If the VSTART value ... is lower than the current beam position, this sprite will not be reused in this display field."

**CC-20 rev 2's central claim is correct and correctly attributed:** node00C8's comparisons are beam comparisons in the manual's own words. Fetch-driven sequencing (Alternative B) has no textual basis; beam-driven does.

I transcribed Decision 2's state machine literally into a simulator and walked it. Results:

| walk | result | expected |
|---|---|---|
| spaceship (node00BD `$6D60,$7200`) | DATA lines 109–113 (5), **14 words**, ends WAIT_VSTART | 2+10+2 = 14 ✓ |
| node00C4's two-usage list | DATA lines 109–113 **and 128–140**, **42 words** | VSTART2 $80=128, VSTOP2 $8D=141, 13 pairs ✓ |
| zero-height VSTOP==VSTART | **0 data lines**, 4 words, pair became control | node00C8 verbatim ✓ |
| null sprite (one zero longword) | quiet all field, 2 words | ✓ |
| full theft (lores $18 BPU 4) | 0 data, POS/CTL **unchanged**, ends WAIT_VSTART, quiet | design group 7 ✓ |
| half theft (lores $30 BPU 1, $37) | leaves ACTIVE at VSTOP, POS=`$1FF8` sheared, CTL stale `$7200`, 8 words | design group 7 ✓ (see N-1) |

The reuse walk is the strongest single confirmation: the manual's second structure has exactly 13 descriptor pairs and VSTOP−VSTART = 141−128 = 13. The model reproduces the manual's own listing word-for-word without tuning.

### 1.3 The slot map against the frozen grid

`am_chipset_slot_class` returns SPRITE for odd `cck` in `[$18,$37]`. Enumerated: `$19 $1B $1D $1F $21 $23 $25 $27 $29 $2B $2D $2F $31 $33 $35 $37`. The ADR's closed form `A = $19+4n`, `B = $1B+4n`, n=0..7 produces the identical set, 16 for 16. **F-1 is repaired and the repair is exact.**

### 1.4 The steal derivation — re-derived, not trusted

I transcribed `bpl_ddf_window` and `bpl_tick`'s cell/plane gate from the frozen source and enumerated claimed odd cells independently. Confirming first that at DDFSTRT $30 lores the odd cells are `$31=P4, $33=P2, $35=P3, $37=P1` exactly as Decision 5 states, **all twelve rows of the design's table reproduce**:

- lores $30: BPU1 `$37`→7B; BPU2 `+$33`→6B; BPU3 `+$35`→7 full; BPU4 `+$31`→6 full; BPU 5/6 add even cells only.
- lores $18: BPU1 `$1F,$27,$2F,$37`→1,3,5,7 B; BPU2 `+$1B,$23,$2B,$33`→all eight lose B; BPU3 `+$1D,$25,$2D,$35`→1,3,5,7 full; BPU4 `+$19,$21,$29,$31`→whole region.
- hires $30: BPU1 `$33,$37`→6,7 B; BPU≥2 `+$31,$35`→6,7 full.
- hires $18: BPU1 every `4k+$1B`→all eight lose B; BPU≥2 every odd cell→whole region.

**SRC-1's discharge is sound.** node0089's "DDFSTRT = $0030 ... will disable sprite 7" is true unqualified at every depth (plane 1 always takes `$37`), and node012B's "one or more of the highest-numbered sprites, especially with scrolling" is the general law the BPU parameterisation produces. B-iii is honoured: node0088's NOTE is correctly treated as non-discriminating and explicitly not counted.

The clamp corollary is right: `$18` is exactly the sprite region's first slot, so refresh/disk/audio are structurally unreachable by any DDF program.

### 1.5 CC-21 — the field restart, and what the sources actually say

**The ADR's honesty here is verified and is the right call.** I read node00BE and node00C0 in full. node00BE step 4 says only "For each subsequent display field, during the vertical blanking interval, rewrite the sprite pointers"; node00C0 says only "you must rewrite the contents of the sprite pointers during each vertical blanking interval." **Neither states a restart line.** F-3's finding was correct, and CC-21 is properly numbered as a convention over silence rather than dressed as sourced.

The demonstration re-derived from the frozen `cop_tick` (restart at hpos 0/vpos 0; one word per CPU-eligible even slot; `bpl_claimed` is 0 all of line 0 because the vertical window is shut):

```
MOVE  1 BPL1PTH $02   MOVE  3 SPR0PTH $0A   ...   MOVE 17 SPR7PTH $42
MOVE  2 BPL1PTL $06   MOVE  4 SPR0PTL $0E   ...   MOVE 18 SPR7PTL $46   (4*18-2 = 70 = $46)
```

**hpos $46 exact.** And the rejected rival, slot by slot:

```
sprite 0 $19/$1B  PTH@$0A PTL@$0E  fresh
sprite 1 $1D/$1F  PTH@$12 PTL@$16  fresh
sprite 2 $21/$23  PTH@$1A PTL@$1E  fresh
sprite 3 $25/$27  PTH@$22 PTL@$26  HALF-UPDATED at slot A
sprite 4 $29/$2B  PTH@$2A PTL@$2E  half/stale
sprite 5 $2D/$2F  PTH@$32 PTL@$36  FULLY STALE
sprite 6 $31/$33  PTH@$3A PTL@$3E  FULLY STALE
sprite 7 $35/$37  PTH@$42 PTL@$46  FULLY STALE
                                    -> 5 of 8
```

**Five of eight, and the same five (3,4,5,6,7).** The stale-pointer argument for CC-21 over (0,0) is decisive and independently confirmed.

### 1.6 Registers, encodings, reset

node0060 transcribed: `$120-$13E` the eight PTH/PTL pairs (W, A), `$140-$17E` POS/CTL/DATA/DATB stride 8 — **48 registers, every one W**. node003F's bit table matches F-SP3 exactly, and **SRC-3 is real**: App A prints "06-04 X Not used" with **no row for bit 3**, while ch. 4 prints "6-3 make zero". Storing the raw word makes the model indifferent — the right refusal to choose. node0041's 18-bit/bit-0-ignored shape matches `AM_CHIPSET_BPL_PT_MASK = $0007FFFE` (bits 18:1). node00B2/node00B3 confirm F-SP10's arithmetic: 109 = 65+44, HSTART 192 = 128+64 with SH8-1 = `$60`, SH0 = 0.

CC-19: I ran the reset sweep the record did not (`power up|power-up|power on`) — eight nodes outside the union, all keyboard, disk connector and AUTOCONFIG. **The AHRM is genuinely silent on custom-register reset state**; node0171 is silent; node00C2's "An uninitialized sprite could cause spurious sprite video" is the correct adjacent statement (A-v satisfied). CC-19 is justified.

---

## 2. Internal coherence — do the three documents specify one machine?

Substantively **yes**: the state table, slot formula, gate semantics, steal table and worked checks agree word for word across ADR Decision 2, design §§1–5 and the research findings. The slot map has one spelling in both documents. Two coherence defects, both narrow (N-2, N-5 below).

---

## 3. Boundary discipline (§14–§16)

- **§15.6 State Ownership.** Clean. Seven scalars × 8 = 56 fields, all in `am_chipset_t`, chipset-owned; Denise named in advance as a **reader, never a second owner**. The chip-column rule (C-13) is correctly grounded: node0060 marks SPRxDATA/DATB column **D**, exactly as it marks BPL1DAT/BPL2DAT column D, and node00CF's "They are the holding registers for the data obtained by DMA cycles" is verbatim. The BPLxDAT precedent is exact, not analogical.
- **§16.3 No Hidden Coupling / §16.4 ordering.** The `bpl_tick` → `spr_tick` dependency is declared as a constraint with its mechanism (`bpl_claimed` must describe *this* colour clock). The claim that `cop_tick`'s relative position is free is **structurally true**: `AM_SLOT_CPU_ELIGIBLE(cck)` is `(cck & 1) == 0`, sprite slots are all odd, so within one `am_chipset_tick` call at a fixed hpos the two engines can never both act. No accidental ordering is relied on.
- **§14.2/§14.3 Layer / No Leakage.** Verified structurally: `am_memory.c` delegates via `am_chipset_custom_decode(masked & $01FE, ...)`, a generic offset call. The 48 new rows live entirely inside the chipset; **no memory-router edit is required**, and the D4a dividend claim is real. `am_bus.c` is untouched because sprite slots were never CPU-eligible — Decision 4's "structural, unlike R0411" is accurate.
- **§16.2 Component Isolation.** The file-size trend is named honestly rather than acted on. Correct under Smallest Correct Change (§6.5).
- **§17.6.** Accuracy classification present and, in my judgement, correctly assigned — except that "State machine: behaviorally sourced (node00C8 verbatim)" should carry CC-21 and CC-20's conditional status alongside it (see N-1).

**No boundary is breached.** The only boundary *question* is the one C-15 already names: sprite DMA has no bus-trace representation and cannot borrow `steal_wait`.

**Not a finding, stated to forestall one:** `releases/R0412_Sprite_DMA/specs/` is empty. That is correct at Gate 2 — R0411's own `specs/copper_implementation.md` header declares its authority as "ADR-0027 (Accepted subject to ratification, rev 2 + condition pass)", i.e. the implementation spec is written *after* Gate 2. R0412 is not missing a Gate 1 artifact.

---

## 4. Completeness of the disclosed conventions

| item | trigger | owner | verdict |
|---|---|---|---|
| I-9 | hardware evidence / legible Fig 6-9 re-read | milestone release flow | complete |
| CC-19 | hardware evidence | milestone release flow | complete |
| CC-20 rev 2 | **absent** | **absent** | **incomplete (N-3)** |
| CC-21 | AHRM silence → hardware evidence or a primary statement | **absent** | **incomplete (N-3)** |
| SRC-3 | a bit-3 consumer | milestone release flow (research record) | complete |
| C-15, C-12, F-SP11 | named | named per deferral | complete |

I-9 correctly inherits SRC-1's residual; that migration is the right bookkeeping, since every "which sprite" answer rests on the assignment I-9 supplies.

---

## 5. The eleven notes

**N-1 — CC-20's invariant is conditional, and the condition is stated nowhere.** The ADR asserts, in bold: *"every channel always reaches its VSTOP transition and leaves ACTIVE under theft."* This is not a property of the state machine. It is a property of the state machine **plus the fact that bitplane theft is gated by the vertical display window** — `bpl_tick`'s `gate_open` includes `bpl_vertical_open`, so slots are only stolen while the window is open, and node00B3 fixes the manual's own window at lines 44–243. CC-21 puts the control fetch on **line 1**, structurally above that window, so the control pair always loads intact and VSTOP is always real. My walk confirms the good case (leaves ACTIVE at VSTOP, POS sheared to `$1FF8`, CTL stale `$7200`, 8 of 14 words read, then quiet).

Force the window open from line 0 (`DIWSTRT` vertical start is an 8-bit field; 0 and 1 are legal) and the invariant fails: the line-1 control fetch is denied at slot B, CTL stays at its reset `$0000`, VSTOP = 0, the beam never reaches it, and the channel streams one word per line to the frame wrap — **211 data lines, ends the field ACTIVE, 288 words read.** That is rev-1's F-2(c) failure mode, still reachable in rev 3. It is bounded by CC-21 clause (1), writes no memory and denies nobody, so it is not a hazard — but it is not what the ADR says. The steal table likewise carries no vertical-window qualification anywhere, which is what makes the invariant look unconditional. **Ask:** qualify the steal table with the vertical gate, and restate CC-20's claim conditionally or add the corner as a row. Practical value at Gate 3: an implementer writing a synthetic denial test without opening the display window will hit the non-terminating case and think the engine is broken.

Minor precision inside the same passage: the design's "pointer advanced by half" is 8 words of 14, not half.

**N-2 — the rejected rival's second argument does not survive rev 3's own machine.** The ADR records against (0,0): *"the null-sprite idiom (VSTART=VSTOP=0) would match at line 0 and stream data all field."* Executed under rev-3 semantics, **the null sprite is quiet under both conventions** — 0 DATA writes, 2 words, under `0to1` and under `0,0` alike. The reason is the ADR's own rule: WAIT_VSTART evaluates at **slot A only**, and FETCH_CONTROL→WAIT_VSTART happens after **slot B**, so line 0's evaluation point has already passed when the state changes. The ADR says as much three lines later ("safe twice over: control loads at line 1, **and** VSTART 0 is below every later evaluation point") — the second protection is not CC-21's, it is slot-A evaluation's, and it applies to the rival too. This is leftover rev-1 reasoning. The stale-pointer argument alone is decisive and verified; the null-sprite clause should be corrected or deleted so a future release reopening CC-21 does not weigh a phantom. (The accurate version, if one is wanted: under (0,0) a null-sprite channel with a stale pointer re-reads *past* its zero longword, which is a stale-pointer consequence, not a VSTART one.)

**N-3 — CC-20 rev 2 carries neither owner nor trigger; CC-21 carries a trigger but no owner.** Every other residual in this release carries both. Against the standing rule that a disclosed residual without an owner and a concrete reopening trigger is an annotation, not a register row.

**N-4 — ADR-0028 has no `## Future implications` section.** The template has one; 26 of the 27 existing ADRs have one (only ADR-0019 also lacks it). The content is scattered through Consequences and Decision 6. Three forward statements are genuinely missing and belong there: (a) CC-20's *gate-off freezes the channel entirely* is precisely what will make node00BE's DMA-off vertical bar renderable when Denise arrives — Denise depends on this decision, and nothing says so; (b) C-15 names the blitter's need for "was the odd slot requested" but not the structural constraint that places on `spr_tick` now; (c) if I-9 ever inverts, the steal table **and** the CC-21 demonstration move together — they share the assignment.

**N-5 — the design document's status line is stale.** It reads "design for ADR-0028 **revision 2**" while carrying rev-3 content (C-16/C-17/C-18, the corrected steal table) against an ADR at revision 3. One line, but §11.1 makes the design an authority document.

**N-6 — citation precision.** "the null-sprite idiom (VSTART=VSTOP=0, **node00C2's** required posture)": node00C2 requires "a safe null sprite" and warns about uninitialized ones; the all-zero-longword *form* is node02D2's. Substance sourced, node attribution off by one.

**N-7 — the steal table's "sprites hit" column is a delta, and reads like a total.** "lores $18 / BPU 3 / 1,3,5,7 fully" is true, but 0,2,4,6 still lose slot B from the row above; same at "lores $30 / BPU 3 / 7 fully" (6 remains B-only). The "+" convention in the cells column signals it, the sprites column does not. Make it cumulative or label it.

**N-8 — a free corroboration the ADR declines.** C-17's "gate-off freezes the channel entirely" currently rests on `bpl_tick`'s precedent and design group 5. node00BE states outright that DMA turned off mid-display "will continue to display the line of sprite data that was most recently fetched" — the registers are not cleared. That is primary-source support for the freeze reading, and it should be cited.

**N-9 — an argument the ADR should make and doesn't.** The disclosed edge "a VSTART equal to the control-fetch line cannot match" coincides *exactly* with node00C4's own hardware restriction: at least one blank scan line between usages, "because the sprite channel needs the time during the blank line to fetch the control word describing the next usage." The convention's one visible cost is a case the hardware itself forbids. That is the strongest fidelity argument available for CC-21's evaluation point, and it is not being made.

**N-10 — F-SP14's method, not its conclusion.** The reset-value search names node0171 rather than showing a corpus sweep, which is one notch below A-i's shape. I ran the sweep; the conclusion is correct.

**N-11 — two spellings of one disposition.** The node0088 table row says it "joins F-SP12's convergent set"; F-SP12's body says it "is NOT counted." The body is right under B-iii. The row should match it.

---

## 6. What I would tell Francesco before he ratifies

**What is genuinely strong.** The three attempt-1 blockers are really repaired, and I confirmed each one by execution rather than by reading the repair: the slot formula equals the frozen grid position for position; the state machine reproduces two independent AHRM listings word-for-word, including the 13-pair reuse structure it was never tuned against; and the field-restart choice is the one that makes the manual's own `sprite_display.asm` work, with the rival breaking exactly the five channels claimed. The steal table — the part I was most prepared to find wrong, since it is derived rather than transcribed — reproduced 12 rows for 12 from the frozen bitplane patterns. SRC-1's discharge is a real resolution, not a rounding.

**Risk, and it is low.** Nothing here can hang the bus or deny another client: sprite slots are odd and `AM_SLOT_CPU_ELIGIBLE` is parity, so Decision 4's "sprites deny nobody" is structural, not hopeful. The worst reachable misbehaviour (N-1) is a channel reading stale words for one field, bounded by the frame wrap, writing nothing.

**Reversibility.** High, and worth saying explicitly. The whole release is 56 chipset-owned scalars, 48 table rows and one `spr_tick` call. CC-21 and CC-20 are one function each; if hardware evidence ever contradicts either, the steal table and the CC-21 demonstration move together with I-9 and nothing outside `am_chipset.c` moves at all.

**What I would decide differently.** Nothing structural. I would have written CC-20's invariant conditionally from the start rather than in bold (N-1), and I would have caught that the null-sprite argument stopped discriminating the moment the machine became beam-driven (N-2) — that clause is a rev-1 fossil sitting inside a rev-3 justification. Both are the same species of defect the release has otherwise been very good at policing: a claim that was true of an earlier revision surviving into a later one.

**The one inherited risk worth naming, outside this release's authority.** The entire steal table, the CC-21 demonstration and the slot map all rest on R0395's parity reading of Figure 6-9 (fixed channels on odd positions, sprites at $19–$37). That is settled project law (F-13, resolved in favour of ch. 6 and Figure 6-9 over node0048's outlier), and R0412 is right to inherit rather than reopen it. But it means the numbers I verified above are conditionally correct: correct *given* the frozen grid. If Figure 6-9 is ever re-read legibly and the region moves, this release's derived content moves wholesale. That belongs in the Future implications section N-4 asks for.

---

## Recommendation

**CONCUR WITH NOTES.** ADR-0028 revision 3 is architecturally sound, sourced to a standard the project has not previously reached, and safe to ratify. I recommend ratification **conditional on N-1, N-2, N-3, N-4 and N-5 being applied first** — five edits, all to prose and section structure, none touching a decision. N-6 through N-11 are improvements I would apply in the same pass but would not hold ratification for.

Approval authority is Francesco's; this is a recommendation, not a gate-pass.

---

**Archive path:** `releases/R0412_Sprite_DMA/docs/independent_adr0028_review.md`
(absolute: `/home/francesco/projects/Aminds/releases/R0412_Sprite_DMA/docs/independent_adr0028_review.md`)

I did not create it, per the instruction not to write repository files; the invoking session should archive this text there verbatim.

**Verification scripts** (re-runnable, in scratchpad, not in the repository):
- `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/indrev/steal.py` — slot map identity + 12-row steal table re-derivation
- `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/indrev/cc21.py` — hpos $46 and the five-of-eight rival table
- `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/indrev/sm2.py` — the six state-machine walks (N-1 and N-2 are reproduced by walks 5 and 4)