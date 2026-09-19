# R0471 — Gate 2 Architecture Review, attempt 1: ADR-0034 Amendment A1

**Subject:** `docs/adr/0034-keyboard-serial-input-and-external-input-offload.md`,
`## Amendment A1` (line 569 to end), PROPOSED 2026-09-18, revision 1.

**Verdict: FAIL.** Seven blocking findings. The *direction* — option (A),
four new types inside the frozen v1 frame, the expansion inside a model,
a sibling model rather than a widened keyboard one — is endorsed and
should survive the redraft. The *text* must not be ratified as written:
it breaks a ratified structural guard it claims to have checked, it
creates a second owner for a whole-register seam, its recovery rule is
not implementable as specified, it leaves a pointing device with no
detach path, its payload has no unit, it misdescribes its own document,
and its one quantitative margin is computed for a call site the shipped
input path does not use.

**Authority.** This is a recommendation. Gate 2's verdict does not
approve anything forward; A1 amends a ratified ADR and a frozen
cross-codebase artefact, so the decision is Francesco's under Manifest
§6.3 and the Roadmap Sec 3 (the same route ADR-0056 A1 records).

**Model and effort, stated not assumed (§7.2).** This review ran on
**Opus 5** (`claude-opus-5`). The Machine Timing design-phase override in
`CLAUDE.md` is CLOSED (2026-08-24), so the ordinary Gate Model Policy
applies and this Gate's frontmatter default (Opus) is in force; no Fable
fallback was involved and none is recorded. Settings actually read, not
recalled: the repository's `.claude/settings.json` carries a
`permissions` block and **no model pin and no `effortLevel`**; the
user-level `~/.claude/settings.json` carries `"model":
"claude-fable-5-1[1m]"` and **no `effortLevel` key**. So "effort Max" is
**not** configured in either file and this review does not claim it — the
effort in force is the CLI default.

**Blind-review status.** Conducted against the artefacts, not against the
amendment's description of them: every quotation below was re-read from
the file it comes from, and every number recomputed.

---

## 1. What is genuinely new

Three things, and it is worth separating them because they carry
different risk:

