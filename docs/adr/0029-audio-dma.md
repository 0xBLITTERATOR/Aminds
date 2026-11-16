# ADR-0029 — Audio DMA: the four-channel state machines

- **Status:** **RATIFIED by Francesco, in writing, 2026-08-28**
  ("Ratifico ADR-0029"). Previously: Accepted subject to
  ratification (2026-08-28,
  revision 4 + the attempt-4 condition pass; Gate 2 attempt 4
  returned PASS WITH CONDITIONS — both arithmetic blockers verified
  repaired by a second, independently written simulator agreeing
  event-for-event; six editorial conditions, all applied).
  Revision 3
  applied attempt 2's four blockers (B-1's literal print with
  SRC-5; D9; the acceptance-item survivals); revision 4 applies
  attempt 3's two (B-5: SRC-6 and the re-derived cadence; B-6: the
  block-done instant resolved with node0013, all sources
  reconciling). Revision 1
  FAILED Gate 2 on four blockers (report archived in the release's
  docs/): F-1 a napnav inversion in the arc transcription (proven
  at 16×); F-2 the exit arc's provenance false — the figure
  literally prints `perfin · /(AUDxON + /AUDxIP)` and rev 1 invented
  a print-artifact story around the same De-Morgan-equal answer;
  F-3 Gate 0 reopened — the corpus was text-complete, not
  source-complete, Figure 6-9 had never been read, and I-10 rested
  on an unsourced comment (the repair became R0414, the grid anchor
  corrective, RATIFIED — audio anchors $0D-$13, the assignment now
  a transcription, I-10 discharged); F-4 the interrupt derivation
  and tick ordering undecided. Rev 2 carries the BINDING arc table
  in this document (F-6), decides the derivation route (D7), fixes
  the attach delivery instant (F-5), the state encoding (F-11), the
  thirteenth field (F-12), and the ADR-0008 disposition (F-7).
- **Ground truth:** R0413's record F-AU1…F-AU15 (as repaired) +
  R0414's ratified reading; Figure 5-8 read at up to 16× (both
  Gate 2 crops archived); R0407's interrupt backbone; R0412's
  engine precedents.

## Context

The audio channels are a THIRD engine class: four per-channel state
machines (Figure 5-8, one per channel, clocked at CCK) that RAISE
REQUESTS, consume one fixed odd slot per line each ($0D+2x — R0414's
transcription), and count period/length internally. The first engine
that both WRITES and READS the interrupt latch (AUDxIR out, AUDxIP
in). No audio output device exists: the observables are slots,
storage reads, counters, interrupts, and the attach dataflow.

## Decisions

