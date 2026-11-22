# ADR-0026 — Bitplane DMA: the fetch engine and the threaded storage path

- **Status:** **RATIFIED** by Francesco in writing, 2026-08-29 ("OK
  ratifico"), after the four-redefinition analysis was presented and
  confirmed (none changes an observable he had already ratified —
  all exercise or widen ratified intent; the empirical proof: every
  pre-R0410 suite numerically identical). **The due CC-14
  clarification, applied with the ratification**: a mid-line write
  of BPU=111 stops fetching at the next slot exactly as any per-slot
  gate change does (D2's enable-independence pattern; pinned by the
  Gate 3 test). **Amendment A2 (R0556) RATIFIED by Francesco 2026-11-08 ("R0556: R1 a, R2 a, R3 a, R4 a, R5 a, R6 a»") — CC-14 re-decided: with BPU = 111 in lores Agnus fetches as for BPU = 4 (planes 5 and 6: no slot, no pointer increment, no modulo); in hires nothing, as before. The mid-line edge just stated is rewritten: 6 → 7 in lores stops planes 5 and 6 at the next slot, 7 → 6 starts them, 7 lores → hires stops every plane at the next slot (hypotheses, pinned by tests); the Frozen Reference corrected by base plus patch (R0556); see the end of this document.** History: revision 4 — the fourth Gate 2 attempt
  returned PASS WITH CONDITIONS, ten conditions applied and verified
  in that revision.
  History: revision 1
  FAILED its Gate 2 — six blockers, the sharpest being the SIXTH
  completeness erratum (the sweep's counts were published and its
  nodes unread: node0092's hardware mask, node0085's hardware clamp
  — the latter also bounding a denial loop rev 1 left unbounded),
  the DDF rule failing its own hires anchor (39≠40), two unthreaded
  public bus entry points, the unmasked 18-bit pointer, and the
  unlabelled phase anchor whose one cross-check failed by one sprite.
  All fifteen conditions were applied as revision 2 — whose
  re-attempt ALSO FAILED on three blockers: the substituted 8-CCK
  block rule under-fetched every hires window with span ≡ 4 mod 8
  (including the AHRM's own hires-scroll case); the caller
  enumeration missed the stopped-CPU `am_bus_elapse` site; and the
  cross-check residual's "2-to-1" was a false majority over a
  structural constraint. Revision 3 carried the 4-CCK hires unit
  (the seven-case table), EIGHT machine call sites, and the
  discrepancy inverted into SRC-1 — and its **third attempt ALSO
  FAILED** on three artifact-consistency blockers (the record
  un-revised; the single-spelling repair absent from this ADR; the
  hires modulo-gate hole), repaired at their sources in the rev-3
  condition pass. The **fourth attempt returned PASS WITH
  CONDITIONS** (ten — registration/coverage/wording; its own words:
  "the physics did not move, the architecture did not move"),
  applied as this revision 4. Ratification Francesco's.
- **Date:** 2026-08-28
- **Release:** R0410 (single release; Gate 3 on Opus per rule 13 —
  the bus API changes shape and the hottest loop gains real work).
- **Amends (§24.2 controlled redefinitions, all declared):**
  **ADR-0015 Decision 4** — `am_chipset_tick`'s contract grows a
  storage view, threaded as a CALL ARGUMENT (discharging **ADR-0015
  Alternative E3's own adopted provision**: "chipset participants…
  receive storage access by parameter and use the storage sextet",
  and D5(iii)'s "idle CCKs tick Timing and participants").
  **ADR-0015 D1/D3's structural-rule prose** — the two headers'
  "makes the Memory→Bus→Chipset→Memory cycle impossible" sentences
  become "makes it TERMINATE": the chain now forms on every fetch
  and is safe because the sextet cannot re-enter the bus.
  **ADR-0023 D2's `am_chipset_custom_write` contract** — the
  function gains a DIRECT-REGISTER class beside SET/CLR (stores,
  sign-loads, and the twelve COMPOSING pointer halves — "plain
  write" under-described it; the 25-select routing WEIGHED in
  Alternatives (F)). **The bus-trace record's contract** — R0408
  left exactly ONE reserved `uint16_t`; `steal_wait` consumes it
  entirely (24 bytes hold; `test_bus_trace.c:46`'s `r.reserved`
  assertion changes — the one named test-semantics change; the
  threading itself moves signatures only). **THREE header
  sentences** are amended, quoted against their real wording:
  `am_bus.h`'s "they are what BREAKS the Memory → Bus → Chipset →
  Memory call cycle" and `am_memory.h`'s two — with the line-127 amendment NARROWED (third
  attempt's condition 6): its **type-level half stays TRUE** (no
  header includes the other; `am_chipset.h` gains `struct
  am_memory;` as a forward declaration and NEVER includes
  `am_memory.h` — the ADR-0015 E3 property, stated); only the
  call-level halves become "makes it TERMINATE". **And the
  termination gains its guard** (condition 5):
  `check_bus_discipline.sh` gains a third check, **worded
  implementably** (the fourth attempt: comment prose already names
  `am_bus_reset` four times in `am_chipset.c`): the participant TUs
  — **`am_chipset.c` AND `am_cia.c`, the script's own explicit-list
  discipline** — contain no CODE call (comment text excluded, e.g.
  by stripping comments before the grep) to any timed memory
  accessor or any `am_bus_*` function; only `am_memory_storage_*`
  may appear. The guard exists because the "terminates" property
  becomes breakable for the first time in this release.
  **ADR-0016 D1**: the $DFF000 window's claimed set grows by the
  F-BP1 fetch registers. **CC-13's trigger FIRES** (the enables
  become load-bearing — the register row said this release).
  **I-6's trigger disposition** (Decision 6): partially fired,
  honestly re-anchored. R0395's grid and R0356's parity rule are
  consumed and EXTENDED (Decision 3), not contradicted.
- **Ground truth:** R0410's research record **F-BP1…F-BP13** (the
  sweep EXECUTED at the rev-2 condition pass — its first version
  published counts without reading, the sixth completeness erratum),
  R0409's banked F-AG2/F-AG15, R0395's frozen Figure 6-9 grid,
  node012B's Figures 6-11/6-12 cells (lores 8-slot unit
  `[-,4,6,2,-,3,5,1]`, **hires 4-slot unit `[4,2,3,1]`** — the unit
  the window rule now honours).

## Context

