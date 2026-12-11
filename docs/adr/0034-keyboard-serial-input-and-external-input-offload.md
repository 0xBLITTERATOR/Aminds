# ADR-0034 — Keyboard Serial Input and the External-Input Offload

- **Status:** **RATIFIED by Francesco, in writing, 2026-08-29** — rev 4.
  **D9 (the keyboard↔CIA binding seam and the power-up synchronization
  phase) was ratified separately on the same day**, after R0420's Gate 2
  found that leaving the seam's ordering implicit had produced a
  permanent keyboard deadlock on the ordinary boot path.
  **D1 (variant B: the RP2040 decodes HID and emits an event stream;
  the Pi consumes events, never a bit-level wire) is ratified**, which
  was the Architectural-Authority decision (§6.3) no Gate could make.
  The Gate 0 primary-source record exists
  (`releases/R0419_CIA_A_Serial_Shift/docs/research_keyboard_serial_ground_truth.md`
  rev 2, findings F-KB1…F-KB11); every `[G0]` tag is discharged against
  it or recorded as an open source gap. R0419's Gate 2 returned PASS
  WITH CONDITIONS and rev 3 applies the conditions touching this ADR.
  **What ratification does NOT close**, and is listed so it is not
  mistaken for closed: the A500 `/KBRST` source gap (D3.6 — owner
  Francesco), the overflow drop policy (a convention for R-b), and the
  oracle's reset conventions.
- **ADR number:** **0034, definitive.** The Input milestone's first
  release (R0419) claims it, per rev 1's own provision.
- **Release:** the first release of the **Input milestone**, which this
  ADR opens. D7's decomposition stands (R-a…R-e); **R-a is R0419**,
  implemented and green.
- **Ground truth — no longer provisional.** The Gate 0 record sweeps
  the AHRM's Appendix G (keyboard, ten nodes), chapter 8's keyboard
  section, and the Appendix F serial/ICR/control leaves, with DiagROM
  as the R0415-approved Family B cross-check. The two families agree
  on every point where they overlap. What rev 1 built from repository
  documents plus the supplied adapter proposal is now either sourced
  or marked as a gap; nothing below rests on the proposal alone.

**What the Gate 0 record changed in this ADR:**

1. **D3.1's encoding knob is CONFIRMED UNCHANGED** — `SDR = ~rol(code,1)`
   (F-KB2). The proposal's `am_encode_byte` plus the active-low
   inversion was right. Rotation and MSB-first framing are
   transcriptions; the inversion is a derivation whose chain is
   written out, and DiagROM's independent `~ror(SDR,1)` recovery
   inverts to exactly the same value.
2. **D3.4's open question is answered:** the special codes DO travel
   through the same rotation (F-KB5, node017B verbatim).
3. **D3.6 is materially weakened, and honestly:** the AHRM documents
   the reset-warning/hard-reset path **and excludes the A500 from it**
   (F-KB10). See the amended D3.6 below.
4. **The keyboard buffer depth is sourced at TEN keycodes** (F-KB11),
   not the reference oracle's 16 — a divergence for R-b to close.
5. **The handshake mechanism is now sourced**, not assumed: SPMODE
   (CRA6) toggling drives the open-drain SP line, corroborated by
   DiagROM's own `bset #6 / bclr #6` (F-KB6).

## Context

The keyboard is the one CIA-A serial surface still unmodelled. ADR-0022
stores SDR but performs no serial clocking; CNT idles high; the SP
interrupt never fires. ADR-0033 modelled the parallel/analog input
surfaces (pot counters, quadrature counters, the digital buttons via
CIA-A PRA) and set the seam pattern, but explicitly left the
host-input bridge to a later release. This ADR covers the **serial**
surface — the keyboard — and decides **how an external USB keyboard
reaches it**.

Requirement (from Francesco): a USB keyboard usable as A500 input,
behaviourally **indistinguishable** to guest software and **at least as
fast** as a real A500 keyboard.

The decisive framing, which orders every decision below: on an
emulator the only observer is the **guest** (Kickstart/AmigaOS), and
the guest sees the **CIA-A registers and the SP interrupt — never the
KCLK/KDAT wire**. Therefore keyboard fidelity is a property of the
**Virtual CIA-A serial-receive model**, below which the transport is
invisible. It is invisible twice over, because the **Deterministic
Event Boundary re-quantizes** every input to the scanline (~64 µs)
regardless of transport, so a faithfully reproduced 60 µs/bit wire
would have its timing discarded at the boundary anyway. A real A500
keyboard is itself ~1–2 ms/keystroke (matrix scan + serial send), so
"as fast as an A500" is a low bar that every candidate meets; the real
contest is **fidelity + determinism + risk**.

## Alternatives Considered

- **A — RP2040 wire-protocol emulator** (the supplied proposal). The
  RP2040 is clock-master and speaks KCLK/KDAT; the Pi samples the wire
  and drives the emulated CIA's CNT/SP shift-in plus the handshake.
  *Pros:* topological "historical resonance" (an external MCU speaking
  serial to the CIA, as the real A500 keyboard does); the same Pi-side
  receive path could accept a genuine Amiga keyboard.
  *Cons:* the wire fidelity is invisible to the guest **and**
  re-quantized away at the event boundary; it forces tight (~20 µs)
  real-time GPIO sampling on the Pi — the largest source of jitter,
  latency and defect surface; and driving CNT/SP edges directly would
  violate "No physical input driver directly changes CIA state" unless
  the wire is first decoded into ordered events — at which point it is
  variant B with a worse, riskier front end.
- **B — RP2040 decoded-event offload** (**chosen**). The RP2040 owns
  the USB stack and emits a **fixed-format event stream** over
  UART/SPI; the Pi's HAL turns each packet into an **Ordered Input
  Event → Deterministic Event Boundary → Virtual CIA-A keyboard
  model**. *Pros:* it feeds the fidelity-bearing layer directly and
  deterministically; no analog wire sampling; it natively solves USB
  (the actual requirement); it matches §A.4's intended shape for the
  RP2040 variant and ADR-0033's seam/bridge pattern. *Cons:* a second
  firmware codebase (its own provenance and versioning); and the CIA-A
  model must still reproduce the wire **encoding** in the SDR value and
  the handshake flow-control — but that is cheap, deterministic, and
  required by every variant regardless.
- **C — GPIO-native** (the §A.4 base path). No RP2040; the Pi samples
  a **real Amiga keyboard's** serial protocol on GPIO. *Pros:* with a
  genuine A500 keyboard it *is* the real thing. *Cons:* it does not
  address USB at all by itself; it carries the same tight wire-sampling
  burden as A; it requires physical A500 keyboard hardware.

> **[Amended by ADR-0034 A2 (R0566), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); placed 2026-11-23.]** **Variant D, added after C** (A2.2 (1); A2.8 row 1). A, B and C's texts above are unchanged.
>
> **D — Pi-native HID decode** (Roadmap v2.3; his Q2 a). The Pi reads the USB devices itself, through the VIA VL805 xHCI controller behind the BCM2711's PCIe, and **a worker on core 3** decodes HID and emits **the same fixed-format event stream** — the same frames, from the same portable units — into an in-memory link (his Q2 a: "over a memory link"). How core 0 reads that link, and every other shape of D's parts, is the Roadmap's plan (v2.3 §9B) and binds nothing here (A2.4). *Pros:* no external MCU, no cable, no second power and flash path; the 434 µs a packet the UART costs is gone; the units are the ones B already runs. *Cons:* the largest platform work the project has taken on (PCIe, xHCI, the hub and its transaction translator), on a controller with no public datasheet, whose register facts rest on hypothesis-grade sources confirmed on the board (ADR-0088 S2, S4); a fourth core in use.

## Decision

**D1 — Adopt variant B. RATIFIED 2026-08-29.** The external USB keyboard is handled by an
RP2040 that decodes HID and emits a fixed-format **event** stream; the
Pi consumes events, not a bit-level wire. Rationale: indistinguishability
is decided at the CIA-A model, which B feeds most cleanly and
deterministically; A's and C's wire fidelity is not guest-observable
and costs real-time risk; B is the only candidate that natively solves
USB. This was the Architectural-Authority decision reserved to Francesco
(§6.3), and he ratified it in writing on 2026-08-29. The variant is
now fixed: R-c consumes packets, R-d produces them, and no release may
reintroduce wire-level sampling on the Pi without reopening this ADR.

> **[Amended by ADR-0034 A2 (R0566), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); placed 2026-11-23.]** (A2.2 (1); A2.8 row 2) **D is adopted as the target variant of the *Native USB Input* milestone; B stays ratified and buildable.** Exactly **one input source per image, chosen at build time** (his Q5 a): UART0 (B) or the in-memory link (D). **B is the default until P6**, which switches the default by its own text; B then stays the rollback until the closure of the first milestone opened after P6's freeze (N3 a), after which a release removing it is proposed to him. **Until P6 the default images are byte-identical to the images before the milestone.** D is realised in parts, each entering by its own text (A2.4); A2 builds none of it. **D1's prohibition stands word for word:** "no release may reintroduce wire-level sampling on the Pi without reopening this ADR"; D samples no wire.

> **[Annotated by ADR-0090 A6 (R0577), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); placed 2026-12-02; IMPLEMENTED and FROZEN 2026-12-02 (R0577).]** (ADR-0090 A6.8, A6.1; SPEC 18 row 9) P6 switches the default by its own text: from R0577 the shipped image's input source is the virtual wire (D) and the RP2040 image (`-DAMINDS_USB_HOST=OFF`, the file kernel8-r0575-shipped.img) is the other (B, the rollback); still exactly one input source per image. The text above is not removed.

> **[Annotated by ADR-0034 A2 (R0566), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); placed 2026-11-23.]** (A2.2 (1); A2.8 row 7a) *"B is the only candidate that natively solves USB"* is true of the three variants D1 weighed, A, B and C; D, weighed by A2, also solves USB natively, on the Pi. The sentence is not rewritten.

**D2 — Layering and invariant.** The path is fixed as:
`USB keyboard → [RP2040: HID decode + keymap + packetizer] → UART/SPI
→ Pi Platform Driver → HAL → Ordered Input Event → Deterministic Event
Boundary → Virtual CIA-A keyboard-receive model`. The invariant "No
physical input driver directly changes CIA state" holds: the driver
produces ordered events only; the CIA model is mutated solely at the
event boundary, with scanline-boundary visibility (reusing ADR-0033's
seam-driven, "seen on the next line, deterministically" discipline,
§16.4). The keyboard adds a **serial-receive seam** on CIA-A, the
serial analogue of ADR-0033's parallel/analog seams.

> **[Amended by ADR-0034 A2 (R0566), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); placed 2026-11-23.]** (A2.2 (2); A2.8 row 3) Under D the path is: `USB device → [VL805 xHCI, PCIe] → [core 3: HID decode + keymap + packetizer, the virtual keyboard MCU] → in-memory link → Pi Platform Driver (core 0) → HAL → Ordered Input Event → Deterministic Event Boundary → Virtual CIA-A model`. **Everything from the Platform Driver on is B's path, unchanged.** The boxes before it name parts, not their shapes: how the worker runs, what the link is and how core 0 drains it are decided by the releases of A2.4. The invariant *"No physical input driver directly changes CIA state"* holds for both paths, word for word: the core-3 worker produces packets only, and never calls the port, a model or a seam.

*(**Annotated at R0471's Gate 3, 2026-09-19, under Amendment A1 revision 8.**
The invariant is unchanged and is now carried by a SECOND model: the
controller-port pointing/switch model, `src/machine/am_pointing_model.c`. The
mouse could have been a local composition calling the three ADR-0033 seams from
`main.c`, and this Decision is why it is not — the shipped code honours the
invariant literally, with no `am_cia_*` or `am_chipset_*` call anywhere in
`src/hal/`, and R0471 keeps it that way. The pointing event kinds are
{DX, DY, BTN, SW, DEV_STATUS}, delivered on a third sink of the same bridge.)*