1. **State (per channel ×4, FOURTEEN fields — F-12, amended at
   Gate 4):** the fourteenth, `aud_datpend` u8, was found
   STRUCTURALLY REQUIRED at Gate 3: D2 uses AUDxDAT both as a
   CAUSE (001→101, 101→010) and as a GATE (011→010's triple),
   meaning "a word has arrived and not been consumed" — a fact
   that must survive across colour clocks and that none of the
   thirteen can carry (`aud_dat` holds the datum with every value
   legal; `aud_dr` is non-complementary under D9's re-raise).
   Corroboration: the attempt-4 reviewer's independent simulator
   required the same field (`dat_pending`). The blast radius
   becomes 14 fields ×4 + adkcon. software
   registers `aud_lc` u32 (LOCATION, composed under
   `AM_CHIPSET_BPL_PT_MASK` — bits 18:1, bit 0 forced, the one
   frozen spelling of the chip-pointer shape, F-14), `aud_len` u16,
   `aud_per` u16, `aud_vol` u16 (raw store; the 65-level encoding
   is DAC-side, stored), `aud_dat` u16 (holding latch,
   CPU-writable); working state `aud_ptr` u32 (the back-up
   location), `aud_lencnt` u16, `aud_percnt` u16 **[annotated by ADR-0041 Amendment A1 (R0559), RATIFIED by Francesco 2026-11-15: renamed `aud_percnt_stored`; its exact value - the working counter this decision ratified - is `am_chipset_aud_percnt`, the stored counter minus the deferred countdown's debt for a non-quiet channel]**, `aud_outbuf` u16
   (pbufld's target, stored-not-consumed), `aud_state` u8,
   `aud_dr` u8, `aud_dmasen` u8 (the restart-request flag — the
   figure's own `dmasen` signal; **its RULE, stated (m-11): set at
   000→001 and whenever lenfin holds at a request-raising arc,
   cleared when the request is served** — node00F2's "a DMA restart
   request goes to Agnus along with the regular DMA request"; a
   field, not derived from lenfin, because 000→001 sets it outside
   the lenfin case),
   `aud_intreq2` u8. **The state ENCODING is the figure's own
   sq2-0 codes (F-11): IDLE=0 (000 — CC-23's pin), DMA_START=1
   (001), OUT_HI=2 (010), OUT_LO=3 (011), FIRST_DISCARD=5 (101)**
   — `aud_state` IS the hardware's state register, and the three
   unused codes (4, 6, 7) are UNREACHABLE rather than
   unrepresented. Plus `adkcon` u16 (reset 0; SET/CLR idiom;
   ADKCONR reads it): audio bits 0-7 live in the attach dataflow;
   bits 14-13/12/10/9/8 stored for THE DISK release; **bit 11
   (UARTBRK) stored for THE SERIAL release (F-13** — rev 1
   mis-owned it to disk**)**.
2. **THE BINDING ARC TABLE (F-6 — this table, not the research
   record, is the normative spelling; the record cites it).**
   Parentheses = cause, brackets = action; all signals per the
   figure's glossary; verified jointly by two independent reads
   (the release's and its Gate 2 reviewer's, at up to 16×):

   | arc | cause | actions |
   |---|---|---|
   | 000 self | — | [percntrld] |
   | 000→001 | (AUDxON) | [lencntrld, AUDxDR, dmasen, percntrld] — the figure's NOTE: except here, dmasen is true only when lenfin=1; **AUDxDSR = AUDxDR·dmasen** |
   | 001→000 | (/AUDxON) | — |
   | 001→101 | (AUDxON·AUDxDAT) | [AUDxIR — the latch interrupt (F-AU14a: fires on the FIRST arrival, which IS "immediately after the copy" — one instant, two tellings), lencount if /lenfin] — the PIPELINING DISCARD |
   | 101→000 | (/AUDxON) | — |
   | 101→010 | (AUDxON·AUDxDAT) | [volcntrld, percntrld, pbufld1, AUDxDR if napnav; **lencount if (/lenfin·AUDxDAT) — NOT printed on the figure's arc: SRC-6's divergence, the prose's per-arrival rule (D9); without it every first pass reads one word past the block**] |
   | 010 self | — | [percount], [penhi] |
   | 010→011 | (perfin — DERIVED, not printed: no cause appears on this arc; node00F2's "transitions … occur whenever the period counter counts down to one" supplies it, M-2a) | [pbufld2 if AUDxAP; AUDxDR if (AUDxAP·AUDxON); percntrld; AUDxIR if intreq2-occurred·AUDxAP·AUDxON; **AUDxIR if (AUDxAP·AUDxON)** — the LITERAL print (attempt 2's B-1: AUDxON is NOT overlined here, proven three ways; rev 2 wrote /AUDxON by symmetry with the 011→010 manual arc — **SRC-5**, the recorded divergence: the literal print wins per §6.4, the symmetry question and node00F2's silence on manual-mode attach interrupts are the residual; trigger: hardware evidence; owner: the milestone release flow)] |
   | 011 self | — | [percount], [/penhi] |
   | 011→010 | (perfin·(AUDxON + /AUDxIP)) | [lencntrld if (lenfin·AUDxON·AUDxDAT); lencount if (/lenfin·AUDxON·AUDxDAT); intreq2 if (lenfin·AUDxON·AUDxDAT); pbufld1 (the print is bare `pbufld`; the 1 is DERIVED from the glossary — pbufld2 is defined as 010→011-only — M-2b); AUDxDR if (AUDxON·napnav); percntrld; AUDxIR if intreq2-occurred·AUDxON·napnav; **AUDxIR if (napnav·/AUDxON)** — F-1's correction, napnav NOT negated |
   | 011→000 | (perfin·**/(AUDxON + /AUDxIP)**) = perfin·/AUDxON·AUDxIP — the literal transcription, one De Morgan step (F-2) | — |
   | 000→010 | (AUDxDAT-write·/AUDxON·/AUDxIP) | [volcntrld, percntrld, pbufld1, AUDxIR] — direct mode, the same machine |

   > **RETRACTED at rev 4 (attempt 4's B-7):** this paragraph's
   > original first sentence — "AUDxIR goes out as the LAST word
   > STARTS output" — was rev 2's F-AU14b reading, withdrawn by
   > D9's resolution: AUDxIR fires ONE WORD PERIOD LATER, at the
   > boundary where the last word has been USED (the intreq2
   > pipeline; node0013's "words outputted = length" — the
   > load-bearing clause, m-13). What fires as the last word
   > starts output is the RESTART request.

   Terminal count
   (F-AU14c): perfin at VALUE 1, the value itself counted — the
   manual's own 124-ticks arithmetic requires it.
3. **The fetch:** a pending `aud_dr` is SERVED at the channel's own
   slot ($0D+2x) if AUDxON: with `aud_dmasen` pending, `aud_ptr :=
   aud_lc` (masked) FIRST — AUDxDSR; then
   `am_memory_storage_read16(aud_ptr)` → the AUDxDAT-arrival event,
   `aud_ptr += 2` masked, flags cleared. NULL storage: request
   stays pending (bench posture). CC-22 (the disclosed timing
   posture, with BOTH readings of the "14 clocks" sentence on the
   record — F-AU15): the word is delivered the same CCK as the
   slot.
4. **Attach (F-5's repair — the delivery INSTANT is the modulator's
   PERIOD TIMEOUT, node00E7's own sentence, NOT the fetch
   arrival):** attach volume delivers at **pbufld1 — all three of its sites:
   011→010 (the steady cadence), 101→010 and 000→010 (the entry
   loads; attempt 2's m-4)**;
   attach period at **pbufld2 (010→011)**; the delivered word goes
   into the NEXT channel's `aud_vol` / `aud_per` back-up latches
   through the write path's own stores (the glossary's percntrld:
   "can also be written by attach mode"). Both-attached alternates
   per the arcs. Channel 3 attaches to nothing (output disabled
   only). "Register-observable" means observable in MODEL state —
   AUDxVOL/AUDxPER are W-only to the program.
5. **Registers:** 24 audio selects + ADKCON + ADKCONR join the ONE
   decode table: AUDxLCH/LCL composing pairs; LEN/PER/VOL direct
   stores; **AUDxDAT's write is the machine's own event** (manual
   entry; holding-latch reload); ADKCON SET/CLR, ADKCONR read.

   > **Annotated 2026-09-04 (R0432, ADR-0041; *attempt 2: O-3*).**
   > "One spelling, three writers" — the CPU, a Copper MOVE and the
   > channel's own DMA delivery all reaching one write case — became
   > LOAD-BEARING FOR CORRECTNESS at R0432, having been a tidiness
   > decision until then. The attach delivery composes its select in
   > `aud_deliver` and goes through `am_chipset_custom_write`, so
   > `aud_per` and `aud_vol` have exactly ONE non-reset writer each;
   > that is what lets ADR-0041 D2's six-register invalidation rule
   > catch a delivery into a quiescent channel with no rule of its
   > own. A future release that "optimises" `aud_attach` into a direct
   > store would break the quiescence gate silently — which is why
   > that exact edit is one of R0432's Gate 3 mutations, and is
   > caught. Nothing in D5 changes; what changes is what depends
   > on it.
6. **No arbiter, trace, bus or router change** — structural (odd
   slots; the delegation routes by offset; audio slots sit below
   the DDF clamp, so not even the bitplane engine can touch them —
   R0414's invariant covers audio).
7. **The interrupt derivation and the tick order — DECIDED (F-4):
   `aud_tick` runs BEFORE the CIA/VERTB derive block in
   `am_chipset_tick`, feeding the same `changed` path.** ADR-0023
   D3's "exactly two derivation points" SURVIVES UNAMENDED: an
   AUDxIR raised at CCK N enters the SAME CCK's derived IPL (the
   derive block follows), and the write-path tail remains the
   second point. The ordering contract, both directions (§16.4):
   OUT — audio's interrupt is derived the same CCK it is raised;
   IN — `AUDxIP` reads the live INTREQ at `aud_tick`'s point, so a
   Copper MOVE into INTREQ (which lands later in the CCK, via the
   write-path tail after `cop_tick`) or a CPU write is first seen
   by the machine at N+1 — the same N+1 shape as the sprite
   engine's register contract. Audio needs no `bpl_claimed` (its
   slots are structurally un-claimable, D6), so running before
   `bpl_tick` disturbs nothing. **The REGISTER half of the
   contract (attempt 2's M-3 — rev 2's "cop_tick never touches
   audio state" was FALSE: a Copper MOVE reaches AUDxLC/LEN/PER/
   VOL/DAT, DMACON and ADKCON through the write path):** a Copper
   or CPU write to any audio register at CCK N lands AFTER
   `aud_tick`'s point in the tick, so the machine first sees it at
   N+1 — the same shape as the sprite and Copper contracts.
   **AUDxIP's sampling (M-4): read LIVE, once per channel per arc
   evaluation, at `aud_tick`'s point**; the four channels touch
   disjoint INTREQ bits (7+x) and disjoint state, so their order
   among themselves is FREE — stated, not accidental.

   > **AMENDED 2026-09-04 — the sentence above is WITHDRAWN, and this
   > is a ratification act of its own** (Francesco, "i ratificate, go
   > ahed", taken on the summary that presented ADR-0041 and this
   > amendment together as two acts; R0432, ADR-0041's *attempt 2:
   > C-1*). **The order among the four channels is ASCENDING and it is
   > LOAD-BEARING.**
   >
   > What was wrong, and how it was found. The freedom claim rested on
   > the disjointness of INTREQ bits, state and slots — all three of
   > which are true — and on the code comment's own further reason
   > for the one thing that DOES cross channels, the attach delivery:
   > *"a back-up latch neither channel's arcs read within the same
   > colour clock, because both are consumed at reload points of the
   > receiving channel's own later arcs"*. That reason is FALSE. The
   > receiving channel's **000 self-arc is a reload point and it is in
   > the same colour clock**, and so is its own `percntrld` at
   > 010→011. R0432's Gate 2 reviewer rebuilt the ungated engine with
   > `aud_tick`'s loop REVERSED and changed nothing else: two
   > attach-linked channels at equal periods — how a modulator drives
   > its carrier — diverge on **321 of 600 colour clocks and never
   > re-converge**, the receiving channel's exit from the main loop
   > and every interrupt and fetch after it moving by hundreds of
   > colour clocks. The difference is GUEST-OBSERVABLE.
   >
   > So the ordering was already load-bearing at R0413, in the
   > ungated model, and this amendment records a fact rather than
   > narrowing a freedom. R0432 adds a SECOND dependency on the same
   > order: its quiescence mask is read PER ITERATION of `aud_tick`'s
   > loop and never snapshotted, so channel x's delivery — which
   > routes through `am_chipset_custom_write` and clears channel
   > x + 1's bit there — lands before channel x + 1's own iteration
   > reads the mask.
   >
   > **What survives unamended:** the disjointness of INTREQ bits,
   > state and slots; `AUDxIP`'s live per-channel sampling at
   > `aud_tick`'s point; the whole write-ordering contract above. The
   > code comment giving the false reason is corrected in place
   > (`src/machine/am_chipset.c`, `aud_tick`'s header).
   >
   > **Rowed as a convention, with an owner and a trigger** (Manifest
   > §16.3), for the live register at R0432's freeze: *"`aud_tick`
   > evaluates the four channels in ASCENDING order, and the order is
   > load-bearing: channel x's attach delivery lands in the same
   > colour clock as channel x + 1's reload arc, and R0432's
   > quiescence mask is read per iteration | convention, R0413
   > (unstated) / R0432 (stated; ADR-0029 D7 amended) | trigger:
   > hardware evidence about the intra-colour-clock delivery/reload
   > order — the AHRM does not settle the race, the four state
   > machines being concurrent in hardware; owner: the milestone
   > release flow."*
   >
   > **The reusable lesson, for the next release that leans on a
   > claim like this one:** an engine's "the order among its
   > channels/units is free" claim must be RE-TESTED, not inherited,
   > by the first release that depends on it. R0432 found this one
   > false the moment it leaned on it.
   >
   > **Annotated in the same act — the "no enable gate" reasoning
   > this decision ratified is SHARPENED, not withdrawn** (ADR-0041's
   > Amends section). `aud_tick`'s own comment records the absence of
   > a gate as deliberate: *"AUDxON is a PER-CHANNEL condition on the
   > arcs themselves … not a freeze switch like SPREN. A channel
   > whose DMA is turned off in mid-output stays in the main loop
   > until its own exit arc fires"* — node00E1's documented behaviour.
   > **Every word of that stays true.** R0432 adds a gate that is
   > keyed on QUIESCENCE, never on the enable: the channel's own
   > state being 000, AND its DMA being off, AND its period counter
   > already equalling its period register. A channel in the main
   > loop with DMA off is not quiescent and runs to its own exit arc
   > exactly as before (asserted, node00E1's case); a channel in 000
   > whose AUDxON has just become true has had its bit cleared by the
   > DMACON write itself, so its 000→001 arc runs on the next colour
   > clock as before. What is skipped is a colour clock on which the
   > ungated model performed exactly `aud_percnt := aud_per` and
   > nothing else — no `changed`, no bus cycle, no interrupt, no
   > other field — and the third term of the predicate is what makes
   > that assignment a no-op. No arc, no action, and no encoding of
   > D2 changes.
8. **ADR-0008's HAL disposition (F-7 — the review half, discharged
   at rev 1's Gate 2 and recorded here):** the trigger ("a real
   reason to call a platform service") has NOT fired — this
   release gives audio no output; the DAC path is
   stored-not-consumed. The trigger RE-POINTS, explicitly, to the
   release that gives audio a physical output (bare-metal audio),
   PAIRED with SRC-4's stereo-side resolution which that release
   also owns. Francesco's acknowledgment of this re-pointing is
   suspended at his instruction, flagged in the state file.
   **[R0437 2026-09-05, ADR-0045 D5:** the DAC path is now CONSUMED
   into a machine-side representation (`am_chipset_audio_output()`,
   the audio analogue of `am_chipset_display_line`), and SRC-4 is
   discharged, but the ADR-0008 HAL trigger STILL has not fired —
   R0437 builds no HAL boundary and no Pi 4 audio device. The
   trigger re-points once more, now to the next Platform Output
   release (the HAL audio sink on the ADR-0044 display-sink pattern
   plus the Pi 4 audio device), which consumes this representation
   and is where the trigger actually fires.**

9. **THE SECOND WORD'S REQUEST — the Agnus pipeline decision
   (attempt 2's B-2), REVISED at rev 4 (attempt 3's B-5/B-6 — the
   rev-3 cadence contained two arithmetic errors, both caught by
   the reviewer's mechanical execution of D2's own table):**
   node00F2: "State 101 is entered as soon as this word arrives; **a
   request for the next data word has already gone out**." Decision:
   **serving a fetch while the machine is in state 001 RE-RAISES
   `aud_dr` immediately** — "in state 001" evaluated at the MOMENT
   OF SERVICE, before any arrival-driven transition of the same CCK
   (M-10's pin: within the tick, service precedes arrival
   processing); in every other state, requests are raised only by
   the arcs.

   **SRC-6 — the length counter counts ARRIVALS (node00F2's prose
   over the figure's arc silence):** the prose is explicit and
   universal — "The length counter counts down once with each word
   that comes in" — and the figure itself counts the 001→101
   arrival (the discard's `lencount`), so its OMISSION of a
   `lencount` on 101→010 is an asymmetry, not a statement; the
   table's literal reading would make every first pass read ONE
   WORD PAST the block's end — an unsourced observable no document
   describes. The model therefore adds the 101→010 arrival's
   decrement, **gated as the sibling rows are: lencount if
   (/lenfin · AUDxDAT)** (attempt 4's M-13 — ungated, LEN=2 drives
   the counter through 0 and no block-done ever fires). Divergence recorded: winner the prose, on the three
   grounds above; trigger: hardware evidence; owner: the milestone
   release flow.

   **The cadence, RE-DERIVED under SRC-6 and CONFIRMED by two
   independently written CCK-level simulators** (LEN = **N ≥ 3**,
   LC = A — attempt 4's M-14 narrowed the range; the attempt-4
   simulator is archived as `docs/evidence/sim4.py`, m-15): first pass fetches exactly N words — A, A+2, …,
   A+2(N−1) — then A again at the restart fetch; W1 = M[A] is
   DISCARDED (and consumes a length count); the first pass OUTPUTS
   words 2…N (N−1 words); every later pass outputs all N.
   **lenfin lands at W(N)'s boundary — the boundary where the LAST
   word starts output** — where [lencntrld, intreq2, AUDxDR·dmasen → the RESTART request]
   fire — **ptr := A happens at the request's SERVICE, the next
   slot, not at the boundary** (m-16; items 4/5 already say it).

   **The block-done instant, RESOLVED (B-6 — F-AU14b re-opened
   with node0013 in the tiebreak, and the sources RECONCILE):**
   the intreq2 pipeline (the figure: intreq2 at the lenfin
   boundary, AUDxIR at the NEXT 011→010; the glossary: "Request
   comes out after the next 011→010 transition") puts **AUDxIR one
   full word period AFTER the last word begins output — at the
   boundary where the last word has been USED**, which is
   node0013's own wording — **its load-bearing clause "words
   outputted = length"** (m-13: "has been used" alone could name
   the earlier pbufld; the count condition cannot) and node016B's ("has been
   accessed"). node00F2's "The request goes out just as the last
   word of the waveform starts its output" refers to the **DMA
   RESTART request** — which, under this cadence, goes out at
   EXACTLY that instant (the lenfin boundary). Three sources and
   the figure agree; no residual divergence remains. Rev 2's
   F-AU14b resolution (which read the sentence as AUDxIR's
   instant) is RETRACTED.

   **The N = 2 edge, DERIVED (M-14, F-17's style — so Gate 3 does
   not discover it):** at LEN = 2 the counter reaches 1 at the
   DISCARD, so lenfin holds already at 101→010 — an arc printing
   neither lencntrld nor intreq2. Executed consequence: AUDxIR
   arrives TWO word periods after W(2) starts output; two
   consecutive restart fetches both read A; the pass after lenfin
   outputs W1 twice before settling into the correct steady
   cadence. A property of the figure's own table, not of SRC-6;
   disclosed; no named vector uses LEN = 2. N = 1/N = 0 remain
   covered by F-17's wrap derivation.

## Alternatives rejected

- **(A) A simplified "block player"** — rejected: the figure IS the
  source's own presentation; the latch interrupt, the discard,
  direct mode and attach all fall out of the machine.
- **(B) A sequential state enum with the codes as annotation** —
  rejected at rev 2 (F-11): the figure's sq2-0 codes cost nothing,
  make `aud_state` the hardware's own register (Historical
  Fidelity), and turn the three unused states from "unrepresented"
  into UNREACHABLE — a stronger statement. (Rev 1's alternative —
  representing the unused states — is moot under the encoding.)
- **(C) Serving requests at a floating per-line point** — rejected:
  the grid slot is frozen data; the fetch CCK is observable.
- **(D) Modelling the 14-clock return skew** — rejected (CC-22):
  the source is ambiguous between skew-after-slot and
  transfer-to-slot latency (F-AU15 records both readings); no
  primary source gives per-state CCK placement; §6.4.
- **(E) Deriving dmasen from lenfin instead of a field** — rejected
  (F-12): the 000→001 arc sets dmasen OUTSIDE the lenfin case (the
  figure's own NOTE), so a derivation would special-case exactly
  where the source doesn't.

## Consequences

- Blast radius: `am_chipset_t` (14 fields ×4 + adkcon — the
  fourteenth amended in at Gate 4), 26 decode
  rows, `aud_tick` + its call BEFORE the derive block. The
  interrupt backbone is REUSED (bits 7-10, level 4 — no
  INTENA/INTREQ change; ADR-0023 D3 survives unamended, D7).
- The ELEVEN `machine_state_equal` memcmps cover the new state
  automatically. **The casualty, named precisely (F-15/F-17):**
  `test_agnus_skeleton.c:837` writes DMACON $87FF (AUD3-0 set) and
  line 848 asserts `INTREQR == VERTB` EXACTLY — after this release
  each channel runs 000→001→(fetch at its slot from address 0)→101
  raising AUDxIR, so INTREQ bits 7-10 latch and THAT ASSERTION
  BREAKS; the repair (park or expectation update) is Gate 3's,
  minimal and reported. `test_sprite_dma.c:2000`'s churn-guard
  comment ("no memory is read into anything") also stops being
  true of the machine — its predicate survives, its comment is
  amended. **LEN=0/PER=0, stated (F-17):** counters loaded with 0
  wrap to $FFFF and run 65,536 counts (lenfin/perfin fire at 1) —
  the casualty machines are TAME (one sample per 65,536 CCK — the
  value 1 counted as a tick, F-AU14c's own convention), derived
  here so Gate 3 does not discover it.
- Rows at freeze, each with owner and trigger (F-18): CC-22 (both
  readings; trigger: bus-trace-level audio evidence; owner: the
  milestone release flow), CC-23 (IDLE=0; trigger: hardware
  evidence; owner: flow), SRC-4 (stereo sides; trigger: the
  bare-metal audio-output release; owner: that release —
  **DISCHARGED at R0437, ADR-0045 D4, 2026-09-05: 0 and 3 = LEFT, 1
  and 2 = RIGHT, on Historical Fidelity (§7.3 #1); the web AHRM's
  R-L-L-R is the recorded web-edition error, the printed HRM 1e
  p.136 and real hardware win**), the DAC
  stored-not-consumed bundle (aud_outbuf/aud_vol consumption;
  trigger: the same output release; owner: that release —
  **DISCHARGED at R0437, ADR-0045 D1-D3, 2026-09-05: the
  penhi-selected signed byte is stored in `aud_outsample` at the two
  arc instants and `am_chipset_audio_output()` multiplies it by
  AUDxVOL read LIVE. The volume consumption is a live register read,
  NOT a latch: the deep investigation established that `volcntrld`
  reloads the volume COUNTER's raster phase, not the value, so this
  ARC TABLE IS UNAMENDED and correct as ratified — `volcntrld`
  stays on the two entry arcs only, its "no volume counter exists"
  markers remain literally true, and mid-playback volume envelopes
  (node00E7, RKM node0035) track without a DMA restart**), ADKCON
  disk bits (trigger: the disk release; owner: it), ADKCON bit 11
  (trigger: the serial release; owner: it), **SRC-5** (the 010→011
  attach-interrupt gate: literal print vs symmetry; trigger:
  hardware evidence; owner: flow — attempt 3's M-7), **SRC-6**
  (the arrival-counting rule: prose over arc silence; trigger:
  hardware evidence; owner: flow), I-10 DISCHARGED at R0414 (row
  closes), **the BOTH-ATTACHED length accounting (Gate 3's
  finding, adjudicated at Gate 4): with ATVOL+ATPER on one
  channel, two words arrive per word period but only the 011→010
  arc counts — the pass reads ONE word past the block before the
  restart. No source derives this configuration (D9's derivation
  and both simulators ran napnav=1); the model implements D2's
  table LITERALLY and the suite asserts the observable as
  disclosed-measured-not-sourced; trigger: hardware evidence or a
  primary source on both-attached length counting; owner: the
  milestone release flow**. B-6's question DISSOLVED (the sources reconcile — no
  row needed, the reconciliation recorded in D9).
- Gate 2: re-attempt before freeze. Gate 3: Opus per rule 13 (a
  third engine class). **The Exec-Architecture §25 ratification
  remains suspended at Francesco's instruction.**

## Future implications

- The disk release reuses ADKCON (bits stored) and the
  request-driven fetch shape on the disk slots ($07-$0B since
  R0414).
- Attach delivers INTO latches the DAC path will later consume —
  decided here; the audio-output release must not re-decide it,
  and it inherits SRC-4 and the ADR-0008 HAL trigger together.
- CC-22 pairs with H-M7's 3-CCK pin: bus-trace-level evidence
  reopens both.
