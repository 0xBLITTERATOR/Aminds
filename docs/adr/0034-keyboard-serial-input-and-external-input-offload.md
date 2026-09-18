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
  6. **Ctrl+Left-Amiga+Right-Amiga → reset** via the A500 `/KBRST`
     path. **Placement (rev 1, unchanged): combo detection is
     keyboard-side (RP2040)**; it emits a distinct **RESET** event. The
     CIA-A model receives that event and asserts `/KBRST` out-of-band —
     it never encodes a reset as an SDR byte.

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

## Amendment A1 (R0471, PROPOSED 2026-09-18, revision 1) — the offload carries pointing and switch devices: four packet types, a device-neutral payload, and the model that owns the phase expansion

**Status: PROPOSED. NOT RATIFIED.** Until Francesco ratifies it, the code
keeps the ratified form (Manifest §11.1): not a line of `am_packet.h`,
`src/hal/am_input_bridge.c`, the contract document or the RP2040 firmware
changes on its account.

- **The procedure** follows the precedent ADR-0056 A1 cites for amending a
  ratified ADR inside its own open release: **a blind Gate 2, Francesco's
  ratification, then a Gate 3 addendum.** This amendment has had none of
  those yet; it is the draft that goes to the blind review.
- **Placement, stated rather than chosen silently.** ADR-0056 puts its
  amendments after its last body section (`## Future implications`). This
  ADR's last section is `## Revision history`, so A1 sits after it: same
  rule, different final section. A1 is this ADR's first amendment — it has
  evolved by revisions (rev 0–4) until now.

**Release (§28.3).** A1 changes a specification and requires new acceptance
tests. It is carried by **R0471** (the mouse), and **R0472** (the joystick)
consumes it unchanged — two releases over one amendment, because mouse and
joystick each meet a release-creation criterion and §28.3 forbids bundling
them. The contract it amends is frozen but **not target-validated for any
pointing device**: no such packet has ever been sent or decoded.

**Evidence.** `releases/R0471_Mouse_Delivery_Path/docs/research_gate0.md`
(Gate 0, complete), and the four claims that record withdrew while writing
it — three attribution defects and one architectural one, all listed in
`PLATFORM_INPUT_MILESTONE_STATE.md`.

**Amends D2, D4 and D8.** Each is annotated in place; nothing else in this
ADR changes, and D1 (variant B), D3 (fidelity lives in the model) and D9
(the binding seam) are untouched and unaffected.

### A1.1 — The conflict

**D8 is the blunt one.** *"Keyboard only. The digital buttons, quadrature
mouse/joystick and potentiometers are ADR-0022/0033. A future extension may
route USB mouse/joystick over the same B offload and host-input bridge, but
that is out of scope here."* The future it names has arrived: Francesco
instructed the mouse on 2026-09-18 and the joystick in the same sitting.

**D4's first two invariants survive; its third does not.** D4 fixes *"only
that the boundary is an event packet, never a bit stream, that it carries a
version field, and that its payload is post-keymap Amiga codes"*. The first
two hold unchanged. The third cannot: a mouse sample is two signed
displacements and three switches, and **there is no Amiga key code for it**.
D4's own type list is marked *"(rev 1)"*, so the list was never held to be
an invariant — only the three properties were.

**D2 is the constraint that shapes the answer rather than blocking it.** Its
invariant — *"No physical input driver directly changes CIA state … the CIA
model is mutated solely at the event boundary"* — is honoured literally in
the shipped code: a sweep of `src/hal/` finds no call to any `am_cia_*` or
`am_chipset_*` seam, and `main.c`'s input path is `am_kbd_model_init` →
`am_kbd_bind` → `am_kbd_post_event` → `am_kbd_model_tick`, the **model**
holding the CIA pointer. R0471's Gate 0 first proposed a local composition
in `main.c` calling the three chipset seams; **that is withdrawn**, because
D2 excludes it.

**The mechanical facts, each read from the file rather than recalled.**
- `am_pkt_valid` admits `f[2] >= AM_PKT_MAKE && f[2] <= AM_PKT_STATUS` —
  the bound lives at `include/aminds/am_packet.h:51`, **and again** as a
  copy inside the contract document's §6 code block (lines 86–103). Two
  spellings of one rule: §16.3.
- `src/hal/am_input_bridge.c`'s `process()` switches on the four types and
  closes with `default: break; /* am_pkt_valid already excluded this */` —
  so the validator and the switch are a pair, and that comment is
  load-bearing.
- **Nothing pins the bound today**: no structural guard names `am_pkt*`
  (swept across `tests/*.sh`), and `test_input_bridge.c`'s
  `test_exhaustive_codes` sweeps the **128 key codes**, not the type space.
  Extending the bound therefore breaks nothing — which is convenient now
  and is itself a gap worth closing while passing.

### A1.2 — The decision

**1. D8's scope opens, narrowly.** The offload carries **pointing and
switch devices on the controller ports** — mouse, trackball and digital
joystick. Light pen, paddles and proportional joysticks stay out: they need
the pot counter machinery (ADR-0033 D1/D4), not this transport.

