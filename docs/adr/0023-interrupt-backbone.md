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

> **Implemented and FROZEN 2026-11-21 with R0563** (with Amendment A3 and its addendum D-A3.8), by his choice, as received, *"a: congela e unisci (Recommended)"*; merged to `main`; the Frozen Reference corrected by `reference/corrections/R0563_register_write_latency.patch` (tag `frozen-reference-r0563`); the shipped image `kernel8-r0563-shipped.img` (`releases/R0563_Eon_Interrupt_Sampling/docs/gate5_freeze.md`). **Amendment A2 (R0563) RATIFIED by Francesco 2026-11-18** ("ratifico, tutte a (Recommended)": R1 a, R3 a, R4 a, R6 a, R7 a) — **H-7 is re-decided for the register-write path: a rise or fall of the interrupt level caused by a custom-register write (INTREQ, INTENA, the direct-mode AUDxDAT entry; the writer the CPU or the Copper) is hidden from every 68000 sample earlier than 3 colour clocks after the write (convention CC-41), the sample being the request CCK of the CPU's last bus cycle (UM Figure 5-11); a level change caused by a chipset event keeps H-7's boundary sample, restated; a stopped CPU follows the same rule** — F-10 and the Future implications' H-7 sentence are annotated inline below, and the amendment is stated in full at the end of this document. Decisions 1–7 and Amendment A1 are not otherwise amended; D4's composition at the read point stands (the connector's `external_ipl` is composed after the hold and is not held).
>
> **Amendment A3 (R0563) RATIFIED by Francesco 2026-11-21** ("ratifico, tutte a (Recommended)": Q1 a, Q2 a, Q3 a, Q4 a, Q5 a) — **CC-41 is unchanged; its representation in the new machine is re-decided** so that a closed window costs nothing per step and per colour clock: `ipl_hold_until` is the one sentinel (non-zero exactly when a window is open), `ipl_poll_cck` and `ipl_clock` are removed from the new machine, and the register-write note reads Master Machine Time through a wiring pointer, `ipl_clock_src`, attached once at `am_machine_init` (ADR-0033's standing constraint annotated). The Frozen Reference keeps A2's representation byte for byte. Amendment A2's representation sentences are annotated inline; the amendment is stated in full at the end of this document.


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

   > **[Amendment A2 to ADR-0023 (R0563), RATIFIED by Francesco 2026-11-18.]** Superseded: the figure was re-read (UM p.5-10: the sample is at the end of S4 of the last bus cycle), the granularity exists (every CPU bus cycle has a request CCK), and *Eon* is an observable that distinguishes the readings. The poll's convention now differs by cause: register-write changes CC-41, chipset-event changes H-7.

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

  > **[Amendment A2 to ADR-0023 (R0563), RATIFIED by Francesco 2026-11-18.]** The re-read landed at R0563 (A2).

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

## Amendment A2 (R0563) — a level change made by a register write reaches the 68000's sample 3 colour clocks later: H-7 re-decided for the register-write path (convention CC-41)

**Status: IMPLEMENTED and FROZEN 2026-11-21 (R0563)**, with A3 and D-A3.8, by his choice, as received, *"a: congela e unisci (Recommended)"* (`releases/R0563_Eon_Interrupt_Sampling/docs/gate5_freeze.md`); no text of A2 changes at the freeze. **RATIFIED by Francesco 2026-11-18 ("ratifico, tutte a (Recommended)": R1 a, R3 a, R4 a, R6 a, R7 a).** The ratified text is Gate 1 revision 2, `releases/R0563_Eon_Interrupt_Sampling/docs/gate1/amendments_draft_rev2.md` (commit `c0462d74`), reproduced below with its headings demoted one level, its `<date>` placeholders filled and nothing else changed; his answers are under "Decisions of Francesco" at the end. **Revision history:** revision 1 (`amendments_draft.md`, commit `9d22ffac`, drafted on Sonnet 5.5) was reviewed blind at Gate 2, attempt 1, on Opus 5.5: PASS WITH CONDITIONS C-1..C-12 and notes N-1..N-8 (`docs/gate2_blind_review_1.md`, commit `7714f2fe`); revision 2 applied them (the revision log below). **Paths:** in this text `docs/...` and `evidence/...` are under `releases/R0563_Eon_Interrupt_Sampling/` (`evidence/` is `docs/gate1/evidence/`); "G0 t1" .. "G0 t3" are that release's `docs/gate0/` records and "EW" is `docs/research/eon_wolf/` on `research-eon-wolf` (`4f2046a4`). The specification Gate 3 implements is `docs/gate1/spec_rev2.md` (A2.5 names `docs/gate1/spec.txt`, revision 1's copy; read revision 2's).

- **Release:** R0563 *Eon's missing wolf head and lower bird flock*, a Reference-correcting release (Manifest 28.5, 31.4; `reference/README.md`, "The procedure"; ADR-0023 Amendment A1: base plus patch).
- **His words, verbatim, 2026-11-17:** *"R0563: Q1 a; Q2 a; Q3 a"*. As recorded in the Release Document (`releases/R0563_Eon_Interrupt_Sampling/R0563_Eon_Interrupt_Sampling.md`, "Status"):
  - **Q1 (a)**: candidate C3. A rise or fall of the interrupt level caused by a custom-register write (INTREQ, INTENA, the direct-mode AUDxDAT path; the writer the CPU or the Copper) reaches the CPU's IPL sample 3 CCK later. Chipset-event changes keep today's timing.
  - **Q2 (a)**: the same rule for a CPU stopped in STOP.
  - **Q3 (a)**: 3 CCK is stated as a convention, not as a sourced fact: *"a change made by a register write is never recognised at the end of the instruction that writes it; it is recognised at the next boundary"*.
  - The questions as asked are in Gate 0's Task 5 (`docs/gate0/t3_t4_t5_rule_amendments_question.txt`, "Proposed question"); his letters are read against them.
- **Evidence class (his decision, as received):** indirect: the program's intent, WinUAE and vAmiga (hypothesis grade), his recording. Precedent: R0556's answer 1 (ADR-0036 A4 / ADR-0026 A2 / ADR-0037 A2), accepted for BPU = 7.
- **Gate 0 record:** `releases/R0563_Eon_Interrupt_Sampling/docs/gate0_research.md` and `docs/gate0/` (cited **G0 t1**, **G0 t2**, **G0 t3**); the research `docs/research/eon_wolf/` on `research-eon-wolf` (`4f2046a4`), cited **EW**.
- **Gate 1 measurement:** a scratch prototype of the DESIGNED rule (not the research candidate) on the Reference tree; revision 2's is `docs/gate1/evidence/rev2_prototype_reference.diff.txt` (revision 1's `prototype_reference.diff.txt` is kept), and the same design ported to the new machine's tree for the existing tests, `evidence/rev2_machine_tests.txt`. Both are scratch, outside the repository's trees, never committed as code. What they measured is stated in A2.9; what they did not measure is stated there too.


### REVISION LOG (revision 1 -> 2; "G2" = `docs/gate2_blind_review_1.md`; one line per condition and note)

| item | disposition | where in this text |
|---|---|---|
| **C-1** | APPLIED, the reviewer's recommended fix. A window is retired only when a POLL has passed its end: the poll calls a new mutator `am_chipset_ipl_polled(chipset, timing.cck)` (stores `ipl_poll_cck` and retires a finished window), and `ipl_note_write` retires the window only if `ipl_hold_until <= ipl_poll_cck`, else it merges. Any later sample is >= the last poll's CCK, so a retired window can never be asked about again. `am_chipset_ipl_at` stays pure. Prototype re-run: the 70 F lines, the three END totals and *Eon*'s 4913/late 0 are unchanged; T13 kills M13. "Window replaced while unpolled": 0 on the three titles and on *Eon*. | A2.3 terms, D-A2.2, D-A2.4, D-A2.7; A2.5; A2.6 item 3; A2.9 items 1-2, 8; A2.8 D/E |
| **C-2** | DISCLOSED: `s` inherits H-2's placement of the idle remainder at the instruction's end; a Copper write in a long instruction's idle tail is hidden at that boundary in the model where the figure would show it. | A2.4 "Where the sentence is NOT true"; R-IPL-REQPOINT (A2.7); A2.11 |
| **C-3** | in the spec (predicate and T-EQ bus half). | spec_rev2 section 3.2, T-EQ |
| **C-4** | in the spec (all size pins; both compiler figures). **Measured: the CORES figure does not move; the OFF figure moves +48.** | spec_rev2 section 3.3; A2.9 item 9 |
| **C-5** | in the spec (the barrier-hash consequence restated: every stream changes; both barrier goldens; the manifest `machine` line). | spec_rev2 section 3.1; A2.9 item 5 |
| **C-6** | APPLIED: `aud_ir` added; the new machine's lines for every event site; CIA register writes are not custom-register writes. | A2.3 "Not register writes" |
| **C-7** | APPLIED: cadence facts corrected (a Copper MOVE writes at its second fetch and never twice inside 4 CCK; the CPU can write every 2 CCK: a long write puts INTENA at W and INTREQ at W+2). | D-A2.4; A2.8 E |
| **C-8** | in the spec (T-EQ restated; fail-first vs regression guards; T10 sweep; M10 resolved by dropping `cpu_req_valid`). The ADR-0015 banner is updated for the dropped field. | spec_rev2 section 5; A2.6 item 3 |
| **C-9** | in the spec (trace-compare differential, as R0559's `run_audio_diff.sh`). | spec_rev2 section 5 |
| **C-10** | in the spec (performance acceptance criterion, host stop threshold and board row). | spec_rev2 sections 3.6, 9 |
| **C-11** | APPLIED: Manifest v2.2:1980; the R0325 record's real path and line; the reviewed copy is the `.md`. | A2.1, A2.10 |
| **C-12** | APPLIED: R2 and R5 are information; R3 is re-posed on C-1's fix; R7 recommends Opus; R1, R4, R6 stay his. | A2.12 |
| **N-1** | APPLIED (field order in the spec; the prototype measured it: `clx_merged` @556, `ipl_clock` @560, `aud_lazy_debt` @592). | spec_rev2 section 1, 2.1 |
| **N-2** | APPLIED: the spec zeroes `cpu_req_end`; the revision 2 prototype does too. | spec_rev2 section 2.1 |
| **N-3** | APPLIED: the invariant `ipl_clock == timing.cck` whenever a register write can occur, with its reason and a test (measured: 0 violations in 10 steps including a RESET instruction). | D-A2.7; spec_rev2 sections 2.1, 3.1, T14 |
| **N-4** | APPLIED: nothing may advance `timing.cck` between a step's end stamp and the next poll; a structural check and a step-driver test are specified. | A2.10; spec_rev2 sections 3.5, T12 |
| **N-5** | information (verified by the reviewer). | none |
| **N-6** | APPLIED: `am_chipset_ipl`'s header is reworded. | A2.6 item 7 |
| **N-7** | information; H-7's restated rows go to the Reference's residual register. | A2.7 |
| **N-8** | APPLIED: Gate 3's ctest includes every `aminds_reference`-linked target. | A2.11 |
| *(new, found while applying C-8 (d))* | `cpu_req_valid` is dropped: the step-end stamp makes it redundant (M10 was equivalent). Prototype: identical results. | D-A2.2; A2.5; spec_rev2 |

---

### 0. FORM: one amendment, in ADR-0023; the other ADRs are annotated in place (the decision, with reasons)

**Proposal: ONE amendment text, applied as ADR-0023 Amendment A2. The clauses of ADR-0013 D2/D3, ADR-0015 D10, ADR-0024 D7, and the register rows are AMENDED IN PLACE by annotations that name A2, and receive no amendment number of their own.**

Reasons, from the precedents:

1. **There is one rule and one convention.** H-7 is a register row, not an ADR decision; the four ADRs cite it, none of them owns it. R0530 (ADR-0023 A1), R0549 (ADR-0036 A3), R0551 (ADR-0037 A1) and R0557 (ADR-0028 A1) each re-decided ONE convention in ONE ADR, and the clauses elsewhere that restate the convention were annotated, not given letters.
2. **The in-place form for another ADR's clause is already the project's.** ADR-0036 Amendment A2 changed ADR-0015 Decision 4's clause (3) and did it by the banner "AMENDED IN PLACE by ADR-0036 Amendment A2 (R0495/R0496, RATIFIED 2026-09-23)" at `docs/adr/0015-timed-bus-path.md:256-262`, with the deviation recorded in the amending ADR. ADR-0024 A1 did the same to ADR-0013 D3 and ADR-0015's list ("Annotation, 2026-09-11 — ADR-0024 A1", `docs/adr/0013-cck-master-clock-and-machine-step.md:265-276`, `docs/adr/0015-timed-bus-path.md:502-509`). Neither ADR-0013 nor ADR-0015 has a numbered amendment today.
3. **R0556's two letters are not the precedent here.** ADR-0026 A2 and ADR-0037 A2 were two letters for one text because two conventions lived in two ADRs (CC-14 in ADR-0026, C-DN3 in ADR-0037) and each ADR's own decision changed. Here the decision that changes is one: when the 68000's sample sees a level that a register write caused. Four letters (ADR-0013 A1, ADR-0015 A1, ADR-0023 A2, ADR-0024 A2) would restate it four times and invite four readings.
4. **Why ADR-0023 is the home.** It owns the level (D3's derivation, D4's composition at the read point), carries "H-7, recorded (F-10)" and its Future implications name H-7's re-read (`docs/adr/0023-interrupt-backbone.md:330-335`, `:414-415`), and the new state lives in the chipset (Paula). The CPU-side half (the request CCK of the last bus cycle, recorded by the bus and read by the poll) is small, and ADR-0015 D10 gets its banner.

**The alternative, stated for Gate 2 and for him:** a letter in each (ADR-0013 A1, ADR-0015 A1, ADR-0023 A2, ADR-0024 A2), the same text under four headings, as R0556 did for two. It is heavier and says no more. If Gate 2 prefers it, the text below splits without change: A2.3 D-A2.2 (the sample point) goes to ADR-0015 as its D10 amendment and D-A2.1, D-A2.3 to D-A2.7 stay in ADR-0023.

**Letters, checked** (`grep -n "^## Amendment"`): ADR-0023 has A1 only (`:422`) so this is **A2**; ADR-0024 has A1 only (`:298`); ADR-0013 and ADR-0015 have none (ADR-0015's "Amendment A2" strings name ADR-0036's). The convention number **CC-41** is the next free one (the highest in `docs/adr/*.md`, the state files, `src/` and `reference/` is CC-40; checked by grep, to be re-checked at ratification).

---

### A2.1 — The convention being re-decided, and why

**H-7** (register row, `CORRECTNESS_CAMPAIGN_STATE.md:350`): "IPL is sampled at the start of the step, the same CCK as the previous boundary" | reason: "Figure 5-11 does not fix the point relative to the instruction's last bus cycle" | trigger: "bus-trace evidence; Figure 5-11 re-read at the CIA/interrupt work". Carried by `MACHINE_TIMING_MILESTONE_STATE.md:1606` ("sample at the start of the step, same CCK as the previous boundary (ADR-0013 Decision 2)"), the registration line `:1461`, and last carried by `HISTORICAL_BOOT_MILESTONE_STATE.md:193` and `CUSTOM_CHIPSET_MILESTONE_STATE.md:580` (both "open; consequential since R0407; the boundary-poll convention stands").

**The model today** (read, not assumed): `am_machine_step` polls at the START of every step (`reference/src/machine/am_machine.c:283`; new machine `src/machine/am_machine.c:460`). It reads `chipset->ipl`, which `derive_ipl` writes EAGERLY inside every INTREQ/INTENA write (`reference/src/machine/am_chipset.c:194`; the write's tail `:2591`; the AUDxDAT site `:2001`; new machine `:222`, `:2553`, `:1955`). So a level a write raises is read by the very next poll, before the next instruction. *Eon*'s main loop (`move.w #$8004,$DFF09C` at `$C033B0`, then `cmp.l $C09580,d2` at `$C033B8`) takes its own SOFT interrupt before the compare, the compare fires its overrun branch on every iteration, the loop runs every other field, the loader is starved and the wolf part starts 139 fields late (EW findings §1, §4).

**What changed since H-7 was written** (G0 t1 §2, established): H-7's reason is inaccurate as written. The MC68000 User's Manual's Figure 5-11 (the figure is the UM's, p.5-10; the AHRM's chapter 5 has Figures 5-1..5-8 only) places "IPL2-IPL0 SAMPLED" at the falling clock edge that ends S4 of "LAST BUS CYCLE OF INSTRUCTION (READ OR WRITE)". R0325 knew the sample is in the last bus cycle and chose the boundary as a convention because the model then had no intra-instruction sampling grain (`releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md:641`, "User's Manual Figure 5-11 shows IPL2-IPL0 sampled during the last bus cycle"; ADR-0023 F-10, ADR-0024 D7). The grain exists in the model: every CPU bus cycle is a timed `am_bus_cpu_cycle` with a known request CCK.

**What the figure and the other sources do NOT settle** (G0 t1 §2-§3, unknown): Paula's latency from an INTREQ/INTENA write to its IPL pins; whether a change after the sample is recognised at that boundary; the sample with wait states. So **no primary source decides *Eon*** (G0 t1 §3). This amendment is a convention chosen on indirect evidence, by his decision.

---

### A2.2 — The evidence, stated exactly

**Primary (read at Gate 0; quotes there):**
- UM Figure 5-11, p.5-10: the three arrows measured on the rendered page: "IPL2-IPL0 TRANSITION" at the rising edge that starts S4, "IPL2-IPL0 SAMPLED" at the **falling edge that ends S4 of the last bus cycle**, "IPL2-IPL0 VALID INTERNALLY" at the end of S5 (G0 t1 §2). Corroborated by UM 5.3 p.5-15 ("sampled on the falling edge of the clock and is valid internally after the next falling edge"), Figure 10-4 note 1 p.10-13 (setup time #47 "guarantees their recognition at the next falling edge"), and UM 6.3.2 p.6-12 ("Pending interrupts are detected between instruction executions").
- AHRM node023D: Paula is clocked by CCK, takes register writes on RGA and drives IPL0-2 directly. **No timing between the two.** RKRM node0303, node030D: the order of events only. The PRM has no hit.
- PRM STOP, p.6-85: silent on the sample point of a stopped CPU.

**Indirect, by his decision (every item below the primary line is NOT a primary statement):**
- *The program's intent* [inferred]: *Eon*'s overrun test sits immediately after the switch and only makes sense if the self-raised interrupt arrives after it; under today's rule it fires on every iteration (EW §6).
- *WinUAE `3ce96be0ecf1…` and vAmiga `7ae95310…`*, **hypothesis grade (ADR-0060)**, as recorded by Gate 0 (G0 t1 §5; **not re-opened at Gate 1**): both delay every level change and give "taken after the NEXT instruction" for *Eon*'s instruction. Their shapes differ (WinUAE: 0.5 + 0.5 CCK pin delay and a 2 CCK lead before the last bus cycle; vAmiga: a 3-CCK pipe, the CPU polling inside the last bus cycle); their constants are in their own phase conventions. **They are counted as ONE hypothesis, not two** (R0530's framing: "their independence is not established").
- *vAmiga runs the demo with the script on time* (EW §4): an emulator run, admissible only as a statement of its authors' model.
- *His recording* of the demo (two frames at 1:40 and 1:44, hardware of unknown origin; not committed). *His own board run shows the model's present behaviour and is not evidence for the change.*

**The class, stated honestly:** the **CPU half** (the sample is inside the last bus cycle, not at the boundary) is PRIMARY, from one figure. The **Amiga half** (a register write's effect reaches the pins late enough that *Eon*'s write is not seen by its own instruction's sample) is **indirect**, with no hardware observation. The **number 3** is a convention (A2.4). Nothing here is a hardware capture or a bus trace; the trigger that re-opens the rule is in A2.8.

---

### A2.3 — The decision (what the Reference patch and the new machine implement)

**Terms.**
- **t_w**, a register write's CCK: the colour clock in which the write takes effect in the chipset: for the CPU, the CCK at which its bus cycle is granted (`bus->timing->cck` at the transfer point); for the Copper, the CCK of the tick that runs the MOVE. The chipset reads it from a copy of `timing->cck` that `am_chipset_tick` stores at its head (A2.3 D-A2.1; spec §2).
  > **[Amendment A3 to ADR-0023 (R0563, Gate 1 revision 3), RATIFIED by Francesco 2026-11-21 ("ratifico, tutte a (Recommended)").]** *In the new machine the chipset reads it through `ipl_clock_src`, the machine's Master Machine Time attached at `am_machine_init` (D-A3.3); no copy is stored. The Reference keeps the copy (D-A3.7).*
- **L = 3 CCK**, the register-write latency (constant `AM_CHIPSET_IPL_WRITE_LATENCY_CCK`).
- **s**, the sample CCK: **the request CCK of the CPU's last bus cycle** (recorded by `am_bus_cpu_cycle` after `settle_debt` and BEFORE any slot wait: the CCK at which the access first asks for the bus); **if the CPU has performed no bus cycle since the last poll, or if time has passed since the end of the step whose bus cycle it was** (a stopped CPU; the first step after a reset; a caller that advances the clock between steps, as the existing suites do), **the CCK at which the poll runs**. (The second clause is what makes a stale request unusable: the bus stamps the CCK at which each executed step ended, and the poll honours the recorded request only if the clock still reads that stamp. A stopped CPU, a reset machine and a machine whose clock was moved between steps therefore never have a matching stamp: no separate "valid" flag is kept, revision 2.) **The poll's CCK**, `p`, is also recorded: the poll tells the chipset through `am_chipset_ipl_polled(chipset, p)`, which stores it as `ipl_poll_cck`; a later sample is never earlier than `p` (the next instruction's bus cycles come after the poll), which is what lets D-A2.4 retire a window safely.
  > **[Amendment A3 to ADR-0023 (R0563, Gate 1 revision 3), RATIFIED by Francesco 2026-11-21 ("ratifico, tutte a (Recommended)").]** *In the new machine `p` is not stored. The retire compares `ipl_hold_until` with `p` as passed, and the merge test uses `ipl_hold_until == 0`, equivalent by I1 (D-A3.2).*
- **A register write** is exactly one of these three (enumerated from the code, both trees):
  1. a **CPU write** to INTREQ (`$DFF09C`) or INTENA (`$DFF09A`): memory's decode calls `am_chipset_custom_write_offset` (`reference/src/machine/am_memory.c:822`; `src/machine/am_memory.c:843`), which reaches `am_chipset_custom_write`'s SET/CLR tail (`reference/src/machine/am_chipset.c:2486` and `:2591`; `src/machine/am_chipset.c:2440` and `:2553`);
  2. a **Copper MOVE** to INTREQ or INTENA: `cop_execute`'s `am_chipset_custom_write_offset(chipset, offset, chipset->cop_ir2)` (`reference/src/machine/am_chipset.c:4545`; `src/machine/am_chipset.c:4488`), the same tail;
  3. the **direct-mode AUDxDAT entry**: a CPU or Copper write to AUDxDAT whose channel is idle with DMA off and its interrupt clear fires Figure 5-8's 000->010 arc, which sets AUDxIR (`aud_dat_write_event`, `reference/src/machine/am_chipset.c:5426`, `:5434`; the site `:1999-2001`; new machine `:1953-1955`). The channel's OWN DMA delivery also arrives at this case, but the arc requires /AUDxON, which a delivery never has, so it cannot enter.
- **Not register writes** (chipset events: today's timing is kept): every other site that sets an INTREQ bit, Reference / new machine: DSKSYNC (`reference/src/machine/am_chipset.c:3352` / `src/machine/am_chipset.c:3313`), DSKBLK (`:6066`, `:6246` / `:6177`, `:6357`), TBE (`:6408` / `:6519`), RBF (`:6522` / `:6633`), BLIT (`:7324` / `:7435`), **the audio engine's `aud_ir`** (`:5268` / `:5211`, the arcs' AUDxIR), VERTB (`:10376` / `:8054`), and PORTS/EXTER in the tick (`:10650`, `:10656` / `:8328`, `:8334`); and the PORTS/EXTER re-assert at the INTREQ write's tail (`:2588`, `:2589` / `:2550`, `:2551`, ADR-0023 A1.D2), which is the chipset's level-following and is counted INSIDE the write's before/after comparison (it can only undo part of a write's effect, never add to it). DMACON and ADKCON writes reach the same tail but never change the level and are not noted. A write to any other register is not a register write for this rule. **CIA register writes are not custom-register writes**: a write to a CIA register changes INTREQ only through the CIA's `/IRQ` line and the tick's PORTS/EXTER block, which is an event (the 8520's own timing is not Paula's).

**D-A2.1 — The effect of a register write is hidden from every sample earlier than t_w + L.**
For a register write at t_w, the bits it CHANGED in INTREQ (and in INTENA, INTEN included) are read, for every sample s < t_w + L, with the value they had BEFORE the write; for s >= t_w + L they have their present value. **Every bit the write did not change is read as it stands** (a chipset event that sets a bit in the window is therefore NOT delayed by this rule, except as D-A2.4's residual and D-A2.5's enable case say). The level Paula presents to the poll is the existing derivation (ADR-0023 D3: INTEN gate, maximum over INTREQ & INTENA) applied to those read values. A rise AND a fall are both held: the level before the write is presented until t_w + L (the "fall" is the Disable race: A2.9 consequence 4).

**D-A2.2 — The 68000 samples at the request of its last bus cycle.**
At the poll that starts a step, the sample CCK s is as defined above, and the level the poll reads is D-A2.1's at s. It replaces "the boundary CCK" of ADR-0015 D10. The poll first READS the level (`am_chipset_ipl_at`, a pure read) and only THEN records its own CCK (`am_chipset_ipl_polled`), which also retires a finished window. **The order is load-bearing:** retiring before the read would drop a window the current sample `s <= p` still needs (the revision 2 prototype did exactly that once, by mistake, and the three titles' F lines became equal to `golden/`, i.e. the rule vanished; mutant M14). The poll still runs exactly once per boundary (ADR-0012), still ORs `external_ipl` (CC-9, ADR-0023 D4: the connector's drive is not a register write and is not held), and the level-7 edge rule still works on the composed level AFTER the hold (the history records what is presented).
> **[Amendment A3 to ADR-0023 (R0563, Gate 1 revision 3), RATIFIED by Francesco 2026-11-21 ("ratifico, tutte a (Recommended)").]** *In the new machine the poll consults `ipl_hold_until` first. If it is 0 the level is `ipl` and nothing is called or stored. Otherwise the read and then the retire run as written (D-A3.4). The order is still load-bearing.*

**D-A2.3 — A chipset-event change keeps today's timing (H-7 restated, not removed).**
A level change caused by a chipset event (the list above) is read by the poll at the boundary exactly as today. H-7 survives for that class with its reason rewritten: *the figure places the sample in the last bus cycle; the model keeps the boundary for event-raised levels because their raise CCKs (VERTB at line 0, BLIT at the last D, the CIA at its E edge, ...) are themselves conventions with no CCK-level source, and this release does not retime a family of conventions on no new evidence.* It is NOT a claim about hardware: one 68000 samples one set of pins, and the model now keeps two sample rules side by side (register-write changes at the request CCK; event changes at the boundary). That inconsistency is Q1 (a)'s scope choice, recorded as register row R-IPL-EVENTS (A2.7).

**D-A2.4 — Writes inside one window are merged; a window is retired only by a poll.**
A register write that changes a level bit while a window is open (that is: `ipl_hold_until > ipl_poll_cck`, no poll has yet passed its end) MERGES into it and restarts it at t_w + L: the bits both writes changed keep the value they had before the FIRST write, the bits only the later write changed keep the value they had before that write. In effect the writes reach the sample together at the later one's t_w + L. It is never earlier than D-A2.1 says for either write. **A window is NOT retired by the clock** (revision 1 did, `ipl_clock >= ipl_hold_until`, and could drop a window while a sample older than its end was still to be taken: a second write at t2 >= t1 + 3 before the poll, e.g. a Copper write landing between the CPU write and the poll, discarded the first window and the poll showed the first write early: G2 C-1). It is retired by `am_chipset_ipl_polled` (which, called after the poll's read, zeroes `ipl_hold_until` and the mask/old pairs when `ipl_hold_until <= p`, so that the window state is canonical: zero whenever no window is open, which `machine_state_equal` and T-EQ rely on, G2 C-8 (a)) and, redundantly, by a write that finds `ipl_hold_until <= ipl_poll_cck`, because every later sample is >= `ipl_poll_cck`.
> **[Amendment A3 to ADR-0023 (R0563, Gate 1 revision 3), RATIFIED by Francesco 2026-11-21 ("ratifico, tutte a (Recommended)").]** *In the new machine: `ipl_hold_until != 0`, and a write that finds `ipl_hold_until == 0`; the same windows (I1).*
- **The cadence, corrected (G2 C-1, C-7):** the Copper writes only at its second fetch of a MOVE, so two Copper writes are at least 4 CCK apart and never merge with each other; the CPU can write every 2 CCK (a long write puts INTENA at W and INTREQ at W + 2) and a Copper write can land anywhere between. A merge therefore needs the CPU's two writes of a long write, or a Copper write and a CPU write within 3 CCK, or a Copper write between a CPU write and the poll.
- **Cost, disclosed:** a merge delays the earlier write to the later write's t_w + L, that is by the gap between the two writes beyond its own t_w + L. Inside one window the gap is at most L - 1 = 2 CCK; for a Copper write between a CPU write and the poll it is the distance to that Copper write (4 CCK in the case of G2 C-1). It never shows a write EARLY.
- **Residual, disclosed:** a chipset event that sets a bit the same window's write also changed (the same INTREQ bit) is read at the window's end, up to L CCK late (T9).
- **Measured on the three titles and on *Eon* (revision 2 prototype counters, `evidence/rev2_counters.txt`):** 0 merges and 0 "windows replaced while unpolled" (the C-1 case) in 117,981 / 38,281 / 36,290 level-bit-changing writes of *Workbench 1.3* / *Capricorn One* / *State of the Art* and in 58,322 of *Eon* (fields 0..5700); chipset-event derivations inside an open window occurred 3 / 20 / 91 times in the three titles (revision 1 counters, `prototype_counters.txt`; the research candidate's output on them equals the designed rule's). The C-1 case is pinned by T13 (spec §5), whose M13 mutant restores revision 1's rule and is killed.

**D-A2.5 — An enable written in the window holds the level, not the event.**
If the window's write is an INTENA write (or sets INTEN), a pending bit that it enables is not presented until the window ends, whether it was pending before or is raised by an event inside the window: the event is not delayed, its ENABLE is. (A frame-wrap VERTB latched in the window with the enable written in the same window is presented at t_w + L, not before.) This is D-A2.1 applied; it is stated because the first test of the existing suite that meets it asserts the opposite (`test_agnus_skeleton.c`, A2.9).

**D-A2.6 — A stopped CPU.**
While the CPU is stopped (or has done no bus cycle since the last poll) the sample is the poll's own CCK, so a register-write change (only the Copper can make one while the CPU is stopped) wakes the CPU at t_w + L; a chipset-event change wakes it as today (Q2 (a)). The sources are silent on a stopped CPU's sample point (PRM p.6-85, UM): the rule is coherent with the convention (one register-write latency, whatever the CPU is doing) and is **not exercised by the three titles** (0 holds while stopped, 0 Copper INTREQ writes: G0 t3 §6); it is proved by a new host test (spec §5).

**D-A2.7 — Reset; the clock invariant.**
`am_chipset_reset` (power-on, `am_machine_reset`, and the RESET instruction: ADR-0023 D6, node0171) clears the window (`ipl_hold_until`, `ipl_poll_cck`, the two mask/old pairs) and `ipl_clock`; `am_bus_reset` clears `cpu_req_cck` and the step-end stamp `cpu_req_end` (revision 1's prototype forgot the second; the spec does not: G2 N-2); so a reset machine has no window and its first poll samples at its own CCK. **Invariant (N-3, a §16.3 coupling stated and tested):** `ipl_clock == timing.cck` at the end of every executed step and whenever a register write can occur, because `enter_one_cck` ticks the clock and then the chipset before any CPU transfer or Copper MOVE at that CCK (both trees), and `am_chipset_reset`'s zeroing of `ipl_clock` inside the RESET instruction is repaired by the ticks of that instruction's own boundary charge before any guest write can follow. Measured on the prototype: 0 violations over 10 steps including a RESET instruction (`evidence/rev2_scenario_output.txt`); the spec's T14 asserts it every step of a longer run. If `ipl_clock` is excluded from the barrier hash (spec §3.1) its value at the barrier equals `timing.cck`, which group 0 hashes.
> **[Amendment A3 to ADR-0023 (R0563, Gate 1 revision 3), RATIFIED by Francesco 2026-11-21 ("ratifico, tutte a (Recommended)").]** *In the new machine the window is `ipl_hold_until` and the two pairs; there is no `ipl_clock` and no `ipl_poll_cck`. N-3 becomes "the note's clock is `timing.cck`", which holds by construction. T14 stays in the Reference build; the new machine's form checks that `ipl_clock_src == &timing` after init and every reset.*

**D-A2.8 — The poll's comment and the headers' H-7 text are corrected in the same patch.**
`reference/src/machine/am_machine.c:254-258` says the sample point within the last bus cycle "is not legible in the sources on hand"; that is false (G0 t1 §2) and is replaced. So is the same sentence in `reference/include/aminds/am_chipset.h:3267-3272`, and `am_machine.h`, `am_bus.h` where they cite H-7 (spec §2.6). The new machine's copies (`src/machine/am_machine.c:431-435`, `include/aminds/am_chipset.h:3261-3267`, `include/aminds/am_machine.h:317`, `include/aminds/am_bus.h:265`) are corrected in the release's own change.

---

### A2.4 — The convention, in words (his Q3 (a)), and what the model realises

**CC-41 (new, numbered; R0563):** *"a change made by a register write is never recognised at the end of the instruction that writes it; it is recognised at the next boundary."* It is a **convention, not a sourced fact**: no source gives a Paula-side latency, and the sentence is what the three indirect pieces of evidence agree on. It is realised as **L = 3 CCK against the request CCK of the last bus cycle**.

**Why 3 and not 1 or 2** (G0 t3 §3, established for the model; confirmed by the Gate 1 prototype on *Eon*): in the model a CPU write is granted at W and its two CCK are charged afterwards; when it is the second-to-last bus cycle of its instruction (`move.w #imm,(xxx).L`: reads, the write, then the final prefetch) the final prefetch's request is exactly W + 2, because H-2 charges an instruction's idle remainder at its END. L = 1 or 2 still lets the write be seen (EW §5: late 128, not on time); L = 3 is the smallest that does not. When the write is itself the last bus cycle any L >= 1 hides it. The next instruction's last bus cycle requests at W + 4 at the earliest, so L = 3 and L = 4 both mean "seen exactly one instruction later"; 3 is the smallest.

**Where the sentence is NOT true in the model (disclosed, so the convention is not read as a theorem):**
- a word write followed by **two or more further bus cycles** (the first word of a long write to INTENA/INTREQ, a MOVEM, an instruction that writes and then reads again) is recognised at its OWN instruction's boundary if the last bus cycle's request is >= t_w + 3;
- overlapping writes (D-A2.4) can push a recognition one boundary later still;
- **`s` inherits H-2** (G2 C-2; H-2: "Bus cycles fall in the handler's own access order, each at the earliest grant; the remainder of the documented `n` is charged at instruction end", `CORRECTNESS_CAMPAIGN_STATE.md:347`): the model places an instruction's idle remainder AFTER its last bus cycle, so the request of the last bus cycle can lie well before the instruction's boundary. A Copper register write that lands in a long instruction's idle tail (after `s`, before the boundary) is hidden at that boundary in the model, where Figure 5-11, which samples in the last bus cycle itself, would place it as seen or not by the same rule. The model therefore adds up to one instruction of latency to such writes. It does not matter for *Eon* (a short instruction) and is not measured on the acceptance set; Gate 3 counts level-changing Copper writes with `s < t_w <= boundary` on the three titles and on *Eon*.
- the figure's own sample is the end of S4, about 1.25 CCK after the request (no waits); the request CCK is the model's grid point for it and, deliberately, ignores wait states (the sample is not moved by the slot waits that are contention-dependent numbers no source gives; G0 t3 §2). That choice is a convention too (R-IPL-REQPOINT).

**Discharge trigger (stated here, carried as register row R-IPL-LAT):** a bus trace or logic-analyser capture of an A500's IPL pins against a program's INTREQ/INTENA write, or a primary statement of Paula's write-to-IPL latency, or a title shown to depend on the 1-, 2- or 4-CCK values.

---

### A2.5 — Base plus patch (ADR-0023 A1) and the new machine

Stated here; the line-level specification is `docs/gate1/spec.txt`.

- **The Reference** is corrected by ONE new patch, `reference/corrections/R0563_register_write_latency.patch`, cut against the named commit plus R0530, R0531, R0549, R0551, R0556 and R0557 (so its line numbers are exact for the sequential application), tag **`frozen-reference-r0563`**, listed in `reference/README.md` and `MANIFEST.sha256`. Files: `src/machine/am_chipset.c`, `src/machine/am_bus.c`, `src/machine/am_machine.c`, `include/aminds/am_chipset.h`, `include/aminds/am_bus.h` (and, for the H-7 comment sweep, `am_machine.h`).
- **The new machine** gets the same rule in the same functions, written by the release's own change, with the Oracle at epsilon = 0 as the check (A2.9).
  > **[Amendment A3 to ADR-0023 (R0563, Gate 1 revision 3), RATIFIED by Francesco 2026-11-21 ("ratifico, tutte a (Recommended)").]** *The same rule; from A3 on, not the same representation. The trees differ exactly in D-A3.1 to D-A3.6, and the difference is held by a structural check (spec_delta 3.4) and the per-step trace.*
  > **[Annotated by D-A3.8 (A3.3), the addendum to ADR-0023 Amendment A3 (R0563), RATIFIED by Francesco 2026-11-21 ("a: ratifico (Recommended)"); 2026-11-21.]** *And in D-A3.8 (A3.3): in the new machine `derive_ipl` keeps main's pre-A2 text instead of A2's one-line wrapper over `ipl_level_of`, so the trees also differ there; `check_ipl_text.sh` (its item 7) holds the two texts of the derivation equal, statement for statement, and the Reference keeps the wrapper (D-A3.7).*
- **Nothing line-granular reads the IPL** (G0 t3 §5, grep: `am_chipset_ipl` has one caller in each tree): the poll, the bus, the chipset's tick and the Copper are bus-process members, so the scanline structure is untouched (A2.10).

---

### A2.6 — What it amends: exact quotes and the annotation each receives

Quotations are of the files at `49f5175b`, line breaks joined to spaces. Each place is annotated in the project's form and not rewritten (A1's practice: "annotated in place, never rewritten"). In ADR-0023 the form is `> **[Amendment A2 to ADR-0023 (R0563), RATIFIED by Francesco 2026-11-18.]** ...`; in the other ADRs and the state files, `AMENDED IN PLACE by ADR-0023 Amendment A2 (R0563)` as ADR-0015 `:256` does. **The ADR-0023 A1 text, D1-D7 and CC-7..CC-9 are not otherwise changed.**

**1. The register row H-7 — replaced by two rows** (`CORRECTNESS_CAMPAIGN_STATE.md:350`, the live row; `MACHINE_TIMING_MILESTONE_STATE.md:1606` and the registration line `:1461`). Quoted (:350): "| **H-7** | IPL is sampled at the start of the step, the same CCK as the previous boundary | Figure 5-11 does not fix the point relative to the instruction's last bus cycle | bus-trace evidence; Figure 5-11 re-read at the CIA/interrupt work |".
- Annotation: *AMENDED by ADR-0023 A2 (R0563): the reason is inaccurate (Figure 5-11, UM p.5-10, places the sample at the end of S4 of the last bus cycle; G0 t1 §2). H-7 now covers chipset-event level changes only ("sampled at the boundary CCK", kept, reason rewritten in A2.3 D-A2.3, trigger: bus-trace evidence). Register-write changes are CC-41 / R-IPL-LAT.*
- **Closed history, annotate and do not rewrite:** `CUSTOM_CHIPSET_MILESTONE_STATE.md:580` and `HISTORICAL_BOOT_MILESTONE_STATE.md:193` ("open; consequential since R0407; the boundary-poll convention stands; **R0408 disposed of it explicitly** (ADR-0024 D7) ..."): the same one-line annotation.
- **Finding (G0 t3 Task 4), for the session to resolve at the freeze:** H-7 appears in NO active register (not SIMD Paths, not the Reference's residual register `PLATFORM_INPUT_MILESTONE_STATE.md`); its last carrier is `HISTORICAL_BOOT_MILESTONE_STATE.md:193`. The amended rows are placed in the Reference's residual register (A2.7); whether a closure audit dropped H-7 or re-homed it under another id is to be checked then.

**2. ADR-0013 Decision 2** (`docs/adr/0013-cck-master-clock-and-machine-step.md:219-222`). Quoted: "... when an exception is recognised at the boundary at which the step begins — pending interrupts are sampled at the start of a step (Section 6.3.2, "between instruction executions"), never left recognised-but-unprocessed between steps, and a stopped CPU leaves the stopped state through exactly this clause;".
- Annotation: *AMENDED IN PLACE by ADR-0023 Amendment A2 (R0563): the poll still starts the step and still runs once per boundary, so "sampled at the start of a step" stands as the place of the poll. What it samples changes: the level read is the one the 68000 sees at the request CCK of its last bus cycle (CC-41), not the level at the boundary CCK, for changes a register write caused.* D3's accuracy list (`:263`, "(H-2, H-3, H-6, H-7)") and its ADR-0024 A1 annotation (`:274`, "**H-7** (the poll boundary it starts at)") and Future implications (`:369-370` "sample point per H-7", `:377-379` "**H-6 and H-7** ... the IPL sample point — Figure 5-11") each receive: *H-7 is restated by ADR-0023 A2 (R0563): register-write changes are sampled per CC-41; chipset-event changes per H-7. Both stay event-accurate.*

**3. ADR-0015 Decision 10** (`docs/adr/0015-timed-bus-path.md:403-412`). Quoted: "10. **Clause (ii), the boundary poll, and STOP — decided here, implemented by R0353** (Decision 11): at each step's start the machine reads the interrupt level the chipset presents (`am_chipset_ipl`, a placeholder returning 0 until Paula) at the boundary CCK (H-7's convention, unchanged), keeps the previously presented level on the bus for level-7 edge detection ...".
- Annotation (banner form of `:256-262`): *AMENDED IN PLACE by ADR-0023 Amendment A2 (R0563, RATIFIED 2026-11-18): "at the boundary CCK (H-7's convention, unchanged)" is replaced: the poll reads the level at the sample CCK of CC-41 (the request CCK of the CPU's last bus cycle, or the poll's own CCK if the CPU did no bus cycle since the last poll) for register-write changes, and at the boundary CCK for chipset-event changes. The bus gains two fields (`am_bus_t::cpu_req_cck`, `cpu_req_end`): the first is the last bus cycle's request CCK, written at step (3) of `am_bus_cpu_cycle` after `settle_debt`; the second is the CCK at which the step ended, written by `am_machine_step` after `am_bus_instruction_boundary`; the poll uses the request only if the clock still reads the second, tells the chipset its own CCK (`am_chipset_ipl_polled`), and `am_bus_reset` zeroes both. The level-7 edge history, `external_ipl`'s composition and "exactly once per boundary" are unchanged.* The list lines `:501` ("(H-2, H-3, H-6, H-7)") and `:506` ("H-7 remaining from this list") receive the same restating note as ADR-0013 `:263`.

**4. ADR-0023 F-10, "H-7, recorded"** (`docs/adr/0023-interrupt-backbone.md:330-335`). Quoted: "**H-7, recorded** (F-10): the IPL sample point becomes consequential for the first time (Paula now drives the level); the R0353 boundary-poll convention stands unchanged, and the Figure 5-11 re-read is deferred to the E-sync/bus-timing release — the model currently has no intra-instruction sampling granularity that could distinguish the readings, so re-reading now could not change any observable."
- Annotation: `> **[Amendment A2 to ADR-0023 (R0563), RATIFIED by Francesco 2026-11-18.]** Superseded: the figure was re-read (UM p.5-10: the sample is at the end of S4 of the last bus cycle), the granularity exists (every CPU bus cycle has a request CCK), and *Eon* is an observable that distinguishes the readings. The poll's convention now differs by cause: register-write changes CC-41, chipset-event changes H-7.` Future implications `:414-415` ("The E-sync release changes CIA *access timing* only; the backbone is untouched; H-7's re-read lands there."): *the re-read landed at R0563 (A2).* **D4's composition at the read point (`:169-177`) stands**: the connector's `external_ipl` is composed after the hold and is not held; the amendment applies the hold to Paula's part only.

**5. ADR-0024 Decision 7, "H-7 disposition"** (`docs/adr/0024-e-synchronized-access.md:207-213`). Quoted: "7. **H-7 disposition** (Gate 2 F-10): recorded deferral, again with its reason — the IPL sample point needs intra-instruction sampling granularity to matter, and R0408 adds none (the ESYNC cost changes cycle DURATIONS; the poll still samples at the boundary). H-7's re-read moves to the bus-trace/Visual68000 track, where intra-instruction evidence first exists. The milestone row updates."
- Annotation: *Superseded by ADR-0023 Amendment A2 (R0563): the re-read was done on the UM's Figure 5-11 and a program (Eon); the bus-trace track still owns the discharge of CC-41's trigger and H-7's.* A1's annotation `:334` ("**H-7** (the poll boundary it starts at), which remain from ADR-0015's list") receives *the poll boundary applies to chipset-event changes; ADR-0023 A2.*

**6. ADR-0012, named for the record** (`docs/adr/0012-autovectored-interrupt-entry.md:437`, "The instruction-boundary poll. Whoever owns the execution loop must call this primitive exactly once per boundary ..."). **No annotation**: the poll still runs once per boundary and `am_cpu_request_autovector_interrupt` is unchanged; only the level the machine passes to it changes. (Named so a reader of ADR-0012 can see it was checked.)

**7. Comments and headers that state H-7**, both trees: `reference/src/machine/am_machine.c:254-258`, `reference/include/aminds/am_chipset.h:3267-3272`, `reference/include/aminds/am_machine.h:260`, `reference/include/aminds/am_bus.h:262`; `src/machine/am_machine.c:431-435`, `include/aminds/am_chipset.h:3261-3267`, `include/aminds/am_machine.h:317`, `include/aminds/am_bus.h:265`. The Reference's go through the correction patch only. **`am_chipset_ipl`'s header (N-6)** is reworded to "the level Paula DERIVES (eager); the poll reads `am_chipset_ipl_at`".

**8. Tests that name H-7:** `tests/machine/test_machine_boundary_poll.c:33` and `:1208` (the sentence "the boundary CCK it happens at is the one the step begins on (H-7's convention)": true of `am_chipset_ipl`, which is unchanged; the sentence gains "for chipset events"). The tests the prototype shows change are in A2.9 and spec §5.

**9. The Release Document's** "the AHRM (Figure 5-11 re-read ...)": read "the MC68000 User's Manual" (Gate 0's note).

---

### A2.7 — Register (owner and trigger on every row, F-18)

- **H-7** (restated): chipset-event level changes are sampled at the boundary CCK. Owner: the Reference's residual register (`PLATFORM_INPUT_MILESTONE_STATE.md`). Trigger: bus-trace evidence, or a title shown to depend on an event-raised level's sample.
- **CC-41 / R-IPL-LAT**: the register-write latency L = 3 CCK is a convention (A2.4). Owner: the same register. Trigger: a bus trace or a primary statement of Paula's write-to-IPL latency; a title shown to depend on L = 1, 2 or 4.
- **R-IPL-EVENTS**: two sample rules side by side (D-A2.3); the physically coherent shape is C2 (every change delayed), rejected on scope and golden cost, not on falsity (A2.8 B). Trigger: any title whose behaviour depends on an event-raised level's timing; or the same trigger as H-7.
- **R-IPL-REQPOINT**: the sample is the request CCK of the last bus cycle, ignoring wait states, and inheriting H-2's placement of the idle remainder (A2.4). Trigger: a bus trace, or H-2's own discharge (bus-trace evidence), or a title shown to depend on a contended last cycle or on a Copper write in a long instruction's tail.
- **R-IPL-OVERLAP**: D-A2.4's merge (including a Copper write between a CPU write and the poll, G2 C-1) and its same-bit residual. Trigger: a title with INTREQ/INTENA writes from the Copper and the CPU inside 3 CCK of each other, or one long write's two words, that depends on it.
- **R-IPL-STOP**: a stopped CPU's sample point is not sourced (D-A2.6). Trigger: UM/PRM text on it, or a bus trace.
- **Closed by this amendment:** H-7's inaccurate reason (recorded, the row restated); ADR-0023 F-10's deferral; ADR-0024 D7's deferral.

---

### A2.8 — Alternatives considered (and what each costs)

**A. H-7 kept; *Eon*'s cut recorded as a known consequence** (option b of Gate 0's proposed Q1; the letters of the questions as he received them are in the Release Document, and his Q1 (a) is C3). Rejected by his Q1 (a). Cost it carries: the wolf head and the lower flock stay missing; the model keeps a reading its own re-read of the figure shows the sources do not support as written. Reopen: never needed unless a hardware trace shows the 68000 does see an instruction's own self-raised interrupt, in which case CC-41 is withdrawn in one comparison (the patch is isolated).

**B. C2, every level change delayed 3 CCK** (option c of Gate 0's proposed Q1). The physically coherent shape (one pin set, one sample rule; both emulators are C2-shaped). Rejected by his Q1 (a) on scope (Smallest Correct Change, Manifest 6.5) and cost: it retimes VERTB, BLIT, the CIAs and every other event on no new evidence for any of them, and moves **2,862 / 5,139 / 6,047** F lines of *Workbench 1.3* / *Capricorn One* / *State of the Art* that were never inspected (G0 t3). **This is a scope argument, not evidence that C2 is wrong** (G0 §3). Recorded as R-IPL-EVENTS.

**C. The research candidate as it stands (one timestamp, one old-level slot, globals).** Rejected: a chipset event inside the 3-CCK window is masked, because the poll presents the PRE-write level and hides the event's raise (G0 t3 §1); and the state lives in globals, invisible to `machine_state_equal`, snapshots and reset. **The Gate 1 prototype implements D-A2.1 instead and reproduces the candidate's goldens exactly (A2.9), so on the acceptance set the two coincide; they differ where a chipset event meets a window.**

**D. Cancel the hold when a chipset event changes the level in the window** (a smaller state: one old level, one stamp). Rejected: it would show the write's effect EARLY whenever an event coincides, which breaks the convention exactly in the case the hold exists for, and it needs the same event-detection hook as the mask design. The reviewer (G2) found the masks sound; this alternative is not a live option any more and R2 is information (A2.12).

**E. A single new level per write, a small ring of the last N writes (exact for overlapping writes).** Rejected for now: at most two Copper writes are never inside one window (a MOVE writes at its second fetch, 4 CCK apart), but a CPU long write (INTENA at W, INTREQ at W+2) and a Copper write can make three writes inside 3 CCK; and no write in the acceptance set's runs or in *Eon*'s overlapped another's window (0 merges, D-A2.4). D-A2.4's merge, retired by the poll, is the smallest correct change and never shows a write early; the ring would only shorten the merge's delay. R-IPL-OVERLAP carries it; R3 asks.

**F. Another value of L.** L = 1 or 2 does not change *Eon* (G0 t3 §3, EW §5); L = 4 gives the same outcome as 3 for one-instruction cases and is a further unsourced step; L = 3 is the smallest value that realises the convention. Not chosen: L >= 5 (it would defer past the next boundary for short instructions).

**G. A boundary-referenced hold** (hide changes younger than N CCK at the BOUNDARY, as the research's "IPL change seen only if older than 4 / 8 CCK" knobs). Rejected: it makes the rule depend on the slot waits of the final prefetch (4-8 CCK under a five-plane display), a contention-dependent number no source gives (EW §5: 4 CCK still 139 late, 8 CCK on time). The request CCK is insensitive to waits.

**H. The stopped CPU keeps today's rule** (option b of Gate 0's proposed Q2). Rejected by his Q2 (a): a second latency rule for one CPU state, with no source, for a case no title exercises.

---

### A2.9 — Consequences

1. **The goldens (measured by the Gate 1 prototype of the DESIGNED rule on the Reference exporter, `evidence/prototype_goldens_run.txt`, `prototype_changed_f_lines.txt`, `prototype_end_totals.txt`).**
   - **68 + 1 + 1 differing F lines**: *Workbench 1.3* 68 of 6,000 (audio hashes only; frames equal; fields 453..3142, in pairs), *Capricorn One* 1 of 12,000 (field 219), *State of the Art* 1 of 12,800 (field 4008). **They are the research candidate's 70 lines, byte for byte** (`mine_new` equals the candidate's changed side of G0's `f_line_diffs.txt`, checked by `sort`/`cmp`).
   - **The three END totals** change as G0 t3 recorded: *Workbench 1.3* `ab299a347df68471` -> `afad6b6db3edfa06`, *Capricorn One* `26f31b66fe4dd40a` -> `c2ef45e269d68d29`, *State of the Art* `a0440995fdf06bda` -> `6bbc51705a9f06ba`; the S (stage) lines are unchanged (measured on the prototype: all three titles' S lines equal `golden/`'s; G0 t2 says the same of the candidate).
   - **All 70 are neutral** (G0 t2, section 2: *Capricorn One* field 219 one field's 30-CCK white/black split on screen, a drift from Exec's Enable taking the blitter interrupt one instruction later; *State of the Art* field 4008 two CCK off screen; *Workbench 1.3* silent-audio sample splits). One of Capricorn's differences is visible on the board for one field. **Gate 3 re-derives the list from the correction patch itself; if it differs from the 70, the release stops and each new difference is explained before anything is committed.**
2. ***Eon*.** On the prototype Reference (script op3 at `$C05FD4`, `evidence/prototype_eon_script_timeline_designed.txt` against `..._base.txt`): the wolf part switches at field **4913 with late 0** (base: 5052, late 139); the planet switch at 5656 stays on time; *1686* late 9 (base 31). The scratch candidate gave the same numbers (EW §5). **The wolf head's pictures are not re-measured by Gate 1** (the frames were taken by the research on the candidate); Gate 3 re-takes them on the correction and on the new machine.
3. **Tests that change under the rule (measured on the design ported to the new machine, `evidence/prototype_machine_tests.txt`; 34 of the 78 candidate tests built and ran in the ad-hoc build, the rest need libraries it lacks):**
   - **`tests/machine/test_machine_interrupts.c` fails (9 checks)**, at `:635` (the soft-interrupt chain) and in the NMI-by-composition chain `:927`: it writes INTENA/INTREQ through the harness (at the CCK where the preamble's last step ended) and asserts that the very next poll takes the interrupt. Under CC-41 the next poll still sees the pre-write level (the write is at the end of the step), and the interrupt is taken one boundary later. It is amended where the assertion lives (one executed NOP between the write and the expected entry), the one thing that belongs to an older release's file (`CLAUDE.md`).
   - **`tests/machine/test_copper.c` (`:1571`, the Copper's COPER chain) and `tests/machine/test_agnus_skeleton.c` (`:910`, the VERTB chain) passed after the step-end stamp**: both advance the clock by thousands of CCK between the register write and the step, so the request CCK they would otherwise read is stale (without the stamp they failed 2 and 3 checks; `test_agnus_skeleton`'s chain is the D-A2.5 enable case in the stale form). This is why the stamp is part of D-A2.2 and not an extra.
   - **Unchanged (pass on the prototype):** `test_machine_boundary_poll.c` (the two H-7 sentences are about `am_chipset_ipl`, unchanged), `test_audio_dma.c`, `test_sprite_dma.c`, `test_timing_master_clock.c`, `test_blitter.c`, and R0530's `test_irq_level.c`, `test_irq_chain.c`, `test_irq_copper.c` (run on the first prototype, before the stamp, built against the new machine; zero FAIL lines; not re-run after). **Not measured at Gate 1:** R0559's `test_audio_lazy_diff.c` (a differential against the Reference; it needs both trees corrected and its script's arguments) and every test that did not build. Gate 3 runs the whole `ctest`.
4. **The fall, and the Disable race.** A write that clears or disables (INTENA `$4000`, an INTREQ clear) is held too: the higher level is presented until t_w + L. An interrupt that was already pending can therefore be taken at the boundary of the instruction that disables it. On the acceptance set it happened ONCE (*Workbench 1.3* field 826, a level-3 entry right after Exec's Disable; interrupt entries 9,896 against 9,898: G0 t3 §2). **This is the physically expected race and the model has no source for its width; it is recorded as the cost of Q1 (a) holding falls, not as a defect.** [inferred: no primary statement; the emulators agree in outcome.]
5. **Cost statement, symmetrical (Manifest 24.3).** (i) Titles that raise their own interrupt and test something before taking it (*Eon*) now work; (ii) titles that disable and expect no further interrupt from that instruction on may now see one (item 4); (iii) one more state and one more load per poll and per tick, no per-CCK work beyond one 64-bit store (A2.9 item 7); (iv) the model keeps two sample rules (R-IPL-EVENTS).
   > **[Amendment A3 to ADR-0023 (R0563, Gate 1 revision 3), RATIFIED by Francesco 2026-11-21 ("ratifico, tutte a (Recommended)").]** *Measured after the fact as 15 instructions, 3 of them stores, per step, plus a store per CCK (`analysis.md` section 1). A3's table (A3.5) replaces these sentences for the new machine.*
6. **The board.** The rule runs in the bus process and the barrier hash covers the new fields (spec §3), so host and board remain comparable; the board's three-title Oracle and *Eon* with the swap gesture are Francesco's sitting (spec §9). Nothing here claims a board result.
7. **Performance (§7.3, third).** The poll's fast path is two loads and a compare (`(req_mask | ena_mask) != 0 && s < until`); the slow path (a window is open) is one 14-iteration derivation, and it ran once per level-bit-changing write (117,981 / 38,281 / 36,290 times in the three runs, `prototype_counters.txt`; the total number of polls was not counted). The tick stores one `uint64_t`. Not measured at Gate 1; Gate 3 reads the host's speed and the board's `throttled` against the R0559 baseline. [unknown]
   > **[Amendment A3 to ADR-0023 (R0563, Gate 1 revision 3), RATIFIED by Francesco 2026-11-21 ("ratifico, tutte a (Recommended)").]** *Measured after the fact as 15 instructions, 3 of them stores, per step, plus a store per CCK (`analysis.md` section 1). A3's table (A3.5) replaces these sentences for the new machine.*
8. **Revision 2 prototype re-run (C-1's fix, scratch, the Reference exporter and the new-machine copy; `evidence/rev2_*`).** The F lines: **68 + 1 + 1, identical to revision 1's and the candidate's** (`rev2_goldens_run.txt`, `rev2_end_totals.txt`: all three END totals and S lines as before). *Eon*: **4913, late 0** (`rev2_eon_script_timeline.txt`; 1664 late 9, 5656 late 0 as before). New-machine copy: the same single changed test, `test_machine_interrupts.c`; `test_copper.c`, `test_agnus_skeleton.c`, R0530's three pass (`rev2_machine_tests.txt`). **T13 unit form: the designed rule reads 0 at t1 + 2 where revision 1's clock-based retire (M13) reads 1** (`rev2_scenario_output.txt`). Counters: 0 windows replaced while unpolled, 0 merges, on the three titles and on *Eon* (D-A2.4).
9. **Sizes (G2 C-4; compiler, aarch64 host; `evidence/rev2_sizes.txt`).** With the fields in N-1's order, `sizeof(am_machine_t)`: **OFF 1,486,048 -> 1,486,096 (+48)**; **CORES 5,060,736 -> 5,060,736 (unchanged: the new bytes fall in alignment padding, as R0559's did)**; `am_chipset_t` 568 -> 600; `am_bus_t` 200 -> 216 (OFF), 528 -> 544 (CORES). So the OFF pins move and the CORES pins are re-checked, not assumed (spec §3.3).

---

### A2.10 — Scanline determinism (§4.4, §17.3) and the §2.3.1 reading

- **The rule reads and writes only the bus process's own state at the colour clock it runs**: the chipset tick, the Copper, the CPU's bus cycle and the poll are bus-process members ("Every interrupt source ... is a member of the bus process and raises at its exact colour clock", `Aminds_Development_Manifest_v2.2.md:1980`). It adds no cross-process dependency and no barrier input; Denise, Paula's output and presentation never read the IPL (grep, G0 t3 §5). The new fields enter the complete barrier hash by content (spec §3), as machine state, not as an exclusion; because `cpu_req_cck` and `cpu_req_end` change on every instruction, **every barrier stream changes** (G2 C-5; spec §3.1), not only runs that open a window. Nothing may advance `timing.cck` between a step's end stamp and the next poll (N-4): the post-step work of `am_machine_step` must not, and `am_bus_elapse` outside the stopped branch is used only by the HAL's bench loops (`src/hal/rpi4/main.c:3559`, `:3749`); the spec adds a structural check and a step-driver test.
  > **[Amendment A3 to ADR-0023 (R0563, Gate 1 revision 3), RATIFIED by Francesco 2026-11-21 ("ratifico, tutte a (Recommended)").]** *A3 removes two of the seven chipset fields from the hash and excludes the wiring pointer; every barrier stream changes once more (D-A3.6).*
- **§2.3.1 / §2.3.2** (the Frozen Reference): applied, not amended; the Reference is corrected by a Reference-correcting release as those sections and ADR-0023 A1 provide. R0563 is the seventh correction (R0530, R0531, R0549, R0551, R0556, R0557 before it).
- **The Perceptual Oracle (§17.8), epsilon = 0, is the check that the new machine equals the corrected Reference** (spec §6). Nothing in the rule's design depends on which tree is measured: both carry the same functions.
  > **[Amendment A3 to ADR-0023 (R0563, Gate 1 revision 3), RATIFIED by Francesco 2026-11-21 ("ratifico, tutte a (Recommended)").]** *The same rule; from A3 on, not the same representation. The trees differ exactly in D-A3.1 to D-A3.6, and the difference is held by a structural check (spec_delta 3.4) and the per-step trace.*
  > **[Annotated by D-A3.8 (A3.3), the addendum to ADR-0023 Amendment A3 (R0563), RATIFIED by Francesco 2026-11-21 ("a: ratifico (Recommended)"); 2026-11-21.]** *And in D-A3.8 (A3.3): in the new machine `derive_ipl` keeps main's pre-A2 text instead of A2's one-line wrapper over `ipl_level_of`, so the trees also differ there; `check_ipl_text.sh` (its item 7) holds the two texts of the derivation equal, statement for statement, and the Reference keeps the wrapper (D-A3.7).*

---

### A2.11 — Obligations on Gate 3 (the list; the spec is the detail)

1. The correction patch, its manifest, README entry and tag (spec §7); the new machine's equal change; the comment sweep (A2.6 item 7).
2. The new tests in `releases/R0563_Eon_Interrupt_Sampling/tests/host/`, each built twice (new machine and `aminds_reference`) as R0530's were (spec §5).
3. `test_machine_interrupts.c` amended where it lives; the rest of `ctest` read (A2.9 item 3), **including every `aminds_reference`-linked target** (`CMakeLists.txt:1917` to `:4053`; G2 N-8).
4. The goldens regenerate-and-compare: the 70 F lines and three END totals are the check; any other line stops the release (spec §6).
5. *Eon*'s host check from the research's measure (spec §8). 6. The register edits and the annotations of A2.6 at the ratification commit.
7. The board sitting is outlined (spec §9) and is Francesco's alone.

---

### A2.12 — Questions for the ratification (draft, English; the session puts them to him in Italian)

Revision 2 re-poses them (G2 C-12). **Information, not questions:** (i) the per-bit hold (events are not masked) is what his Q1 (a) decided, so the "cancel on event" fallback of Alternative D is withdrawn; (ii) `tests/machine/test_machine_interrupts.c` is amended where it lives, and any other older test Gate 3's `ctest` shows, by standing policy (`CLAUDE.md`: "amending an older release's assertions because a ratified rule changed is the one thing that still belongs where the assertion lives").

- **R1.** One amendment (ADR-0023 A2) with in-place annotations elsewhere (this text), or a letter in each of ADR-0013, ADR-0015, ADR-0023, ADR-0024? (a) one, as proposed; (b) a letter in each. *Recommendation: (a); the reviewer concurs.*
- **R3.** Overlapping writes (D-A2.4) and the C-1 fix: (a) merge into one window, retired only by a poll, as written (never shows a write early; delays the earlier write at most to the later write's t_w + 3); (b) a ring of the last writes (exact, more state: Alternative E); (c) revision 1's clock-based retire, disclosed as "a replaced window can show a write early" (rejected by the reviewer as contradicting D-A2.1). *Recommendation: (a).*
- **R4.** The Disable race (A2.9 item 4) accepted as the declared cost of holding falls? (a) yes; (b) hold rises only (a change to his Q1 (a)). *Recommendation: (a); the reviewer concurs.*
- **R6.** CC-41 and the rows of A2.7, and H-7 re-homed in the Reference's residual register? (a) yes. *Recommendation: (a).*
- **R7.** Gate 3's model: this is new architecture and new CPU-side timing state (G2: a second, cause-dependent sample rule; `cpu_req_*`; `ipl_*` window state; a new public function in both trees), so (a) Opus, as R0556's "R5 a: Gate 3 on Opus", or (b) Sonnet. *Recommendation: (a) Opus.*

### Decisions of Francesco (ratification, 2026-11-18)

Ratified with the words **"ratifico, tutte a (Recommended)"**, read against A2.12 (R2 and R5 are information, not questions):

1. **R1 (a):** one amendment, ADR-0023 A2, with in-place annotations in ADR-0013 D2/D3, ADR-0015 D10, ADR-0023 F-10, ADR-0024 D7 and the register rows (A2.6).
2. **R3 (a):** overlapping writes merge into one window, retired only by a poll (D-A2.4, G2 C-1's fix): a write is never shown early; the earlier write is delayed at most to the later write's t_w + 3.
3. **R4 (a):** the Disable race (A2.9 item 4) is accepted as the declared cost of holding falls.
4. **R6 (a):** CC-41 and the rows of A2.7, with H-7 restated, are placed in the Reference's residual register (`PLATFORM_INPUT_MILESTONE_STATE.md`).
5. **R7 (a):** Gate 3 on Opus (the release's rule 14 deviation; precedent R0556's "R5 a").

---

## Amendment A3 (R0563) — the register-write window costs nothing while it is closed: CC-41's representation in the new machine re-decided, its convention not

*Reproduced from Gate 1 revision 4, `releases/R0563_Eon_Interrupt_Sampling/docs/gate1_rev3/amendment_draft.md` (commit `56399149`, its status line `544ad60f`), with its headings demoted one level and nothing else changed; his answers are under "Decisions of Francesco" at the end. Paths in this text are as in the draft: `analysis.md`, `spec_delta.md`, `domande.md` and `gate2_response_a3_1.md` are in `releases/R0563_Eon_Interrupt_Sampling/docs/gate1_rev3/`; `evidence/` names `/home/francesco/aminds-build/t10-stack-invest/evidence/` (scratch, never committed). Written into this ADR at R0563 Gate 3 on A3 (branch `r0563-gate3-a3`).*

**Status: IMPLEMENTED and FROZEN 2026-11-21 (R0563)**, with its addendum D-A3.8, by his choice, as received, *"a: congela e unisci (Recommended)"* (`releases/R0563_Eon_Interrupt_Sampling/docs/gate5_freeze.md`); no text of A3 changes at the freeze. **RATIFIED by Francesco 2026-11-21** ("ratifico, tutte a (Recommended)", as received: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a). It was PROPOSED 2026-11-21 at Gate 1 revision 4, after the blind Gate 2 (PASS WITH CONDITIONS C-1..C-8, all applied; `docs/gate2_a3_blind_review_1.md`, `gate2_response_a3_1.md`). Gate 3 (on Opus, his R7 a) writes A3 into `docs/adr/0023-interrupt-backbone.md` and the annotations of A3.6, RATIFIED in place of PROPOSED.

**Revision history:**
- **Revision 3** (`a61d16bf`) was reviewed blind at Gate 2 attempt 1 on Opus 5.5: PASS WITH CONDITIONS C-1..C-8, notes N-1..N-9 (`docs/gate2_a3_blind_review_1.md`, commit `2b4a3a81`).
- **Revision 4** applies every condition. The map, condition by condition and note by note, is `gate2_response_a3_1.md`.

**Model in force:** Opus 5.5 (see `analysis.md`, header).

**Why.** Francesco's decision of 2026-11-21, as received: **"b: subito al Gate 1"**. The option it chose read: *a new design with no per-step and no per-colour-clock cost when no window is open; it changes fields that enter the hash, so it needs an amendment of ADR-0023 A2, a blind Gate 2 and his ratification.*

**Companion files** (all in `releases/R0563_Eon_Interrupt_Sampling/docs/gate1_rev3/`):
- `analysis.md`: where the cost lives today;
- `spec_delta.md`: the Gate 3 obligations and the prototype's measurements;
- `domande.md`: his questions, in Italian.

---

### 0. FORM: why "Amendment A3", and why the A2 text is annotated, not rewritten

**A2 is RATIFIED** (2026-11-18, "ratifico, tutte a (Recommended)"). In this repository a ratified decision is changed by a **new, numbered amendment** that annotates the earlier text in place:
- ADR-0036 Amendment A3 (R0549) marks D5's and C-BL1's ratified text "[Amendment A3 (R0549), RATIFIED ...: superseded in part ...]" (`docs/adr/0036-blitter.md:133`, `:488`, `:784-788`), and A4 (R0556) follows A3 the same way.
- ADR-0085 carries A1-A4 in sequence (`docs/adr/0085-denise-behind-by-the-queue.md:454`, `:471`, `:505`, `:515`).
- The other forms do not fit:
  - "A1.1"-style numbers are **sections** of one amendment (`docs/adr/0052-real-time-governor.md:379`; `docs/adr/0037-denise-playfield.md:1142`);
  - an **Erratum** is "words only, not a re-ratification" (`0037:1195`).
  - A2's own "revision 1, revision 2" were drafts **before** ratification, and its revision history is closed by the ratification line.

So this is **Amendment A3**. It is written for `docs/adr/0023-interrupt-backbone.md`, after A2. **A2's text is not rewritten:** each sentence that states the representation receives an annotation (A3.6). If Francesco prefers the label "A2 revision 3", nothing but the heading changes.

---

### A3.1: What does NOT change (A2's convention, ratified, restated so that it is not reopened)

1. **CC-41 and L = 3 CCK** (A2.4). A level change caused by a register write is hidden from every sample earlier than t_w + 3, per changed bit, for rises and falls alike (D-A2.1).
2. **The three register writes** (A2.3 "Terms"): CPU or Copper INTREQ and INTENA writes, and the direct-mode AUDxDAT entry. The three note sites stay in place, after R0530's PORTS/EXTER re-assert (`src/machine/am_chipset.c:2064`, `:2674`, `:2676`). Chipset events keep H-7's boundary timing (D-A2.3).
3. **The sample point** (D-A2.2): the request CCK of the CPU's last bus cycle if the clock still reads the last executed step's end stamp, and the poll's own CCK otherwise. `cpu_req_cck` and `cpu_req_end` are kept exactly, where A2 writes them (`src/machine/am_bus.c:601`; `src/machine/am_machine.c:579`, `:804`).
4. **The merge, and the retire by a poll only** (D-A2.4; G2 C-1). The read comes before the retire (M14). A window is never dropped by the clock.
5. **D-A2.5** (an enable held, not the event), **D-A2.6** (STOP included), **D-A2.7** (reset clears the window).
6. **The Frozen Reference and its correction.** These are unchanged byte for byte:
   - `reference/corrections/R0563_register_write_latency.patch`, sha256 `6411b260a8b6c8cb825f1acb2d286aafc1be359076085d6aad5eca7ed77bbbf8`;
   - the tag `frozen-reference-r0563` (local, on `fd7ba175`);
   - `MANIFEST.sha256` and the README row;
   - T-REFGUARD and the R0531/R0549/R0551/R0556/R0557 guards' counts.

   Section A3.3 D-A3.7 gives the reason.
7. **What the guest sees.** These are unchanged:
   - the goldens (`golden/*/manifest.txt`, including their `machine fd7ba175` line);
   - the 70 changed F lines;
   - END `afad6b6db3edfa06` (Workbench 1.3), `c2ef45e269d68d29` (Capricorn One), `6bbc51705a9f06ba` (State of the Art);
   - *Spooky Town*'s END `3b92cdefa8e8d178`;
   - *Eon*'s wolf part at field 4913, late 0.

   The scratch prototype measured all of them (`spec_delta.md` section 6).

---

### A3.2: The problem, stated exactly (from `analysis.md`)

A2's new machine pays for an open window **on every step and every colour clock**, open or not:
- the poll's fast path grows from 3 to 18 instructions on the board compiler's image, three of them stores (`/home/francesco/aminds-build/t10-stack-invest/evidence/stack_poll_disasm.txt` against `shipped_poll_disasm.txt`);
- `am_chipset_tick` stores `ipl_clock` on every colour clock (`src/machine/am_chipset.c:8091`).

**Where that lands.** While the 68000 is STOPPED, one step is one colour clock (`am_machine.c:584-606`), so both costs land on every CCK of exactly the fields where the shipped machine has no margin. On the board, rule L failed on *Spooky Town* at t = 10 (-46,940 us) and t = 120 (-8,872 us); the shipped machine reads -1,810 us and -2,204 us there (`evidence/board_inst_delta_vs_steps.txt`). On the host, A2 costs +4.53 % in the stopped-all-field fields against +0.21 % over the title (`evidence/host_field_time_ab.txt`).

**What the analysis found** (`analysis.md` section 3):
- `ipl_poll_cck` and the masks-zero test are redundant with `ipl_hold_until != 0` (invariant I1; measured: 0 violations);
- `ipl_clock` is a per-CCK copy of `timing.cck` kept only for the rare note.

---

### A3.3: The decision (the NEW MACHINE only)

**D-A3.1: One sentinel.** In the new machine **a window is open if and only if `ipl_hold_until != 0`**. Nothing else is consulted to decide the no-window case.

**D-A3.2: `ipl_poll_cck` is removed from the new machine.**
- Its one reader was the merge test `ipl_hold_until <= ipl_poll_cck` (`am_chipset.c:278`). The test becomes `ipl_hold_until == 0`, which is equivalent under **I1**: `ipl_hold_until == 0 || ipl_hold_until > ipl_poll_cck`. I1 holds by `am_chipset.c:1103-1105`, by N-3 and by D-A2.7 (`analysis.md` section 3 item 1).
- `am_chipset_ipl_polled` keeps its retire (`:1103-1110`) and loses only its store (`:1102`).

**D-A3.3: `ipl_clock` is removed. The note reads the machine's clock where the write happens.**
- `am_chipset_t` gains a **wiring pointer**, `const struct am_timing *ipl_clock_src`, in `ipl_clock`'s place. It is set once by a new `am_chipset_attach_clock(chipset, timing)`, called at **the one wiring site**, `am_machine_init` (`am_machine.c:70-83`; ADR-0015 Decision 1), beside `am_memory_attach_timing` (`:114`). This is the pattern by which memory reaches Master Machine Time (`am_memory.c:968-977`, `memory->timing`).
- `am_chipset_init`'s memset leaves it NULL (`am_chipset.c:301`). `am_chipset_reset` does not touch it: wiring survives a reset, as `bus->timing` does (`am_bus.c:518`: "`timing` and `chipset` are deliberately NOT" reset).
- `ipl_note_write` computes `t_w` as `ipl_clock_src->cck`, where A2 read `ipl_clock`.
- **NULL (no clock attached)** exists only for a standalone chipset, which no poll reads (`am_chipset_ipl_at`'s one caller is the poll, A2.5's grep). In that state the note stamps 0.
  - **Inside a machine it is a wiring state with no hardware analogue**, exactly what `machine_wiring_is_sound` exists to exclude (ADR-0025 Consequences, `docs/adr/0025-agnus-skeleton.md:362-375`). **The predicate excludes it** [G2 C-2].
  - Every file defining `machine_wiring_is_sound` gains `m->chipset.ipl_clock_src == &m->timing`. This is pointer IDENTITY, not non-NULL, because ADR-0025's hazard is divergence (`:388-392`): here, the tick's `timing` argument against the attached clock. Today 13 files define it; Gate 3 derives the list by grep (spec 3.6).
- **The pointer's scope** [G2 C-1]. Its only reader is `ipl_note_write`. It gives the chipset no new route to `timing->standard`, the beam position or any other timing field:
  - `am_chipset_custom_write` still reads no timing;
  - ADR-0033's reasoning stays true, that START is consumed by the per-line stage and VPOSR is read through `am_chipset_beam_read`.

  `check_ipl_text.sh` holds it: `ipl_clock_src` appears only in its declaration, in `am_chipset_attach_clock`, in `ipl_note_write` and in `am_chipset_state_equal`'s offsetof (spec 3.4).
- **This is a change of component coupling, not only of representation** [G2 C-1]. ADR-0033 recorded "the chipset holds no pointer (the standing constraint)" (`docs/adr/0033-ports-potentiometers.md:77-78`, `:108-114`). R0518's `den_rec` (`include/aminds/am_chipset.h:2823`) already relaxed it without annotating ADR-0033. A3 makes the relaxation explicit and annotates ADR-0033 (A3.6 item 11).
  - Under §6.3 it is Francesco's to accept, and `domande.md` Q5 puts it to him.
  - The alternative that keeps the chipset pointer-free is A'' (A3.7 item 3).
- **Equal to A2 wherever a write can occur.** By N-3, A2's `ipl_clock == timing.cck` at every CPU transfer and every Copper MOVE (`enter_one_cck` ticks the clock, `am_bus.c:109`, then the chipset, `:130`). A2's single exception is the interval inside the RESET instruction between `am_chipset_reset`'s zeroing (`am_chipset.c:444`) and the next tick, in which no write can occur (D-A2.7; the comment at `am_chipset.c:441-443`). There A2 would have stamped 0 and A3 stamps the true CCK. A direct test call of `am_chipset_custom_write` straight after a bare `am_chipset_reset` is the only way to reach it, and the spec's T-EQUIV case 4 pins what A3 does there. After `am_machine_reset` both are 0 (`am_machine.c:214`, `:219`).
- **The per-CCK store at `am_chipset.c:8091` is deleted.**

**D-A3.4: The poll's fast path is the shipped poll, instruction for instruction.**
- **The new poll** (`am_machine.c:465-484` replaced) is:

  ```
  if (machine->chipset.ipl_hold_until == 0u) {
      level = machine->chipset.ipl;            /* no window: the eager level; nothing stored */
  } else {
      sample = (cpu_req_end == timing.cck) ? cpu_req_cck : timing.cck;   /* D-A2.2, unchanged */
      am_chipset_ipl_at(chipset, sample, &level);     /* unchanged text, status checked */
      am_chipset_ipl_polled(chipset, timing.cck);     /* after the read (M14), status checked */
  }
  ```

  The sample is computed **inside** the open branch only.
- **The `initialized` test goes.** The shipped poll's `chipset->initialized` test (`am_chipset_ipl`, `am_chipset.c:1061`) is not in the fast path. It cannot fail there:
  - `machine_step` returns at `am_machine.c:409` unless `machine->initialized`;
  - `am_machine_init` sets that only after `am_chipset_init` succeeded (`:66`, `:174`);
  - **in `src/`**, the chipset's only writer of `initialized` is `am_chipset_init` (`am_chipset.c:301` memset, `:418` set to 1). A test, `tests/machine/test_iack_esync.c:728`, clears it as fault injection, but after the poll and with the machine reseeded afterwards (`:739-761`, `:888`), so Q1 (a) does not affect it [G2 N-1];
  - `am_machine_shutdown` clears the machine's flag and not the chipset's (`am_machine.c:832`).
- **The branch replaces that test.** The fast path is therefore one load, one branch and the `ipl` load: **the shipped poll's three instructions, with the test replaced** (Q1 a). Keeping the test costs +2 instructions per step (Q1 b).
- **The slow path is A2's code.** It is taken only at the polls that find a window open. A window lives from its write to the first poll at or after t_w + 3, so that is a few polls per level-bit-changing write. Gate 3 counted 117,981 such writes on *Workbench 1.3* in 6,000 fields, and 46,652 polls where the hold changed the level (record section 11).

**D-A3.5: The sample-point stamps are kept as A2 wrote them (a disclosed residual).**
- `cpu_req_cck` costs one store per CPU bus cycle; `cpu_req_end` costs one store per executed step. Neither is written while the CPU is stopped (`analysis.md` section 2).
- Neither can be derived after the fact (`analysis.md` section 3 item 4). Removing them would re-decide D-A2.2's sample point, which is ratified and is NOT reopened (Q3).
- On the board compiler's image `am_bus_cpu_cycle` is 208 instructions with and without the request stamp (`evidence/attrib_hot_symbols.txt`).

**D-A3.6: The hash, the exclusions and state equality** (the new machine; ADR-0069 D2).
- `line_barrier` group 3 (`am_machine.c:1307`) **drops `LH(cs->ipl_clock)` and `LH(cs->ipl_poll_cck)`**. It keeps `LH(cs->ipl_hold_until)` and the four masks/olds (`:1308`). Group 1 (`:1296`) is unchanged.
- The HASH-EXCLUSIONS table (`:1146-1230`) gains one line: `am_chipset_t.ipl_clock_src - host pointer (wiring)`, the form of `am_bus_t.timing` (`:1152`).
- `am_chipset_state_equal` (`:1625-1645`) skips the pointer's bytes as it skips `den_rec`'s: its third range is split around `ipl_clock_src`. A host pointer differs between two machines in the same state (the test harnesses compare `g_m` with `g_b`).
- **Consequence:** group 3 changes at every barrier, so **every barrier-hash pin moves again** (the list is in `spec_delta.md` section 4). That is the price the option disclosed ("changes fields that enter the hash").

  The pins cannot be kept by hashing stand-ins. `ipl_clock` equals `timing.cck` at a barrier, but `ipl_poll_cck` is the last poll's CCK, which no remaining field holds, and hashing a reconstructed value would be magic (§7.2).

**D-A3.7: The Frozen Reference keeps A2's representation.** The Reference is the readable statement of CC-41 and is corrected only by base plus patch when its BEHAVIOUR is wrong (ADR-0023 A1; `reference/README.md`, "The procedure"). This amendment changes no behaviour. So:
- the Reference keeps `ipl_clock`, `ipl_poll_cck` and A2's poll (`reference/src/machine/am_chipset.c:250`, `:263`, `:1139`, `:10416`; `reference/src/machine/am_machine.c:300`, `:304`);
- the seventh patch, its tag and its guards stand.

**Precedent:** R0559's lazy audio countdown changed the new machine's representation only (ADR-0041 A1; `git log -- reference/` has no R0559 commit) and was proved against the unchanged Reference by the Oracle and by a differential test. Its "Oracolo no" meant no Oracle row on the board, not no host Oracle (`releases/R0559_Lazy_Audio/docs/domande_ratifica.md:28-36`, `:58`) [G2 N-8].

**Consistency with the Oracle at ε = 0** [G2 N-8]:
- the Reference has no barrier hash;
- the cores Oracle's barrier prefix compares serial with cores, both the new machine;
- the cross-tree checks are output-level, plus the per-step trace, which prints only what both trees carry.

**The cost of this choice** is that the two trees no longer carry "the same functions" (A2.5, A2.10). R0563's structural check `check_ipl_text.sh` changes from "equal bodies" to "equal bodies except the declared lines" (`spec_delta.md` 3.4). Q2 offers the other choice (b): the same representation in both trees by a re-cut patch.
> **[Annotated by D-A3.8 (A3.3), the addendum to ADR-0023 Amendment A3 (R0563), RATIFIED by Francesco 2026-11-21 ("a: ratifico (Recommended)"); 2026-11-21.]** *D-A3.8 adds a fourth declared exception to `check_ipl_text.sh`: `derive_ipl` (the new machine's is `ipl_level_of`'s body with five whole-statement substitutions S1-S5, each exactly once; the Reference's is A2's wrapper exactly).*

---

### A3.4: Equivalence (why the guest cannot tell)

Let A be A2's new-machine state and R this amendment's. Define the abstraction **alpha(A) = A minus {`ipl_clock`, `ipl_poll_cck`}, plus `ipl_clock_src = &timing`**. Claim: at every step boundary, `R == alpha(A)`, and every read the guest's future depends on returns the same value. By induction over the operations that touch the window:

1. **The poll, no window open** (`ipl_hold_until == 0`).
   - A: `am_chipset_ipl_at` returns `ipl` (masks zero, `am_chipset.c:1080`, `:1089`), then stores `poll_cck` and rewrites five zeros.
   - R: returns `ipl` and stores nothing.

   Equal level, and `alpha` equal.
2. **The poll, a window open.** The same code, minus the `poll_cck` store. Equal.
3. **A note.**
   - A's test `hold <= poll_cck` equals R's `hold == 0` (I1).
   - A's `t_w = ipl_clock` equals R's `ipl_clock_src->cck` (N-3, D-A3.3).

   The same merge arithmetic follows (`am_chipset.c:285-291`).
4. **Reset.** Both zero `hold` and the masks. R's pointer is wiring (D-A3.3).
5. **The tick.** It touches no window field in R. In A it writes `ipl_clock`, which is removed by `alpha`.

**The one difference, outside every guest path.** A direct `am_chipset_custom_write` straight after a bare `am_chipset_reset`, before any tick, stamps the window at `timing.cck` in A3 and at 0 in A2 (D-A3.3). The guest cannot reach that state:
- `am_machine_reset` rewinds the clock to 0 as well (`am_machine.c:214`, `:219`);
- the RESET instruction ticks before any write can follow (D-A2.7).

Gate 3 pins A3's value there (T-EQUIV case 4).

**The precondition, and the second class [G2 C-3].** The induction assumes that **the `timing` passed to `am_chipset_tick` is the attached clock**. In `src/` it is:
- the tick's only call site is `am_bus.c:130`, with `bus->timing`;
- `bus->timing` is wired to `&machine->timing` at `am_machine.c:83`;
- `timing.cck` has one incrementer, `am_timing_tick`, called only from `enter_one_cck`.

**Test harnesses that tick a machine's chipset with a private clock** differ. A2 stamps the tick's clock; A3 stamps the attached machine clock, which does not move in them:
- `releases/R0559_Lazy_Audio/tests/host/test_audio_lazy_diff.c:294-295` ticks `g_m.chipset` with `g_clk`;
- `releases/R0559_Lazy_Audio/tests/host/test_audio_lazy_equal.c:60` ticks with a caller's `t`;
- `tests/machine/test_audio_dma.c:1995` ticks a bench chipset with `&clock`; that bench is standalone, NULL, so it stamps 0.

**They cannot observe the difference.** None of them polls, so no sample ever reads the window. `test_audio_lazy_diff.c:185` hashes only the eager `c->ipl`, which A3 does not change. Gate 3 re-greps for `am_chipset_tick(` with a clock other than `bus->timing` and lists any other harness with the same reason.

**The claim above is therefore "at every step boundary the guest can reach, given the precondition".**

**I1 and N-3 are A2's own invariants.** N-3 is asserted by T14 (Gate 3 record section 10, M15). **Measured on the prototype** (`spec_delta.md` section 6):
- I1 and the mask equivalence: 0 violations in the Reference build;
- the per-step traces of the two trees: byte-identical over 543,191 steps;
- the F lines and END: equal on five titles.

**Measured at every barrier** [G2 C-7]. The reviewer built **alpha(A2)**: A2's own Gate 3 tree with only barrier group 3's `LH(cs->ipl_clock)` and `LH(cs->ipl_poll_cck)` removed. Its complete AMBAR2 barrier stream is **byte-identical** to the A3 prototype's on:
- R0522's T7(b) (`227aa4b7…`);
- *Spooky Town* 18,500 fields (`f420020d…`);
- *Eon* 5,700 fields (`cefbcb1d…`);
- *Workbench 1.3* 6,000 fields (`9d98b8a4…`);
- *Capricorn One* 12,000 fields (`30c8ad5e…`);
- *State of the Art* 12,800 fields (`fa49574a…`).

F lines and END are equal on all of them (`/home/francesco/aminds-build/r0563-g2a3-review/out/alpha_titles.txt`). This is the induction's claim, `R == alpha(A)`, checked directly at every barrier of every title. Gate 3 repeats it on the real implementation (spec 4.1).

---

### A3.5: The cost bound (from the code shape, for the board compiler: GCC 15.2, `-O3`, LTO)

| path | shipped | A2 (Gate 3) | **A3** |
|---|---|---|---|
| a STOPPED step (= one CCK): the poll | 3 | 18 (3 stores) | **3** (Q1 a) or 5 (Q1 b) |
| every CCK: `am_chipset_tick`'s head | 0 | +1 store | **0** |
| an executed step: the poll | 3 | 18 | **3** (Q1 a) |
| an executed step: the end stamp | 0 | +1 store | +1 store (D-A3.5) |
| a CPU bus cycle: the request stamp | 0 | +1 store (static size unchanged) | +1 store (D-A3.5) |
| a register write that changes a level bit | 0 | the note (~20) | the note, plus one pointer load |
| a poll with a window open | n/a | ~50 (`ipl_level_of` inlined) | the same |

**So on a stopped step A3 adds nothing, and nothing per CCK.** The stopped-CPU fields also contain executed steps (at t = 10, 1.76 M of 10.67 M steps), which carry D-A3.5's two stamps: an estimated 0.5-0.8 instructions per step on average (spec 5.3) [G2 C-8 item 1]. On stopped steps A3's only extra executions are the slow path at polls that find a window open, which only a Copper write can open while the CPU is stopped (D-A2.6).
- **On *Spooky Town*, the rule-L title** [G2 C-4]: the reviewer's instrumented prototype counted, over 6,100 fields, 46,554 slow-path polls (equal to the level-changing notes), **0 of them while stopped**, and 0 Copper notes. The t = 10 window (fields 251-500) had 1,284 slow-path polls (5.1 per field) and the t = 120 window (5751-6000) had 1,305 (5.2 per field), all on executed steps (`/home/francesco/aminds-build/r0563-g2a3-review/out/count.spooky.txt`).
- Gate 3 records the same count on the real implementation over *Spooky Town*'s full 18,500 fields and *Eon*'s 5,700, per spec 5.2's phases (spec 5.4).

**R0559's lesson** (a GCC loop split, `-fsplit-loops`, doubled `aud_arc` under a new conditional; `docs/research/t10_spooky_b/findings.md` item 4 on `research-t10b`). The new branch is not in a loop with a split candidate: the poll runs once per `machine_step`, which LTO inlines into `guest_run_kickstart`. Gate 3 still reads the board image:
- the poll region's instruction count;
- the absence of a window-field store in `enter_one_cck`;
- R0559's `r0559_audio_loop_split` check.

The static count is the acceptance criterion; the board's PMU and rule L are the reading (`spec_delta.md` 5).
> **[Annotated by D-A3.8 (A3.3), the addendum to ADR-0023 Amendment A3 (R0563), RATIFIED by Francesco 2026-11-21 ("a: ratifico (Recommended)"); 2026-11-21.]** *The static count passed on every A3 image (C-6: 2,796 instructions in `enter_one_cck.part.0`, as the base) and rule L still failed on *Spooky Town* (R0563 boot 1): an equal count did not hold the layout. From D-A3.8 on, the criterion that stands for the board reading is the structural check `check_cck_structure.sh` (the masked instruction sequence and every internal branch target of `enter_one_cck.part.0` and of the SC2 functions, against a pinned base whose image is R0564's sat F image). By his answer "b: avviso + riga Spooky (Recommended)" it is REPORT-ONLY in verify: a DIFFERS does not fail verify and obliges the release to a *Spooky Town* rule-L row in its sitting plan. The count is kept, as context.*

---

### A3.6: What it amends: exact quotes and the annotation each receives

Form: `> **[Amendment A3 to ADR-0023 (R0563, Gate 1 revision 3), PROPOSED 2026-11-21.]** ...`. RATIFIED replaces PROPOSED at his ratification. Quotations are of `docs/adr/0023-interrupt-backbone.md` at `d55e59aa`.

1. **A2.3 "Terms", t_w.** Quoted: "The chipset reads it from a copy of `timing->cck` that `am_chipset_tick` stores at its head (A2.3 D-A2.1; spec §2)."

   Annotation: *In the new machine the chipset reads it through `ipl_clock_src`, the machine's Master Machine Time attached at `am_machine_init` (D-A3.3); no copy is stored. The Reference keeps the copy (D-A3.7).*
2. **A2.3 "Terms", s, the poll's CCK.** Quoted: "the poll tells the chipset through `am_chipset_ipl_polled(chipset, p)`, which stores it as `ipl_poll_cck`; a later sample is never earlier than `p` ..., which is what lets D-A2.4 retire a window safely."

   Annotation: *In the new machine `p` is not stored. The retire compares `ipl_hold_until` with `p` as passed, and the merge test uses `ipl_hold_until == 0`, equivalent by I1 (D-A3.2).*
3. **D-A2.2**, "The poll first READS the level (`am_chipset_ipl_at`, a pure read) and only THEN records its own CCK (`am_chipset_ipl_polled`), which also retires a finished window."

   Annotation: *In the new machine the poll consults `ipl_hold_until` first. If it is 0 the level is `ipl` and nothing is called or stored. Otherwise the read and then the retire run as written (D-A3.4). The order is still load-bearing.*
4. **D-A2.4**, "(that is: `ipl_hold_until > ipl_poll_cck`, no poll has yet passed its end)" and "and, redundantly, by a write that finds `ipl_hold_until <= ipl_poll_cck`".

   Annotation: *In the new machine: `ipl_hold_until != 0`, and a write that finds `ipl_hold_until == 0`; the same windows (I1).*
5. **D-A2.7**, "clears the window (`ipl_hold_until`, `ipl_poll_cck`, the two mask/old pairs) and `ipl_clock`", and the invariant paragraph (N-3).

   Annotation: *In the new machine the window is `ipl_hold_until` and the two pairs; there is no `ipl_clock` and no `ipl_poll_cck`. N-3 becomes "the note's clock is `timing.cck`", which holds by construction. T14 stays in the Reference build; the new machine's form checks that `ipl_clock_src == &timing` after init and every reset.*
6. **A2.5**, "- **The new machine** gets the same rule in the same functions" (verbatim with its markup, `docs/adr/0023-interrupt-backbone.md:708`); and **A2.10**, "Nothing in the rule's design depends on which tree is measured: both carry the same functions." (`:800`)

   Annotation: *The same rule; from A3 on, not the same representation. The trees differ exactly in D-A3.1 to D-A3.6, and the difference is held by a structural check (spec_delta 3.4) and the per-step trace.*
   > **[Annotated by D-A3.8 (A3.3), the addendum to ADR-0023 Amendment A3 (R0563), RATIFIED by Francesco 2026-11-21 ("a: ratifico (Recommended)"); 2026-11-21.]** *And in D-A3.8 (A3.3): in the new machine `derive_ipl` keeps main's pre-A2 text instead of A2's one-line wrapper over `ipl_level_of`, so the trees also differ there; `check_ipl_text.sh` (its item 7) holds the two texts of the derivation equal, statement for statement, and the Reference keeps the wrapper (D-A3.7).*
7. **A2.9 item 5 (iii)**, "one more state and one more load per poll and per tick, no per-CCK work beyond one 64-bit store"; and **item 7**, "The poll's fast path is two loads and a compare (...). The tick stores one `uint64_t`."

   Annotation: *Measured after the fact as 15 instructions, 3 of them stores, per step, plus a store per CCK (`analysis.md` section 1). A3's table (A3.5) replaces these sentences for the new machine.*
8. **A2.10**, "The new fields enter the complete barrier hash by content (spec §3) ... every barrier stream changes."

   Annotation: *A3 removes two of the seven chipset fields from the hash and excludes the wiring pointer; every barrier stream changes once more (D-A3.6).*
9. **ADR-0015 Decision 10's banner** and **ADR-0013 D2** (A2.6 items 2-3): **no further annotation.** They describe the convention, which is unchanged.
11. **ADR-0033's standing constraint** [G2 C-1] (`docs/adr/0033-ports-potentiometers.md`). Quoted:
    - `:77-78`: "Nine members, 19 bytes, all scalars/arrays — no pointer (the standing constraint)";
    - `:108-114`: "`am_chipset_custom_write` has no `timing` in scope and can be given none: the chipset holds no pointer (the standing constraint), and the machine profile has exactly one owner (§15.6), so caching `standard` inside `am_chipset_t` is forbidden by this file's own recorded reasoning for VPOSR. The two places in the chipset that see `timing->standard` are the tick and `am_chipset_beam_read`."

    Annotation, at both places: *AMENDED IN PLACE by ADR-0023 Amendment A3 (R0563). The chipset is no longer pointer-free:*
    - *R0518 (ADR-0066) added `den_rec`, a host pointer to the open line record, without annotating this text;*
    - *from A3 the chipset also holds Master Machine Time as wiring, `ipl_clock_src`, attached once at `am_machine_init`.*

    *Its only reader is `ipl_note_write`, which takes a register write's CCK. `am_chipset_custom_write` reads no other timing through it, and nothing in the chipset reads `standard` or the beam through it, so the START/VPOSR reasoning above stands. `check_ipl_text.sh` holds the scope.*
12. **The new machine's header comments**:
    - `include/aminds/am_chipset.h:2920-2958`, the field block's description;
    - `:3320-3375`, `am_chipset_ipl`'s, `am_chipset_ipl_at`'s and `am_chipset_ipl_polled`'s contracts;
    - `src/machine/am_machine.c:465-474`, the poll's comment.

    Gate 3 rewrites them to describe A3. The Reference's copies stay.

---

### A3.7: Alternatives considered, ranked (properties (a)-(d) for each)

Each was scored on four properties:
- **(a)** the guest sees no difference (F lines, END, *Eon*);
- **(b)** the fields that change, and what that does to the pins and to the Reference;
- **(c)** the cost per stopped step and per CCK;
- **(d)** determinism.

1. **A, chosen: the sentinel plus the clock read at the write** (D-A3.1 to D-A3.7).
   - (a) Identical. Proved by I1 and N-3, and measured: traces, five titles.
   - (b) Two hashed fields removed and one pointer excluded; every barrier pin moves once; the Reference is untouched.
   - (c) **0 per stopped step and 0 per CCK** (Q1 a), or +2 per step (Q1 b); executed steps keep A2's two stamps (D-A3.5).
   - (d) Deterministic. The decisions read machine state only; the pointer is wiring.
2. **A', A without D-A3.3: keep `ipl_clock`'s per-tick store**, sentinel and `ipl_poll_cck` removal only.
   - (a) Identical.
   - (b) One hashed field removed; the pins move.
   - (c) 0 per stopped step **but +1 store per CCK**, on every CCK of every field. At about 0.8 cycles of room per CCK at t = 10 (`analysis.md` section 2), this is not "no per-CCK cost". **Rejected.**
   - (d) Deterministic.
3. **A'', the clock stamped by the writers instead of a pointer.** Memory's custom-register path stores `ipl_clock = memory->timing->cck` before `am_chipset_custom_write_offset` (`am_memory.c:843`), and `cop_execute` does the same before its MOVE (`am_chipset.c:4613`).
   - It is **the alternative that keeps the chipset pointer-free**, ADR-0033's standing constraint (Q5 b) [G2 C-1].
   - (a) Identical for the CPU and the Copper. **Different for a direct caller of `am_chipset_custom_write`**, which would read a stale CCK. 25 test files write the chipset directly (`grep -rln "am_chipset_custom_write\(_offset\)\?(" tests releases/R0563*/tests`), R0563's `chip_write` among them ("untimed, at the current ipl_clock: the Copper's place", `test_ipl_write_latency.c:265`). Those tests would need re-derivation. **Ranked below A.**
   - (b) as A.
   - (c) 0 per CCK; +1 store per register write and per Copper MOVE.
   - (d) Deterministic.
4. **A2 re-spelled with identical stored state** (the investigation's proposal (1): the fast path on `ipl_hold_until != 0`, keeping the `ipl_poll_cck` store and the tick's store).
   - (a) Identical.
   - (b) **No hash change.**
   - (c) About 5 per stopped step (the investigation's estimate) **plus 1 per CCK**. "Probably not enough" (the sitting notes); it fails the option he chose.
   - (d) Deterministic.
5. **A flag, with the CCK stamped by the tick only while a window is open.** The stamp is needed AT the write, so the tick would have to test the flag on every CCK: a load and a branch per CCK, worse than A2's one store. **Rejected.**
6. **The stopped CPU's poll moved out of the per-CCK loop** (batching the stopped colour clocks inside one step until the presented level can change).
   - (a) Not guaranteed. It changes the step's granularity, which the drivers observe:
     - ADR-0013 D2 clause (i), one CCK per stopped step (`am_machine.c:584-606`);
     - `am_machine_step`'s per-step tail: Paula delivery, the cores step end, the drain (`:355-392`);
     - the guest loop's line boundary between steps (`src/hal/rpi4/guest.c:1096`, `ks_boundary`, `main.c:2932`).
   - (b) Large.
   - (c) Under A the stopped poll is already the shipped poll, so for CC-41 this gains nothing. Its general gain (the stopped step's whole overhead) is a separate performance question.
   - (d) It would need its own proof.

   **Not for R0563**; registered as R-STOP-BATCH (A3.9).
7. **F2, a cheaper period-1 path** (R0559's t10b research, `docs/research/t10_spooky_b/findings.md` on `research-t10b`, "Proposals", F2): "even with F1, t = 10 sits at the budget edge on R0557's own code".
   - F2 is about the **audio** engine's cost in the period-1 fields, which are the same fields (`evidence/host_field_time_ab.txt`: 39 of the 79 period-1 fields have the 68000 stopped all field).
   - **It is a complement, not an alternative.** It would add margin to the fields where A2 removed it, but it would leave A2's +15 per step and +1 per CCK in place, on every title (Workbench 1.3 +1.7 % on the host, Gate 3 record section 13). It needs its own ADR-0041 amendment and research. It would also make R0563's acceptance depend on another release.
   - **Kept as its own row** (R-PERIOD1, A3.9), for after R0563 (Q4).

---

### A3.8: Scanline determinism (§4.4) and the §2.3.1 reading

- **The rule still reads and writes only bus-process state at the colour clock it runs** (A2.10). The new read is `timing.cck`, the bus process's own clock, at a register write, and it is not a cross-process read. Nothing line-granular reads the IPL (A2.5's grep).
- **Every input of every decision is machine state** (`ipl_hold_until`, the masks, the bus's stamps, `timing.cck`). The pointer is wiring, fixed for the machine's life. No host time is read.
- **The complete barrier hash still covers every field that affects the future:** `ipl_hold_until`, the masks/olds and `cpu_req_*`. The two removed fields are proved not to affect it (A3.4), and the exclusion carries its reason (ADR-0069 D2).
- **§2.3.1 / §2.3.2: applied.** The Reference is not touched (D-A3.7). The Perceptual Oracle at epsilon = 0 remains the check that the new machine equals the corrected Reference (§17.8).

---

### A3.9: Register (owner and trigger on every row)

- **R-IPL-STAMPS (new).** The two sample-point stamps cost one store per executed step and one per CPU bus cycle on every title (D-A3.5).
  - Owner: SIMD Paths' register (the milestone's performance rows).
  - Trigger: a board reading where executed-instruction fields, not stopped ones, are at rule L's bound; or a source that lets the sample point be derived (it would re-decide D-A2.2, which is his).
- **R-STOP-BATCH (new).** The stopped CPU pays a whole `am_machine_step` per colour clock (A3.7 item 6).
  - Owner: SIMD Paths' register.
  - Trigger: rule L failing again in stopped-CPU fields with A3 in place.
- **R-PERIOD1 (new; from `research-t10b`'s F2).** The period-1 audio path's cost (A3.7 item 7).
  - Owner: SIMD Paths' register.
  - Trigger: the same, or his choice to buy margin in those fields.
- **A2's rows** (H-7, CC-41 / R-IPL-LAT, R-IPL-EVENTS, R-IPL-REQPOINT, R-IPL-OVERLAP, R-IPL-STOP): **unchanged**.

---

### A3.10: Obligations on Gate 3

These are listed here; the detail is in `spec_delta.md`.
1. The new machine's change (D-A3.1 to D-A3.6), tests first.
2. The equivalence tests: T-EQUIV, T-DIFF widened, T14's two forms.
3. The structural check rewritten (3.4).
4. The re-pins, only after the Oracle passes.
5. The size pins.
6. The instruction budget, read on every delivered F image (its `-g` rebuild sha256-identical to it) against the same recipe from the base commit, by DWARF attribution [G2 C-6].
   > **[Annotated by D-A3.8 (A3.3), the addendum to ADR-0023 Amendment A3 (R0563), RATIFIED by Francesco 2026-11-21 ("a: ratifico (Recommended)"); 2026-11-21.]** *From D-A3.8 on, also the structure: `check_cck_structure.sh`, wired report-only in ctest and verify (D-A3.8 item 4); the count alone did not hold the layout that cost rule L.*
7. The per-phase host A/B, report-only [G2 C-5].
8. alpha(A2) equality of the barrier stream on five titles [G2 C-7], and the slow-path counts on *Spooky Town* and *Eon* [G2 C-4].
9. Every `machine_wiring_is_sound` gains the clock [G2 C-2].
10. The board rows outlined for Francesco.

**Nothing on the board is the session's.**

---

### A3.11: Questions for the ratification

These are in `domande.md` (Italian). Each question has a recommendation:
- **Q1:** the form of the fast path: (a) `initialized` replaced, 0 per step; (b) kept, +2 per step. *Recommended: (a).*
- **Q2:** the Reference: (a) untouched, which changes A2.5's and A2.10's ratified "the same rule in the same functions" to "the same rule, not the same representation" and weakens `check_ipl_text.sh` to "equal except the declared lines" [G2 C-8 item 4]; (b) the same representation by a re-cut patch. *Recommended: (a).*
- **Q3:** the residual on executed steps: (a) accepted; (b) re-decide the sample point. *Recommended: (a).*
- **Q4:** F2's place: (a) a separate row after R0563; (b) now. *Recommended: (a).*
- **Q5 [G2 C-1]:** the chipset gains a pointer to Master Machine Time, against ADR-0033's standing constraint (§6.3, a coupling change):
  - (a) accept it, scoped to `ipl_note_write` and held by `check_ipl_text.sh`, with ADR-0033 annotated;
  - (b) A'': the writers stamp the clock and the chipset stays pointer-free. The direct-write test harnesses would then be re-derived.

  *Recommended: (a).*

**Information, not questions:**
- **The models.** Gate 2 blind on Opus and Gate 3 on Opus, as for A2. His R7 (a) is the release's escalation, decided once.
- **The board rows.** They follow his standing rule: no row for a title whose PC pictures and sound equal a version already passed on the board. *Spooky Town*'s rule L row stays in every case.

### Decisions of Francesco (ratification, 2026-11-21)

Ratified with the words **"ratifico, tutte a (Recommended)"**, read against A3.11:

1. **Q1 (a):** the poll's fast path is the sentinel test in place of the chipset's `initialized` test: the shipped poll's three instructions, 0 per step (D-A3.4).
2. **Q2 (a):** the Frozen Reference keeps A2's representation byte for byte (the seventh patch, its tag, its guards); A2.5's and A2.10's "the same rule in the same functions" becomes "the same rule, not the same representation", and `check_ipl_text.sh` becomes "equal bodies except the declared lines" (D-A3.7).
3. **Q3 (a):** the two sample-point stamps of D-A2.2 are kept on executed steps, a disclosed residual (D-A3.5; R-IPL-STAMPS).
4. **Q4 (a):** F2, the cheaper period-1 audio path, is its own register row after R0563 (R-PERIOD1).
5. **Q5 (a):** the chipset holds Master Machine Time as wiring, `ipl_clock_src`, scoped to `ipl_note_write` and held by `check_ipl_text.sh`, with ADR-0033's standing constraint annotated in both places (D-A3.3, A3.6 item 11).

Gate 3 on Opus, by his R7 (a) for the release.

### Addendum D-A3.8 to Amendment A3 (R0563, Gate 3): in the new machine `derive_ipl` keeps main's pre-A2 text

*Reproduced verbatim from `releases/R0563_Eon_Interrupt_Sampling/docs/gate3_a3/adr0023_a3_addendum_d_a3_8.md`, revision 3, written into this ADR at R0563 Gate 3 on D-A3.8 (branch `r0563-gate3-a3`), 2026-11-21. Its decision is numbered D-A3.8 in A3.3's sequence; other texts cite it as "D-A3.8 (A3.3)", so that it is not read as section A3.8 above. Relative paths in it are as in the addendum: `evidence/`, `board_investigation.md`, `sitting_notes.md`, `run_sheet_v2a.md`, `domande_a3_8.md` and the Gate 2 files are in `releases/R0563_Eon_Interrupt_Sampling/docs/gate3_a3/`; `spec_delta.md` is in `docs/gate1_rev3/` and `spec_rev2.md` in `docs/gate1/` of that release.*

**Status: IMPLEMENTED and FROZEN 2026-11-21 (R0563)**, by his choice, as received, *"a: congela e unisci (Recommended)"*; the identity of item 6 repeated at the freeze commit and on the commit that landed on `main`; the check's base (item 4 (g)) not moved (`releases/R0563_Eon_Interrupt_Sampling/docs/gate5_freeze.md`). *(2026-11-23: the check's base, unmoved at R0563's and R0565's freezes, **was moved at R0566's freeze commit** by item 4 (g), to R0565's sat c3 F *Spooky Town* image `8d83b210…` (`BASE_COMMIT` `836a7801`, name `r0565-f`), which R0566's freeze commit rebuilds byte for byte; item 4 (a)'s pin to R0564's image is the text as ratified, and the script carries the current pin (`releases/R0566_USB_Sources_And_Move/docs/gate5_freeze.md` section 3).)* *(2026-11-28: **moved again at R0572's freeze commit** by item 4 (g) (ii), to R0572's own F *Spooky Town* image `f7ba80b9…` (`BASE_COMMIT` `4aae81fe`, name `r0572-f`): the check read DIFFERS on R0572's F image (the external drives' loop in `enter_one_cck.part.0`), boot 1 carried the *Spooky Town* row and rule L held in all 75 windows, and the base's structure equals the sat image's in strict mode (`releases/R0572_External_Drives_Menu/docs/gate5_freeze.txt` section 5).)* *(2026-12-02: **moved again at R0577's freeze** by item 4 (g) (i), to R0577's own F *Spooky Town* image `48235182…` (`BASE_COMMIT` `ece978b0`, name `r0577-f`): the check read PASS for R0577's tree against the R0572 base, boot 1 carried the *Spooky Town* row and rule L held (11 and 14 windows, 0 violated), and the base's structure equals the sat image's in strict mode (`releases/R0577_USB_Default_Switch/docs/gate5_freeze.txt` section 6).)* *(2026-12-05: **moved again at R0580's freeze** by item 4 (g) (ii), to R0580's own F *Spooky Town* image `6a0562b9…` (`BASE_COMMIT` `f24e736a`, name `r0580-f`): the check read DIFFERS on R0580's F and P images (SC1 `enter_one_cck.part.0`, the LTO link's reshaping of core 0's loop), the sitting S2 carried the *Spooky Town* row and rule L held (78 windows to t = 390 on F, 99 to t = 495 on P, 0 violated), and the base's structure equals the sat image's in strict mode (`releases/R0580_Right_Edge/docs/gate5_freeze.txt` section 6).)* *(2026-12-07: **moved again at R0581's and R0582's freeze** (one step) by item 4 (g) (i), to R0582's own F *Spooky Town* image `a4842111…` (`BASE_COMMIT` `00a21df8`, name `r0582-f`): the check read SAME STRUCTURE for the F image against R0580's base, the sitting S1's repeat carried the *Spooky Town* row and rule L held (73 windows to t = 365, 0 violated), and the base's structure equals the sat image's in strict mode (`releases/R0582_Clean_Core2/docs/gate5_freeze.txt` section 6).)* *(2026-12-08: **moved again at R0561's freeze** by item 4 (g) (ii), to R0561's own F *Spooky Town* image `2c37cb11…` (`BASE_COMMIT` `e53c8077`, name `r0561-f`): the check read DIFFERS on R0561's F image (SC1 `enter_one_cck.part.0`, 3,156 to 3,612 instructions: the lazy CIA reshapes the tick), the sitting S1 carried the *Spooky Town* row and rule L held (73 windows to t = 365, 0 violated), and the base's structure equals the sat image's in strict mode (`releases/R0561_Lazy_CIA/docs/gate5_freeze.txt` section 6).)* *(2026-12-09: **moved again at R0583's freeze** by item 4 (g) (i), to R0583's own F *Spooky Town* image `9df8abb0…` (`BASE_COMMIT` `2d65220e`, name `r0583-f`): the check read SAME STRUCTURE on R0583's F image against R0561's base (the NEON kernels change no function it lists), the sitting S1 carried the *Spooky Town* row and rule L held (73 windows to t = 365, 0 violated), and the base's structure equals the sat image's in strict mode (`releases/R0583_NEON_Paths/docs/gate5_freeze.txt` section 6).)* **RATIFIED by Francesco 2026-11-21**, as received: D-A3.8 **"a: ratifico (Recommended)"**; on a change of the tick's shape **"b: avviso + riga Spooky (Recommended)"** (item 4: report-only, with the *Spooky Town* rule-L row as the obligation); on the board Oracle rows of boots 5-7 **"a: valgono (Recommended)"** (item 9). Blind Gate 2: attempt 1 BLOCKED, attempt 2 PASS WITH CONDITIONS C-1..C-5, applied in revision 3. The annotations of item 2 are made in place, in this ADR and in the release's specifications, each dated and none deleting ratified text.

```text
ADR-0023 Amendment A3 - ADDENDUM D-A3.8, REVISION 3 (RATIFIED 2026-11-21)
=========================================================================

Status: RATIFIED by Francesco 2026-11-21. His answers, as received (AskUserQuestion, 2026-11-21):
  - D-A3.8: "a: ratifico (Recommended)";
  - the structural check, if the shape changes: "b: avviso + riga Spooky (Recommended)" (item 4: the check reports and does not block
    verify; a release whose image reads DIFFERS puts a Spooky Town rule-L row in its sitting plan);
  - the board Oracle rows of boots 5-7: "a: valgono (Recommended)" (item 9: they count for the release, recorded as an argument, not as a
    board measurement of the new code).
Written into docs/adr/0023-interrupt-backbone.md after A3's "Decisions of Francesco", as an addendum to A3 (its decision is numbered
D-A3.8 in A3.3's sequence; annotations elsewhere cite it as "D-A3.8 (A3.3)", so that it is not read as A3's section "A3.8: Scanline
determinism", N-5). Model in force for this revision and for Gate 3: Opus 5.5 (claude-opus-5-5).

Revision history:
  - Revision 1 (98dda7b5; as .md 66f0e552): blind Gate 2 attempt 1 BLOCKED (gate2_d_a3_8_blind_review_1.md: B-1, B-2, C-1..C-8,
    N-1..N-3); answered point by point in gate2_response_d_a3_8.md.
  - Revision 2 (3358b93c; as .md e710b012): blind Gate 2 attempt 2 PASS WITH CONDITIONS C-1..C-5, notes N-1..N-5
    (gate2_d_a3_8_blind_review_2.md, 30af89cd). Put to him with domande_a3_8.md (revision 2) and a revised question on item 4.
  - Revision 3 (this text, R0563 Gate 3 on D-A3.8): C-1 (item 2: every ratified text D-A3.8 changes, annotated), C-2 (item 6, the
    build-time strings restated), C-3 (item 6, the rebase clause widened to every build input, and the cmp on the commit that lands on
    main), C-4 (item 6, the runs outside verify in Gate 3's list), C-5 (item 4, rewritten on his answer b: report-only, the obligation, the
    base's rule, the cost); N-1 (item 8 (F)), N-2 (item 3), N-3 (the table), N-4 (item 2 (d)), N-5 (the citation form). Item 3's mutant
    becomes two: A3-7 (A3's wrapper restored, which no behaviour test can see) and A3-8 (revision 2's loop-bound mutant, renamed).

Why. The sitting of 2026-11-21 (sitting_notes.md, boot 1) read rule L failing on Spooky Town on A3's F image. The board investigation
(board_investigation.md) found the emulated workload unchanged (section 3: 2 steps in 3.6 M differ in the late stretch), core 0 about
1.5 % slower per field across the title at equal instructions (section 4), and one difference in the board image that correlates with
every late F image since R0559: the chipset tick enter_one_cck.part.0, which inlines derive_ipl, is laid out differently since A2 split
derive_ipl into ipl_level_of plus a one-line wrapper (section 6; the variants V2a and V0r show it both ways). The research image V2a (A3
with derive_ipl's pre-A2 text) was then sat as boot x1:

  image (Spooky Town, F)                 t = 10 lead_min_us (late)   t = 120 lead_min_us (late)   rule L (lead_min_us >= -5,000 us)
  R0564 shipped, two boots               -2,258 (46) / -2,261 (44)   -2,860 (69) / -3,106 (70)    holds
  A3 as sat (boot 1, r0563a3-f)          -39,498 (79)                -10,525 (78)                 FAILS at t = 10 and t = 120
  V2a research (boot x1, r0563v2a-f)     -2,545 (47)                 -4,388 (71)                  HOLDS, 0 of 76 windows fail

  throttled 0 in every status line of both R0563 boots. His words for boots 1 and x1, as received: "nessun rallentamento né crepitio".
  [Revision 3, N-3: the second R0564 boot's late count at t = 120, 70, was missing.]


D-A3.8: In the new machine, derive_ipl keeps the base's (pre-A2) text.
-----------------------------------------------------------------------

1. The text. The new machine's derive_ipl is the shipped machine's derive_ipl statement for statement (main's text: the INTEN gate
   storing 0 and returning, the 14-bit scan, the store of the level), taken LITERALLY from the research commit research-r0563-v2a
   7e87c2d9 (src/machine/am_chipset.c:259-279 there); only its comments change (item 6). It does not call ipl_level_of. ipl_level_of
   stays, unchanged, for the windowed path (am_chipset_ipl_at). The Frozen Reference keeps A2's wrapper (D-A3.7 unchanged): the trees
   differ here too.
   This CONTRADICTS, for the new machine, the ratified specification of A2: docs/gate1/spec_rev2.md:46 (section 2.2 item 1, under the
   heading at :44, "### 2.2 `am_chipset.c` (both trees; ...)"), which prescribes the split in both trees ("derive_ipl(chipset) =
   chipset->ipl = ipl_level_of(chipset->intreq, chipset->intena)"), and :27 (section 1's table: ipl_level_of is "the one derivation,
   ADR-0023 D3, used by derive_ipl and by am_chipset_ipl_at"). Both are annotated by item 2; the Reference still follows them.

2. The annotations. Each is added BELOW the ratified text it qualifies (after the table, for a table row); no ratified sentence is
   rewritten or deleted. The form: "> **[Annotated by D-A3.8 (A3.3), the addendum to ADR-0023 Amendment A3 (R0563), RATIFIED by
   Francesco 2026-11-21 ("a: ratifico (Recommended)"); 2026-11-21.]** *...*". Line numbers are those of 30af89cd (before any annotation).
   (a) The three A3 annotations that read "The trees differ exactly in D-A3.1 to D-A3.6": docs/adr/0023-interrupt-backbone.md:716 (on
       A2.5), :812 (on A2.10) and :1100 (A3.6 item 6). Each gains: "And in D-A3.8 (A3.3): in the new machine derive_ipl keeps main's
       pre-A2 text instead of A2's one-line wrapper over ipl_level_of, so the trees also differ there; check_ipl_text.sh (its item 7)
       holds the two texts of the derivation equal, statement for statement, and the Reference keeps the wrapper (D-A3.7)."
   (b) The check's definition, extended by item 3 [C-1]: ADR-0023 D-A3.7's "The cost of this choice" paragraph (:995, "check_ipl_text.sh
       changes from 'equal bodies' to 'equal bodies except the declared lines'") and spec_delta.md 3.4 (:104-124, what check_ipl_text.sh
       holds): the fourth declared exception, derive_ipl (item 3), and the mutants A3-7 and A3-8.
   (c) The acceptance criterion for the board compiler's output [C-1]. Item 4 makes the STRUCTURE the criterion that stands for the board
       reading (C-6's counts passed on A3 as sat, whose layout failed rule L), so these are annotated:
       - ADR-0023 A3.5 (:1075): "The static count is the acceptance criterion; the board's PMU and rule L are the reading";
       - ADR-0023 A3.10 item 6 (:1205): the instruction budget by DWARF attribution;
       - spec_delta.md 5.1's heading (:255, "(the acceptance criterion)");
       - spec_delta.md 5.1 item 2 (:259): "A release merged first ... then moves the base and not the criterion". The structural check's
         base is different: pinned in the script and moved only by item 4 (e); a merge alone does not move it. The annotation names
         that difference;
       - spec_delta.md 5.1 criterion 2 (:264): an equal instruction count is necessary, not sufficient;
       - gate3_record.md section 14 (C-6's verdict): the counts passed and the structure did not.
   (d) The specification of A2 (item 1): docs/gate1/spec_rev2.md:27 (after its table) and :46, and the same places in its identical twin
       spec_rev2.txt: "In the new machine derive_ipl does not call ipl_level_of ... held equal ... by check_ipl_text.sh (its item 7). The
       Frozen Reference keeps the split as written here." [N-4] Revision 1's spec (docs/gate1/spec.md and spec.txt, :25 and :43) also
       prescribes the split; ADR-0023:560 already redirects readers to spec_rev2, and these two places receive a one-line annotation
       saying so.

3. The text check (check_ipl_text.sh, (1)) is extended so that the exception is real (until D-A3.8 it did not compare derive_ipl at all, so
   V2a passed it unchanged). Bodies are read by body() (comment-stripped, whitespace collapsed; the compared text starts at the function's
   name, so it includes the signature), and the substitutions are applied in the manner of declared() (check_ipl_text.sh:53-71): each `old`
   is a WHOLE STATEMENT (or the signature) that must occur EXACTLY ONCE in the body it is applied to, else FAIL.
   - The Reference's derive_ipl body is exactly
       derive_ipl(am_chipset_t *chipset) { chipset->ipl = ipl_level_of(chipset->intreq, chipset->intena); }        (D-A3.7)
   - The new machine's derive_ipl body equals ipl_level_of's body (already held equal in both trees by (1)) with these five substitutions:
       S1  "ipl_level_of(uint16_t intreq, uint16_t intena) {"
             -> "derive_ipl(am_chipset_t *chipset) {"
       S2  "if ((intena & AM_CHIPSET_INT_INTEN) == 0u) {"
             -> "if ((chipset->intena & AM_CHIPSET_INT_INTEN) == 0u) {"
       S3  "return 0u;"
             -> "chipset->ipl = 0u; return;"
       S4  "pending = (uint16_t)(intreq & intena & AM_CHIPSET_INTREQ_MASK);"
             -> "pending = (uint16_t)(chipset->intreq & chipset->intena & AM_CHIPSET_INTREQ_MASK);"
       S5  "return level;"
             -> "chipset->ipl = level;"
     Because the compared text includes the signature, intena occurs three times in it (the signature, the gate, the mask) and intreq
     twice; S1, S2 and S4 rewrite those statements whole, so no bare identifier is substituted [revision 3, N-2]. Everything else (the
     declarations, the loop and its bound, the table lookup) must be equal character for character, so the second text cannot drift from
     the first without failing verify.
   - The return types lie outside body()'s text: comment-blind, "static void derive_ipl(am_chipset_t *chipset)" occurs exactly once in
     the new machine's am_chipset.c.
   - The script's header lists it as the fourth declared exception, beside the three of D-A3.2 and D-A3.3 (the merge test, the clock read,
     the store); it is the script's item (7).
   Prototyped outside the release's script (evidence/d_a3_8_rev2_identity_checks.txt section 7): PASS on 7e87c2d9; FAIL on A3 as sat
   (baa3af27, the wrapper); FAIL on the loop-bound mutant.
   The mutants, the new machine only, added to mutate_ipl_write_latency.sh, which runs outside ctest (CMakeLists.txt:2571, "The mutants
   (mutate_ipl_write_latency.sh) ... are Gate 3 runs outside ctest"):
     A3-7  derive_ipl's body replaced by A3's one-line wrapper (the text the board read late; behaviour-equivalent, so only T-TEXT can
           kill it);
     A3-8  derive_ipl's loop bound 14u -> 13u (revision 2's mutant, then named A3-7).
   In each variant's scratch tree check_ipl_text.sh is run from its own path inside that tree (its ROOT is derived from its location); both
   mutants must be killed by T-TEXT; the behaviour tests' killers are printed as measured, not predicted. Every other variant runs T-TEXT
   too, and M0 must pass it. Recorded in docs/gate3_a3/evidence/mutants_final.txt.

4. The structural check enters verify, REPORT-ONLY (his answer "b: avviso + riga Spooky (Recommended)"; revision 3, C-5; this replaces
   revision 2's blocking wiring, its (h) included): releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh (the
   investigation's option D, committed f03f8b28) gains the mode --verify, which builds both ELFs, and is wired as R0559's
   check_audio_loop_split.sh is.
   (a) The base is PINNED in the script: BASE_COMMIT = 821139e15a58376e6f80f1e2c9b82de607e77de3 (main when x1's control was built; its
       src/ and include/ are R0564's freeze code, unchanged since b44ecff7), extracted by git archive outside every work tree and built
       with R0564's control recipe (name r0564-f, disk spooky_town_fixed.adf, the F configuration). Its kernel8.img must be BASE_IMG =
       357b3311471501661c41db39196e9075aea743d022f5c5d641c820b7c59b46f9, R0564's sat F Spooky image (whose rule-L reading is the
       reference), and its ELF BASE_ELF = fdeaf99e8e74ab8d1c3baf692f0b4cb6ddfd1e1f53c2ee50a1e4dcca3643b995 (R0564's freeze control).
       With the pinned compiler, a base that does not rebuild to those bytes is an input that is not the pinned one: exit 2 (FAIL). A
       base cache (CCK_BASE_CACHE) is used only when its two files have exactly those sha256: then they are the base by their bytes.
   (b) The candidate is the tree under test (verify's own source tree), built outside it with the release recipe's F image on Spooky Town
       (name r0563a3-f, disk spooky_town_fixed.adf); base and candidate configure logs must contain "R0546 flip: ON, cut: ON, cal: OFF",
       "R0542 cores: ON" and "R0564 disk menu: ON", else exit 2.
   (c) The compiler: the first line of aarch64-none-elf-gcc --version is compared with BASE_GCC = "aarch64-none-elf-gcc (Arm GNU Toolchain
       15.2.Rel1 (Build arm-15.86)) 15.2.1 20251203". Another compiler is a change of exactly the kind the check exists for: the result
       is DIFFERS (report-only) whatever the comparison prints, since neither image is then the one the reading stands for.
   (d) What fails (exit 2, FAIL, never skipped, as check_audio_loop_split.sh:44-45): no Kickstart ROM (AMINDS_KICKSTART_ROM, read in

> **[ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15 ("a: ratifico (Recommended)"); placed 2026-12-15.]** On this item (d): the option AMINDS_KICKSTART_ROM is now a BOOLEAN (ADR-0097 D7, KS-4.3): "AMINDS_KICKSTART_ROM is set" still reads true with `-DAMINDS_KICKSTART_ROM=ON`, and the option still means "this is the Kickstart image"; it no longer takes a ROM path (a path is refused, KS-4.4), and no image embeds a ROM (the ROM is read from /aminds/ROM/Kickstart_A500.ROM on the card). The text above is not rewritten.
       place), no board toolchain, a base commit that cannot be extracted, a configure or build failure, a configure log without the F
       configuration's lines, a base not rebuilt to the pinned bytes by the pinned compiler, an objdump failure. A check that cannot read
       must not read as PASS.
   (e) What is reported and does not fail verify: SC1 (enter_one_cck.part.0 the base's structure: the masked instruction sequence and
       every internal branch target equal) and SC2 (the hot functions A3 does not change), as before; SC3 printed for information; SC0
       does not apply (no delivered image). The verdict line is "check_cck_structure: PASS (...)" or "check_cck_structure: DIFFERS (REPORT
       ONLY, ...)", and the exit is 0 in both. A non-matching function prints "[DIFFERS]", not "[FAIL]".
   (f) THE OBLIGATION (the rule his answer b sets). A release whose F image reads DIFFERS on this check (SC1 or SC2, or another compiler)
       must put a Spooky Town rule-L row in its sitting plan: its own F image on spooky_town_fixed.adf, rule L read by rule_l_reader.py
       on his capture (lead_min_us >= -5,000 us in every window, t = 10 and t = 120 included), the log named. Its run sheet must say so,
       citing the check's verdict line and the functions that differ. The same rule is written in R-IPL-STAMPS's row of the register,
       which owns the residual this check guards (item 7). A release that reads PASS has no obligation from this check; every other rule
       of its sitting plan stands (rule L on Spooky Town is a row whenever his standing rules ask for it).
   (g) THE BASE MOVES by commit, with the release that freezes (the obligation, not the base, is what carries a board reading). Precisely:
       BASE_COMMIT, BASE_IMG, BASE_ELF and, if it changed, BASE_GCC change together, in one commit, only in a release's freeze commit (or
       the record commit of the same freeze), to that release's own F Spooky Town image built by its F recipe from the freeze commit
       (the sha256 of its kernel8.img and ELF as built). It may move (i) when the check read PASS for that release, or (ii) when the check
       read DIFFERS and that release's sitting carried the Spooky Town rule-L row on that code and rule L held. It never moves in any other
       commit, and never to turn a DIFFERS into a PASS for a release whose sitting carried no such row. Moving is not required: an
       unmoved base keeps the comparison against R0564's sat image.
   (h) --selftest: the synthetic cases as before, plus (2) the mutant, as R0559's --selftest (2) restores the old guard
       (check_audio_loop_split.sh:38-42): in a scratch copy of the tree, derive_ipl's body replaced by A3's wrapper
       ("chipset->ipl = ipl_level_of(chipset->intreq, chipset->intena);"; the edited text must occur exactly once, exit 3 otherwise: a
       vacuous mutant), the F configuration; --verify on it must read DIFFERS at SC1 and exit 0. (Shown by hand before Gate 3: A3 as sat
       differs at SC1 with 456 instructions in changed regions, evidence/v2a_research_host_and_image.txt section 4.)
   (i) Wiring: ctest tests r0563_cck_structure (--verify) and r0563_cck_structure_selftest beside R0559's (CMakeLists.txt:4084-4085), and
       both commands, with an echo line, in verify's custom command beside R0559's (:4958-4959); both with CCK_BASE_CACHE in the build
       tree, so that a build tree builds the base once.
   (j) Its reach and its cost, stated plainly [C-5]. From D-A3.8 on, any release that reshapes enter_one_cck.part.0 or an SC2 function
       (most chipset or bus releases: R0561 when rebased, for example) and any compiler change reads DIFFERS, and so carries a Spooky
       Town board row that Francesco sits; verify stays green. Every verify run on a fresh build tree builds three more board images (the
       base, once per build tree; the candidate; the selftest's mutant). R0559's check, the precedent, has no pinned base and no such
       reach.
   It supplements Gate 3's C-6 (equal instruction counts, which passed on the late image).

5. Disclosure under Manifest section 7.2 (No Magic). The 14-bit derivation written twice is not a behavioural choice: both texts compute
   the same function of the same two fields (held by item 3), and the host proves the machine equal to A3's (section "What the host
   shows"). Its one reason is a measured board reading. What that reason rests on, stated exactly:
   ESTABLISHED
   - the layout difference and its cause: check_cck_structure.sh FAILS at SC1 on A3 as sat (456 instructions in changed regions) and PASSES
     on V2a (2,796 instructions, all 540 internal branch targets equal) (evidence/v2a_research_host_and_image.txt section 4); in the other
     direction, main plus the split alone (V0r) changes enter_one_cck.part.0 (237 instructions; evidence/investigation/
     hot_function_structure.txt);
   - the machine is unchanged by it: on the host V2a's complete barrier stream equals A3's on all five titles, the Oracle is at epsilon = 0,
     and the investigation's work_count over 6,100 fields of Spooky Town is byte-identical to A3's;
   - with that one edit, Spooky Town's t = 10 went from -39,498 us to -2,545 us and rule L holds in all 76 windows (boot x1).
   NOT ESTABLISHED
   - the processor mechanism: why that layout costs time on the Cortex-A72 (board_investigation.md:55, "the processor mechanism: UNKNOWN";
     sections 5 and 8; the printed counters do not explain it);
   - more than this: the evidence is ONE boot of V2a plus a correlation over six earlier images (board_investigation.md section 1 (d));
     the t = 120 residual (item 7) is not attributed.
   Stated that way it rests where ADR-0041 Amendment A1's rework F1 rests (R0559; releases/R0559_Lazy_Audio/tests/target/
   check_audio_loop_split.sh:6-13): a compiler heuristic that nothing behavioural can see, read on one research boot, guarded by a
   structural check of the board compiler's output. One difference, and the reason this is an addendum: F1 changed no ratified text
   (docs/adr/0041-audio-quiescence-gate.md:413), D-A3.8 does (item 1).
   The source says the same at derive_ipl (Gate 3; comment text only, the date and his words filled in):
     /*
      * ADR-0023 A3, addendum D-A3.8 (RATIFIED by Francesco 2026-11-21, "a: ratifico (Recommended)"): derive_ipl keeps main's (pre-A2)
      * text, statement for statement, instead of A2's one-line wrapper over ipl_level_of: the same function of the same two fields,
      * written twice ON PURPOSE. The reason is not behaviour. The board compiler (GCC 15.2.1, -O3, LTO) lays out the inlined
      * per-colour-clock function (enter_one_cck.part.0) differently when derive_ipl is the wrapper, and on Spooky Town that layout broke
      * rule L (t = 10: -39,498 us with the wrapper, -2,545 us with this text; R0563 docs/gate3_a3/). WHY that layout costs time on the
      * Cortex-A72 is NOT established; the reading is one board boot. check_ipl_text.sh holds this text equal to ipl_level_of's;
      * check_cck_structure.sh says when the layout stops holding. The Frozen Reference keeps the wrapper (D-A3.7).
      */
   and above ipl_level_of (replacing the A2 sentence at :222-224 of 7e87c2d9, "the body is ipl_level_of ... derive_ipl stores its result
   exactly as before", which is no longer true of the new machine):
     * R0563 (ADR-0023 Amendment A2): the derivation as a function of two values, so that am_chipset_ipl_at applies THE SAME derivation to
     * the values a sample sees. In the Frozen Reference derive_ipl is a one-line wrapper over it; in the new machine derive_ipl carries
     * the same text written out (addendum D-A3.8), held equal by check_ipl_text.sh.

6. Gate 3 work:
   - src/ and include/: 7e87c2d9's code, its statements taken literally (cherry-picked). Only the two comments of item 5 change
     (am_chipset.c:222-224 and :247-258 of 7e87c2d9). Taking the research text literally, instead of rewriting it at Gate 3, is what keeps
     the image the one sat at x1; a rewritten statement is a new image and needs its own boot. Checked: src/ differs from 7e87c2d9 only in
     comments (git diff 7e87c2d9 -- src include, every changed file's comment strip (gcc -fpreprocessed -dD -E -P) equal to 7e87c2d9's).
   - THE IDENTITY CHECK, MANDATORY at the Gate 3 commit and again at the freeze commit: from a clean clone, the research recipe's
     configuration and name (build_r0563_v2a_image.sh's: the F configuration, name r0563v2a-f, disk spooky_town_fixed.adf) must give a
     kernel8.img cmp-identical to the sat 3eb38e99475e4151c5eb7b6b574405db2f1ad7f96f47abdaa31c2496e6030ad1. This is what makes x1's
     reading the release's. It holds because nothing in src/ or include/ depends on line numbers or file text (no __LINE__, __FILE__,
     __DATE__, __TIME__, __COUNTER__, no assert()); a comment-only rewrite was built and cmp-identical (evidence/
     d_a3_8_rev2_identity_checks.txt section 5). If the cmp fails, nothing freezes on x1's reading: back to review.
   - The build-time strings [revision 3, C-2; revision 2 said "The only build-time string is AMINDS_IMAGE_NAME", which is false: the
     range it cited, src/hal/rpi4/CMakeLists.txt:366-476, also compiles in the power-on diskette's name AMINDS_DISK_IMAGE (:461-474) and
     the configuration string _img_cfg (:469)]. The claim that holds, and is measured, is this: between x1's recipe and the release
     recipe's F image the ONLY string that differs is AMINDS_IMAGE_NAME (the diskette, spooky_town_fixed.adf, and the configuration are
     the same), a string literal in .rodata printed by the banner (src/hal/rpi4/main.c:3512). The release recipe names the F images
     r0563a3-f (build_r0563_a3_images.sh:85), x1 was r0563v2a-f. Measured (evidence/d_a3_8_rev2_identity_checks.txt sections 2-4): with
     the release name the image is 9582470f... (the investigation's img-v2a), 6 bytes from 3eb38e99 (five of the name, one string address
     in kernel_main), every section at the same address and size, 1,353 of 1,353 functions identical normalised (R0564's
     image_compare.py), SC1 PASS. So the identity is proved with the research name, and the release-name image differs only in that
     string; the name cannot change the code's layout (it is data; .bss is 4,096-aligned and a name up to 756 bytes longer cannot move
     it). The shipped image (name r0563a3-f, power-on diskette Wb13_1.adf: the diskette string differs as well, as at every freeze since
     R0555) relates to it as R0564's did at its freeze: image_compare.py finds only boot.S's hang different (the __bss_start literal, 8
     bytes lower), every .bss symbol, g_machine included, at the same address. Both comparisons are recorded at Gate 3 and again at the
     freeze; any other difference returns to review.
   - The rebase clause [revision 3, C-3; revision 2 named only src/, include/ and src/hal/]. The board image depends on every build input:
     src/ (src/hal/ included), include/, tools/rpi4-baremetal.toolchain.cmake, third_party/fatfs, and the CMakeLists that configure the
     board build (src/hal/rpi4/CMakeLists.txt; the root CMakeLists.txt for the host). If main changes any of them before R0563 merges
     (R0563 rebased onto it), the identity with x1 no longer holds by construction, and rule L on Spooky Town must be re-read on the board
     on the rebased F image before the freeze. And in every case the mandatory cmp is made ON THE COMMIT THAT ACTUALLY LANDS ON main (the
     merge or freeze commit), not only on the Gate 3 commit: that covers every input, named or not. Today main has not changed them since
     b44ecff7 (git diff b44ecff7 origin/main -- src include tools third_party CMakeLists.txt: empty; Gate 3 record).
   - The runs outside verify [revision 3, C-4]: CMakeLists.txt:2571 says the Oracle and the Eon check run outside ctest, so verify does
     not cover them. At the Gate 3 commit, recorded: the Oracle at epsilon = 0, serial, on the five titles (oracle_r0563.sh); the cores
     Oracle on four titles (releases/R0555_Spooky_Real_Time/tests/host/oracle_r0555.sh: State of the Art, Capricorn One, Workbench 1.3,
     Spooky Town); the Eon check (eon_script_check.sh: the wolf part at field 4913, late 0); the C-7 barrier streams equal to A3's
     digests on the five titles; the mutants. None is argued as carried over from 7e87c2d9: each is run on the Gate 3 build.
   - tests/check_smp_barrier.sh's B12 pin of src/machine/am_chipset.c moves (from A3's 7474e9cc...; the value is the release text's,
     computed at Gate 3: not 74aa1697..., 7e87c2d9's, since the comments change), the previous value on its line; R0563's declared hunk
     tests/host/declared/src__machine__am_chipset.c.patch is re-cut (CS7).
   - check_ipl_text.sh per item 3, its header listing the fourth exception and no longer saying derive_ipl is untouched; mutants A3-7, A3-8.
   - check_cck_structure.sh per item 4: the building mode, --selftest (2), the wiring; its header's "NOT WIRED" paragraph annotated.
   - The comment sweep: am_chipset.c (item 5); check_ipl_text.sh's header; c6_attrib.py:60-61 ("which A2 factored out of derive_ipl (the
     base's derive_ipl holds the same loop)": in the new machine derive_ipl holds the loop again, D-A3.8).
   - The annotations of item 2.
   - The R0563 row of the state file; R-IPL-STAMPS's row amended per item 7 and item 4 (f).
   - Full verify on a clean clone of the Gate 3 commit. Any failure beyond the expected moved pins returns the release to review.

7. Consequences.
   - Rule L's room on Spooky Town after D-A3.8 (x1 against the shipped image's first boot): at t = 10, 287 us of the 2,742 us room are used
     (2,455 us left); at t = 120, 1,528 us of the 2,140 us room are used, 612 us left. The same image booted twice differed by 246 us at
     t = 120 (-2,860 / -3,106; board_investigation.md:77-78), so the t = 120 residual is about six times that spread, read on one boot;
     that pair is not a clean repeat (its second boot, R0564's boot 4, had the menu open: releases/R0564_Disk_Menu/docs/gate5_freeze.md:35),
     so the spread itself is uncertain [N-1]. Its cause is NOT established: A3's step loop still differs from the shipped one (215
     instructions in changed regions: D-A3.4's poll and A2's stamps) and is a candidate, but the investigation did not separate it
     (board_investigation.md section 8, "t = 120's cause separately from t = 10's"; "how much ... belongs to the tick and how much to the
     step loop"). The sitting notes' sentence that attributed it to the step loop is corrected (sitting_notes.md).
   - R-IPL-STAMPS is amended (no longer "unchanged"), appended to its row: "[D-A3.8 (A3.3)] On the V2a reading (R0563 boot x1) Spooky
     Town's t = 120 is 1,528 us later than the shipped machine, 612 us inside rule L; not attributed (the stamps and D-A3.4's poll are
     candidates, the tick's other layout differences not excluded). Added trigger: any later F reading on Spooky Town at t = 120 below
     -4,388 us, or a release that touches the step loop, re-reads this residual. And the run-sheet rule of D-A3.8 item 4 (f): a release
     whose F image reads DIFFERS on check_cck_structure.sh puts a Spooky Town rule-L row in its sitting plan, and its run sheet says so."
   - The derivation is written twice: a maintainability cost (Manifest section 7.3, fourth) taken for performance (third), held by item 3.
   - Any later release that touches am_chipset.c, am_bus.c or am_machine.c can still fail t = 10 or t = 120 (board_investigation.md
     section 7 E): item 4 guards the one mechanism found, not every one; and by his answer b it guards by an obligation, not by a block.

8. Alternatives (Manifest section 7.5).
   (A) Accept A3's reading as sat (t = 10 -39,498 us, t = 120 -10,525 us) for Eon's correction, rule L failing. His rule L, as he
       restated it at R0558, would not hold on the shipped machine.
   (B) Hold R0563 until core 0 has room (R-CLEAN-CORE2, R0561). No date; Eon's correction waits.
   (C) Keep A2's wrapper and steer the compiler: attributes on the wrapper or on ipl_level_of (noinline, always_inline), a per-file flag, or
       a pragma. Untested; as compiler-dependent as D-A3.8, and less transparent (the reason would live in a build flag, not in the text);
       it would need its own research boot. Not proposed.
   (D) Re-cut the Reference's patch to main's text, so that both trees carry no wrapper: rejected by D-A3.7 (the Reference keeps A2's text);
       it would correct the Frozen Reference a second time for a reason that is not behaviour.
   (E) V2b, V2a plus A3's fields moved after every existing field: rejected in board_investigation.md section 7 (it touches ADR-0041 A1 D5
       O5's "last bytes" rule) and not needed (V2a alone restores the structure).
   (F) More evidence before ratifying [revision 3, N-1]: the investigation's options B (a control boot of V0r, main plus the split alone)
       and C (L1I counters), board_investigation.md:218-226, and a repeat boot of 3eb38e99 (the t = 120 margin, 612 us, rests on one boot,
       and the only spread measure comes from a pair that is not a clean repeat). Each costs a board boot and would narrow the NOT
       ESTABLISHED items of item 5; none is needed for rule L as read. Not chosen: he ratified on the reading as it stands.
   (G) The structural check blocking verify (revision 2's item 4, his option a on item 4): every release that reshapes the tick would fail
       verify until a board reading moved the base. Not chosen: his answer b.

9. The board Oracle rows of boots 5-7 (his answer "a: valgono (Recommended)"). The board Oracle rows of the A3 sitting (boots 5, 6 and 7:
   State of the Art, Capricorn One, Workbench 1.3, all PASS; sitting_notes.md) were made with A3's code (baa3af27), whose derive_ipl is
   A2's wrapper. They count for the release. This is an ARGUMENT, recorded as one, not a board measurement of the new code: on the host
   the new machine's output equals A3's on all five titles (the same barrier stream, the Oracle at epsilon = 0; Gate 3 record), the
   change is a C text with the same meaning that changes only how the compiler lays the code out, the derive_ipl text that returns is
   main's, which passed on the board in every release up to R0564, and the board Oracle compares the board's output with the host's,
   which has not changed. No new H row is required by D-A3.8.


C. The condition, as declared and as read: MET.
   Declared before the boot (run_sheet_v2a.md): ratification is proposed only if the research boot x1 (kernel8-r0563-x1-f-spooky-v2a.img,
   sha256 3eb38e99475e4151c5eb7b6b574405db2f1ad7f96f47abdaa31c2496e6030ad1; log r0563_x1_f_spooky_v2a.log) reads rule L holding in EVERY
   window (lead_min_us >= -5,000 us, t = 10 and t = 120 included).
   Read (sitting_notes.md, "The research boot x1"): his words "avvio x1 completato"; banner r0563v2a-f, branch research-r0563-v2a f03f8b28
   (src/ and include/ = 7e87c2d9's); no FATAL or WARNING; throttled 0 in all 76 status lines; rule_l_reader.py: 76 windows, 0 fail; t = 10
   -2,545 us (late 47), t = 120 -4,388 us (late 71). Revision 1's questions for a refuting or inconclusive reading (its Q3, Q4) are moot.
   What the reading makes the release's, and what it does not: see item 6 (the mandatory cmp, the name, a rebase).


What the host shows (evidence/v2a_research_host_and_image.txt; repeated on the Gate 3 build, gate3_d_a3_8_record.md):
   - the machine is A3's: the complete AMBAR2 barrier stream (--barrier-groups) byte-identical to A3's C-7 digests on all five titles
     (Spooky Town 18,500, Eon 5,700, Workbench 1.3 6,000, Capricorn One 12,000, State of the Art 12,800), F/S/END lines equal; the
     investigation's work_count over 6,100 fields of Spooky Town byte-identical to A3's;
   - the Oracle at epsilon = 0, serial, on the five titles (oracle_r0563.sh);
   - R0563's host tests (check_ipl_text, T-DIFF, T-EQUIV, both trees' test_ipl_write_latency) PASS;
   - the delivered image: enter_one_cck.part.0 has the shipped image's structure (2,796 instructions, all 540 internal branch targets
     equal), the -g identity holds, T-ID identity PASS; the step loop still differs from the shipped one (215 instructions in changed
     regions: D-A3.4's poll and A2's stamps).
   The investigation's evidence is committed in evidence/investigation/ (its SHA256SUMS.txt; copied from /home/francesco/aminds-build/
   r0563-a3-invest/evidence/; counts, hashes, board-log figures and disassembly of the project's own code only).
```