The Ordered Input Event kinds are **{MAKE, BREAK, RESET, STATUS}**
(D4's packet types). **The seam-call contract (rev 3):** the event
boundary must present each distinct input state to the model once —
the same obligation ADR-0033 D3 states for the quadrature seam, and
for the same reason. On the CIA side R0419 makes it concrete: a
skipped CNT rising edge is a lost bit, exactly as on the wire.
**And it inverts for output mode:** when SDR output is eventually
modelled, Timer A *is* the timebase and CNT becomes an output, so
that direction takes the `am_chipset_serial_rx` shape (set state, let
the tick consume it) and must NOT be folded into R0419's input seam
by symmetry. MAKE/BREAK carry an Amiga raw key code; RESET is
the distinct `/KBRST` request (never an SDR byte); STATUS carries
keyboard attach/detach (detach ⇒ release-all). The keyboard **special
codes** (`$FD/$FE/$F9/$FA`) are **not transported** — they are
generated *inside* the CIA-A model as consequences of the keyboard↔Amiga
serial contract (power-up on machine reset, lost-sync on a missed
handshake, overflow on the model's own queue). This is why the model is
transport-agnostic: the link carries only what a key did.

**D3 — Fidelity lives in the Virtual CIA-A keyboard-receive model.**
This model, not the transport, is the correctness contract, and its
guest-observable behaviours are the specification. Each item now
carries its Gate 0 finding; the one that could NOT be closed says so:
  1. **SDR content**: the value a real CIA would have shifted in — i.e.
     the transmitted **bit order** (the rotation captured by the
     proposal's `am_encode_byte`) **combined with the active-low
     inversion** of KDAT, so that the guest's own de-rotation/complement
     recovers the raw key code. Injecting the "clean" code would break
     Kickstart. **CONFIRMED (F-KB2): `SDR = ~rol(code,1)`.** node0173
     gives the transmitted order 6-5-4-3-2-1-0-7; node0140 gives the
     MSB-first framing that makes that a rotate-left-by-one in SDR;
     node0173's active-low KDAT plus node0197's KDAT→SP wiring gives
     the complement. DiagROM independently recovers with
     `~ror(SDR,1)`, the exact inverse.
  2. **SP interrupt** raised after 8 bits. **CONFIRMED (F-KB4)** —
     node013F, verbatim: "After eight CNT pulses, the data in the
     shift register is dumped into the serial data register and an
     interrupt is generated." Two structural consequences now binding:
     the shift register and SDR are **separate** (SDR changes only on
     the eighth pulse), and the interrupt is ICR **bit 3**
     (node0143's bitmap). Implemented and tested at R0419.
  3. **Handshake flow-control**: no new SP is presented until the
     previous byte is acknowledged; a source that outruns the guest
     yields a keyboard-buffer-overflow `$FA`. **CONFIRMED (F-KB6,
     F-KB7, F-KB11)** — the handshake is the guest pulsing SP low
     (node0198) for ≥85 µs (node0173), realized as the SPMODE toggle;
     the deadline is 143 ms (node0176); the keyboard's type-ahead
     buffer is **ten keycodes** (node0198). **R-b must adopt ten**, not
     the reference oracle's sixteen; the *drop policy* on overflow
     remains unsourced and is a convention for R-b to row.
  4. **Power-up key stream** `$FD … $FE`; **lost-sync** `$F9`.
     **CONFIRMED (F-KB8, F-KB7, F-KB5).** The order on lost sync is
     `$F9` **then** the retransmit (node0176). node0177 adds a
     constraint rev 1 did not have: the keyboard **must not** send
     `$F9` after re-synchronizing due to a power-up or restart — only
     after a handshake time-out. Special codes share the rotation
     (node017B), so they pass through the same knob.
  5. **Caps Lock** behaves as a locking key. **CONFIRMED (F-KB9)** —
     node0175: it "generates a keycode only when it is pushed down,
     never when it is released. However, the up/down bit is still
     used. When pushing the Caps Lock key turns on the Caps Lock LED,
     the up/down bit will be 0; when pushing Caps Lock shuts off the
     LED, the up/down bit will be 1." This *confirms rev 1's
     placement*: the lock is a keyboard-side decision and the Amiga
     side sees an ordinary code, so the CIA-A model needs no Caps Lock
     logic at all. **Placement (rev 1): realized keyboard-side
     (RP2040)**,
     historically faithful — the A500 keyboard MCU owns the lock and
     its LED. The CIA-A model is **agnostic**: it receives ordinary
     MAKE/BREAK of code `0x62` with the lock state in the up/down flag
     and just transmits it. Tested in R-d (the RP2040 firmware), not in
     the CIA-A oracle.

     > **[Annotated by ADR-0034 A2 (R0566), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); placed 2026-11-23.]** (A2.2 (3); A2.8 row 4) The placement reads **keyboard-side (the virtual keyboard MCU)**: the portable units of `src/hal/usbhid/`, run on the RP2040 under B and on core 3 under D. "Tested in R-d (the RP2040 firmware)" is history and stays.
  6. **Ctrl+Left-Amiga+Right-Amiga → reset** via the A500 `/KBRST`
     path. **Placement (rev 1, unchanged): combo detection is
     keyboard-side (RP2040)**; it emits a distinct **RESET** event. The
     CIA-A model receives that event and asserts `/KBRST` out-of-band —
     it never encodes a reset as an SDR byte.

     > **[Annotated by ADR-0034 A2 (R0566), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); placed 2026-11-23.]** (A2.2 (3); A2.8 row 4) The placement reads **keyboard-side (the virtual keyboard MCU)** (`am_kbd_state`, in `src/hal/usbhid/`).

     **NOT CLOSED AT GATE 0, and the gap is wider than rev 1 assumed
     (F-KB10).** rev 1 suspected the keep-KCLK-low path "is not the
     A500's". The corpus is blunter than that. node0178 (Reset
     Warning) opens: *"This feature is available on some A1000 and
     A2000 keyboards. You cannot rely on this feature for all
     Amigas."* node0179 (Hard Reset) opens: *"Hard Reset happens after
     Reset Warning. **Valid for all keyboards except the Amiga
     500.**"* So for the A500 — this project's only in-scope machine
     (Roadmap §12) — the AHRM **documents no reset path at all**. It
     is not that the A500 uses a different documented mechanism; it is
     that Appendix G excludes the A500 from the one it documents and
     offers no replacement.

     **What this ADR therefore decides, and what it refuses to
     decide.** Decided: RESET stays an out-of-band Ordered Input Event
     with no SDR encoding. That shape is what *survives* the gap — it
     asserts a line rather than transmitting a byte the corpus does
     not license, so R-b can be built without inventing anything.
     Refused: modelling `$78` plus the two-warning-code / 250 ms /
     10-second sequence as if it were the A500's, which would be
     fabrication (§6.4) dressed as fidelity. **Owner: Francesco.
     Trigger: an A500 schematic or other primary source for `/KBRST`,
     or an explicit decision to adopt the A1000/A2000 sequence as a
     recorded divergence.** Until then R-b implements the event and
     the line, and nothing about `$78`.

  7. **Multi-key serialization**: simultaneously pressed keys arrive as
     a sequence (~one code per handshake cycle), never as several
     make-events in a single scanline.
This set is **variant-independent**: it must be built and it carries
the indistinguishability whether the upstream is A, B or C.

**Placement principle (rev 1).** Everything a real A500 *keyboard MCU*
owns — keymap, Caps Lock locking, the reset combo — lives on the RP2040
(D5). Everything the *Amiga/CIA* side observes — SDR, SP, handshake
flow-control, the `$FD/$FE/$F9/$FA` stream, `/KBRST` — lives in the
CIA-A model. The dividing line is the D4 packet: it carries key
actions, never keyboard-internal decisions. This keeps each half
historically faithful and independently testable.

> **[Amended by ADR-0034 A2 (R0566), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); placed 2026-11-23.]** (A2.2 (3); A2.8 row 5) The principle reads: Everything a real A500 *keyboard MCU* owns lives in **the virtual keyboard MCU**: the portable units of `src/hal/usbhid/` (A2.3), run by a producer — **on the RP2040 under B, on core 3 under D**. Everything the *Amiga/CIA* side observes — SDR, SP, handshake flow-control, the `$FD/$FE/$F9/$FA` stream, `/KBRST` — lives in the CIA-A model. The dividing line is the D4 packet: it carries key actions, never keyboard-internal decisions.
>
> What the virtual keyboard MCU owns, restated whole: the keymap (`am_keymap`); Caps Lock locking (D3.5) and, under D only, its LED (named, decided at P4); the reset combo (D3.6; `am_kbd_state`); the usage-to-host-function table (ADR-0086 D1.1; `am_hostmap`); the HID report's set-to-edge conversion and the interface-mount count (`am_hid_report`, `am_hid_mount`); the mouse's CPI conversion to Amiga counts (A1.2 (15); `am_mouse_report`); the pad mapping, the report-descriptor walk and the Competition Pro's stored descriptor (`am_pad_report`, `am_hid_descriptor`, `am_pad_quirk`); the packetizer (`am_packetizer`). The duties its producer's glue realises, not a unit, are listed in A2.2 (3).

*(**Annotated at R0471's Gate 3, 2026-09-19.** The type set below is marked
"(rev 1)" and is now NINE, not four: Amendment A1 adds `PTR_DX` 0x05, `PTR_DY`
0x06, `PTR_BTN` 0x07, `SW_STATE` 0x08 and `DEV_STATUS` 0x09, **inside the frozen
v1 frame**. What D4 actually fixes — that the boundary is an event packet and
never a bit stream, that it carries a version field, and that its payload is
post-keymap Amiga values — is untouched, and the new payloads obey it: a
displacement crosses the wire in AMIGA COUNTS, converted on the RP2040 beside
the keymap, never in a USB device's own units. The version field is NOT spent;
mixed-version pairs stay undetectable by construction, with `kbd_seq_gaps`
rising beside `kbd_bad_frame` as the declared indication.)*

> **[Annotated by ADR-0034 A2 (R0566), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); placed 2026-11-23.]** (A2.2 (5); A2.8 row 6) "converted on the RP2040 beside the keymap" reads **converted in the virtual keyboard MCU, beside the keymap**. No unit, constant or type changes.

**D4 — Two-codebase boundary and a frozen packet contract.** The Pi
HAL and the RP2040 firmware are separate codebases with separate
provenance and versioning (§the annex's "second firmware codebase"
cost, accepted). Their interface is a **fixed-format, versioned
packet** over UART (baseline) or SPI — fields `{ver, seq, type, arg,
chk}` where `type ∈ {MAKE, BREAK, RESET, STATUS}` (rev 1) and `arg`
is, for MAKE/BREAK, the **Amiga raw key code** (the keymap having run
on the RP2040, D5) — never a HID usage — and, for STATUS,
attach/detach. Keyboard special codes are **not** carried (D2). The
exact byte layout, link choice and bitrate are frozen in the companion
**packet contract** (and R-d's spec); this ADR fixes only that the
boundary is an **event packet**, never a bit stream, that it carries a
version field, and that its payload is post-keymap Amiga codes.

> **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D3; A2.2 (4); words W5) 'over UART (baseline) or SPI' names the link of producer B; the link of a variant-D image is the in-memory wire of ADR-0093 D3. Nothing else of D4 changes." W6 (ADR-0068 A1.D3, ':876'; ONE DATED LINE, no edit of the text): "In an image built with the virtual wire the drain that feeds the bridge reads the wire's cells (kbd_input_poll's wire body); the dispatch described here (the take loop, port_key / port_reset / port_pointing) is unchanged." W7 (ADR-0068 D4, ':277'; annotation): "In an image built with the virtual wire the decode's source is the wire's cells (ADR-0093 D12); the bridge, the sinks and the queue are unchanged.

> **[Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17 ("R0564: ratifico; tutte a»." as received; every question answered (a)).]** **A tenth type, HOST** (ADR-0086 D1.2, D1.5; Amends row 1): `type` gains HOST = `0x0A`, inside the v1 frame. For HOST, `arg` is a project-defined **host function code** (MENU = `0x10`; `0x00..0x0F` are never assigned, ADR-0086 Context 6), never a HID usage. The third invariant reads: *ARG is a post-keymap value - an Amiga raw code for MAKE/BREAK, a host function code for HOST - never a HID usage.* A HOST packet goes to the board's disk menu, never to a guest event. The version field is not spent (A1.6 (5) unchanged, Amends row 5).

> **[Amended by ADR-0034 A2 (R0566), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); placed 2026-11-23.]** (A2.2 (4); A2.8 row 7) The heading *"Two-codebase boundary and a frozen packet contract"* is read as the boundary between the producers and the consumer; it is not rewritten. The first sentence reads: **The packet has two possible producers and one consumer.** The producers are the RP2040 firmware (B) and, from P4, the Pi's core-3 worker (D); each is **one set of portable units, `src/hal/usbhid/`, plus that producer's own glue** — for the RP2040 `firmware/rp2040/src/main.c` with TinyUSB and the Pico SDK; for the Pi the drivers P2-P4 add under `src/hal/rpi4/`. The consumer is the Pi's bridge. **The frozen packet contract binds both producers and the consumer.** "(the keymap having run on the RP2040, D5)" reads "(the keymap having run in the virtual keyboard MCU, D5)". Unchanged: the fields `{ver, seq, type, arg, chk}`; the version nibble not spent; "ARG is a post-keymap value ... never a HID usage"; the boundary is an event packet, never a bit stream. "over UART (baseline) or SPI" names the link and is P4's (A2.4). *Provenance and versioning:* the units' versioning is the repository's release sequence, one copy built by both producers; the RP2040 keeps its own build (its CMake project, its SDK, its glue) and its glue's history.

**D5 — Reuse the supplied proposal as SPECIFICATION, not as code.**
Nothing from `am_usb_key_adapter.c` enters the Pi tree as-is. Reused:
the **keymap** (`am_keymap.{c,h}` + its host test) wholesale on the
RP2040 side — already host-tested and source-consistent; the
**rotation** (`am_encode_byte`) as the transmission-order half of D3.1;
the **flow-control FSM** (143 ms, `$F9`, `$FD/$FE`, `$FA`) as the
behavioural spec of the D3 model. Its PIO wire transmitter is **not**
used under B. The RP2040 side also owns, besides the keymap, the **Caps
Lock locking** and the **Ctrl-Amiga-Amiga combo detection** (rev 1,
D3.5/D3.6): the proposal's `tuh_hid_report_received_cb` logic for both
is reusable as the RP2040 firmware's behavioural spec (R-d).

> **[Annotated by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17 ("R0564: ratifico; tutte a»." as received; every question answered (a)).]** **The RP2040 also owns the usage-to-host-function table** (ADR-0086 D1.1, Amends row 2): a 256-entry table beside the keymap maps HID usage `0x45` (F12) to MENU and every other usage to none. The keymap itself is unchanged; F12 stays unmapped as a key.

> **[Annotated by ADR-0034 A2 (R0566), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); placed 2026-11-23.]** (A2.2 (5); A2.8 row 8) "wholesale on the RP2040 side" and "The RP2040 side also owns ...", and ADR-0086's note above, read **in the virtual keyboard MCU** (A2.2 (3)); the host table lives in `src/hal/usbhid/am_hostmap.c`.

**D6 — Verification without hardware.** Because bare-metal validation
on real RPi4 is Francesco's alone, the Gate 4 correctness signal for
R-a/R-b comes from a **host oracle** in the style of
`test_am_keymap.c`: it drives the CIA-A keyboard model with a scripted
ordered-event stream and asserts every D3 observable (SDR value, SP
cadence, handshake flow-control and `$FA`, `$FD/$FE`, `$F9`, Caps Lock
locking, reset, serialization), compiled without the Pico SDK. This is
the same external-oracle discipline used by R0415 / MCL68 for the CPU,
applied to the CIA serial surface.

**D7 — Release decomposition (Smallest Correct Change).**
  - **R-a — CIA-A serial shift (SDR / CNT / SP).** Discharges
    ADR-0022's deferred "SDR shifting"; makes SP and the CNT modes
    reachable. Host oracle. *Prerequisite of everything else.*
  - **R-b — Keyboard receive model** (D3 behaviours) behind the event
    boundary, fed by Ordered Input Events. Host oracle.
  - **R-c — HAL platform driver + event-boundary wiring** on RPi4:
    ingest packets (UART/SPI) → Ordered Input Events. First
    hardware-touching step → prepares the Francesco-only validation.
  - **R-d — RP2040 firmware for B**: HID → fixed-format packets;
    reuses the keymap; its own host test; separate codebase.
  - **R-e — Integration + bare-metal validation** (Francesco).

**D9 — The keyboard↔CIA binding seam, and the power-up
synchronization phase. RATIFIED by Francesco, in writing, 2026-08-29.**
Proposed at R0420's Gate 2 and ratified the same day; it amends a
ratified ADR, which is why it needed his approval and not a Gate's.