**2. Four new packet types, inside the frozen v1 frame.** The framing,
checksum, SEQ machinery and resync are untouched, and `am_packetizer.c`
(28 lines, type-agnostic) needs no change at all:

| type | value | ARG |
|---|---|---|
| `AM_PKT_PTR_DX` | `0x05` | X displacement this sample, **int8 two's complement**, counts |
| `AM_PKT_PTR_DY` | `0x06` | Y displacement this sample, int8, counts |
| `AM_PKT_PTR_BTN` | `0x07` | button bitmask: bit0 left, bit1 right, bit2 middle; **1 = pressed** |
| `AM_PKT_SW_STATE` | `0x08` | switch bitmask: bit0 forward, bit1 back, bit2 left, bit3 right, bit4 button 1, bit5 button 2; **1 = closed** |

`am_pkt_valid`'s upper bound becomes `AM_PKT_SW_STATE`. **`am_packet.h` is
the normative spelling**; the contract document's §6 block is a copy and is
annotated as such, ending the §16.3 hazard rather than duplicating it again.

**3. The payload invariant, amended.** D4's third property becomes: *the
payload is post-keymap **Amiga key codes** for the keyboard types, and
**device-neutral displacements and switch states** for the pointing and
switch types — never a HID usage, and never a wire-level encoding.*

**4. The packet never carries a phase sequence — the model generates it.**
This is not a preference; it is the rule R0419's Gate 2 already established
here. An `AM_KBD_EV_SPECIAL` kind once existed to transport the keyboard's
special codes and was **removed at Gate 2 (finding F-5)** because it
contradicted D2 by transporting what the model must generate. The same rule
binds the mouse: the RP2040 sends **displacements**, and the quadrature
phase expansion — ADR-0033 D3's `D1 = NOT VQ`, `D0 = V XOR VQ`, one seam
call per distinct pin state — happens **inside the model**, which is also
the only place that can honour ADR-0033 D3's call-granularity contract.

**5. A new model, not a widened keyboard one.** `am_kbd_event_t` is
`{kind, code}` — two fields, one of them a key code — and `am_kbd_model` is
the guest-observable contract of a keyboard. The pointing/switch device gets
its **own model in `src/machine/`**, mirroring `am_kbd_model`'s interface
(`bind`, `post_event`, `tick`) and owning the three ADR-0033 seams. None
exists today (swept). D2's layering is thereby preserved exactly, with the
pointing device's ordered events as a second, sibling event family.

**6. SEQ-gap recovery differs by device family, and must.** The bridge's
current rule is keyboard semantics: any gap issues **release-all**, because
a lost BREAK strands a key down. For a pointing device that rule is wrong —
a lost displacement is not a stuck state, and releasing all buttons on every
gap would make a noisy link unusable. **On a gap affecting pointing types:
discard the partial sample and re-synchronise on the next `PTR_BTN` /
`SW_STATE`, which are absolute and self-correcting; do not synthesise
motion.** Displacements are relative and a lost one is simply lost — the
guest sees a slightly shorter movement, which is what real hardware does
when a count is missed.

**7. The port is not decided here.** Which controller port the device
occupies is R0471's open question (§9 of its Gate 0 record), blocked on a
ROM Kernel Reference Manual corpus that **is not present on this machine**.
The wire format above is port-agnostic; the port is a binding the model
takes at `bind` time.

### A1.3 — Evidence and acceptance

**What is already measured, and where it came from.**
- **The delivery bound:** 200 count pulses per inch (node0181, node010A)
  against node010A's worked ceiling of 38 in/s — **which is not a device
  limit** but the velocity an 8-bit counter read once per vertical blank can
  represent, *"(128 Counts \* 1 inch/200 Counts) / .017 sec"*. It is still
  the right design bound, because above it the guest's own reading model
  saturates. **7,600 phase transitions per second.**
- **The margin, from a committed board capture:** R0446's Gate 5 reading
  pairs 26,916,013 timed-guest steps with a median `wall_ms` of 29,681.5 on
  the conservative arm → ~906,800 steps/s ÷ `DRAIN_EVERY 32` = **~28,300
  drain calls/s, 3.7×**. Disclosed limit: that is the R0446 image, not the
  Kickstart stage, so Gate 4 owes the figure on the shipping image.
- **Firmware cost:** 614 lines total; `am_packetizer.c` **unchanged**;
  `am_hid_report.c` is boot-**keyboard** only, so the mouse boot report (3
  bytes) is a new path; `tuh_hid_mount_cb` filters
  `!= HID_ITF_PROTOCOL_KEYBOARD`, so the mouse is a second branch;
  `CFG_TUH_HID 4` with a hub already admits both devices.
- **`am_hid_mount.h` must gain a device class.** It is keyboard-specific by
  contract — *"Returns true only when this is the FIRST one tracked"* — and
  exists because multiple interfaces once emitted three STATUS packets,
  which Francesco observed on the board on 2026-09-03. **Routing a mouse
  through it unchanged would corrupt the keyboard's attach/detach
  transitions and release every held key.**
