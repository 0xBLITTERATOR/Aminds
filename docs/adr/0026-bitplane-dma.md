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

  **Gate 2 attempt 1 (blind, Opus) returned FAIL on revision 1**, with three
  blockers and eight conditions. The session verified every one against the
  sources and the code and **accepted all of them**. The reviewer independently
  re-derived the diagnosis and the arithmetic over the full raw register range
  and **confirmed both**; what failed was this document, not the rule. Revision
  2 applies:

  | finding | what revision 1 got wrong | where it is repaired |
  |---|---|---|
  | **B-1** | A1.3.5 answered NF-1's node0092 argument about **DDFSTRT's** H3 when NF-1 raised **DDFSTOP's**. node0092 prints the clause twice (`:100`, `:110`), and under this rule DDFSTOP's H3 stops changing the count at DDFSTRT `$3C`. Denied instead of argued | A1.3.5, rewritten: the tension is stated, shown to be **not removable** (keeping H3 operative at `$3C` forces `$3C/$D0` ≠ 40, i.e. the shear), the narrowing named, and folded into **I-8** (A1.7) |
  | **B-2** (§6.4) | all three WinUAE anchors pointed into `d9a702b5`, not the pinned `975a167c`, whose `:10437` is **empty**; and the "summary formula" there computes a stored-bitplane length, not the stop rule | A1.3.6, re-anchored inside `975a167c`: `:1761` `fetchunits[]`, **`:1983` the stop rounded UP to the fetch-unit grid — this amendment's own rule, reached by another route**, `:1976`, `:1864` `HARD_DDF_STOP` |
  | **B-3** | the blast radius named one test line; the test's DDF oracle is **independent by construction** and also feeds groups 1 and 3, so that change alone makes group 5 fail | A1.5, with all five places listed |
  | **C-1** | the rounding sentence, read literally, would round an **inverted** window into validity, against CC-15 | A1.2, scoped to "a window still valid after the clamp"; demonstrated in the new full-range check |
  | **C-2** | "4 more colour clocks claimed per line" — wrong except at BPU ≥ 4 | A1.5 and A1.8(3): **`min(BPU, 4)`**, and **+2 at Kickstart's own BPU 2** |
  | **C-3** | two of the "six printed figures" are **derived**, not printed (node0089 prints no count; node008C prints neither register nor number) | A1.3.3's table, relabelled |
  | **C-4/C-5** | the corpus sweep used `$3C`/`$D0` where the AHRM writes `$003C`/`$00D0`; and *"every printed hires pair has span ≡ 0 mod 8"* is **false** (`$D4 − $38 = 156 ≡ 4`) | the Gate 0 record, corrected — and the conclusion now rests on a better reason |
  | **C-6** | the equivalence of the two spellings was asserted; the committed checker implemented only one of them, over the masked grid | `docs/analysis/rule_equivalence_full_range.py`: four spellings, **full raw range**, **0 divergences** |
  | **C-7** | I-8's rows named no destination file | A1.7: the **active** register, `PLATFORM_INPUT_MILESTONE_STATE.md` |
  | **C-8** | §24.2 not invoked for a redefinition of validated behaviour | the "Amends" line above |
  | **m-1…m-4** | the secondary evidence unhashed; a false appeal to this ADR's own history; no Future-implications element; comparability undeclared | A1.3.7, A1.3.2, **A1.6b**, A1.5 |

  **Gate 2 attempt 2 (blind, Opus) returned FAIL on revision 2**, with two
  blockers and six conditions. The session verified every one and **accepted all
  of them**. The reviewer re-derived the diagnosis and the arithmetic a second
  time, over the full raw register range, and **confirmed both again**; it also
  recorded that revision 2 **introduced no new defect in the rule and none in the
  ADR's arithmetic**.

  **Both blockers had one cause, and it is worth naming because it is the
  project's recurring one:** revision 2 applied each repair where attempt 1
  pointed — the ADR — and not where the same claim also lived, the Gate 0 record.
  Attempt 1 had said so explicitly (*"two repairs must reach the Gate 0 record and
  not only the ADR"*). **Revision 3 therefore repaired by REPOSITORY SWEEP of each
  corrected phrase**, per this project's own blast-radius rule, and the sweep is
  clean: zero residues of "all six printed", "per-plane loop", "sweep of
  `src/hal/`" and "arrived at independently" anywhere in the main tree.

  | finding | what revision 2 left wrong | where revision 3 repairs it |
  |---|---|---|
  | **B2-1** (§6.4) | the **Gate 0 record** still carried the three WinUAE anchors into `975a167c`, whose `:10437` is empty — repaired in the ADR only | `research_gate0.md`, re-anchored with the same §6.4 correction note, and the note now says *why* it blocked twice |
  | **B2-2** (B-iv) | the **Gate 0 record** still carried the B-1 misstatement verbatim — and it contradicted itself, saying four arguments survive and listing three | `research_gate0.md`'s Family B section carries A1.3.5's argument in full |
  | **C2-1** | A1.2's formula wrote bare `DDFSTRT` where the prose said "masked-clamped" — two readings, divergent on 47 masked windows (`$04/$1C` gives 4 against 3) | the formula now says **masked-clamped DDFSTRT** in both places |
  | **C2-2** | the emulator dissent was confined to `$18/$D8`; read literally they also give **42** at the hires scroll `$38/$D4` where the amendment keeps 41 — the very case A1.3.5 leans on | A1.3.6 and I-8's dissent row now state the **class**: every window whose rounded stop lands on `$D8` |
  | **C2-3** | "all six printed figures" survived in A1.4, the Gate 0 record, the release document and the live register, after A1.3.3's table had relabelled two as derived | all four, by sweep: "four printed, two derived" |
  | **C2-4** | C-1's second half was never applied: the CC-15 acceptance case is **lores** (`default_setup` sets `hires = 0`), so the one hazard this amendment creates would ship with no guard | A1.5's blast radius names the **new hires inverted-window case** owed to Gate 1 and Gate 3 |
  | **C2-5** | the `min(BPU,4)` figure was right, its reason false — there is **no per-plane loop**: `bpl_tick` computes one cell and one plane per colour clock | A1.5, the Gate 0 record and the live register: the reason is the **cell table** `[4,2,3,1]` |
  | **C2-6** | m-4's evidence swept `src/hal/`, where the measured guests are not | the guests are named: `tests/execution/busy.c:191-192`, `busy_real.c:182-183`, both `$38/$D0` with no HIRES bit |
  | **m2-1…m2-5** | a blank line detaching I-8's narrowing row from its table; "(A1.4)" for A1.7; "Four places" then five; `:1976`'s branch undescribed; "arrived at independently" overstated | all applied; `:1983` is now placed inside `estimate_last_fetch_cycle` and described as "reached by another route", not as independent |

  **Gate 2 attempt 3 (blind, Opus) returned FAIL on revision 3**, with two
  blockers and six conditions. The session verified every one and **accepted all
  of them**. The reviewer re-derived the rule a **third** time from scratch and
  confirmed it again — 552 masked windows, 11,040 raw, 0 lores, 0 by other than
  +1, 0 with clamped span ≢ 4 mod 8, the three CC-15 cases 0 under both rules,
  every AHRM node read directly — and recorded that revision 3 **introduced no
  new defect in the rule and none in the arithmetic**.

  **The method failed, not only the pass.** Revision 3 repaired by sweeping for
  four literal phrases; **a phrase sweep cannot find a finding restated in
  different words**, and every condition below is a place where the *finding*
  survived because the *phrase* differed. Revision 4 therefore repairs from the
  **finding list across five fixed artifacts** — this ADR, the Gate 0 record, the
  release document, the live register, and the committed checker output — ticking
  each adjudicated finding off in each. The first thing that method caught was a
  sentence **revision 3's own sweep-and-replace had broken** (A1.3.6's
  *"The round-up itself: which is this amendment's own rule…"*), which is exactly
  the defect attempt 3 asked to be hunted.

  | finding | what revision 3 left wrong | where revision 4 repairs it |
  |---|---|---|
  | **B3-1** | the dissent was stated as **one** class with the **wrong mechanism and the wrong size**, and **A1.8(4) — the text Francesco ratifies — still carried the single-pair version C2-2 had already rejected** | A1.3.6, I-8's rows **and A1.8(4)**: **two** classes, enumerated — **49** windows where the rounded stop *lands on* `$D8` (F-BP9's untouched clause, **1 word**) and **24** where the rounding is *suppressed* by this amendment's own guard (**2 words**, including `$3C/$D8`, Kickstart's own start against the limit stop) |
  | **B3-2** | the **live register** still asserted three findings both prior Gates had adjudicated false — B-1's denial, C-2's flat "4 more claimed CCK", B-3's one-line radius — **in a row revision 3 had itself edited** | all three corrected in `PLATFORM_INPUT_MILESTONE_STATE.md` |
  | **C3-1** | C2-2 never reached the Gate 0 record: still "both emulators give 50 at `$18/$D8`" | the record now carries both classes as a table |
  | **C3-2** | the Gate 0 record's own table still labelled **all six** figures "(printed)", and so did the committed checker output | both relabelled; `ddf_rule_check.c`'s strings fixed and its output regenerated |
  | **C3-3** | the Gate 0 record still said "CC-15 (inverted window) is unrelated and untouched", contradicting A1.5's new row — two live artifacts giving Gate 3 opposite instructions | the record now names the owed hires inverted case and says CC-15's own row is untouched |
  | **C3-4** | C-4's corrected sweep lived only in the Gate 0 record; **the ADR still presented the discredited `$3C`/`$D0` spelling as its evidence** | the corrected sweep, with its three matching nodes and their dispositions, is now in A1.3 as well |
  | **C3-5** | the change log claimed m2-4 and m2-5 applied; both had landed only in the Gate 0 record — the mirror image of attempt 2's root cause | `:1976`'s `start > stop` branch and `:1983`'s placement inside `estimate_last_fetch_cycle` are now in the ADR |
  | **C3-6** | the record's Family A enumeration said "16 nodes" and listed 17, said "32" and listed 34 | the headline counts are the matcher's and re-verified; the prose now states that the two sets **overlap rather than nest** |
  | **m3-1…m3-3** | bare `DDFSTOP` inside the formula; an unclosed em-dash in the release document; `ddf_end` given as `:288-296` | all applied |

  **Gate 2 attempt 4 (blind, Opus) returned PASS WITH CONDITIONS on revision 4 —
  NO BLOCKERS.** Five conditions and two minors, every one verified by the session
  and applied as **revision 5**. The reviewer states it broke the three-attempt
  FAIL streak *"deliberately and on stated grounds, not from fatigue"*, and
  **recommends against a fifth blind attempt**: the rule has now been
  independently confirmed **four times by four blind reviewers**, and A1.8 — the
  text Francesco actually ratifies — *"is correct and complete for the first
  time"*.

  It re-derived the rule a fourth time from scratch (552 masked / 11,040 raw
  differing windows, 0 lores, 0 by other than +1, 0 with span ≢ 4 mod 8, all
  seven AHRM cases, the three CC-15 cases 0 under both rules); **enumerated both
  dissent classes itself and confirmed the counts, mechanisms and sizes, and that
  no third class exists among valid windows**; **rebuilt the committed checker and
  diffed its output byte for byte**, confirming it was regenerated and not
  hand-edited and that **no figure changed**; and re-ran the equivalence script to
  a byte-identical result.

  | finding | what revision 4 left wrong | revision 5 |
  |---|---|---|
  | **C4-1** | A1.3.6's gloss called class 1 *"every `$xx/$D4` and `$xx/$D8` pair"* — **false**: of the 97 valid pairs, 49 are class 1, **24 are class 2** and **24 do not diverge at all** (`$1C/$D4`: model 48, emulator 48). It also contradicted the row beneath it, which names `$3C/$D8` — a class-2 window | the gloss is the operative clause — **masked start ≡ 0 mod 8** with stop `$D4` or `$D8` — with the 97/49/24/24 breakdown and the counterexample stated; the stale singular lead-in fixed |
  | **C4-2** | A1.8(5) was a **change-log entry inside the ratification list**, restating the single-pair claim one item after item 4 corrects it | removed from A1.8; the history lives in this table. A1.8 is now 1–5 with both cross-references still resolving |
  | **C4-3** | a blockquote's lazy continuation **swallowed the amendment's own corpus-count sentence** into a §6.4 retraction note | the sentence is returned to the main text |
  | **C4-4** | **two adjudicated findings still live in the live register** — C-4's discredited `$3C`/`$D0` sweep offered as the evidence, and C2-2's single-pair dissent — which made the revision-4 "clean matrix" claim **untrue as it stood** | both corrected, and the dissent stated in its two classes, **before** I-8 dissent A/B are transcribed into that file |
  | **C4-5 / m4-1** | `ddf_end` given as `:288-296` in the Gate 0 record (ADR correct) and `ddf_units` as `:270-286` in the register | `:288-297` and `:270-285`, matching ground truth |
  | **m4-2** | the two-class table said "every legal hires window", true of **valid** windows only; a third divergence exists on the **inverted** window, where WinUAE's `start > stop` branch substitutes `hard_ddf_stop` while CC-15 claims nothing | named in the table, unquantified and with its reason: CC-15 is untouched and the emulator reading is hypothesis-grade |

  **Gate 2 is passed. This amendment now goes to Francesco.**
