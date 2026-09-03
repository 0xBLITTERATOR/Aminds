# Gate 2 — Architecture Review (attempt 2) — R0427 / ADR-0037

**Reviewer:** Opus 5 (`gate-architecture-review`), blind and independent
— no sight of the drafting session, and no sight of attempt 1 until my
own findings on the three artifacts were formed and written down. Every
in-repo fact, every AHRM quote and every derived number below was
re-derived here, from the mirrored corpus and from the code, before
attempt 1 was opened.

**Model in force:** Opus (`claude-opus-5`), the subagent's ordinary
frontmatter default. The Machine Timing design-phase override does NOT
apply — this is the **Custom Chipset** milestone and that phase closed
2026-08-24 (`CLAUDE.md`, and the override section says so itself).
**No fallback observed.**

**Effort, stated rather than assumed (§7.2):** I read both settings
files in force. `/home/francesco/projects/Aminds/.claude/settings.json`
carries a `permissions` block and nothing else — no model pin, exactly
as the Gate 0 record states. `~/.claude/settings.json` carries
`"model": "opus"`, `"agentPushNotifEnabled": true` and a `permissions`
block. **Neither file carries an `effortLevel` key**, so `CLAUDE.md`'s
statement that the user file "already forces `effortLevel: max`
globally" is not true of the file as it now stands. Recorded, not
worked around; the session cannot observe its own effort level, so this
review states the configuration it read rather than claiming a level.
(Attempt 1 recorded the same discrepancy. It is now a standing
documentation defect in `CLAUDE.md`, not a one-off — see Observations.)

**Date:** 2026-09-03. **Artifacts reviewed at HEAD `903a1a9`:**
`docs/adr/0037-denise-playfield.md` (ADR-0037, Proposed);
`releases/R0427_Denise_Playfield/docs/research_gate0.md`;
`releases/R0427_Denise_Playfield/R0427_Denise_Playfield.md`.
**Prior attempt:** `releases/R0427_Denise_Playfield/docs/gate2_review_attempt1.md`
(FAIL with bounded remediation; B1–B4, C1–C8; publication boundary
decided, option (b)).

**Verdict: FAIL with bounded remediation.** Two blockers, five
conditions. As at attempt 1, **nothing here asks for a redesign**: the
serializer, the delay tap, the latency rendering, the four colour
rules, the window derivation, the two-site load trigger, the engine
placement and the Display Representation's shape are right, and I
verified each of them independently rather than accepting attempt 1's
endorsement of them. Both blockers are the same species as attempt 1's
B2 and B4 — an oracle derived from the wrong layer of a source, and a
blast radius enumerated rather than swept — and one of them (B1 here)
is attempt 1's B4 still open on its hires half.

Gate 0's escalation finding is not re-litigated; it is confirmed by
reading the code. Nothing in `src/machine/am_chipset.c` produces a
pixel, no participant runs faster than one colour clock, and
`am_machine_t` has no video representation of any kind.

---

## Endorsed — verified independently, preserve verbatim through remediation

- **D3's serializer, as now written, traced through a lores word, a
  hires word and a reload — correct, and the sixteenth pixel is
  fixed.** Lores: a load at colour clock `w` sets `den_sr_left = 16`;
  Case A fires at q = 0 and q = 2 only, so the word yields two lores
  pixels per colour clock and lasts exactly 8 CCK — the lores fetch
  unit's own length, so consecutive units abut with no gap and no dry
  period. The sixteenth pixel's first period is `w+7, q=2` (which takes
  `den_sr_left` to 0) and its **second period is `w+7, q=3`, Case B, the
  held latch** — the exact period attempt 1's B3 showed the Gate 1
  wording dropped. The reload arrives at `w+8, q=0` (unit `u+8` lands
  plane 1 at `u+15 = w+8`), so `den_out` is never stale. Hires: every q
  is Case A, 16 periods = 4 CCK = the hires unit, reload at `w+4, q=0`,
  sixteenth pixel at `w+3, q=3`. The held latch also keeps
  `den_sr_left` even at every colour-clock boundary in lores, so a load
  can never arrive mid-pixel — the design is closed under its own
  trigger sites.
- **The delay tap, in both resolutions, against Figure 3-24 and
  node0088.** I opened `node02D0.gif` myself: "Data Fetch 21 words",
  "Display Window 320 bits (20 words)", "This data is displayed if
  scroll=0" against the right-hand 20 words, "if scroll=15" against a
  window shifted left, "As delay is added, onscreen display shifts this
  direction" (rightward). The tap `6 + 2·d` reproduces both endpoints.
  It is always even, so in lores the tapped bit is constant across each
  (even, odd) period pair and pixels stay on the grid instead of
  smearing by one period; each unit of `d` is one lores pixel. In hires
  each unit of `d` is two hires periods, which is node0088's *"In high
  resolution mode, scrolling is in increments of 2 pixels"* falling out
  of the same constant rather than being a special case. Max tap
  `6 + 30 = 36`, inside the `u64`. This remains the ADR's best decision
  and the rejection of a load queue is right on §7.3-2 and §7.2 both.
