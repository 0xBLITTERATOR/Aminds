# ADR-0023 — The interrupt backbone: INTENA/INTREQ and the derived IPL

> **AMENDED IN PLACE by ADR-0036 (R0426, 2026-09-03) — Decision 3's
> FIRST derivation point MOVES within its own statement.** D3 places the
> in-tick `derive_ipl` call "after the CIA streams and Decision 5's edge
> sampling"; it now sits at the **TAIL of `am_chipset_tick`, after
> `blt_tick`**, where it used to sit immediately after the edge block and
> before the fetch engines. **Decision 3 is NOT otherwise amended**: it is
> still exactly ONE in-tick call, still after the CIA streams and the edge
> sampling, and the second derivation point (`am_chipset_custom_write`'s
> tail) is untouched. The move is required because the BLIT interrupt is
> raised by `blt_tick`, which ADR-0036 D6 places LAST for a structural
> reason (it reads every other engine's claim for this colour clock), and
> because ADR-0036 D8 requires the level to be PRESENTED in the colour
> clock the blit ends in. It is behaviourally invisible to every existing
> source: `chipset->ipl` is written only by `derive_ipl` and read only by
> `am_chipset_ipl`, whose sole non-test caller is outside the tick, and
> `derive_ipl` is a pure function of `intreq`/`intena` — so the
> intermediate level nobody read may differ and the final one cannot. The
> three "BEFORE THE DERIVE BLOCK IS A CONSTRAINT" rationales (ADR-0029 D7
> audio, ADR-0031 D7 disk, ADR-0032 D6 UART) remain literally true: those
> engines still run before the block. `tests/check_blitter_structure.sh`
> asserts the new position structurally.

> **Amendment A1 (R0530) RATIFIED by Francesco 2026-10-06** ("ratifico A1 ad ADR-0023, 1–6 sì", revision 2) — **Decision 5 and interpretation I-4 are replaced: PORTS and EXTER follow the level of the CIA `/IRQ` lines (interpretation I-5); Alternative (A) is withdrawn as rejected; the sentences of the Consequences and Future implications that name I-4 are amended** — annotated inline below and stated in full at the end of this document. Decisions 1–4, 6 and 7 are not amended.


- **Status:** **RATIFIED** by Francesco in writing, 2026-08-27 ("OK
  ratifico ADR-0022 rev 2 e ADR-0023"), with I-4's open edge/level
  question and CC-9's NMI-synthesis consequence explained at
  hand-over (both remain numbered with their discharge triggers —
  ratification adopts the interpretations, it does not close them). Gate history: revision 1 FAILED its
  Gate 2 (four blockers — the `external_ipl` migration executed by
  the reviewer broke the R0353 suite in 31 places; CC-6's "genuine
  silence" premise was false against RKM node030C's warning that
  "clearing could cause the loss of an interrupt on PORTS or EXTER";
  the RESET effect on Paula's registers undecided; `max` composition
  unnumbered). Revision 2 applied all fifteen conditions; the **Gate
  2 re-attempt returned PASS WITH CONDITIONS** (ten, none blocking,
  none decision-changing — the reviewer independently implemented
  this revision and measured the migration at 1 surviving assertion
  against rev 1's 31), applied in this same condition pass.
  Ratification Francesco's.
- **Date:** 2026-08-26 (rev 1) / 2026-08-27 (rev 2)
- **Release:** R0407 (single release: architecture + implementation).
  **Gate 3 on Opus via `gate-new-mechanism-implementation`** — rule
  13's escalation, decided at Gate 0 and expressly confirmed by the
  Gate 2 review's own record (its F-1 demonstrates the migration is
  subtler than it reads).
- **Amends:** **ADR-0022 D7 — consumed** (first of its two successor
  releases, exactly the named scope). **R0353's `am_chipset_t.ipl`
  interface-state contract — superseded** (Decision 4). **R0406's
  machine RESET clause — extended** to Paula's registers (Decision
  6). ADR-0012's interrupt *entry* is untouched (F-II6 confirms it
  verbatim: autovectors $064-$07C).
- **Ground truth:** R0407's research record (F-II1…F-II9) **plus the
  five RKM ch. 26 leaves revision 1 missed** — nodes 0301 (index),
  0304 (priorities/nesting), 0305 (NMI bypasses the 4703), 030A
  (handler D1 = "INTENAR and INTREQR … AND'ed together"), 030C (the
  PORTS/EXTER loss warning) — fetched at Gate 2, verified verbatim by
  this session against the HTML. The record's "complete subtree"
  claim was **false**; the erratum is recorded in the release
  document and the milestone state file (§30.9, the R0404 precedent —
  second occurrence of this failure mode, named as such).

## Context

