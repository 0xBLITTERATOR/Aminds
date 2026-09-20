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
**Gate 2 PASSED 2026-09-19** at the seventh blind attempt, PASS WITH CONDITIONS,
all conditions applied. **Both amendments RATIFIED by Francesco the same day**
(*"Ratifico tutte le adr"*) — ADR-0034 A1 revision 8, ADR-0055 A1 revision 2.
**GATE 1 CLOSED 2026-09-19** (`specs/mouse_delivery_path.md`).
**GATE 3 DONE 2026-09-19**, with the ADR-0056 A1 addendum it owed: D2, D4 and
D8 are annotated in place in ADR-0034.

**The evidence, measured rather than asserted.** Host `verify` **rc=0, 29 430
`[PASS]`, 0 `[FAIL]`** — up from 29 386, a rise of **exactly 44**, which is the
38 `[PASS]` lines the new oracle prints plus the 6 the new guard prints. The
delta was predicted before the run and matched after it, which is what shows the
two new instruments are **running** and not merely wired — the check R0469 owed
itself. The three cross-only files still compile freestanding.

**Both guards are shown to BITE, and neither on a staged mutation alone.**
`check_pointing_integration.sh` fails on four mutations — the bind removed, the
ports spelled as bare `0u, 1u`, the presentation moved before the keyboard tick,
and the third sink left unbound at construction — each verified to have changed
the file before its failure was credited, and the tree restored byte-identical
afterwards. `check_disk_sense_structure.sh` did something better than a
mutation: it **failed on the real change**, naming `am_chipset_fire_pins` and
its `0xC0u`, which is D5's fence catching the very driver D5 predicted. Amended
to the **paired** two-caller form, it passes — and still refuses
`am_chipset_disk_sense` at `0xC0u`, which is the repair the third blind Gate 2
demanded and the thing an unpaired wording would have let through.

**GATE 4 IS BLOCKED, AND NOT BY THIS RELEASE.** Confirmed on the firmware
source rather than inferred: `firmware/rp2040/src/main.c:81` rejects every HID
instance whose protocol is `!= HID_ITF_PROTOCOL_KEYBOARD`, and
`am_hid_report.c` converts boot **keyboard** reports only — so **the RP2040
cannot transmit a pointing packet at all.** R0471 builds the Pi half; the
transmitter is **R0473**, registered the moment the gap was confirmed.

Telling Francesco to plug in a mouse and watch would have been an instruction
with a **false negative built into it** — the failure mode that cost three
sittings on R0470.

**What can be run today, and it is not small:** `host/validation_plan.md`
§2 replaces the RP2040 with a PC sending the same five-byte frames into GPIO15,
and exercises **every line R0471 added** — the five bridge cases, the gap rule
across both families, the phase expansion, the three button surfaces, the
coherence, and a guest whose pointer actually moves. One sitting, and the plan
carries its power, its grounds and its preconditions.

**Acceptance remains what it was:** a guest tracking a real mouse. That is
Francesco's, and R0473 is what unblocks it.

---

## Criterion B14 was NOT run at Gate 3, and the image did not link

**2026-09-20, found by Francesco running the build.** This release's own
criterion **B14 — *"the cross image builds and prints its own name"* — was
never executed.** Gate 3 was recorded green on the host `verify`, the guards
and their mutations; the Pi image was never configured or built, and it **did
not link**:

```
undefined reference to `am_pointing_model_init'
undefined reference to `am_pointing_bind'
undefined reference to `am_pointing_post'
undefined reference to `am_pointing_model_field'
```

**The cause:** `src/machine/am_pointing_model.c` was added to the **host**
library in the root `CMakeLists.txt` and **not** to the cross target's own
explicit source list in `src/hal/rpi4/CMakeLists.txt:398-406`, which names each
machine unit individually. Two build systems, one file, added to one of them.

**Repaired** — the unit is in the cross list, and the evidence B14 always asked
for now exists: **`kernel8.img` builds, rc=0, 884 540 bytes**; the cross
`verify` target is **rc=0, every check PASS**, including the boot-image checks
at `tools/check_rpi4_boot_image.sh`; and the image carries its own banner
(`=== Aminds IMAGE:` and `r0471-pointing` both present in the binary).

**What makes this worth writing down rather than fixing quietly:** the defect
was not in the code, it was in *claiming a criterion that was never run*. The
link failure was the criterion doing its job — a day late, and on Francesco's
bench time rather than mine.

**The specification's shape is better than R0470's, and the difference is
structural:** `am_pointing_model.c` lives in `src/machine/` and links into
`aminds_machine`, so **a host oracle executes the model end to end**. Only the
wiring is cross-only, and only the wiring needs a structural guard — where
R0469 and R0470 had nothing but structural evidence for everything.

**The wire was the problem, and it was Francesco's to settle — he has.** `include/aminds/am_packet.h`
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

**Gate 2: seven blind attempts, six FAILs and a PASS** — 7, 6, 6, 4, 4 and 3
blocking findings, then **PASS WITH CONDITIONS** at attempt 7, at
`docs/gate2_review_a1_attempt{1..7}.md`. **Every finding of all seven was
verified by the session against the artefacts rather than accepted from the
reviews' accounts, and every one stood.** Attempt 7 was the first able to report
that **no repair had introduced a defect** — 21 of 22 numbers recompute, the
routing table is correct in all seven rows, and the amended `am_packet.h` leaves
**both frozen host oracles green**.