- **F-DN7's arithmetic, re-derived against the frozen tables and the
  code.** `k_bpl_cell_plane_lores[8] = {0,4,6,2,0,3,5,1}` and
  `k_bpl_cell_plane_hires[4] = {4,2,3,1}` (`am_chipset.c:2931-2932`),
  indexed by `cell = (hpos - w.start) & (unit-1)` (`:3161`) — plane 1
  lands at `u+7` (lores) and `u+3` (hires). Serializing from period `4w`
  with a 6-period tap gives `4u+34 = ` CCK `u+8.5` and `4u+18 = ` CCK
  `u+4.5`, which are node0072's own two fractions (`$81/2 − 8.5 = $38`,
  `$81/2 − 4.5 = $3C`, read verbatim in the corpus). The equal 1.5-CCK
  post-landing latency is correctly carried as a **labelled inference**
  with its own trigger (C-DN10), not as a transcription. Also verified
  from the manual's own relation `DDFSTRT = DDFSTOP − 4·(word count − 2)`
  for hires that `$3C/$D4` is 40 words = 640 pixels, and that
  `bpl_ddf_window`'s hires `stop + unit` extension (`am_chipset.c:3041`)
  is what produces those 40 units — so D8's "640 hires pixels" premise
  holds.
- **The line-boundary bookkeeping (C2's repair), on PAL, on NTSC and
  across the frame wrap.** Verified against the actual tick order:
  `enter_one_cck` ticks the timing **first** and then the chipset
  (`am_bus.c:42-46`), so at `hpos == 0` the timing already shows the new
  line. Publishing `den_done_units := den_units` (counted, never
  queried) and `den_done_vpos := den_line_vpos` (latched at that line's
  start) is exactly right: it gives 908 on a 227-CCK line and 912 on
  NTSC's odd-vpos long line (`current_line_length`, `am_timing.c:31-36`)
  without ever asking the timing for a length it would answer for the
  wrong line, and it publishes the last line of a frame under its own
  number rather than the new frame's 0. `den_units = 4·hpos + q` is
  bounded by 912 and indexes `[912]` exactly. The PAL tail (entries
  908–911) is stale-but-unread because `den_done_units` bounds every
  consumer, and determinism is unaffected because both instances of a
  memcmp pair carry the same tail.
- **D4's four rules, against the tables.** Dual playfield against
  node007A read in full (Tables 3-10/3-11 lores, 3-12 hires; 000
  "Transparent mode"; PF2 001–111 → COLOR9–COLOR15) and node007B
  (PF2PRI bit 6): `pf1 = b1|b3≪1|b5≪2`, `pf2 = b2|b4≪1|b6≪2`, front
  then back then COLOR00, and `+8` for PF2 — all correct, including
  Figure 3-12's background-shows-through legend. HAM against node008F's
  four activation conditions and its four 6-5 cases and Table 3-19:
  `ctrl = b6≪1|b5`, `01`→blue, `10`→red, `11`→green, masks `$FF0` /
  `$0FF` / `$F0F` each exactly right for node0067's 11-8/7-4/3-0
  layout. EHB against node0098: `color[code & 31]` masks plane 6 out of
  the index ("selected by the first five bitplanes"), and I expanded
  `(rgb >> 1) & $777` — it is exactly `((R>>1)<<8)|((G>>1)<<4)|(B>>1)`,
  per-component halving with the two cross-component bleed bits masked
  off. The precedence (dual → HAM → EHB → normal) is what node008F's
  own conditions require.
- **D6's placement, against the code and against ADR-0036.** The order
  in `am_chipset_tick` is `aud, dsk, ser, bpl, cop, spr, blt,
  derive_ipl` (`am_chipset.c:6207-6300`). Placing `den_tick` between
  `spr_tick` and `blt_tick` keeps ADR-0036 D6's "`blt_tick` last"
  literally true. I read `tests/check_blitter_structure.sh` rather than
  the claim: check (1) greps
  `(aud_tick|dsk_tick|ser_tick|bpl_tick|cop_tick|spr_tick|blt_tick)\(chipset`
  and compares against a fixed eight-line list, so `den_tick` is
  invisible to it and the frozen guard neither fails nor needs amending
  — and the coverage note (C5) that says so, plus
  `check_denise_structure.sh` asserting `den_tick`'s own position, is
  the correct §6.5 answer. The §16.4 both-halves treatment, including
  the R0428 constraint recorded before it exists, is the discipline
  ADR-0029 D7 and ADR-0036 D6 set.
- **The two `den_load` sites, and the load's timing.** `bpl_tick`'s
  plane-1 landing is a single unambiguous point
  (`am_chipset.c:3187`, inside `if (plane != 0u && plane <= bpu)`), and
  plane 1 being the last cell of every unit in both frozen tables is
  precisely node0023's *"indicating the completion of all bitplanes for
  that word"* — so copying all six latches at that instant is sourced,
  not convenient. `cop_execute` dispatches its MOVE synchronously inside
  `cop_tick`, which runs before `den_tick`; a CPU write lands outside
  the tick. C-DN1's asymmetry is therefore structural, not stipulated.
- **The window derivation.** `bpl_vertical_open` (`am_chipset.c:3063`)
  already computes VSTART/VSTOP with V8 = ¬V7, so D8's "one spelling"
  obligation is discharged by *calling the existing helper* and the
  licensed refactor is not needed at all. `p = 2·hpos + (q ≥ 2)` puts
  DDFSTRT `$38`'s first pixel at `p = 129 = ` HSTART `$81`, and
  `HSTOP = $C1 + 256 = 449` closes at 448 — the standard window falls
  out of the mechanism. I confirmed `$F4C1 → VSTOP 244` and
  `$2CC1 → VSTOP 300` independently, and the code's own comment
  (`am_chipset.c:3058-3060`) states both.
- **D5's colour-plus-planar-code retention, and the publication
  boundary's substance.** node015C's *"Collision detection depends only
  on the actual bits present in the odd-numbered or even-numbered
  bitplanes"* is verbatim; CLXDAT's bits name only playfield-pair and
  sprite-pair overlaps and none depends on which object won priority;
  COLORxx and BPLxDAT are write-only and the 8362 has no DENISEID. The
  facts §18.3 asked to be verified are verified. I confirm option (b) —
  see "The publication boundary" below, where I also dissent from two of
  the supporting sentences without disturbing the decision.
- **Gate 0's Family-A completeness, reproduced mechanically.** I re-ran
  the record's pattern over the 745 mirrored nodes (I counted the nodes:
  745 `node*.html`). Case-insensitively, matching each file's text
  layer, I get **271 nodes** — the record's number, and its set. The
  case-sensitive run returns 252–257 depending on stripping, a strict
  subset, which is why C6's `-i` annotation was needed and is now
  present. Quote fidelity is high: I re-checked sixteen quotations
  mechanically across node0023, 0027, 0067, 0068, 0076, 0088, 007A,
  007B, 008B, 008F, 0097, 0098, 012B, 015C and found every one
  verbatim, including the whole of node008F's four HAM bullets and
  node012B's Figures 6-11/6-12 cell drawings.