D2 fixes the path down to "Virtual CIA-A keyboard-receive model" and
stops there. R0420 discovered that the model and the CIA-A receiver
are **two components, not one**, and that their interaction carries
ordering rules D2 never stated. Left implicit, those rules were
violated at two of three call sites, and both suites stayed green:

  1. **Ownership and direction.** The keyboard model holds a binding
     to CIA-A and drives it, as hardware does. CIA-A has no knowledge
     of the keyboard. The binding is established by `am_kbd_bind`
     AFTER `am_kbd_model_init`, never before — init runs on a fresh
     struct and must not preserve a pointer it did not receive.
  2. **The transmit precondition, normative.** A byte is presented
     **only** when the SP pin reads high. This binds every path that
     can present, not merely the tick. KDAT is one wire in both
     directions (node0173), and the CIA correctly ignores CNT edges
     while SPMODE selects output — so transmitting into a held line
     discards all eight bits silently.
  3. **The model keeps NO record of the SP level (amended by D9.7).**
     Rev 1-4 sampled the pin and derived the handshake edge from two
     samples a tick apart, which lost any pulse narrower than a tick
     (the deadlock D9.7 fixes). Under D9.7 the handshake is taken from
     the owner's pulse latch and the transmit precondition reads the
     live pin at the moment of use, so there is no stored level to go
     stale. The original "always sampled, never assumed" rule is
     retired: the model holds nothing to sample.
  4. **The power-up synchronization phase, normative and sourced —
     AMENDED 2026-09-02, option (a) ratified by Francesco: the phase's
     completion obligation IS receiver byte-alignment.** "Achieving
     sync" means the framing is established — node0177's own hot-plug
     sentence, "no more than eight clocks will be needed to achieve
     sync", is only true of a mechanism that ends at a byte boundary.
     On a slow cold boot the guest answers a STALE SP latch while sync
     bits kept arriving, so nothing in the corpus states what
     re-aligns the receiver; the ratified answer is that the model
     GUARANTEES it. **Mechanism clause (2026-09-02, after Gate 2
     attempt 4): the model discharges the obligation by ASKING THE
     OWNER — `am_cia_serial_phase`, a narrow read-only accessor on the
     receiver — and padding the in-flight character against the
     receiver's ACTUAL phase before presenting any byte.** The first
     mechanism kept a model-side count and reasoned that D9.1's
     sole-driver rule made the mirror safe; attempt 4 found the two
     ways a mirror drifts — it counted bits clocked while no receiver
     was bound (D9.1 mandates init-then-bind ORDER, not simultaneity),
     and a model reset zeroed it while the receiver kept its phase —
     and either drift tore every subsequent byte permanently. §15.6:
     the receiver's bit phase has ONE authoritative owner, `am_cia_t`,
     and everyone else reads it through the interface. The guarantee
     therefore has NO preconditions: it holds for any bind time, any
     unbind/rebind, and any reset ordering between the two components.
     *(Considered and rejected: a clocked-edges-only mirror preserved
     across resets — closes the two known drifts, keeps the duplicated
     state and the §15.6 exposure. Also considered and rejected: a
     CIA-side "align the receiver" call that would reset `sdr_bits`
     directly — the wire has no such mechanism, so a keyboard that
     could invoke one would be exercising a power the hardware does
     not have; padding with real bits through the real seam is the
     historically faithful discharge (§7.3, Historical Fidelity
     first).)* **One precondition, stated because "no preconditions"
     was over-strong: the bound CIA must be initialised —
     `am_cia_serial_phase` reads 0 and `am_cia_serial_input` is inert
     on an uninitialised chip, so a model bound to one presents into
     the void. Init-then-bind (D9.1) makes this unreachable in any
     documented sequence.**

     *Original normative body, restored (Gate 2 attempt 6: clause 7 had
     been spliced into the middle of this clause, orphaning the ratified
     obligation beneath an unratified proposal).* After power-on or restart the keyboard **transmits nothing**
     until the guest has acknowledged once. node0177: *"it must not
     transmit anything until it has achieved synchronization with the
     computer. The way it does this is by slowly clocking out 1 bits
     ... until it receives a handshake pulse."* The manual's own
     justification is decisive and is the exact case that broke
     R0420 rev 1: *"the keyboard may continue this process for
     several minutes as the computer struggles to boot up and get
     running. The keyboard must continue clocking out 1s for however
     long is necessary."* A model that presents `$FD` at t=0 and
     gives up 143 ms later deadlocks the keyboard permanently on
     every real boot.


  5. **Resync must be escapable.** `RESYNC` may not be a state only
     the guest can leave when the guest has no stimulus to act on. The
     sync bits are modelled — they are bits through the existing seam,
     not wire timing — and their documented observable falls out
     exactly: eight logical 1s are eight electrical LOWS (KDAT is
     active low), assembling to SDR `$00`, which the guest's
     complement-and-rotate turns into `$FF`, *"a key release, which is
     less dangerous than a key hit"* (node0176, verbatim).
  6. **CC-40 is restated against node0178.** The corpus is not silent
     on what a reset request does to pending transmits: the documented
     keyboards *"[sync] up any pending transmit operations."* R0420
     departs from that sentence — which DOES apply: node0178's A500
     carve-out covers the Reset Warning FEATURE, not its queue-handling
     sentence — on a conservatism argument: a code that survived a
     user-requested reset would be a stale keystroke delivered into the
     reborn machine. An argument, not a citation. Owner:
     **Francesco**, because a departure from the only adjacent
     Family-A evidence is an Architectural-Authority call (§6.3), not
     a convention the release flow may set for itself.

  7. **The handshake pulse latch (RATIFIED by Francesco, in writing,
     2026-09-02; proposed after Gate 2 attempt 5).** node0173: the
     computer "must pulse KDAT low for at least 1 (one) microsecond",
     the keyboard "must be able to detect pulses greater than or
     equal to 1 microsecond", and its detection "will typically use a
     hardware latch". Four revisions derived the acknowledgement from
     two pin samples one model tick apart — losing any pulse that did
     not span a tick, and a guest whose two CRA writes were adjacent
     deadlocked the keyboard in SYNC forever. **The latch lives with
     the pin's owner:** `am_cia_t.sp_pulse` is set at the write that
     drives SP low (SPMODE 0→1) and taken-and-cleared by
     `am_kbd_model_tick` through `am_cia_sp_pulse_take`. Same §15.6
     shape as the phase accessor: the pin's history belongs to the
     pin's owner, and a model-side sample misses what happens between
     samples. *(Considered and rejected: recording a tick-cadence
     obligation on the caller — it leaves a permanent-deadlock mode
     reachable by any guest pulsing narrower than a tick, which
     node0173 explicitly permits down to 1 µs.)* The rejected
     alternative (the misalignment as genuine hardware behaviour,
     rowed and asserted) is reopenable on hardware evidence.

*Alternatives considered and rejected:* folding the keyboard model
into `am_cia.c` (destroys the transport-agnosticism D2 exists to
guarantee, and puts keyboard behaviour inside a chip that on real
hardware knows nothing about keyboards); inverting the direction so
the CIA pulls from the keyboard (§14.2, §16.2 — the CIA would know its
peripheral); leaving the contract implicit and guarding one call site
(what rev 1 shipped, and F-1/F-2 are what it cost).

**Accuracy classification, extended.** Three further guest-observable
divergences are now known and belong here rather than only in release
prose, all with the same justification — there is no wire under
variant B: the resync clocking's effect on a guest's byte framing over
a long silence; the garbage character's VALUE at recovery (under B the
guest receives the original code whole where hardware delivers
garbage); and the power-up sync bits' timing. The first and third are
now modelled as bits, and **their 143 ms cadence is SOURCED, not
conventional** — node0177's own "slowly clocking out 1 bits" is a
hyperlink to node0176 line 8, the paragraph that gives the interval
("it clocks out another 1 and waits again"). An earlier revision called
the cadence a convention by quoting node0177 while eliding the words
"as described above", which is exactly what removed the evidence.
Corrected at R0420's Gate 2 attempt 2.

**D8 — Scope.** Keyboard only. The digital buttons, quadrature
mouse/joystick and potentiometers are ADR-0022/0033. A future
extension may route USB mouse/joystick over the same B offload and
host-input bridge, but that is out of scope here.

*(**Annotated at R0471's Gate 3, 2026-09-19 — the future extension this
sentence names has happened.** Amendment A1 opens the scope to pointing and
switch devices on the controller ports, over exactly the "same B offload and
host-input bridge" D8 anticipated. It opens NARROWLY: light pen, paddles and
proportional joysticks remain out, and remain named in A1.5 as future `pot_pin`
claimants. ADR-0022/0033 keep the chipset-side model; what A1 adds is the
delivery path to it.)*

> **[Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17 ("R0564: ratifico; tutte a»." as received; every question answered (a)).]** **The scope gains one host key, F12, never delivered to the guest** (ADR-0086 D1, Amends row 3). It opens the board's disk menu; nothing else on the RP2040 side changes.

## Accuracy classification (§17.6) — provisional, to finalize at Gate 2

Intended: the **guest-observable CIA-A behaviour** is modelled to
Appendix G / Appendix F. The **physical KCLK/KDAT wire** (electrical
levels and 60 µs/bit timing) is **intentionally not modelled** — a
documented divergence justified by the invisible-to-guest argument,
not an omission. The one guest-observable behaviour B does **not**
reproduce is a CIA timer programmed to **count CNT edges** sourced from
the keyboard clock; classified as a known unmodelled corner (no known
software depends on it, and the Deterministic Event Boundary would
exclude it in any case). Variants A/C would reach that corner at the
cost named above.

## Consequences

Easier: USB keyboards work; input is deterministic and reproducible
(no analog sampling); the fidelity work is localized in one
host-testable model; the two codebases evolve independently behind a
frozen, versioned packet. Harder / foreclosed: a second firmware
codebase to maintain and validate; a genuine **A500 keyboard is not
supported by B** (it would require adding variant C later as a parallel
HAL input variant feeding the same seam — additive, not a
contradiction); the CNT-edge corner is out (D-accuracy above).

> **[Annotated by ADR-0034 A2 (R0566), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); placed 2026-11-23.]** (A2.2 (4); A2.8 row 7b) After A2 the units are one set in `src/hal/usbhid/`; the second codebase is the RP2040's glue (`firmware/rp2040/`), until the RP2040 path is removed (R-USB-RP2040-OUT).

## Future Implications

Revisit if: a source shows real software counting keyboard CNT edges
(would force an edge-accurate A/C receive path); a genuine A500
keyboard becomes a requirement (add C as a parallel HAL variant into
the same seam); USB mouse/joystick offload is wanted (extend the packet
type set and the bridge); or the packet contract needs a v2 (the
version field exists for exactly this).

## Gate 0 outcome (this section replaces rev 1's open questions)

Closed, with findings: the SDR transform (F-KB1, F-KB2), the SP
timing (F-KB4), the handshake and its 143 ms deadline (F-KB6, F-KB7),
the special codes and their shared rotation (F-KB5), the power-up
framing (F-KB8), Caps Lock (F-KB9), the CIA leaves the model names
(node013E/013F/0140/0141/0142/0143/0146/0147), and the buffer depth
(F-KB11, ten keycodes).

**Still open, and deliberately not closed by invention:**

| Question | Status | Owner / trigger |
|---|---|---|
| The A500 `/KBRST` mechanism | **source gap** — Appendix G excludes the A500 from the path it documents (F-KB10) | Francesco; an A500 schematic or a decision to adopt the A1000/A2000 sequence as a recorded divergence |
| Overflow **drop policy** (which entry is lost, whether `$FA` displaces or follows the queue) | unsourced; depth itself is sourced at ten | a convention for **R-b** to row with owner and trigger |
| SP's level in output mode with no transmission started | node0140 states the level after a COMPLETED transmission ("the last data bit transmitted"); this case is unaddressed | **CC-37**, rowed at R0419, and narrowed at rev 3 to the handshake |
| The oracle's reset semantics (`post_reset` clears the queue; `model_reset` replays the stream) | node0179 sources the REPLAY; what a reset does to work in flight is decided AGAINST node0178's "syncing up any pending transmit operations" as a stated departure | **CC-39/CC-40, rowed.** CC-40's owner is Francesco because departing from the only adjacent Family-A evidence is an Architectural-Authority call (§6.3) — *justification corrected 2026-09-02; an earlier row cited D3.6's carve-out, which does not apply* |

## Accuracy note added by Gate 0

node0146 confirms the CNT-edge corner this ADR classifies as
unmodelled is real: CRA bit 5 INMODE, *"1 = Timer A counts positive
CNT transitions"*. R0419 implements CNT as a shift clock but does not
route its edges into Timer A, so the classification stands as written
— now with its source.

## Revision history

*(Newest first below rev 0. Attempt 6 found the Status header claiming
rev 4 while this section stopped at rev 3; this entry closes that gap.)*

- **rev 4, 2026-09-02** — the three 2026-09-02 amendments plus the
  attempt-6 clause repairs, all from R0420's Gate 2 series and all
  Francesco's: **D9.4 option (a)** — the sync phase's completion
  obligation IS receiver byte-alignment (ratified 2026-09-02);
  **D9.4's mechanism clause** — alignment discharged by asking the
  owner (`am_cia_serial_phase`) after the model-side mirror drifted
  through unbound time and reset ordering; **D9.7 PROPOSED** — the
  handshake pulse latch in the owner (`am_cia_t.sp_pulse`,
  `am_cia_sp_pulse_take`) after the sampled edge lost pulses narrower
  than a model tick. Also: D9's clauses re-ordered 1-7 (clause 7 had
  been spliced into clause 4, orphaning a ratified obligation beneath
  an unratified proposal); D9.3 retired (the model keeps no SP level
  to sample); the CC-40 departure ground reconciled to conservatism
  across all four artifacts; the Gate-0 outcome table's CC-40 row
  corrected. **D9.7 was RATIFIED 2026-09-02, together with the R0420 freeze.**
- **rev 0** — initial draft for Francesco's review.
  Not yet submitted to Gate 0/2.
- **rev 3, 2026-08-29** — applies R0419's Gate 2 conditions that
  touch this ADR: the seam-call contract and the output-mode
  inversion added to D2; D3.6's justification re-worded to rest on
  deferring the mechanism rather than on `/KBRST` being sourced; the
  oracle's reset-replay conventions rowed below. The Gate 0 record
  was also revised (rev 2) after the same review, gaining node0174's
  worked example, four undispositioned nodes, node0117 and node0172 —
  none of which moved a modelled behaviour, and one of which
  materially strengthened D3.1's polarity leg.
- **rev 2, 2026-08-29** — **the Gate 0 record exists**, and this
  revision folds it in: the encoding knob confirmed unchanged (F-KB2,
  with a Family B corroboration); the SP timing, handshake, 143 ms
  deadline, special-code rotation, power-up framing and Caps Lock
  placement all sourced; the keyboard buffer depth corrected to ten;
  **D3.6 amended to record that the AHRM documents no A500 reset
  path**, with what is decided and what is refused stated separately;
  the open-questions section replaced by the Gate 0 outcome. D1 is
  unchanged and still awaits Francesco's ratification. R-a is
  implemented as **R0419**, green on its own suite and on the D6
  oracle.
- **rev 1** — folds the **placement refinement** surfaced while building
  the CIA-A keyboard model + host oracle (`spec_am_kbd_model.md`): Caps
  Lock locking and the Ctrl-Amiga-Amiga combo detection are keyboard-side
  (RP2040), the CIA-A model is agnostic and receives a distinct RESET
  event; the keyboard special codes are model-generated, not transported;
  the Ordered Input Event kinds are fixed as {MAKE, BREAK, RESET, STATUS}.
  Adds the "Placement principle". No change to D1 (variant B still
  chosen) or to the guest-observable contract — only *where* each
  behaviour is realized.

## Amendment A1 (R0471, RATIFIED 2026-09-19, revision 8) — the offload carries pointing and switch devices: five packet types, a device-neutral payload, and the model that owns the phase expansion

**Status: RATIFIED by Francesco, 2026-09-19 ("Ratifico tutte le adr"),
revision 8**, together with **ADR-0055 Amendment A1 revision 2** — the pair he
was asked to take together.

**Seven blind Gate 2 attempts precede it**, the last passing with conditions,
all applied before the ratification. That history is **not carried here**: it
is in `releases/R0471_Mouse_Delivery_Path/docs/adr_history.md`, with the seven
review records beside it.

**What the ratification settled**, stated because four of the five decisions
were positions this text had already taken (A1.6):

1. **The amendment itself** — ratified.
2. **ADR-0033 D9's coherence obligation: ENFORCED.** A1.2(18) leaned to it and
   the ratification adopts the lean, including the convention it requires — a
   closed switch presents crossing count `0`, rowed in A1.5 with Francesco as
   owner and hardware evidence as the trigger.
3. **The controller ports** — the one item ratification could not settle by
   itself, since this text deliberately named no constant. Declared below.
4. **The keyboard's exposure to pointing traffic: ACCEPTED**, with the
   per-family SEQ deferred, as A1.2(12) and A1.5 propose.
5. **The v2 bump: NOT spent.** A1.4(B) declines it and the ratification adopts
   that. Mixed-version pairs therefore remain undetectable by construction,
   with `kbd_seq_gaps` rising beside `kbd_bad_frame` as the declared
   indication.

**The port pair, declared under the authority of this ratification and
reversible with one word.** **The mouse on port 0** (left connector J12,
`JOY0DAT`/`POT0DAT`); **the joystick on port 1** (right, J11). The ground is
the corpus's own 1-based naming — node0180 calls `JOY0DAT`/`JOY1DAT` *"ports 1
and 2"*, making the mouse's customary "port 1" our port 0. **That is a naming
correspondence, not a sourced statement about where a mouse belongs**, which
the AHRM does not make and the RKRMs are not in the corpus to settle. Owner:
Francesco; trigger: a ROM Kernel source, or his instruction.

**Procedure**, per ADR-0056 A1: blind Gate 2, ratification, **then a Gate 3
addendum** — which is what now falls due, and which carries the annotations to
D2, D4 and D8 that this amendment deferred to ratification.

**Release (§28.3).** Carried by **R0471**; **R0472** (registered) consumes it.
**ADR-0055 Amendment A1** is ratified or refused with this one.

### A1.1 — The conflict

**D8** confines this ADR to the keyboard. **D4's** first two invariants survive;
its third cannot — no Amiga key code exists for a displacement, and D4's type
list is marked *"(rev 1)"*. **D2's** invariant — *"No physical input driver
directly changes CIA state"* — shapes the answer: a model, not a driver that
pokes seams.

The codec is spelled **five times** — `am_packet.h` (normative), the contract
document, and three frozen release `specs/` copies (R0419, R0422, R0424), which
are validated history and are **not rewritten** (§10.1, §36.2).

### A1.2 — The decision

**1. D8's scope opens, narrowly** — pointing and switch devices on the
controller ports. Light pen, paddles and proportional joysticks stay out.

**2. Five new packet types**, inside the frozen v1 frame; `am_packetizer.c`
needs no change:

