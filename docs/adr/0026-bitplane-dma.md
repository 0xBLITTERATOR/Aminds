# ADR-0026 — Bitplane DMA: the fetch engine and the threaded storage path

- **Status:** **RATIFIED** by Francesco in writing, 2026-08-29 ("OK
  ratifico"), after the four-redefinition analysis was presented and
  confirmed (none changes an observable he had already ratified —
  all exercise or widen ratified intent; the empirical proof: every
  pre-R0410 suite numerically identical). **The due CC-14
  clarification, applied with the ratification**: a mid-line write
  of BPU=111 stops fetching at the next slot exactly as any per-slot
  gate change does (D2's enable-independence pattern; pinned by the
  Gate 3 test). History: revision 4 — the fourth Gate 2 attempt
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
   sources refuse). **The unit anchor is a labelled INFERENCE, and the units are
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
   milestone release flow; register row added. **The hardware clamp is SOURCED, and modelled** (F-BP9 — rev 1's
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
  trigger: hardware evidence; owner: ditto"; **CC-15 (re-scoped)**:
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

- **Status:** **PROPOSED**, revision 1, 2026-09-16. Drafted after R0465's
  Gate 0 (`releases/R0465_Guest_Raster_Shear/docs/research_gate0.md`), which
  was investigated on the `gate-deep-investigation` subagent and then
  **re-verified in full by the orchestrating session** against the primary
  sources and the code. Blind Gate 2 next; ratification Francesco's, because
  **Decision 3's ratified text changes**.
- **Amends:** **ADR-0026 Decision 3**, one sentence — the determination of the
  last fetch unit. Nothing else in D3 moves: not the masks, not the clamps, not
  the 8-CCK lores / **4-CCK hires** unit, not the DDFSTRT anchor, not the even
  anchor, not the cell tables, not the theft model, not CC-14/CC-15/CC-16, not
  SRC-1.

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

> The masked-clamped DDFSTOP is first **rounded up to the DDFSTRT-anchored
> 8-CCK block grid** — that is, to `DDFSTRT + ⌈(DDFSTOP − DDFSTRT)/8⌉ × 8` —
> **unless the rounded stop would exceed the `$D8` clamp, in which case the
> stop stands unrounded.** The last unit then starts at that rounded stop,
> **plus one further unit in hires only, suppressed past the `$D8` clamp**
> (F-BP9's one-word-at-the-limit, mechanical). **In lores the rounding is
> always a no-op** and the rule is unchanged: `$F8` makes the span a multiple
> of 8 and both clamp bounds are multiples of 8. The design's §4 shows the
> rule against SEVEN cases including hires `$3C/$D0` = **40** and the AHRM's
> hires scroll `$38/$D4` = 41.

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
(`LC_ALL=C grep -a` over all 746 cached AHRM nodes) finds **zero nodes
containing both `$3C` and `$D0`**. Sixteen nodes mention DDFSTRT/DDFSTOP and
thirty-two mention data fetch; all are read or title-dispositioned in R0465's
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
pair the manual never prints is an extrapolation, not a transcription, and
this ADR's own revision-1 history records that the rule "failing its own hires
anchor (39≠40)" was a *blocker* the first time the numbers were in tension.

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
| hires `$18/$D8` (node0085, printed) | 49 | 49 | 49 |
| lores `$30/$D0` (node0089, printed) | 21 | 21 | 21 |
| hires `$38/$D4` scroll (node008C, printed) | 41 | 41 | 41 |
| **hires `$3C/$D0`** — **never printed** | 39, *by relation only* | 39 | **40** |

Swept over every legal window in both modes, the rules differ on **552**
windows, and the checker asserts — **with no assertion firing** — that every
one is **hires**, differs by **exactly +1 word**, and has **span ≡ 4 mod 8**.
**No lores window changes anywhere.**

**4. node02CD, the AHRM's own hires listing**, pairs `DDFSTRT $003C` /
`DDFSTOP $00D4` — 40 words, 80 bytes — with a modulo of 80 for an 80-byte row.
The same arithmetic Kickstart relies on with modulo 0.

**5. R0410's attempt-2 NF-1 is reopened explicitly, not silently.** That
review was **BLOCKING** and rejected an 8-CCK block rule — **correctly**: the
rule it was shown rounded the stop **down**, giving 38 for `$3C/$D0` and 40 for
the scroll case that must be 41, contradicting a printed figure. **This
amendment rounds up.** Three of NF-1's four supporting arguments survive it
intact — H3 stays respected in the mask, so the `$3C` versus `$38` anchor still
matters (node0092); the scroll case still yields 41 (node008C, F-BP13); and
F-BP2's 8.5/4.5 lead asymmetry still pins the unit lengths and the anchor.
Only NF-1's first argument — the relation taken as exact — is contradicted, and
point 2 above is why.

**6. Hypothesis-grade cross-checks (ADR-0027 A1.6(2)), never code donors.**
WinUAE 5.0.0 (`975a167c`, `custom.cpp`): `fetchunits[] = {8,8,8,…}`, an 8-CCK
fetch unit in OCS lores *and* hires; a DDFSTOP match sets `ddf_stopping = 1`,
one further full unit runs, then `bpl_dma_normal_stop` (`:9310-9350`,
`:9455-9490`); the summary formula at `:10437` is
`units = ((stop − strt) + 7)/8 + 1` → 20 units × 2 = **40** for `$3C/$D0`.
vAmiga (`db1d4e5a`, `Core/Components/Agnus/Sequencer/SequencerBpl.cpp`):
`SIG_BPHSTOP` sets `stopreq`; at a fetch-unit boundary `stopreq → lastFu`, and
the next boundary clears `bprun` — the same "first unit starting at or after
the stop is the last" rule, with `fetchUnitSize = 1` (8 CCK) for OCS in every
resolution. **Independence is not presumed: this is one shared rule seen
twice**, and it is cited as a hypothesis, not as authority.

**Dissent, recorded rather than smoothed.** Read literally, **both** emulators
give **50** at hires `$18/$D8`, where the AHRM prints 49. The primary source
governs there; the model already gives 49; and this amendment **leaves that
clamp clause untouched**, so the dissent is disclosed and does not propagate
into the rule.

**7. Admitted secondary evidence** (Francesco's class of 2026-09-10, **gross
outcome only**): Kickstart 1.3 v34.5 on an A500 draws an unsheared 640-pixel
Workbench. That may decide exactly one thing — *a line consumes 40 words* —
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
it is the only candidate that keeps **all six printed figures** and the
observed gross outcome at once.
**Hardware trigger:** a Visual-derived or logic-analyser trace of the BPL1DAT
slots on a hires `$3C/$D0` line. **Owner:** Platform Output.
**If it fires against the rule**, the repair is D3's sentence again and the
seven-case table, and it is a release of its own under §28.3.

`AM_CHIPSET_BPLCON0_LACE` and interlace are **not** involved in this defect,
and neither is the Copper: two claims to the contrary, written when R0465 was
opened, are corrected in that release's document and annotated in R0462's
frozen Gate 4 evidence.

### A1.5 — What it costs, stated in advance

For hires windows with **span ≡ 4 mod 8**, away from the `$D8` clamp:

- **+1 word per plane per line** fetched;
- **4 more colour clocks claimed per line** in the arbiter — **odd cells only
  at BPU ≤ 2** (slots the CPU never had, F-AG3, so no CPU-visible change);
  **even cells too at BPU 3–4**, where it **is** CPU-timing-visible for such
  windows. This is a real behavioural change and is declared here, not left
  for Gate 4 to discover.

**Nothing changes in lores, in any window** — proved by the sweep in A1.3.3.

The two consumers of `bpl_ddf_window` in the model — the fetch tick
(`am_chipset.c:4097`) and the engine-profile class (`:9562`) — both follow the
rule automatically; neither needs its own change.

### A1.6 — Alternatives considered (§7.5)

| # | alternative | why rejected |
|---|---|---|
| A | **Keep 39; the defect is elsewhere** (Denise, Copper, HAL sink, modulo) | Refuted by measurement, not by argument: the pointer advance is **+78 in the model's own per-line state**, before any display code; the host instrument assembles the frame itself; the Copper's MOVEs all land; modulo 0 is added once per line. Changing the stop alone makes the whole screen correct |
| B | **Special-case Kickstart's `$3C/$D0`** | A compatibility hack of exactly the kind §7.2 forbids. Rejected outright |
| C | **Adopt node0072's relation literally everywhere** (`(stop−strt)/4 + 2`) | Gives **50** at `$18/$D8`, contradicting node0085's printed **49** and the AHRM's own prose. It is the relation's falsification that opens this question; adopting it wholesale would close it the wrong way |
| D | **Round the stop *down* to the block grid** (the rule R0410's NF-1 rejected) | Gives **38** for `$3C/$D0` and **40** for the AHRM scroll case that must be **41**. NF-1 was right; this is why the amendment rounds up and says so |
| E | **Re-phrase D3 wholesale as an 8-CCK block rule** (Gate 0's first form) | Arithmetically identical — verified over every legal window — but restates the 4-CCK unit, the even anchor, the cell tables and the parity argument for no behavioural gain. Rejected under §6.5, smallest correct change |
| F | **Treat it as a display-path convention** rather than a fetch change | The quantity that is wrong is a **fetch** quantity — the pointer advance — and it is wrong in the model's state. A display convention could hide the symptom without correcting the fetch, and would be Magic under §7.2 |

### A1.7 — Register

| id | what | trigger | owner |
|---|---|---|---|
| **I-8** (fetch stop on unprinted windows) | open; the rounding rule is an interpretation — no primary source states a stop mechanism, and node0072's relation is falsified by node0085 | a Visual-derived or logic-analyser trace of BPL1DAT slots on a hires `$3C/$D0` line contradicting 40 words | Platform Output |
| **I-8 dissent** (emulators at the clamp) | recorded, not open: WinUAE and vAmiga read literally give 50 at hires `$18/$D8` where the AHRM prints 49 | the same trace, at the `$18/$D8` limit | Platform Output |

**CC-14, CC-15, CC-16 and SRC-1 are untouched** and keep their existing rows.

### A1.8 — What Francesco is asked to ratify

1. **One sentence of Decision 3 changes**: the masked-clamped DDFSTOP is
   rounded up to the DDFSTRT-anchored 8-CCK block before the existing rule
   runs, unless that would exceed the `$D8` clamp.
2. **One number in the seven-case table changes**: hires `$3C/$D0` is **40**,
   not 39, and its source is re-labelled — it is no longer "F-BP2's own
   relation" but an interpretation, **I-8**, with a hardware trigger.
3. **The declared behavioural change**: hires windows with span ≡ 4 mod 8
   fetch one more word per plane per line and claim four more colour clocks —
   **CPU-timing-visible at BPU 3–4**. Lores is unchanged everywhere.
4. **The disclosed dissent**: both pinned emulators contradict the AHRM at the
   `$18/$D8` clamp; the primary source governs and that clause is untouched.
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