- **A new ADR is genuinely required, and ADR-0037 is the right
  vehicle** (§7.5, stated as a conclusion rather than assumed). R0427
  creates a state class the machine has never had — a representation
  whose shape binds a layer that does not exist yet — a participant that
  emits four values per colour clock, a first cross-engine call from the
  fetch engine into another component, and a boundary decision assigned
  here by a ratified planning document. The threshold is met several
  times over. The amendments the ADR declares are correctly scoped
  (with the F-SP11 exception at C2 below), and its refusal to amend
  ADR-0036 is correct — I verified it against the structural check
  itself.

---

## Blockers

### B1 — Gate 4 obligation 1's hires oracle is derived from the listing's *comments*, not its *code*; every clause of the derived property is false

Attempt 1's B4 asked for the hires expectation to be "restated as a
property derived from the listing's own arithmetic". The revision
supplies one:

> "the fill writes 400 memory lines of 80 bytes, memory line k being
> twenty copies of the 32-bit CHARLIST entry k mod 8; with BPL1MOD = 80
> the pointer advances 160 bytes per displayed line, so displayed line j
> (from line 44) shows memory line 2j + 1 — the glyph's odd rows 1, 3,
> 5, 7 only, repeating every 4 displayed lines, twenty 32-pixel glyphs
> across 640 hires pixels"

node02CD's fill loop is:

```
        MOVE.W  #400,d1         ; Write 400 lines of data
        MOVE.W  #20,d0          ; Write 20 long words per line
L1:     MOVE.L  (a2),(a1)+
        DBRA    d0,L1
        MOVE.W  #20,d0
        ADDQ.L  #4,a2
        CMPI.L  #$FFFFFFFF,(a2)
        BNE     L2
        LEA     CHARLIST(pc),a2
L2:     DBRA    d1,L1
```

`DBRA` decrements **then** tests for −1, so `#20` runs the body **21**
times and `#400` runs the outer loop **401** times. The memory image is
therefore **401 blocks of 21 long words = 84 bytes each**, not 400 lines
of 80. Consequences, all of them fatal to the stated property:

- A displayed line's 80-byte window does not coincide with a block. Line
  `j` starts at byte `80 + 160j`; since `160 mod 84 = 76 ≡ −8`, the
  offset into the block moves two long words left every line and the
  block index advances by one or two. Displayed line 0 reads bytes
  80–159: **one** long word of CHARLIST entry 0 followed by **19** of
  entry 1. "Twenty 32-pixel glyphs" of one row is false on the first
  line and on most lines.
- "Memory line 2j + 1", "odd rows 1, 3, 5, 7 only" and "repeating every
  4 displayed lines" all rest on the 80-byte premise and fall with it.
  The true pattern's period is the lcm of the 8-entry cycle and the
  21-long-word block, not 4 lines.

