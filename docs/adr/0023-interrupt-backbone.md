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
   INTENA/INTREQ write. No other path changes the inputs: a CIA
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
   F-II4). Two sources make edge the supported reading:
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
   Paula documentation or hardware evidence. Implementation: the
   chipset keeps the two previously observed line levels as scalars
   (memcmp-safe). **The CIA→bit wiring is chipset-level CODE, stated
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
