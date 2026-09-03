# Gate 2 — Architecture Review (attempt 4) — R0427 / ADR-0037

**Reviewer:** Opus 5 (`gate-architecture-review`), blind and independent.
No sight of the drafting session. Every in-repo fact, every AHRM quote
and every derived number below was re-derived here — from the mirrored
corpus, from the code, and from my own sweeps — **before** any of
`gate2_review_attempt1.md`, `attempt2.md` or `attempt3.md` was opened.

**Model in force:** Opus (`claude-opus-5`), the subagent's ordinary
frontmatter default. The Machine Timing design-phase override does NOT
apply — this is the **Custom Chipset** milestone, and that phase closed
2026-08-24 (`CLAUDE.md`'s own override section says so). **No fallback
observed, and none was possible to observe silently:** the user-level
settings carry no `fallbackModel` key at all.

**Effort, stated rather than assumed (§7.2).** I read both settings
files actually in force.
`/home/francesco/projects/Aminds/.claude/settings.json` carries a
`permissions` block and nothing else — no model pin, exactly as the
Gate 0 record states. `~/.claude/settings.json` carries
`"model": "opus"`, `"agentPushNotifEnabled": true` and a `permissions`
block. **Neither file carries an `effortLevel` key**, so `CLAUDE.md`'s
statement that the user file "already forces `effortLevel: max`
globally" remains untrue of the files as they stand. This is the
**fourth** consecutive attempt to record it (Observations).

**Date:** 2026-09-03. **Artifacts reviewed at HEAD `ec32ea7`:**
`docs/adr/0037-denise-playfield.md` (ADR-0037, Proposed);
`releases/R0427_Denise_Playfield/docs/research_gate0.md`;
`releases/R0427_Denise_Playfield/R0427_Denise_Playfield.md`.
**Prior attempts:** attempt 1 (FAIL; B1–B4, C1–C8; boundary decided,
option (b)), attempt 2 (FAIL; B1–B2, C1–C5; option (b) confirmed),
attempt 3 (FAIL; B1–B2, C1–C7; option (b) confirmed a second time).

---

## Verdict in one line

**PASS WITH CONDITIONS — six conditions, no blockers.** This is a
**recommendation for Francesco's approval, not a gate-pass**; final
authority over architecture and release approval rests with him
(Manifest, *Human and AI Collaboration*; Roadmap §3).

Three attempts have blocked this ADR on two recurring species — *a
derived number the machine does not produce*, and *a claim family
enumerated from knowledge rather than swept*. **Both species are now
closed.** I re-derived the machine's own numbers from the sources rather
than from the ADR, and I ran all three claim-family sweeps myself: the
numbers are right and the sweeps are complete. The six conditions that
remain are documentary and arithmetic tidying — none of them changes a
mechanism, a bound, or a decision, and none of them can produce a wrong
Gate 4 assertion in the way B1 of attempt 3 could.

Gate 0's escalation finding is not re-litigated; I confirm it from the
code. Nothing in `src/machine/am_chipset.c` produces a pixel, no
participant runs faster than one colour clock, `am_machine_t` carries no
video representation of any kind, and the seven engines communicate only
through recorded scalars — I verified the last point mechanically (see
"D6" under Endorsed).

---

## What is genuinely new (stated, per this Gate's own charge)

1. **The machine's first pixel-producing participant.** Every engine so
   far runs at one colour clock; `den_tick` runs at *four hires periods
   per colour clock*, and it is the first per-CCK work that scales with
   pixels rather than with slots.
2. **A new kind of machine state — the Display Representation.** Not
   another register block: a per-line, double-buffered array of
   colour + planar code inside `am_machine_t`, whose shape decides what
   the future Platform Output layer and every host test can see.
3. **The fetch-to-display latency as a mechanism.** F-DN7 is stated by
   the manual as an *offset*; ADR-0037 must render it as a datapath, and
   does — a per-plane history register with a tap.
4. **The Exec §18.3 publication boundary**, assigned to this Gate by a
   ratified planning document, decided here for the first time.

---

## Endorsed — verified independently, preserve verbatim through remediation

- **D3's serializer, traced through a lores word, a hires word and a
  reload.** `den_out` as a held output latch with two explicit cases is
  correct. Lores: a load at colour clock `w` sets `den_sr_left = 16`;
  Case A fires only at q = 0 and q = 2, so a word lasts exactly 8 CCK —
  the lores fetch unit's own length, so consecutive units abut with no
  gap and no dry period; the sixteenth pixel's second period is `w+7,
  q=3`, Case B, the held latch. Hires: every q is Case A, 16 periods =
  4 CCK = the hires unit. Because `den_sr_left` is even at every
  colour-clock boundary in lores, a load can never arrive mid-pixel, so
  the pixel phase is preserved across a CPU-written BPL1DAT. Attempt 1's
  B3 is closed.
- **The delay tap.** `6 + 2·d` is always even, so in lores the tapped
  bit is constant across each (even, odd) period pair; in hires each
  unit of `d` is two hires periods, which is node0088's *"In high
  resolution mode, scrolling is in increments of 2 pixels"* falling out
  of one constant rather than a special case. Max tap `6 + 30 = 36`,
  inside the `u64`. I re-read node0088 in full and confirm the quote
  verbatim, **including the restored "each display field"** (attempt 1's
  C7, closed).
- **F-DN7's arithmetic, re-derived end to end.** Cell tables
  `k_bpl_cell_plane_lores[8] = {0,4,6,2,0,3,5,1}` and
  `k_bpl_cell_plane_hires[4] = {4,2,3,1}` (`am_chipset.c:2931-2932`) put
  plane 1 last in both units, landing at `u+7` (lores) and `u+3`
  (hires). Serializing from period `4w` with a 6-period tap gives
  `4u+34` = CCK `u+8.5` and `4u+18` = CCK `u+4.5` — node0072's own two
  fractions, which I read verbatim (`$81/2 − 8.5 = $38`,
  `$81/2 − 4.5 = $3C`). **And the mechanism meets the window exactly:**
  with DDFSTRT `$38` the first pixel is period 258, and D3 step 4's
  `p = 2·hpos + (q ≥ 2)` opens at `p = 129` at period `4·64 + 2 = 258`.
  The equal 1.5-CCK post-landing latency is correctly carried as a
  **labelled inference** with its own trigger (C-DN10), not as a
  transcription.
- **D4's four rules, against the tables re-read in full.** Dual
  playfield against node007A (Tables 3-10/3-11; 000 "Transparent mode";
  PF2 001–111 → COLOR9–COLOR15) and node007B (PF2PRI bit 6, node0022's
  bit map confirming PF2P = bits 5-3, PF1P = bits 2-0). HAM against
  node008F verbatim — the four activation bullets, the 6-5 combination,
  *"the data from the sixth plane is automatically supplied with the
  value as 0"*, and the blue/red/green assignment for 01/10/11. I
  checked the masks arithmetically: `$FF0` for a blue replace, `$0FF`
  for red, `$F0F` for green — all three correct, and D4's
  `ctrl := b6≪1 | b5` maps to the manual's "6-5 bit combination" in the
  right order. EHB against node0098 verbatim; `(rgb >> 1) & $777` does
  halve each 4-bit component independently — the mask clears exactly the
  two bits that bleed across nibble boundaries. **EHB correctly carries
  no HIRES condition**, because neither node0098 nor node0022 imposes
  one.
- **Figure 3-4's oracle, computed rather than copied.** node0063's
  columns (planes 5..1 = 1100 / 1010 / 1001 / 0111 / 0010) give 28, 18,
  11, 6 by my own arithmetic, matching D8 obligation 2 exactly.
- **The lores oracle.** BPLCON0 `$1200` is BPU = 1 with COLOR_ON;
  `DIWSTOP $F4C1` gives V7 = 1 ⇒ V8 = 0 ⇒ VSTOP = 244 ⇒ **lines
  44–243**; `HSTOP = $C1 + 256 = 449` ⇒ **positions 129–448**; the fill
  is `MOVE.W #2000 / DBRA` = **2,001 long words = 8,004 bytes**, uniform
  `$FF00FF00`, so the first window pixel is bit 15 of `$FF00` = 1 =
  COLOR01 `$0FF0`, then eight of COLOR00 `$0F00`, repeating. Attempt 1's
  B4 and attempt 2's B1 both closed.
- **The hires oracle, recomputed from the listing's code (attempt 2's
  B1, attempt 3's C1).** `MOVE.W #400 … DBRA` runs 401 times and the
  inner `MOVE.W #20 … DBRA` writes 21 long words, so the fill is **401
  blocks of 84 bytes = 33,684 bytes**, block *b* holding CHARLIST[*b*
  mod 8] (a2 advances one entry per block and resets at the
  `$FFFFFFFF` terminator, which sits at index 8). `BPL` on VPOSR takes
  the **LOF = 0** branch to `$20050` = byte 80. With 40 words fetched
  (node0072's own `DDFSTRT = DDFSTOP − 4·(word count − 2)` solves `$3C`/
  `$D4` to 40) plus BPL1MOD 80, the pointer advances **160 bytes per
  displayed line**. I evaluated the ADR's formula for lines 0–3:

  | line | start byte | offset in block | content |
  |---|---|---|---|
  | 0 | 80 | 80 | **1** LW of entry 0, then **19** of entry 1 |
  | 1 | 240 | 72 | **3** LW of entry 2, then **17** of entry 3 |
  | 2 | 400 | 64 | **5** LW of entry 4, then **15** of entry 5 |
  | 3 | 560 | 56 | **7** LW of entry 6, then **13** of entry 7 |

  The boundary moves **two long words RIGHT** per line and the start
  offset moves two long words **left** — both statements now in the ADR,
  both correct, and the "generally" hedge is needed and right (line 10
  starts at block offset 0 and shows a single entry). Attempt 3's C1 is
  closed.
- **D3's line boundary and the partial first line — the number the
  machine actually produces (attempt 3's B1).** I verified this three
  ways without reading attempt 3. `am_timing_reset` sets `hpos = 0`;
  `enter_one_cck` (`am_bus.c:38-47`) ticks the timing **then** the
  chipset; `am_chipset_tick` has exactly one call site in the tree.
  So the chipset first observes `hpos = 1`, and **hpos 0 of line 0 is
  the one colour clock no engine ever sees** — the same structural fact
  `am_chipset.c:5896-5898` already states for CCK 0 and VERTB. Reset
  ends at `cck == 20` (`am_machine.c:162-171`), so the chipset is ticked
  at hpos 1…20 inside `am_machine_reset`: **`den_units` = 80 on
  return**, and line 0 emits 226 colour clocks ⇒ the first
  `den_done_units` is **904**, on PAL and on NTSC alike (`vpos 0` is
  short under `current_line_length`). Every clause of the ADR's
  corrected paragraph is right, including the blast-radius note that the
  80 reset periods carry code 0 and `$000` because the serializers are
  dry — so the buffers, `den_hist`, `den_out` and `den_hold` are all
  still zero when reset returns. The false `4·hpos + q` identity is
  withdrawn. Closed.
- **D2's decode and the witness migration.** 34 offsets = `$102`,
  `$104` and the 32 colour registers `$180`–`$1BE`; all ≥ `$80`, so all
  are already Copper-writable and none is in the CDANG window. The
  replacement witness is sound at the source: I extracted every
  three-hex-digit address node0060 prints and confirm that **`$1E6`–
  `$1FC` are exactly the twelve even offsets it never lists**, that its
  terminal rows are `RESERVED 1110X` / `RESERVED 1111X`, and that
  **`$1FE` is listed, as `NO-OP(NULL)`** — attempt 2's C1 closed, and
  the R0416 sentence in `test_agnus_skeleton.c:1086-1104` already
  carries this reasoning verbatim, so the convention is applied rather
  than invented.
- **D1's state shape and its numbers.** Growth computes to 5,613 bytes
  (3,648 + 1,824 buffers, 64 colours, 77 scalars) — the ADR's
  "≈ 5.6 KB". `den_hist` needs bit 36 at most, inside the `u64`.
  `den_line[2][912]` is exactly the 4 × 228 bound. `sizeof(am_machine_t)`
  is asserted at 1,311,496 in **both** `src/hal/rpi4/main.c:71` and
  `mmu.h:22`, and D8 lists both — the R0426 D-1 precedent correctly
  applied this time. The COLOR `& $0FFF` mask's determinism argument
  (dead state splitting two behaviourally identical machines) matches
  the POTGO precedent it cites.
- **D6's placement, and the cross-engine-call claim — checked
  mechanically.** I extracted the call set of all seven engine functions
  from comment-stripped source: `bpl_tick` → `{am_memory_storage_read16,
  bpl_ddf_window, bpl_plane_has_cell, bpl_vertical_open}`, `cop_tick` →
  `{…, cop_blitter_gate, cop_condition_met, cop_execute}`, `spr_tick` →
  `{…, spr_deliver, spr_slot_owner, spr_vstart, spr_vstop}`, and so on.
  **No engine calls another engine's code today**, and `cop_blitter_gate`
  — the one apparent counter-example — reads the scalar
  `chipset->blt_busy` (`:3301-3304`). So D6's headline claim is exactly
  true, and its argument for why a flag will not do (each BPL1DAT write
  triggers a conversion; a DMA landing plus a same-CCK Copper MOVE are
  two loads that must not collapse — C-DN7) is the right one.
  `check_blitter_structure.sh` check (1) does match only the seven named
  `*_tick(chipset` calls plus `derive_ipl`, so it is blind to `den_tick`
  on either side of `blt_tick` — D6's coverage note is accurate, and
  putting the position assertion in the new `check_denise_structure.sh`
  is the right repair.
- **`bpl_vertical_open` really does already exist** (`am_chipset.c:3063`)
  and computes VSTART/VSTOP with `V8 := ¬V7` exactly as D3 step 4
  specifies, so D8's "no refactor is needed" is correct and §6.5 is
  satisfied with no licensed refactor at all.
- **CC-14's mirror.** `am_chipset.c:3082` states the fetch side's BPU = 7
  convention ("Value not used" rendered like BPU = 0, clamp-to-6
  rejected); C-DN3's new BPU = 7 clause mirrors it rather than inventing
  a second rule. Attempt 3's C5 closed, in both D3 step 3 and D10.
- **The third claim family, swept by me independently (attempt 3's B2).**
  I swept `src/`, `include/`, `tests/`, `tools/` for all three families:
  `$180`/COLOR00; `$102`/`$104`/BPLCON1-2; and HOMOD/DBLPF/DIW-horizontal
  as stored-not-consumed. **Every site D2 and D8 list, I found; every
  site I found, they list.** Specifically: `test_copper.c`'s `OFF_COLOR00`
  is **eleven textual uses plus the define, across seven assertion
  sites** — both counts exact; `am_chipset.h:1032-1039` is the BPLCON0
  field comment sitting directly above `AM_CHIPSET_BPLCON0_HIRES`, as
  D8's locator says; the "until Denise" sentence at `am_chipset.h:1312`
  is **`spr_armed`'s**, not SPRxDATA's (attempt 3's C6 closed); the
  header chronicle lines at `:33` and `:52` are indeed R0410's and
  R0412's dated entries. The three sites I found that D2 does **not**
  list — `am_chipset.c:1363` (SPRxPOS, "a Denise-side observable"),
  `:3640` (sprite HSTART, "Denise's horizontal comparison") and
  `test_sprite_dma.c:51` — are all sprite claims that R0427 leaves true
  and R0428 will consume. The exclusion is correct, not an omission.
- **Gate 0's protocol compliance, reproduced mechanically.** I re-ran the
  record's own printed invocation. Case-insensitive over body text with
  `<title>` included: **271** nodes. Head stripped: **265**. Case
  sensitive: **257**, a strict subset. The six title-only nodes are
  **exactly** 0090, 0156, 01D3, 01DF, 01E9, 01F1 — the six the record
  names. The disposition table has **271 unique rows**, and the set diff
  against my sweep is **empty in both directions**; **76 USED** markers,
  matching the stated count. The Hard_Pics inventory is **nineteen**
  nodes and its node→figure mapping matches the record row for row
  (attempt 1's B1 closed). A-i, A-ii and attempt 1's C6 are not merely
  satisfied — they are reproducible, which is what the protocol asks for.
- **Family B's weighing.** Every outlier I found while re-reading is on
  the record with a named reason, not a tally: node0097's "bit 10", 
  node0068's plane-6 footnote, Table 3-17's typo, node008B's "six bits",
  node007A's "PLANE 0", the DIW chip column, node00B2's pixel origin,
  and node02CD's code-vs-comment. B-ii's discipline ("an executable
  listing over its own comment") is named explicitly and is the right
  ground.

---

## Blockers

**None.**

---

## Conditions (apply before ratification)

- **C1 — D1's determinism-suite sentence contradicts itself in one
  clause; attempt 3's C4 was applied everywhere except its head noun.**
  D1 reads *"so the **eleven** cross-instance memcmp determinism
  suites — **fifteen** files define and call `machine_state_equal` at
  R0427 (*attempt 3 C4* recounted …) — cover the whole block for
  nothing"*. Consequences says "fifteen"; the aside says "fifteen"; the
  head noun still says "eleven". My own count is **fifteen** test files,
  each defining `machine_state_equal` exactly once (`test_agnus_skeleton`,
  `test_audio_dma`, `test_bitplane_dma`, `test_blitter`, `test_copper`,
  `test_disk_dma`, `test_esync_access`, `test_machine_boundary_poll`,
  `test_machine_cia`, `test_machine_interrupts`, `test_machine_skeleton`,
  `test_machine_timed_bus`, `test_serial_uart`, `test_sprite_dma`,
  `test_timing_master_clock`). Delete the word "eleven". This is a
  one-word fix, and it is a condition rather than an observation for
  the reason attempt 3 gave for its own C2: a remediation applied in
  two places out of three is how a corrected ADR keeps its defect.

- **C2 — attempt 3's C3 was applied to the ADR and not to the Gate 0
  record, which still publishes the incomplete mid-line-effective set.**
  D5 now correctly reads *"COLORxx, BPLCON0/1/2, DIWSTRT/DIWSTOP … and
  BPLxDAT"*. But `research_gate0.md`'s "Inherited items, disposed"
  bullet still answers the Annex A.1 condition-3 VERIFY item as *"mid-
  line-effective registers are COLORxx, BPLCON0/1/2 and BPLxDAT"*, and
  C-DN1's row in the record's conventions table lists the same set
  without the two DIW registers. D3 step 4 recomputes the window from
  `diwstrt`/`diwstop` **every hires period**, so a Copper MOVE to
  DIWSTRT moves the border mid-line in this model — the record's own
  sourced statement is the one R0428, R0429 and the Platform Output ADR
  will read as the answer. Bring both loci forward with D5. (The ADR is
  the higher authority under §11.1, which is why this is a condition and
  not a blocker.)

- **C3 — D3's rejected-alternative paragraph carries a wrong period
  count.** *"With a delay up to 15 lores pixels plus the 6-period
  latency, up to three hires units' loads would be 'in flight' at once
  (**units every 8 periods**, latency up to 36)."* A hires fetch unit is
  4 colour clocks (F-BP12's four cells; node0072's
  `DDFSTRT = DDFSTOP − 4·(word count − 2)`) = **16 hires periods**, not
  8. The conclusion is right — `⌈36/16⌉` gives three loads in flight,
  which is also what the Alternatives entry says — but the parenthesis
  as written implies five. Either write "every 16 periods" or "every 4
  colour clocks"; the two numbers in one parenthesis are currently in
  different units.

- **C4 — D8 obligation 11 leaves two Gate 4 assertions underdetermined.**
  (a) *"the NTSC profile's `den_done_units` alternates 908/912"* does
  not state the **phase**, and a Gate 4 test must pick one. The machine
  determines it: `current_line_length` makes **odd vpos the long line**
  (H-1, `am_timing.c:30-36`), so after the 904-period line 0 the
  published sequence is **912 (line 1), 908 (line 2), 912, …**. State it,
  or the first test written against this obligation is a coin flip.
  (b) The accessor's state **before the first line boundary** is
  unstated: after `am_machine_reset`, `den_done_units` is 0 and
  `den_done_vpos` is 0, so `am_chipset_display_line` returns a
  zero-length line. That is well-defined and harmless, but it is an API
  state a Platform Output consumer will meet on its first call and the
  ADR does not name it. Add `den_done_units == 0` alongside the existing
  `den_units == 80` post-reset assertion.

- **C5 — a Family-B outlier in the release's most load-bearing source
  node is unrecorded.** node0072's prose states *"there is a difference
  between the value of window start and data-fetch start of **4.5 color
  clocks**"* — a single figure — while the displayed arithmetic three
  lines below it gives **8.5 for lores** and 4.5 for hires. F-DN7 quotes
  both and correctly derives from the arithmetic (B-ii: a worked
  calculation over a gloss), and the whole of D3's tap rests on that
  choice. But the record's Family-B table, which carries eight much
  smaller slips including node008B's "six bits", does not carry this
  one. Add the row, with the resolution already implicit in F-DN7. The
  discipline's own point is that a recorded outlier stays recorded
  (B-iv); an *unrecorded* one is what a later release silently inherits.

- **C6 — §16.2: the file the release grows is 6,324 lines and the ADR
  does not say so.** `src/machine/am_chipset.c` is 6,324 lines and
  `include/aminds/am_chipset.h` 2,876. D8's bounds add to that file an
  eighth engine, the four-rule colour path, 34 decode rows with their
  write cases, `den_load`, and a block of reset lines — call it ~6,900.
  Not splitting it is **correct** under §6.5 (no incidental refactoring
  inside a feature release), and I am not asking for a split. I am
  asking for what this project's own standing rule requires of every
  disclosed residual: **an owner and a concrete reopening trigger in the
  live register.** R0412's Gate 2 named the trend at ~1,800 lines and it
  has since more than tripled with no row anywhere. One line in D10 or
  in the state file's register — owner, and a trigger such as "the first
  Denise release that cannot state its own bounds without naming a
  second file" — closes it.

---

## Observations (no action required; recorded so they are not rediscovered)

- **Images: my path fails too.** `Read` on the `.gif` figure nodes
  returns a `PreToolUse hook did not respond` timeout in this session,
  as it did for attempt 3. **A-iv-quater is therefore verified
  structurally, not visually:** all eight claimed figure files are
  present in the mirror with plausible dimensions —
  02CE 640×400, 02CF 640×200, 02D0 640×400, 02D5 640×400, 02D6 640×600,
  02E2 640×200, 02DD 880×930 — and **node02D4 really is 2400×400**,
  which independently corroborates the record's rule-14 deviation
  ("the session's image viewer refuses the 2400-pixel bitmap"). The
  deviation stays honest and stays recorded; a reviewer with a working
  viewer may still confirm nothing here depends on Figure 6-9 beyond
  F-BP12's cell order, which lives in the frozen tables and which I
  verified directly in `am_chipset.c:2931-2932`.
- **D8 obligation 1's "the last byte the display reads, 31,996"** is the
  last long word's *address*; the last byte read is 31,999. The
  conclusion — inside the 33,684-byte fill, so no displayed pixel
  depends on uninitialised memory — is unaffected, and I verified it
  independently.
- **The same obligation's parenthetical "the listing's 8,000-byte fill
  is exactly 200 lines"** uses the listing's own comment figure three
  lines above the clause that corrects it to 8,004. Harmless, because
  the fill is uniform and the ADR says so; noted only because the two
  numbers now sit close enough to read as a contradiction.
- **Consequences' "≈ 24 bit operations and four table lookups per colour
  clock"** counts the 24 *shift-and-tap steps* as 24 bit operations;
  each step is a shift, an OR, a tap and a mask, so the true figure is
  roughly three to four times that. Nothing rests on it — it is hedged
  with "≈" and D5 already declares the per-line cost unmeasured with a
  named reopening trigger — but a measurement will not match it.
- **D8 obligation 1's lores expectation "…every other position COLOR00"**
  sits next to "alternate eight pixels of COLOR01 and eight of COLOR00"
  and can be misread as a second alternation. It means the positions
  outside 129–448.
- **D8 obligation 10's "hires with BPU = 6 and CPU-written BPL5DAT/
  BPL6DAT serializes planes 5 and 6"** lands in **EHB**, since node0098
  and node0022 impose no HIRES condition on it and D4 step 3 has none
  either. D4 handles it correctly; the obligation says what is
  serialized but not what colour results, which a test author will have
  to derive. Correct as it stands, just terser than its neighbours.
- **`CLAUDE.md`'s `effortLevel: max` claim is still untrue** of
  `~/.claude/settings.json`, which carries `permissions`, `model` and
  `agentPushNotifEnabled` and no effort key. Fourth consecutive
  recording. Francesco's file, Francesco's fix; it is outside ADR-0037
  and is not a bar to ratification — but it is the one sentence that
  makes this Gate's own effort statement checkable, so it should not go
  a fifth round.
- **The state file's R0427 paragraph is accurate and current** through
  attempt 3, including the relaunch-after-session-limit note and the
  "no fallback model used" statement. Nothing to correct there.

---

## Boundaries touched, and how

- **§14.2 Layer Responsibility — touched, respected.** The register map
  stays chipset-owned in the one decode switch; memory keeps window and
  byte lanes; the 34 new selects need no router edit and no new class.
  The Display Representation is exposed as an **accessor over a fact**,
  not as an implementation.
- **§14.3 No Leakage — touched, and this is the release's central
  decision.** Option (b) keeps Denise's whole colour path — HAM's hold,
  EHB's halving, the palette, the two playfields' priority — on the
  authoritative side. Nothing about the Pi 4, HDMI or a framebuffer
  enters the machine; nothing about Denise leaves it.
- **§14.4 HAL boundaries — not crossed.** The only HAL edit in D8's
  bounds is the `sizeof(am_machine_t)` figure in `src/hal/rpi4/main.c`
  and `mmu.h` — a size witness that exists precisely so the boundary
  cannot move silently. No HAL interface changes. ADR-0008's HAL Gate is
  untouched.
- **§15.6 State Ownership — touched, respected.** Every `den_*` scalar
  is owned by `am_chipset_t`; `den_tick` is the sole writer except
  `den_load`, whose two call sites are bounded by a structural check;
  the accessor reads and recomputes nothing (ADR-0026 D3's discipline);
  and the borrowed-pointer lifetime is contracted in writing (one line
  time, 64 µs). D1 now states the one post-reset non-zero scalar
  explicitly.
- **§16.2 Component Isolation — respected in mechanism, unstated in
  scale.** `den_tick` touches no bus cycle, no memory, no slot claim and
  no interrupt bit; ADR-0023 D3's single in-tick derivation is
  untouched; ADR-0036's "blt_tick last" guard stays literally true. The
  *file*-level trend is C6.
- **§16.3 No Hidden Coupling — touched, and this is where the release
  works hardest.** Two new couplings: `bpl_tick → den_load` (verified
  here to be genuinely the project's first direct cross-engine call) and
  the narrowing of `check_blitter_structure.sh`'s intent once an eighth
  engine exists. Both are stated, argued rather than assumed, and given
  an explicit structural assertion. Declared, not hidden.
- **§16.4 Component Communication — satisfied.** D6 gives both halves of
  each ordering fact: which placements are constraints (after `bpl_tick`,
  after `cop_tick`), which are free (`spr_tick`, this release), and which
  are deliberate but free (before `blt_tick`), with R0428's future
  constraint recorded in advance.
- **§6.5 Smallest Correct Change — respected, with no licensed refactor
  needed.** `bpl_vertical_open` already exists, so the "one spelling"
  requirement costs nothing; the alternative of routing plane 1's
  landing through the custom write path is correctly rejected as a
  cosmetic change to a frozen engine.
- **§7.3 Priority Order — used as a decision procedure, not cited as a
  slogan.** Historical fidelity and architectural correctness are placed
  above performance explicitly in D5; the performance cost is stated,
  admitted unmeasured, and given a reopening trigger with a named owner
  (C-DN8, the Platform Output ADR) and a stated remedy that does not
  move HAM out of the machine. §6.4 is honoured throughout: every
  silence is a named convention with a hardware trigger, and F-DN7's
  equal latency is labelled an inference rather than a transcription.
- **§11.1 Authority order — respected.** The ADR governs the record
  where they differ; C2 asks that they stop differing.
- **§19.3 / §21.3 — satisfied and quoted verbatim.** I checked both
  against the Manifest: *"Video output must originate from the recreated
  Denise behavior"* and the four-stage flow *Virtual Amiga Video State →
  Display Representation → Platform Output Layer → Physical Display*.
  D5 creates exactly the stage §21.3 names.
- **Roadmap scope — inside it.** Denise is component 6 of the Custom
  Chipset order (Roadmap v1.4 §"Component order"), the last one; the
  physical-display exclusion and the "framebuffer release inside Custom
  Chipset" alternative are correctly named for Francesco in the release
  document rather than decided here.

**Does this need a new ADR?** Yes, and the question is not close. All
four of the "genuinely new" items above are architecture: a participant
with a new time base, a new *kind* of machine state, a mechanism the
manual states only as an offset, and a boundary decision a ratified
planning document assigned to this Gate. ADR-0037 is the right vehicle,
its Amends list is correct (ADR-0026 and ADR-0025 amended; **ADR-0028
correctly NOT amended**, since F-SP11's list is entirely sprite-side and
R0427 discharges none of it — attempt 2's C2, closed in all three
places this time), and no second ADR is needed.

**Does anything send the release backward to Gate 0 or Gate 1?** No.
C2 and C5 are Gate 0 record repairs, but they are repairs *to* the
record, not evidence that the research was mis-scoped; the release cut,
the escalation finding and the source discipline all stand. Nothing here
touches the Release Definition Document's scope.

---

## The publication boundary (Exec Architecture v1.4 §18.3) — CONFIRMED, option (b)

I re-derived the register-level facts from the corpus before reading any
prior review, and I **confirm the decision without dissent**. This is
its third confirmation.

1. **Collision is the only machine-visible consequence of pixel
   generation, and it is planar.** node015B: *"Collisions are detected
   when two or more objects attempt to overlap in the same pixel
   position. This will set a bit in the collision data register."*
   node015C, verbatim: *"collision detection does not change when you
   select either single- or dual-playfield mode. Collision detection
   depends only on the actual bits present in the odd-numbered or
   even-numbered bitplanes."* node015D adds CLXCON's enable/match
   structure. **No bit of CLXDAT depends on which object won priority** —
   I read the full bit table.
2. **Priority is not machine-visible.** Exec §18.3's sentence *"sprite
   priority resolution likewise feeds machine state"* — which I read in
   place at `Aminds_Bare-Metal_Multi-Core_Exec_v1.4.md:1445-1470` — has
   no support in the corpus. D5's correction is right, and so is its
   consequence: priority must still be resolved in the machine because
   the emitted colour **is** machine video state under §19.3, not
   because software can read the outcome. **Francesco should read that
   correction as an amendment to the Exec document**, which is what the
   ADR asks.
3. **Nothing reads Denise back.** COLORxx and BPLxDAT are write-only
   (node0067's *"Only by looking at the screen can you find out the
   contents of each color register"*; node0060's direction column);
   DENISEID does not exist on the 8362 (node00A2, verbatim: *"whatever
   value is left over on the bus from the last cycle will be there"*).
   The light pen is the only other beam-visible effect and is out of
   scope.
4. **Option (b) is admissible on the Exec's own terms**, which name
   "(b), or (a) with collisions and all software-visible effects still
   computed on Core 0" as the two admissible shapes.
5. **HAM is what makes (a) not merely costlier but unsound in the
   Annex's own shape.** node008F: each modified pixel's colour is a
   function of *"the color of the pixel immediately to the left"*, and
   under C-DN2 the hold is never reset — so line N's colours depend on
   line N−1's last emitted colour. A per-line work item of Annex A.1's
   shape (bitplane data, palette change list, sprite state) is therefore
   **not independently rasterizable**, whatever the worker computes; the
   workers would have to be serialized by a carried colour, which is the
   parallelism A.1 exists to buy. The ADR's honesty here is worth noting
   for the record: it **withdraws** the Gate 1 draft's stronger claim
   that this breached A.1's machine-visible-feedback criterion (it does
   not — the dependency is not readable by software) and rests the
   argument on §19.3/§14.3/§7.2 plus the cross-line hold. That is the
   correct, narrower argument.
6. **The three A.1 conditions are dispositioned correctly.** (1) held
   open and *made possible* — `den_code` carries the six-bit planar code
   at every period, before colour lookup, in the authoritative domain,
   with R0429 inheriting an explicit obligation; (2) satisfied by
   construction — latch → serializer → line buffer, so nothing
   downstream follows a bitplane pointer; (3) genuinely **dissolved**,
   not waived: under (b) there is neither snapshot nor change-list,
   because `cop_tick` runs before `den_tick` and a MOVE at colour clock
   *w* affects the periods from 4*w* on.
7. **The cost is stated rather than hidden**, with a real trigger and a
   named owner (C-DN8, the Platform Output ADR), and a remedy —
   scheduling and line-banding on the presentation side — that never
   moves HAM out of the machine. That is §7.3 applied as a procedure.

---

## Verdict

**PASS WITH CONDITIONS.** Six conditions, no blockers:

| | condition | kind |
|---|---|---|
| C1 | D1 still leads with "eleven" determinism suites and corrects to "fifteen" in its own aside | self-contradiction, one word |
| C2 | the Gate 0 record's mid-line-effective set still omits DIWSTRT/DIWSTOP (attempt 3's C3 applied to the ADR only) | artifact divergence |
| C3 | "units every 8 periods" — a hires unit is 16 hires periods; the conclusion "three in flight" is right | arithmetic |
| C4 | obligation 11 leaves the NTSC 912/908 **phase** and the accessor's post-reset state unpinned | Gate 4 determinacy |
| C5 | node0072's "4.5 color clocks" prose versus its own 8.5/4.5 arithmetic is an unrecorded Family-B outlier | Gate 0 protocol |
| C6 | `am_chipset.c` at 6,324 lines heading to ~6,900 — correctly not split (§6.5), but the residual has no owner or trigger | §16.2 residual |

None of the six changes a mechanism, a bound, a decision or a number the
machine produces. All six are text; C1, C3 and C4 are a sentence each.

**This is a recommendation, not a gate-pass.** Gate 2 approval — and the
ratification of ADR-0037, which is the one place this repository's
standing autonomy grant requires a pause — rests with Francesco
(Manifest §6.3, *Human and AI Collaboration*; Roadmap §3). Two items in
particular are his rather than mine: the **amendment to Exec
Architecture v1.4 §18.3** that D5's correction implies, and the
`CLAUDE.md` `effortLevel` sentence recorded above for the fourth time.