The ADR itself demonstrates that it knows this instruction: the HAM
oracle correctly observes that node02D1's `MOVE.W #32 / DBRA` loop
"also writes $1C0". The same reading was simply not applied to the two
fill loops. This is A2's own failure mode — the survey-by-text-layer
error the Gate 0 protocol names — appearing one layer down: the property
was derived from the listing's *comments* ("Write 400 lines of data",
"Write 20 long words per line"), which the listing's *code* contradicts.

Why this is a blocker and not a condition: a Gate 4 obligation is the
oracle a Gate 4 pass certifies the implementation against (§34.10,
validation integrity). A wrong oracle has exactly two outcomes — a test
that fails and is then argued away, or an implementation bent to match
it. The CPU model decodes `DBRA` (`AM_CPU_OPCODE_DBRA_MASK`,
`am_cpu.h:19151`), so the listing can genuinely be run and the 84-byte
blocks are not hypothetical.

**Remediation (bounded).** Either

(a) re-derive the property from the code as written — 401 blocks of 21
long words; displayed line `j` begins at byte `80 + 160j`, i.e. offset
`(80 + 160j) mod 84` into block `⌊(80 + 160j)/84⌋`, whose CHARLIST entry
is `block mod 8`; each displayed line generally shows two adjacent glyph
rows with the boundary moving two long words left per line — and state
the resulting expectation in those terms; or

(b) keep the clean image and **record the substitution**: the harness
fills 400 memory lines of 80 bytes as the listing's comments intend,
declared in R0426 D11.1's style, with the reason named — the AHRM
listing's `DBRA` off-by-one, a Family-B outlier between a listing's code
and its own comment, which the record should carry in its outlier table.

Either way, state which layer of the source the oracle follows. The
same `DBRA` reading should be applied to the lores and HAM fills while
the correction is made (both write one long word more than their
comments claim; neither changes its oracle, because both fills are
uniform — see Observations).

### B2 — D8's "exhaustive" bounds sweep only one of the two claim families D2 opens; `$102`/`$104` becoming live falsifies a headline assertion in `test_bitplane_dma.c` and four further in-code claims

D2 opens **two** families of newly-claimed offsets: COLOR00–31 at
`$180–$1BE`, and BPLCON1/BPLCON2 at `$102`/`$104`. The revision sweeps
the first — "Blast radius of $180 becoming live, swept not enumerated" —
and the four test sites it names are, I confirm by my own sweep of
`src/`, `include/`, `tests/` and `tools/`, complete for that family:
no other test probes `$0180`, and no other `CLASS_NONE` assertion in the
suite uses an offset R0427 claims (the others are `$01F8`, `$008C`,
`$0083`, `$00AC`, `$00DC`, all outside).

The second family was not swept at all. It has a live site:

**`tests/machine/test_bitplane_dma.c:103-104, 1602-1606`**

```c
#define REG_BPLCON1   0x00DFF102u   /* NOT claimed - Denise's (D1) */
#define REG_BPLCON2   0x00DFF104u   /* NOT claimed - Denise's (D1) */
...
    CHECK(bus_write16(&m, REG_BPLCON1, 0x1234u) == AM_OK
              && bus_write16(&m, REG_BPLCON2, 0x5678u) == AM_OK,
          "*** BPLCON1 $102 and BPLCON2 $104 are NOT claimed (D1: chip column D, "
          "Denise's) - the writes are the window's placeholder and store nothing, "
          "which is why there is no field here to inspect");
```

After D2 both writes still return `AM_OK`, so the assertion **passes**
while every word of its `***`-flagged sentence has become false. That is
the same silent rot B2 caught in `test_machine_interrupts.c` and
`test_copper.c`, in the family nobody looked at, and it is the standing
blast-radius rule's own subject: sweep the repository for the affected
values and disposition every hit, never enumerate from knowledge.

Four further in-code claims in the same radius are also unlisted, and
D8's list of stale comments names only two:

| site | text that becomes false |
|---|---|
| `src/machine/am_chipset.c:2068-2070` | "The four Denise-marked columns are absent for the reason BPLCON1/2 are … CLXCON, CLXDAT and BPLCON2's sprite fields … keep the window's placeholder until the display release decides them" |
| `include/aminds/am_chipset.h:223-224` | "A pure-Denise CONTROL register with no Agnus writer (BPLCON1/2, CLXCON/CLXDAT) stays absent, as BPLCON1/2 have been since R0410" |
| `include/aminds/am_chipset.h:1205` | the DIW horizontal halves "are stored-not-consumed until Denise" |
| `include/aminds/am_chipset.h:1312` | "NOT CONSUMED until Denise, and named as such (C-12 …)" |

