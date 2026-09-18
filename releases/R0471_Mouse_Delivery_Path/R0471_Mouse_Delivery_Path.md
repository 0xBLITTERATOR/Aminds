# R0471 — The mouse's delivery path: USB mouse → RP2040 → the Amiga's controller port

**OPENED 2026-09-18** under Manifest §28.3, by the session's own decision.
Owner: the **Platform Input** track.

It is opened **because the record names it**, not because the session chose
it. `PLATFORM_INPUT_MILESTONE_STATE.md` carried, under the release ledger, a
paragraph naming "the mouse/joystick HAL path" as *"named here so they cannot
be forgotten; neither is a queue"* — and Francesco's instruction of the same
day (*"non avrò a breve accesso alla RPI4 se puoi lavora sul mouse"*) is the
release that needs it.

## The finding, verified rather than inherited

**The machine side of the mouse is entirely built and entirely unreached.**

| piece | state | read from |
|---|---|---|
| quadrature counters, `JOY0DAT`/`JOY1DAT`/`JOYTEST` | **built** (R0418) | `src/machine/am_chipset.c:3639-3700` |
| pot pins, `POTGO`/`POTGOR`, the wired-AND read | **built** (R0418) | `am_chipset.c:1025-1043`, `:1204-1224` |
| CIA-A port A input wiring | **built** (R0452) | `src/machine/am_cia.c:435-455` |
| callers of the three seams | **none outside `tests/machine/test_ports.c`** | mechanical grep over `src/` and `include/` |
| host test surface | **838 lines, inherited** — `test_quadrature` and `test_table_8_3` already drive full phase tables | `tests/machine/test_ports.c` |
| USB mouse → Pi | **does not exist** | — |

So this is a **delivery** release, not a chipset one. Nothing about Amiga
hardware needs deciding: ADR-0033 ratified it, and this release's Gate 0
sweep independently reproduced that release's own disposition set rather than
finding a gap in it.

## What this release owes

1. **A pointing/switch device model** in `src/machine/`, the sibling of
   `am_kbd_model` — because ADR-0034 D2's invariant, *"No physical input
   driver directly changes CIA state"*, is honoured literally in the shipped
   code and excludes a driver that pokes the seams.
2. **ADR-0033 D3's call-granularity contract, restated in the
   specification and measured at Gate 4** — that row's trigger is *"the first
   real input bridge, whose own release must restate this contract and measure
   against it"*, and this release is that bridge.
3. **Two guards amended, never relaxed:** `tests/check_disk_sense_structure.sh`
   (it fences the CIA-A seam the fire button needs) and
   `tests/check_input_integration.sh` (it pins `ks_field`'s body and its single
   call site, so a mouse poll added there fails a guard R0470 froze).
4. **A validation plan written against the code**, since acceptance is
   hardware-only.

## Status

**OPEN. Gate 0 COMPLETE 2026-09-18** (`docs/research_gate0.md`).
**Gate 1 NOT STARTED** — it is blocked on a ratification, deliberately.

**The wire is the problem, and it is Francesco's.** `include/aminds/am_packet.h`
is five fixed bytes with **one** ARG byte, `am_pkt_valid` rejects any
`TYPE > 0x04`, and `am_input_bridge_t` is keyboard-typed in every field
(`held[16]` is 128 bits of raw key codes; both sinks are `am_kbd_event_t`).
A mouse sample — two signed displacements and three switches — does not fit.
ADR-0034's own *Future Implications* pre-names the route: *"USB mouse/joystick
offload is wanted (extend the packet type set and the bridge); or the packet
contract needs a v2 (the version field exists for exactly this)."*

**Two amendments carry it, and they are one decision in two documents:**
**ADR-0034 Amendment A1** (the four packet types and the model that owns the
phase expansion) and **ADR-0055 Amendment A1** (a second named caller, with
its own literal mask `0xC0u`, admitted to the seam whose guard D5 built *"in
anticipation of a future fire-button driver"*). Neither is implementable
alone.

**Gate 2, attempt 1: FAIL** — 7 blocking, 11 conditions
(`docs/gate2_review_a1_attempt1.md`). **Every finding was verified by the
session against the artefacts rather than accepted from the review's account
of them, and all seven stood.** An eighth was found by the session and by no
reviewer: `check_input_integration.sh` pins `ks_field`, so any mouse poll
added there fails a guard frozen eleven hours earlier.

**Revision 2 and the paired ADR-0055 amendment are drafted**, repairing all
eight. **A second blind Gate 2 is running.** Whether those repairs are
adequate is that review's to say and not this document's — which is why
nothing here claims it.

**Nothing reaches Francesco for ratification until a Gate 2 passes.** Handing
him a text a review has already failed spends his attention on work known to
be unfinished.

## The honest limits

- **No host test can execute this path.** `main.c`, `guest.c` and
  `kbd_input.c` compile in the **cross target only**, so until a board sitting
  every piece of evidence for the delivery is structural — the lesson R0469
  learned the expensive way and R0470 repeated.
- **The controller port is a declared convention, not a research result.** The
  AHRM names both ports and fixes neither as the mouse's; the RKRMs are not in
  the local corpus, which is a recorded, dated project condition; `node000A`
  names the software stack (*"input.device, gameport.device, potgo.resource"*)
  and not the port.
- **Four claims made in this release's own Gate 0 record were withdrawn while
  writing it**, and are listed in the milestone register rather than quietly
  corrected: two attribution defects (the port-numbering trap is the ratified
  finding `F-PT11`; the "19 undisposed nodes" do not exist, R0418's research
  record dispositions all 56), one scope error (a two-button joystick **does**
  touch the pot pins, so D9's coherence obligation covers it), and one
  architectural (the mouse needs a model, not a composition in `main.c`).

## What is Francesco's

1. **Ratify ADR-0034 A1 revision 2 and ADR-0055 A1 together**, after the
   second review — or name the alternative.
2. **ADR-0033 D9's coherence obligation**, whose trigger this release fires:
   does the model *enforce* coherence between `pot_pin` and
   `pot_target`/`pot_open`, or does it stay stated-not-enforced? The session
   has provisionally taken the conservative branch and recorded it as
   reversible.
3. **The controller port** the mouse occupies.
4. **Acceptance, on the board, alone** — a guest that tracks a real mouse.
