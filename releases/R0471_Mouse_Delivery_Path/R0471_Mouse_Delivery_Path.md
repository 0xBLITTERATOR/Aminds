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
3. **One guard amended, never relaxed:** `tests/check_disk_sense_structure.sh`,
   which fences the CIA-A seam the fire button needs. *(Corrected 2026-09-18:
   this said "two guards", naming `check_input_integration.sh` as the second.
   That was false — its clause (2) reads three line numbers for three NAMED
   calls and asserts only their order, so an appended poll and tick pass it.
   The obligation is withdrawn; amending a passing guard would damage a
   working instrument, against §6.5. The real constraint is its clause (1),
   which requires `am_kbd_bind` to follow `am_kbd_model_init` immediately —
   so the pointing model's init goes after `kbd_input_init`, and no guard
   changes.)*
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

**Two amendments carry it, ratified or refused together:** **ADR-0034
Amendment A1** (now **five** packet types and the model that owns the phase
expansion) and **ADR-0055 Amendment A1** (a second **named** caller, with its
own literal mask `0xC0u`, admitted to the seam whose guard D5 built *"in
anticipation of a future fire-button driver"*). ADR-0055 A1 cannot stand
alone; ADR-0034 A1 could be implemented **minus the left button**, so they are
paired because shipping a mouse without its main button is not a release
anyone wants, not because the code forbids it.

**Gate 2: three blind attempts, three FAILs, and the direction endorsed each
time.** Attempt 1 (7 blocking), attempt 2 (6 blocking, 12 conditions),
attempt 3 (6 blocking, 12 conditions) — `docs/gate2_review_a1_attempt1.md`,
`..._attempt2.md`, `..._attempt3.md`. **Every finding of all three was
verified by the session against the artefacts rather than accepted from the
review's account of them, and every one stood.**

**What each attempt cost, stated plainly.** Attempt 1 found the fenced CIA-A
seam this release's Gate 0 had called "free", and the margin measured at a
call site the input path does not use. Attempt 2 found that the repair for
detach was **not backward-safe** — an un-upgraded Pi would read "pointing
detached" as "keyboard attached", silently — and disproved, **by running the
guard**, an eighth finding the session had claimed for itself. Attempt 3
found that **three of revision 3's own repairs created new defects**: the
write cadence was stated in samples while the model receives them in bursts
at the field hook, so every bound derived from "one sample" was wrong; the
report-rate floor was conditioned on the device *moving*, which defeats the
very hazards the cadence closes; and "present both ports every sample" made
normative an unanswered question — what to write for the empty port, in the
configuration this release ships.

**Revision 4 is owed and in progress.** Whether its repairs are adequate is
the next blind review's to say, not this document's.

**Nothing reaches Francesco for ratification until a Gate 2 passes.** Handing
him a text three reviews have failed spends his attention on work known to be
unfinished.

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
- **Seven claims of the session's own have been withdrawn on this release**,
  listed in the milestone register rather than quietly corrected: two
  attribution defects (the port-numbering trap is the ratified finding
  `F-PT11`; the "19 undisposed nodes" do not exist — R0418's research record
  dispositions all 56); one scope error (a two-button joystick **does** touch
  the pot pins, so D9's coherence obligation covers it); one architectural
  (the mouse needs a model, not a composition in `main.c`); one about a guard
  (*"a participant may not reach the CIA"* is the guard's description of
  `am_drive.c`, not a rule it enforces); one **claim of credit** for a guard
  defect that did not exist; and one premise (*"the chipset exposes no reader
  for `pot_pin`"* — there are eight `const` accessors, and POTGOR already
  reads the pins). Their shape is consistent: a conclusion drawn from a
  document, or a guard, before testing it.

## What is Francesco's

1. **Ratify ADR-0034 A1 and ADR-0055 A1 together**, once a blind Gate 2
   passes — or name the alternative.
2. **ADR-0033 D9's coherence obligation**, whose trigger this release fires:
   does the model *enforce* coherence between `pot_pin` and
   `pot_target`/`pot_open`, or does it stay stated-not-enforced? The session
   has provisionally taken the conservative branch and recorded it as
   reversible.
3. **The controller ports — a pair, not one.** Revision 3 settled on two
   constants, one per device: which device sits on port 0 (left, J12,
   `JOY0DAT`) and which on port 1 (right, J11).
4. **Acceptance, on the board, alone** — a guest that tracks a real mouse.