1. **A second Ordered Input Event family.** Since R0419 the offload has
   had exactly one: `{MAKE, BREAK, RESET, STATUS}`, all keyboard, all
   terminating in one model that owns one CIA-A seam. A1 adds a family
   whose events terminate in a *different* model owning *different*
   seams in a *different* component (the chipset, plus CIA-A's port A).
   Nothing in the repository has two input families behind one link.
2. **The first real caller of ADR-0033's three controller-port seams.**
   R0418 built them and froze them with an explicit, computed
   call-granularity contract (`include/aminds/am_chipset.h:3715-3717`)
   and no caller outside `tests/machine/test_ports.c`. A1 is the release
   that fires ADR-0033 D3's own trigger.
3. **The first amendment to a frozen, two-codebase wire contract.** The
   packet was frozen at R-d and is shared verbatim with firmware that
   ships separately. Everything else this project has amended lived in
   one tree.

No new CPU state. No new bus participant (correctly: A1.3 keeps the model
outside the per-CCK catch-up loop, whose participants are the hard-coded
triple in `check_bus_discipline.sh` at lines 106 and 145).

---

## 2. Question 1 — does A1 characterise D2, D4 and D8 correctly?

**D8: yes, verbatim.** ADR-0034:453-456 reads *"Keyboard only. The
digital buttons, quadrature mouse/joystick and potentiometers are
ADR-0022/0033. A future extension may route USB mouse/joystick over the
same B offload and host-input bridge, but that is out of scope here."*
A1.1 quotes it exactly. The *Future Implications* route it invokes is
also real (ADR-0034:487-489).

**D4: yes on the quotation, and the "(rev 1)" reading is fair.**
ADR-0034:266-267: *"this ADR fixes only that the boundary is an event
packet, never a bit stream, that it carries a version field, and that
its payload is post-keymap Amiga codes."* The type list at :260 is
indeed marked `(rev 1)`. Amending the third property is legitimate and
correctly scoped.

**D2: the invariant survives, but A1 under-reports what it amends.**
D2's invariant (`:132-135`) is honoured — the model holds the CIA
pointer, the driver produces events only, and the sweep confirming no
`am_cia_*`/`am_chipset_*` call in `src/hal/` is accurate except for two
pre-existing `am_cia_port_a_pin` reads in `guest.c:803,859`, which are
reads of an LED level, not seam mutations, and do not disturb the claim.
But D2 also states, as a Decision and **not** marked rev 1: *"The
Ordered Input Event kinds are **{MAKE, BREAK, RESET, STATUS}** (D4's
packet types)"* (`:136-137`). Adding a sibling family amends that
sentence. A1 says "D2's layering is thereby preserved exactly", which is
true of the layering and not of the enumeration. See C-6.

**Where A1 is factually wrong about its own document: see B-6.** It
claims D2, D4 and D8 are "annotated in place". They are not.

**Invariants A1 claims to preserve and does preserve:** the event-packet
boundary; the version field; the no-bit-stream rule; the
framing/checksum/SEQ/resync machinery; `am_packetizer.c` untouched
(verified: 28 lines, forwards `out.type`/`out.arg` without interpreting
them).

---

## 3. Blocking findings

### B-1 — The delivery path breaks a ratified structural guard, in the very paragraph that says the guards were checked

A1.3's bullet is headed *"Guard interaction, checked before
implementation"* and examines one script. The mouse's **left button** —
and the joystick's **fire button** — reach the machine through
`am_cia_port_a_input_bits` (R0471 Gate 0 §4, and the function at
`src/machine/am_cia.c:448`). That function is pinned:

- **ADR-0055 D5, structural clause** (`docs/adr/0055-disk-sense-lines-no-drive.md:288-291`),
  ratified: *"`am_cia_port_a_input_bits(` called from exactly one
  function, `am_chipset_disk_sense`, and there with the literal `0x3Cu`
  (C-2)"*, **"over all of `src/`"**, and the clause's own stated reason
  is *"a future fire-button driver would write PA6/PA7"*.
- **`tests/check_disk_sense_structure.sh`**, lines 22-26 and the clause
  at 163-205, which fails on *any reference*, not only a call — *"taking
  the function's address elsewhere is a second caller in waiting"* — and
  which is registered in `verify` (`CMakeLists.txt:3315`).

A pointing model in `src/machine/` calling that seam with mask `0x40u`
makes `verify` fail. This is not a detail for Gate 3: the guard encodes
a **ratified Decision**, so the fix is an amendment to ADR-0055 D5
(Francesco's, §6.3), not an edit to the script. It also falsifies A1's
scoping sentence *"Amends D2, D4 and D8. Each is annotated in place;
nothing else in this ADR changes"* — the amendment reaches outside
ADR-0034 altogether.

**What must change:** A1 must name ADR-0055 D5, state how the second
caller is licensed (widen the clause to "one disk caller with `0x3Cu`
plus one input caller with a literal button mask", the shape that keeps
the guard meaningful), and record it as a second Architectural-Authority
item for the same ratification.

### B-2 — `am_chipset_pot_pins` is a whole-register write, so the right/middle buttons cannot have two owners

`src/machine/am_chipset.c:3627-3637`:
`chipset->pot_pin = levels;` — all four pot pins, every call, no mask.
Against that, A1.2(5) gives the device *"its own model … owning the three
ADR-0033 seams"* and A1.2(7) makes the port *"a binding the model takes
at `bind` time"*. Two instances therefore follow directly from A1's own
text — a mouse bound to port 0 (owning `pot_pin` bits 0 = LX middle and
1 = LY right) and, in R0472, a two-button joystick bound to port 1
(owning bit 3 = RY, which the Gate 0 record's §8bis establishes is
button 2 via node017D). **Each call erases the other's bits.** That is
two authoritative owners for one state element (§15.6) and an implicit
communication path between two components that are supposed to be
isolated (§16.3, §16.2).

It also falsifies A1's §28.3 claim that R0472 *"consumes it unchanged"*:
the joystick release is exactly where the second owner appears.

**What must change:** one of — (a) a single pointing model owning both
ports (simplest, and it makes the coherence question of A1.6(2)
answerable in one place); (b) a masked seam `am_chipset_pot_pins(chipset,
mask, levels)`, which is an ADR-0033 D4 surface change and therefore
Francesco's; or (c) an explicit, recorded restriction that exactly one
pointing/switch device exists at a time, with the trigger that reopens
it. A1 currently implies (a) by writing "a model" in the singular and
implies two instances by binding the port; it must say which.

### B-3 — The SEQ-gap rule is undecidable at the point of detection, presumes a grouping the frame does not have, and drops button state

A1.2(6) reads: *"On a gap affecting pointing types: discard the partial
sample and re-synchronise on the next `PTR_BTN` / `SW_STATE` … do not
synthesise motion."* Three independent defects:

1. **Undecidable.** The gap is detected on the packet *after* the loss
   (`src/hal/am_input_bridge.c:68-72`), and nothing in the 5-byte frame
   records the missing packet's TYPE. The bridge cannot know whether the
   lost packet was a BREAK or a PTR_DX, so it cannot select a rule "by
   device family". With one SEQ counter over one link, any gap must
   conservatively do **both** things — release-all for the keyboard, and
   the pointing recovery — and A1 must say so.
2. **"Partial sample" is not a thing the format has.** DX, DY and BTN are
   three independent packets with no start marker, no end marker and no
   stated ordering. The decoder has no sample boundary to discard to.
   Either the amendment defines the grouping (order + terminator, e.g.
   BTN closes a sample) and the model's buffering rule, or it drops the
   word "sample" and specifies per-packet application.
3. **A lost button packet strands a button.** A1 argues correctly that a
   lost displacement is self-limiting ("the guest sees a slightly shorter
   movement"). It does not argue the same for buttons, because it cannot:
   a button is a level, and the mouse's buttons land on `pot_pin` and
   CIA-A PRA, where a stuck "pressed" is exactly the hazard release-all
   exists to kill (contract §4, lines 64-67). A1 exempts pointing types
   from release-all and replaces the protection with "the next PTR_BTN",
   which is unbounded in time **unless BTN is sent every sample** — which
   A1 never states, and which its own link budget silently assumes (the
   "3 packets per sample" of A1.4(B)). As drafted the amendment is
   internally inconsistent between A1.2(6) and A1.4(B).

**What must change:** state the BTN/SW_STATE cadence normatively (every
sample, or on change plus a periodic refresh with its interval), make the
gap rule a single rule that does not require knowing the lost type, and
state the worst-case time a button can be wrong.

### B-4 — A pointing device has no detach event, so unplugging it strands its buttons

The contract's STATUS is keyboard-scoped by construction: contract §3
lines 47-50, and the bridge's implementation
(`src/hal/am_input_bridge.c:89-103`) releases every key in `held[]` and
sets `present`. A1.3 itself proves the point from the other end — it
establishes that `am_hid_mount.h` is *"keyboard-specific by contract"*
and that routing a mouse through it *"would corrupt the keyboard's
attach/detach transitions and release every held key"*. Correct. But
having shown that STATUS cannot carry the mouse, A1 adds no replacement:
the four new types are DX, DY, BTN, SW_STATE and nothing else. Combined
with B-3's removal of release-all for pointing types, unplugging a mouse
with a button down leaves the Amiga seeing that button held forever, with
no event in the protocol that can clear it.

**What must change:** either a fifth type (a pointing STATUS), or a
device-class field in STATUS's ARG with its own release-all semantics for
the pointing model. This is a wire-format decision and belongs in the
amendment, not in Gate 1.

### B-5 — The payload has no unit, and the bound is quoted in a different one

A1.2's table defines `PTR_DX` as *"X displacement this sample, int8 two's
complement, **counts**"* and A1.2(3) calls the payload *"device-neutral
displacements"*. Counts of **what**? The Amiga's quadrature counter is
defined at **200 count pulses per inch** (node0181/node010A, ADR-0033 D3,
and A1.3 quotes the derivation itself). A USB boot mouse reports
displacement at its own, undeclared resolution — commonly several hundred
to a few thousand counts per inch — and the boot protocol carries no CPI
field. Nothing in A1 says whether the RP2040 scales to Amiga counts,
whether the Pi model scales, or whether the implied identity (A1.2(4):
displacement in, phase transitions out) is 1:1.

Consequences, in the Manifest's own priority order (§7.3): **Historical
Fidelity** first — with no scaling rule the guest's pointer moves at an
arbitrary multiple of a real A500 mouse's, which is a guest-observable
divergence with no documented reason; **No Magic** (§7.2) — an
unexplained unit on a frozen wire contract; and the 7,600/s bound A1
quotes is *defined* at 200 cpi, so the bound and the payload are
currently in incommensurable units, which makes A1.4(E)'s budget
comparison and A1.3's margin both unanchored.

**What must change:** the amendment must state the unit of ARG — the
natural answer is "Amiga quadrature counts at 200/inch, the RP2040 having
scaled", which keeps the placement principle (D5: the device-specific
decision lives with the device-facing codebase) and keeps the Pi model
device-neutral as A1 claims it is. Whichever is chosen, it is a wire
property and must be normative here.

### B-6 — "Each is annotated in place" is false of this document

A1 states: *"**Amends D2, D4 and D8.** Each is annotated in place."*
Verified mechanically: **no A1 annotation exists anywhere in the ADR
before line 569.** D2 (`:126-154`), D4 (`:256-267`) and D8 (`:453-456`)
read exactly as ratified; a search for "Amendment A1" or "(A1" over
lines 1-568 returns nothing. A reader arriving at D8 is told "Keyboard
only" with no pointer to the amendment that opens it.

This matters more here than it would elsewhere, for two reasons. This
ADR's own rev 4 exists partly to repair a clause that had been *"spliced
into the middle of this clause, orphaning the ratified obligation beneath
an unratified proposal"* — the same failure mode. And under §6.4 as this
project applies it, a statement that an artefact says something it does
not is blocking, whether the artefact is a manual node or the ADR itself.

**What must change:** either perform the annotations now (marked
PROPOSED, so §11.1 is not disturbed — the code keeps the ratified form
either way), or state the annotation as an obligation of the Gate 3
addendum in the future tense. What is not available is the present tense.

### B-7 — The margin is computed for a call site the input path does not use

A1.3: *"906,800 steps/s ÷ `DRAIN_EVERY 32` = **~28,300 drain calls/s,
3.7×**"*. But the shipped input path is **not** on the drain hook. From
`src/hal/rpi4/main.c:1583-1587`:

```
static void ks_field(void *ctx)
{
    gov_field_paced(ctx);
    kbd_input_poll();                      /* drain UART0 RX into the bridge */
    am_kbd_model_tick(&g_kbd_model, AM_KS_FIELD_US);
}
```

with `#define AM_KS_FIELD_US 19967u` (`main.c:1146`) — **~50.08 calls per
second** — and that order is itself pinned by
`tests/check_input_integration.sh` clause (2). The drain callback passed
to `guest_run_kickstart` is `audio_drain_cb` (`main.c:2448`), which
touches no input. So the figure A1 offers as the margin for the path it
is extending is off by a factor of ~566, and the real delivered cadence,
~50/s, is *worse* than the "once per vertical blank" sampling ADR-0033 D3
explicitly rejects as *"short by ~127×"*.

A1 contains both facts — the 28,300 in one bullet of A1.3 and the
"ticked from `main.c`'s field hook at 19,967 µs" in the next — and never
notices they are about different call sites.

The repair is available and A1 nearly has it: **under A1.2(4) the model
expands one displacement into N successive seam calls inside a single
tick**, so ADR-0033 D3's granularity contract ("present each DISTINCT pin
state once") is discharged by the model's internal loop, and the tick
rate bounds *latency and quantisation*, not lost counts. That argument
changes what must be measured at Gate 4 — and ADR-0033 D3's trigger
requires this release to *"restate this contract and measure against
it"*, so getting the restatement right is the obligation, not an
optional tidy-up.

**What must change:** delete or re-site the drain-call figure; state the
cadence of the pointing model's tick and poll explicitly (field hook,
i.e. ~50 Hz, unless the amendment moves it); restate the granularity
contract as discharged inside the model; and name what Gate 4 measures
(delivered phase transitions per second at the seam, plus the worst-case
input-to-guest latency at the field cadence).

---

## 4. Conditions (non-blocking, all must be applied)

**C-1 — The arithmetic is right; one attribution is not.** Recomputed:
200 × 38 = 7,600 ✓. 115200 8N1 = 11,520 B/s ✓. 125 Hz × 3 packets × 5 B =
1,875 B/s = 16.3 % ✓. Alternative (E): 7,600 × 5 = 38,000 B/s ÷ 11,520 =
3.30× ✓ ("over budget by 3.3×" ✓). The margin's *provenance* is
defective: A1 pairs **26,916,013 steps** with **29,681.5 ms**, and those
come from two different lines of the same capture —
`releases/R0446_Denise_Deferred_Quiet_Run/docs/gate5_reading.md:23-24`
gives the `[run]` lines as `steps=26885971 cck=134784170` and states the
26,916,013 figure separately for the timed guest, while the 29,681.5
median (line 11) is of the six `none` `wall_ms` readings. Correct
pairing: 26,885,971 / 29.6815 s = 905,817 steps/s ÷ 32 = ~28,307 calls/s
— 0.1 % away, so nothing downstream moves, but the reading must cite one
run line. This is the same class of defect this release's Gate 0 has
already withdrawn four times in a day.

**C-2 — 7,600/s is per axis.** node010A's derivation is over one 8-bit
counter (128 counts). A diagonally-moving mouse transitions both axes
independently, so the number of *distinct pin states* per second — which
is what the seam contract counts
(`include/aminds/am_chipset.h:3715-3717`) — approaches 15,200/s at the
same velocity. ADR-0033 ratified 7,600 and this review does not reopen
it; but A1 is the artefact that owes D3's restatement, so it must say
per-axis or total explicitly.

**C-3 — The F-5 precedent is real but overstated.** The removal is
verifiable (`include/aminds/am_kbd_model.h:94-100`: the kind
*"contradicted D2 outright and was a transport for $78 — the one code
D3.6 refuses to model"*). But the D2 sentence it enforced is specifically
about keyboard special codes being *"generated inside the CIA-A model as
consequences of the keyboard↔Amiga serial contract"*. Extending it to
quadrature phases is a good **analogy**, not "the rule … already
established here". A1's own SW_STATE undercuts the absolute phrasing: for
the joystick the packet *does* carry the very pin states the seam
consumes. Reword to the rule that actually holds: **device actions and
absolute device states are transported; sequences the model derives from
them are not.** The decisive arguments for the mouse are A1.4(E)'s budget
and D3's granularity contract, and they are enough.

**C-4 — §16.3: the codec is spelled nine times, not twice.** Beyond
`include/aminds/am_packet.h:22-23,47-52` and
`docs/adr/packet_contract_rp2040_pi.md:36-37,87,98-102`, three frozen
release copies carry the same TYPE table at `:36`, the ARG row at `:37`
and the enum at `:87`:
`releases/R0419_CIA_A_Serial_Shift/specs/packet_contract_rp2040_pi.md`,
`releases/R0422_Input_HAL_Bridge/specs/…`,
`releases/R0424_RP2040_Firmware/specs/…`. A1's acceptance item 4 pins
"the two spellings" and would leave seven unpinned copies contradicting
the header. The amendment must state the disposition: the release copies
are frozen artefacts under §11.2 and should **stay as they are**, with
the divergence recorded once; the guard's scope must then name exactly
the files it pins (the header and the `docs/adr/` companion) and say why
the others are excluded — the same shape `check_bus_discipline.sh` uses
when it names its exclusions.

**C-5 — Under-specified encodings, five items.** (i) Reserved bits:
`PTR_BTN` bits 3-7 and `SW_STATE` bits 6-7 have no stated value and no
validator behaviour. (ii) `am_pkt_valid` bounds TYPE only
(`am_packet.h:51`), so a malformed ARG on the new types is accepted;
acceptance item 3 tests the TYPE bound alone. (iii) `0x80` = −128 needs
an explicit statement of the model's handling. (iv) The existing bridge
masks ARG with `0x7F` for MAKE/BREAK (`am_input_bridge.c:78,82`, pinned
by `test_input_bridge.c:120-136`); the new types must **not** be masked,
and that must be stated because the precedent points the other way.
(v) Polarity: the wire says "1 = pressed/closed" while `pot_pin` is
documented "0 = pulling low / pressed" (ADR-0033 D1 row 7,
`include/aminds/am_chipset.h:2300`) and `joy_pins` "open reads 1"; the
inversion is the model's, but stating it in the amendment is what keeps
it from being rediscovered as a defect.

**C-6 — The bridge's new seam is unnamed.** `am_input_bridge.h:33-34`
types both sinks `am_kbd_event_t`/void and the header includes
`am_kbd_model.h`. A1.2(5) creates a sibling model but never says how a
decoded pointing packet reaches it — a third sink, a second bridge
instance, or a widened event union. Since the claim being made is "D2's
layering is preserved **exactly**", the seam through which it is
preserved must be named. In the same place, acknowledge that D2's
enumeration of Ordered Input Event kinds (`ADR-0034:136-137`) gains a
sibling family.

**C-7 — The guard account, three corrections.** (i) *"`check_bus_
discipline.sh`'s directory sweep (every `src/machine/*.c` but
`am_memory.c` and `am_chipset.c`)"* describes **check (4) only**; there
are four directory sweeps with three exclusion sets — check (4) excludes
`am_memory.c`/`am_chipset.c` (lines 200-204), checks (5) and (6) exclude
`am_bus.c`/`am_chipset.c` (269-281, 357-361), check (7) excludes
`am_memory.c`/`am_cpu.c` (432-436). (ii) Checks (2) and (3) are
**list**-based (lines 106, 145) and the new model will not be on the
list — correct, since it is not a per-CCK participant, but the script's
own words make that *"the moment to ask what a new participant may
reach"*, so record the decision rather than pass over it.
(iii) `tests/check_input_integration.sh` is not mentioned at all, though
it is the guard on the file the new model must be wired into: clause (1)
pins that nothing sits between the keyboard's init and bind (lines
68-85), clause (2) pins `ks_field`'s order gov→poll→tick (88-99). Adding
a pointing poll/tick is compatible with both, but a paragraph headed
"checked before implementation" must have checked it. **A1's own
self-correction about `am_drive.c` is accurate** and is confirmed: the
phrase *"still calls no `am_bus_*` or `am_cia_*`"* is the script's
description of `am_drive.c` at lines 43-45, not a rule it enforces.

**C-8 — `CFG_TUH_HID 4` "already admits both devices" is unsourced.**
The only evidence in the tree is
`firmware/rp2040/include/tusb_config.h:18` (*"up to 4 HID interfaces"*),
and the firmware's two readings of it disagree:
`am_hid_mount.h:29-31` reads it as *"Four interfaces per device"*, while
`firmware/rp2040/src/main.c:60-73` records that one keyboard *"routinely
presents three"*. Under a global reading, three keyboard interfaces plus
one mouse interface is exactly the ceiling, and a four-interface keyboard
puts the mouse over it — silently. §6.4: investigate against the TinyUSB
source at Gate 1; do not assert it here.

**C-9 — The release that carries the amendment has no Release Document,
and the release that consumes it is unregistered.**
`releases/R0471_Mouse_Delivery_Path/` contains only
`docs/research_gate0.md`, where R0469 and R0470 each carry
`RXXXX_Name.md` plus `specs/`. §11.1 puts the Active Release Document
second in the authority order, above specifications and tests, and §28.3
requires the release definition (objective, outcome, affected subsystems,
excluded functionality, validation expectations). Separately, **R0472
appears in A1 and in the Gate 0 record and has no row in
`PLATFORM_INPUT_MILESTONE_STATE.md`** — the §28.3 split is asserted in
two artefacts and registered in none.

**C-10 — CC-35 is unaddressed for the joystick, and it is this release's
to answer.** A diagonal press on `SW_STATE` changes both pins of one pair
in one packet: ADR-0033's delta-2 case, where hardware never sees a
simultaneous change (node0038's opposite CCK phases) and the seam applies
CC-35's convention. The pointing model could instead present the two
single-pin intermediate states and never reach CC-35 — more faithful, and
it would retire an exposure — but the sample order is exactly what CC-35
records as unsourced. A1 should state which it does; ADR-0033 D3's
trigger names this release.

**C-11 — The RP2040 side's placement is undecided.** D5's placement
principle decided, for the keyboard, what the MCU owns. A1 establishes
that `am_hid_report.c` is keyboard-only and the mouse boot report is a
new path, but never decides what the RP2040 owns for a pointing device:
accumulation between reports, coalescing, rate limiting, scaling (see
B-5), and whether BTN is emitted per sample or per change (see B-3).
That is the same class of decision D5 made, and it belongs in the
amendment.

---

## 5. Question 3 — is the "expansion in the model" claim supported by its cited precedent?

**Partly; the conclusion is right, the citation is over-broad.** See C-3.
The stronger supports, which A1 has and should lead with: ADR-0033 D3's
ratified placement of the step *inside* the seam
(`include/aminds/am_chipset.h:3707-3717`, and the implementation at
`src/machine/am_chipset.c:3639-3706`), which makes the phase sequence a
property of the seam's caller and not of a wire; and A1.4(E)'s budget,
which is arithmetically correct. The F-5 analogy is worth keeping as
corroboration, not as the rule.

## 6. Question 4 — is the SEQ-gap rule sound for both families?

**No.** See B-3: undecidable at detection, presumes an absent grouping,
and drops button state with no bound. The keyboard half is unchanged and
remains sound (`am_input_bridge.c:68-72` with `release_all` at 43-53).

## 7. Question 7 — is the §16.3 treatment sufficient?

**No.** See C-4. A1 correctly identifies the hazard and correctly names
`am_packet.h` normative — that part is a genuine improvement over the
status quo, in which the two copies are equal in authority and neither is
guarded (verified: no `am_pkt` match anywhere in `tests/*.sh`). It is
insufficient only in scope: seven further spellings exist.

## 8. Question 8 — is the §28.3 split correct?

**Yes in principle, with two repairs.** Mouse and joystick each meet at
least one §28.3 criterion (a new machine capability; new acceptance
tests), so §28.3 forbids bundling them, and one shared amendment to a
*frozen cross-codebase* contract is better than two flag days. Repairs:
(i) B-2 falsifies "R0472 consumes it unchanged"; (ii) C-9 — R0471 needs
its Release Document and R0472 needs a register row before either claim
is real. One further point to record rather than change: R0471 will ship
`AM_PKT_SW_STATE` with no device behind it, so its acceptance must cover
SW_STATE's decode path (round-trip and the bound) even though nothing
produces it until R0472.

---

## 9. Architectural boundaries touched

| Boundary | Touched? | How |
|---|---|---|
| **§14.2 Layer Responsibility** | Yes, correctly | The HAL produces ordered events; the model mutates the machine. A1.2(5) preserves it by adding a sibling model rather than letting the driver poke seams — the correction of the Gate 0 record's withdrawn "local composition in `main.c`". |
| **§14.3 No Leakage** | Yes, at risk via B-5 | With no unit rule, a *host device's* CPI becomes a property of the emulated machine's pointer speed — platform detail leaking into the machine model. |
| **§14.4 HAL Boundaries** | Yes | "Input acquisition" is a named HAL responsibility; the new family sits behind the same interface shape. No new HAL surface is created — C-6 asks only that the existing one be named. |
| **§15.6 State Ownership** | **Violated as drafted** | B-2: two models writing one whole-register `pot_pin`. Also note the good precedent A1 inherits — D9.4/D9.7 moved phase and pulse state to the pin's owner for exactly this reason. |
| **§16.2 Component Isolation** | Yes, at risk | B-2 makes two device models mutually observable through a shared register they both overwrite. |
| **§16.3 No Hidden Coupling** | Yes, partly repaired, partly widened | C-4 (nine spellings); B-2 (an implicit path between two models); B-3 (a recovery rule whose behaviour depends on an unstated cadence). |
| **§16.4 / §17.5 Event ordering** | Touched, unaddressed | Two event families share one SEQ stream and one boundary; A1 says nothing about ordering *between* families. State that the link's order is the ordering, and that it is preserved through the bridge. |

## 10. §7.3 priority-order assessment

- **Historical Fidelity** — the design is capable of full fidelity (the
  model generates every phase, so counts are exact and CC-35 can be
  avoided entirely, C-10), but B-5 leaves the pointer's *speed*
  undetermined, which is guest-observable. Not yet satisfied.
- **Architectural Correctness** — B-1, B-2, B-4, C-6. The shape is right;
  the seams are not fully worked out.
- **Maintainability** — helped by naming a normative spelling; hurt by
  C-4's seven unaddressed copies.
- **Reproducibility** — unaffected: the transport carries no timing, the
  model is deterministic, host-testable, and A1's acceptance set
  (round-trip, bound, mutation discipline) is the right shape.
- **Performance** — not a constraint here; the link budget (16 %) is
  comfortable and correctly computed.
- **Development Convenience** — correctly subordinated: A1 declines
  packet v2 for stated reasons rather than convenience, and keeps it in
  reserve.

## 11. Does this need a new ADR? (§7.5)

**No — an amendment to ADR-0034 is the right instrument, and here is why
that is a conclusion rather than a default.** §7.5 requires a record
carrying problem, alternatives, chosen solution, consequences and future
implications, *understandable independently of its author*. The change
extends an existing decision's scope (D8) and amends one property of an
existing decision (D4) on a surface ADR-0034 already owns end to end;
ADR-0034's own *Future Implications* pre-names this exact route; and
ADR-0056 A1/A2/A3 establish the in-release amendment procedure this
project uses for precisely this situation (blind Gate 2 → ratification →
Gate 3 addendum), which A1 cites accurately. A separate ADR would split
one wire contract across two records — the failure mode ADR-0033 rev 3
was rejected for ("the C-13 clause existed in two disagreeing copies").

**But the amendment is not sufficient as scoped:** B-1 shows it must also
amend **ADR-0055 D5**, and that annotation is a second
Architectural-Authority item for the same ratification. A1 currently
claims it touches nothing outside D2/D4/D8.

## 12. Does anything send the release backward?

**Yes, two things — to Gate 1 and to Gate 0 respectively, not to a
redrafted A1 alone.**

- **To Gate 1 / release definition:** C-9. R0471 has no Release Document.
  The amendment cannot be "carried by R0471" in the §11.1 sense until
  that document exists and states the scope B-1 and B-2 enlarge.
- **To Gate 0, narrowly:** B-5's unit question is a *research* question
  about the device side (what the boot protocol reports and at what
  resolution), and the port question A1.2(7) defers is already recorded
  as blocked on an RKM corpus that is not on this machine. Neither is a
  full Gate 0 re-run; both are additions to the existing record, and the
  port one is correctly identified as blocked rather than guessed.

Two scope items that A1 should surface for Francesco rather than absorb:
the second caller of `am_cia_port_a_input_bits` (B-1) and the choice
among B-2's three resolutions — both are §6.3 calls.

## 13. What A1 gets right, recorded so the redraft does not lose it

Option (A) over (B) and (C) is well argued and matches the route the
ratified ADR pre-named; the packetizer really is untouched (verified);
the separate-model decision is correct and is itself the product of a
withdrawn claim, which is the discipline working; the `am_hid_mount`
device-class finding is correct and well-evidenced; the `am_drive.c`
guard self-correction is accurate; the observation that nothing currently
pins the type bound is true and acceptance item 3 is the right repair;
the alternatives section records what was actually considered, as §7.5
asks; and the amendment states plainly that it may be the wrong draft if
the session misread Francesco's instruction (A1.6.1), which is the right
thing to have written down.

---

## Gate 2 verdict — recommendation to Francesco

**FAIL.** Not because the design is wrong — the direction should survive
— but because the text proposed for ratification would, as written, put
into a frozen two-codebase contract: a path that fails `verify` against a
ratified Decision (B-1), a second owner for a whole-register seam (B-2),
a recovery rule that cannot be implemented as specified and loses button
state (B-3), a device that cannot be unplugged safely (B-4), a payload
with no unit (B-5), a false statement about its own document (B-6), and a
margin computed for the wrong call site (B-7).

**To re-attempt Gate 2, revision 2 must:** resolve B-1 through B-7,
apply C-1 through C-11, and come with R0471's Release Document in place.
The re-attempt should be blind again, per this project's standing rule
for new-architecture ADRs.

*Reviewer's note on scope: this review re-derived every numeric claim and
re-read every cited artefact. Where it says a file says something, the
file was opened at the line given.*
