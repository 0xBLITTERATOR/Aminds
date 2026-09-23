# ADR-0028 — Sprite DMA: the eight fixed-slot channels

> **DISCHARGED IN PLACE by ADR-0036 (R0426, 2026-09-03) — Decision 4's
> deferred request scalar, under condition C-15.** D4 left "was this odd
> slot REQUESTED" to the blitter release and required that adding an
> answer must not change any observable of a machine with no blit running.
> **The answer is NOT a `spr_claimed`.** ADR-0036 D6 introduces
> `dma_slot_taken`, a per-colour-clock scalar OWNED by `am_chipset_tick`
> (cleared at its head) and set by `dsk_tick`, `aud_tick`'s own transfer
> point and `spr_tick` where each ACTUALLY transfers; the blitter reads it
> as one of three open-slot tests. The sprite channels therefore still
> have no claim scalar of their own, their slot use reaches the arbiter
> only through the blitter and only when a blit is competing, and the
> 68000's eligibility is exactly what it was (a sprite slot is odd, never
> CPU-eligible) *[ADR-0036 A2, R0496, 2026-09-23: an odd slot the blitter RELEASED is CPU-eligible (C-BL22); a sprite that transfers closes that clock to the release, deferring the 68000's granted slot by one colour clock without ever denying it by a claim (R0496 test case 3). C-15 is unaffected: nothing changes while no blit runs.]*. C-15 is asserted directly by R0426's acceptance suite —
> a whole PAL frame with display, Copper and sprite DMA live and no blit
> started, byte-identical across two machines — and structurally by
> `tests/check_blitter_structure.sh`'s writer-set check. The slot-anchor
> amendment above is unaffected; ADR-0036 D6 depends on $35/$37 being
> FREE, which is ADR-0030's reading.


- **Status:** **RATIFIED by Francesco, in writing, 2026-08-28** —
  **AMENDED by ADR-0030 (2026-08-28): the slot anchors.** Figure
  6-9, read for the first time at R0413/R0414, places the sprite
  pairs at $15+4n/$17+4n, not this document's $19+4n/$1B+4n; see
  ADR-0030 for the reading, its independent Gate 2 confirmation,
  and the corrected steal table. Recorded here in place per the
  project's amendment convention (ADR-0013's own note).
  ("OK RATIFICO ADR-0028"). Previously: Accepted subject to
  ratification (2026-08-28, revision 3 + the blind review's notes
  pass). The Gate 2
  re-attempt returned **PASS WITH CONDITIONS** (eleven, C-16…C-26,
  all applied and diff-verifiable; all three attempt-1 blockers
  verified repaired by the reviewer's own execution — the slot map
  against the frozen function, the three state-machine walks, the
  Copper timing behind CC-21 re-derived, the full steal table
  rebuilt from the live engine, 12/12). The independent BLIND
  second review (run without access to the Gate 2 reports,
  archived as `independent_adr0028_review.md`) returned **CONCUR
  WITH NOTES** — eleven notes N-1…N-11, all applied, ratification
  recommended; its two real catches: CC-20's invariant was
  conditional on the vertical gate (N-1, now disclosed with its
  corner), and the (0,0) rival's null-sprite justification was a
  rev-1 fossil (N-2, corrected — the stale-pointer argument alone
  is decisive). Awaiting Francesco's ratification. Revision 1
  FAILED Gate 2 on three specification blockers (the report, verified
  by execution, is archived as the release's
  `docs/gate2_review_attempt1.md`): F-1 the slot closed form placed
  sprites 4-7 outside the frozen region (the prose and the formula
  disagreed; the formula was wrong); F-2 the state machine's stated
  behavior did not follow from its stated conditions in three
  reachable cases — the zero-height edge, the manual's own
  null-sprite idiom (which under rev 1 streamed data all field), and
  a persistently denied slot B (which never terminated); F-3 the
  field restart was cited as sourced when node00BE/00C0 describe
  only the POINTER rewrite, and a restart at (0,0) makes five of
  eight channels in the manual's own sprite_display.asm fetch stale
  pointers. Rev 2 rewrites Decision 2 as (line, slot, action)
  sequences, makes the state machine BEAM-DRIVEN (CC-20 rev 2), and
  numbers the restart as CC-21 with the manual's example
  demonstrated under it. Decisions 1, 3, 4, 5 survive intact.