**What each round cost, plainly.** Attempt 1 found the fenced CIA-A seam this
release's Gate 0 had called "free", and a margin measured at a call site the
input path does not use. Attempt 2 found a detach repair that was **not
backward-safe**, and disproved — **by running the guard** — an eighth finding
the session had claimed for itself. Attempt 3 found that **three of the
revision's own repairs had created new defects**, all from stating a cadence in
samples when the model receives them in bursts. Attempt 4 found the opposite
failure: **right text deleted**, including the amendment's only edit to the
frozen header. Attempt 5 found the anti-windup cap wrong by a factor of 200 —
it would have pinned the mouse at 1.59 in/s against a design point of 32 — and
the two documents spelling one function two incompatible ways. Attempt 6 found
that the phase walk invented two revisions earlier **could never fire**: its
trigger, `am_chipset_reset`, appears nowhere in `src/hal/`. **Revision 7
withdrew the walk rather than repairing it**, replacing it with the mechanism
this ADR had already ratified for the identical failure — **D9.4's ask the
owner** — and revision 8 applied attempt 7's conditions.

**The ratification, and what it settled beyond the amendments themselves.** Four
of the five decisions were positions the text already took, and the ratification
adopted them: **ADR-0033 D9's coherence obligation ENFORCED**, with the
convention it needs (a closed switch presents crossing count `0`) rowed under
Francesco; the keyboard's exposure to pointing traffic **ACCEPTED**, per-family
SEQ deferred; the **v2 bump NOT spent**. The fifth it could not settle by
itself, because the amendment deliberately named no constant, so it is
**declared** under the ratification's authority: **the mouse on port 0** (left,
J12, `JOY0DAT`), **the joystick on port 1** (right, J11) — grounded in the
corpus's own 1-based naming, **not** in a sourced statement about where a mouse
belongs. Owner: Francesco; reversible with one word.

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

1. ~~Ratify the two amendments together~~ — **done, 2026-09-19.**
2. ~~ADR-0033 D9's coherence obligation~~ — **ENFORCED.** The model enforces
   coherence between `pot_pin` and `pot_target`/`pot_open`; Gate 1 implements
   it, and the closed-switch crossing count stays a rowed convention.
3. ~~The controller ports~~ — **declared:** mouse port 0, joystick port 1.
4. **Acceptance, on the board, alone** — a guest that tracks a real mouse. This
   is the only item still his, and it is the one item no amount of Gate work can
   discharge.

---

## FROZEN — Gate 5, 2026-09-20

**Definition of Done (§32), item by item.**

*Functional (§32.1):* **the mouse moves the Amiga's pointer.** Francesco's
sitting of 2026-09-20 on image `r0471-pointing`: the pointer follows the mouse,
slow motion moves it at all, fast motion stops when the hand stops, left-click
selects, the right button raises the menu bar, and a replugged mouse works
within a second. That is the capability this release defined, and the one only
the board could demonstrate. Two of those cases are this release's own
arithmetic confirmed on hardware — the **CPI residual** (without it slow motion
truncates to zero and the pointer never moves) and the **anti-windup cap**
(without it the pointer coasts after the hand stops).

*Technical (§32.2):* host `verify` **rc=0, 29 476 `[PASS]`, 0 `[FAIL]`**. The
**cross image builds, rc=0**, `kernel8.img` 884 540 bytes, and the cross
`verify` target is **rc=0, 40 `[PASS]`, 0 `[FAIL]`**, including
`tools/check_rpi4_boot_image.sh`. The model is one new translation unit in
`src/machine/`, registered in **both** build systems — *which it was not at
Gate 3, and the freeze records that below.*

*Validation (§32.3):* the host oracle `test_pointing_model` executes the model
end to end — 38 checks, all passing, on counters, buttons across three
surfaces, the D9 coherence calls, both caps and the after-reset behaviour. The
structural guard `check_pointing_integration.sh` passes and is **shown to bite
on four mutations**, each verified to have changed the file before its failure
was credited; `check_disk_sense_structure.sh`, amended to the paired
two-caller form, **failed on the real change before it was amended** and still
refuses the disk derivation at `0xC0u`. **Bare-metal validation performed by
Francesco**, accepted. One case is **unrun and recorded as unrun** — R-PT8,
case F, which needs a powered USB hub.

*Documentation (§32.4):* `specs/mouse_delivery_path.md`, `docs/research_gate0.md`,
`docs/gate4_result.md` (in R0473's folder, one sitting for both releases),
`host/validation_plan.md`, and **`docs/adr_history.md`** — the seven blind
Gate 2 attempts moved out of ADR-0034 and ADR-0055 at this freeze, leaving both
amendments carrying decisions, alternatives and consequences and no review
bookkeeping. Every residual carries an owner and a trigger.

**What this freeze records against itself.**

1. **Criterion B14 was never run at Gate 3**, and the Pi image did not link:
   `am_pointing_model.c` was registered in the host library and not in the
   cross target's own source list. Found by Francesco building the image.
   The defect was not the missing line — it was recording a Gate on the
   evidence gathered rather than the evidence the release had asked for.
2. **A defect found in the capture that the sitting did not report** — 229
   bytes lost silently on the Pi's UART receive during mouse motion. The
   acceptance stands (an occasional dropped click, not a broken pointer) and
   **R0474 is opened for it**.