- **Amends (§24.2 controlled redefinition, declared):** **ADR-0026 Decision 3**,
  one sentence — the determination of the last fetch unit. This **redefines
  validated behaviour**: group 5's frozen figure of 39, and the claimed slots of
  every hires window with span ≡ 4 mod 8. Nothing else in D3 moves: not the
  masks, not the clamps, not the 8-CCK lores / **4-CCK hires** unit, not the
  DDFSTRT anchor, not the even anchor, not the cell tables, not the theft model,
  not CC-14/CC-15/CC-16, not SRC-1.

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
| hires `$18/$D8` (node0085, printed) | 49 | 49 | 49 |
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
| C | **Adopt node0072's relation literally everywhere** (`(stop−strt)/4 + 2`) | Gives **50** at `$18/$D8`, contradicting node0085's printed **49** and the AHRM's own prose. It is the relation's falsification that opens this question; adopting it wholesale would close it the wrong way |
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
| **I-8** (fetch stop on unprinted windows) | open; the rounding rule is an interpretation — no primary source states a stop mechanism, and node0072's relation is falsified by node0085 | a Visual-derived or logic-analyser trace of BPL1DAT slots on a hires `$3C/$D0` line contradicting 40 words | Platform Output |
| **I-8 dissent A** (rounded stop lands on `$D8`) | recorded, not open: **49 hires windows**, where F-BP9's half-block clause — **untouched by this amendment** — fetches one word and a literal emulator reading fetches two. Includes `$18/$D8` (model 49, AHRM 49, emulators 50) and the scroll `$38/$D4` (41 / 41 / 42) | a Visual-derived or logic-analyser trace of BPL1DAT slots on any window whose rounded stop lands on `$D8` | Platform Output |
| **I-8 dissent B** (rounding suppressed by the `$D8` guard) | recorded, not open, and **new with this amendment**: **24 hires windows**, every `$xx/$D8` whose masked start sits at a non-multiple-of-8 offset — including **`$3C/$D8`** (model 40, emulators 42) — where this amendment's own *"stands unrounded"* guard keeps two words fewer. The guard is what keeps Decision 2's `$DB` bound true, so the divergence is its declared price | the same trace, on `$3C/$D8` against `$3C/$D4` | Platform Output |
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