- **Ground truth:** R0412's research record F-SP1…F-SP14 (the first
  under `GATE0_RESEARCH_PROTOCOL.md` — sweep shown, 110 dispositions,
  SRC-1 dissolved by derivation), R0395's frozen grid, R0410's frozen
  fetch patterns, R0411's decode table and tick ordering.

## Context

The Copper (R0411) completed the EVEN-class competitors. The sprites
are the first FIXED-grid DMA client: eight channels, two ODD slots
each in $18-$37 — slots the CPU and Copper never had. This release
models the Agnus side only: the state machine, the 48 registers, the
bitplane precedence. Serial output, colors, priority and collision
are Denise's, on the named deferral list (F-SP11).

## Decisions

1. **State (per channel ×8, in `am_chipset_t`):** `spr_pt` u32
   (18-bit pointer, BPLxPT's exact composing shape — F-SP7),
   `spr_pos` u16, `spr_ctl` u16, `spr_data` u16, `spr_datb` u16,
   `spr_armed` u8, `spr_state` u8. State enum: **FETCH_CONTROL
   (pinned = 0 — CC-19, the CC-17 pattern: memset and reset agree),**
   WAIT_VSTART, ACTIVE. All reset lines explicit; reset = all zero
   (registers W-only, node0060; no reset-value source contradicts 0 —
   the CIA $FFFF precedent checked for: none here).
2. **The engine (`spr_tick`, in `am_chipset_tick` AFTER `bpl_tick` —
   the ordering is a CONSTRAINT, not an accident, stated per §16.4:
   the precedence reads `bpl_claimed`, current only by that order;
   `cop_tick`'s position relative to `spr_tick` is free because even
   and odd slots never intersect — both facts recorded here, the
   reviewer's C-8):** gate `(DMAEN|SPREN)` both set (F-SP6).

   > **AMENDED by ADR-0030:** the anchors below are the FROZEN
   > grid's, which Figure 6-9 (read 2026-08-28) corrects to
   > `$15 + 4*n` / `$17 + 4*n` — sprite 7 = ($31,$33), $35/$37
   > free. The formula's SHAPE and the one-spelling discipline
   > survive; only the anchor moves.

   **The slot map (F-1's repair, ONE spelling):** sprite n owns
   `slot A = $19 + 4*n` and `slot B = $1B + 4*n`, n = 0..7 —
   sprite 0 at ($19,$1B) … sprite 7 at ($35,$37), the sixteen odd
   positions of the frozen `AM_SLOT_CLASS_SPRITE` region exactly;
   the acceptance suite asserts all sixteen against
   `am_chipset_slot_class` so the formula can never silently
   disagree with the grid again.

   **The gate (`DMAEN|SPREN`) is evaluated AT EACH SLOT, and a shut
   gate freezes the channel entirely — no fetch, no advance, NO
   positional sequencing (the re-attempt's C-17; `bpl_tick`'s own
   per-slot gate is the precedent, and design group 5's
   "picks up at the current state" is this reading): gate-off is
   DISTINCT from denial**, which advances sequencing (below).
   Primary-source support (N-8): node00BE — DMA turned off
   mid-display "will continue to display the line of sprite data
   that was most recently fetched": the registers are NOT cleared;
   the freeze reading is the manual's own.

   **The machine is BEAM-DRIVEN (CC-20 rev 2, F-2's repair):**
   every comparison (VSTART, VSTOP) is a comparison against the
   beam (node00C8's own words), evaluated AT THE CHANNEL'S OWN
   SLOTS — never per-CCK (the reviewer's C-9: the rev-1 "each CCK,
   free" was neither; the cost, stated per §7.2: at most 8
   comparisons per LINE, not 8 per colour clock — a factor of 227
   — C-25); state transitions are bound to slot
   POSITIONS passing, never to fetch success. A slot denied by the
   bitplane engine (`bpl_claimed` — F-BP12) fetches nothing and
   advances no pointer, but the line's positional sequencing
   proceeds — so **every channel reaches its VSTOP transition and leaves
   ACTIVE under theft — CONDITIONAL on the theft being gated by
   the vertical display window** (the blind review's N-1: theft
   exists only while `bpl_vertical_open` holds, and CC-21 puts the
   control fetch on line 1, structurally above the manual's own
   window at lines 44-243 — so the control pair normally loads
   intact and VSTOP is real. The corner is DISCLOSED: a program
   opening the window from line 0-1 (DIWSTRT's vertical start is
   8-bit; 0 and 1 are legal) can deny the line-1 control fetch
   itself, leaving CTL at reset 0 and the channel streaming one
   stale word per line to the frame wrap — bounded by CC-21
   clause (1), no memory written, nobody denied; a row, not a
   hazard). Within the gated case (the re-attempt's C-18
   precision:
   where only ONE slot of the pair is stolen — the flagship
   $37-only case — the control pair it then loads is SHIFTED by
   one word, so its subsequent behavior follows the sheared data;
   bounded by CC-21's field restart, memory never written, nobody
   denied). A stolen word shifts the data stream — the
   deterministic rendering of "blocked out"; conventions row. Per state, as
   (line, slot, action):
   - **FETCH_CONTROL** — at slot A: fetch word → POS-write (the
     write path, one spelling); at slot B: fetch word → CTL-write
     (disarms); `spr_pt += 2` masked per successful fetch; after
     slot B's POSITION passes → WAIT_VSTART.
   - **WAIT_VSTART** — at slot A only: evaluate `vpos == VSTART`
     (9-bit). No match → nothing (the slot stays open, node012B).
     Match → become ACTIVE and perform ACTIVE's slot-A action ON
     THIS SAME LINE (see below). A VSTART already below the beam
     never matches again this field — node00BD's own termination,
     no special case. Disclosed edge: a VSTART equal to the
     control-fetch line itself cannot match (the evaluation point
     has passed); part of CC-21's row — **and the edge's one
     visible cost is a case the hardware itself forbids** (the
     blind review's N-9): node00C4 requires ≥1 blank scan line
     between usages "because the sprite channel needs the time
     during the blank line to fetch the control word describing
     the next usage" — the strongest fidelity argument for the
     slot-A evaluation point, made on the record.
   - **ACTIVE** — at slot A: evaluate `vpos == VSTOP` FIRST. If
     true (this includes the zero-height case VSTOP == VSTART, on
     the VERY line the WAIT matched — rev 1's "next line" wording
     was F-2(a) and is retracted): slot A fetch → POS-write,
     slot B fetch → CTL-write — the reuse/termination pair
     (F-SP4), → WAIT_VSTART. If false: slot A fetch → DATA-write
     (arms), slot B fetch → DATB-write. Worked check, the manual's
     spaceship (F-SP10): control at line 1 (CC-21), WAIT matches
     at line 109 slot A, data lines 109-113 (five pairs — the
     structure's five), VSTOP 114 fetches the terminator pair into
     POS/CTL, VSTART 0 < beam ends the field: 2+10+2 = the
     structure's 14 words exactly.
   - **Frame wrap — CC-21 (F-3's repair, a CONVENTION, numbered):**
     **TWO clauses, not an equivalence (the re-attempt's C-16 — rev
     2's "equivalently" was false for a channel still ACTIVE at the
     wrap, reachable by any VSTOP ≥ 312 or VSTOP < VSTART):**
     (1) every channel `spr_state := FETCH_CONTROL` at the
     **vpos 0→1 boundary**, AND (2) the engine performs **no fetch
     on line 0 regardless of state** — line 0 is unconditionally
     the software's (the demonstration below relies on exactly
     this). A channel ACTIVE across the wrap therefore does NOT
     fetch data on line 0; it is reset at the boundary like every
     other.
     node00BE/00C0 source only the POINTER-rewrite duty — the
     restart line is the AHRM's silence, and that silence is the
     row's trigger (hardware evidence or a primary statement of
     the actual fetch-start line). The chosen boundary is
     DEMONSTRATED against the manual's own sprite_display.asm
     (node02D2): its Copper list — no WAIT before the pointer
     MOVEs (it ends with the end-of-list WAIT) — rewrites all
     sixteen pointer halves on line 0, the 18th MOVE's IR2 landing
     at hpos **$46** (= 4·18−2, exact; C-22), and every channel's
     first control fetch lands at its line-1 slots — all eight
     from FRESH pointers. **Rejected
     rival, recorded: restart at (0,0)** — five of eight channels
     in that same listing (3,4,5,6,7 — verified independently
     twice, slot by slot) would fetch stale or half-updated
     pointers. **That argument alone is decisive.** (Rev 2 also
     claimed the null sprite would stream under (0,0); the blind
     review's N-2 showed that clause was a rev-1 fossil — under
     the BEAM-DRIVEN machine the null sprite is quiet under EITHER
     convention, since slot-A evaluation postdates the control
     load on any restart line; what (0,0) actually costs a
     null-sprite channel is the stale-POINTER re-read past its
     zero longword — a pointer consequence, not a VSTART one.
     Corrected so a future reopening of CC-21 does not weigh a
     phantom.) The null sprite under CC-21: control loads at line
     1 from the fresh pointer, VSTART 0 is below every later
     evaluation point — quiet all field, two fetches per field. Pointers are NOT reloaded
     by hardware — software rewrites them (F-SP7); a stale pointer
     re-reads whatever it points at.
   - NULL storage: no fetch, no pointer advance — but positional
     sequencing still proceeds (bench posture, consistent with
     CC-20 rev 2's denial semantics).
3. **Registers:** the 48 selects join R0411's ONE chipset-owned
   decode table (D4a pays its dividend: memory's router needs no
   edit beyond the table rows). PTH/PTL composing pairs; POS, CTL,
   DATA, DATB direct-register stores WITH their side effects (CTL
   write disarms, DATA write arms) applied identically for CPU,
   Copper and the channel's own DMA writes — one dispatch, three
   writers (F-SP9: manual mode works with SPREN off, which is
   exactly "the write path carries the semantics").
4. **No arbiter change, no trace change:** sprite slots are odd —
   never CPU-eligible, never Copper-eligible *[ADR-0036 A2, R0496: except the one odd slot a nasty-off blitter RELEASED (C-BL22); a transferring sprite closes that clock to the release and defers the grant by one colour clock, denying nobody.]*. Sprites deny nobody;
   only the bitplane engine denies THEM. `steal_wait` is untouched.
5. > **AMENDED by ADR-0030:** this decision's slot identities were
   > computed on the frozen anchors. Under Figure 6-9's corrected
   > map, node0089 is exact from BPU≥2 and vacuous at BPU 1, sprite
   > 6 is NEVER touched by a $30 window, and the $18 clamp sits
   > INSIDE the sprite region — refresh, disk, audio AND SPRITE 0
   > are structurally beyond any DDF program's reach ("most of the
   > sprites", 7 of 8, the caption's own arithmetic). The
   > derivation's LOGIC survives; the identities move.

   **SRC-1 DISCHARGED by derivation (F-SP12):** at DDFSTRT $30
   (lores) the fetch unit's odd cells are $31=P4, $33=P2, $35=P3,
   $37=P1 (R0410's frozen `k_bpl_cell_plane_lores`, one spelling) —
   plane 1's cell $37 hits sprite 7 at EVERY depth (node0089's
   sentence, true unqualified); BPU≥2 adds $33 → sprite 6
   (node012B's "one or more of the highest-numbered sprites").
   The sources converge (with node0088's own NOTE as a third
   voice — C-1), so **SRC-1 CLOSES as a source conflict** — and the
   residual MIGRATES to I-9's row (the reviewer's C-11: every
   "which sprite" answer rests on the assignment I-9 supplies;
   I-9's trigger — hardware evidence or a legible Figure 6-9
   re-read — inherits the question).
   Corollary, stated: the hardware clamp $18 (R0410) is exactly the
   sprite region's start — refresh, disk and audio slots are
   STRUCTURALLY untouchable by any DDF program.
6. **Deferred, named (the F-SP11 list):** serial output and all
   video semantics (Denise release); the DMA-off vertical bar; the
   blitter's use of open odd slots (blitter release); collision and
   priority registers (CLXCON/CLXDAT/BPLCON2's sprite fields —
   Denise/collision release).

   > **Annotation, 2026-09-03 (R0428 Gate 3, ADR-0038's Amends
   > header, applied in place — this ADR is frozen and is not
   > rewritten).** The list above has **four elements**, and all four
   > are now dispositioned:
   >
   > 1. *serial output and all video semantics* — **DISCHARGED at
   >    R0428** (ADR-0038 D3/D4/D5): the horizontal comparator, the two
   >    parallel-to-serial converters, the two-bit and attached
   >    four-bit colour codes, colours 16–31, the fixed inter-sprite
   >    priority, the display-window clip and the merge into the
   >    Display Representation.
   > 2. *the DMA-off vertical bar* — **DISCHARGED at R0428**, and it
   >    emerges rather than being implemented: the channel stays armed,
   >    so the comparator reloads the unchanged holding registers on
   >    every line (node00BE, F-DS8).
   > 3. *the blitter's use of open odd slots* — **DISCHARGED at
   >    R0426** (ADR-0036, annotated there).
   > 4. *collision and priority registers* — **HALF discharged.**
   >    BPLCON2's sprite fields PF2P2-0 and PF1P2-0 are consumed at
   >    R0428 (ADR-0038 D2/D4); **CLXCON and CLXDAT stay deferred to
   >    R0429**, which reads `den_spr` and `den_code`.
   >
   > So F-SP11 retains exactly one open item after R0428: CLXCON /
   > CLXDAT. `spr_armed`, HSTART and ATT are consumed at last, and the
   > stored-not-consumed row for SRC-3 (SPRxCTL bit 3) stands
   > unchanged — Appendix C explains it as ECS's SHSH0 (ADR-0038's
   > F-DS12), and ECS is out of Roadmap §12 scope.
   >
   > **Annotated again by R0429 (ADR-0039 D2), 2026-09-04: item 4 is
   > now FULLY discharged and F-SP11 CLOSES.** CLXCON $098 and CLXDAT
   > $00E are claimed and consumed — by `den_collide`, from the
   > period's own planar code and sprite presence rather than from the
   > two buffers this annotation named (ADR-0039 D1's C6). The list has
   > no open element left; SRC-3's stored-not-consumed row is
   > unaffected and stands.

## Alternatives rejected

- **(A) Per-CCK 227-entry sprite slot table** — rejected: derived
  data; I-9's pair arithmetic is the source-shaped statement
  (R0410's Alternative E precedent).
- **(B) Fetch-driven sequencing** — rev 1's stall ("no state
  change on a denied slot") in either variant: it is rejected at
  rev 2 because F-2(c) showed its consequence — a persistently
  denied slot B (the release's own flagship case, sprite 7 under
  DDFSTRT $30) never reaches its VSTOP transition and walks memory
  to the frame wrap. The BEAM-DRIVEN reading (CC-20 rev 2) is also
  the source-shaped one: node00C8's comparisons are beam
  comparisons, not fetch counts. Recorded in the row; hardware
  evidence discriminates the data-stream detail.
- **(C) Hardware pointer reload at VB** — rejected: F-SP7's sources
  say the processor/Copper must rewrite pointers each VB; a
  hardware reload would be fabricated convenience (§6.4).
- **(D) Modelling arm/disarm only for CPU writes** — rejected: the
  DMA channel's own writes go "into SPRxPOS and SPRxCTL"
  (node00C8) — one write path, one semantics, or the two-spelling
  defect returns.

## Future implications

- **Denise depends on CC-20's gate-off freeze already:** node00BE's
  DMA-off vertical bar (the last-fetched line kept displaying) is
  renderable by the Denise release ONLY because gate-off leaves
  `spr_data`/`spr_datb` intact — the freeze reading decided here is
  load-bearing for that future release, stated so it is not
  rediscovered (the blind review's N-4a).
- **The blitter release inherits a structural constraint on
  `spr_tick`:** it will need "was the odd slot REQUESTED"
  (node012B's open-slot rule, C-15), which today's engine does not
  record; adding a request/claim scalar then must not change
  today's observable behavior (N-4b).
- **I-9 moves three things together:** if the per-sprite slot
  assignment ever inverts, the steal table AND the CC-21
  demonstration move with it — they share the assignment (N-4c).
- **Everything derived here is conditionally correct GIVEN R0395's
  frozen parity reading of Figure 6-9** (fixed channels on the odd
  positions, sprites at $19-$37 — F-13's settled resolution,
  inherited not reopened). A future legible re-read of the figure
  that moves the region moves this release's derived content
  wholesale; nothing outside `am_chipset.c` would move (N-4d).

## Consequences

- Blast radius: `am_chipset_t` (7 scalars ×8), the decode table's 48
  rows, `spr_tick` + its call, the state-machine constants. NO bus,
  arbiter, memory-router or trace change (Decision 4 — and unlike
  R0411, this time the claim is structural: odd slots).
- The TEN `machine_state_equal` memcmps (test_copper added the
  tenth at R0411 — the reviewer's C-6) cover the new state
  automatically. **The casualty prediction, corrected (C-7):**
  test_copper and test_bitplane_dma never set SPREN and stay
  numerically untouched; `tests/machine/test_agnus_skeleton.c`
  DOES — two live DMACON sites ($FFFF at 691, $83FF at 748) that will arm
  eight channels on pointer 0 after this release — the third
  ($FFFF at 764) is the BENCH write, swallowed by the placeholder
  with no chipset attached, and cannot arm anything (the
  re-attempt's C-21). Sprites cannot hang the bus (odd slots), so the risk is
  STATE CHURN in determinism comparisons, not a hang; Gate 3
  sweeps those sites deliberately (the R0411 park precedent) and
  reports what it finds rather than discovering it.
- **The chip-column rule, stated once (C-13):** a register is
  modelled in the chipset when AGNUS'S OWN DMA WRITES IT
  (BPLxDAT's exact precedent — column D, modelled at R0410;
  SPRxDATA/DATB are node00CF's "holding registers for the data
  obtained by DMA cycles"); a pure-Denise CONTROL register with no
  Agnus writer (BPLCON1/2, CLXCON/CLXDAT) stays deferred. §15.6
  ownership: the chipset owns all 56 new fields; Denise, when it
  arrives, is a READER, never a second owner.

  > **Annotated by R0429 (ADR-0039 D2), 2026-09-04:** the RULE stands
  > unchanged and is unamended; its example list is now entirely
  > HISTORICAL. BPLCON1/2 were claimed at R0427 and CLXCON/CLXDAT at
  > R0429, each by the release that CONSUMED it — which is the rule
  > running its course, not an exception to it.

  > **AMENDED IN PLACE by ADR-0033 D8 (R0418) — RATIFIED by
  > Francesco, in writing, 2026-08-29, together with R0418.** C-13's admission
  > test above ("Agnus's own DMA writes it") does not admit
  > JOY0DAT/JOY1DAT/JOYTEST, which R0418 must model: they are
  > Denise-column registers (node0060), their quadrature pins enter
  > Denise physically (node023C), and no Agnus DMA writes them.
  > R0418 therefore adds a SECOND admission clause rather than
  > arguing that C-13's spirit survives: *a register housed in
  > Denise that no Agnus DMA writes and that carries no display
  > semantics, whose stored state is authored CONTINUOUSLY by an
  > external input pin, is modelled with the port it serves rather
  > than with the chip that houses it — together with any
  > write-only register whose sole effect is to write that same
  > state.* ("Continuously", not "solely": JOYTEST is a CPU write
  > that also authors JOYxDAT's upper bits, so "solely" would be
  > falsified by the very register the trailing clause admits. What
  > marks these registers is that a pin authors them even when no
  > CPU write occurs.) Grounds: the
  > manual's own functional roster groups JOY0DAT/JOY1DAT with the
  > Paula port registers as the controller-port registers
  > (node017E); node0038's Denise sampling table is self-described
  > "for reference only and should not be needed by the
  > programmer"; and no corpus node ties them to any display
  > function. C-13's last sentence is unchanged and still governs:
  > exactly one owner, Denise a READER when it arrives.
  > BPLCON1/2 and CLXCON/CLXDAT stay deferred exactly as before —
  > they are display control, which the new clause excludes (**R0429,
  > 2026-09-04: dated at R0418; all four have since been claimed by
  > the releases that consume them, R0427 and R0429 — the clause's
  > exclusion is what deferred them, not what forbade them**). So is
  > DENISEID ($07C): Denise-housed, no Agnus writer, no display
  > semantics, but no continuous pin author either — it is excluded
  > by the clause's own positive test, which is the negative test
  > the wording was chosen to pass.
- **Why 48 explicit decode rows (C-14):** the sprite range would
  decode arithmetically in four lines, but explicit rows are the
  table's own idiom (greppable, uniform with the existing 40, the
  R0410 Alternative-E argument in reverse: the table IS the
  spelling); a mixed table — rows here, arithmetic there — would
  be two spellings of one map. Chosen, not assumed.
- **The observability gap, named as a deferral (C-15):** sprite
  DMA has no bus-trace representation and cannot acquire one from
  `steal_wait` (it never contends with the CPU). The blitter
  release inherits the question — it needs "was the odd slot
  REQUESTED" (node012B's open-slot rule) — and owns the decision
  of a claim/request scalar then. Row at freeze.
- **Stored-not-consumed state, named (C-12, the LACE/I-6
  precedent):** `spr_armed` and HSTART are stored with their write
  semantics but consumed by nothing until Denise; each F-SP11
  deferral names its owning release in the row (serial output,
  colors, priority, DMA-off bar, collision → the Denise/display
  release; open odd slots → the blitter release).
- Rows at freeze: I-9 (slot order, INHERITING SRC-1's residual —
  C-11), CC-19 (FETCH_CONTROL = 0; trigger: hardware evidence; owner: the milestone release flow — the CC-17 shape, C-24), CC-20 rev 2 (beam-driven
  sequencing; denied slot = no fetch, no advance, sequencing
  proceeds; trigger: hardware evidence on the denial
  micro-consequence; owner: the milestone release flow — N-3),
  CC-21 (the vpos 0→1 restart, its rejected rival, the
  VSTART-equal-to-fetch-line edge; trigger: hardware evidence or a
  primary statement of the actual fetch-start line; owner: the
  milestone release flow — N-3), SRC-1 closure, SRC-3
  (the bit-3 disagreement), C-15's trace deferral, C-12's
  stored-not-consumed rows.
- §16.2 trend, named honestly: `am_chipset.c` reaches **2419**
  lines with this engine (Gate 3's measured figure; the rev-3
  estimate said "passes 2100"); keeping it in place is the smallest correct
  change today, and the split question belongs to a future
  maintenance release, not this one.
- Gate 2: independent review before freeze (R0398). Gate 3: Opus
  per rule 13 (genuinely new engine + 48-register decode growth).