and three more that are scope statements rather than register claims,
listed so the decision to leave them is a decision:
`src/machine/am_chipset.c:2888` and `:3559` ("There is no Denise, so
nothing here produces a pixel"), `include/aminds/am_chipset.h:33` and
`:52` ("no Denise: the observables are the arbiter, the registers and
the latches" — the sentence ADR-0037's own Context quotes), and
`tests/machine/test_bitplane_dma.c:18` ("There is no Denise …").

D8 declares its bounds "exhaustive" and forbids changes outside them, so
under §11.1 Gate 3 cannot repair these without a rule-14 deviation; and
leaving them is the erratum this project committed at `8c697c8`,
repeated at larger scale. That combination is what makes this a blocker
rather than a condition: the bound as written forces the wrong outcome
either way.

**Remediation (bounded).** Extend D2's blast-radius paragraph and D8's
bounds to the `$102`/`$104` family; add `test_bitplane_dma.c`'s two
`#define`s and its `***` assertion as a fifth witness site with its
disposition (it becomes a *positive* assertion — writes land in
`bplcon1`/`bplcon2`); disposition each of the four false register claims
above (reword) and each of the three scope statements (reword or
explicitly leave, with the reason); and restate obligation 11 to name
five witness sites, not four. Then state, once, that the sweep covered
both families — the ADR currently says so for one.

---

## Conditions (apply before ratification; none requires a further re-attempt)

- **C1 — the reserved-block parenthetical is wrong, and it contradicts
  the repository's own precedent it cites.** D2 and D8 call `$DFF1F6`
  "the reserved block **$1F0–$1FE**". node0060's terminal rows are
  `RESERVED 1110X`, `RESERVED 1111X`, `NO-OP(NULL) 1FE` — which
  `test_agnus_skeleton.c:1084-1092` (R0416, the release that established
  this convention) already reads correctly: *"node0060's address table
  lists 244 of the window's 256 even offsets, and the twelve it never
  lists are **$1E6-$1FC** … `$1FE` is NOT among them; it is listed, as
  NO-OP(NULL)."* I re-read node0060 and confirm R0416's reading. The
  witness offset chosen is right; the parenthetical is wrong at both
  ends and, as written, would put `$1FE` — an offset the manual
  *does* list — inside the reserved block. Correct it to `$1E6–$1FC` and
  keep the R0416 sentence's distinction. (The error originates in
  attempt 1's own remediation wording, which wrote "$1F0-$1FE"; it was
  faithfully carried. Flagging it here so it stops.)
- **C2 — R0427 discharges no element of F-SP11; the Amends line and
  D8's ADR-annotation instruction would write a false sentence into a
  frozen ADR.** The ADR says it amends "ADR-0028 D6 (the F-SP11 deferral
  list: its first element, the playfield serializer with colours, is
  discharged here)", and D8 instructs Gate 3 to annotate ADR-0028 with
  "F-SP11 first element discharged". ADR-0028 D6's list reads: *"serial
  output and all video semantics (Denise release); the DMA-off vertical
  bar; the blitter's use of open odd slots (blitter release); collision
  and priority registers."* Every element is **sprite**-side; the
  playfield serializer is not on it, and after R0427 the list is
  unchanged. What R0427 honours is the *partial order* recorded in the
  live register (`CUSTOM_CHIPSET_MILESTONE_STATE.md:434`) — and the Gate
  0 record states this correctly ("F-SP11 partial order — honoured").
  Restate the Amends line and D8's annotation as "F-SP11's partial order
  honoured; no element discharged; R0428 discharges the first", so the
  annotation Gate 3 writes into ADR-0028 is true.
- **C3 — D5's decision stands; two of its supporting sentences do not.**
  (i) *"Annex A.1's own admission criterion — the work that leaves the
  authoritative domain 'carries no machine-visible feedback' — is not
  met by colour application in a machine with HAM, because HAM makes
  colour feed back into colour."* HAM's feedback is colour → colour and
  is never readable by software; A.1's criterion is about
  **machine-visible** feedback specifically, and colour application does
  not violate it. As written the sentence misreads the annex it cites.
  (ii) *"a planar work item plus a palette change-list does not
  determine the picture"* is true, but not for the reason given — a
  within-line sequential dependency is computable by a colour worker
  that walks the line. What actually defeats it is **C-DN2**: the HAM
  hold is never reset and carries **across lines**, so line *N*'s
  colours depend on line *N−1*'s last emitted colour and a *per-line*
  work item of the shape A.1 specifies (bitplane data, palette change
  list, sprite state) is not independently rasterizable at all. State
  that, and let the decisive reason stand where it belongs: §19.3
  ("Video output must originate from the recreated Denise behavior"),
  §14.3 ("The recreated machine defines behavior. The platform adapts")
  and §7.2 — option (a) requires Denise's colour path to exist twice,
  once outside the authoritative domain. That argument needs no help
  from a misread annex criterion, and it is the one I confirm below.