| type | value | ARG |
|---|---|---|
| `AM_PKT_PTR_DX` | `0x05` | X displacement this sample, int8 two's complement, **Amiga counts**, saturating |
| `AM_PKT_PTR_DY` | `0x06` | Y displacement, same rules |
| `AM_PKT_PTR_BTN` | `0x07` | bit0 left, bit1 right, bit2 middle; **1 = pressed**; bits 3-7 reserved |
| `AM_PKT_SW_STATE` | `0x08` | bit0 forward, bit1 back, bit2 left, bit3 right, bit4 button 1, bit5 button 2; **1 = closed**; bits 6-7 reserved |
| `AM_PKT_DEV_STATUS` | `0x09` | bit0 **1 = attached**; bit1 **0 = pointing, 1 = switch**; **bits 2-7 reserved** |

**`AM_PKT_DEV_STATUS` is scoped to the controller-port devices** (C-11): the
keyboard's own presence continues to travel as `AM_PKT_STATUS`, unchanged.

**3. THREE EDITS TO THE FROZEN HEADER.** The five names exist nowhere in the tree, so they are added to the
enum at `include/aminds/am_packet.h:22-23`, **28 lines above** the bound that
references them at `:51`:

```c
enum { AM_PKT_MAKE = 0x01, AM_PKT_BREAK = 0x02,
       AM_PKT_RESET = 0x03, AM_PKT_STATUS = 0x04,
       AM_PKT_PTR_DX = 0x05, AM_PKT_PTR_DY = 0x06,
       AM_PKT_PTR_BTN = 0x07, AM_PKT_SW_STATE = 0x08,
       AM_PKT_DEV_STATUS = 0x09 };
```

the bound `f[2] >= AM_PKT_MAKE && f[2] <= AM_PKT_DEV_STATUS`, **and the ARG
constants beside the two that already exist** at `:30-32` — `AM_PKT_DEV_ATTACHED
0x01u`, `AM_PKT_DEV_SWITCH 0x02u` — because leaving two codebases to spell bit
meanings as literals is exactly the magic §7.2 forbids, and
`AM_PKT_STATUS_DETACHED`/`_ATTACHED` set the precedent in the same header.

> **[Annotated by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17 ("R0564: ratifico; tutte a»." as received; every question answered (a)).]** **A second extension of the same kind** (ADR-0086 D1.7, Amends row 4): the enum gains `AM_PKT_HOST = 0x0A`, the bound becomes `f[2] >= AM_PKT_MAKE && f[2] <= AM_PKT_HOST`, and `AM_PKT_HOST_MENU 0x10u` joins the ARG constants. The edits are Gate 3's; the frame code (`am_packetizer.c`) does not change.

**4. THE CONTRACT DOCUMENT IS AMENDED IN THREE PLACES, NOT ONE (B-3).** Its §2
table still gives the complete type set as *"`0x01`=MAKE … `0x04`=STATUS"*
(`packet_contract_rp2040_pi.md:36`) and its §3 maps every type to an `am_kbd_*`
call (`:44-50`). Annotating §6 alone would leave two live sections asserting a
set this amendment contradicts, so all three are amended together; the three frozen release `specs/` copies stay byte-identical and are
listed as historical.

**5. Bit → seam routing, with polarity on all three surfaces.**

| wire bit | pin | seam argument | polarity |
|---|---|---|---|
| `PTR_BTN` bit0 / `SW_STATE` bit4 | pin 6 | CIA-A PA6 (port 0) / PA7 (port 1), via `am_chipset_fire_pins` | **active low** — node0183, *"A 0 here indicates the switch is closed"* |
| `PTR_BTN` bit1 / `SW_STATE` bit5 | pin 9 | **POT Y** → `pot_pin` index 1 (port 0) / 3 (port 1) | active low — *"0 = pulling low / pressed"* |
| `PTR_BTN` bit2 | pin 5 | **POT X** → `pot_pin` index 0 / 2 | active low |
| `SW_STATE` bit0 forward | pin 1 | **V** → the `y` argument | active low |
| `SW_STATE` bit1 back | pin 2 | **H** → the `x` argument | active low |
| `SW_STATE` bit2 left | pin 3 | **VQ** → the `yq` argument | active low |
| `SW_STATE` bit3 right | pin 4 | **HQ** → the `xq` argument | active low |

Pins from node00FF, which carries all seven including *"6 FIRE/button1"*, and
node017D's Table 8-1. Indices from ADR-0033 D1's `i = port*2 + axis`, axis 1 = Y.
The seam is `am_chipset_joy_pins(chipset, port, x, xq, y, yq)` — **`yq` last,
and the order is load-bearing**: it is the argument the LEFT row rests on.

**6. One model, owning all four pot pins and both ports**, selected by TYPE.
**It sits OUTSIDE `am_machine_t`**, as `g_kbd_model` does.

> **[Amended by ADR-0034 A3 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A3.5; SPEC TP-5.1-5.9; A3 Amends row "ADR-0034 A1 (the model's ports)") Under AM_CORES_USB_PAD2 the one model gains player 2's word `sw2` and `p2`, the owner of the FIRST port (none, owned, release): player 2 attached presents a joystick on ptr_port instead of the pointing device (no motion is stepped there while it owns the port); the pointing device's attach edge, or player 2's detach, makes one release field and returns the port to the pointing device. Still one object owning both ports and all four pot pins (A3's alternative (d)). Player 2's pin 9 is the first port's POT Y; its fire CIA-A PRA bit 6. Without AM_CORES_USB_PAD2 (and on the RP2040 path), as written. The text above is not removed.

**7. The bridge→model path: a THIRD SINK on the existing bridge**, carrying a
typed pointing event. One bridge, one SEQ stream, one framing path, the
keyboard's two sinks untouched. The event type's spelling is Gate 1's; that it
is a third sink and not a second bridge is fixed here (§16.3).

**8. §15.6 from ownership.** `pot_pin` is *"the EXTERNAL drive on each pot pin"*
(`am_chipset.h:2300`): the model is its **owner**. *(`pot_pin`'s idle-high `$0F`
is **CC-32, a rowed convention**, not a transcription.)*

**9. THE RE-ASSERTION CADENCE, IN FIELDS.** The poll and tick run on the field
hook (`main.c:1583-1588`, `AM_KS_FIELD_US 19967u`, **50.08 fields/s**).

> **The model presents the full pin state of both ports on every field tick**,
> whether or not a packet arrived and whether or not anything changed.

Four re-assertion writes per field (**≈200/s**) plus the expansion.
`am_chipset_joy_pins` takes a **port** and steps **both axes in one call**
(`am_chipset.c:3665-3699`), so a diagonally-moving mouse needs at most **128
calls per PORT per field = 6,411 calls/s carrying 12,822 transitions/s**; the
call ratio against the re-assertion writes is **32×**. Performance is a
non-issue (ADR-0033 D6: no bus cycle, no slot). **The expansion is ATOMIC
within the field hook:** `ks_field` runs between fields, so no guest
instruction interleaves with it — which is what makes intermediate phases
unobservable.

**10. THE PHASE WALK IS WITHDRAWN. THE MODEL ASKS THE OWNER (B-1, B-2).**

Earlier drafts of this amendment carried a walk from idle to the held phase
after a machine reset. It is **not** part of this decision, and the two reasons
are worth stating because they are what the walk's absence rests on:

- **it needs a trigger it should not need.** *(And one wrong ground for
  saying so is recorded here so it is not re-derived: a reset is NOT
  unobservable HAL-side — `am_chipset_reset` appears nowhere in `src/hal/`,
  but `am_machine_reset` appears there **ten times** (`main.c:1789`, `:1995`,
  `:2162`; five sites in `guest.c`) and calls it (`am_machine.c:163`).)* The
  real objection is simpler and it stands: **a model that reads the live phase
  before presenting needs no trigger at all**, so making correctness depend on
  observing one is a coupling with nothing to buy.
- **this ADR already ratified the remedy, for the identical failure.** D9.4:
  a model-side mirror drifted because *"a model reset zeroed it while the
  receiver kept its phase"*, and the discharge is to **ask the owner** —
  *"§15.6: the receiver's bit phase has ONE authoritative owner … and everyone
  else reads it through the interface"*, giving *"a guarantee with NO
  preconditions … for any bind time, any unbind/rebind, and any reset ordering
  between the two components."*

**The decision, in D9.4's own shape:** *the pointing model holds no phase of
its own. Before presenting a sample it reads the live phase from its owner —
the low two bits of each `joy_cnt`, which* **are** *the phase
(`am_chipset.h:2302-2309`), readable through `am_chipset_custom_read` on
JOY0DAT/JOY1DAT — and drives the pins from there.*

**Which read, stated because D9.4's is not the same shape.** D9.4 added a
narrow named accessor, `am_cia_serial_phase`. This amendment reuses the
**existing guest register read**, `am_chipset_custom_read(JOY0DAT/JOY1DAT)`:
it is `const`, it is `CLASS_READ` with no side effect, and the phase is already
at bits 1:0 and 9:8 of the value it returns. **No new surface is added** — which
is why a named accessor would be the larger change here and the smaller one
there.

This dissolves every defect the walk carried: no trigger to observe, no
direction to state, no intermediate states the device never presented (two of
which decoded as forward **and** back simultaneously), no per-axis-versus-
per-port ambiguity (C-4), and no acceptance criterion that no correct
implementation could satisfy. A reset needs no special case: the next field
tick reads the phase it finds and proceeds.

*(Considered and rejected, per §7.5: keeping the walk and giving the model a
reset notification — it would add a HAL→model call that D2's layering does not
have and that nothing else needs, to solve a problem reading the owner solves
with no new surface. Also rejected: a model-side phase mirror refreshed each
field — D9.4 rejected exactly that shape, "keeps the duplicated state and the
§15.6 exposure".)*

**11. The unpopulated port** is presented in its reset posture — `pot_pin` bits
**1**, `joy_pins` nibble `0xF`, PA bit **1** — all reading *open / not pressed*.

**12. The gap rule.** The bridge detects a gap on the packet **after** the loss
and records nothing about the lost one, so the lost TYPE is unknowable. **On
any SEQ gap: release-all for the keyboard's held set, clear both devices'
button and switch state, resynchronise; no motion is ever synthesised.** A
button can be wrong for at most **one field plus one report interval ≈ 28 ms**.

> **[Annotated by ADR-0068 A3 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (ADR-0068 A3.3; SPEC TP-6.1, TP-6.4) Under AM_CORES_USB_PAD2 the bridge's gap clear (clear_pointing) emits BTN 0, SW 0 and SW 0x40 (player 2's word cleared too); `p2`, the owner of the first port, is left as it is. "The gap rule is family-independent" is unchanged. The text above is not removed.

**13. A LOST `DEV_STATUS` ATTACH (C-7).** The attached flag **gates nothing** —
the model presents whatever `SW_STATE` and `PTR_BTN` report, exactly as the
keyboard bridge's `present` gates nothing (`am_input_bridge.c:89-102`). A lost
attach therefore loses no input: it costs only the model's record of presence,
which the next `DEV_STATUS` restores. **The firmware repeats `DEV_STATUS` once
per second while a device is attached**, so the record is self-healing within a
second and no recovery rule is needed.

> **[Annotated by ADR-0093 A1 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29.]** (ADR-0093 A1.4 item 3; Amends row "A1.2 (13), (16)"; words W8; an ARGUABLE POINT put to him and ratified) "while a device is attached" of (13) and (16) is read as the POINTING device's duties (A2.2 (3) and the RP2040's code read them so): the mouse carries the DEV_STATUS repeat and the 8 ms sample; the switch device (the joystick) carries neither. The text above is not removed.

> **[Annotated by ADR-0093 A2 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01.]** (ADR-0093 A2.5; Amends row "ADR-0034 A1.2 (13) and (16); A2.4 rows P5") Under a variant-D image built with AMINDS_USB_PAD the switch device may be several pads behind ONE switch word: DEV_STATUS 0x03 at the first pad's mount, 0x02 at the last pad's unmount, SW_STATE on a change of the bitwise OR of the mounted pads' words (with the deferred word sent when room returns and the recomputed word at a non-last pad's unmount); still no floor and no repeat. The text above is not removed.

> **[Annotated by ADR-0034 A3 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A3.6; SPEC TP-5.11, TP-7.8; A3 Amends row "ADR-0034 A1.2(13)") "The attached flag gates nothing" stays for the pointing device and player 1's switch; under AM_CORES_USB_PAD2 `p2` is the ONE exception: player 2's DEV_STATUS 0x0B / 0x0A decides which device presents the first port, because a port cannot have two presenters. A published owner frame has no loss path on the native wire, so no repeat exists (declined at Gate 2 round 1); the producer treats its view of player 2 as UNKNOWN until it has sent the frame that settles it (A3.6). The text above is not removed.

**14. Mixed versions are undetectable by construction.** Marker and version
nibble are the same byte, so `bad_version` is *"never incremented in v1"*. **The
declared detection mechanism is `kbd_seq_gaps` rising together with
`kbd_bad_frame`** on a previously clean link. Owner: R0471's Gate 1. Trigger:
both counters climbing together.

**15. THE CPI CONVERSION, ITS RESIDUAL AND ITS CAP.**
`acc += delta * 200; out = clamp(acc / cpi, -127, +127); acc -= out * cpi`.
`acc`'s unit is Amiga counts × cpi, so four reports' worth is **`4 × 127 ×
cpi`**. **`acc` is `int32_t` and the clamp is applied to the RESIDUAL, after
`out` is subtracted** (C-8) — the placement is stated because both are safe but
only one can be tested. Headroom, so the width is not magic: the largest cap is
`4 × 127 × 1600 = 812,800`, **2,642× below** `int32_t`'s range (3.4 orders). Counts beyond
the cap are **discarded, not queued**; motion is delayed by at most four reports
(≈32 ms). The residual is cleared **on device unmount** and at no other time.

**16. Saturation and an unconditional report floor.** The payload saturates at
±127 and never wraps. **The firmware sends a sample at least every 8 ms while a
device is attached**, moving or still.

**17. The ports are a PAIR** — two constants, one per device, at `bind` time. A
**declared convention**: the AHRM names both ports and fixes neither.

**18. ADR-0033 D9's COHERENCE QUESTION, WITH BOTH BRANCHES COSTED (C-9).**
Reset leaves `pot_open = 0x0F` **and** `pot_pin = 0x0F` — coherent, and
ADR-0033 D1 row 3 chooses them so. **The real incoherence** arises whenever the
model drives a pot pin low for a pressed button while `pot_open` still marks
that channel open, for as long as the button is held. A POTGO write cannot
repair it: `pot_open` is written only by `am_chipset_pot_target` (`:3618`,
`:3621`) and by init/reset.

- **ENFORCE** — on each pot-pin change the model also calls
  `am_chipset_pot_target` for that channel. Cost: **one extra call per changed
  button**, at most **two per field per port** (the right and middle buttons),
  so ≤ 4/field ≈ **200/s**, doubling A1.2(9)'s re-assertion writes. **What
  crossing count a closed switch presents is stated nowhere in the corpus**, so
  enforcing needs a convention: A1 proposes `AM_CHIPSET_POT_OPEN` cleared with
  count `0` (immediate crossing), rowed with owner Francesco.
- **LEAVE STATED** — as D9 has it. Cost: a guest reading POTGOR and POTxDAT
  sees two different devices while a button is held.

**A1 leans to ENFORCE** on §7.3's first priority, and names the convention
enforcing requires rather than assuming one.

### A1.3 — Evidence and acceptance

**The bound at the shipping standard.** node010A derives at `.017 sec` —
**NTSC**. PAL, with the project's field period (19 967 µs): 128 / 200 / 0.019967
= **32.05 in/s → 6,411 transitions/s per axis**, and per field **exactly 128 per
axis**. The 7,600 figure is conservative on PAL.

**`SW_STATE` and CC-35.** "No transition is lost" holds for displacements and
is false for switch states: a diagonal changes both pins of a pair. A1 accepts
**CC-35** on D3's own two reasons — the joystick observable reads only the low
two bits, exact either way; and presenting intermediates would assert a sample
order the sources do not state.