R0406 left the machine with two live CIAs whose `/IRQ` lines are
computed and unconsumed, and an `ipl` field that is test-driven
interface state (R0353). This release builds the backbone between
them: Paula's interrupt control registers, the documented chain
(F-II6: request latched in INTREQ → gated by INTENA and the master
enable → the priority level placed on IPL2-IPL0), and the PORTS/EXTER
wiring. Paula does not otherwise exist yet; these two registers are
the slice of her the whole machine depends on (Roadmap v1.3 §9 scope;
the milestone's component order).

## Decisions

1. **INTENA and INTREQ live in `am_chipset_t`** as two `uint16_t` —
   **§15.6 assigns "custom registers" to the chipset outright; no
   placement argument is needed** (unlike ADR-0022 D2's device-state
   case, which had to be argued). Scalars: ADR-0022 D2's no-pointer
   constraint holds and `machine_state_equal`'s memcmp covers them
   for free. Stored widths (**interpretation I-3 — over a PARTIAL
   statement, not a silence**; re-attempt condition 6): `intena`
   masks to **$7FFF** (bits 14-0; INTEN is bit 14), `intreq` masks
   to **$3FFF** (bits 13-0). What the sources DO state: node0036's
   table covers "both the request and enable registers" and marks
   bit 14 "Master interrupt (**enable only, no request**)"; node0037
   says "The bit assignments are identical to the enable register."
   The *function* is therefore settled — bit 14 raises no request —
   and I-3 interprets only the residual storage question (whether a
   functionless bit-14 latch physically exists to read back),
   following the functional statement: it does not. Observable:
   writing $C000 to INTREQ reads back $0000 from INTREQR. Reversible
   in one mask; discharge: Paula documentation.

2. **Four register addresses claimed in the $DFF000 window** (DEVICE
   / ARBITRATED, region class untouched): INTENA $DFF09A W, INTENAR
   $DFF01C R, INTREQ $DFF09C W, INTREQR $DFF01E R.

   - **A second resolution level, stated as such:** R0406's shipped
     invariant was "the ONE byte-level resolution the whole timed
     path shares". This release deliberately departs from it, because
     the SET/CLR protocol (F-II2) cannot survive byte decomposition —
     a word write must reach Paula whole. **The new ordering
     invariant, all three clauses (re-attempt condition 3):** the
     timed path resolves (1) **word-level for the $DFF000 window**
     (word accessors), (2) **byte-level for the $DFF000 window** —
     the lane rule below, needed because the byte accessors never
     pass through the word path — and (3) **byte-level for the CIA
     windows**; then storage. Written into `am_memory.c` at the
     resolution site; this ADR is its authority. **Direction
     mismatches, decided:** a read of a write-only address ($DFF09A,
     $DFF09C) and a write to a read-only one ($DFF01C, $DFF01E) fall
     to the window's placeholder ($0000 read / write ignored) — the
     four addresses respond in their documented direction only,
     which is H-M2's placeholder stance applied to direction as it
     already applies to address.
   - **The register semantics live in the CHIPSET, not in memory**
     (§14.2): memory decodes addresses only and calls
     `am_chipset_custom_read/write(chipset, reg, …)`; the SET/CLR
     protocol, the masks, and the derivation are Paula's behaviour
     behind the chipset boundary — R0406's decode-here/behave-there
     precedent (`am_cia_read/write`) applied unchanged. Same attach,
     same bench posture (NULL chipset → placeholder).
   - **Byte READS use the byte-lane model the project already
     reasons with** (ADR-0022 D3, and `am_memory.c`'s own comment):
     a 16-bit register drives both lanes and the 68000 latches the
     addressed one — even byte = D15-8 = high byte, odd byte = D7-0
     = low byte. `move.b $DFF01D,D0` reads INTENAR's low byte. This
     is the lane rule, not a new convention.
   - **CC-7, restricted to byte WRITES** (the genuine silence — no
     cached node states custom-register write width behaviour): a
     byte write to a claimed custom register is **ignored**
     (deterministic; reversible; discharge: documented OCS bus
     behaviour for byte writes to custom registers).
   - **CC-8:** INTENAR/INTREQR bit 15 reads 0 ("has no meaning in
     the read-only addresses", F-II1 — any value licensed;
     deterministic choice; discharge: hardware evidence).
   - Unclaimed addresses in the window stay placeholder — H-M2's
     no-mirrors stance, unchanged.
   - Write protocol per F-II2, transcription: bit 15 SET/CLR; 1-bits
     set or cleared; 0-bits untouched.

3. **The Paula level is an INFERENCE from three sources, labelled as
   such** (rev 1 wrongly said "transcription"): `pending = intreq &
   intena & $3FFF`; INTEN clear → no level (F-II3); else the
   **highest** level over the documented bit→level map (F-II5:
   TBE/DSKBLK/SOFT→1, PORTS→2, COPER/VERTB/BLIT→3, AUD0-3→4,
   RBF/DSKSYN→5, EXTER→6). "Highest" is inferred from: rkm_0303's
   "placing the priority level of the request" (three lines encode
   ONE level), rkm_0304's "interrupts may nest only in the direction
   of higher priority" (the lower stays latched and presents after —
   F-II1's "not automatically reset" closes the loop), and rkm_030A's
   corroboration of the gate itself ("the 4703 INTENAR and INTREQR
   registers values AND'ed together"). Derived eagerly at two
   deterministic points: inside `am_chipset_tick` (after the CIA
   streams and Decision 5's edge sampling) and at the end of any
   INTENA/INTREQ write.

   > **[Amendment A1 to ADR-0023 (R0530), RATIFIED by Francesco 2026-10-06.]** Position unchanged; "Decision 5's edge sampling" is read as "the PORTS/EXTER block" (A1 Amends 7). The text of D3 is not otherwise edited.

   No other path changes the inputs: a CIA
   `/IRQ` *dropping* (ICR read, machine RESET) changes no derivation
   input, because INTREQ is a latch (F-II1).

4. **`am_chipset_t.ipl` stays exactly what its contract says — the
   level the CHIPSET presents — and the connector's drive lives on
   the BUS.** New field **`am_bus_t.external_ipl`** beside
   `prev_ipl` (the bus is where the IPL wires already have their
   sampling history; rkm_0305 confirms the connector "does not pass
   through the 4703 interrupt controller circuitry" — it is a second
   driver of the same three wires, not chipset state, resolving the
   §15.6 question rev 1 left open). **Composition happens at the
   read point** — the boundary poll in `am_machine_step` — never at
   the derivation points, which is what fixes the reviewer's
   measured 31-failure staleness: a level written between steps is
   read by the very next poll. **The composition rule is numbered
   (convention CC-9): bitwise OR of the two 3-bit encoded levels** —
   the wired-lines reading (two drivers on shared active-low lines
   compose per-line, and per-line composition of the encodings is
   OR), consistent with n0152's wired-OR precedent; `max` (rev 1's
   unnumbered choice) is neither sourced nor electrically motivated.
   **Disclosed consequences (§24.3), the full statement (re-attempt
   condition 2):** (i) Paula 2 with connector 5 reads 7 under OR —
   and what that arithmetic MEANS: **OR makes level 7 — the
   unmaskable exception — synthesisable from two sub-7, individually
   maskable drivers** (Paula 3 with connector 4 composes to 7 and
   takes the NMI autovector; measured by the reviewer's probe). A
   future real driver of `external_ipl` (a Zorro card, a debug
   fixture) can therefore manufacture NMIs that violate DISABLE
   critical sections — exactly rkm_0305's warning — so any release
   that gives the field a real driver must confront this
   consequence, recorded here so it is remembered rather than
   discovered. (ii) A connector level held at 7 forces the wires to
   7 regardless of Paula; after the first NMI entry the level-7 edge
   rule presents nothing further and Paula's pending levels are
   masked while the hold lasts — the faithful behaviour of holding
   all three lines low. **Premise honesty:** the wired-AND
   composition of Paula's own IPL output stage with the connector's
   is UNSOURCED — n0152's open-drain statement is about the 8520's
   /IRQ pin, not Paula's outputs — which is precisely why CC-9 is a
   numbered convention and not an inference. Provenance split
   (re-attempt condition 10): rkm_0305 contributes the *bypass* (the
   connector does not pass through the 4703); node0161 the
   same-three-wires topology; the composition rule is CC-9's own.
   node0161's "not generated anywhere in the current system"
   describes Paula alone: under CC-9 a composed 7 IS reachable from
   sub-7 drivers, and the earlier revision's "level 7 remains
   drivable only via the connector" is retracted for exactly that
   reason — level 7 is reachable via the connector alone OR by
   composition. Discharge: A500 schematics / connector drive
   documentation. The R0353 suites migrate `m.chipset.ipl = N` →
   `m.bus.external_ipl = N` (semantics unchanged: present a level,
   observe the poll), plus one assertion that read the chipset
   *field* rather than the presented level, reworded. The Gate 2
   reviewer measured this shape at 1 surviving failure (that
   assertion) against 31 for rev 1's. **Machine reset, decided
   (re-attempt condition 9): `am_bus_reset` clears `external_ipl`** —
   `am_machine_reset` returns the model to power-on posture, and a
   held external drive is not modelled state that survives it (a
   test drives the field afresh after reset if it wants a held
   line). The migrated suite gains an assertion covering exactly
   this — the old "reset zeroes the presented level" check would
   otherwise become vacuous (the reviewer's NF-9).

5. **PORTS/EXTER wiring — EDGE detection, interpretation I-4**
   (replacing rev 1's level-sampling CC-6, whose "genuine silence"
   premise Gate 2 disproved). Each CCK, `am_chipset_tick` observes
   the two CIA `/IRQ` lines and **sets INTREQ bit 3/13 on the
   falling edge** — the transition from released to asserted (CIA-A
   → INT2\* → bit 3, level 2; CIA-B → INT6\* → bit 13, level 6 —
   F-II4).

   > **[Amendment A1 to ADR-0023 (R0530), RATIFIED by Francesco 2026-10-06.]** Replaced by A1.D1: PORTS (bit 3) and EXTER (bit 13) **follow the level** of the CIA `/IRQ` lines — in every colour clock, if the line is asserted and the bit is clear, the bit is set; and in the same colour clock as any INTREQ write, at its tail, if the line is asserted, the bit is set; a releasing line clears nothing. Interpretation **I-5** replaces I-4. The wiring (CIA-A → INT2\* → bit 3, level 2; CIA-B → INT6\* → bit 13, level 6) is kept.

   Two sources make edge the supported reading:
   - **F-II4 is transition-worded**: "becomes a 1 **when** the
     system line … **becomes** a logic 0."
   - **node030C names the loss as real on exactly these two bits**:
     "clearing could cause the loss of an interrupt on PORTS or
     EXTER". Stated accurately (re-attempt condition 1): PORTS and
     EXTER are the two INTREQ bits with **multiple hardware
     drivers** — node0163 routes INT2\*/INT6\* to the expansion
     connector as well as to the CIAs, and n0152's open-drain /IRQ
     is built "allowing multiple IRQ outputs to be connected
     together" — and on a shared line the warned-of loss is
     reachable under EITHER latch model (under level sampling, a
     second driver's pulse absorbed into an already-set bit is
     discarded by a service-time clear). node030C therefore
     corroborates that loss on these bits is real hardware
     behaviour; it does not by itself discriminate edge from level.
     I-4's edge choice rests on F-II4's transition wording, carried
     as an interpretation with the discharge trigger below — not on
     an exclusivity node030C does not provide.

   > **[Amendment A1 to ADR-0023 (R0530), RATIFIED by Francesco 2026-10-06.]** Withdrawn: A1 Context 4 answers the first source (a level-following latch also becomes 1 when the line becomes 0); the text above had already conceded that the second does not by itself discriminate edge from level.

   **Cost of the choice, stated symmetrically (§24.3) — BOTH loss
   paths:** (i) software that clears INTREQ before satisfying the
   CIA loses the interrupt — the documented hazard; the system
   discipline (ICR first, releasing the line; the next CIA event
   gives a fresh edge) works correctly. (ii) The path software
   cannot see coming (re-attempt condition 7): clearing the CIA's
   ICR **mask** while /IRQ is still asserted keeps the line low
   (node0142: the pin returns high only on an ICR *read*), so a
   later CIA event produces no new falling edge and its interrupt is
   lost with no INTREQ clear involved. Whether that is faithful is
   genuinely open — a real edge-triggered Paula would lose it
   identically — and it is part of what I-4's discharge trigger
   decides. The rejected level
   model's cost was the symmetric livelock (every clear undone, the
   entry re-fired after every RTE). **Residual, disclosed:** node030C
   can also be read as describing shared-line loss generally, which
   would leave the latch's nature open — I-4 is an interpretation,
   not a transcription; reversible in one comparison; discharge:
   Paula documentation or hardware evidence.

   > **[Amendment A1 to ADR-0023 (R0530), RATIFIED by Francesco 2026-10-06.]** Replaced by A1.D1's cost statement and the register row R-0023-I5. Path (i) is the one that happened (A1 Context 2: Kickstart 1.3's own Exec cleared PORTS after the server chain); path (ii) cannot occur under I-5, the bit being already set while the line is low.

   Implementation: the
   chipset keeps the two previously observed line levels as scalars
   (memcmp-safe).

   > **[Amendment A1 to ADR-0023 (R0530), RATIFIED by Francesco 2026-10-06.]** Amended by A1.D4: the two scalars are kept and still updated, and no longer a decision input (R-0023-PREV).

   **The CIA→bit wiring is chipset-level CODE, stated
   plainly** (rev 1 wrongly called it per-instance data): ADR-0022
   D1's data-not-code rule governs the chip *model*; the board
   wiring lives where both instances and both bits are visible — the
   chipset, which is the A500 board's stand-in here.

6. **The RESET instruction reaches Paula's registers, through ONE
   chipset entry point** (rev 1 was silent; Gate 2's F-3; the entry
   point per re-attempt condition 4). The same sentence that governs
   the CIA clause governs this: "The 68000 RESET instruction works
   much like external reset or power on" (node0171). The machine's
   `reset_line` consumption clause is REWRITTEN to call
   **`am_chipset_reset`** — the chipset's own boundary — instead of
   reaching for `am_cia_reset` twice: external reset resets the
   whole chipset (CIAs to node0153's state, `intena`/`intreq`/the
   Paula level/`irq_prev_a`/`irq_prev_b` to zero) exactly as
   power-on does, and the machine stops selecting chip internals
   from outside the boundary (§14.2 — the same discipline D2 imposes
   on memory). The OVL re-derivation then follows as today.
   `am_bus_t.external_ipl` deliberately does NOT reset here — it is
   not the chipset's, and the machine-reset question is Decision 4's
   (it DOES reset there, with `am_bus_reset`). A power-on machine
   cannot hold INTENA=$C000 with a latched request; neither can a
   post-RESET one. Covered by the acceptance suite.

7. **Software interrupts are free** (F-II1: the INTREQ write address
   exists "to force a certain kind of interrupt to be processed") —
   with Decision 3 the whole path is exercised by a soft-set bit;
   SOFT (bit 2, level 1) is the designed-for case; every bit is
   settable. **Sources not yet wired stay unwired** (VERTB is
   Agnus's beam, one release away — alternative D). **Scope
   boundary:** E-synchronized CIA access (H-M4) and H-6's residual
   stay with the second successor release. **The E-sync rider,
   restated here where it belongs** (Gate 2's F-9): this release's
   acceptance suite is the first test corpus to encode CIA access
   timing (H-M4's UNCONDITIONED debt) and the $DFF000 window's
   ARBITRATED class (H-M7 — which this release promotes from an
   unobservable inference to the timing class of four live
   registers, the campaign register's "one to watch"); both are open
   hypotheses that later releases change, so the suite asserts
   **ordering and reachability**, never exact CCK totals, wherever a
   total rests on either. **H-7, recorded** (F-10): the IPL sample
   point becomes consequential for the first time (Paula now drives
   the level); the R0353 boundary-poll convention stands unchanged,
   and the Figure 5-11 re-read is deferred to the E-sync/bus-timing
   release — the model currently has no intra-instruction sampling
   granularity that could distinguish the readings, so re-reading
   now could not change any observable. **Debt 1, checked and not
   triggered** (F-19): R0407 brings real interrupt sources but no
   *second boundary-pending source class* — the exception-priority
   arbiter's trigger (`am_machine.c`'s own comment) stays untripped.

## Alternatives considered

- **(A) LEVEL sampling for PORTS/EXTER** (rev 1's choice). Rejected
  on the two sources above: it makes node030C's documented loss
  impossible by construction — a model under which a primary
  source's warning is unreachable is contradicted by that source —
  and F-II4's transition wording describes an event, not a state.
  Its livelock cost (every clear undone, re-entry after every RTE)
  is recorded for symmetry.

  > **[Amendment A1 to ADR-0023 (R0530), RATIFIED by Francesco 2026-10-06.]** Withdrawn as rejected: A1 Alternatives 1 states why each ground no longer holds; its livelock cost is A1.D1's cost (i), which stands.

- **(B) Lazy derivation of the Paula level in `am_chipset_ipl()`.**
  Rejected, **narrowly** (rev 1's broad rejection produced the F-1
  defect): what is forbidden is deriving Paula's level lazily — that
  makes the stored field a cache and breaks `machine_state_equal`'s
  meaning. Composing two already-eager values at the read point is
  not caching and is Decision 4's chosen shape.
- **(C) Keep `ipl` test-driven and add a separate derived level.**
  Rejected: two fields answering one question is the
  divergent-authority shape ADR-0022 D6 eliminated for the overlay.
- **(D) Wire VERTB now (the wrap event exists).** Rejected on §6.5
  and §19.1: vertical blank is the beam's event — Agnus's — and a
  second authority would have to be unwound one release later.
- **(E) `external_ipl` inside `am_chipset_t`** (rev 1's placement).
  Rejected: rkm_0305 puts the connector outside the 4703, §15.6
  gives the chipset no claim to it, and the chipset accessor would
  report a level the chipset is not presenting; the bus already owns
  the wires' sampling history (`prev_ipl`).

## Consequences

- The R0353 "no source writes it yet" era of `ipl` ends; the field's
  header contract is rewritten to the derived-Paula meaning (which
  `am_chipset_ipl()`'s documented sentence now states *accurately*);
  the R0353 suites migrate to `m.bus.external_ipl` (15 sites plus
  one assertion reworded — the reviewer's measured count).
- `am_bus_t` gains one non-pointer scalar; the **five**
  `machine_state_equal` helpers (R0406's `test_machine_cia.c` added
  a fifth; ADR-0022's "four" was already stale) compare the bus
  **field by field** — so unlike the chipset's memcmp'd fields,
  `external_ipl` is covered NOWHERE until it is added explicitly, in
  up to five places, plus `machine_wiring_is_sound` per shape —
  named here so the implementing work updates all five (re-attempt
  condition 8).
- The chipset tick gains edge sampling (two scalar prev-line fields)
  and, on change or write, the derivation — still infallible on the
  real-work path (ADR-0022's stated rule).

  > **[Amendment A1 to ADR-0023 (R0530), RATIFIED by Francesco 2026-10-06.]** Amended: the tick samples the **levels** of the two `/IRQ` lines (A1.D1), and the INTREQ write's tail reads them again (A1.D2); the two scalar prev-line fields stay as observed state (A1.D4).

- INTREQ/INTENA and the prev-line scalars join the memcmp'd
  determinism surface for free; `am_chipset_reset` zeroes the new
  fields explicitly.
- **A test-reachable full chain exists for the first time**: CIA
  timer underflow → ICR (masked) → /IRQ falling edge → INTREQ.PORTS
  → INTENA gate → level 2 → poll → ADR-0012 autovector entry at
  $068. The acceptance suite asserts the chain, the I-4 observable
  (clear-INTREQ-before-ICR loses the interrupt; ICR-first order
  works), the RESET clause, CC-9's composition, and the register
  protocol — ordering/reachability assertions per Decision 7's
  rider.

  > **[Amendment A1 to ADR-0023 (R0530), RATIFIED by Francesco 2026-10-06.]** Amended: the chain stands with "/IRQ asserted" for "/IRQ falling edge"; the I-4 observable is replaced by I-5's — clear-INTREQ-before-ICR is re-asserted while the line is low (in the same colour clock), ICR-first order works and the clear sticks (A1.D1, A1.D6).

- No oracle covers any of this (corpus/MCL68 are CPU-only) — R0402
  S-6's precedent, disclosed; purpose-built tests are the evidence.

## Future implications

- Paula's remaining registers and sources join `intreq`'s bits as
  they arrive; the backbone does not change shape (F-II6 is
  source-agnostic). Agnus wires VERTB (and the Copper COPER).
- The E-sync release changes CIA *access timing* only; the backbone
  is untouched; H-7's re-read lands there.
- I-3, I-4, CC-7, CC-8, CC-9 discharge against Paula documentation,
  OCS bus documentation, hardware evidence, or the A500 schematics
  respectively, if admitted.

  > **[Amendment A1 to ADR-0023 (R0530), RATIFIED by Francesco 2026-10-06.]** Amended: I-4 is withdrawn; I-5 takes its place in the list with the same kind of discharge (hardware evidence or Paula documentation; register row R-0023-I5).

## Amendment A1 (R0530) — PORTS and EXTER follow the level of the CIA /IRQ lines; interpretation I-4 is withdrawn and I-5 adopted

**Status: RATIFIED by Francesco 2026-10-06 ("ratifico A1 ad ADR-0023, 1–6 sì"; revision 2), with his six decisions, all "sì":** (1) the re-assert in the same colour clock; (2) `irq_prev_a`/`irq_prev_b` kept; (3) `golden/` unchanged; (4) the Frozen Reference corrected, by base commit plus recorded patches; (5) the tag `frozen-reference-r0530` (the old tag kept); (6) freeze on host evidence, the board's write-then-reboot repeat at the next batched sitting. Drafted by R0530 (`releases/R0530_Workbench_Hang/`); the ratified text is revision 2, tree `86ac9aee`. The Gate 0 record is `releases/R0530_Workbench_Hang/docs/gate0_research.md` (S1–S8, Addendum A), its scratch experiments `releases/R0530_Workbench_Hang/docs/gate0_scratch/`, the Gate 1 differential `releases/R0530_Workbench_Hang/docs/gate1_scratch/`, and the specification `releases/R0530_Workbench_Hang/specs/irq_level.md`. The Gate 2 history (attempt 1, PASS WITH CONDITIONS C1–C5, on Opus, and the revision that applied them) is in `releases/R0530_Workbench_Hang/docs/adr_history.md`, not here. Manifest §6.3: PORTS/EXTER latch semantics and the correction of the Frozen Reference are core architecture; this text replaces ADR-0023 Decision 5 and interpretation I-4 and amends the clauses §Amends lists.

- **Decided by Francesco on 2026-10-05, before this draft** (his words, `releases/R0530_Workbench_Hang/R0530_Workbench_Hang.md`, "Francesco's decisions"): *"1. Adotta la correzione su questa base. 2 correggi il riferimento"* — (1) adopt the level-sensitive PORTS/EXTER latch on Gate 0's evidence, with no hardware test first, as an ADR-0023 amendment replacing I-4; (2) correct the Frozen Reference `reference/` too, re-tagged, the old tag kept. Gate 0's Q3, the re-assert timing, he left to Gate 1 to propose and to the ratification to settle: **the same colour clock** (A1.D2), confirmed by his ratification (point 1).
- **Release:** R0530. This is the **first numbered amendment** of ADR-0023: the file carried one in-place banner (ADR-0036's move of Decision 3's first derivation point, `docs/adr/0023-interrupt-backbone.md:3-21`) and no numbered amendment before this one (a search of `docs/adr/0023-…md` for "Amendment" and of the repository's `.md` files for an "ADR-0023" amendment number found none).
- **Amends:** ADR-0023 **Decision 5** and its **interpretation I-4** — *replaced* (A1.D1); **Alternative (A)** — *withdrawn as rejected* (A1.D1, Alternatives 1); the **Consequences** and **Future implications** sentences that name I-4 (Amends 4 and 6 below); the code comments that state the edge rule (A1.D3); **Manifest v2.1 §2.3.1 / §2.3.2** are *applied*, not amended: the Reference is corrected by a Reference-correcting release as those sections provide (A1.D5). **Nothing else in ADR-0023 changes**: D1–D4, D6, D7, CC-7, CC-8, CC-9, I-3 stand.
- **Ground truth** (Gate 1 re-opened the cited nodes; the corpus-wide sweep dispositioned every on-topic AHRM node, `releases/R0530_Workbench_Hang/docs/gate0_research.md` Addendum A; method in Context 4): AHRM nodes **029F, 02B1** (INT2/INT6 as level-sensitive, wired-OR inputs), 02BE, 00FE, 02C9, 023D, 016F, 012E, 0163, 0168, 0142, 0152, 0036, 0037, 0164; RKM Libraries nodes 030B, 030C; Gate 0's record `releases/R0530_Workbench_Hang/docs/gate0_research.md` S1–S8 and Addendum A; R0407's record for F-II4.

### A1 — Amends — exact quotes

Quotations are of `docs/adr/0023-interrupt-backbone.md`, line breaks joined to spaces; the line range is given for each.

1. **D5 heading and the sentence that fixes the rule** (`:223-229`): "5. **PORTS/EXTER wiring — EDGE detection, interpretation I-4** (replacing rev 1's level-sampling CC-6, whose "genuine silence" premise Gate 2 disproved). Each CCK, `am_chipset_tick` observes the two CIA `/IRQ` lines and **sets INTREQ bit 3/13 on the falling edge** — the transition from released to asserted (CIA-A → INT2\* → bit 3, level 2; CIA-B → INT6\* → bit 13, level 6 — F-II4)." — **replaced** by A1.D1. The wiring (CIA-A → INT2\* → bit 3, level 2; CIA-B → INT6\* → bit 13, level 6) is **kept**.
2. **The two supporting sources** (`:229-247`): "Two sources make edge the supported reading: - **F-II4 is transition-worded**: "becomes a 1 **when** the system line … **becomes** a logic 0." - **node030C names the loss as real on exactly these two bits**" … "I-4's edge choice rests on F-II4's transition wording, carried as an interpretation with the discharge trigger below — not on an exclusivity node030C does not provide." — **withdrawn**: A1 Context 4 answers the first source (a level-following latch also becomes 1 when the line becomes 0); the ADR's own text had already conceded that the second "does not by itself discriminate edge from level" (`:243-244`).
3. **The cost paragraph and the residual** (`:248-266`): "**Cost of the choice, stated symmetrically (§24.3) — BOTH loss paths:** (i) software that clears INTREQ before satisfying the CIA loses the interrupt — the documented hazard; …" … "**Residual, disclosed:** node030C can also be read as describing shared-line loss generally, which would leave the latch's nature open — I-4 is an interpretation, not a transcription; reversible in one comparison; discharge: Paula documentation or hardware evidence." — **replaced** by A1.D1's cost statement and the register row R-0023-I5. Path (i) is the one that **happened** (Context 2): its "documented hazard" occurred inside Kickstart 1.3's own Exec.
4. **The implementation sentence** (`:266-268`): "Implementation: the chipset keeps the two previously observed line levels as scalars (memcmp-safe)." — **amended** by A1.D4: the scalars are kept, still updated, no longer a decision input.
5. **Alternative (A)** (`:322-328`): "**(A) LEVEL sampling for PORTS/EXTER** (rev 1's choice). Rejected on the two sources above: it makes node030C's documented loss impossible by construction — a model under which a primary source's warning is unreachable is contradicted by that source — and F-II4's transition wording describes an event, not a state. Its livelock cost (every clear undone, re-entry after every RTE) is recorded for symmetry." — **withdrawn** (Alternatives 1 below states why each ground no longer holds).
6. **Consequences and Future implications** (`:362-364`, `:368-375`, `:386-388`): "The chipset tick gains edge sampling (two scalar prev-line fields) and, on change or write, the derivation" — **amended**: the tick samples the *levels*; "A **test-reachable full chain** exists for the first time: CIA timer underflow → ICR (masked) → /IRQ falling edge → INTREQ.PORTS → …" and "The acceptance suite asserts the chain, the I-4 observable (clear-INTREQ-before-ICR loses the interrupt; ICR-first order works)" — **amended**: the chain stands with "/IRQ asserted" for "/IRQ falling edge", and the I-4 observable is replaced by I-5's (clear-before-ICR is re-asserted while the line is low; ICR-first order works); "I-3, I-4, CC-7, CC-8, CC-9 discharge against Paula documentation, OCS bus documentation, hardware evidence, or the A500 schematics respectively, if admitted." — **amended**: I-4 is withdrawn, I-5 takes its place in the list with the same kind of discharge.
7. **D3's wording** (`:156-158`): "inside `am_chipset_tick` (after the CIA streams and Decision 5's edge sampling)" — the *position* is unchanged; "edge sampling" is read as "the PORTS/EXTER block". Not edited in ADR-0023 beyond the banner below.

Ratified; annotated inline in the ratification commit, in the project's form, `> **[Amendment A1 to ADR-0023 (R0530), RATIFIED by Francesco 2026-10-06.]** …`, at each sentence quoted above, with a header note in ADR-0036's form at the top of this document. D5, I-4, Alternative (A) and the sentences of Amends 1–6 are replaced as above; the history of this amendment is in `releases/R0530_Workbench_Hang/docs/adr_history.md`, not here (Francesco's rule for clean ratified text).

### Context

1. **The hang (observed).** After a session that wrote to its diskette, Workbench 1.3 stops at the AmigaDOS window with the drive at cylinder 47 and the motor on (R-WB1, `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:142`; the board sitting of R0529). Gate 0 reproduced it on the host on **both** the new machine and the Frozen Reference with the card's diskette (`card_wbtest_hang.adf`, sha256 `cd013e91…`): the frame is constant from field 1,808 (`47db421e…`), the CPU sits in Exec's idle `STOP` with every task waiting (Gate 0 S2).
2. **The mechanism, by evidence** (Gate 0 S2; trace `logs/r0530_trace_ciaa_f2400_2600.log`, lines 657–660, re-opened at Gate 1). `trackdisk.device` waits in `WaitIO` on a `timer.device` request that is never answered. At field 2,502, inside Exec's level-2 server chain: the CIA-A server reads the ICR (`/IRQ` released, PORTS still 1); the timer handler it dispatches starts a one-shot (`tbA=005D`); the one-shot **underflows while the chain is still running** (`irqA=1`, PORTS 1); Exec then clears INTREQ's PORTS after the chain (PORTS 0, `irqA` still 1). `/IRQ` is released only by an ICR read, and no level-2 interrupt is taken again, so no ICR read comes. The model sets PORTS **only on the falling edge** of `/IRQ` (ADR-0023 D5, I-4; code points in A1.D3); the edge had fallen while PORTS was already set, so the clear erased the only event there would ever be. Timer B and the keyboard are dead for good. This is the ADR's own disclosed "path (i)" (Amends 3) — realised not by software that clears early but by **Kickstart 1.3's Exec clearing after the chain, as RKM node030C says the system does**.
3. **The diskette is valid and is only the timing trigger** (Gate 0 S3, S4). A full OFS walk finds no error; restoring either of two unrelated single blocks cures the hang on the stock Reference; a different good diskette (`Cbis`) boots. The writes only move *when* `timer.device` arms its short one-shot relative to the chain. Any CIA-A event in that window — on the board too — would do it.
4. **What the primary sources say, and what they do not** (revision 2, after the corpus-wide sweep of Gate 2's C1: a search of the signal and register names across all 746 files of the AHRM corpus, `LC_ALL=C /bin/grep -a` on newline-flattened text, every on-topic node dispositioned and quoted exactly in `releases/R0530_Workbench_Hang/docs/gate0_research.md` Addendum A — revision 1 and Gate 0's S5 had searched named nodes only, the Family-A miss `docs/guides/GATE0_RESEARCH_PROTOCOL.md` A-i/A-ii exists to prevent). The AHRM nodes are read from the local corpus `/home/francesco/ahrm_adcd21/` (byte-equal, after tag stripping, to a fresh fetch of the ADCD 2.1 rendering); the RKM nodes were fetched with `curl -k` from `amigadev.elowar.com` (its certificate has expired; the text equals what Gate 0 recorded from the `theflatnet.de` mirror).
   - **The lines are level-sensitive, shared, wired-OR interrupt inputs (primary).** node029F (Zorro II): "Six of the decoded, level sensitive 680x0 interrupt inputs were originally available on the expansion bus, and these are labelled as /INT2, /INT6, /EINT1, /EINT4, /EINT5, /EINT7 on the Zorro II bus." … "Each of these interrupt lines are shared by wired ORing, thus each line must be driven by an open-collector or equivalent output type, and all are pulled high by passive backplane resistors." node02B1 (Zorro III): "Two of the decoded, level-sensitive 680x0 interrupt inputs are available on the expansion bus, and these are labeled as /INT2 and /INT6. Each of these interrupt lines is shared by wired ORing, thus each line must be driven by an open-collector or equivalent output type." node02BE lists "/INT2 /INT6" among the open-collector signals ("… required for some asynchronous things like the shared interrupt lines"). The names are tied to the A500's lines by node00FE (the A500 column of the 86-pin expansion connector: "19 x x x x /INT2", "22 x x x x /INT6", the same pins as node02C9's Zorro tables), by node023D (Paula's pins "16 INT2* Interrupt level 2 I" and "18 INT6* Interrupt level 6 I": inputs) and by node016F and node012E (INT2 and CIAA → PORTS, INT6 and CIAB → EXTER; "Note: CIAA can generate interrupt INT2.", "Note: CIAB can generate INT6.").
   - node0168: "Bit 3, PORTS, becomes a 1 when the system line called INT2\* becomes a logic 0. Bit 3 causes a level 2 interrupt" (and the same for bit 13, EXTER, INT6\*). It says when the bit becomes 1 and is **consistent with** a level-following latch (a latch that follows the line's level also "becomes a 1 when the line becomes a logic 0"); it says nothing of INTREQ being cleared while INT2\* is still low (this answers Amends 2's first source). node0163: "A separate set of input lines, designated INT2\* and INT6\* have been routed to the expansion connector for use by external hardware for interrupts." and "These interrupt lines are connected to the peripherals chip and create interrupt levels 2 and 6, respectively." — and "It is recommended that you take advantage of the interrupt handlers built into the operating system by using these external interrupt lines rather than generating interrupts directly on the processor interrupt lines." node0037: "These status bits are not automatically reset when the interrupt is serviced, and must be reset when desired by writing to this address." (INTREQ is a program-cleared latch, which A1 keeps).
   - node0142 (8520 ICR): "When you read the DATA register, its contents are cleared (set to 0), and the IRQ line returns to a high state." node0152: "IRQ is an open drain output … allowing multiple IRQ outputs to be connected together."
   - RKM node030B: "Every server in the chain will be called in turn as long as the previous server returned with the processor's Z (zero) flag set. If you determine that an interrupt was specifically for your server, you should return with the processor's Z flag cleared (non-zero condition) so that the remaining servers on the chain will be skipped." RKM node030C: "In a server chain, the interrupt is cleared automatically by the system. Having a server clear its interrupt is not recommended and not necessary (clearing could cause the loss of an interrupt on PORTS or EXTER)."
   - **The grade of the evidence, restated (C1).** An admitted primary source (nodes 029F and 02B1) describes INT2\*/INT6\* as **level-sensitive, wired-OR interrupt inputs**, and node0168 is consistent with that. **What remains interpretive** is the step from there to the INTREQ latch: that PORTS/EXTER **re-assert after a clear written while the line is still low**, and **when** (A1.D2). The nodes speak of the lines as "680x0 interrupt inputs" in expansion-bus appendices (the A2000 and A3000 buses) and do not name Paula or INTREQ; **no node states what INTREQ's bit does after such a clear.** I-5 is therefore an **interpretation** in the same sense I-4 was (Manifest §4.3.1: "Behavioral assumptions not supported by primary documentation or physical hardware trace validation must be explicitly marked as hypotheses", `Aminds_Development_Manifest_v2.1.md:716`), but one whose premise — a level-sensitive input — is now primary-sourced where I-4's premise, a transition, was a reading of F-II4's wording.
   - **The argument that does rest on the sources [inferred].** The documented design shares INT2\* among the CIA and external hardware (node0163), lets a server end the chain early (node030B), and has **the system** clear the interrupt after the chain (node030C). Under an edge-set latch, any event that arrives while the bit is set and before the system's clear — or that an early-ending server leaves unserved — is lost, and a CIA whose `/IRQ` never rises (node0142: only an ICR read releases it) is silenced for good. Under a level-following latch the system's clear is undone at once while the line is low and the chain runs again. The documented discipline is therefore safe only with a level-following input. This is inference from the system design, not a quotation.
   - **ADR-0023's own text had already withdrawn the premise of Alternative (A).** The ADR rejected level because it "makes node030C's documented loss impossible by construction" (Amends 5); D5 itself then wrote that on the shared line "the warned-of loss is reachable under EITHER latch model" and that node030C "does not by itself discriminate edge from level" (`:239-244`). With D5's own admission, that ground fell at ratification time; the transition wording (Amends 2) was left as the one reason.
5. **Cross-checks, hypothesis grade** (Gate 0 S5; **opened by Gate 2 attempt 1 at the pinned commits, every citation accurate**): WinUAE 5.0.0 (`975a167c…`) re-sets PORTS/EXTER after every INTREQ write while the CIA's interrupt-active flag stands (`custom.cpp:8697-8702`, `:8573-8579`; `devices.cpp:273-275`; `cia.cpp:306-317`, `:1465-1466`); vAmiga (`899da5dd…`, 2026-09-30) does the same in `Paula::setINTREQ` (`PaulaRegs.cpp:86-101`). **Both set the bit inside the INTREQ write — the same-colour-clock form** (A1.D2). Both are admitted by Francesco as hypothesis-grade secondary evidence, never code donors; their independence is not established; they are one hypothesis, not two.
6. **The experiments.**
   - **Gate 0's S6**: the stock Reference with only this rule changed to level boots the diskette to the Workbench quiescent frame and reproduces the three goldens' F lines byte for byte.
   - **Gate 1's differential** (`releases/R0530_Workbench_Hang/docs/gate1_scratch/results.txt`; patches and driver beside it; nothing outside this release's folder was touched): two variants in **both** trees — *next-CCK* (S6's form) and *same-CCK* (the same plus the re-assert inside the INTREQ write). On the hang diskette both give, on the Reference, the golden's quiescent frame from field 3,299 and, on the new machine, F lines and rows byte-identical to the Reference's (Oracle frames 4,000 of 4,000 exact) — **and the two variants' complete barrier streams are identical, byte for byte, over 1,248,000 barriers.** On the three titles both reproduce the goldens' F lines on both machines, and **the corrected new machine's complete barrier stream (3,993,600 / 3,744,735 / 1,872,000 barriers) is byte-identical to the unchanged machine's**: on the acceptance set the rule never changes a published state. The stock machine on the hang diskette stays at `47db421e…`. `ctest` on the next-CCK tree: 204 of 205 pass; the one failure is `machine_interrupts`, three checks, all in the suite's I-4 observable (Consequences 3).
   - **Gate 2 attempt 1's re-runs and its measurement of the window** (on HEAD, not on `b6941168`; `releases/R0530_Workbench_Hang/docs/gate2_blind_review_1.md`, Checks 3 and C2): the next-CCK form's complete barrier streams equal the unchanged machine's on the three titles; the hang diskette boots on both corrected machines to `b26dafec…`; `test_machine_interrupts` fails exactly the three checks above. **The reviewer's Copper probe** (CPU mask 7, a NOP/BRA loop, a Copper list of WAIT and `MOVE #$0008,INTREQ` pairs, CIA-A `/IRQ` held low), 40,000 boundary polls with `/IRQ` low: the poll read a level other than 2 at **2,264** polls in the next-CCK form, at **0** in the same-CCK form, and at **36,958** on the unchanged HEAD. The probe was run in the reviewer's scratch area and is not kept; T-COP (spec §3.3) is its permanent form and Gate 3 re-measures it. The adopted form is same-CCK (A1.D2); Gate 1's measurement stands for it (identical on the four workloads).
7. **Register hygiene.** ADR-0023 D5's residual ("discharge: Paula documentation or hardware evidence") had **no live register row** with an owner and a trigger (Gate 0 S7). R0530's finding is its trigger firing; A1's Register gives it one (R-0023-I5).

### Decisions

**A1.D1 — The rule (I-5, replacing I-4).** PORTS (INTREQ bit 3) and EXTER (bit 13) **follow the level of CIA-A's and CIA-B's `/IRQ`**, by two statements per tree, both in `am_chipset.c`: **(a)** in every colour clock, in the PORTS/EXTER block of `am_chipset_tick` (after the CIA streams, as today), **if the line is asserted and the INTREQ bit is clear, the bit is set** and the block marks the derivation inputs changed; **(b)** in the **same colour clock as any INTREQ write** — the CPU's and the Copper's both arrive at `am_chipset_custom_write` — at its tail, before its `derive_ipl`, **if the line is asserted, the bit is set** (A1.D2). If the line is released, **nothing is cleared** — INTREQ remains a latch whose only clears are a program's INTREQ write and `am_chipset_reset` (F-II1, unchanged). Consequently: the bit is set while the line is asserted; a program's INTREQ write that clears it while the line is still low is **undone in the same colour clock** — an `INTREQR` read after the write shows the bit set, and the derived level does not dip; a clear after the line has been released by an ICR read sticks. The wiring (CIA-A → INT2\* → bit 3, level 2; CIA-B → INT6\* → bit 13, level 6) is unchanged. The SET/CLR protocol, D3's two derivation points and CC-9 are untouched. **I-5 is an interpretation** (Context 4): reversible in one comparison, discharge hardware evidence or Paula documentation (Register).
 - **The cost, stated symmetrically (§24.3), both paths.** (i) *Livelock for a handler that never reads the ICR*: a handler that clears INTREQ and returns without satisfying the CIA is re-entered after every return, for as long as the line is low — ADR-0023 Alternative (A)'s recorded cost, which stands; it is what a level-following latch does, and Kickstart 1.3's servers read the ICR (Context 2: the CIA-A server reads it at `$FC4688`), which is why the three titles show no change at all (Context 6). (ii) *A second driver's pulse*: node030C's "loss of an interrupt on PORTS or EXTER" stays reachable under a level latch for a second driver that pulses INT2\*/INT6\* while the bit is already set (the ADR's own `:239-242`); **this machine has no second driver of those lines** (the expansion connector's drive is `external_ipl`, which composes onto the three IPL wires, ADR-0023 D4, not onto INT2\*/INT6\*), so the loss is not modelled — disclosed, not hidden. (iii) *Clear-then-read costs one extra entry* (C5): a handler that clears INTREQ's bit **first** and reads the ICR **afterwards** — the reverse of node030C's order — has its clear undone in the same colour clock, then reads the ICR, which releases the line while the bit stays set (a releasing line clears nothing), so the CPU is re-entered **once** with an empty ICR; that second pass reads the ICR (nothing), clears the bit, and the clear sticks. Under the edge latch the same handler lost the interrupt silently; under the level latch it costs one harmless extra entry. Faithful under a level-following latch, disclosed (§24.3), pinned by T-LEVEL L13. **Removed**: I-4's path (ii) (clearing a CIA's ICR *mask* while `/IRQ` is asserted lost the next event) cannot occur: the bit is already set while the line is low.
 - **Scanline determinism (§4.4, §17.3).** The CIAs and every interrupt source are bus-process members: "Every interrupt source — `VERTB`, the Copper's, the Blitter's, the audio channels', the disk's, the serial port's, the CIAs' — is a member of the bus process and raises at its exact colour clock" (`Aminds_Development_Manifest_v2.1.md:1975`). The rule reads only the bus process's own state at the colour clock it runs; it adds no cross-process dependency and no barrier input. The INTREQ-write statements run in the bus process too: the CPU's and the Copper's writes are bus-process events.

**A1.D2 — The re-assert timing (Gate 0's Q3): the same colour clock as the clearing write — the bit is set again inside the INTREQ write path when the line is still low; not at the next colour clock's block.** No source gives the timing (Context 4); the choice therefore rests on these, none of them a statement of a source:
 - **(a) §7.3: no window an artefact of engine order would create.** Under a level-following latch the bit is set whenever the line is low, so a clear can be "seen" at no instant. The next-colour-clock form opens a window — the colour clock between the write and the next block run — that exists only because of the order in which the model runs its parts. Historical Fidelity (first in §7.3) favours the form with no such window; Maintainability (one code point per tree would favour the next-colour-clock form) ranks below it, and Performance is neutral.
 - **(b) The window is CPU-observable, so it cannot be waved away (C2).** The Copper runs **after** the PORTS/EXTER block in `am_chipset_tick` (the block at `src/machine/am_chipset.c:7954`, `cop_tick` at `:8006`). A Copper MOVE to INTREQ arrives through `am_chipset_custom_write_offset` (`:4398`) and is derived immediately at the write's tail (`:2484`); the block does not re-set the bit until the next colour clock. When that colour clock is the last one settled before an instruction boundary, the interrupt poll (`am_machine.c:410`) reads the lower level: the interrupt is taken one instruction late, or a lower-level interrupt wins the poll. **Measured** by the Gate 2 reviewer (Context 6): the poll read a level other than 2 at **2,264 of 40,000** polls with `/IRQ` low in the next-CCK form, **0** in the same-CCK form, 36,958 on the unchanged HEAD. What revision 1 got right stays right: a CPU read of INTREQR settles the previous grant's colour clocks first (`src/machine/am_bus.c:574-575`) and the barrier hash sees the machine only after the step that closed the line (`am_machine.c:1305-1358`, `:728`; `am_bus.c:1092`) — so neither sees the window. **The Copper does.**
 - **(c) It matches both cross-checks.** WinUAE and vAmiga both set the bit inside the INTREQ write (Context 5; opened by Gate 2).
 - **(d) It is measured identical on every workload.** Gate 1: the same-CCK form gives complete barrier streams byte-identical to the next-CCK form's over 1,248,000 barriers on the hang diskette, identical F lines and rows on all four workloads (Context 6). The form costs no acceptance-set state.
 - **(e) The coupling, named (§16.3).** The write path gains a **second read of `cia_a.irq_line` and `cia_b.irq_line`** (the first is the tick block's). It stays inside the chipset (the chipset owns the CIA-to-bit wiring, §14.2), reads only the public line (§14.3, no leakage) and writes only INTREQ (§15.6). It is **named in a comment at the statement and checked by `check_level_latch_text.sh`** (spec §3.6): both trees carry the two statements, the same text, with a comment that names A1.D2, R-0023-TIMING and the second read.
 - **(f) The timing convention is itself an interpretation**: register row **R-0023-TIMING** (owner and trigger below). The next-CCK form stays on record as Alternative 4: if it is ever adopted, the two write-path statements are dropped, the window is disclosed as a model artefact with its measurement, and every other part of this amendment stands.

**A1.D3 — The code points, both trees.** The change is **two conditions, two write-path statements and the comments that would become false**; the text of the code is identical in the two trees (the block, the write-path statements, the field comment, the reset comment and the disk-index comment are byte-identical between them).
 - **The rule, in the tick.** `src/machine/am_chipset.c:7954` and `:7960`; `reference/src/machine/am_chipset.c:10444` and `:10450`. Each `chipset->irq_prev_a == 0u` / `irq_prev_b == 0u` condition becomes `(chipset->intreq & AM_CHIPSET_INT_PORTS) == 0u` / `(chipset->intreq & AM_CHIPSET_INT_EXTER) == 0u`. Nothing else in the block: `changed = 1`, the `irq_prev_*` updates (`:7958`, `:7964`; `:10448`, `:10454`) and the block's position are unchanged.
 - **The rule, in the write path (A1.D2).** In `am_chipset_custom_write`, immediately before the tail's `derive_ipl(chipset);` (`src/machine/am_chipset.c:2484`; `reference/src/machine/am_chipset.c:2563`): `if (reg == (uint8_t)AM_CHIPSET_CUSTOM_INTREQ) { if (chipset->cia_a.irq_line != 0u) { chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_PORTS); } if (chipset->cia_b.irq_line != 0u) { chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_EXTER); } }` — the statements of `releases/R0530_Workbench_Hang/docs/gate1_scratch/x_level_same_cck.patch` (measured), their experiment comment replaced by one that states I-5, names A1.D2, R-0023-TIMING and the second read of `cia_*.irq_line` (§16.3). No `changed` flag is needed: the write path runs `derive_ipl` itself.
 - **Comments that state the edge rule or name an edge detector that no longer exists.** **New machine (the live documentation) — all of them are rewritten**: the block's comment (`src/machine/am_chipset.c:7924-7952`); the field comment (`include/aminds/am_chipset.h:2344-2368`); the reset comment's "so the first CIA assertion after a reset is a genuine falling edge" (`am_chipset.c:397-399`); the disk-index comment's "EXTER follows from the /IRQ edge am_chipset_tick already samples" (`am_chipset.c:3450`); and the sites the revision-1 regex missed (C4): `am_machine.c:584` ("the edge detector's memory"), `am_chipset.c:7584` ("the /IRQ-edge block"), and the drive sentences `am_drive.c:586`, `am_chipset.h:3668`, `am_drive.h:360` ("edge block" / "FLAG edge block") — these keep their meaning (that block runs before the drive in a colour clock; the sentence's subject is the block that sets EXTER) and take "PORTS/EXTER block" for "edge block". **Frozen Reference (an instrument; Smallest Correct Change, §6.5) — only the comments that state the rule as the model's behaviour are rewritten**: the block's comment (`reference/src/machine/am_chipset.c:10414-10442`), the field comment (`reference/include/aminds/am_chipset.h:2350-2374`), the reset comment (`reference/…am_chipset.c:372-374`) and the disk-index comment (`reference/…am_chipset.c:3530`). **The renames that change no meaning are dropped from the Reference** — `reference/src/machine/am_drive.c:560`, `reference/include/aminds/am_chipset.h:3719`, `reference/include/aminds/am_drive.h:337`, `reference/src/machine/am_chipset.c:10079`, `reference/src/machine/am_machine.c:457` keep their "edge block" / "edge detector's memory" words, a disclosed drift of the same kind as the "edge sampling" names below (they name a block or the `irq_prev_*` scalars, state no false rule, and the block's own comment now says what it does). **The Reference's patch therefore touches two files**, `src/machine/am_chipset.c` and `include/aminds/am_chipset.h`, not three. Other mentions of "edge sampling" (`am_chipset.c:7093`, `reference/…:7191`, `:10650`; header `:750`) name ADR-0023 D3's wording and stay. The sweep (the extended regex of spec §1, over `src include tools tests reference`) and the disposition of every hit class are in the spec.
 - **Not code points**: `am_machine.c:1186` (`LH(cs->irq_prev_a); LH(cs->irq_prev_b)`, the barrier hash) and `am_chipset.c:409-410` / `reference/…:384-385` (the reset) are **unchanged** (A1.D4). Machine layout is unchanged: `sizeof(am_machine_t)` stays as test_disk_drive pins it.

**A1.D4 — `irq_prev_a`/`irq_prev_b` are kept and still updated.** After A1 they are read by **no decision**: the PORTS/EXTER block's conditions no longer read them. They remain *observed state*: written every colour clock exactly as today, reset by `am_chipset_reset`, covered by the determinism memcmp, and hashed into the new machine's barrier group (`am_machine.c:1186`; ADR-0069 D2: every field hashed or excluded by name, enforced by `tests/check_hash_coverage.sh`); `tests/machine/test_machine_interrupts.c` reads them (`:690`, `:719`, `:754`, `:776`, `:819`, `:838`). Removing them would change the barrier hash's field list and the chipset layout for no behaviour — outside the Smallest Correct Change (§6.5). Keeping dead-in-decision state is a cost, disclosed (§24.3): it is the register row R-0023-PREV with an owner and a trigger. *(This amendment does not claim they are "read by no code": the test file and the hash read them.)* **Decided by Francesco, 2026-10-06 (point 2): keep.**

**A1.D5 — The Frozen Reference is corrected (Francesco's decision 2, 2026-10-05).** Manifest v2.1 §2.3.1: "It is touched only through an ordinary release, and only to correct a behaviour shown wrong against the Authorized Technical Ground Truth (§4.3.1) — never to follow the new machine." (`:432`); §2.3.2: "never edited except through a Reference-correcting release under v1.3's own cycle-level rules (§28.5, §31.4)" (`:436`); Roadmap v2.1: "The Reference changes thereafter only through a release correcting a behaviour proved wrong against ground truth." (`:278`); `reference/README.md`: "It is **never edited** except through a Reference-correcting release under v1.3's own cycle-level rules (Manifest §28.5, §31.4): such a release changes the tree here, re-names the commit in this file and in the manifest, and regenerates the golden output."
 - **The reading this amendment relies on, at its true grade (C1), confirmed by Francesco's ratification (point 4).** The §2.3.1 condition, "shown wrong against the Authorized Technical Ground Truth", is met as follows: an admitted primary source (AHRM nodes 029F and 02B1) describes INT2\*/INT6\* as **level-sensitive, wired-OR interrupt inputs**; node0168 is consistent with that; the documented system design (RKM nodes 030B/030C, AHRM node0163) is safe only with a level-following PORTS/EXTER [inferred]; and the Reference's own Kickstart 1.3 boot **reproduces a failure** under the edge rule. **The reproduced failure is the model's failure — evidence that the model contradicts the documented design, not independent ground truth about the hardware.** What is still interpretation is the INTREQ latch's re-assert after a clear written while the line is low, and its timing (Context 4; R-0023-I5, R-0023-TIMING). That is weaker than a statement of the latch itself; his decision 2 stands on it, and ratification of A1 confirms this reading. The correction is not made "to follow the new machine": the Reference is corrected because the same defect is in it, and it does not change the three goldens (Context 6). **One further reading to confirm:** Manifest §2.3.2's "a separate, complete copy of the machine tree and its headers at the named commit" is read, once a correction exists, as "the named commit `8aa205e5` plus the corrections under `reference/corrections/`"; the Manifest sentence is Francesco's and is not edited here.
 - **The correction.** The code and comments of A1.D3 for the Reference, applied to `reference/src/machine/am_chipset.c` and `reference/include/aminds/am_chipset.h` (two files), as one patch, `reference/corrections/R0530_level_latch.patch`, against the **named commit `8aa205e5`**, which stays the base. The patch is applied **strictly** — `git apply --check` first, then `git apply`: exact context, no fuzz, the whole patch or nothing (where `patch` is used instead, `--fuzz=0`) — so a patch that no longer matches its base fails instead of drifting.
 - **The identity procedure (C3), written into `reference/README.md` at Gate 3 — base plus patch.** The README's rule paragraph ("re-names the commit … regenerates the golden output") is rewritten, because a corrected tree equals no commit: **the Reference is the named commit plus the patches under `reference/corrections/`, in file-name order, and nothing else.** A Reference-correcting release (1) adds one new patch file — never edits an existing one — against the named base, (2) applies it, (3) regenerates `MANIFEST.sha256` (every file's hash, plus one line per patch), (4) adds the patch to the README's **correction list** with its `sha256`, release and tag, and (5) **"regenerates the golden output" means regenerate-and-compare**: re-export the acceptance titles with the corrected Reference into a scratch directory and compare the `F` lines with `golden/`; the committed files change only where the comparison shows a difference, and each difference is named by the release. The README's first line, "Named commit" `8aa205e5`, keeps its position (the script reads it) and does not change.
 - **The README's correction list is checked against the directory.** The README gains a list, one entry per correction, each carrying the patch's file name and its sha256 (R0530: `corrections/R0530_level_latch.patch`, its hash, tag `frozen-reference-r0530`). The retargeted `check_reference_frozen.sh` **requires that list to equal `reference/corrections/` exactly** (same names, same hashes, nothing missing or extra). Without that equality a patch, the manifest and `reference/` could be changed together without detection: the manifest alone is the same file set it protects. The retargeted script also (a) extracts `8aa205e5`'s `src/machine` and `include/aminds` into a temporary directory and applies the patches strictly, in file-name order, (b) requires the result to equal `reference/src` and `reference/include` byte for byte, file count included, (c) fails if a patch touches a path outside those two trees, (d) keeps the existing fallback for a clone without the commit (manifest and list only), and (e) names the base **and** the patches in its last line.
 - **Why base-plus-patch and not a new named commit.** `tests/check_reference_frozen.sh` today requires every file under `reference/src` and `reference/include` to equal `git show NAMED:<path>`, with `NAMED` read from `reference/README.md`'s "**Named commit: `8aa205e5`**" line (`sed` on that line). A corrected Reference equals no commit's `src/machine` (the machine tree has since been split, ADR-0066), and a commit cannot name itself in a file it contains. So the script is retargeted as above and the manifest gains one line for the patch (28 listed files stay 28, plus the patch).
 - **Other statements of "a byte-for-byte copy at the named commit", dispositioned (C3), as Gate 3 spec items; none is edited now.** `CMakeLists.txt:2100-2105` (the comment on the `aminds_reference` target: "the byte-for-byte copy under reference/ of src/machine and include/aminds at the named commit (reference/README.md)", and "tests/check_reference_frozen.sh (in `verify`) fails on any drift") — comment reworded to "the named commit's copy plus the patches under reference/corrections/ (reference/README.md)"; no build line changes. `tests/check_denise_structure.sh:949-951` ("the Frozen Reference's copy under reference/ is a byte-for-byte image of the model at its named commit, guarded by check_reference_frozen.sh") — comment reworded likewise; the exclusion's logic stands. `tests/check_reference_frozen.sh:2-3` — header comment rewritten with the retarget. `reference/README.md:5-9` — rewritten with the procedure above. **Left, as history or normative text**: `docs/adr/0064-per-line-dma-budget.md:31` and `docs/manifest_v2_0_covering_note.md:145` (records of what was copied, true of what they describe), Manifest v2.1 §2.3.2 (Francesco's; see the confirmation above).
 - **The tag.** `frozen-reference-r0530`, annotated, on the freeze commit that carries the corrected `reference/` (created at Gate 5 with Francesco's authorisation — the existing tag's tagger is Francesco). **The old tag `frozen-reference` is kept, untouched**, pointing at `8aa205e5`, the Reference as measured by R0508–R0512 before this correction; its message is history.
 - **The goldens are not regenerated.** `golden/*/manifest.txt` carry `machine db34afe5` (the `--commit` the exporter was given). The corrected Reference reproduces every F line byte for byte (Context 6), so the statement the goldens make — these frames and audio are the Reference's — stays true; regenerating would change only that header line and, for `profile_host.txt`, host-dependent times. **Decided by Francesco, 2026-10-06 (point 3): `golden/` stays byte-unchanged**; Gate 4's check is `git diff --exit-code -- golden/` after a regeneration into a scratch directory shows equal F lines. §28.5's "regenerates the golden output" is satisfied by the regeneration and comparison; the committed files do not move.
 - **v1.3's cycle-level requirements** (§28.5, §31.4 for a Reference-correcting release): the rule is evaluated once per colour clock in a fixed place (and, for an INTREQ write, once at the write's tail, in the same colour clock), reads CIA and INTREQ state of the same clock, and adds no state; the Reference's determinism evidence (the memcmp'd suites, two runs byte-identical) is repeated at Gate 4 (spec §4).
 - **Not touched in `reference/`**: everything else — a third file (`am_drive.c`) is not patched (A1.D3) — including the stale "edge" names the Reference's other comments carry.

**A1.D6 — Tests, amended where their assertions live.** Exactly the assertions that pinned I-4, found by running the suites on the corrected tree (Context 6) and by the sweep (spec §1): `tests/machine/test_machine_interrupts.c` `test_edge_detection_in_both_orders` (`:729`) order A (its three checks "the program clears INTREQ.PORTS WITHOUT reading the CIA's ICR first", "THE BIT STAYS CLEAR AND THE INTERRUPT IS LOST …", "the CPU runs straight past …") is **rewritten to I-5's observable** and the function renamed; the file's header chain "falling edge observed per CCK -> INTREQ bit 3/13 [D5, I-4]" (`:20`), the section title "5. I-4's observable, in BOTH orders" (`:726`) and the messages that say "interpretation I-4, EDGE" (`:684-686`) and the messages that name the previous-level scalars "the edge detector's memory" or reason by an edge (`:691`, `:697` — the chain text Amends 6 rewrites —, `:721`, `:752-756`, `:777`, `:786`, `:820`, `:839-840`) are reworded — **messages only, no assertion changes there** (their conditions still hold; `:1093`'s "edge sampling and derivation" names ADR-0023 D3's wording and stays, as do the level-7 edge mentions `:37`, `:919`); `tests/machine/test_disk_drive.c`'s comment at `:866-875` (and its "edge block" words at `:870`, `:878`, `:903`) ("…the INDEX under test then produces NO NEW EDGE - INTREQ is a latch and a line that never released cannot rise again (the model's own F-II1)…") states edge reasoning for an ordering that stays necessary for a different reason, and is reworded. **The new tests are not appended there**: they live in `releases/R0530_Workbench_Hang/tests/host/` (spec §3), per Francesco's standing instruction.

### What does not change

- **The goldens of the three titles: byte for byte.** Gate 0 S6 (F lines) and Gate 1's differential (F lines on both machines; the new machine's complete barrier stream equal to the unchanged machine's on all three; Reference rows equal across the two timing variants).
- Every other behaviour of ADR-0023: INTENA/INTREQ widths and the SET/CLR protocol (D1, D2), the Paula level and its two derivation points (D3), `external_ipl` and CC-9 (D4), the RESET reach (D6), the autovector entry (ADR-0012). A CIA line **releasing** clears nothing.
- The machine layout, the barrier hash's field list and the Oracle's criteria. The Reference's cycle model.
- Everything that does not meet an asserted CIA `/IRQ` while a PORTS/EXTER clear is pending: the rule differs from I-4 only in the case "line low, bit clear".

### Alternatives considered

1. **Keep I-4 (edge) and add nothing — Alternative (A) stays rejected.** Rejected: the defect is reproduced and cured (Context 1–2, 6); the ADR's own D5 had withdrawn Alternative (A)'s first ground (Context 4), the second — F-II4's transition wording — does not separate the models, and the corpus sweep found primary text describing the lines as level-sensitive (Context 4). Its recorded cost, the livelock of a handler that never reads the ICR, is real and stays (A1.D1), but it is the cost of a faithful level latch and does not occur with Kickstart 1.3's servers (the three titles are unchanged).
2. **Keep the edge latch and re-poll in Exec's path** (the system's chain re-checks the CIA's ICR after clearing PORTS). Rejected: Exec is guest code in ROM; no model change in guest software is admissible (Manifest §7.2: no hidden compatibility hacks), and an emulator-side re-poll is the same level rule under another name, at a worse place.
3. **Leave the Frozen Reference divergent** (correct the new machine only). Rejected by Francesco's decision 2: it would make any run that meets the race differ between the two machines and the Oracle's instrument carry a known defect; the cost named in Gate 0 (the acceptance set would still pass at ε = 0) is what the decision judged against.
4. **Set the bit at the next colour clock's block only (not inside the INTREQ write).** One code point per tree, the form Gate 0's S6 proved. **Rejected (C2, §7.3):** it opens a one-colour-clock window that exists only through engine order and that the Copper exposes (2,264 of 40,000 polls against 0; A1.D2), and it differs from both cross-checks. Equal on every acceptance workload (A1.D2 (d)); it stays on record: were it adopted later, the two write-path statements would be dropped, the window disclosed with its measurement, and the rest would stand.
5. **Remove `irq_prev_*`.** Rejected on §6.5 (A1.D4); Francesco decided to keep them (point 2).
6. **Require hardware evidence first** (the diskette on an original A500). Offered as Gate 0's Q1; Francesco decided against waiting. It stays the discharge of I-5 (Register).

### Consequences

1. **Both machines change** by the same two conditions and the same two write-path statements; **the goldens and the acceptance set's published state do not move** (Context 6).
2. **The hang diskette boots on both**, the Reference to the golden's quiescent frame (`b26dafec…`, constant from field 3,299). A CIA-A or CIA-B event in the PORTS/EXTER race window is no longer lost; the keyboard and the microsecond timer no longer die in it. This is the model's own correction; whether the *hardware* is level is I-5's open question.
3. **Tests that encoded the edge rule** (found by running the suites on the corrected tree, Release, 205 tests: 204 pass; measured on the next-CCK build, and the same-CCK build fails the same three checks in that suite, Gate 1): `machine_interrupts` — **three checks**, all in `test_edge_detection_in_both_orders` order A, rewritten where they live (A1.D6). Everything else passes unedited, including `test_disk_drive` (EXTER one colour clock after the index pulse is unchanged: the drive ticks after the block), the R0462/R0464 disk suites, the R0518–R0529 suites, the structure checks (23 scripts, rc 0) and the hash-coverage check. `verify` (Debug) is Gate 3/4's run and may find more; any further failure is dispositioned in the spec's list.
4. **The new machine's `verify` and the Oracle**: unchanged outcomes expected and measured (barrier streams equal on the three titles).
5. **The Reference's instrument identity changes**: `reference/` equals `8aa205e5` **plus** a one-patch correction (two files); `check_reference_frozen.sh` is retargeted; the manifest is regenerated; a second tag appears (A1.D5). Anyone measuring "against the Reference" after R0530 means the corrected one.
6. **Board image**: `am_chipset.c` is in it; a rebuild is owed and the board half (Manifest §32.3: "Bare-Metal Target Validation where applicable") is **Francesco's**, joined to the next batched sitting (spec §4).
7. **Documents to update at Gate 5** (the orchestrator's): `docs/adr/0023-…md` (banner, status), `reference/README.md`, `FROZEN_REFERENCE_MILESTONE_STATE.md`'s note on the tag, the milestone register (R-WB1 closed; the rows below), `CLAUDE.md`'s line on the Reference tag, `NEXT_BENCH_SITTING.md`.

### Register (owner and trigger for every row)

| item | state | owner / trigger |
|---|---|---|
| **R-WB1** Workbench stuck after write-then-reboot | **closes at the freeze**: host evidence at Gate 4 (the hang diskette on both machines) and the board item of the batched sitting (Consequences 6) | owner R0530; reopen if the board shows the hang again, or any run shows PORTS/EXTER lost |
| **R-0023-I5** (new; the row ADR-0023 D5's residual never had) — the level latch is an **interpretation**: the lines' level-sensitivity is primary-sourced (AHRM nodes 029F, 02B1), the INTREQ latch's re-assert after a clear written while the line is low is not stated by any node | OPEN, hypothesis-grade | owner Francesco; trigger: an original Amiga 500 (the card's hang diskette booted there — gross outcome only, the admitted original-software evidence class), or an admitted source stating Paula's PORTS/EXTER latch; if the hardware hangs or the source says edge, I-5 is reopened and the Reference corrected back |
| **R-0023-TIMING** (new, C2) — the re-assert lands **in the same colour clock** as the INTREQ write (A1.D2): a timing convention no source gives, chosen under §7.3 and matched by both cross-checks | OPEN, disclosed convention | owner Francesco; trigger: an admitted source or hardware evidence on when INTREQ's PORTS/EXTER bit re-asserts after a clear while the line is low, or any release that makes a sub-colour-clock reader of INTREQ observable; if another timing results, the two write-path statements per tree change or go (one comparison per tree), the barrier-stream comparison of Gate 1 is repeated, and the Reference is corrected again by a new patch |
| **R-0023-PREV** — `irq_prev_a`/`irq_prev_b` observed but read by no decision (A1.D4) | OPEN, disclosed | owner: the next release that changes the barrier hash's field list (ADR-0069); trigger: that release's Gate 0 sweeps this row and removes the fields with the hash-layout change, or Francesco asks |
| **R-0023-REFID** — the Reference is `8aa205e5` + `R0530_level_latch.patch`; `check_reference_frozen.sh` retargeted; README correction list; two tags | OPEN until Gate 4 shows the retargeted check passing and failing on tampered copies (incl. a patch, the README list and `reference/` changed together without the others); the README's correction list must equal `reference/corrections/` | owner R0530 Gate 3/4; trigger: any later Reference-correcting release adds a second patch in `reference/corrections/` and the script's loop covers it |
| **R-0023-SERVERS** — a second driver of INT2\*/INT6\* is not modelled (A1.D1 (ii)) | disclosed | owner: any release that gives the expansion connector a real driver of those lines (ADR-0023 D4 (i) names the same trigger for `external_ipl`); trigger: that release |

### Decisions of Francesco (ratification, 2026-10-06)

Ratified with the words **"ratifico A1 ad ADR-0023, 1–6 sì"**. His answers to A1's six points:

1. **The re-assert timing: the same colour clock** as the clearing write, inside the INTREQ write (A1.D2). The next-colour-clock form stays Alternative 4; R-0023-TIMING keeps the convention open.
2. **`irq_prev_a` / `irq_prev_b` are kept** and still updated (A1.D4); R-0023-PREV makes the next hash-changing release remove them.
3. **`golden/` stays byte-unchanged** (A1.D5); the proof is the regenerate-and-compare of Gate 4.
4. **The reading of Manifest §2.3.1 is confirmed** (his decision of 2026-10-05, "correggi il riferimento", on the grade Context 4 and A1.D5 state), together with the reading of §2.3.2's "copy at the named commit" as the named commit plus its corrections: **the Frozen Reference is corrected**, by base commit `8aa205e5` plus the recorded patch `reference/corrections/R0530_level_latch.patch`.
5. **The tag `frozen-reference-r0530`** is created at Gate 5 on the freeze commit; the old tag `frozen-reference` is kept at `8aa205e5`.
6. **Freeze on host evidence**; the board's write-then-reboot repeat is carried to the next batched sitting as the open board half of R-WB1 (reopen trigger in the Register).