The Agnus skeleton (R0409) made the beam readable and DMACON real
but gating nothing. This release gives DMACON its first subject: the
bitplane fetch engine — pointers, modulos, the DDF window, and the
slot theft that makes bitplane DMA "Agnus's first real piece of
work" (Roadmap) and the first real perturbation of the arbiter
(H-2/H-3's first stress). There is no Denise: **the observable is
the arbiter and the registers, not pixels** — stolen slots (CPU wait
patterns, bus trace), advancing pointers, modulo arithmetic, and the
BPLxDAT latches as inspectable state.

## Decisions

1. **The claimed register set** (F-BP1's A column, plus the latches):
   BPLCON0 $100 W (stored whole; the fetch engine consumes HIRES and
   BPU2-0; LACE/LPEN/ERSY/GAUD/COLOR/HOMOD/DBLPF stored-not-consumed,
   each named); BPLxPTH/L $0E0-$0F6 W (six 18-bit word pointers:
   PTH bits 18:16, PTL bits 15:1, bit 0 forced 0 — 2^18 words = the
   512 KB chip space, exactly); BPL1MOD/BPL2MOD $108/$10A W (signed
   16-bit, added at each fetch line's end — odd/even planes
   separately); DDFSTRT/DDFSTOP $092/$094 W; DIWSTRT/DIWSTOP
   $08E/$090 W (the VERTICAL half gates the fetch — node002C: "the
   vertical bitplane DMA timing is identical to the display
   windows"; VSTOP's complement rule per F-BP7; the HORIZONTAL half
   is stored-not-consumed until Denise); BPLxDAT $110-$11A W (the
   six landing latches — also CPU-writable, sourced: "may also be
   written by either microprocessor"). **BPLCON1/BPLCON2 are NOT
   claimed** (chip column D — Denise's; writes stay placeholder,
   named).

   > **Annotated in place by R0427 (ADR-0037 D2/D4, RATIFIED
   > 2026-09-03) — this Decision is not rewritten.** The dowry this
   > Decision listed is largely SPENT. BPLCON0's **HOMOD (11) and
   > DBLPF (10) are now CONSUMED** by `den_tick`'s colour rule (F-DN2,
   > F-DN11); COLOR (9), GAUD (8), LPEN (3), LACE (2) and ERSY (1)
   > stay stored-not-consumed, each now with a SOURCED no-effect
   > reason rather than only a named one (F-DN13). **DIWSTRT/DIWSTOP's
   > HORIZONTAL halves are CONSUMED** by `den_tick`'s window compare
   > (HSTART = bits 7-0, HSTOP = bits 7-0 + 256; F-DN8). **BPLxDAT is
   > consumed**: a BPL1DAT write — CPU, Copper or this engine's own
   > plane-1 landing — triggers the parallel-to-serial conversion
   > (F-DN5, node0023). **BPLCON1 and BPLCON2 ARE NOW CLAIMED**
   > (ADR-0037 D2), which does not contradict this Decision but
   > discharges it: the chip-column rule said a pure-Denise control
   > register waits for the release that CONSUMES it, and R0427 is
   > that release.

2. **The fetch engine, defined by its observables.** On a line where
   the vertical window is active (VSTART ≤ vpos < VSTOP) and
   `DMAEN && BPLEN` hold, the engine claims fetch slots inside the
   DDF window and, at each claimed slot, reads one word of chip
   storage at the plane's pointer (post-incrementing by 2, **and
   masking to bits 18:1 after EVERY update** — increment and modulo
   add alike: the 18-bit counter of node0024, and the precondition
   of the infallibility Consequence, since an unmasked pointer walks
   into UNMAPPED at $80000 or, under a negative modulo's uint32
   underflow, silently fetches ROM), writing it into that plane's
   BPLxDAT latch; at **the DDFSTOP-defined fetch end — NOT the line
   wrap** (F-BP11: "the end-of-line condition … defined by the
   data-fetch register, DDFSTOP") it adds the modulo **to the
   planes the ACTIVE PATTERN gives a cell AND whose number ≤ BPU**
   (the mode-aware gate — third attempt's condition 3: in hires the
   pattern has no cell for planes 5-6, so a bare `plane <= bpu`
   would drift their pointers modulo-per-line without one fetch;
   **CC-16** covers HIRES BPU=5/6 — unsourced territory — as
   planes-1-4-only, row at ratification), leaving the
   DDFSTOP-to-wrap span as the hardware's own pointer-reload window
   (the Copper consequence, stated). **The boundary's two edges,
   settled (third attempt's condition 4):** it is evaluated per CCK
   INDEPENDENTLY of the enable gate (a mid-line disable does not
   suppress a pending add — the enables gate FETCHING, the boundary
   is the window's own geometry), and under mid-line DDF rewrites it
   MAY fire more than once per line — deterministic, per-CCK honest,
   and BPLxPT reflects every add (stated as the observable it is).
   The line-wrap backstop is DEFENSIVE AND UNREACHABLE — the $D8
   clamp ends every window by **$DB in hires (4-CCK unit) and $DF in
   lores (8-CCK unit), both short of the 227/228-CCK line** (the
   fourth attempt corrected rev 3's hires-only bound) — kept as
   defence, named as unreachable (§7.2). **Enable semantics are per-slot** (the
   CC-13 question, decided): `DMAEN && BPLEN` are evaluated at each
   slot — a mid-line disable stops the NEXT fetch, takes back
   nothing, and leaves pointers where they stand. Deterministic,
   per-CCK, and the only reading the per-CCK tick can honestly give.

   *[R0565, ADR-0026 Amendment A3, RATIFIED 2026-11-22 (his Q4 a): the bound now reads **$DF in either mode, both short of the 227/228-CCK line** - at a masked-clamped hires DDFSTOP of $D8 the unit after the stop is fetched and the window ends at $E0. The backstop stays defensive and unreachable.]*

3. **The slot map — Figures 6-11/6-12 as the pattern, R0356's
   parity as the floor.** Within the DDF window the fetch unit
   repeats every 8 CCK (lores) / 4 CCK (hires), phase-anchored at
   the mapped DDFSTRT, with the plane-per-cell pattern read from the
   figures' own cells: lores `[-,4,6,2,-,3,5,1]` — odd cells carry
   planes 4,2,3,1 (the ≤4-plane case rides slots the CPU never had,
   F-AG3), even cells 2 and 6 carry planes 6 and 5 (**the theft**:
   >4 lores planes steal exactly these); hires `[4,2,3,1]` repeating
   over ALL cells (**the lockout claim holds at BPU=4**; with one or
   two hires planes the claimed cells are odd and steal nothing;
   **BPU=3 steals HALF the even cells** — cell 2 carries plane 3;
   the second attempt's condition 9, completed by the fourth's
   NF-14). A plane whose number exceeds BPU never
   claims its cell, **and BPU=111 claims nothing at all — CC-14's
   explicit gate, ahead of the `plane <= BPU` test** (clamp-to-6
   weighed and rejected: it invents a seventh-plane rule the
   sources refuse). *[Amendment A2 (R0556), RATIFIED 2026-11-08: BPU=111 now claims nothing only in hires; in lores it claims the cells of BPU=4 (planes 5 and 6 claim nothing) — CC-14 rewritten; see A2.2 item 1. Clamp-to-6 stays rejected (A2.6).]* **The unit anchor is a labelled INFERENCE, and the units are
   8 CCK lores / 4 CCK HIRES** (rev 2's 8-in-both failed spans ≡ 4
   mod 8): derived from F-BP2's lead asymmetry — display start
   minus DDFSTRT = 8.5 clocks lores / 4.5 hires, one unit plus half
   a clock in EACH mode, which pins both the unit lengths and the
   anchor (any other phase breaks the relation) — corroborated by
   the `+`/`*` marks on the even cells (parity). The last unit
   starts at the masked-clamped DDFSTOP, **plus one further unit in
   hires only, suppressed past the $D8 clamp** (F-BP9's
   one-word-at-the-limit, mechanical). The design's §4 shows the
   rule against SEVEN cases including hires $3C/$D0 = 39 and the
   AHRM's hires scroll $38/$D4 = 41. **The cross-check (F-BP6,
   DDFSTRT $30) is RUN and INVERTED into constraint SRC-1** (review
   condition 3 of the re-attempt): rev 2's "2-to-1" was a false
   majority — node012B's "one or more" and F-BP9's "some sprites"
   discriminate NOTHING — and under R0395's sixteen-slot region no
   per-sprite assignment can yield "sprite 7 alone" (the extra unit
   claims two whole pairs), so the conflict is the sprite REGION
   BOUNDARY (the phase is ruled out by the lead-asymmetry
   derivation above). **node0089 therefore CONSTRAINS the sprite
   release**: its own region derivation must satisfy "DDFSTRT $30
   disables sprite 7 [alone]" or record the discrepancy against
   hardware evidence — SRC-1's trigger, one that can actually
   fire. **The arbiter change:** the bus's
   denial loop, today parity-only, additionally consults a chipset
   predicate for even slots inside an active fetch window
   (**single-spelled, the third attempt's condition 2**: the TICK,
   having decided this CCK, records its decision in the chipset
   scalar `bpl_claimed`; the header static-inline
   `am_chipset_bitplane_claims(chipset)` READS that fact and
   recomputes nothing — the R0396 one-spelling lesson applied in
   advance, and the ordering is already contracted by `am_bus.h`'s
   own "tested FIRST against the CCK the machine is already at …
   established … by the tick that arrived there": the tick for CCK N
   runs when N is entered, before any eligibility test at N, so the
   arbiter consults a recorded fact, never a prediction). **Cost:**
   one scalar read in the denial loop; the mask test lives in the
   tick where it always was — measured at Gate 4 as the per-CCK
   delta. **The trace
   discriminates** (review condition 13): theft denials land in a
   new `uint16_t steal_wait` from the record's remaining reserved
   half (24 bytes kept); `waits` keeps meaning mis-phase — H-3's
   observable preserved, the R0408 e_wait precedent followed. H-2/H-3 acquire their first real competitor;
   their rows update.

   *[R0565, ADR-0026 Amendment A3, RATIFIED 2026-11-22 (his Q4 a): "suppressed past the $D8 clamp" gains "**except at a clamped stop of $D8**, where it is fetched" (node0072's formula, 44 at $30/$D8, 50 at $18/$D8); node0085's "only one word ... at this limit" is the dissent, R-DDF-D8.]*

4. **The threaded storage path — this release's A5.** The fetch
   must READ chip storage from inside the per-CCK tick, and the
   no-pointer constraint (ADR-0022 D2: nothing in `am_chipset_t`
   may break memcmp determinism) forbids a stored back-pointer,
   while ADR-0015's structural rules forbid `Memory → Bus → Chipset
   → Memory` cycles through stored wiring. **Decision: the storage
   view is threaded as a CALL ARGUMENT, never stored** — the
   beam-read pattern, applied downward: **all FOUR public bus entry points** gain a `struct am_memory
   *storage` parameter — `am_bus_cpu_cycle`, `am_bus_elapse`,
   `am_bus_settle`, `am_bus_instruction_boundary` (rev 1 missed the
   last two; unthreaded they would leave the fetch dark through
   every boundary remainder and end-of-instruction settle — a
   program-content-correlated fidelity hole, and a contradiction of
   ADR-0015 D5(iii)). Callers: memory's accessors pass themselves;
   **`am_machine.c`'s EIGHT sites** — settle ×4 (303/362/442/464),
   boundary ×3 (168/322/477), and **`am_bus_elapse(&bus, 1u)` at
   line 340, the STOPPED-CPU clause** (rev 2 missed it; left NULL,
   bitplane DMA would go dark for the whole of every STOP — a
   guest-code-correlated hole) — pass their own memory;
   `enter_one_cck` passes it to `am_chipset_tick`,
   and the tick's fetch uses the UNTIMED storage sextet
   (`am_memory_storage_read16`) — which is exactly what **ADR-0015
   Decision 3 / Alternative A3** built it for (rev 1 mis-attributed
   this to D13, which is the bus-discipline Gate obligation): "DMA
   participants" consuming no bus slot and no machine time of their
   own (the slot IS the time; the grid already charges it). Two
   facts the design writes down in the R0406 structural style:
   **the fetch is overlay-blind** (the sextet never consults OVL —
   correct for a DMA participant: the overlay is a
   processor-address-space decode property) and **re-entrancy is
   safe by argument** (const accessor, chip[] only, ADR-0015 D2's
   ordering).

   > **AMENDED by ADR-0031 (2026-08-28, Francesco's option (A) in
   > writing):** the threaded storage view is NO LONGER CONST —
   > R0416's disk read DMA is the model's first memory-WRITING
   > channel, and the view threads as `struct am_memory *` through
   > the FOURTEEN-signature cascade ADR-0031 D9 enumerates. The
   > read-only property this paragraph argued from becomes a
   > DISCIPLINE, not a type: every engine except the disk write
   > path still only reads (the bus-discipline check's
   > storage-sextet rule enforces the spelling), and the
   > re-entrancy argument is RE-MADE in ADR-0031 D9 — a storage
   > write decodes only through `resolve_cycle`, which is
   > bus-blind, chipset-blind and overlay-blind (ADR-0016 U10),
   > WHICH IS WHY it cannot re-enter (no chipset dispatch, no
   > derive); its one writer is `dsk_tick`, the cascade is the
   > FOURTEEN signatures ADR-0031 D9 enumerates, and the masked
   > pointer (bits 18:1) lands inside chip RAM infallibly.

   `check_bus_discipline.sh`'s am_cpu-side
   guard is unaffected (the CPU still never touches storage
   accessors); a NULL storage view (bench chipset alone) fetches
   nothing — the bench posture, stated.

5. **Silences and conventions, numbered:** **CC-14** — BPU=111
   ("Value not used", F-BP4: what hardware does is unstated) fetches
   nothing, like BPU=000; discharge: hardware evidence; owner: the
   milestone release flow; register row added. *[Amendment A2 (R0556): CC-14 rewritten — lores BPU=111 fetches four planes, hires nothing; trigger restated in A2.3.]* **The hardware clamp is SOURCED, and modelled** (F-BP9 — rev 1's
   CC-15 declared a silence the sources do not have): DDFSTRT
   clamps to ≥ $18, DDFSTOP to ≤ $D8, the $D8 hires block fetches
   one word (all three node0085's own sentences). The clamp is also
   what BOUNDS the bus's denial loop: a clamped window always
   leaves hpos 0..$17's even slots CPU-eligible — no register write
   can starve the CPU for a whole line (an acceptance test asserts
   it). **CC-15, re-scoped** to the genuine residue: a window
   INVERTED after clamping (stop < start) claims nothing; discharge:
   hardware evidence; owner: the milestone release flow; row added. The
   scroll/sprite-7 collision (F-BP6) is BANKED for the sprite
   release, not modelled (no sprites exist).

6. **LACE and I-6's trigger — partially fired, honestly.** BPLCON0
   arrives, so LACE is stored — but its timing effect (312/313
   frame alternation, the LOF toggle) is an `am_timing` change with
   no display path to observe it, DEFERRED with its own name: the
   **interlace-timing release**, when a consumer exists.

   > **THE DEFERRAL FIRES at R0431 (ADR-0040), 2026-09-04.** The
   > interlace-timing release is R0431, and the consumer this Decision
   > waited for exists twice over: the Display Representation (R0427)
   > publishes the 313th line, and Commodore's own hires_playfield.asm —
   > already running in R0427's harness — reads LOF and branches on it.
   > LACE stops being stored-and-not-consumed: it is published to the
   > master clock once per colour clock, on a change, and consulted at
   > the field wrap. I-6 is discharged there (its value survives as the
   > flop's reset value); the I-6 row this Decision added closes at
   > R0431's Gate 5. LPEN's own deferral is untouched — no light-pen
   > device has entered scope. I-6 (LOF=0)
   therefore stands; **an I-6 register row is ADDED** (none exists —
   rev 2's "re-anchors" was in error) pointing at the
   interlace-timing release, with this release recorded as the
   carrier's arrival — the verbatim row text is in Consequences. LPEN likewise stored. **The light-pen latch, disposed the way I-6
   is** (the fourth attempt's NF-7 — ADR-0025 anchored its
   discharge here and a parenthesis is not a disposition): the
   latch's trigger device does not exist in the reference
   configuration and NO release in the current Roadmap scope brings
   one — deferral with a named trigger that is a SCOPE EVENT, not a
   release: "a light-pen input device entering scope (a Roadmap
   revision)"; owner: Francesco (scope is his); **verbatim row**:
   "Light-pen latch (VPOSR freeze under BPLCON0 LPEN, F-AG10/15) |
   deferred — no pen device exists in the reference configuration;
   LPEN stored, reset-0 sourced | trigger: a light-pen device
   entering Roadmap scope; owner: Francesco |". ADR-0025's
   "fires at the bitplane-DMA release" anchor is hereby amended for
   this one trigger (§24.2-style, declared): the CARRIER fired
   here; the latch awaits its device.

7. **Scope boundary:** no Denise (no pixels, no BPLCON1/2, no
   colors); no sprites (their windows, their slots, the F-BP6
   collision — banked); no Copper (next component); no interlace
   timing (D6). The horizontal DIW half and the stored-not-consumed
   BPLCON0 bits are Denise's dowry, listed.

   > **Annotated in place by R0427 (ADR-0037):** this scope boundary
   > CLOSES for the playfield. R0427 adds the pixels, BPLCON1/2 and the
   > thirty-two colour registers, and spends the dowry as the D1
   > annotation above records. Still open after it: sprite video and
   > priority (R0428), collisions (R0429) and interlace timing (its own
   > release) — so D6's LACE/I-6 deferral is untouched.
   >
   > **Annotated again by R0429 (ADR-0039), 2026-09-04:** collisions
   > are done. Of the three named above only INTERLACE TIMING remains,
   > and D6's LACE/I-6 deferral is still untouched. (F-BP6's
   > "collision" is the DMA-SLOT one — BPLCON1 scroll against sprite 7
   > — and is unrelated to CLXDAT.)

## Alternatives considered

- **(A) A stored storage pointer in `am_chipset_t`.** Rejected: one
  pointer breaks EIGHT memcmp determinism suites by construction
  (ADR-0022 D2's stated constraint) — the exact hazard the
  no-pointer rule exists for.
- **(B) Execute fetches at machine-step granularity (batch per
  step).** Rejected: slot theft must interleave with the CPU's own
  denial loop per CCK or H-2/H-3's observables are fiction; a batch
  model cannot produce the mid-instruction wait patterns the bus
  trace exists to record.
- **(C) The bus stores a memory pointer.** Rejected: creates the
  stored `Memory → Bus → Memory` cycle ADR-0015's rules ban;
  threading the argument gives the same reach with every edge
  visible at every call site.
- **(D) Claim BPLCON1/2 now (store-only).** Rejected (§6.5): Denise
  decides their semantics; a stored-but-meaningless register invites
  the machinery-pretending-to-work smell ADR-0025 D3 avoided.
- **(E) Model the DDF slot map as data (a per-cck table) instead of
  the unit-pattern formula.** Rejected: the pattern IS the source's
  own presentation (the figures' cells); a 227-entry table would be
  derived from the formula anyway and hides the phase anchor.
- **(F) A separate `am_chipset_agnus_write` entry point for the 25
  new selects.** Rejected (review condition 10): two write entry
  points for one window force the router to know chip internals —
  the §14.2 leak the CIA shape avoided. Chosen: the shared switch
  gains a DIRECT-REGISTER class band; the SET/CLR protocol and its
  derive-at-tail remain the three interrupt-family registers' own
  (direct-register cases return before the tail; stated in the switch).

## Consequences

- The bus API changes shape (`am_bus_cpu_cycle`/`am_bus_elapse`
  gain the storage argument): every caller updates in one pass —
  memory's accessors, the machine, and every test that drives the
  bus directly (the sweep enumerates them at Gate 3; the argument
  is threaded, so no test's semantics move EXCEPT the one Amends
  names — `test_bus_trace.c`'s `reserved` assertion — only
  signatures).
- The per-CCK tick gains the fetch engine behind the one-AND gate;
  the idle cost is measured at Gate 4 as a per-CCK delta (the
  R0408 shape); the infallibility rule holds (storage reads on a
  validated view cannot fail; a NULL view fetches nothing).
- `am_chipset_t` gains scalars only: `bplcon0`, six pointers, two
  modulos, `ddfstrt/ddfstop`, `diwstrt/diwstop`, six `bpl_dat`,
  and the per-line fetch bookkeeping — all memcmp-safe.
- CC-13's row DISCHARGES its trigger clause (the enables now gate a
  real engine; the reset-0 value now has its observable); H-2/H-3
  rows update (first real competitor exists); the I-6 row is ADDED
  (D6); CC-14/CC-15/**CC-16**/SRC-1 and the overlap row are added
  at ratification, per the standing residual-registration rule.
  **CC-16's verbatim row**: "CC-16 (HIRES with BPU=5/6 — unsourced
  hardware territory) | the model fetches and advances planes 1-4
  only (the hires pattern's own cells; a bare plane≤BPU would drift
  planes 5-6's pointers without one fetch) | trigger: hardware
  evidence; owner: the milestone release flow".
- **EIGHT** files define `machine_state_equal` (the count
  `am_chipset.c:192` already carries with its drift history —
  review condition 7): memcmp covers the new chipset scalars free;
  no new pointers, no wiring change beyond the threaded arguments
  (not stored, no predicate needed). **`am_chipset_reset` gains an
  explicit zeroing line for EVERY new scalar** (it cannot memset —
  `initialized` survives; one omission is a non-deterministic
  machine after a RESET instruction; review condition 14).
- **State-file rows, verbatim at ratification** (review condition
  11): an **I-6 row addition** (not a re-anchor — no row exists):
  "I-6 (LOF=0) | open; carrier BPLCON0 arrived at R0410, LACE
  stored-not-consumed | trigger: the interlace-timing release
  (impact until then: interlaced software sees a permanently-short
  frame and no LOF toggle); owner: the milestone release flow"; an
  **I-7 disposition row**: "I-7 (BBUSY/BZERO=0) | sourced at R0409
  | trigger: the blitter release re-derives; owner: ditto";
  **CC-14**: "BPU=111 fetches nothing (clamp-to-6 weighed and
  rejected: inventing a seventh-plane rule the sources refuse) |
  trigger: hardware evidence; owner: ditto" *[Amendment A2 (R0556): this row is rewritten as A2.3's CC-14 row at the freeze]*; **CC-15 (re-scoped)**:
  "windows inverted AFTER the hardware clamp claim nothing |
  trigger: hardware evidence; owner: ditto"; **SRC-1** (renumbered out of the
  registered DS-n simplification namespace — R0400's convention):
  "the DDFSTRT-$30 fetch/sprite discrepancy: figures+grid make the
  extra unit claim two whole sprite pairs, node0089 says sprite 7
  alone — node0089 CONSTRAINS the sprite release's region
  derivation | trigger: that derivation, or hardware evidence;
  owner: the milestone release flow"; **H-2/H-3 rows** append:
  "first real competitor exists since R0410 (bitplane theft); the
  trace discriminates steal_wait from waits"; **the overlap row,
  verbatim**: "Fetch-vs-fixed-grid overlap | bitplane DMA takes
  precedence over sprite DMA (F-BP12, sourced); modelled the moment
  both requesters exist | trigger: the sprite release; owner:
  ditto". **Scheduled correction** (the SECOND attempt's condition 8): the I-6
  discharge sentence inside `src/machine/am_chipset.c` ("at the
  bitplane-DMA release") goes stale the moment R0410 lands — Gate 3
  rewords it to the interlace-timing release, named here so the
  edit is contracted, not incidental.
- **DS-2's transferred trigger FIRES here, and is disposed** (the
  third attempt's condition 7): ADR-0015 D12 deferred the TAS
  locked-bus-cycle question "until a DMA participant exists" — R0410
  creates the first one. Disposition: **no lock is modelled, as a
  documented platform property rather than a gap** — this release's
  own quoted source is the very sentence (node012B: the indivisible
  RMW cycle "will not fit into a DMA memory access slot"), the third
  independent statement after F-CC4 and F-AG6 that the Amiga
  architecture disowns TAS. **DS-2's row text, verbatim** (the fourth attempt — the two files'
  rows differ in shape): in `CUSTOM_CHIPSET_MILESTONE_STATE.md`:
  "| **DS-2** (TAS lock) | **disposed at R0410**: the first DMA
  participant exists, the ADR-0015 D12 trigger fired; resolved as
  no-lock-by-platform-doctrine (third independent TAS source —
  node012B: the indivisible RMW 'will not fit into a DMA memory
  access slot') | residue: TAS's RMW timing against slot theft —
  the bus-trace/blitter evidence track |".
  `CORRECTNESS_CAMPAIGN_STATE.md` is CLOSED HISTORY and gets NO
  edit — stated so nobody 'helpfully' edits it.
- No oracle covers bitplane DMA; purpose-built tests assert the
  slot map (both resolutions, both parities, the >4-plane theft),
  pointer/modulo arithmetic, per-slot enable semantics, the
  vertical gate, BPLxDAT contents, CPU wait patterns through the
  trace, and determinism.

## Future implications

- Denise consumes BPLxDAT/BPLCON1/2 and the horizontal DIW; the
  Copper writes these registers mid-frame (its MOVE targets); the
  sprite release confronts F-BP6's collision; the interlace-timing
  release discharges D6's deferral and I-6.

  > **Annotated by R0429 (ADR-0039), 2026-09-04:** the first two
  > clauses are discharged (R0427, R0428, R0429); F-BP6's DMA-SLOT
  > collision is a different subject from CLXDAT's and this line's
  > mention of it is not about R0429; interlace timing stands open.
- The blitter joins the arbiter as the first DISCRETIONARY
  competitor (ADR-0025's reading), against the priority order
  F-AG1 fixes.

## Amendment A1 (R0465) — the fetch stop: DDFSTOP is rounded up to the DDFSTRT-anchored 8-CCK block

- **Status:** **RATIFIED by Francesco, 2026-09-17** (*"Ratifico A1 rev 5"*),
  **revision 5**. Four blind Gate 2 attempts over five revisions; the fourth
  returned PASS WITH CONDITIONS with **no blockers** and recommended against a
  fifth. **The rule was independently confirmed four times, by four blind
  reviewers, each re-deriving it from scratch rather than inheriting.** What
  Francesco ratified is A1.8's five points: the rounding clause, hires `$3C/$D0`
  = 40 with its source relabelled to **I-8**, the declared cost of
  `min(BPU, 4)` claimed colour clocks (+2 at Kickstart's own BPU 2, lores
  unchanged everywhere), the disclosed dissent **in two classes** — 49 windows at
  one word through F-BP9's untouched clause, 24 at two words through this
  amendment's own `$D8` guard — and the explicit reopening of R0410's attempt-2
  NF-1. **Gate 1 next.** *(Original status line, for the record: PROPOSED,
  revision 5, 2026-09-17.)* Drafted after R0465's
  Gate 0 (`releases/R0465_Guest_Raster_Shear/docs/research_gate0.md`), which
  was investigated on the `gate-deep-investigation` subagent and then
  **re-verified in full by the orchestrating session** against the primary
  sources and the code. Ratification Francesco's, because **Decision 3's
  ratified text changes**.

  *(The Gate 2 review history — every attempt, finding and disposition —
  moved to `releases/R0465_Guest_Raster_Shear/docs/adr_history.md` at R0465's Gate 5, per Francesco's standing rule that the
  ratified ADR text stays clean.)*

### A1.1 — Why

The first non-ROM screen this project has ever drawn comes out sheared, and
Workbench 1.3 is never drawn at all (R0462's Gate 4 §7.2 NO-GO). The cause is
in this ADR.

Kickstart 1.3 programs its hires Workbench screen with
`DDFSTRT/DDFSTOP = $3C/$D0`, `BPL1MOD = BPL2MOD = 0`, and 80-byte bitmap rows.
D3's stop rule fetches **39 words — 78 bytes — per plane per line** for that
pair. Measured, over 256 window lines of frame 700:

| quantity | today | with this amendment |
|---|---|---|
| `BPL1PT`/`BPL2PT` advance per line | **+78** on all 256 lines | **+80** on all 256 lines |
| per-line pixel drift | **+16** on 183 of 199 measurable pairs | **0** |
| right edge of content | period 881 = 897 − 16 | 897 |
| frame 700 | unreadable, every line skewed | the AmigaDOS window renders cleanly |
| frame 3,500 | Workbench never drawn | **the Workbench 1.3 screen, correct** |

Evidence: `releases/R0465_Guest_Raster_Shear/docs/evidence/` (`run_lines_f00700.txt`,
`run2_copper_f00700.txt`, `run_f00700.png`, `pat_lines_f00700.txt`,
`pat_f00700.png`, `pat_f03500.png`). The measurement is a **scratch** copy of
`am_chipset.c`, never the repository file
(`releases/R0465_Guest_Raster_Shear/docs/analysis/scratch_patch.txt`).

A modulo of **0** with an **80-byte row** is coherent only if a line consumes
exactly 80 bytes. Forty hires words is that; thirty-nine is not, and the
shortfall is the shear.

### A1.2 — The decision (Decision 3 amended, one sentence)

**Decision 3 today reads:**

> The last unit starts at the masked-clamped DDFSTOP, **plus one further unit
> in hires only, suppressed past the $D8 clamp** (F-BP9's
> one-word-at-the-limit, mechanical). The design's §4 shows the rule against
> SEVEN cases including hires $3C/$D0 = 39 and the AHRM's hires scroll
> $38/$D4 = 41.

**It is replaced by:**

> **In a window still valid after the clamp** (CC-15's inverted case returns
> first and is untouched), the masked-clamped DDFSTOP is first **rounded up to
> the DDFSTRT-anchored 8-CCK block grid** — that is, to
> `masked-clamped DDFSTRT + ⌈(masked-clamped DDFSTOP − masked-clamped DDFSTRT)/8⌉ × 8` —
> **unless the rounded stop would exceed the `$D8` clamp, in which case the
> stop stands unrounded.** The last unit then starts at that rounded stop,
> **plus one further unit in hires only, suppressed past the `$D8` clamp**
> (F-BP9's one-word-at-the-limit, mechanical). **In lores the rounding is
> always a no-op** and the rule is unchanged: `$F8` makes the span a multiple
> of 8 and both clamp bounds are multiples of 8. The design's §4 shows the
> rule against SEVEN cases including hires `$3C/$D0` = **40** and the AHRM's
> hires scroll `$38/$D4` = 41.

> *[R0565, ADR-0026 Amendment A3, RATIFIED 2026-11-22 (his Q4 a): the same exception - at a clamped stop of $D8 the further unit is fetched. A stop of $D4-$D7 that this rounding lands on $D8 keeps the suppression ($38/$D4 = 41).]*

**The equivalence, SHOWN rather than asserted** (Gate 2 attempt 1, C-6).
Revision 1 claimed the session had compared the two spellings "over every legal
window" but committed a checker that implements only the block form, and only
over the masked grid. Both gaps are closed:
`releases/R0465_Guest_Raster_Shear/docs/analysis/rule_equivalence_full_range.py`
implements **all four** spellings — today's rule, Gate 0's block enumeration,
A1.2's adopted sentence read literally, and the scratch patch that produced the
measurement — and sweeps the **full raw register range, 0..255 × 0..255 in both
modes**, not the masked grid, because a grid sweep cannot see a spelling that
mishandles bits the mask discards. Result
(`rule_equivalence_full_range.txt`):

- **0 divergences** between the three proposed spellings, anywhere;
- against today's rule: **11,040** differing raw windows, of which **0 are
  lores**, **0** differ by anything other than +1 word, and **0** have a
  clamped span other than ≡ 4 mod 8;
- the **CC-15 inverted cases** (`$3C/$38` hires, `$40/$38` hires, `$D0/$38`
  lores) read **0 under today's rule and 0 under the amended one**, which is
  what C-1's hazard asked to be demonstrated.

**Why this shape and not an equivalent one.** R0465's Gate 0 first proposed
re-phrasing the whole rule as "the fetch runs in 8-CCK blocks; the last block
is the first block whose start is at or after the stop." The two are
arithmetically identical — the session enumerated blocks under that prose and
compared against the rounding form over **every legal window in both modes**,
and they agree everywhere. The rounding form is adopted instead under §6.5: it
changes **one clause of one sentence** and leaves the 4-CCK hires unit, the
even anchor, the cell tables and the parity argument textually untouched,
where the re-phrasing would have restated all of them and put load-bearing
text at risk for no behavioural difference.

### A1.3 — Why this rule, source by source

**1. The AHRM never prints the discriminating pair.** A complete-corpus sweep
(`LC_ALL=C grep -a` over all 746 cached AHRM nodes) finds **no node printing the
pair**.

> **The first sweep behind that claim was itself defective, and this is the
> corrected one** (Gate 2 attempt 1, C-4; carried into this ADR at attempt 3,
> C3-4, because revision 3 left the discredited version standing here while
> correcting it in the Gate 0 record). The original searched `$3C` and `$D0` and
> found **zero** nodes carrying both — true as a string and **structurally
> incapable of finding a counterexample**, because the AHRM writes its DDF values
> zero-padded (`MOVE.W #$003C,DDFSTRT`). Re-run as `\$0*3C` / `\$0*D0`, **three**
> nodes match — node0072, node0085, node02D1 — and all three were read:
> node0072 pairs `$38/$D0` (lores) with `$3C/$D4` (hires); node0085's Table 3-14
> puts them in different columns; node02D1's `$3C` hits are the HAM fill
> constants `$CF3CF3CF`/`$3CF3CF3C` and its DDF pair is `$38/$D0`. **The
> conclusion holds.**

Sixteen nodes mention DDFSTRT/DDFSTOP and thirty-two mention data fetch (the two
sets overlap rather than nest); all are read or title-dispositioned in R0465's
Gate 0 record, and **none states a stop mechanism beyond the relation below.**

**2. The figure 39 rests on a relation the manual itself falsifies.**
node0072, verbatim:

> `DDFSTRT = DDFSTOP - (8 * (word count - 1)) for low resolution`
> `DDFSTRT = DDFSTOP - (4 * (word count - 2)) for high resolution`

The hires line gives 39 for `$3C/$D0`. But node0085 sets the hardware limits
`$18`/`$D8` and states the hires maximum is **49 words** *"because the
rightmost limit remains ($D8) and only one word is fetched at this limit."*
**The relation gives 50 there.** So on its own printed extreme the formula is
already not the mechanism — the manual corrects it in prose. Extending it to a
pair the manual never prints is an extrapolation, not a transcription.

*[R0565, ADR-0026 Amendment A3, RATIFIED 2026-11-22 (his Q4 a): this point's premise is **set aside at $D8**: A3 follows node0072 there (50 at $18/$D8) and node0085's 49 is the dissent. A1's rule for $3C/$D0 = 40 is not re-decided; its surviving grounds are A1.1 and A1.3.7 (Kickstart's unsheared Workbench, 40 words per line measured), A1.3.1 (the pair is never printed), A1.3.4 (node02CD's arithmetic), A1.3.6 (the emulators, hypothesis grade) and §7.2's rejection of a special case.]*

> **Revision 1 also appealed to this ADR's own history here — *"the rule
> 'failing its own hires anchor (39≠40)' was a blocker the first time the
> numbers were in tension"* — and that appeal is withdrawn** (Gate 2 attempt 1,
> m-2). The first Gate 2's blocker concerned **`$3C/$D4`**, a pair the AHRM
> *does* print and which must be 40; revision 1 of the design produced 39 for
> it (`releases/R0410_Bitplane_DMA/docs/gate2_review_attempt1.md:13-16`, `:28`).
> That is a different window and a different kind of error, and it is **not**
> precedent for changing an unprinted window from 39 to 40. The case here rests
> on §4's sources alone.

**3. Every printed figure survives.** The orchestrating session wrote an
**independent re-derivation** from the two rules' prose —
`releases/R0465_Guest_Raster_Shear/docs/analysis/ddf_rule_check.c`, not copied
from `am_chipset.c` and not copied from the investigation's scratch patch,
with the proposed rule implemented by *enumerating blocks* so that agreement
with the arithmetic shortcut is itself evidence. Result
(`ddf_rule_check_result.txt`):

| case | AHRM figure | today | amended |
|---|---|---|---|
| lores `$38/$D0` (node0072, printed) | 20 | 20 | 20 |
| hires `$3C/$D4` (node0072 + node02CD, printed) | 40 | 40 | 40 |
| lores `$18/$D8` (node0085, printed) | 25 | 25 | 25 |
| hires `$18/$D8` (node0085, printed) | 49 | 49 | 49 *[R0565 A3: AHRM 49 (node0085, the dissent since A3) / 49 / **50**]* |
| lores `$30/$D0` (node0089, **register printed, count DERIVED**) | 21 | 21 | 21 |
| hires `$38/$D4` scroll (node008C, **neither register nor count printed — both DERIVED**) | 41 | 41 | 41 |
| **hires `$3C/$D0`** — **never printed** | 39, *by relation only* | 39 | **40** |

Swept over every legal window in both modes, the rules differ on **552**
windows, and the checker asserts — **with no assertion firing** — that every
one is **hires**, differs by **exactly +1 word**, and has **span ≡ 4 mod 8**.
**No lores window changes anywhere.**

**4. node02CD, the AHRM's own hires listing**, pairs `DDFSTRT $003C` /
`DDFSTOP $00D4` — 40 words, 80 bytes — with a modulo of 80 for an 80-byte row.
The same arithmetic Kickstart relies on with modulo 0.

**5. R0410's attempt-2 NF-1 is reopened explicitly, and one of its arguments
is answered by argument, not by denial.** That review was **BLOCKING** and
rejected an 8-CCK block rule — **correctly**: the rule it was shown rounded the
stop **down**, giving 38 for `$3C/$D0` and 40 for the scroll case that must be
41, contradicting a printed figure. **This amendment rounds up**, and NF-1's
third and fourth arguments survive it untouched: the scroll case still yields
41 (node008C, F-BP13), and F-BP2's 8.5/4.5 lead asymmetry still pins the unit
lengths and the anchor.

NF-1's **first** argument — node0072's relation taken as exact — is
contradicted, and point 2 above is why.

*[R0565, ADR-0026 Amendment A3, RATIFIED 2026-11-22 (his Q4 a): point 2's premise is set aside at $D8 by A3; NF-1's first argument is now answered by A1's surviving grounds, not by node0085.]*

**NF-1's second argument is a real tension with the primary source, it is not
removable, and revision 1 of this amendment misstated it.** NF-1 wrote about
**DDFSTOP**, not DDFSTRT (`releases/R0410_Bitplane_DMA/docs/gate2_review_attempt2.md:84`):
node0092 prints `Bits 7-2 - pixel position H8-H3 (bit H3 only respected in
Hires Mode.)` **twice** — once under DDFSTRT (`:100`) and again under **DDFSTOP**
(`:110`) — and NF-1's point was that quantizing the window to 8 makes DDFSTOP's
H3 bit inert. Revision 1 answered by defending **DDFSTRT's** H3 ("the `$3C`
versus `$38` anchor still matters"), which is the half NF-1 did not raise. That
is corrected here.

**What is actually true.** Under this amendment, at DDFSTRT `$3C` — the AHRM's
own *normal high resolution* start (node0072) and Kickstart's — DDFSTOP's H3
bit stops changing the word count: `$D0` and `$D4` both give 40, where today
they give 39 and 40.

**And it cannot be otherwise.** `$3C/$D4` = 40 is a printed figure (node0072,
node02CD). Keeping DDFSTOP's H3 operative at DDFSTRT `$3C` therefore *forces*
`$3C/$D0` ≠ 40 — which is the shear. The two cannot both be had, and §7.3 puts
Historical Fidelity first: the observed gross outcome is an unsheared Workbench.

**The narrowing this rests on, stated so it can be attacked.** node0092 says
the bit is *respected* — decoded, unlike lores where the mask discards it — and
that is not the same claim as *"it changes the word count"*. This amendment
keeps the bit respected in the mask, where the source puts it; what it does not
do is give it an effect on the count at every start value. That reading is an
interpretation, not a transcription, and it is **folded into I-8** (A1.7) under
the same hardware trigger, rather than left as a silent narrowing.

**6. Hypothesis-grade cross-checks (ADR-0027 A1.6(2)), never code donors.**
WinUAE 5.0.0, pinned commit **`975a167c`**, `custom.cpp`, every anchor read in
that checkout:

- `:1761` — `static const uae_u8 fetchunits[] = { 8,8,8,0, 16,8,8,0, 32,16,8,0 };`
  an **8-CCK fetch unit in OCS lores *and* hires** (fetchmode 0, all three
  resolutions);
- `:1983` — `int starting_last_block_at = (fetch_cycle_at_stop + fetchunit - 1) & ~(fetchunit - 1);`
  **the stop rounded UP to the fetch-unit grid**. **Where it sits, stated rather
  than glossed:** inside `estimate_last_fetch_cycle` (`:1919`, with a second copy
  at `:2093`) — WinUAE's **estimator**, not its authoritative stop path, which is
  the `ddf_stopping` 1→2→`bpl_dma_normal_stop` state machine (`:4782`,
  `:4832-4838`). The estimator encodes the same rule, which is the claim these
  artifacts support; independence of this session's own derivation is not
  something a reader can verify, and A1 elsewhere refuses to presume independence
  between the two emulators.
  **The round-up itself** is the same rule this amendment reaches by another
  route, with `+ lastfetchunit` on the next line as the block that then runs;
- `:1976` — the corresponding expression on the **`start > stop` branch**, under
  WinUAE's own comment *"weird case handling"*. That branch first replaces `stop`
  with `hard_ddf_stop` (`:1973-1974`) rather than claiming nothing, which is where
  **WinUAE and CC-15 disagree**; and its operand is `stop`, not
  `fetch_cycle_at_stop`, so it is not literally the same expression;
- `:1864` — `#define HARD_DDF_STOP 0xd8`, the same clamp F-BP9 gives.

> **§6.4 correction, Gate 2 attempt 1 B-2.** Revision 1 cited `:9310-9350`,
> `:9455-9490` and a "summary formula at `:10437`". **Those anchors are not in
> the pinned commit** — in `975a167c` line 10437 is empty and `:9300-9360` is
> blitter register handling. They belong to the *other* local checkout,
> `d9a702b5`, where `:10437` computes `l->bpllen`, a stored-bitplane-data
> length inside `LINETYPE_BPL`, and not the engine's stop rule at all. A
> citation that does not carry its claim at the cited place is blocking in this
> project regardless of whether the substance survives; **here the substance
> does survive**, and the anchors above are its correct form.

vAmiga (`db1d4e5a`, `Core/Components/Agnus/Sequencer/SequencerBpl.cpp`):
`SIG_BPHSTOP` sets `stopreq`; at a fetch-unit boundary `stopreq → lastFu`, and
the next boundary clears `bprun` — the same "first unit starting at or after
the stop is the last" rule, with `fetchUnitSize = 1` (8 CCK) for OCS in every
resolution. **Independence is not presumed: this is one shared rule seen
twice**, and it is cited as a hypothesis, not as authority.

**Dissent, recorded rather than smoothed — and it is a CLASS, not one pair**
(Gate 2 attempt 2, C2-2; revision 2 understated it). Read literally, WinUAE's
round-up plus `lastfetchunit` gives **50** at hires `$18/$D8`, where the AHRM
prints 49 — and, by the same mechanism, **42** at the AHRM's hires scroll pair
`$38/$D4`, where the amendment keeps **41**. `$38/$D4` is the very case A1.3.5
cites to show NF-1's third argument survives, so the understatement mattered.

**There are TWO classes of divergence among valid windows, with different
mechanisms and different sizes**, and revision 3 stated one of them with the
other's mechanism and the other's size. Enumerated over every
legal hires window:

| class | windows | mechanism | divergence |
|---|---|---|---|
| the rounded stop **lands on** `$D8` | **49** — the windows whose **masked start is ≡ 0 mod 8** with stop `$D4` or `$D8`, including `$18/$D8` (49 vs 50) and the AHRM scroll `$38/$D4` (41 vs 42). *(Not every `$xx/$D4`/`$xx/$D8` pair: of the 97 valid ones, 49 are this class, 24 are the next, and 24 do not diverge at all — e.g. `$1C/$D4`, model 48 and emulator 48.)* | **F-BP9's half-block clause, untouched by this amendment**: a block starting at `$D8` fetches only its first half | **1 word** |
| the rounding is **suppressed** because it would pass `$D8` | **24** — every `$xx/$D8` whose masked start is at a non-multiple-of-8 offset, including **`$3C/$D8`**, Kickstart's own DDFSTRT against the hardware-limit stop | **this amendment's own new guard**, *"the stop stands unrounded"* | **2 words** |

**A third divergence exists outside valid windows and is named here rather than
left to the `:1976` bullet:** on an **inverted** window CC-15 claims nothing,
while WinUAE's `start > stop` branch substitutes `hard_ddf_stop` and claims a
window. It is not quantified because CC-15 is a convention this amendment does
not touch and the emulator reading is hypothesis-grade.

The primary source governs at the two figures it gives — 49 at `$18/$D8`
(node0085) and 41 at the scroll pair (node008C-derived) — and the model already
gives both. **The second class is new with this amendment and is disclosed here
rather than discovered later**: it is the price of the `$D8` guard that keeps
Decision 2's `$DB` bound true (A1.7). Neither class propagates into the rule; a
literal emulator reading is a hypothesis-grade cross-check, not authority.

*[R0565, ADR-0026 Amendment A3, RATIFIED 2026-11-22 (his Q4 a): the guard still keeps a ROUNDED stop at or below $D8, but A3's extra unit ends a clamped-$D8 window at $E0, so Decision 2's bound now reads $DF in either mode.]*

**7. Admitted secondary evidence** (Francesco's class of 2026-09-10, **gross
outcome only**): Kickstart 1.3 v34.5 on an A500 draws an unsheared 640-pixel
Workbench. The artifacts are pinned by hash, both **read in place and never
copied** (`releases/R0462_Drive_And_Medium/docs/gate4/kickstart_host_run.md:14-15`):
ROM `ee05862d8102a084…c113ca53`, 262,144 bytes; diskette
`921ccb7e662e0c28…ad6dc4c5`, 901,120 bytes. That may decide exactly one thing
— *a line consumes 40 words* —
which is the thing at issue. Two failure modes were weighed and excluded: a
mis-decoded Copper list (the register values were also read back live from the
model, identical), and a different defect producing the same symptom (one
clause changed and the entire screen becomes correct, glyph shapes and icon
art included).

### A1.4 — Interpretation and its trigger

**I-8 — the fetch stop on windows the AHRM never prints.** The rounding rule
is an **interpretation**, not a transcription: no consulted primary source
states a stop mechanism, and the one relation that yields a number for
`$3C/$D0` is falsified by the same manual at `$18/$D8`. It is adopted because
it is the only candidate that keeps **all six AHRM figures — the four printed and the two derived (A1.3.3)** — and the
observed gross outcome at once.
**Hardware trigger:** a Visual-derived or logic-analyser trace of the BPL1DAT
slots on a hires `$3C/$D0` line. **Owner:** Platform Output.
**If it fires against the rule**, the repair is D3's sentence again and the
seven-case table, and it is a release of its own under §28.3.

*[R0565, ADR-0026 Amendment A3, RATIFIED 2026-11-22 (his Q4 a): "is falsified by the same manual at `$18/$D8`": not since A3 - at $D8 node0072 governs and node0085's 49 is the dissent; I-8 rests on A1's surviving grounds. "All six AHRM figures" becomes five: the sixth, node0085's hires 49, is set aside by A3.]*

`AM_CHIPSET_BPLCON0_LACE` and interlace are **not** involved in this defect,
and neither is the Copper: two claims to the contrary, written when R0465 was
opened, are corrected in that release's document and annotated in R0462's
frozen Gate 4 evidence.

### A1.5 — What it costs, stated in advance

For hires windows with **span ≡ 4 mod 8**, away from the `$D8` clamp:

- **+1 word per plane per line** fetched;
- **+1 claimed colour clock per ACTIVE PLANE per line, up to four** — i.e.
  `min(BPU, 4)`, not a flat 4. **The reason is the cell table, not a loop:**
  `bpl_tick` computes ONE cell and ONE plane per colour clock
  (`src/machine/am_chipset.c:4101-4105`) and sets `bpl_claimed` in that single
  branch (`:4200`); the extra 4-CCK unit offers cells `[4,2,3,1]`
  (`k_bpl_cell_plane_hires`, `:3872`), each claimed iff `plane <= bpu`. So it adds **+1 at BPU 1, +2 at BPU 2,
  +3 at BPU 3, +4 at BPU 4**. **At Kickstart's own BPU = 2 the arbiter sees
  +2.** *(Revision 1 said "4 more colour clocks per line" — that is the
  window's widening, not the claim; Gate 2 attempt 1, C-2.)*
- **Which cells:** **odd cells only at BPU ≤ 2** (slots the CPU never had,
  F-AG3, so no CPU-visible change); **even cells too at BPU 3–4**, where it
  **is** CPU-timing-visible for such windows. This is a real behavioural change
  and is declared here, not left for Gate 4 to discover.

**Nothing changes in lores, in any window** — proved by the sweep in A1.3.3.

The two consumers of `bpl_ddf_window` in the model — the fetch tick
(`am_chipset.c:4097`) and the engine-profile class (`:9562`) — both follow the
rule automatically; neither needs its own change.

**The acceptance suite's own DDF oracle changes too, and revision 1 did not say
so** (Gate 2 attempt 1, B-3). `tests/machine/test_bitplane_dma.c` does **not**
take its expectation from the model — deliberately: *"A test that took its
expectation from `am_chipset.c` would prove nothing"* (`:51`). It transcribes
the rule itself, so changing group 5's figure alone would make group 5 **fail**
against its own oracle. **Five** places move together:

| place | what it is |
|---|---|
| `:270-285` `ddf_units` | the oracle: transcribes today's rule; must transcribe the amended one |
| `:244-254` | the header comment stating the rule the oracle transcribes |
| `:46-51` | the file-level description of why the oracle is independent |
| `:288-297` `ddf_end` | derives from `ddf_units`, and feeds **groups 1 and 3** at `:490` (lores `$38/$D0`) and `:734` (hires `$3C/$D4`) |
| `:949` | group 5's row: `39u` → `40u`, source re-labelled from "F-BP2's own relation" to **I-8** |
| **NEW CASE, owed to Gate 1 and Gate 3** | **a HIRES inverted-window case for CC-15.** The existing one is **lores** — `:1456-1466` uses `default_setup`, which sets `hires = 0` (`:385`) — where the rounding is a provable no-op. The inverted window is the one hazard this amendment creates (C-1), and it would otherwise ship with no regression guard |

Groups 1 and 3 use windows whose figures do not move, so their *values* are
unchanged — but the oracle must be corrected coherently, not left half-amended.

**Measurement comparability, declared** (Gate 2 attempt 1, m-4). At BPU 2 the
Kickstart workload gains about **512 fetches per frame** (2 planes × 256 window
lines), so any reading taken on that workload before this change is **not
comparable** with one taken after, under the identical-workload rule. The
**RTF-3 measurement stage is unaffected — evidenced at the artifact that must
satisfy it.** The measured guests are not in `src/hal/` (revision 2 swept there,
which proves nothing): they are `tests/execution/busy.c:191-192` and
`busy_real.c:182-183`, cross-compiled into the image. Both program
`DDFSTRT $0038 / DDFSTOP $00D0` — span 152 ≡ **0** mod 8, outside the class this
amendment touches — and `busy_real.c:186` sets `BPLCON0 = $1200`, **with no HIRES
bit**. Untouched twice over.

### A1.6 — Alternatives considered (§7.5)

| # | alternative | why rejected |
|---|---|---|
| A | **Keep 39; the defect is elsewhere** (Denise, Copper, HAL sink, modulo) | Refuted by measurement, not by argument: the pointer advance is **+78 in the model's own per-line state**, before any display code; the host instrument assembles the frame itself; the Copper's MOVEs all land; modulo 0 is added once per line. Changing the stop alone makes the whole screen correct |
| B | **Special-case Kickstart's `$3C/$D0`** | A compatibility hack of exactly the kind §7.2 forbids. Rejected outright |
| C | **Adopt node0072's relation literally everywhere** (`(stop−strt)/4 + 2`) | Gives **50** at `$18/$D8`, contradicting node0085's printed **49** and the AHRM's own prose. It is the relation's falsification that opens this question; adopting it wholesale would close it the wrong way *[R0565 A3: at $D8 A3 now adopts exactly that 50. Alternative C stays rejected everywhere else, on the surviving reason: the relation taken literally gives 39 at $3C/$D0, which shears Kickstart's Workbench (A1.1, A1.3.7)]* |
| D | **Round the stop *down* to the block grid** (the rule R0410's NF-1 rejected) | Gives **38** for `$3C/$D0` and **40** for the AHRM scroll case that must be **41**. NF-1 was right; this is why the amendment rounds up and says so |
| E | **Re-phrase D3 wholesale as an 8-CCK block rule** (Gate 0's first form) | Arithmetically identical — verified over every legal window — but restates the 4-CCK unit, the even anchor, the cell tables and the parity argument for no behavioural gain. Rejected under §6.5, smallest correct change |
| F | **Treat it as a display-path convention** rather than a fetch change | The quantity that is wrong is a **fetch** quantity — the pointer advance — and it is wrong in the model's state. A display convention could hide the symptom without correcting the fetch, and would be Magic under §7.2 |

### A1.6b — Future implications (§7.5)

Added at Gate 2 attempt 1's m-3: revision 1 carried no such element.

- **The sprite release inherits a sharper constraint.** SRC-1 already binds it
  to reproduce node0089's *"DDFSTRT $30 disables sprite 7"* or record the
  discrepancy. This amendment does not move SRC-1 — `$30/$D0` is lores and lores
  is untouched — but it fixes the fetch window's right edge one unit further out
  for a whole class of hires windows, so the sprite region's own derivation must
  be checked against the amended edge, not the current one.
- **The blitter and the CPU see a slightly narrower slot budget** on hires
  windows with span ≡ 4 mod 8 at BPU 3–4, per A1.5. Any future arbitration work
  that benchmarks against pre-amendment readings must re-take them.
- **The interlace release is unaffected** and this is worth stating, because the
  release that opened R0465 wrongly believed interlace was involved: LACE is bit
  2 of BPLCON0 and the screen at issue never sets it.
- **I-8's hardware trigger is the first in this ADR that a Visual-derived bus
  trace could actually fire.** SRC-1's trigger needs a sprite-region derivation
  this project has not written; I-8's needs one hires line's BPL1DAT slots. If
  the Visual68000 track (Francesco's stated end goal for the CPU) ever produces
  chipset traces, this is the cheapest thing to check with them.

### A1.7 — Register

| id | what | trigger | owner |
|---|---|---|---|
| **I-8** (fetch stop on unprinted windows) | open; the rounding rule is an interpretation — no primary source states a stop mechanism, and node0072's relation is falsified by node0085 | a Visual-derived or logic-analyser trace of BPL1DAT slots on a hires `$3C/$D0` line contradicting 40 words | Platform Output *[R0565 A3: "node0072's relation is falsified by node0085": not since A3 - at $D8 node0072 governs and node0085's 49 is the dissent; I-8 rests on A1's surviving grounds]* |
| **I-8 dissent A** (rounded stop lands on `$D8`) | recorded, not open: **49 hires windows**, where F-BP9's half-block clause — **untouched by this amendment** — fetches one word and a literal emulator reading fetches two. Includes `$18/$D8` (model 49, AHRM 49, emulators 50) and the scroll `$38/$D4` (41 / 41 / 42) | a Visual-derived or logic-analyser trace of BPL1DAT slots on any window whose rounded stop lands on `$D8` | Platform Output *[R0565 A3: 25 of the 49 are resolved by A3 (every window whose clamped stop is $D8 itself, $18/$D8 among them: 50, now equal to the emulators); 24 remain one word short of the emulators (stops $D4-$D7 rounded to $D8, e.g. $38/$D4: 41 / 41 / 42), outside Q4's scope]* |
| **I-8 dissent B** (rounding suppressed by the `$D8` guard) | recorded, not open, and **new with this amendment**: **24 hires windows**, every `$xx/$D8` whose masked start sits at a non-multiple-of-8 offset — including **`$3C/$D8`** (model 40, emulators 42) — where this amendment's own *"stands unrounded"* guard keeps two words fewer. The guard is what keeps Decision 2's `$DB` bound true, so the divergence is its declared price | the same trace, on `$3C/$D8` against `$3C/$D4` | Platform Output *[R0565 A3: survives at one word - $3C/$D8 is 41 under A3 (node0072's figure) against the emulators' 42]* |
| **I-8 narrowing** (DDFSTOP's H3 at DDFSTRT `$3C`) | open; node0092 prints the H3 clause for DDFSTOP as well as DDFSTRT, and under this rule DDFSTOP's H3 stops changing the word count at `$3C`. The narrowing taken is *respected in the mask* ≠ *changes the count* (A1.3.5), and it is not removable: `$3C/$D4` = 40 is printed, so keeping H3 operative at `$3C` forces `$3C/$D0` ≠ 40 | the same trace, comparing hires `$3C/$D0` against `$3C/$D4` | Platform Output |

**Where these rows go:** the **active** milestone register —
`PLATFORM_INPUT_MILESTONE_STATE.md`, "Register — the rows this milestone owns".
Not `CUSTOM_CHIPSET_MILESTONE_STATE.md` or `HISTORICAL_BOOT_MILESTONE_STATE.md`,
which hold CC-14/CC-15/CC-16/SRC-1 today and are closed history (Gate 2 attempt
1, C-7).

**CC-14, CC-15, CC-16 and SRC-1 are untouched** and keep their existing rows.

**A property of D2 the `$D8` guard keeps true, noted because it is load-bearing
and revision 1 did not say it.** Because the rounding is suppressed when it
would pass `$D8`, `last ≤ $D8` and therefore `end = last + 4 ≤ $DC` always — so
Decision 2's bound, that the `$D8` clamp ends every window by `$DB` in hires,
and its defensive line-wrap backstop both stay true. Without that guard the
window would reach `$E0` and D2's bound would silently become false.

*[R0565, ADR-0026 Amendment A3, RATIFIED 2026-11-22 (his Q4 a): the guard still keeps a rounded stop at or below $D8; A3's own extra unit at a clamped stop of $D8 now ends that window at $E0 by decision, and D2's bound is restated as $DF in either mode.]*

### A1.8 — What Francesco is asked to ratify

1. **One sentence of Decision 3 changes**: the masked-clamped DDFSTOP is
   rounded up to the DDFSTRT-anchored 8-CCK block before the existing rule
   runs, unless that would exceed the `$D8` clamp.
2. **One number in the seven-case table changes**: hires `$3C/$D0` is **40**,
   not 39, and its source is re-labelled — it is no longer "F-BP2's own
   relation" but an interpretation, **I-8**, with a hardware trigger.
3. **The declared behavioural change**: hires windows with span ≡ 4 mod 8
   fetch one more word per plane per line and claim **`min(BPU, 4)`** more
   colour clocks — **+2 at Kickstart's own BPU = 2**, and
   **CPU-timing-visible at BPU 3–4**. Lores is unchanged everywhere.
4. **The disclosed dissent, in TWO classes.** (a) On **49** hires windows whose
   rounded stop lands on `$D8` — including `$18/$D8` and the AHRM's own scroll
   `$38/$D4` — a literal emulator reading fetches **one word more** than the
   model, through F-BP9's half-block clause that this amendment **does not
   touch**; the AHRM's own printed 49 and derived 41 agree with the model, not
   with the emulators. (b) On **24** hires windows — every `$xx/$D8` with a
   masked start at a non-multiple-of-8 offset, **including `$3C/$D8`,
   Kickstart's own start against the hardware-limit stop** — the divergence is
   **two words**, and it is **new with this amendment**: the cause is its own
   guard suppressing the rounding at the clamp, which is the price of keeping
   Decision 2's `$DB` bound true. Both are hypothesis-grade cross-checks, not
   authority. *(Revision 3 disclosed one class, with the other's mechanism and
   the wrong size; Gate 2 attempt 3, B3-1.)*

   *[R0565, ADR-0026 Amendment A3, RATIFIED 2026-11-22 (his Q4 a): class (a): 25 of the 49 are resolved (the clamped-$D8 windows), 24 remain; class (b): survives at one word ($3C/$D8: 41 against 42).]*
5. **The reopening of a prior blocking review**: R0410's attempt-2 NF-1
   rejected a *round-down* block rule and was right to; this amendment rounds
   up, keeps every printed figure, and says so in the open.

**What ratification buys:** Workbench 1.3 is drawn — the §7.2 GO that R0462
was frozen owing, and the first time this project renders a guest's own screen
correctly. **What it costs:** a primary-source *relation* is set aside on one
class of window the primary source never prints, on the strength of that
source's own self-correction, an admitted gross outcome, and two
non-independent emulators. If that trade is not one Francesco wants made on
this evidence, the alternative is to leave the shear open until the hardware
trace in I-8's trigger exists.

*[R0565, ADR-0026 Amendment A3, RATIFIED 2026-11-22 (his Q4 a): since A3 the self-correction leg is gone; the trade stands on the gross outcome, the emulators, and the arguments of A1.3.1/A1.3.4; the rule is unchanged.]*

## Amendment A2 (R0556) — BPU = 7 in lores: Agnus fetches four planes, Denise decodes six (CC-14 and C-DN3 re-decided)

*Text as ratified, appended WHOLE to both ADR-0026 and ADR-0037: it was ratified as one text, so it is not split. **This ADR's part is D-A2 item 1 (Agnus fetches as for BPU = 4) and CC-14** (A2's own allocation, G2 N4). The release's copy is `releases/R0556_Spooky_Missing_Pictures/docs/adr_0037_a2_0026_a2.md`. Section numbers A2.n below refer to this amendment. Applied here at R0556's Gate 3 (2026-11-08), headings one level down, with the in-place annotations marked "Amendment A2 (R0556)" that A2.4 item 3 lists. Line citations inside the text (`:NNNN`) are to the files and the code as they stood when the amendment was ratified. The register rows (A2.3) are rewritten at the freeze.*

**Status: RATIFIED by Francesco 2026-11-08, verbatim: *"R0556: R1 a, R2 a, R3 a, R4 a, R5 a, R6 a»"*** (R1 a and R2 a: the rule texts and their §2.3.1 readings as written; R3 a: the dead D stores kept with a comment; R4 a: one patch and one tag; R5 a: Gate 3 on Opus; R6 a: the sitting as proposed). *(Before: DRAFT, Gate 1 revision 2, 2026-11-08.)* It discharges the blind Gate 2's attempt 1 (`docs/gate2_blind_review_1.md`, cited **G2 Bn/Cn/Nn**). **D-A2 item 1 goes to ADR-0026 (A2); items 2-5 go to ADR-0037 (A2)** [G2 N4]. The annotations go into ADR-0039 and ADR-0053.

- **Release:** R0556, a Reference-correcting release, as ADR-0036 A4 (`adr_0036_a4.md`).
- **Evidence:**
  - `docs/research/spooky_town/bpu7_sources.md` (the source record of 2026-11-07);
  - `docs/research/spooky_town/findings.md` F1, F5;
  - `docs/research/r0556_missing_pictures/gate0_findings.md` F3 (the prototype, machine side only [G2 C6]).
- **His words, verbatim:** *"1.si"*, *"2.non lo so"*.
  - **The question "1.si" answered is the session's paraphrase** [G2 C14]. As asked on 2026-11-08: "BPU = 7: accetti le prove indirette (foto ECS, i due emulatori, le demo stesse) come base sufficiente, o preferisci aspettare una prova su un OCS vero?".
  - The rule text below is the session's statement of what F3 tested, confirmed at ratification.

### A2.1 — Why, and what the evidence is

**The conventions:**
- **CC-14** (ADR-0026, R0410): "BPU=111 fetches nothing (clamp-to-6 weighed and rejected: inventing a seventh-plane rule the sources refuse) | trigger: hardware evidence", with the ratified mid-line edge "stops fetching at the next slot" (Status, `0026-bitplane-dma.md:7-9`).
- **C-DN3** (ADR-0037, R0427), BPU = 7 clause: "every plane masked to 0, mirroring CC-14's fetch-side "claims nothing" (D3 step 3, D4) | … a hardware result for BPU = 7".

**The program** (F1, F3, measured). In three stretches where it shows pictures, *Spooky Town* writes:
- `BPLCON0 = $7A00` (lores, BPU = 7, HOMOD, COLOR);
- `BPL5DAT = $7777` and `BPL6DAT = $CCCC`, by the CPU, once per stretch. The third stretch's write is [inferred] from the frames: the trace's last field was not flushed [G2 N3].

That is the HAM control sequence R, G, B, B every four lores pixels (ADR-0037 D4 step 2, ctrl = b6·2 + b5; G2 N6). Aminds draws the stretches black.

**The AHRM, quoted exactly** [G2 C11]:
- node0068 (Table 3-5): "111 Value not used";
- node0022: "BPU =Bitplane use code 000-110 (NONE through 6 inclusive)" and "0 = Extra Half Brite (EHB) if HAM=0 and BPU=6 and DBLPF=0";
- node0092: "extra-half brite ( EHB ) enabled if DBLPF =0 and BPUx =6";
- node008F: "The following bits in BPLCON0 must be set for hold-and-modify mode to be active: … Bits BPU2, BPU1, and BPU0 - bits 14, 13, and 12, are 101 or 110 (five or six bitplanes active)".

These are **conditions stated over the defined range 000-110**. node008F's is necessary, not sufficient. **D-A2 rests on the hypothesis that, in lores, Denise decodes 111 as 110**, under which the stated HAM and EHB conditions hold as for six planes. The one hardware photograph supports it: EHB, whose stated condition is BPU = 6, fires there with BPU = 7.

**The hypothesis-grade evidence** (`bpu7_sources.md` §3-§4; pinned):
- WinUAE `3ce96be0` and vAmiga `f51a6bf9`: one hypothesis, not two, by R0530's ratified framing, "their independence is not established" (`0023-interrupt-backbone.md:458`). In lores BPU = 7, four planes are fetched and six decoded, planes 5 and 6 from BPL5DAT and BPL6DAT, with HAM6 active under HOMOD.
- **A community photograph of a real A500** (vAmigaTS `invplanes1`; an ECS Agnus, Denise unstated): planes 5 and 6 shown from their static registers, EHB active, in lores; nothing in hires. The HAM case is not tested.
- Community write-ups of the shipped "HAM7" trick.

**What the evidence is, stated exactly** [G2 B1, by the same standard as ADR-0036 A4.1]:
- one original-hardware photograph, on an ECS Agnus, of the EHB case;
- one emulator hypothesis;
- the intent of a program of unknown provenance (a modified copy), whose YouTube references may or may not be hardware ("2.non lo so").

This is close to R0551's base (photographs of a real A500) for the EHB case, and weaker for the HAM case. **It is the base he accepted with "1.si", and reconfirmed knowing this statement: *"C-BL21:Confermo;  BPU = 7: Confermo"*** (2026-11-08).

### A2.2 — The decision (the rule text, to be confirmed by him)

**D-A2 — With BPLCON0's BPU = 111 and HIRES = 0 (lores):**
1. **(ADR-0026 A2) Agnus fetches as for BPU = 4.** Planes 1-4 are fetched in their slots. Planes 5 and 6 take no slot, their pointers do not advance, and no modulo is added to them.
2. **(ADR-0037 A2) Denise decodes six planes.** Planes 5 and 6 come from the current BPL5DAT and BPL6DAT latches, **as last written by any writer**: the CPU, the Copper, or the last DMA fetch before BPU became 7 [G2 C10 (b)]. They are loaded into the serializer at each BPL1DAT landing or write, as every plane is (`bpl_dat[6]`, `den_load_words`; node0023). No new data path.
3. **(ADR-0037 A2) HAM and EHB by their six-plane rules:** HAM when HOMOD = 1 and DBLPF = 0; EHB when HOMOD = 0 and DBLPF = 0.
4. **(ADR-0037 A2) With DBLPF = 1** [G2 C10 (a)], dual playfield's rules apply to six planes: playfield 1 from planes 1, 3, 5 and playfield 2 from 2, 4, 6, with planes 5 and 6 static. **A hypothesis**; nothing covers it.
5. **(ADR-0037 A2; ADR-0039 annotated) Collision** [G2 C10 (d)]: under D-A2 planes 5 and 6 are within the shown count, so C-CX6 treats them as present. **A hypothesis, with a test** (A2.4). Whether *Spooky Town* reads `CLXDAT` is not claimed here: revision 1's statement is withdrawn.

**With HIRES = 1, BPU = 111 is unchanged:** nothing is fetched and every plane is masked (the photograph shows nothing).

**Mid-line changes** [G2 C10 (c)] follow the per-slot (Agnus) and per-colour-clock (Denise) decode of the live `bplcon0`. The CC-14 edge is rewritten:
- 6 → 7 in lores stops planes 5 and 6 at the next slot;
- 7 → 6 starts them at the next slot;
- 7 lores → hires stops every plane at the next slot (hires 7 fetches nothing).

All three are pinned by tests and recorded as hypotheses (no source).

**Recorded as hypotheses:**
- OCS = ECS;
- the HAM case (inferred, not observed);
- the DPF case;
- collision;
- the frozen pointers and modulo of planes 5 and 6;
- the mid-line edges.

### A2.3 — Conventions

| row | text |
|---|---|
| CC-14 *(rewritten, ADR-0026 A2, R0556)* | BPU = 111: in lores Agnus fetches four planes (planes 5 and 6: no slot, no increment, no modulo); in hires nothing. Mid-line: 6 → 7 stops 5 and 6 at the next slot, 7 → 6 starts them, 7 lores → hires stops all. Base: his "1.si" (A2.1). **Trigger:** a capture on an OCS Agnus (8370/8371); BPU = 7 in hires seen fetching; planes 5 and 6's pointers or modulo seen to move [G2 C10 (e)] |
| C-DN3 *(BPU = 7 clause rewritten, ADR-0037 A2, R0556)* | BPU = 7: in lores six planes decoded, planes 5 and 6 from their latches (any writer); HAM, EHB and DPF by their six-plane rules; in hires every plane masked. The rest of C-DN3 (HOMOD with HIRES, DBLPF or BPU < 5; plane 6 dropped in the fall-through) is unchanged. **Trigger:** a capture of the HAM case (HOMOD = 1, BPU = 7); any result on an OCS Denise (8362); a DPF capture with BPU = 7 |
| C-CX6 *(annotated, ADR-0039)* | with D-A2, planes 5 and 6 are within the shown count in lores BPU = 7 (a hypothesis) |

The register rows (`CUSTOM_CHIPSET_MILESTONE_STATE.md:596`, `:656`, `:682`) and R-BPU7 (`PLATFORM_INPUT_MILESTONE_STATE.md:234`) are updated at the freeze, and R-BPU7 closes.

### A2.4 — What changes, and the texts amended [G2 C5, C6]

1. **The Reference:** in the one R0556 patch (ADR-0036 A4.4 item 1), tag `frozen-reference-r0556`. **Every site is in `reference/src/machine/am_chipset.c`** (the Reference has no `am_denise.c` [G2 C6]):
   - Agnus: `:4154` (comment), `:4216` (gate), `:4238` (fetch), `:4343` (modulo), `:10103` (`am_ep_bpl_class`);
   - Denise's decode: `:8736` (`den_cpath`), `:8749` (EHB), `:8914` (`shown`);
   - the self-test copies: `:7994` and `:8032` (colour), `:9098` (shift).

   The Reference side has never been built: Gate 3 builds it first.
2. **The machine:**
   - `src/machine/am_chipset.c` `:4069-4070` (comment), `:4131`, `:4153`, `:4241`, `:7603`;
   - `src/machine/am_denise.c` `:1058`, `:1071`, `:1236`, and the self-test copies `:293`, `:331`, `:1420`.
3. **Ratified texts annotated or amended in place:**
   - ADR-0026: Status `:7-9` (CC-14's mid-line clause), `:190-194` ("BPU=111 claims nothing at all"), item 5 `:293`, `:436`;
   - ADR-0037: D3 step 3 `:277-279` (BPU = 7 masks every b_i), D4 step 3 `:450` (EHB "BPU = 6"), the C-DN3 row `:914`;
   - ADR-0053: `:134`, `:188`, `:390` (C-DN3's mask and "¬HOMOD ∧ BPU = 6" restated);
   - ADR-0039: the C-CX6 row `:260`.
4. **Tests, amended where they live:**
   - `tests/machine/test_bitplane_dma.c`: the oracle helper `expected_plane` (`:360-361`); group 8 (`:1319-1332`), both CHECKs, the second asserting `bpl_dat[0]` stays 0;
   - `tests/machine/test_denise_playfield.c` (`:1951-1968`);
   - **new cases:**
     - CPU-written BPL5DAT and BPL6DAT under BPU = 7 lores, for HAM, EHB and DPF;
     - a collision case with planes 5 and 6;
     - the three mid-line edges;
     - hires BPU = 7.
5. **Mutants:**

| mutant | killed by |
|---|---|
| planes 5 and 6 fetched (clamp-to-6) | group 8 rewritten (pointers 5 and 6 frozen; DMA slots) |
| planes 5 and 6 masked | the HAM, EHB and DPF cases |
| hires BPU = 7 fetching | the hires case |
| EHB not enabled at BPU = 7 | the EHB case |
| HAM disabled at BPU = 7 | the HAM case |
| the mid-line 7 → 6 not restarting | the mid-line case |

### A2.5 — Acceptance (Gate 4) [G2 C7 (b), C8, C12, C13]

**Host:**
- README step 6: the three titles regenerated with the patched Reference and compared with `golden/`; then the Oracle, machine against the patched Reference.
- **A host Oracle run on *Spooky Town*** (frames and audio), machine against the patched Reference.
- **Counters per title:** BPLCON0 writes with BPU = 7 (expected 0 on the three titles).

**Board** (one visit, shared with ADR-0036 A4; R0549, R0551 and R0553's precedent):
- ***Spooky Town*, the shipped image — his eye and ear:**
  - the three BPU = 7 stretches (t ≈ 100-110, 155-165, 200-210), against his pictures 4, 5, 6 and 9, and **his ear inside them**;
  - the four LINE scenes (t ≈ 121-127, 136-150, 252-264, 283-296), against his pictures 1, 2, 7 and 8;
  - `ratio`, `throttled` and the core waits read inside the stretches [G2 C12].
- **The three acceptance titles:** F images (his eye), and the H board Oracle on *Capricorn One* and *Workbench 1.3*. The shipped image changes for every title.

**The audio inside the stretches changes** [G2 C13].
- The mechanism, corrected: a four-plane lores fetch uses only slots the 68000 never had (ADR-0026 `:182-183`, F-AG3). The fetch therefore moves the 68000 only indirectly, through the Copper's and the blitter's competition for those slots.
- F3 tagged the mechanism [inferred], and his ear judges it.

**Coupling with R0555** [G2 C12]. R0556 changes *Spooky Town*'s Denise work: six-plane HAM in the stretches; drawn and filled objects in the LINE scenes. R0555's *Spooky Town* readings (K and F) are re-taken on the integrated tree. Recorded in both Release Documents.

### A2.6 — Alternatives

- **Conventions kept:** black stretches.
- **Clamp-to-6 on the fetch:** refused by the photograph.
- **A new ADR:** not needed; two conventions are re-decided in place, as R0549 and R0551 did.

### A2.7 — The §2.3.1 reading, and the cycle-level checks (the ratification line) [G2 B2, C1]

**§2.3.1:** the Reference changes "only to correct a behaviour shown wrong against the Authorized Technical Ground Truth (§4.3.1)". The AHRM defines BPU only over 000-110 and calls 111 "Value not used", so the current rendering (nothing fetched, nothing shown) is not shown wrong by it.
- The reading is **R0551's** (A1.7: photographs of a real A500, hypothesis-grade, admitted by his decision) for the EHB case. It is **weaker** for the HAM, DPF and collision cases, which rest on the program's intent and the emulator hypothesis.
- It is put to him as the ratification line.

**Cycle-level checks (§28.5, §31.4):**
- The remap is read per slot (Agnus) and per colour clock (Denise) from the same clock's `bplcon0`.
- A lores four-plane fetch uses the slots of a BPU = 4 fetch, so the DMA pattern equals a BPU = 4 screen's.
- No new state, and the barrier hash's fields are unchanged (`am_machine.c:1318`).
- On *Spooky Town*, the stretches stop being quiet (`den_pf_quiet` held while nothing was fetched). That is a cost (Denise's work), not a determinism change [G2 C12].

## Amendment A3 (R0565) — in hires, with DDFSTOP at the $D8 limit, the unit after the stop is fetched: node0072's formula (44 words for $30/$D8, 50 for $18/$D8); node0085's "only one word ... at this limit" recorded as dissent (bug D, *Lionheart*)

**Status: IMPLEMENTED and FROZEN 2026-11-22 (R0565)**, by his choice, as received, *"a: congela e unisci (Recommended)"* (without a further boot; merged to `main`; the Frozen Reference corrected by `reference/corrections/R0565_games_corrections.patch`, tag `frozen-reference-r0565`; the shipped image `kernel8-r0565-shipped.img`; `releases/R0565_Games_Corrections/docs/gate5_freeze.txt`), with its addendum D-A3.1 (A3.2); no text of A3 changes at the freeze. **RATIFIED 2026-11-22** by his advance words, as received, *"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"*, within his Q1-Q11, and by his answers of 2026-11-22 to the five points outside them, as received (`releases/R0565_Games_Corrections/docs/gate0/risposte.md`). The ratified text is `releases/R0565_Games_Corrections/docs/gate1/adr_0026_a3.md` at commit `242f8c21` (the Gate 2 rework of attempts 1 and 2; the first ratified text is `eb8c6adf`), reproduced below with its headings demoted one level and nothing else changed. Appended at R0565's Gate 3 (2026-11-22, Opus 5.5). **Paths:** in this text `docs/...` and `specs/...` are under `releases/R0565_Games_Corrections/` unless they name `docs/adr/`.

> **[Annotated by D-A3.1 (A3.2), the addendum to ADR-0026 Amendment A3 (R0565), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); 2026-11-22.]** *A3 has an addendum, D-A3.1 (A3.2), at the end of this ADR: in the new machine D's condition is written in an equivalent form; the rule and the Reference's text are unchanged.*

**Status: RATIFIED 2026-11-22 by his advance words (risposte.md); text at commit 242f8c21.** This is the Gate 2 rework of attempts 1 and 2 (`docs/gate2/blind_review_2.md` C-1; `docs/gate2/response_2.md`); attempt 1 (`docs/gate2/blind_review_1.md`, condition 3; `docs/gate2/response_1.md`), which changes no rule. It completes the annotation list and states which of A1's dissents survive. The first ratified text is `eb8c6adf`. Model: Opus 5.5.

- **His answer, as received (2026-11-22, `docs/gate0/risposte.md`):** Q4 *"a: la formula, 44 (Recommended)"*. As asked (`docs/gate0/domande.md`, Q4): *"a) Seguire la formula anche a $D8 (44/50); la frase di node0085 resta registrata come dissenso, con trigger hardware."* This re-opens a ratified rule (R0410, ADR-0026 D3), which is why it was his decision.
- **Letter, checked.** `grep -n "^## Amendment" docs/adr/0026-bitplane-dma.md` lists A1 (R0465, `:496`) and A2 (R0556, `:973`), so this is **A3**.

### A3.0 - GATE 1 CORRECTS GATE 0's DRAFT, and the correction is the scope of his answer

Gate 0's draft (`docs/gate0/t4_adr_drafts.md`, draft 4) and its scratch patch read *"in hires the unit after the stop is always fetched ... Word counts follow node0072's formula everywhere"*, and it predicted the group-5 case *"$38/$D4 = 41 (unchanged)"*. **Both are wrong**, and Gate 1 measured it (a sweep of all 65,536 raw register pairs in hires, under today's rule, Gate 0's patch and this rule, each compared with node0072's formula: `specs/tools/ddf_sweep.py.txt`, its output `specs/tools/ddf_sweep_output.txt`):
- **The scratch's "always" changes 9,280 raw pairs, of which 480 do not have DDFSTOP at the $D8 limit.** Those are the hires stops of $D4-$D7 whose block rounding (A1, R0465) lands on $D8. Among them is **the AHRM's own hires scroll $38/$D4, which goes from 41 to 42**, along with $30/$D4 (43 -> 44) and $18/$D4 (49 -> 50). In every one of the 480 the result disagrees with node0072's formula, which gives 41, 43 and 49. In fairness to the scratch: on those windows the emulators read one word more as well (ADR-0026 A1.7's "I-8 dissent A", `docs/adr/0026-bitplane-dma.md:916`, $38/$D4 "41 / 41 / 42"). So the scratch followed the emulators there and not the manual, and his Q4 asked for the manual's formula at $D8 only.
- **"The formula everywhere" is not today's rule, and not this one.** A1 (ratified 2026-09-17) already rounds a hires span of 4 mod 8 up to the 8-CCK block, so `$3C/$D0` = **40**, where the formula gives 39 (A1.2, `docs/adr/0026-bitplane-dma.md:550-575`). A3 does not touch A1.

**The rule below is the one Q4 asked:** the formula **at $D8**. It changes **8,800 raw pairs, exactly those whose masked-clamped DDFSTOP is $D8**. Every one gains exactly one word, and on every one the result equals node0072's formula (0 exceptions). Every other pair keeps today's count: A1's rounding, $38/$D4 = 41 and $3C/$D0 = 40. Under the scratch's broader rule *Lionheart* ($30/$D8) and the acceptance set give the same results as under this one: the set has no hires line in either rule's domain (Gate 0 t3: 0 F lines under D), and $30/$D8 is in both.

### A3.1 - Why

*Lionheart*'s trainer lays out 88-byte hires rows (DDFSTRT $30, DDFSTOP $D8, modulo 0): 44 words. The model fetches 43, by D3's "fact 4", *"plus - IN HIRES ONLY - one further unit, suppressed when it would start past the $D8 clamp"* (`reference/src/machine/am_chipset.c:4163-4168`, new `src/machine/am_chipset.c:4187-4192`; ADR-0026 D3 `:199-202`, as amended by A1 `:550-575`). So each row starts one word early and the text is garbled (Gate 0 `t1_titles.md` section 4).

### A3.2 - The decision (Decision 3, as amended by A1, amended by one clause)

> ... The last unit then starts at that rounded stop, **plus one further unit in hires only. That unit is suppressed when it would start past the $D8 clamp, except when the masked-clamped DDFSTOP itself is $D8: then it is fetched.** It starts at $DC, the window ends at $E0, and the hires word count is node0072's `(DDFSTOP - DDFSTRT)/4 + 2` (44 for $30/$D8, 50 for $18/$D8). In lores nothing changes.

Consequences, stated:
- **The suppression still applies after A1's rounding.** A stop of $D4-$D7 whose rounded stop is $D8 keeps the suppression, so $38/$D4 = 41 and $30/$D4 = 43, as today and as the formula gives.
- **The window's last claimed cell moves from $DB to $DF** for a clamped hires stop of $D8. This bound is **ADR-0026 Decision 2's own text**: *"the $D8 clamp ends every window by **$DB in hires (4-CCK unit) and $DF in lores (8-CCK unit), both short of the 227/228-CCK line**"* (`docs/adr/0026-bitplane-dma.md:167-169`). A1 keeps it as "Decision 2's `$DB` bound" (`:788`, `:917`, `:929-933`, `:951-957`). It is restated here as "$DF in either mode, both short of the 227/228-CCK line", and the line-wrap backstop stays defensive and unreachable. [Gate 1's Release Document said this bound lived only in a code comment. That was wrong (Gate 2 condition 3).] A hires unit claims four cells (planes 4, 2, 3, 1 at most), and the line is 227 CCK ($00-$E2), so the cells exist.
- **The 68000's guaranteed slots are untouched.** The denial-loop bound, *"a clamped window always ends by $DF (lores) or $DB (hires), so hpos $00-$17's twelve even slots are CPU-eligible on every line"* (`reference/src/machine/am_chipset.c:4072-4076`, new `:4096-4100`), becomes "ends by $DF in either mode". The argument holds as written: $DF < $E2, and hpos $00-$17 are not reached.
- **The sprite region is unaffected.** Bitplane cells at $DC-$DF are past every sprite slot.

### A3.3 - Sources and weighing (his decision, Q4 a)

**[established] Primary (AHRM), two passages that disagree at the limit only:**
- node0072: *"The relationship between data-fetch start and stop is DDFSTRT = DDFSTOP - (8 * (word count - 1)) for low resolution / DDFSTRT = DDFSTOP - (4 * (word count - 2)) for high resolution"*. This is a general rule between the two registers. At $30/$D8 it gives 44 and at $18/$D8 it gives 50.
- node0085: *"Strictly speaking, the hardware sets a rightmost limit to DDFSTOP of ($D8) and a leftmost limit to DDFSTRT of ($18). This gives a maximum of 25 words fetched in low resolution mode. In high resolution mode the maximum here is 49 words, because the rightmost limit remains ($D8) and only one word is fetched at this limit."* Its Table 3-14 gives hires "max words fetched 49". **The dissent, recorded with its trigger (A3.4).** D3's fact 4 followed it (R0410).
- The two agree everywhere except a hires stop of $D8. The standard hires window $3C/$D4 gives 40 under both.

**Original software (ADR-0036 A1's class, on its terms).** *Lionheart*'s trainer, a released cracktro whose whole content is one hires text screen at $30/$D8, needs 44 words to be readable. Its failure mode, stated: a program can be wrong. But every user would have seen this one screen garbled.

**[hypothesis grade] Cross-check.**
- WinUAE 975a167c `custom.cpp`: HARD_DDF_STOP $D8 (`:1864`); the OCS hard stop at hpos $D7 (`:10325-10335`); the current fetch unit finishes and one more full unit follows (`:4830-4838`, `:2093-2127`). That gives 44 and 50.
- vAmiga 7ae95310 `SequencerBpl.cpp`: the hard stop at $D8 (`:32`), and one last full unit after the stop request (`:208-224`, `:640-647`). That gives 44 and 50.

Neither comments on node0085. The emulators are corroboration only and do not vote (B-iii).

**A1's two recorded dissents under A3** (B-iv; `specs/tools/ddf_dissent_output.txt`, which reproduces A1.7's own counts of 49 and 24):
- **I-8 dissent A** (A1.7, `:916`: the 49 hires windows whose rounded stop lands on $D8, where "a literal emulator reading fetches two"):
  - **25 are resolved by A3**: every window whose clamped stop is $D8 itself, $18/$D8 among them (49 -> 50, now equal to the emulators);
  - **24 remain one word short of the emulators**: the stops of $D4-$D7 that round up to $D8, e.g. $38/$D4 (model 41, AHRM-derived 41, emulators 42). They are not in Q4's scope.
- **I-8 dissent B** (A1.7, `:917`: the 24 hires windows `$xx/$D8` with a start at a non-multiple-of-8 offset, "model 40, emulators 42" at $3C/$D8, where A1's own guard keeps the stop unrounded): **it survives at one word**. Under A3, $3C/$D8 is 41, node0072's figure, against the emulators' 42 (Gate 2 condition 3).

Both rows are annotated with these figures. Neither is re-decided: A1's rounding stands ratified, and his Q4 reopened only the $D8 clause.

**Weighing (B-ii, B-iv).** The formula is the manual's stated relationship, and node0085's exception is one narrative sentence against it, against the program and against both emulators. The exception was a recorded resolution (R0410), so re-deciding it needed new evidence explicitly, and *Lionheart* is that evidence. The decision is his: Q4 a.

### A3.4 - Dissent, recorded (not a convention: a primary passage set aside)

| id | the passage set aside | trigger |
|---|---|---|
| **R-DDF-D8** | node0085's "In high resolution mode the maximum here is 49 words ... only one word is fetched at this limit" and Table 3-14's hires 49 | an original-hardware observation of a hires line at DDFSTRT $18 / DDFSTOP $D8 (49 or 50 words), or of $30/$D8 (43 or 44) |

### A3.5 - What changes, and the texts annotated

- **Code (both trees, `bpl_ddf_window`, Ref `:4188-4245`, new `:4212-4269`).** The function keeps the clamped stop before rounding (a local), and the extra-unit condition becomes "`hires && (stop + unit <= $D8 || clamped_stop == $D8)`". `am_ep_bpl_class` and the second caller (Ref `:10345`) follow by calling it, with no edit of their own.

  > **[Annotated by D-A3.1 (A3.2), the addendum to ADR-0026 Amendment A3 (R0565), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); 2026-11-22.]** *In the new machine the condition is written in D-A3.1's equivalent form, `stop + unit <= $D8 + unit * (clamped_stop == $D8)`; the Frozen Reference keeps the text above. The rule is unchanged: `check_r0565_twins.sh` declares the one substitution and `check_d_addendum_equiv.sh` holds the two texts the same function over every input (2,097,152 cases). The reason is the board compiler's layout of the per-colour-clock function, not behaviour (the addendum below).*

- **Comments annotated in both trees:**
  - fact 4 (Ref `:4163-4168`);
  - the A1 block's "Fact 4 above then runs on that stop, unchanged" (Ref `:4217-4219`);
  - the denial-loop bound "$DB (hires)" (Ref `:4073`, new `:4097`);
  - the group-5 case list "$38/$D4 = 41" (stays true);
  - **(Gate 2 condition 3, the rest of the list)**:
    - the line-wrap backstop's "$DB in hires (4-CCK unit) and $DF in lores" (Ref `:4331`, new `:4354`);
    - "to at most 49 - the run is flushed and the landing" (Ref `:4452`, new `:4475`), which becomes 50;
    - the landing cap's "carries at most (220 - 24)/4 = 49 landings (lores 25)" (`reference/include/aminds/am_chipset.h:2888`, `include/aminds/am_chipset.h:2901`), which becomes 50 hires landings for $18/$D8, ending at $E0;
    - `include/aminds/am_denise.h:21`, `AM_DEN_LAND_CAP 64u /* the fetch-cell bound (49 in a hires line) */`, which becomes 50. **The cap of 64 still covers 50**: no value changes.
- **ADR-0026 annotated in place:**
  - **D2 `:167-169`** (the $DB bound, now "$DF in either mode"); D3 `:199-202` ("suppressed past the $D8 clamp" gains "except at a clamped stop of $D8, A3"); A1.2's replacement sentence `:566-567` (the same).
  - **A1's sections whose argument or register rests on the old 49 at $18/$D8** (B-iv; Gate 2 condition 3), each annotated "A3 (R0565) sets node0085's 49 aside at a clamped stop of $D8 (his Q4 a); A1's rule is not re-decided":
    - A1.3.2 (`:629-640`), which argued from node0085's 49 that node0072 "is already not the mechanism" on its printed extreme. That argument's premise is set aside at $D8. The rounding rule for $3C/$D0 = 40 stands ratified, and **its surviving grounds are named** (Gate 2 attempt 2, C-1):
      - A1.1 and A1.3.7: Kickstart 1.3 draws an unsheared Workbench, and a line consumes 40 words (the measured +78 against +80 advance);
      - A1.3.1: the AHRM never prints the pair $3C/$D0;
      - A1.3.4: node02CD's 80-byte arithmetic;
      - A1.3.6: the two emulators (hypothesis grade);
      - §7.2's rejection of a special case.
      What falls is the manual's self-correction, one of the four legs of the trade A1.8 ratified (`:966-969`). The position that remains is coherent: the model follows the program and the emulators where they agree, at $D8 and at $3C/$D0 alike. But it is a different justification from the one ratified, and A1.8 is annotated to say so;
    - the A1.3.3 table (`:660-668`), whose row hires $18/$D8 reads "49 / 49 / 49" and becomes "AHRM 49 (node0085, the dissent since A3) / 49 / **50**";
    - A1.4's "keeps all six AHRM figures" (`:805-812`), which becomes five, the sixth set aside by A3;
    - A1.7's I-8, dissent A and dissent B rows (`:915-917`), annotated with A3.3's figures;
    - the "property of D2 the $D8 guard keeps true" paragraph (`:929-933`) and `:788`: the guard still keeps a **rounded** stop at or below $D8, but A3's extra unit ends a clamped-$D8 window at $E0, so D2's bound reads "$DF" (above);
    - A1.8 (`:951-957`), the two classes' figures;
    - `:637`, the node0085 quotation: "the dissent since A3";
    - **(Gate 2 attempt 2, C-1)**:
      - A1.3.5 `:689` ("NF-1's first argument - node0072's relation taken as exact - is contradicted, and point 2 above is why"): point 2's premise is set aside at $D8 by A3. NF-1's first argument is now answered by A1's surviving grounds, not by node0085;
      - A1.6 alternative C `:884` ("Gives 50 at $18/$D8, contradicting node0085's printed 49"): at $D8 A3 now adopts exactly that 50. Alternative C stays rejected everywhere else, on the surviving reason: the relation taken literally gives 39 at $3C/$D0, which shears Kickstart's Workbench (A1.1, A1.3.7);
      - the two "falsified" sentences, explicitly: A1.4 `:809` ("is falsified by the same manual at $18/$D8") and A1.7's I-8 row `:915` ("node0072's relation is falsified by node0085"). Each is annotated "not since A3 (R0565): at $D8 node0072 governs and node0085's 49 is the dissent; I-8 rests on A1's surviving grounds";
      - A1.8 `:966-969` (the trade: "a primary-source relation is set aside ... on the strength of that source's own self-correction, an admitted gross outcome, and two non-independent emulators"): annotated "since A3 the self-correction leg is gone; the trade stands on the gross outcome, the emulators, and the arguments of A1.3.1/A1.3.4; the rule is unchanged".
- **State:** none.

### A3.6 - Acceptance

1. *Lionheart*'s trainer text reads cleanly (host, Oracle epsilon = 0). Described in words in the record; no ADF-derived pixels are committed.
2. Host tests (spec section D), hires word counts:

   | window | count |
   |---|---|
   | $3C/$D4 | 40 |
   | $38/$D4 | 41 (Gate 0's patch gave 42: a regression guard) |
   | $3C/$D0 | 40 (A1) |
   | $30/$D4 | 43 |
   | $18/$D4 | 49 |
   | $30/$D8 | **44** (was 43) |
   | $18/$D8 | **50** (was 49) |
   | $1C/$D8 | **49** (was 48) |
   | $3C/$D8 | **41** (was 40) |
   | $30/$FF | **44** (the clamp) |

   Lores is unchanged: $18/$D8 = 25, $38/$D0 = 20.

   The full-range sweep (R0465's `rule_equivalence_full_range.py` precedent) shows 8,800 raw hires pairs differing from today, every one at a clamped stop of $D8, every one by +1 word, equal to node0072's formula, with 0 lores differences. The last claimed cell is $DF for $18/$D8.
3. The existing assertions of the old rule are amended where they live, each annotated "R0565 ADR-0026 A3" (Gate 2 condition 3 completes the list):
   - `tests/machine/test_bitplane_dma.c:1017` (hires $18/$D8 = 49, "the +1 unit at $DC, SUPPRESSED"), which becomes 50;
   - `:1556` (`last == 0x00DBu` and 49 x 4 claims), which becomes $DF and 50 x 4;
   - **the test's own oracle `ddf_units`** (`:304-324`), whose extra-unit test gains A3's clause, so that the oracle and the engine carry the same rule (and `ddf_end`, its companion, likewise);
   - `:1308` (`last == (mode ? 0x00DBu : 0x00DFu)` for the extreme $0000/$FFFF windows, "cannot push the window past $DB"), which becomes $DF in both modes;
   - `:1642-1652` (the "$D8 GUARD" check on hires $3C/$D8: 40 words, `last == 0x00DBu`, the oracle's end $DC, "never $E0"), which becomes 41 words, last $DF and end $E0. The guard itself (A1's rounding suppressed at $D8) is still asserted: the stop stays $D8, unrounded.
4. The acceptance set: **0 F lines differ under D** (Gate 0 t3; re-measured with this rule at Gate 3).

### A3.7 - Alternatives

- **Gate 0's "always fetch the unit after the stop".** Rejected (A3.0): it changes 480 windows his Q4 did not ask about, and breaks the AHRM's own $38/$D4 case.
- **Keep 43/49.** Rejected by his Q4 a.

### A3.8 - Register

- R-DDF-D8 is rowed at the freeze (the dissent and its trigger).
- R-DM-GAMES gains "D corrected".

### A3.9 - What his advance words ratify

His words, as received (2026-11-22, `docs/gate0/risposte.md`, "Advance ratification"): *"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"*. Within their bounds they ratify the following.

This text: node0072's formula at a clamped hires stop of $D8, with node0085 recorded as dissent with its trigger (his Q4 a, *"a: la formula, 44 (Recommended)"*). It is narrower than Gate 0's draft, which he saw, and is exactly the scope Q4 asked (A3.0). It reopens the ratified rule only where Q4 allows, within the bounds' "beyond D".

### Addendum D-A3.1 (A3.2) to Amendment A3 (R0565, Gate 4): in the new machine D's clause is written in an equivalent form

*Reproduced verbatim from `releases/R0565_Games_Corrections/docs/gate4/adr0026_a3_addendum.md`, revision 2 (revision 1 was written in at c0980f98), written into this ADR at R0565's Gate 4 rework (branch `r0565-gate3`), 2026-11-22. Its decision is numbered D-A3.1 in A3.2's sequence; other texts cite it as "D-A3.1 (A3.2)", so that it is read neither as section A3.1 above nor as ADR-0023's D-A3.1. Relative paths in it are under `releases/R0565_Games_Corrections/`.*

**Status: IMPLEMENTED and FROZEN 2026-11-22 (R0565)**, with Amendment A3, by his choice, as received, *"a: congela e unisci (Recommended)"*; the identity of item 7 repeated at the freeze commit and on the commit that landed on `main` (the c3 recipe cmp-identical to the sat `8d83b210...`, whose boot 3 held rule L in all 79 windows); his answer on c2's board Oracle for the t7c machine, as received, "a: vale, un solo avvio (Recommended)"; D-A3.8 item 4 (g)'s base not moved (`releases/R0565_Games_Corrections/docs/gate5_freeze.txt`). *(2026-11-22: this line ended "Not frozen.", true only until the freeze. Fixed, not worked around.)* **Status: RATIFIED by Francesco 2026-11-22**, on the approach, as received: **"a: ratifico (Recommended)"**. Blind Gate 2 attempt 1: BLOCKED on B-1 with conditions C-1..C-4 (`releases/R0565_Games_Corrections/docs/gate4/gate2_d_a3_1_blind_review_1.md`); revision 2 answers it (`gate2_d_a3_1_response_1.md`).

```text
ADR-0026 Amendment A3 - ADDENDUM D-A3.1 (A3.2), REVISION 2 (RATIFIED 2026-11-22)
================================================================================

Status: RATIFIED by Francesco 2026-11-22, on the approach, before this text was written. The question, as the session put it to him:
  "R0565, Spooky Town t=10: ratifichi un'aggiunta in stile D-A3.8? La condizione D si scrive in un modo equivalente (identico su tutti i
   2.097.152 casi), solo nella macchina, mentre la Reference tiene il testo della specifica. Dopo: Gate 2 cieco sul testo, prove sul PC e
   una seduta di 2 avvii (Spooky Town per la regola L, Workbench 1.3 per l'Oracolo)."
His answer, as received: "a: ratifico (Recommended)".
Blind Gate 2, attempt 1 (docs/gate4/gate2_d_a3_1_blind_review_1.md): BLOCKED on B-1 (two text claims), conditions C-1 to C-4, notes
N-1 to N-5; this revision 2 answers it point by point (docs/gate4/gate2_d_a3_1_response_1.md). No src/ change, no new image. Where this text and the question differ, the
question is what he ratified; one difference is declared in item 9 (the sitting: one boot, not two, by the coordinator's plan after boot
2 was already run; it is his to confirm).

Name. ADR-0026 A3 numbers its sections A3.0 to A3.9 and states its one decision, unnumbered, in A3.2 ("The decision"). This addendum is the
first numbered decision in that sequence: D-A3.1. Other texts cite it as "ADR-0026 D-A3.1 (A3.2)", so that it is read neither as A3's
section A3.1 ("Why") nor as ADR-0023's D-A3.1 (R0563). The form is D-A3.8's (ADR-0023 A3, R0563): decision, rationale, evidence, what
stays, the checks, the section 7.2 disclosure, the board obligation.
Model in force: Opus 5.5 (claude-opus-5-5), the gate-new-mechanism-implementation subagent on the coordinator's brief.
Paths are under releases/R0565_Games_Corrections/ unless they start with / or name a top-level directory (docs/adr/, src/, reference/,
tests/).

Revision history:
  - Revision 1 (db70243a / c0980f98, R0565 Gate 4 rework, 2026-11-22): blind Gate 2 attempt 1 BLOCKED on B-1.
  - Revision 2 (this text): B-1 (a) (t7c was not the only text to give x1's block order back; what selected it is the smallest structural
    distance from x1: "Why", item 5, item 10 (D)); B-1 (b) (t7c's residual difference from x1 is mostly its own reshape of the tick, not
    B's: "Why", item 5, item 6); C-1 (the investigation's evidence committed in docs/gate4/evidence_t7c/investigation/ and cited; the
    "21, B's only" figure corrected to the check's 24); C-2 (item 9's outcomes completed); C-3 (item 9: the two differences from D-A3.8
    item 9 stated beside c4's cost, for his answer); C-4 option (a) (item 5: what "there" means in the source comment); N-1, N-2, N-3
    ("Why"); N-5 (item 8: the register row). Evidence paths below are under docs/gate4/evidence_t7c/ ("investigation/" its subfolder).


Why. Boot 1 of the sitting (docs/gate4/sitting_notes.md) read rule L failing on Spooky Town on the c1 F image (eb4cfcf4...): t = 10,
lead_min_us -9,905 us, 29 strict-late fields; every other window held. The investigation (docs/gate4/t10_investigation.md, run by the
gate-deep-investigation subagent on Opus 5.5, host only) found:

  ESTABLISHED
  - The guest's work at t = 5-10 is comparable in the two machines [N-1; revision 1 said "the same"]: 1,755,726 68000 instructions in R0565 against 1,759,749 in the base
    (09482676 against df21fe79, work_count); the disk LED off at colour clock 27,797,867 against 27,804,222. No correction adds emulated
    work at t = 10 (G gives a 313-line field one more line of deadline, counted in colour clocks).
  - D's text causes the re-layout of the per-colour-clock function enter_one_cck.part.0, into which bpl_ddf_window is inlined: base plus D
    alone changes it (2,796 -> 2,768 instructions, 1,813 in changed regions; the sat image 1,827), and R0565 minus D (imgg-nod) is 24
    instructions in changed regions from x1, exactly what base plus B alone (img-pB) reads; A, C, E, F and G alone read 0 (each figure
    check_cck_structure.sh's strict SC1 against x1's ELF, investigation/variants_sc1_vs_x1.txt). [C-1; revision 1 said "21, B's only":
    21 was one side of the investigation's DWARF attribution count (14 regions, 17 / 21 instructions), not the check's figure.] A, C, E, F
    and G change other functions (C the memory accessors and the step loop, E and F the step loop, G the bus functions and
    am_memory_write16). Base plus all seven corrections rebuilds the sat image byte for byte (eb4cfcf4...).
  - D's clause never runs at t = 10 (no BPLEN). What moves is the block order: aud_arc from +0x468 to +0x720, behind cop_tick (+0x480) and
    spr_tick (+0x510) (investigation/block_order_vs_x1.txt, from the attr-* files). The audio arcs run on every colour clock for every
    channel only at AUDxPER = 1 with audio DMA on. Over the WHOLE title (work_count over all 18,500 fields of Spooky Town, field-end
    samples, investigation/wc-t7c-18500.audio.txt) an enabled audio channel has a period under 100 only in fields 313-391, its DMA switched
    off during field 392: the t = 10 stretch. Elsewhere the smallest enabled period is 113. A period set and cleared inside one field would
    not be seen by a field-end sample. [N-3; revision 1 cited a source of 1,000 fields for a claim about the whole title.]
  - In the 56 windows with slack in both boots, R0565 equals or beats x1 (median +66.5 us, better in 34); t = 120 is much better (-468 us,
    3 late, against x1's -4,388 us, 71).
  INFERRED, NOT ESTABLISHED
  - That the re-layout costs the 7.4 ms at t = 10. It is the more likely reading: the loss stays inside the period-1 stretch, there are
    fewer late fields each deeper, and R0563 found the same correlation between this function's layout and t = 10 across seven images.
    A one-off stall of 7.4 ms or more inside a 1.6 s stretch cannot be excluded from one boot (its likelihood is not quantified [N-2; revision 1 repeated the investigation's "a
    few percent", which has no derivation]).
  - Why that layout costs time on the Cortex-A72: unknown (no counter was read; the sources the Manifest authorises say nothing about the
    A72).


D-A3.1 (A3.2): In the new machine, D's clause is written in an equivalent form.
-------------------------------------------------------------------------------

1. The text. In src/machine/am_chipset.c, bpl_ddf_window's extra-unit test, which A3.5 and specs/spec.md section D give as
     if (hires && ((uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX || clamped_stop == AM_CHIPSET_DDF_MAX)) {
   is written in the new machine as
     if (hires && (uint16_t)(stop + w.unit) <= (uint16_t)(AM_CHIPSET_DDF_MAX + (uint16_t)((clamped_stop == AM_CHIPSET_DDF_MAX) * w.unit))) {
   (the investigation's variant t7c, edit-t7c.py, taken literally), with a reason comment above it (item 5). Nothing else in src/ or
   include/ changes. The Frozen Reference keeps the spec's text: reference/ is untouched, and so are the eighth correction's patch,
   MANIFEST.sha256 and the REFGUARD.
   Why the two texts are the same function. At this point stop is at most $D8: the clamp makes it so, and A1's rounding is applied only
   when the rounded stop is at most $D8. If the masked-clamped stop is $D8, the spec's test is true by its second term, and the new test
   reads stop + unit <= $D8 + unit, which is stop <= $D8, also true. Otherwise the new test's right side is $D8 and both read
   stop + unit <= $D8. The sums are at most $D8 + 4 = $DC, so the uint16_t casts never wrap; in lores, hires is 0 and neither test is read.
   This CONTRADICTS, for the new machine, the letter of two ratified texts, and leaves the rule they state unchanged:
   - specs/spec.md:182-186 (section D, "Rule, exactly"), which gives the condition's code word for word;
   - docs/adr/0026-bitplane-dma.md:1213 (A3.5, "Code (both trees, ...)"), which names the condition in the spec's form.
   The rule, A3.2 (docs/adr/0026-bitplane-dma.md:1172), is unchanged: the same windows, in both trees, for every input (item 4).
   And it qualifies spec J item 7 (specs/spec.md:500, the twin texts "statement for statement"): D now has one declared substitution (item 3).

2. The annotations. Each is added BELOW the ratified text it qualifies; no ratified sentence is rewritten or deleted. The form:
   "> **[Annotated by D-A3.1 (A3.2), the addendum to ADR-0026 Amendment A3 (R0565), RATIFIED by Francesco 2026-11-22 ("a: ratifico
   (Recommended)"); 2026-11-22.]** *...*". Line numbers are those of 294e90d0, before any annotation.
   (a) docs/adr/0026-bitplane-dma.md:1213 (A3.5's code bullet): "In the new machine the condition is written in D-A3.1's equivalent form
       (stop + unit <= $D8 + unit * (clamped_stop == $D8)); the Frozen Reference keeps the text above. check_r0565_twins.sh declares the one
       substitution and check_d_addendum_equiv.sh holds the two texts the same function over every input."
   (b) specs/spec.md, after the rule's code block and its sentence (:182-187): the same, with the reason in one line.
   (c) specs/spec.md:500-508 (J item 7): "For D, statement for statement but for one declared substitution (D-A3.1 (A3.2))."
   (d) docs/adr/0026-bitplane-dma.md, below A3's first status paragraph (:1151): a pointer to this addendum at the end of the ADR.

3. The text check. check_r0565_twins.sh (tests/host/) compared D's whole function (bpl_ddf_window, comments included) in the two trees.
   It now compares it with ONE declared, exact substitution, in the manner of R0563's check_ipl_text.sh declared(): D_OLD, the Reference's
   condition line, must occur EXACTLY ONCE in the Reference's function, and D_NEW, the reason comment followed by the new condition line,
   EXACTLY ONCE in the new machine's; with D_OLD replaced by D_NEW, the Reference's function must equal the new machine's character for
   character. So no other statement of the function, and not the comment either, can drift between the trees without failing verify. The
   signature check ("clamped_stop == AM_CHIPSET_DDF_MAX" present in the new machine's function) stays.
   Shown to fail (scratch copies, docs/gate4/t7c_record.md): with the spec's text back in the machine; with one other character of the
   machine's function changed; with one word of the comment changed; and with a wrong clause in the addendum's shape (clamped_stop >= $D4).
   The mutants. mutate_games.py's D-M1 to D-M3 named the spec's text, which the new machine no longer holds. Each now carries one anchor per
   tree, the same mutation of the same rule in that tree's text:
     D-M1  the extra unit always fetched in hires        ref: the spec's condition -> "if (hires) {"; new: the addendum's condition -> the same
     D-M2  D's clause removed                            ref and new: -> "if (hires && (uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX) {"
     D-M3  the clause widened to clamped_stop >= $D4     ref: "|| clamped_stop >= 0x00D4u"; new: "(clamped_stop >= 0x00D4u) * w.unit"
   Each pair is the same function over all 2,097,152 inputs (a scratch program built from both trees' texts with the mutants applied:
   0 differences in each pair; each mutant differs from the rule on 7,680, 140,800 and 7,680 inputs). All three must be killed in both
   trees by the tests the spec names.

4. The equivalence test. tests/host/check_d_addendum_equiv.sh reads bpl_ddf_window, bpl_window_t and AM_CHIPSET_DDF_MIN/MAX from BOTH trees'
   am_chipset.c as they are (the type and the bounds required equal; the function required to read ddfstrt and ddfstop only), builds them
   into one host program beside a two-field am_chipset_t, and compares the windows (start, end, unit, valid) for every DDFSTRT and DDFSTOP
   from 0 to 1023 in both modes: 1024 x 1024 x 2 = 2,097,152 cases. PASS iff 0 differ. Its control, so that a harness that cannot see a
   difference cannot pass: the Reference's function with D's clause removed must differ from the Reference on exactly 140,800 cases, D's own
   effect (A3.0's 8,800 raw pairs, each repeated 16 times over the 10-bit range). It is the investigation's ddf_equiv.c reading the live
   texts instead of copies. Wired into ctest (games_d_addendum_equiv) and verify.

5. Disclosure under Manifest section 7.2 (No Magic). The clause written in a second form is not a behavioural choice: both forms compute
   the same function of the same inputs (items 1 and 4), and the host shows the machine unchanged (the record). Its one reason is a board
   reading. What that reason rests on, stated exactly:
   ESTABLISHED
   - the layout difference and its cause: D's || form re-lays out enter_one_cck.part.0 (above, "Why"); with t7c the tick has x1's block
     order of the audio arcs, the Copper and the sprites again (aud_arc +0x468, cop_tick +0x738, spr_tick +0x7c8), and the audio path is
     x1's instruction for instruction apart from register renames, which R0565 minus D shows as well (the investigation, DWARF attribution
     of -g builds, investigation/attr-*; evidence_t7c/layout_vs_x1.txt);
   - but the tick is NOT x1's: SC1 still reads DIFFERS, 553 instructions in changed regions (50 regions) against 1,827 (377 regions) for
     the sat image. Those 553 are mostly t7c's OWN reshape of the tick (by attribution: blt_step 55, blt_line_pixel 49, apply_clock_bits 30,
     word_boundary 25, memset 21, bpl_ddf_window 10, ...), not B's: B alone and R0565 minus D read 24, so at least 529 of the 553 (about
     95 %) are not B's. R0565 without D is closer to x1 (24) than t7c is (553). [B-1 (b); revision 1 attributed the residual to B];
   - the machine is unchanged by it: the exhaustive equivalence (item 4); work_count over 1,000 fields byte-identical (the investigation);
     the barrier streams, the Oracles and the goldens (the record, docs/gate4/t7c_record.md);
   - the board image is the research image: the release's F Spooky image built from the commit by the Gate 3 recipe is cmp-identical to
     the investigation's 8d83b210... (item 7).
   NOT ESTABLISHED
   - that the re-layout costs the time at t = 10 (inferred; above), and so that t7c fixes it: only the board can say (item 9);
   - the processor mechanism on the Cortex-A72;
   - that t7c's remaining differences from x1 in the tick (553 instructions, mostly its own reshape) and the SC2 functions C and G change
     cost nothing: check_cck_structure.sh still reads DIFFERS (item 6).
   HOW t7c WAS CHOSEN [B-1 (a); revision 1 said t7c alone gave x1's block order back and none of the others did, which the investigation's
   own files contradict]. The investigation built ten other texts of the clause (t2, t3, t4, t6 a __builtin_expect hint, t7, t7b, t7d, t8,
   t9, t10) and one noinline variant (t5) (investigation/README.txt, edit-*.py). Three of the other texts also give x1's block order back:
   t7, t7b and t7d (t7 and t7d build the same image, e6629f03); t4, t8 and t10 put aud_arc first with cop_tick at +0x6c8; t2, t3, t6 and t9
   keep the sat image's order (t9 builds the sat image itself) (investigation/block_order_vs_x1.txt). The selection rule was the
   SMALLEST STRUCTURAL DISTANCE FROM x1 (SC1 against x1's ELF): t7c 553, t7b 604, t7 = t7d 713; the other texts 1,280 to 1,828; the
   noinline 2,589 (investigation/variants_sc1_vs_x1.txt). So the others range from 604 to 2,589. Only t7c's equivalence is proved.
   The source says the same at the clause (comment text only):
     /* ADR-0026 A3, addendum D-A3.1 (A3.2) (R0565 Gate 4; RATIFIED by Francesco 2026-11-22, "a: ratifico (Recommended)"): THE NEW MACHINE
      * WRITES D's CLAUSE IN AN EQUIVALENT FORM, ON PURPOSE. The spec's "stop + unit <= $D8 || clamped_stop == $D8" is written here as
      * "stop + unit <= $D8 + unit * (clamped_stop == $D8)". The two are the same function: stop is at most $D8 at this point, so with a
      * clamped stop of $D8 both are true, and otherwise both read stop + unit <= $D8. Checked exhaustively: every DDFSTRT and DDFSTOP from 0
      * to 1023, in both modes, gives the same window (R0565 tests/host/check_d_addendum_equiv.sh, 0 of 2,097,152 differ). The reason is not
      * behaviour. With the spec's text the board compiler (GCC 15.2.1, -O3, LTO) lays out the inlined per-colour-clock function
      * (enter_one_cck.part.0) differently, the audio arcs placed behind cop_tick and spr_tick, and on Spooky Town rule L failed at t = 10
      * (-9,905 us, boot 1 of R0565's sitting); this text gives back R0563's sat layout there. That the layout costs the time is INFERRED, not
      * established (R0565 docs/gate4/t10_investigation.md). The Frozen Reference keeps the spec's text; check_r0565_twins.sh declares this
      * one substitution. */
   (In the source it is wrapped at 80 columns.) Read it with this precision [C-4, option (a)]: "this text gives back R0563's sat layout
   there" means the BLOCK ORDER of the audio arcs, the Copper and the sprites (above); the tick as a whole still differs from x1 (SC1 553).
   The comment stays as written, so that the image stays the research image 8d83b210 (item 7). Stated that way it rests where D-A3.8 rests (ADR-0023 A3, R0563) and where R0559's F1
   rests: a compiler heuristic that nothing behavioural can see, read on one research boot, guarded by a structural check of the board
   compiler's output. One difference from D-A3.8: there the research boot came first and the ratification after; here he ratified the
   approach before the boot, so the condition of item 9 is what decides.

6. The structural check (check_cck_structure.sh, D-A3.8 item 4) is unchanged. On the release's F image it still reads DIFFERS (SC1: 553
   instructions in changed regions, mostly t7c's own reshape of the tick, B's alone being 24 [B-1 (b)]; SC2: C and G change
   am_memory_read16/write16 and the bus functions), so D-A3.8 item 4 (f)'s obligation stands:
   the sitting carries the Spooky Town rule-L row on this F image. Its base (R0564's sat F Spooky image) does not move here; it may move
   only at R0565's freeze, by D-A3.8 item 4 (g) (ii), if that row holds.

7. The identity, and the rebase clause (D-A3.8 item 6's form).
   - From a clean clone of the commit that carries this text in src/, build_r0565_images.sh's F recipe (name r0565-f, disk
     spooky_town_fixed.adf, the F configuration) must give a kernel8.img cmp-identical to the research image
     8d83b2106298d5de9b0303cd377ee6da5415b5709d450de62fef33c20e38314a (955,620 bytes), the image the sitting boots. Measured at db70243a:
     identical, and its ELF identical to the research ELF (cf3d89b7...). It holds because the commit's src/ differs from the research
     tree (src-t7c-chk, the slim R0565 tree with edit-t7c.py) only in the comment: the comment strips are equal (gcc -fpreprocessed -dD -E
     -P), and no file in src/ or include/ depends on line numbers or file text.
   - The cmp is repeated at the freeze commit and on the commit that lands on main. If main changes any build input of the board image
     (src/, include/, tools/rpi4-baremetal.toolchain.cmake, third_party/fatfs, src/hal/rpi4/CMakeLists.txt) before R0565 merges, the
     identity no longer holds by construction and the Spooky Town rule-L row is read again on the rebased F image before the freeze.

8. Consequences.
   - D's condition is written twice (spec form in the Reference, t7c in the machine): a maintainability cost (Manifest section 7.3, fourth)
     taken for performance (third), held by items 3 and 4. It is the second such text in the machine after D-A3.8's derive_ipl.
   - Any later release that touches am_chipset.c, am_bus.c, am_memory.c or am_machine.c can reshape the tick again; D-A3.8's check reports
     it, and by his answer b it guards by an obligation, not by a block.
   - Pins that move with this text: B12 (tests/check_smp_barrier.sh, src/machine/am_chipset.c b3224207... -> 53277fbf...) and CS7's R0565
     declared hunk for am_chipset.c (re-cut by R0563's method; the method first reproduced the old hunk byte for byte). No barrier pin and
     no golden moves.
   - No rule A-G changes.
   - The standing debt, registered [N-5]: twice now (D-A3.8 in R0563, D-A3.1 here) the board compiler's layout of the per-colour-clock
     function was steered by writing the code's text differently, with no mechanism established. The row R-CCK-TEXT-STEER, beside
     R-IPL-STAMPS in SIMD_PATHS_MILESTONE_STATE.md, carries it with its owner and trigger.

9. The board obligation, and the condition declared in advance.
   - THE ONE BOOT: kernel8-r0565-c3-f-spooky.img (8d83b210..., the F image, Spooky Town in DF0), Spooky Town to its end with the menu
     closed, log r0565_c3_f_spooky.log, rule L read by rule_l_reader.py in every window.
   The outcomes, declared before the boot [C-2: revision 1 had two; the run sheet carries the same cases in Italian]:
   - INVALID BOOT, NOT A VERDICT: the banner is not r0565-f, or the card's kernel is not 8d83b210... (its folder's SHA256SUMS); any FATAL
     line; the F12 menu opened; the log truncated before Spooky Town's end; or "aw: fields=" not 249 or 250 after t = 5. The boot is
     repeated; nothing is concluded from it.
   - CONFIRMS THE FIX: lead_min_us >= -5,000 us in EVERY window, t = 10 and t = 120 included, throttled 0 in every status line, AND his
     word that he noticed no slowdown and no crackle. Then D-A3.1 is adopted on that reading, and D-A3.8 item 4 (g) (ii) allows the
     structural check's base to move at R0565's freeze to the freeze's F Spooky image.
   - RULE L HOLDS, BUT throttled is not 0 somewhere, or he reports a slowdown or crackle: NOT a confirmation. The reading is reported to
     him as found (the windows, the throttle lines, his words) and the fix is not adopted on it until he decides.
   - t = 10 HOLDS BUT ANOTHER WINDOW FAILS: it supports the inferred cause at t = 10 and does not refute it; it reports a new failure. Rule L
     does not hold on this image, R0565 does not freeze on the reading, and that window is investigated on its own.
   - t = 10 FAILS AGAIN (below -5,000 us): the inferred cause is refuted for t7c, and R0565 does not freeze on this reading. The next
     suspects: t7c's own residual reshape of the tick (553 instructions from x1, item 5); the CPU-path reshapes the investigation named
     (G's bus functions, C's accessors, the E and F step loop); or a one-off stall. The controls that separate them: a repeat boot of c1
     or c3 (one-off against systematic), and a research boot of R0565 minus D (imgg-nod, SC1 24 from x1: the tick nearest x1, without D's
     rule, so a research image only, never a shipped one). Whether to keep t7c then (it costs nothing on the host and changes no behaviour)
     is a separate question for him.
   - THE BOARD ORACLE ROW. His question named two boots, the second Workbench 1.3 for the Oracle. Boot 2 of the first sitting (the c2 H
     image, 950a944d..., the Gate 3 code, log r0565_c2_h_wb13.log) had already been run, and its board Oracle has since been read:
     tools/board_compare_exit.sh with build-r0565-cmp, "PASS over 10720 fields (script 0 events, host 10722 fields)", EXIT 0, on his copy
     of the card's Wb13_1.adf ("ok copiato"; docs/gate4/sitting_notes.md, 41fbbe16). The coordinator's plan counts that row for the t7c
     machine too, by D-A3.8 item 9's ARGUMENT (recorded as an argument, not as a board measurement of the new code): the host output of the
     t7c machine equals the Gate 3 machine's (the same barrier stream on five titles, the Oracle at epsilon = 0; the record), the change is
     a C text with the same meaning that changes only how the compiler lays out the code, and the board Oracle compares the board's output
     with the host's, which has not changed. This turns his "2 avvii" into one: it is his to confirm. The c4 H image (built, not booted)
     is the fallback row, used only if he does not accept the argument and wants the Oracle read on the t7c code.
     THE TWO DIFFERENCES FROM D-A3.8 ITEM 9, for him to weigh beside c4's cost [C-3; the coordinator asks him and records his answer
     before the freeze]:
     (1) one leg of D-A3.8's argument is missing here: D-A3.8's restored text was main's, which had passed the board Oracle in every
         release up to R0564; t7c's code has never run under a board Oracle;
     (2) Manifest section 17.8: "Correctness under v2.x is measured, not argued", and on the board the comparison is against the
         scanline machine's own host run, "the same build, the same published state". c2 is the Gate 3 build, not c3's.
     THE COST OF MEASURING INSTEAD: one boot of c4 (499216d0..., id db70243a), Workbench 1.3 to at least t = 200 with the menu closed, and
     board_compare against the host run of the same id.
     [2026-11-22, after c0980f98: this paragraph said c2's board_compare was waiting on the card's ADF, true only until 41fbbe16. Fixed,
     not worked around.]

10. Alternatives (Manifest section 7.5).
   (A) Accept the c1 reading (t = 10 -9,905 us). Rule L would not hold on the shipped machine.
   (B) Re-cut the Reference's patch to t7c's text, so both trees carry it. Rejected: it would correct the Frozen Reference a second time for a
       reason that is not behaviour (D-A3.8 alternative D's reasoning), and the Reference is the spec's text by A3.5.
   (C) Steer the compiler with attributes, a per-file flag or a pragma. The investigation's noinline variant still reshaped the tick; the
       others are untested and less transparent (the reason would live in a build flag).
   (D) Another equivalent text. Ten were built besides t7c; three (t7, t7b, t7d) also give x1's block order back, and none is as close
       to x1 as t7c (604 and 713 against 553; item 5). [B-1 (a); revision 1 said none gave the order back.]
   (E) More evidence first (a repeat boot of c1, to tell a one-off from a systematic cost). Not needed to adopt t7c (the investigation); it
       costs a boot. Not chosen: his answer a.


What the host shows: docs/gate4/t7c_record.md (the equivalence, the twins, the mutants, the Oracles serial and cores, the barrier streams
against R0565's Gate 3 code, the goldens, the layout against x1, check_cck_structure.sh, verify, the images).
```