**Link budget.** 115200 8N1 = 11,520 B/s. Mouse alone: 3 × 125 Hz × 5 B =
1,875 B/s, **16.3 %**. With R0472's joystick: a fourth packet, ≈2,500 B/s,
**≈21.7 %**, continuously.

**Acceptance owed by the Gate 3 addendum.**
1. `am_packet.h`: the enum gains five enumerators, the bound is raised, **and
   the two ARG constants are named**; the contract document amended in **§2, §3
   and §6**; the three frozen `specs/` copies listed as historical and left
   byte-identical.
2. Round-trip tests over the five new types, ARG `0x80`/`0x7F`, **not**
   `0x7F`-masked; reserved bits ignored on receipt.
3. The bound bites: `TYPE = 0x0A` rejected and counted.
4. A structural guard pinning the type set across the two live spellings.
5. The gap rule on both families, with the **28 ms** bound measured.
6. `DEV_STATUS` detach releases a held button **per device class** — ARG `0x00`
   and `0x02` tested separately; and a **lost attach** shown to cost no input.
7. The CPI residual at 1000 CPI: slow motion non-zero, no drift over 10,000
   reports, the clamp feeding back, and the cap at `4 × 127 × cpi` shown by a
   200 in/s run leaving no coasting.
8. **The model holds no phase.** After a machine reset the next field tick
   reads the owner's phase and steps from there. Two cases, and they differ:
   - **pointing device — no change in `joy_cnt`'s upper six bits.** A still
     mouse re-presents the phase it just read, so `d == 0`. Measurably true and
     the property that matters.
   - **switch device with a direction held — one count may be injected, at
     `p = 3` only.** A held direction is an absolute pin state, so after a reset
     zeroes `joy_cnt` the first presentation steps: measured, `joy_cnt = 255`,
     upper six bits 63. **The artefact is invisible to the documented
     observable** — Table 8-3 decodes `FF00` and `0300` identically (fwd 0,
     left 1, right 0, back 0) — deterministic, bounded at one count
     (1/200 inch), and once per reset. Registered in A1.5 rather than
     engineered away; the walk that would have prevented it is withdrawn at
     A1.2(10) for the reasons given there.
9. The empty port: three surfaces reading *open* on every field.
10. A mutation set showing each clause bites, each mutation verified to have
    changed the file first.

**What Gate 4 measures:** the field hook's sustained cadence under load and the
input-to-guest latency.

### A1.4 — Alternatives

- **(B) Packet v2** — declined for now; whether to spend it is A1.6(5).
- **(C) A second link** — spends the Pi's pin budget; R0470's second sitting
  proved the receive pin contended.
- **(D) Widen `am_kbd_event_t`** — the keyboard model is the contract *of a
  keyboard*; a third sink replaces it.
- **(E) Send phase transitions** — 7,600/s is per axis, so a diagonal gives
  ~15,200/s × 5 B = **76,000 B/s against 11,520, over by 6.6×**.
- **(F) A masked `am_chipset_pot_pins`** — a §6.3 change where one model solves
  the same problem.
- **(G) WITHDRAWN** — its premise was false, and by (8) the model is the owner.
- **(H) A sixth type for the switch device's presence** — declined: two
  reserved ARG bits carry the class without raising the bound.
- **(I) The phase walk** — **not adopted**; its trigger is
  unobservable and D9.4's ask-the-owner already covers it. The two shapes
  considered and rejected in its place are recorded at A1.2(10).

### A1.5 — Register

- **ADR-0033's two fired triggers** — D3's seam contract, restated here and
  measured at Gate 4; D9's coherence, **ENFORCED at the ratification of
  2026-09-19**, which adopted the lean of A1.2(18) together with the convention
  it requires. Both discharged as decisions; the obligations they create belong
  to Gate 1.
- **One count may be injected on a held switch direction at `p = 3` after a
  machine reset** (A1.3 item 8), bounded at one count, deterministic, once per
  reset, and **invisible to Table 8-3's decode**. Owner: Francesco; trigger:
  hardware or a guest shown to read the accumulated counter rather than the low
  two bits.
- **The crossing count a closed switch presents** is unsourced. **Count `0` is
  the convention adopted at ratification**, and it remains a convention rather
  than a finding. Owner: Francesco; trigger: a source or hardware giving the
  value.
- **Mixed-version deployment is undetectable by construction**; detection is
  `kbd_seq_gaps` with `kbd_bad_frame`. Owner: Gate 1; trigger: both climbing.
- **The keyboard's exposure to pointing traffic**, ≈21.7 % duty — **accepted at
  ratification**, with the per-family SEQ deferred rather than refused. Owner:
  Francesco; trigger: any phantom key release on hardware, which reopens the
  per-family SEQ immediately.
- **PA6/PA7 are a cache, not a derivation.** Owner: Francesco; trigger: a guest
  reading a stale button.
- **`am_kbd_out_t` carries a pointing sample under a keyboard name.** Owner:
  Gate 1.
- **The batched-expansion convention**; **CC-35 accepted**; **light pen and
  paddles** as future `pot_pin` claimants.
- **Carried into Gate 1 intact:** §16.4 ordering between the two families over
  one link; `am_hid_mount`'s device class; the CPI default.

### A1.6 — The five decisions, and how they were taken

**All five were taken by Francesco on 2026-09-19** (*"Ratifico tutte le adr"*).
They are kept here in the form in which they were put to him, each with its
outcome, because a decision record that erases the question it answered cannot
be audited.

1. **Ratify A1 and ADR-0055 Amendment A1 together** — **RATIFIED**, as
   revisions 8 and 2 respectively.
2. **ENFORCED**, which was the branch A1.2(18) leaned to. ADR-0033 D9's
   coherence obligation therefore costs ≤ 4 extra seam calls per field and
   carries a rowed convention for the crossing count a closed switch presents.
   The rejected branch is recorded so the cost of the choice stays visible:
   leaving it *stated* would have let a guest reading POTGOR and POTxDAT see
   two different devices while a button is held.
3. **DECLARED** above — mouse on port 0, joystick on port 1 — under the
   authority of this ratification, since the amendment named no constant for
   him to ratify. The controller ports, as a pair (A1.2(17)).
4. **ACCEPTED** with the deferred per-family SEQ, not the mitigation now. The
   keyboard's exposure (A1.5).
5. **NOT SPENT.** Whether to spend the v2 bump — A1 declined it and the
   ratification adopted that, so mixed-version pairs remain undetectable by
   construction, with `kbd_seq_gaps` beside `kbd_bad_frame` as the only
   indication. A §6.3 call, taken.

## Amendment A2 (R0566, RATIFIED 2026-11-22, revision 2) — variant D: the HID decode on the Pi and the same event stream over an in-memory link; the virtual keyboard MCU; one set of portable units for two producers