- **Guard interaction, checked before implementation.** A model in
  `src/machine/` falls inside `check_bus_discipline.sh`'s directory sweep
  (every `src/machine/*.c` but `am_memory.c` and `am_chipset.c`).
  `am_kbd_model.c` lives there, calls `am_cia_*` freely and **zero**
  `am_bus_*`/`am_memory_storage_*`, and passes — so the shape is
  known-satisfiable. **A claim corrected before this draft reached review:**
  an earlier wording here said *"a participant may not reach the CIA"*. The
  guard says no such thing — check (2) forbids a participant to reference
  `am_cpu` (ADR-0013 D5) and check (3) forbids the timed accessors
  (`am_memory_read/write8/16/32`, `am_memory_iack_cycle`) and any `am_bus_*`
  call. The phrase *"still calls no `am_bus_*` or `am_cia_*`"* is the
  guard's **description of `am_drive.c`**, not a rule it enforces — read as
  normative when it is explanatory. The real constraint is cadence, not
  prohibition: the keyboard model is ticked from `main.c`'s field hook at
  19,967 µs and appears nowhere in `am_machine.c` or `am_chipset.c`
  (verified), and the pointing model must likewise sit outside the per-CCK
  catch-up loop, whose participants are the hard-coded triple
  `am_chipset.c`, `am_cia.c`, `am_drive.c`.

**Acceptance this amendment owes its Gate 3 addendum.**
1. `am_packet.h` and the contract document agree, with the header named
   normative and the document's block annotated as a copy.
2. A round-trip host test extending `test_input_bridge.c` (22 checks today)
   over the four new types, including the ARG boundary values `0x80` and
   `0x7F` for the signed displacements.
3. **A test that the bound bites**: `TYPE = 0x09` is rejected and counted as
   `bad_frame`. Nothing asserts the bound today; this amendment must not
   leave it that way.
4. A structural guard pinning the type set across the two spellings — the
   §16.3 repair, mechanised rather than promised.
5. The SEQ-gap rule of A1.2(6) tested on both families: release-all for
   keyboard types, no synthesised motion for pointing types.
6. A mutation set showing each new clause bites, one per clause, each
   verified to have changed the file before its result counts (the R0470
   discipline).

### A1.4 — Alternatives

- **(B) Packet v2.** Bump the version nibble and carry a whole sample in
  one longer frame. Declined **for now, not on principle**: it changes the
  framing loop on both codebases (`buf[AM_PKT_LEN]`, the fixed-length
  assumption) and needs v1/v2 coexistence or a flag day, and the link
  budget shows the packing it buys is not needed — a 125 Hz mouse at three
  packets per sample is **1,875 B/s against 11,520**, 16 % of the line.
  ADR-0034's own *Future Implications* offers both routes; this amendment
  takes the cheaper one and **keeps v2 in reserve** for a change that truly
  needs a new frame shape.
- **(C) A second, independent link.** No contract change at all, but it
  spends the Pi's pin budget — and R0470's second sitting proved the
  receive pin already contended, the Pi hearing its own console. The cost
  lands on the board, where sittings are the project's scarcest resource.
- **(D) Widen `am_kbd_event_t` and reuse the keyboard model.** Rejected on
  this ADR's own precedent: the `AM_KBD_EV_SPECIAL` removal (F-5) says the
  keyboard model is the guest-observable contract *of a keyboard*, and a
  displacement is not a key.
- **(E) Send phase transitions rather than displacements.** Rejected: at
  7,600 transitions/s and 5 bytes each it is 38,000 B/s against a 11,520
  B/s link — **over budget by 3.3×** — and it puts in the transport what
  D2 requires the model to generate.

### A1.5 — Register

- **The two ADR-0033 triggers this fires** — D3's seam-contract row (*"the
  first real input bridge, whose own release must restate this contract and
  measure against it"*) and D9's harness-coherence row. Owners: Francesco.
- **The `am_hid_mount` device-class change** — owner: R0471's Gate 1;
  trigger: the first non-keyboard HID interface mounted.
- **The §16.3 duplication** of the codec between `am_packet.h` and the
  contract document — owner: this amendment's Gate 3 addendum; trigger:
  acceptance item 4.
- **The controller port** — owner: R0471's Gate 1; **blocked**: no RKM
  corpus on this machine.

### A1.6 — Decisions for Francesco

1. **Ratify A1**, or name the alternative. His instruction of 2026-09-18
   ("Ok procedi con mouse e joystick") was read by the session as accepting
   option (A) — extending the type set — and this amendment is that option
   written out. **If that reading is wrong, A1 is the wrong draft**, and
   the session says so here rather than letting the reading stand silently.
2. **ADR-0033 D9's coherence obligation**, whose trigger this release fires:
   does the pointing-device model **enforce** coherence between `pot_pin`
   and `pot_target`/`pot_open`, or does it stay stated-not-enforced? The
   session has provisionally taken the conservative branch — the model keeps
   them coherent — and records it as reversible with one word.
3. **Nothing to decide on the port**: it is blocked on a corpus, not on a
   judgement, and is the session's to close.