- **C4 — an A-iv-quater residual survives the B1 repair, and it should
  be recorded as a deviation rather than presented as a disposition.**
  The repair is otherwise complete and I verified it mechanically: the
  Hard_Pics inventory is **nineteen** nodes and the record's list of
  nineteen matches mine node for node; `node02E2` is `Hard_Pics/7-2.pic`
  and I opened the image — two hands, the left's fingers labelled PF1
  and PF2 under "Playfields", the right's four labelled SP01/SP23/SP45/
  SP67 under "Sprite Groups", interleaved between "In front (higher
  priority)" and "Behind" — exactly as the record now describes it; the
  truncation mechanism (`head -12` read as the corpus's extent) is
  recorded. But the rule's own words are *"for every node dispositioned
  USED, extract its outbound links, and disposition every figure node
  among them by **opening the image**"*, and three figure nodes reachable
  from nodes this record dispositions USED are still unopened here:
  `node02D5` (4-11, from node00C5), `node02D6` (4-13, from node00C8) and
  `node02D4` (6-9, from node012B). The record hands 4-11 and 4-13 to
  R0428 and says 6-9 was opened at R0414. The materiality is low —
  node00C5 and node00C8 are USED only for R0428-owned facts recorded in
  F-DN15, and no R0427 decision rests on them — but "that is luck, not
  method" is the protocol's own answer to that argument, and the rule
  does not admit deferral. Either open the two chapter-4 figures now
  (neither image is in the session's mirror, which holds six: 02CE, 02CF, 02D0, 02D4, 02DD, 02E2)
  or record the deferral explicitly as an A-iv-quater deviation with its
  reason, in the style rule 14 requires of every other deviation.
- **C5 — the first published line after reset is short, and D8
  obligation 11 as written cannot pass.** The chipset never observes
  CCK 0: "the machine's reset ends at CCK 20"
  (`am_chipset.c:5938-5940`, the disclosed §24.3 first-frame gap that
  already suppresses the first VERTB). `den_tick` therefore first runs
  partway through line 0, and the first `den_done_units` published is
  `4 × (line length − 20)`, not 908 or 912. Obligation 11 requires that
  "on the NTSC profile the published `den_done_units` alternates
  908/912" without qualification. Say what the first published line is —
  either D3 states the partial first line as an inherited consequence of
  the reset gap, or obligation 11 excludes it explicitly — so Gate 4
  does not discover it as a failure and "fix" it by inventing a reset
  rule the corpus does not state.

---

## Observations (no action required; recorded so they are not rediscovered)

- **The lores and HAM fills carry the same `DBRA` off-by-one as B1's,
  harmlessly.** node02CC's `MOVE.W #2000 / DBRA` writes 2001 long words
  = **8,004** bytes, not 8,000; the ADR's "the listing's 8,000-byte fill
  is exactly 200 lines" is therefore approximate. The corroboration
  survives untouched because the fill is uniform and 8,004 ≥ 200 × 40.
  node02D1's six plane fills likewise write 8,004 bytes each, inside the
  8,192-byte spacing of `$21000/$23000/…`, so no plane overruns its
  neighbour. Only the hires listing's non-uniform fill is affected.
- **The HAM oracle is well-posed and checkable.** BPLCON0 `$6A00` is
  BPU = 6, HOMOD = 1, DBLPF = 0, HIRES = 0 — HAM's four conditions
  exactly. With all 32 registers black the picture is generated purely
  by the hold. The six patterns give a period-32 pixel sequence; I
  hand-checked the first two pixels (`ctrl = 01`, data 0 then 1 → `$000`
  then `$001`, the hold entering the window from the black border) and
  the independent-generator obligation is satisfiable as written.
- **The `$180` witness family's site count.** D8 says `OFF_COLOR00`
  moves "at all seven uses"; there are eleven textual uses plus the
  `#define`, at seven assertion sites. D2's own prose ("one assertion …
  six more") is the accurate count. A Gate 3 implementer grepping for
  the number will find eleven; harmless, but worth spelling as "seven
  assertion sites".
- **D4 step 2's cross-reference.** "With BPU = 5, b6 = 0 by step 3's
  masking" means **D3**'s step 3; D4 has its own step 3 (EHB). One word
  of qualification removes the ambiguity.
- **The record's F-DN9 still carries C1's contingent wording** ("planes
  5 and 6 never receive data in hires and contribute 0"). D4 step 1 is
  now correct (the limit *emerges* from the fetch pattern; Denise
  serializes all six latches); the research record was not annotated to
  match. No decision rests on it.
- **"Body text" in the sweep includes the `<title>` element.** I
  reproduce the record's 271 only when the `<head>` is not stripped;
  stripping it gives 265. The six title-only nodes are 0090, 0156, 01D3,
  01DF, 01E9, 01F1 — all dispositioned anyway, none load-bearing (node
  0156 is USED for an R0428 fact whose body does not match the pattern).
  The recorded invocation (`grep -laiE … node*.html`) *does* match the
  whole file, so the printed command and the number agree; only the
  phrase "body text" is loose.
- **`den_hold`'s reset wording.** D1 says "Never reset except at
  power-on" while D8 and C-DN6 require an explicit reset line like every
  other scalar. The model has one reset; the phrase means "not at line
  or frame boundaries". Harmless, one word from being unambiguous.
- **The COLOR mask has a stronger precedent than the one given.** D1
  justifies masking at the write by spelling economy. The better
  argument is already in the tree: `am_chipset_tick`'s POTGO note
  (`am_chipset.c:5975-5983`) rejects "dead state that splits two
  behaviourally identical machines under the determinism memcmp". An
  unmasked `$F000` in a write-only colour register is exactly that.
  `bplcon0` is stored whole (`:1143`), so storing `bplcon1`/`bplcon2`
  whole follows the older precedent; both choices are defensible, and
  the determinism argument is the one that decides the mask.
- **`bpl_tick` → `den_load` is the project's first direct cross-engine
  call.** Every other inter-engine fact in this codebase travels through
  a recorded scalar (`bpl_claimed`, `cop_claimed`, `dma_slot_taken`) —
  "the tick DECIDES and RECORDS, the arbiter READS". A direct call is
  defensible here and probably correct, because *each* BPL1DAT write
  triggers a conversion and a flag would collapse a DMA landing plus a
  same-clock Copper MOVE into one load (C-DN7 says they must not
  collapse). The ADR does not make that argument; it is worth half a
  sentence in D6, since the next engine to want a cross-call will cite
  this one.
- **The release document still lists "the DMA-off bar" in R0427's cut**
  while D9 defers node00BE's bar to R0428 and C-DN5 covers the
  playfield's own case. Documentary tension only (§30.9); Gate 0's
  finding (F-DN17) is the one that governs.
- **`CLAUDE.md`'s effort claim is now a standing defect.** Two
  consecutive Gate 2 attempts have recorded that
  `~/.claude/settings.json` carries no `effortLevel` key, against
  `CLAUDE.md`'s "already forces `effortLevel: max` globally". That is a
  bootstrap document disagreeing with the file it describes — the R0400
  failure mode. Francesco's to fix (the file is his), named here because
  the Machine Timing override section still relies on it.

---

## Boundaries touched, and how

- **§14.2 Layer Responsibility — touched, respected.** The release
  creates the Display Representation stage §21.3 names, entirely inside
  the machine layer. No HAL file gains Amiga behaviour; the only HAL
  edits are the `sizeof(am_machine_t)` figure in `src/hal/rpi4/main.c:71`
  (currently `1311496u`) and its restatement in `mmu.h:22`, which are
  size bookkeeping. D8 lists both — the R0426 D-1 precedent carried
  forward rather than rediscovered, and correctly so: the assertion
  exists precisely to make a struct growth impossible to miss.
- **§14.3 No Leakage — touched, respected, and this is the decision's
  centre.** The publication-boundary question *is* a §14.3 question:
  option (a) would let a host-side cost concern decide where Amiga video
  semantics live. Option (b) keeps the recreated Denise as the origin of
  the output, which is §19.3's own sentence.
- **§14.4 HAL Boundaries — touched at the interface only.** D5's
  accessor is the machine-side end of the future frame-submission
  boundary, and C3's lifetime contract (borrowed pointers, valid to the
  next line boundary; queue depth and copy discipline belong to the
  Platform Output ADR) is now stated. That is what makes the HAL end
  designable against something written down.
- **§15.6 State Ownership — touched, respected.** Every new element
  lives in `am_chipset_t`, whose owner is the chipset subsystem —
  §15.6's own example list names "video state" there explicitly. The
  two `den_load` sites are one spelling of one owner's entry point, and
  the structural check pins the count. §15.7 is respected: the accessor
  is `const`, recomputes nothing, participates in no execution.
- **§16.2 Component Isolation — touched, respected.** `den_tick` reads
  `bplcon0/1/2`, `diwstrt`/`diwstop`, `color[]`, `bpl_dat[]` (through
  the load) and the timing's `hpos`/`vpos`; it writes only D1's scalars;
  it touches no memory, no bus, no interrupt, so the derive block after
  it has nothing to derive from it. It is independently testable through
  the accessor with no display device in existence — which is the whole
  §34.4 argument for validating this release host-side.
- **§16.3 No Hidden Coupling — touched; the coupling is explicit but
  novel.** `bpl_tick`'s plane-1 landing calling `den_load` is the one
  new cross-component path. It is named, bounded to two call sites,
  structurally checked, and it is the hardware's own wiring (node0023's
  trigger sentence). See the Observation on the record-and-read idiom.
- **§16.4 Component Communication — touched, both halves given.** D6
  states which orderings are constraints, which are free, and why,
  including R0428's constraint before R0428 exists.
- **§6.5 Smallest Correct Change — respected, with one licensed
  refactor that turns out to be unnecessary** (`bpl_vertical_open`
  already exists). B2's remediation adds comment rewordings, which are
  claim corrections rather than refactoring, and stay inside §6.5.
- **§7.3 Priority Order — correctly applied.** Historical Fidelity leads
  every decision I checked: the tap over the queue; the
  previous-emitted HAM hold over an invented per-line reset; refusing to
  consume DENISEID/BPLCON3/DIWHIGH; the publication boundary decided
  against the cheaper placement. Performance appears fifth, in
  Consequences, as a bounded and explicitly unmeasured per-CCK cost, and
  is not allowed to decide anything.
- **§6.4 No Fabricated Knowledge — satisfied in the ADR's hardware
  claims; breached once at the source layer** (B1: an oracle derived
  from a listing's comments against its code). Every pixel rule I
  checked traces to a chapter-3 sentence, table or figure, and the one
  unsourced quantity — the equal 1.5-CCK latency — is labelled an
  inference and carries a trigger.
- **§7.5 ADR Completeness — satisfied.** Problem, alternatives actually
  considered (nine, each with its rejection reason), chosen solution,
  consequences, future implications: all present and substantive. The
  Alternatives section remains the document's strongest part.
- **Roadmap scope — respected.** The release stays inside the Custom
  Chipset milestone's sixth component and defers physical output,
  scaling and HDMI to Platform Output, while naming for Francesco the
  Roadmap's own alternative (a framebuffer release inside Custom
  Chipset, placed before Denise). ECS is refused explicitly at every
  point it could have crept in (§12).

---

## The publication boundary (Exec Architecture v1.4 §18.3) — confirmation, with a dissent on two supporting sentences

The decision is attempt 1's and I do not re-decide it. I re-derived the
facts it rests on and **confirm option (b)**: the machine rasterizes to
native resolution — one 12-bit colour and one six-bit planar code per
hires period — in the authoritative domain; the presentation layer only
converts, scales and paces.

The facts, verified here independently: collision is the only
machine-visible consequence of pixel generation and it is planar
(node015B, node015C verbatim; CLXDAT's bits name only playfield and
sprite pairs); priority is *not* machine-visible, so Exec §18.3's
sentence *"sprite priority resolution likewise feeds machine state"* has
no AHRM support and the correction is right; nothing reads Denise back
(COLORxx and BPLxDAT write-only, no DENISEID on the 8362); the
mid-line-effective set is COLORxx, BPLCON0/1/2 and BPLxDAT. §18.3 says
"The Gate decides", so deciding it here is within the authority the
document grants, and D5 correctly presents the correction to §18.3 as an
amendment **for Francesco to make** to an advisory document rather than
as one already made (§6.3).

D5 records the decision faithfully: the heading declares it decided, the
three Annex A.1 conditions are dispositioned one by one (1 held open
with an explicit R0429 obligation, 2 satisfied by construction, 3
dissolved), the cost is stated rather than hidden, C-DN8 now carries a
real reopening trigger with an owner, and the Alternatives entry is
restated as considered-and-rejected. All five of attempt 1's C4
obligations are discharged.

My dissent is confined to the *reasoning*, at C3 above, and does not
touch the outcome: A.1's admission criterion is about machine-visible
feedback, which colour application does not create even under HAM; and
what actually defeats a per-line planar work item is the **cross-line**
HAM hold (C-DN2), not a within-line dependency. Corrected on those two
points, the argument for (b) is stronger, not weaker: §19.3 requires the
output to originate in the recreated Denise, §14.3 says the machine
defines behaviour and the platform adapts, and option (a) would put
Denise's colour path on the non-authoritative side of the boundary a
second time. Condition 3's dissolution is the fidelity argument for (b)
and I endorse it as written — a Copper MOVE at colour clock `w` reaching
the periods from `4w` on, because `cop_tick` writes synchronously before
`den_tick`, is stronger than any change-list.

---

## Verdict

**FAIL with bounded remediation.** Blockers **B1** (the hires Gate 4
oracle, derived from the listing's comments against its code — attempt
1's B4 still open on its hires half) and **B2** (D8's exhaustive bounds
sweep only the `$180` claim family; `$102`/`$104` falsifies a
`***`-flagged assertion in `test_bitplane_dma.c` and four further
in-code claims). Conditions **C1–C5** to be applied in the same pass.

Of attempt 1's items I find **B1, B2 and B3 closed**, verified rather
than accepted: the figure inventory is nineteen and I checked it node by
node and opened Figure 7-2 myself; the `$180` witness sweep is complete
*for its family* and the four sites are classified correctly (one hard
FAIL, three silent rot); the serializer's two cases with a held latch
emit the sixteenth lores pixel's second period, traced. **B4 is closed
on its lores half** (44–243, which I re-derived from `$F4C1` and which
the code's own comment already stated) **and open on its hires half**.
**C1–C8 are all closed**, C6 reproducibly so.

Nothing here asks for a redesign. The delay tap, the six-period latency,
the engine placement, the four colour rules, the window derivation, the
two-site load trigger, the line-boundary bookkeeping, the state shape
and the Display Representation's colour-plus-planar-code form all
survive this second review and should be preserved verbatim through the
remediation. Both blockers are corrections to an oracle and to a bounds
list; both are bounded, both are enumerated above to the file and line.

**This is a recommendation, not a gate-pass.** Approval authority over
Gate 2, and ratification of ADR-0037, rests with Francesco alone
(Manifest, *Human and AI Collaboration*; §6.3; Roadmap §3).