*Placed here at R0566's Gate 3 (2026-11-22) from `releases/R0566_USB_Sources_And_Move/docs/adr_0034_a2_draft.md`, the text he ratified at commit `463b4ec4`, unchanged below this status paragraph; the draft stays in the release's records. The dated notes of A2.8 go into the clauses its table names (placed 2026-11-23, at R0566's freeze: rows 1-11, with 7a and 7b, in ADR-0034, the packet contract, ADR-0086 D1.1 and Annex A.4).*

**Status: IMPLEMENTED and FROZEN 2026-11-23 (R0566)**, by the plan Francesco approved with *"ok avvia automaticamente e non chiedermi conferma"* (2026-11-22), merged to `main` (`releases/R0566_USB_Sources_And_Move/docs/gate5_freeze.md`); no text of A2 changes at the freeze; A2.8's dated notes placed (rows 1-11, 7a, 7b). *(2026-11-23: this status began "RATIFIED", true until the freeze. Fixed, not worked around.)* **RATIFIED by Francesco 2026-11-22, revision 2.** His words, as received, in the session's question dialog: *"a: ratifico (Recommended)"* (ADR-0034 A2, ADR-0088 and the move spec) and *"a: D3 a, D4 a (Recommended)"* (`releases/R0566_USB_Sources_And_Move/docs/gate0/risposte.md`, *Ratification*). The text ratified is the one at commit `463b4ec4`, after a blind Gate 2 in two attempts on Opus (`gate-architecture-review`): attempt 1 BLOCKED (`releases/R0566_USB_Sources_And_Move/docs/gate2/blind_review_1.md`), applied in revision 2 (`docs/gate2/response_1.md`); attempt 2 PASS WITH CONDITIONS C2-1..C2-4, applied in `9c664c09` (`docs/gate2/blind_review_2.md`). *(2026-11-22, R0566 Gate 3: this paragraph said "PROPOSED, revision 2 ... Not ratified" and that the text went next to a narrow re-review and then to him, true only until his ratification. Fixed, not worked around.)* Before it: PROPOSED, revision 2 (2026-11-22, after Gate 2 attempt 1). Not ratified.** Gate 2 attempt 1 (blind, Opus) returned BLOCKED (`releases/R0566_USB_Sources_And_Move/docs/gate2/blind_review_1.md`); revision 2 applies its findings that touch this text (C-1, C-2, C-3, N-9; `docs/gate2/response_1.md`). It goes next to a narrow blind re-review on Opus (`gate-architecture-review`, R0566's Gate 0 model decision), with ADR-0088 (the source ruling), and then to Francesco for ratification, **before any code** (Roadmap v2.3 §9B, *ADR-0034 Amendment A2*: "Drafted at P1's Gate 1, put to a blind Gate 2 and ratified by him before any code").

**His words, each a premise, not reopened here:**
- *"tutte raccomandate"* (2026-11-21) to the research's Q1-Q10 (`docs/research/usb_native/decisione.md`). Of them, this text rests on:
  - **Q2 (a):** "ADR-0034 Amendment A2, a variant D (the Pi decodes HID on core 3 and emits the same event stream over a memory link); the packet contract stays binding. Its text is ratified at the first release's Gate 2." (`decisione.md:12`);
  - **Q5 (a):** "RP2040 or USB chosen at build time; the RP2040 the default until the acceptance release, then a rollback for one milestone, then removed by a release." (`:15`);
  - **Q9 (a):** "the shared modules moved to a common HAL folder, a small release of its own (a repository-structure change, his under §6.3, decided here)." (`:19`).
- *"a: approvo (Recommended)"* and *"a: tutte raccomandate (Recommended)"* (2026-11-22): Roadmap v2.3, with **N2 a** ("P1's only code is the move; the virtual wire is born in P4 with the keyboard") and **N3 a** (the rollback lasts until the closure of the first milestone opened after P6's freeze).
- *"a: D1 a, D2 a (Recommended)"* (2026-11-22, R0566 Gate 0), **D1 a**: the ten units and their headers in `src/hal/usbhid/`, the four tests in `tests/hal/usbhid/`, the RP2040 tree keeping `src/main.c` and `include/tusb_config.h` (`releases/R0566_USB_Sources_And_Move/docs/gate0/risposte.md`).
- *"ok prepara la ricerca di Gate 0, decisione b"* (2026-11-21): Circle consult-only.

**Release.** R0566, P1 of *Native USB Input* (`NATIVE_USB_INPUT_MILESTONE_STATE.md`). **Model in force:** Opus 5.5; Gate 1 is Sonnet's by rule 13, so this drafting is a recorded deviation (rule 14). **Manifest §6.3:** it changes a HAL boundary's description (who produces the packet) and the repository structure (where the units live). It is his to ratify.

### A2.0 — What A2 decides at P1, and what it only names

**Settled by A2** (P1 needs them: the move puts the units where both producers can build them, and the ADR must stop saying they belong to one of them):
1. D1 gains **variant D**, adopted as the milestone's target; B stays ratified, buildable and the default until P6 (A2.2 (1)).
2. D2's path gains D's path; the invariant holds for both (A2.2 (2)).
3. D3's placement principle names the **virtual keyboard MCU** (A2.2 (3)).
4. D4's "two codebases" becomes **two producers of one set of portable units**, the packet contract binding both (A2.2 (4)).
5. D5's and A1's "on the RP2040 side" read "in the virtual keyboard MCU" (A2.2 (5)).
6. **Where the units live** and what keeps them there (A2.3).

**Named, not decided** (each a text of its own, drafted at the release that first needs it, put to a blind Gate 2 and ratified by him before code, Manifest §6.3): the list of A2.4, each with its release. A2 says nothing more about any of them than that it exists.

### A2.1 — Context

1. **D1 adopted variant B** (`0034:115-125`, RATIFIED 2026-08-29): the RP2040 decodes HID and emits a fixed-format event stream; the Pi consumes events, never a bit-level wire. Its rationale: *"indistinguishability is decided at the CIA-A model, which B feeds most cleanly and deterministically; A's and C's wire fidelity is not guest-observable and costs real-time risk; B is the only candidate that natively solves USB."* The Alternatives weighed A, B and C only (`:80-111`). **"The only candidate that natively solves USB" was true of the three weighed** (research F3.1). The only texts that weighed a Pi-native USB stack are non-normative annexes, which chose against it on cost: `ANNEX_Reactivity_Mechanisms.md:137-141` ("The USB stack — the hardest bare-metal subsystem — moves entirely off the Pi") and `ANNEX_Latency_Budget_Platform_Output.md:92-93`.
2. **What makes D the same stream** (research F3.3, F3.4, A2, A6, A7):
   - the units that turn HID reports into packets are portable C with no SDK dependency (`tools/check_rpi4_driver_syntax.sh:120-141` compiles eight of the ten freestanding today; X3);
   - the Pi consumes the bytes through one function, `am_input_bridge_byte` (`src/hal/am_input_bridge.c`), whatever carries them;
   - the input sequence is recorded at the port's boundary (`[BI]`), which does not see the transport (ADR-0070; research A7).
3. **The D4 boundary today** (`0034:275-287`): *"The Pi HAL and the RP2040 firmware are separate codebases with separate provenance and versioning ... Their interface is a fixed-format, versioned packet"*; the third invariant as amended by ADR-0086 (`:289`): *"ARG is a post-keymap value - an Amiga raw code for MAKE/BREAK, a host function code for HOST - never a HID usage."*
4. **The sources** graded by ADR-0088 (proposed with this text): HID 1.11 and HUT 1.7 primary for the class and the usages (HUT 1.7's keyboard page re-checked against `am_keymap.c` at R0566's Gate 0: 90 usages, no discrepancy); USB 2.0 chapters 9 and 11; xHCI 1.2c.

### A2.2 — The decision

**1. D1 gains variant D, adopted as the target; B stays.**

The Alternatives gain, after C:

> **D — Pi-native HID decode** (Roadmap v2.3; his Q2 a). The Pi reads the USB devices itself, through the VIA VL805 xHCI controller behind the BCM2711's PCIe, and **a worker on core 3** decodes HID and emits **the same fixed-format event stream** — the same frames, from the same portable units — into an in-memory link (his Q2 a: "over a memory link"). How core 0 reads that link, and every other shape of D's parts, is the Roadmap's plan (v2.3 §9B) and binds nothing here (A2.4). *Pros:* no external MCU, no cable, no second power and flash path; the 434 µs a packet the UART costs is gone; the units are the ones B already runs. *Cons:* the largest platform work the project has taken on (PCIe, xHCI, the hub and its transaction translator), on a controller with no public datasheet, whose register facts rest on hypothesis-grade sources confirmed on the board (ADR-0088 S2, S4); a fourth core in use.

D is **weighed on D1's own criterion**: *indistinguishability is decided at the CIA-A model.* D feeds the model exactly as B does — the same packets, the same bridge, the same port, the same event boundary — so D1's argument for B over A and C holds for D unchanged, and D samples no wire. What D changes is **where the decode runs**, not what reaches the model. D1's argument is not re-weighed against B's own evidence (protocol B-iv): B stays ratified.

D1's sentence *"B is the only candidate that natively solves USB"* (`0034:120-121`) is annotated: *true of the three variants D1 weighed, A, B and C; D, weighed by A2, also solves USB natively, on the Pi.* The sentence is not rewritten.

D1 is annotated:

> **D is adopted as the target variant of the *Native USB Input* milestone; B stays ratified and buildable.** Exactly **one input source per image, chosen at build time** (his Q5 a): UART0 (B) or the in-memory link (D). **B is the default until P6**, which switches the default by its own text; B then stays the rollback until the closure of the first milestone opened after P6's freeze (N3 a), after which a release removing it is proposed to him. **Until P6 the default images are byte-identical to the images before the milestone.** D is realised in parts, each entering by its own text (A2.4); A2 builds none of it. **D1's prohibition stands word for word:** "no release may reintroduce wire-level sampling on the Pi without reopening this ADR" (`0034:123-125`); D samples no wire.

**2. D2's path, for D.** D2 (`0034:126-131`) is annotated:

> Under D the path is: `USB device → [VL805 xHCI, PCIe] → [core 3: HID decode + keymap + packetizer, the virtual keyboard MCU] → in-memory link → Pi Platform Driver (core 0) → HAL → Ordered Input Event → Deterministic Event Boundary → Virtual CIA-A model`. **Everything from the Platform Driver on is B's path, unchanged.** The boxes before it name parts, not their shapes: how the worker runs, what the link is and how core 0 drains it are decided by the releases of A2.4. The invariant *"No physical input driver directly changes CIA state"* holds for both paths, word for word: the core-3 worker produces packets only, and never calls the port, a model or a seam (Roadmap v2.3 §9B, *Out of scope*: "core 3 calling the input port's pushes (A2, rejected)").

**3. D3's placement principle names the virtual keyboard MCU.** The principle (`0034:256-262`) reads, after A2:

> Everything a real A500 *keyboard MCU* owns lives in **the virtual keyboard MCU**: the portable units of `src/hal/usbhid/` (A2.3), run by a producer — **on the RP2040 under B, on core 3 under D**. Everything the *Amiga/CIA* side observes — SDR, SP, handshake flow-control, the `$FD/$FE/$F9/$FA` stream, `/KBRST` — lives in the CIA-A model. The dividing line is the D4 packet: it carries key actions, never keyboard-internal decisions.

What the virtual keyboard MCU owns, **restated whole**, so that no item is left on a named device:
- the keymap (HID usage → Amiga raw code; `am_keymap`);
- Caps Lock locking (D3.5) — and, under D only, its LED, lit by SET_REPORT(Output) (his Q8 a; HID 1.11; HUT 1.7: Caps Lock is a non-locking usage the host latches). **The LED is named here and decided at P4** (A2.4);
- the reset combo (D3.6; `am_kbd_state`);
- the usage-to-host-function table (ADR-0086 D1.1; `am_hostmap`);
- the HID report's set-to-edge conversion and the interface-mount count (`am_hid_report`, `am_hid_mount`);
- the mouse's CPI conversion to Amiga counts (A1.2 (15); `am_mouse_report`);
- the pad mapping, the report-descriptor walk and the Competition Pro's stored descriptor (R0472, C-PAD3; `am_pad_report`, `am_hid_descriptor`, `am_pad_quirk`);
- the packetizer (`am_packetizer`).

**Duties of the virtual keyboard MCU that its producer's glue realises, not a unit** (Gate 2 C-1). They are the virtual keyboard MCU's all the same; under B the RP2040's `firmware/rp2040/src/main.c` carries them, under D the Pi's glue must (A2.4, P4 and P5):
- `DEV_STATUS` attached re-sent once a second while a pointing device is attached (A1.2 (13), `0034:809-815`; `main.c`'s `ptr_service`, `:447-476`);
- a pointing sample at least every 8 ms while a pointing device is attached (A1.2 (16), `0034:833-836`; the same function);
- `DEV_STATUS` at a pointing or switch device's mount and unmount, and the unsupported-device signal (`main.c:96-124`, `:215`, `:336`, `:350`, `:369-373`);
- `STATUS` attached when the keyboard mounts and detached when it goes (emitted by `am_kbd_state`, `am_kbd_state.c:27`, `:32`, at the moments the glue decides);
- the Competition Pro's application driver, which claims its VID:PID and walks the stored descriptor (R0472 C-PAD3; `main.c:156-274`, the driver and its registration hook).

D3.5's and D3.6's placements "keyboard-side (RP2040)" (`0034:212`, `:220`) read "keyboard-side (the virtual keyboard MCU)"; D3.5's "Tested in R-d (the RP2040 firmware)" (`:216`) is history and stays. **D3.1-D3.7's CIA-A side is unchanged.**

**4. D4: two producers of one set of units, the packet contract binding both.** This clause covers D4's heading too: *"Two-codebase boundary and a frozen packet contract"* (`0034:275`) is annotated, not rewritten, to read as the boundary between the producers and the consumer. D4's first sentence (`0034:275-278`) reads, after A2:

> **The packet has two possible producers and one consumer.** The producers are the RP2040 firmware (B) and, from P4, the Pi's core-3 worker (D); each is **one set of portable units, `src/hal/usbhid/`, plus that producer's own glue** — for the RP2040 `firmware/rp2040/src/main.c` with TinyUSB and the Pico SDK; for the Pi the drivers P2-P4 add under `src/hal/rpi4/`. The consumer is the Pi's bridge. **The frozen packet contract binds both producers and the consumer.**

D4's "(the keymap having run on the RP2040, D5)" (`0034:281-282`) reads "(the keymap having run in the virtual keyboard MCU, D5)". D4's "over UART (baseline) or SPI" (`:279`) names the link and is P4's (A2.4).

Unchanged, and restated so that Gate 2 can check them: the fields `{ver, seq, type, arg, chk}`; the version nibble not spent (A1.6 (5), and ADR-0086 D1.6); **"ARG is a post-keymap value ... never a HID usage"**; "the boundary is an event packet, never a bit stream" (`:283-287`).

*Provenance and versioning.* The units were always in this repository; "separate provenance and versioning" described the firmware tree. After A2, **the units' versioning is the repository's release sequence**, one copy, built by both producers; the RP2040 keeps its own build (its CMake project, its SDK, its glue) and its glue's history. **Why one copy and not two:** two copies of the keymap, the host table or the CPI conversion would be the drift D4's single contract exists to prevent (his Q9 a).

**5. D5 and A1.** D5's "the keymap ... wholesale on the RP2040 side" and "The RP2040 side also owns ..." (`0034:293-300`) read "in the virtual keyboard MCU (A2.2 (3))". A1's side of the CPI conversion — "converted on the RP2040 beside the keymap" (R0471's annotation of D4, `0034:270`; the packet contract §2's ARG row, `docs/adr/packet_contract_rp2040_pi.md:37`) — reads "converted in the virtual keyboard MCU, beside the keymap". **No unit, no constant, no type changes** (`AM_MOUSE_DEFAULT_CPI`, `am_mouse_report.h`; A1.2 (15)).

### A2.3 — Where the units live (D1 a, his; Q9 a, his)

1. **The ten units and their ten headers** — `am_hid_descriptor`, `am_hid_mount`, `am_hid_report`, `am_hostmap`, `am_kbd_state`, `am_keymap`, `am_mouse_report`, `am_packetizer`, `am_pad_quirk`, `am_pad_report` — live in **`src/hal/usbhid/`**, `.c` beside `.h`, as `src/hal/rpi4/` keeps its private headers beside its sources. **Their four host tests** live in **`tests/hal/usbhid/`**. `firmware/rp2040/` keeps **`src/main.c`, `include/tusb_config.h` and its `CMakeLists.txt`**. `include/aminds/am_packet.h` stays where it is: it is already shared by the Pi and the firmware.
2. **Three properties, held by a standing check** (R0566's `check_usbhid_move.sh`, its spec §3):
   - **HAL-only.** No file under `src/machine/`, `include/` or `reference/` includes a usbhid header or names the folder, and the machine library's include path does not contain it (ADR-0008; Manifest §14.4, *Bare-Metal HAL Boundaries*). This is why the headers are **not** in `include/aminds/`, which is on the machine library's include path.
   - **Portable.** A unit includes only `<stdint.h>`, `<stdbool.h>`, `<stddef.h>`, `<string.h>`, `"aminds/am_packet.h"` or a header of its own folder, and the units compile freestanding (`tools/check_rpi4_driver_syntax.sh`: eight today, all ten if his D4 adds the two it omits, `releases/R0566_USB_Sources_And_Move/docs/gate1/ratifica.md`).
   - **No Pi image links them before P4.** `src/hal/rpi4/CMakeLists.txt` names no unit; P4 adds them behind its build option, off by default until P6, and amends this property by name (N2 a).
3. **The move changes no behaviour and is proved, not argued:** the RP2040 image built from the moved units is byte-identical to the image built before the move, with the build date pinned, and equal to the firmware on his RP2040; the Pi images are byte-identical (R0566's spec §4). **The RP2040 is not reflashed.**
4. **Documents that cite the old paths are not rewritten.** ADRs, closed state files, Roadmaps and release records cite the tree at their date (§10.1, §36.2). This clause is the pointer for every later reader: *from R0566, `firmware/rp2040/src/am_*.c` and `firmware/rp2040/include/am_*.h` are `src/hal/usbhid/am_*.{c,h}`; `firmware/rp2040/tests/*.c` are `tests/hal/usbhid/*.c`.*

### A2.4 — Named and not decided, with the release that decides each

| text | what the Roadmap plans there (v2.3 §9B: a plan, binding nothing until that release's own text is ratified) | release |
|---|---|---|
| ADR-0084 D3.5 (`0084:132`), the mailbox's runtime callers | the VL805 notify (tag `0x00030058`) | **P2** |
| the memory map (`src/hal/rpi4/mmu.c`, R0374; no ADR) | the PCIe mappings and the controller's DMA memory (the form of the text, a new ADR or an amendment, is P2's Gate 0's) | **P2** |
| ADR-0079 D1.3 and its R0546 annotation (`0079:131`), ADR-0084 D1.1 (`0084:101`) and Amends row 1 (`0084:376`): "core 3 stays idle" | core 3's USB worker and its worker rule set | **P3** |
| the packet contract §1 (link layer), its title and its preamble (`packet_contract_rp2040_pi.md:1`, `:9`, `:16-29`) | a third link, the in-memory link (the virtual wire) | **P4** |
| the packet contract §3 (`:44-76`), and its "The RP2040 sends STATUS attached ... (the RP2040 owns the lock)" (`:71-72`); §6's codec comment (`:120`) | who sends STATUS attached at link bring-up under D; the lock's owner named as the virtual keyboard MCU | **P4** |
| ADR-0068 D4 (`0068:277`) and A1.D3 (`0068:876`); ADR-0034 D4's "over UART (baseline) or SPI" (`0034:279`) | core 0's drain of the in-memory link | **P4** |
| ADR-0086 D1.6 (the firmware/Pi compatibility table, `0086:95-104`), D2.5, D2.6, D2.7 (`0086:114-116`: "the RP2040's lock moved", "agrees with the RP2040's", "detected on the RP2040") and D2.9's property P2 (`0086:118`: "the guest's Caps Lock equal to the RP2040's") | under D the producer and the consumer are one image | **P4** |
| the Caps Lock LED by SET_REPORT(Output) (his Q8 a) | new, host-facing only; the guest sees nothing new | **P4** |
| A1.2 (13) and (16) (`0034:809-815`, `:833-836`: "The firmware repeats `DEV_STATUS` once ...", "The firmware sends a sample at least every 8 ms ...") and the other glue duties of A2.2 (3) | who carries them under D: the keyboard's `STATUS` with the keyboard, the pointing and switch duties with the mouse and the joystick | **P4** (the keyboard), **P5** (the rest; P4 if P5 merges into it) |
| the checks that pin the drain's shape: `tests/check_component_observation.sh`, `tests/check_input_integration.sh`, `tests/check_uart_overrun.sh` | amended where they live, with the wire | **P4** |
| R0566's check row M6 ("no Pi image links a unit") | amended by name when the units enter the Pi build behind the option | **P4** |
| the default input source (D1's annotation above) | D the default, B the rollback | **P6** |

> **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D3; Amends row "A2.4, the packet contract section 1") The P4 row "the packet contract section 1 (link layer), its title and its preamble" is decided by ADR-0093: the third link is the in-memory wire (D3); the contract's reserved reverse channel stays reserved and unused; the words are W1 and W2 of ADR-0093, placed as notes in the packet contract. The table above is not changed.

> **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D1 item 3, D11; Amends row "A2.4, the packet contract section 3") The P4 row "who sends STATUS attached at link bring-up under D; the lock's owner named as the virtual keyboard MCU" is decided by ADR-0093: STATUS attached is sent by the virtual keyboard MCU at the first keyboard mount, detached at the last unmount, at a pipe's disarm and, best effort, on DEAD; "the RP2040 owns the lock" reads "the virtual keyboard MCU owns the lock"; the words are W3 and W4 of ADR-0093, placed in the packet contract. The table above is not changed.

> **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D10; Amends row "the Caps Lock LED") The P4 row "the Caps Lock LED by SET_REPORT(Output)" is decided by ADR-0093 D10 (his Q8 a); A2.2 (3)'s "named here and decided at P4" is closed. The table above is not changed.

> **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D1, D11; Amends row "A1.2 (13) and (16)") The keyboard's part of the P4 row on A1.2 (13) and (16) is decided by ADR-0093: STATUS with the keyboard (D1, D11); the DEV_STATUS keep-alive and the 8 ms sample are P5's (his D1 a). The table above is not changed.

> **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D14 item 4; Amends row "the checks that pin the drain's shape" and "R0566's row M6") The P4 rows on the checks that pin the drain's shape are amended where the checks live, only if a name changes (none expected); R0566's check row M6 is amended by name (ADR-0093 D14 item 4). The table above is not changed.

> **[Annotated by ADR-0093 (R0573), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-28.]** (ADR-0093 D12; Amends rows "ADR-0068 D4 and A1.D3" and "ADR-0034 D4") The P4 row on core 0's drain of the in-memory link is decided by ADR-0093 D12: the drain reads the wire's cells; the notes are in D4 above (W5) and in ADR-0068 D4 (W7) and A1.D3 (W6). The table above is not changed.

> **[Annotated by ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"); placed 2026-11-24.]** (ADR-0090 Amends row 10) The P3 row ("core 3 stays idle") is decided by ADR-0090: core 3's USB worker (D3, D4), its rule set U1-U12 (D4), in USB-host images only; ADR-0079 D1.3 and ADR-0084 D1.1 amended by its rows 1-2. The table above is not changed.

> **[Annotated by ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (D1 a) (Recommended)"); placed 2026-11-23.]** (ADR-0089 Amends row 3) The two **P2** rows above are decided by ADR-0089: the notify by D6 and its Amends row 1 (ADR-0084 D3.5 amended in place); the memory map by D3, the controller's DMA memory by D4. The form P2's Gate 0 chose is a new ADR. The other rows are unchanged.

> **[Annotated by ADR-0093 A1 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29.]** (ADR-0093 A1.4; Amends row "A2.4 row A1.2 (13) and (16) and the other glue duties"; words W8) Under a variant-D image the virtual MCU's glue carries the pointing duties of A1.2 (13) and (16): while a mouse interface is mounted it publishes a PTR_BTN frame stating the current button word at least every 8 ms and DEV_STATUS attached once a second, from the USB worker's poll and never from a report completion. The SWITCH device (the joystick) carries neither: its frames are DEV_STATUS at mount, at unmount and for a refused device, and SW_STATE on change, as the RP2040's glue sends them. A1.2 (13) and (16) are read as the pointing device's duties, as A2.2 (3) and the RP2040's code read them." W9 (packet contract section 3, the last paragraph, after ADR-0093's W3; amendment): "DEV_STATUS, for a variant-D image: the virtual MCU sends DEV_STATUS attached (ARG 0x01) at the FIRST MOUSE MOUNT, again once a second while a mouse is mounted, and detached (ARG 0x00) at the last mouse unmount, at a mouse pipe's disarm and, best effort, when the USB worker dies; it sends DEV_STATUS 0x03 at the first mount of the switch device and 0x02 at its last unmount, a disarm or, best effort, the worker's death, and 0x06 (switch, refused: reserved bit 2, ignored on receipt) once for a refused switch device. The semantics of DEV_STATUS, of the SEQ-gap rule and of the reserved bits are unchanged. The row of the table above is CLOSED; the table is not changed.

> **[Annotated by ADR-0093 A1 (R0574), RATIFIED by Francesco 2026-11-26 ("a: ratifico (Recommended)"); placed 2026-11-29.]** (ADR-0093 A1.5; ADR-0090 A4.1; Amends row "A2.2 (3)") The duties list of A2.2 (3) is realised on the Pi: DEV_STATUS 0x03, 0x02 and 0x06 by usbh_ptr_mount and usbh_ptr_unmount; "the Competition Pro's application driver, which claims its VID:PID and walks the stored descriptor" by the NAMED DEVICE of ADR-0090 A4.1 (never asked for its report descriptor; the stored 123-byte descriptor walked once by core 0, the map published in the cell ptt). The text of A2.2 (3) is not removed.

> **[Annotated by ADR-0090 A5 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01.]** (ADR-0090 A5.1; his E1 a price; Amends row "ADR-0034 A2.4 rows P5 / the other joysticks") The P5 row's switch duties now include the other joysticks: in an image built with AMINDS_USB_PAD every standard USB HID joystick or gamepad (a Generic Desktop Joystick or Game Pad application collection that passes the Pico's structural rule) is driven by R0576, not only the Competition Pro. The table is not changed.

> **[Annotated by ADR-0093 A2 (R0576), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01.]** (ADR-0093 A2.5; Amends row "ADR-0034 A1.2 (13) and (16); A2.4 rows P5") Under a variant-D image built with AMINDS_USB_PAD the switch device may be several pads behind ONE switch word: DEV_STATUS 0x03 at the first pad's mount, 0x02 at the last pad's unmount, SW_STATE on a change of the bitwise OR of the mounted pads' words (with the deferred word sent when room returns and the recomputed word at a non-last pad's unmount); still no floor and no repeat. The table is not changed.

> **[Annotated by ADR-0090 A6 (R0577), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); placed 2026-12-02; IMPLEMENTED and FROZEN 2026-12-02 (R0577).]** (ADR-0090 A6.1, A6.8; SPEC 18 row 9) The P6 row is decided by ADR-0090 A6 (R0577): D is the default (the shipped image's source is the wire), B the rollback (the RP2040 image). The table is not changed.

**A2 decides none of these.** Until each is ratified, the text it names stays true as written: in P1 the RP2040 is the only producer, UART0 the only link, core 3 idle.

### A2.5 — The annex

`ANNEX_Reactivity_Mechanisms.md:137-141` (Annex A.4, non-normative) gets a dated annotation, not a rewrite: *"[Annotated by ADR-0034 A2 (R0566), RATIFIED ...] The USB stack moving off the Pi was the RP2040 variant's gain. Roadmap v2.3's Native USB Input milestone brings it back onto the Pi, on core 3, as ADR-0034's variant D; the cost this paragraph names is the milestone's main risk (Roadmap v2.3 §9B)."* `ANNEX_Latency_Budget_Platform_Output.md:92-93` is consulted and not annotated (the Roadmap names only A.4).

### A2.6 — What does not change

- **D2-D4's invariants:** events, not wires; the packet after the keymap; the CIA model the one point of entry; no physical input driver changes CIA state.
- **D3's whole CIA-A side** (SDR, SP, the handshake, the special codes generated in the model, `/KBRST`); D6-D9; **A1's five types and the v1 frame**; ADR-0086's HOST type and MENU code.
- **ADR-0068's port, ADR-0070's record and the board hash**; **`src/machine/`, the Frozen Reference and the Oracle** (Roadmap v2.3 §12: no device added; the guest sees nothing new).
- **ADR-0008**: no amendment (research A8): the drivers live under `src/hal/rpi4/`, the units under `src/hal/`, nothing enters `src/machine/`.
- **The Manifest** (Q4 a).
- **The RP2040 firmware's behaviour and image** (A2.3 (3)).

### A2.7 — Alternatives considered for this amendment's shape

- **A new ADR instead of an amendment.** Rejected: D1 is ADR-0034's decision, and his Q2 a names Amendment A2.
- **Settling the companion texts now** (the wire, the worker, the mailbox, the memory map). Rejected: N2 a puts the wire in P4; each part needs its own release's evidence (P2's probe first), and a text ratified before its evidence would be ratified blind. A2.4 names them so that none is forgotten.
- **Leaving D3-D5 as written until P4**, since the RP2040 stays the only producer until then. Rejected: after the move ADR-0034 would describe the units as the RP2040's own codebase while they live in the HAL and are versioned by the repository. The wording changes at P1 because the move happens at P1.
- **A second copy of the units for the Pi** (P4 copying them into `src/hal/rpi4/`). Rejected: drift (A2.2 (4)); his Q9 a.
- **The headers in `include/aminds/`** (Gate 0 D1 c). Rejected by his D1 a: that directory is on the machine library's include path, so the machine could include them.
- **The tests in `tests/machine/`** beside `test_input_bridge.c` (Gate 0 D1 b). Rejected by his D1 a: the name says machine, and the tests must outlive the RP2040 tree (N3 a).

### A2.8 — Amends / Annotates (dated notes applied at ratification)

Each row was checked against the text it cites, at `50b54669`. *(2026-11-23: rows 1-11, with 7a and 7b, were applied at R0566's freeze, after Gate 3 left them (its record, D-5), each marked "placed 2026-11-23"; rows 12-14 change nothing.)* Applied inline at ratification in the project's form, `> **[Amended by ADR-0034 A2 (R0566), RATIFIED by Francesco <date> ("<his words>").]** ...` (or *Annotated*).

| # | text | kind | change |
|---|---|---|---|
| 1 | ADR-0034 Alternatives (`0034:80-111`; RP2040 at `:82-83`, `:95`, `:102`, `:107`) | amendment | variant D added after C (A2.2 (1)); A, B and C's texts unchanged |
| 2 | ADR-0034 D1 (`0034:115-125`) | amendment | D adopted as the target; B ratified, buildable, the default until P6; one source per image; the prohibition stands (A2.2 (1)) |
| 3 | ADR-0034 D2's path (`0034:126-131`) | amendment | D's path added; the invariant restated for both (A2.2 (2)) |
| 4 | ADR-0034 D3.5, D3.6 placements (`0034:212`, `:220`) | annotation | "keyboard-side (the virtual keyboard MCU)" (A2.2 (3)) |
| 5 | ADR-0034 *Placement principle* (`0034:256-262`) | amendment | "lives in the virtual keyboard MCU"; the list restated whole (A2.2 (3)) |
| 6 | ADR-0034 R0471's annotation of D4 (`0034:270`): "converted on the RP2040 beside the keymap" | annotation | "in the virtual keyboard MCU, beside the keymap" (A2.2 (5)) |
| 7 | ADR-0034 D4 (`0034:275-287`), its heading (`:275`) and its "the keymap having run on the RP2040" (`:281-282`) | amendment | two producers of one set of units; the contract binds both; the heading read as the producers-consumer boundary; fields and invariants unchanged (A2.2 (4)); `:279`'s link is P4's (A2.4) |
| 7a | ADR-0034 D1's "B is the only candidate that natively solves USB" (`0034:120-121`) | annotation | true of A, B and C; D also solves USB natively (A2.2 (1)) |
| 7b | ADR-0034 *Consequences* (`0034:509-511`): "the two codebases evolve independently behind a frozen, versioned packet ... a second firmware codebase to maintain and validate" | annotation | after A2 the units are one set in `src/hal/usbhid/`; the second codebase is the RP2040's glue (`firmware/rp2040/`), until the RP2040 path is removed (R-USB-RP2040-OUT) (A2.2 (4)) |
| 8 | ADR-0034 D5 (`0034:291-301`) and ADR-0086's annotation of it (`0034:303`) | annotation | "in the virtual keyboard MCU" (A2.2 (5)); the host table lives in `src/hal/usbhid/am_hostmap.c` |
| 9 | packet contract §2, the ARG row (`packet_contract_rp2040_pi.md:37`): "keymap already applied on the RP2040" and "the CPI conversion runs on the RP2040, beside the keymap" | annotation | "in the virtual keyboard MCU" (A2.2 (5)); §1, §3 and §6 **not here** (A2.4, P4) |
| 10 | ADR-0086 D1.1 (`0086:90`): "The usage-to-meaning table is the RP2040's" | annotation | it is the virtual keyboard MCU's, in `src/hal/usbhid/am_hostmap.c`; under B on the RP2040 (A2.2 (3)). D1.6, D2.5-D2.7, D2.9: **not here** (A2.4, P4) |
| 11 | `ANNEX_Reactivity_Mechanisms.md:137-141` | annotation | A2.5 |
| 12 | ADR-0034 status line (`0034:8`), Alternative B's "UART/SPI" and "second firmware codebase" (`:97`, `:103`), D3.5's "Tested in R-d" (`:216`), D7's R-c and R-d (`:322`, `:324`), ADR-0086's D8 amendment (`0034:490`), the revision history (`:596`) | unchanged | history: true of their date |
| 13 | ADR-0008 | unchanged, stated | A2.6 |
| 14 | the Manifest | unchanged | Q4 a |

**The sweep behind the table**, for Gate 2 to re-run. **Revision 2 re-ran it with "firmware" and "UART" as well** (C-1, C-2): in ADR-0034 the new hits are `:97`, `:103`, `:279`, `:322`, `:509-511` (rows 7, 7b, 12; A2.4) and A1.2's `:813`, `:834` (A2.4); in the packet contract `:9` and `:18` (A2.4); in ADR-0086's Decision section `:93` and `:124` cite the old paths (history, A2.3 (4)), `:130-171` name the console UART, not the input link (unchanged), `:217` is true of both producers (unchanged). Revision 1's sweep: every line naming "RP2040" in `docs/adr/0034-keyboard-serial-input-and-external-input-offload.md` (22 lines) and `docs/adr/packet_contract_rp2040_pi.md` (7 lines), and every line naming it in ADR-0086's Decision section (`0086:84-233`: `:90`, `:114`, `:115`, `:116`, `:118`; `:220-221` are D8.5's firmware rollback, history), is dispositioned by a row above or by A2.4. Command: `grep -n RP2040 <file>` at `50b54669`.

### A2.9 — Acceptance obligations (P1's; the spec fixes them)

1. ADR-0034 A2 and ADR-0088 **RATIFIED** by him after a blind Gate 2, before any code.
2. The move as A2.3 (1) lays it out, every file by `git mv`, not one line of a unit's code changed (comment lines naming a path excepted, each listed in the spec).
3. The RP2040 image byte-identical across the move and equal to the firmware on his RP2040 (`d9753901…`) while `firmware/` and `include/aminds/am_packet.h` are otherwise unchanged (Gate 2 attempt 2, C2-4); the default, board-hash and bootstrap Pi images byte-identical.
4. The units' host tests and R0564's firmware test give the same output; the full verify passes.
5. The standing check of A2.3 (2) passes, and each of its mutants fails it.
6. **No board sitting** (Roadmap v2.3 §9B, P1: "host only ... 0 sittings").

### A2.10 — Register

No new row. R-DM-FWHASH (SIMD Paths' register) gains the annotation R0566's Gate 0 proposed (`ev_fw_reproducibility.md` F3: the probable cause is the build date; the method is `SOURCE_DATE_EPOCH`), applied by the coordinator, not by this text. R-USB-RP2040-OUT (the RP2040 path's removal, N3 a) is the milestone's and unchanged.

### A2.11 — Questions for Francesco

1. **Ratify Amendment A2 as written** (A2.0-A2.10 and the Amends rows), after its blind Gate 2. The direction is his already (Q2 a, Q5 a, Q9 a, N2 a, N3 a, D1 a). What is the text's own, beyond his answers: the name *virtual keyboard MCU* for the portable units, whichever producer runs them (A2.2 (3)); D adopted as the target with B the default until P6 (A2.2 (1)); the three standing properties of the folder (A2.3 (2)); the split of A2.4 (what is named, with its release). **Recommended: yes.**

### A2.12 — Revision log

- **Revision 2 (2026-11-22, after Gate 2 attempt 1, BLOCKED):** C-1 (the glue's duties named as the virtual keyboard MCU's, A1.2 (13) and (16) in A2.4); C-2 (`0034:279`, `:281-282`, `:509-511` and D4's heading dispositioned; the sweep re-run with "firmware" and "UART"); C-3 (A2.4's column labelled the Roadmap's plan, binding nothing, and reduced to names; Alternative D and D2's path no longer state P2-P4 shapes); N-9 (`0034:120-121` annotated). Dispositions: `docs/gate2/response_1.md`.
- **Revision 1 (2026-11-22, R0566 Gate 1):** drafted from R0566's Gate 0 outline (`docs/gate0/adr0034_a2_outline.md`), with his D1 a applied (A2.3) and every line naming the RP2040 in ADR-0034, the packet contract and ADR-0086's Decision section dispositioned (A2.8). Changes from the outline: the outline's A2.7 (where the units live) is A2.3 here and states three standing properties; ADR-0086 D1.6, D2.6, D2.7 and D2.9 join D2.5 in P4's row (the sweep found them); the packet contract's title, preamble and §6 comment are named for P4 (the sweep found them); the Caps Lock LED is named, not decided (P4).

## Amendment A3 (R0578; RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)", draft 4; the draft is releases/R0578_USB_Two_Players/docs/gate1/adr_0034_a3_draft.txt, placed at Gate 3) - the switch device gains a second word (player 2) INSIDE the existing frames; the pointing model gains an owner of the first port; the contract's reserved bits 6 (SW_STATE) and 3 (DEV_STATUS) are ASSIGNED a meaning: read by the shared consumer when it is built with the macro, produced only by the native-USB image's virtual MCU

Status: RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)", releases/R0578_USB_Two_Players/docs/gate2/risposte.md; the question releases/R0578_USB_Two_Players/docs/gate2/domanda_ratifica.md); placed 2026-12-03 at R0578's Gate 3; IMPLEMENTED on the host at Gate 3; NOT frozen (Gate 5). The text ratified is draft 4, placed from releases/R0578_USB_Two_Players/docs/gate1/adr_0034_a3_draft.txt, unchanged below this status; its paths docs/..., specs/... and tests/... are the release folder's (releases/R0578_USB_Two_Players/); the dated notes of its AMENDS / ANNOTATES rows are applied inline, in the project's form. The draft's own status line read: "PROPOSED, draft 4 (2026-12-03; Gate 2's narrow re-read applied, no change here: docs/gate2/revision4_record.txt), revision 3 after the blind Gate 2 round 2 (PASS WITH CHANGES; docs/gate2/round2_review.txt, answered in docs/gate2/revision3_record.txt); before it draft 2 after the blind Gate 2 round 1 (FAIL; docs/gate2/round1_review.txt, answered in docs/gate2/revision2_record.txt). To be put to a narrow round 2 with specs/usb_two_players.txt revision 4 ("SPEC", clauses "TP-n.m"), and then to be ratified by Francesco BEFORE ANY CODE (ADR-0034 A2.4; Manifest 6.3). Texts only."

Model in force: Sonnet 5.5. Drafted against main 5af848a1: ADR-0034 A1 (revision 8, the pointing and switch contract), A2 (variant D), the packet contract file (docs/adr/packet_contract_rp2040_pi.md) with its dated notes to R0576, ADR-0086 D1.2 (the unknown-type rule), ADR-0093 A2.

Letter: A3 follows A2 (the last on the file at the base, line 1022); checked free by a read of the file on 2026-12-03; if another amendment lands first the letter and every "A3.n" are re-read (header note).

His decisions that bind it (premises): R0578's D1 a, D2 a, D3 a, D4 b, D5 b (docs/gate0/risposte.md, verbatim); R0576's D3 a ("un giocatore ora, due giocatori in una release dopo"); the Roadmap's R-USB-TWOPLAYER row.

Form: an amendment of ADR-0034 in A1's shape (the contract's extension "inside the frozen v1 frame", no packet v2).

### A3 Context

1. WHAT THE CONTRACT SAYS TODAY: one switch device, one SW_STATE word (ARG bits 0-5; "bits 6-7 reserved"), DEV_STATUS bit 1 = pointing / switch, "bits 2-7 reserved", "Reserved bits are IGNORED on receipt" [packet_contract_rp2040_pi.md:40-41]. ADR-0093 A2.2: "Two players are NOT served: they need a second switch word and a second port, a change of the packet contract" [docs/adr/0093:811, :885].

2. THE MODEL TODAY: one `sw`, one `btn`, ptr_port 0 and sw_port 1, the first port's pins always presented by the pointing device's idle re-presentation [am_pointing_model.c:116-140, 301-328].

3. WHAT THE RP2040 EMITS: SW_STATE only from am_pad_report_to_sw (bits 0-5), DEV_STATUS only as 0x00, 0x01, 0x02, 0x03, 0x06 [firmware/rp2040/src/main.c:94-125, am_pad_report.c:122-205]. The firmware is not changed and never sets the bits below.

### A3 Decision

A3.1 SW_STATE ARG bit 6 = 1 is PLAYER 2's word (bits 0-5 as before); bit 7 stays reserved and ignored. A frame with bit 6 clear is player 1's, exactly as today (SPEC TP-4.1).

A3.2 DEV_STATUS: the class is decoded from bit 1 and bit 3: bit 1 clear = pointing (bit 3 ignored); bit 1 set, bit 3 clear = player 1's switch (0x02, 0x03, and the refused 0x06 of A1/A1.5); bit 1 set, bit 3 set = player 2's switch: 0x0B attached, 0x0A detached (0x0E and 0x0F read as 0x0A and 0x0B: bits 2 and 4-7 stay reserved and ignored) (SPEC TP-4.2).

A3.3 NO NEW TYPE: the frame, the checksum, the SEQ rule and am_pkt_valid's bound (0x0A) are unchanged; ADR-0086 D1.2's rule protects against an unknown type and has no subject here; T-OLD is not required (SPEC TP-4.3).

A3.4 THE BITS ARE ASSIGNED AND THE OLD-CONSUMER EFFECT IS STATED (G2-10): the contract says "Reserved bits are IGNORED on receipt" (packet_contract_rp2040_pi.md:41); these two bits are no longer reserved, and an older consumer does NOT ignore them harmlessly: an R0577 consumer reads a bit-6 frame as player 1's word (player 2 would overwrite player 1) and 0x0A as the player 1 switch's detach (it clears player 1's word).
     What is native-USB-only is the PRODUCER: the bits are interpreted by the SHARED consumer whenever it is built with the macro, whatever the link; only the virtual MCU of an AM_CORES_USB_PAD2 image emits them. The old-consumer case is not a configuration of any image today: the producer exists only in an image built with AM_CORES_USB_PAD2, whose consumer is the new one, in the same image (ADR-0086 A4.2), and the RP2040's firmware emits neither bit (A3 Context 3, SPEC TP-4.4, T-FWBITS).
     A Pico image rebuilt from the new tree has the macro OFF and is byte-identical to kernel8-r0575-shipped.img (named r0575-f): the Pico path keeps one player (his D1 a; SPEC TP-3.3, TP-3.5 (a)).

A3.5 THE MODEL: one object still owns both ports and all four pot pins. It gains `sw2` (player 2's word) and `p2` (the owner of the FIRST port: none, owned, release). Player 2 attached makes the model present a joystick on ptr_port INSTEAD of the pointing device (no motion is stepped on that port while the owner holds it; the owner's attach is idempotent); the pointing device's attach EDGE (the mouse wins: its first attach, not its 1 Hz repeat) or player 2's detach
     makes a release field (the all-open word once, presented BEFORE the pointing device's motion is stepped) and returns the port to the pointing device (SPEC TP-5.3-5.5, 5.7). Player 2's pin 9 is the first port's POT Y; its fire is CIA-A PRA bit 6 [AHRM node017D, node0183, node018B; project convention PA6 = port 0 settled at R0471]. (SPEC TP-5.1-5.9)

A3.6 THE ONE STATE THAT GATES: A1.2(13)'s "the attached flag gates nothing" stays for the pointing device and player 1's switch; `p2` is the one exception because a port cannot have two presenters (SPEC TP-5.11). A published owner frame has NO loss path on the native wire (publisher, drain, the port's per-class remembered DEV_STATUS, the menu's pass, the gap clear that leaves p2 alone: SPEC TP-5.11, each reason verified at its line), so NO repeat exists (declined at Gate 2 round 1: SPEC TP-7.8).
     THE MODEL'S OWN EDGE RELEASE IS NOT A LOSS AND IS NOT MIRRORED BY CORE 3 (round 2, R2-1): the mouse's attach edge releases p2 with no 0x0A, so a producer that deferred the 0x0A for room (or whose 0x01 reaches the model out of step through the port's recovery) can hold "player 2 attached" while the model holds none; a producer must therefore treat its view of player 2 as UNKNOWN until it has sent the frame that settles it, and RESEND (0x0A, or 0x0B with player 2's word: both idempotent, A3.5) rather than compare with what it sent (SPEC TP-5.4, TP-7.5, TP-7.6 (d), row 25). A consumer's rule is unchanged; the contract of the PRODUCER gains this obligation.

A3.7 THE HASH: the two new members are folded after the existing ones only when non-zero (ADR-0069 A2), so every run without a second player hashes as before.

A3.8 NAMES: am_packet.h gains AM_PKT_SW_P2 (0x40u) and AM_PKT_DEV_P2 (0x08u), constants only; the shared header is compiled by the firmware and its objects are shown identical (SPEC TP-4.7).

A3.9 WHY THIS SPELLING (SPEC TP-4.5): a new type 0x0B would raise the shared validity bound, add a record kind and an exporter case and change a Pico build's behaviour on a corrupt frame; the bits leave all of those untouched and carry the player number in the `arg` the record already stores (replay is a pure function of the record).

### A3 Alternatives considered

(a) a new type SW_STATE2 = 0x0B: rejected (A3.9). (b) player 2 as a second DEV_STATUS "word": cannot carry six bits. (c) the model deciding the player from the attached flags: rejected, it would change "gates nothing" for every flag and the record would not hold the result (SPEC TP-5.11, TP-8.1).

(d) a second model object for player 2: rejected by am_pointing_model.h:14-18 (am_chipset_pot_pins writes the whole register in one store). (e) a 1 Hz repeat of the owner's attach: DECLINED at Gate 2 round 1 (it bought nothing and zeroed player 2's word once a second: SPEC TP-7.8).

AMENDS / ANNOTATES (dated notes placed at R0578's Gate 3, after ratification: "Amended by ADR-0034 A3 (R0578), RATIFIED <date> (<his words>); placed <date>.")

| text | clause | what changes |
| packet contract section 2, the ARG row | SW_STATE "bits 6-7 reserved"; DEV_STATUS "bits 2-7 reserved" | bit 6 = player 2's word (assigned; produced only by an AM_CORES_USB_PAD2 image's virtual MCU, A3.4); bit 3 = player 2's class; the rest stay reserved |
| packet contract section 3, the PTR_BTN / SW_STATE and DEV_STATUS paragraphs | semantics | player 2's word and presence; the one gating state |
| packet contract section 4, the unknown-type row | | annotation: no new type |
| ADR-0034 A1.2(13) | "the attached flag gates nothing" | annotation: `p2` is the one exception |
| ADR-0034 A1 (the model's ports) | one switch word | two words, one owner of the first port |
| ADR-0093 A2.2's last sentence, :885 | "stays impossible without a change of the packet contract" | discharged by A3 (annotation) |

Not amended: A1.2's other clauses, A2, D2, D4, the frame, the checksum, the SEQ rule, ADR-0086 D1.2, the Manifest.

*[R0584, ADR-0034 A4, RATIFIED 2026-12-10: the Frozen Reference is not named above; it now carries the guarded additions under the same macro (the tenth correction, reference/corrections/R0584_games_campaign_corrections.patch). A3's text on the macro is unchanged.]*

FUTURE IMPLICATIONS (G2-10): a producer on ANOTHER link (a two-player Pico) must ship in lockstep with its consumer, or use a new spelling (a new type with the validity bound, the record kind and the exporter case of SPEC TP-4.5 (i)): an older consumer misreads both bits. This CLOSES the zero-cost route that Domanda 1 b described (a format an old receiver could ignore); his D1 a declined that route, so the choice is within his answer.

REGISTER (written in SIMD_PATHS_MILESTONE_STATE.md's register at freeze): R-USB-TWOPLAYER carried (closed at freeze as far as D5 b allows); R-USB-TWOPAD-REAL, R-TP-REPLAY, R-TP-THIRD, R-TP-WB0, R-TP-ORDER new; R-TP-REPEAT closed at birth, declined (SPEC 14).

QUESTIONS FOR FRANCESCO: none new in this draft; N1 (the spelling) and N4 (the owner state) are named decisions of the specification (SPEC 15) for the ratification; the one question that was his (rows 6 and 8) is answered ("a: prende subito il posto (Recommended)", docs/gate2/risposte.md); the notes are a record, docs/gate2/ratification_notes.txt.

## Amendment A4 (R0584; RATIFIED by Francesco 2026-12-10, "a: ratifico A4 (Recommended)" and "a: bersagli CMake dedicati (Recommended)") — the Frozen Reference carries R0578's player-2 pointing model, under the same macro AM_CORES_USB_PAD2 (tenth correction)

Status: RATIFIED by Francesco 2026-12-10 (his Q4 "a: ratifico A4 (Recommended)" and Q5 "a: bersagli CMake dedicati (Recommended)", releases/R0584_Games_Campaign_Corrections/docs/gate1/risposte_ratifica.txt); placed 2026-12-10 at R0584's Gate 3; IMPLEMENTED on the host at Gate 3; SITTING PASSED 2026-12-11 (rule L 73 of 73 windows to t=365, worst -94 us at t=325; the board Oracle PASS over 13,109 fields); **FROZEN 2026-12-11 (R0584)**, his "a: congela e unisci (Recommended)" (releases/R0584_Games_Campaign_Corrections/docs/gate5_freeze.txt); the Frozen Reference's tenth correction, tag `frozen-reference-r0584`.
His answer that binds it (Gate 0, as received): Q4 "a: con la macro di R0578 (Recommended)".

A4.1 CONTEXT.
  R0578 gave the machine a second player on the first port under AM_CORES_USB_PAD2 (A3.5: the pointing model gains `sw2` and `p2`, the owner of the first port;
  A3.1, A3.2: SW_STATE ARG bit 6 = player 2's word, DEV_STATUS bit 3 with bit 1 = player 2). The Frozen Reference's pointing model has none of it, so the Oracle cannot
  compare a title that reads the first port as a joystick: Live and Let Die (START THE GAME by fire on PORT 1, the game reads JOY0DAT / CIA-A PRA bit 6) FAILS at
  field 4620 with player 2 present in the machine and absent in the Reference (campaign B2: a tool gap of the comparison, not a divergence). The same applies to any
  title that polls port 1 (Impossible Mission II's script, which opens with "pad status 11", is the second witness).

A4.2 DECISION.
  The Reference's pointing model (reference/src/machine/am_pointing_model.c and reference/include/aminds/am_pointing_model.h) receives R0578's guarded additions,
  UNCHANGED in behaviour, under the SAME macro AM_CORES_USB_PAD2:
    in the header: the two comment lines of AM_PTR_EV_SW's and AM_PTR_EV_DEV_STATUS's arg descriptions (R0578's wording), the block of the five constants
    (AM_PTR_SW_P2, AM_PTR_DEV_P2, AM_PTR_P2_NONE, _OWNED, _RELEASE), and the two struct members `sw2` and `p2` after `dropped`;
    in the .c file: the six `#ifdef AM_CORES_USB_PAD2` blocks of the machine's file at its lines 149-193 (present_switch_on and present_switch, with the #else that keeps
    the base text), 231-235 (the pots), 271-275 (the fire), 336-341 and 345-371 (am_pointing_post's two cases) and 409-426 (am_pointing_model_field's release field,
    with its #else).
  NOT taken: R0521's am_pointing_model_hash (the Reference is not hashed; nothing in the model calls the hash) and its one guarded line (machine :472-476), and R0565's
  comment sentence in the header (it states a field-length fact of the machine's; the Reference's own field length is R0565's, unchanged). The Reference keeps no
  line removed: the patch is pure addition (plus the two replaced comment lines of the header).
  The default Reference is UNCHANGED: with AM_CORES_USB_PAD2 undefined the six blocks keep the #else text, which is byte for byte the Reference's text today, so the
  preprocessed files, the Reference library, both default exporters and the goldens are identical to R0580's (shown by output, section C of the specification).
  The Oracle's benches build BOTH exporters with the macro (the Reference's and the machine's), in dedicated targets named by this release, so that no default
  library, test or exporter gets the macro (R0578 TP-3.7 stands: the macro is on only in this release's and R0578's own variant libraries and benches).

A4.3 WHAT IT IS NOT. No hardware claim, no new convention, no change to the machine, no change to the board image, no change to the packet contract. R0578's text on
  the macro (A3.4: the bits are assigned; an old consumer misreads them) is unchanged and not re-argued. If the macro were taken unconditional in the Reference
  (rejected: it would change the instrument's default build and every golden's inputs), that would be a second decision of his.

A4.4 SOURCES AND CLASS. R0578's ADR-0034 A3 (docs/adr/0034-...md:1246) and its Gate 2; AHRM node0183, node017D, node018B (the port pins, as A3.5 cites them). Class: an addition
  to the instrument; the Reference is the instrument the new machine is measured against, and the instrument must model every device the machine models (Manifest 2.3.1:
  it is corrected by base plus patch, never edited).

A4.5 AMENDS / ANNOTATES (placed at Gate 3).
  | text | clause | what changes |
  | ADR-0034 A3 (R0578), its closing "Not amended" list | "the Frozen Reference" is not named | annotation: "[R0584, A4: the Reference carries the guarded additions, tenth correction]" |
  | ADR-0023 A1's list of Reference corrections (docs/adr/0023-...) | the correction list | the tenth patch is added in reference/README.md's table (the list the guard checks), not in the ADR |
  | tests/host of R0578 (TP-3.7's rule "no host target but this release's own gets the macro") | the rule | annotation: R0584's named targets are the second exception, benches only |
  | reference/README.md | the correction table | one row: the tenth patch, its sha256, the tag frozen-reference-r0584 |

A4.6 ACCEPTANCE: the two trees' pointing models agree step by step on one script ("pad status 11", "joy sw 0x40|bits", the mouse's attach edge, the release field): same pins,
  same counters; Live and Let Die's Oracle PASSES at epsilon = 0 over its 11,000 fields with the macro on in both exporters (Gate 0: PASS, with the fixed pair); with the macro off,
  nothing in the Reference's preprocessed text or output changes (the acceptance set's goldens are identical, check on output).

A4.7 ALTERNATIVES. (a) The macro unconditional in the Reference: rejected (A4.3). (b) Compile the exporters with -DAM_CORES_USB_PAD2 by a flag in a scratch build tree and no CMake
  targets: possible and cheaper to write, rejected as the primary because it leaves the Oracle's PAD2 bench as an unrecorded recipe; Q5's option b. (c) Teach the Oracle to ignore
  port 1 (declare Live and Let Die uncomparable): rejected, the rule is "ε = 0 on every comparison". (d) Copy the machine's file whole into the Reference: rejected, it would carry
  R0521's hash into the Reference.

A4.8 QUESTION FOR FRANCESCO: Q4 (and Q5, the form of the benches) of docs/gate1/ratification_questions.txt.
