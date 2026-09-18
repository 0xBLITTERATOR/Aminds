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

## Amendment A1 (R0471, PROPOSED 2026-09-18, revision 6) — the offload carries pointing and switch devices: five packet types, a device-neutral payload, and the model that owns the phase expansion

**Status: PROPOSED. NOT RATIFIED. Revision 6**, after five blind Gate 2 reviews
(7, 6, 6, 4 and 4 blocking). Attempt 5 reported that **all fourteen of revision
5's claimed repairs landed**, endorsed the direction a fifth time, and stated
that *"every blocking repair is two or three sentences and none changes a
decision"*. Its four findings were verified by the session against the
artefacts — three of them by recomputation against the shipped code — and all
four stood. Nothing in attempt 5's "what revision 5 gets right" list is
touched here.

Until ratification the code keeps the ratified form (§11.1). Procedure per
ADR-0056 A1: blind Gate 2, ratification, Gate 3 addendum. Annotations to D2,
D4 and D8 land **at ratification**.

**Release (§28.3).** Carried by **R0471**; **R0472** (registered) consumes it —
see A1.2(4), which changes what that consumption means. **ADR-0055 Amendment
A1** is ratified or refused with this one.

### A1.1 — The conflict

**D8** confines this ADR to the keyboard. **D4's** first two invariants survive
— an event packet, a version field — and its third cannot: no Amiga key code
exists for a displacement, and D4's type list is marked *"(rev 1)"*. **D2's**
invariant — *"No physical input driver directly changes CIA state"* — is
honoured literally in the shipped code and shapes the answer: a model, not a
driver that pokes seams.

The codec is spelled **five times** — `am_packet.h` (normative), the contract
document §6, and three frozen release `specs/` copies (R0419, R0422, R0424),
which are validated history and are **not rewritten** (§10.1, §36.2).

### A1.2 — The decision

**1. D8's scope opens, narrowly** — pointing and switch devices on the
controller ports. Light pen, paddles and proportional joysticks stay out.

**2. Five new packet types**, inside the frozen v1 frame; `am_packetizer.c`
needs no change (28 lines, forwards `out.type`/`out.arg` uninterpreted):

| type | value | ARG |
|---|---|---|
| `AM_PKT_PTR_DX` | `0x05` | X displacement this sample, int8 two's complement, **Amiga counts**, saturating |
| `AM_PKT_PTR_DY` | `0x06` | Y displacement, same rules |
| `AM_PKT_PTR_BTN` | `0x07` | bit0 left, bit1 right, bit2 middle; **1 = pressed**; bits 3-7 reserved |
| `AM_PKT_SW_STATE` | `0x08` | bit0 forward, bit1 back, bit2 left, bit3 right, bit4 button 1, bit5 button 2; **1 = closed**; bits 6-7 reserved |
| `AM_PKT_DEV_STATUS` | `0x09` | bit0 **1 = attached**, 0 = detached; bit1 **0 = pointing device, 1 = switch device**; bits 2-7 reserved |

**3. THE AMENDMENT MAKES TWO EDITS TO THE FROZEN HEADER, NOT ONE (B-3).**
Revision 5 said the raised bound was *"this amendment's **only** edit"*. **That
is false and falsifiable from the header it names:** `AM_PKT_PTR_STATUS` — and
now `AM_PKT_DEV_STATUS` — exists nowhere in the tree, so the five names and
values above can only be added to the enum at `include/aminds/am_packet.h:22-23`,
four lines above the bound that references them. The two edits are:

```c
enum { AM_PKT_MAKE = 0x01, AM_PKT_BREAK = 0x02,
       AM_PKT_RESET = 0x03, AM_PKT_STATUS = 0x04,
       AM_PKT_PTR_DX = 0x05, AM_PKT_PTR_DY = 0x06,
       AM_PKT_PTR_BTN = 0x07, AM_PKT_SW_STATE = 0x08,
       AM_PKT_DEV_STATUS = 0x09 };
```

and `am_pkt_valid`'s bound: `f[2] >= AM_PKT_MAKE && f[2] <= AM_PKT_DEV_STATUS`.
**Both, and nothing else in that header.**

**4. THE SWITCH DEVICE GETS ITS OWN ATTACH AND DETACH (B-4), AND IT COSTS NO
NEW TYPE.** Revision 5 opened the scope to switch devices and gave the presence
signal to the pointing device alone — so an unplugged joystick holding a
direction or a fire button reached **none** of the three recovery paths: a SEQ
gap needs a gap and an unplug produces none; the unpopulated-port rule is about
a port configured empty at `bind`; and the 8 ms floor's *cessation* had no
timeout. That is precisely what the contract says STATUS exists to prevent —
*"Detach recovery is what keeps the Amiga from latching a phantom key when the
USB keyboard is unplugged"* — and it was **foreclosed rather than merely
omitted**, because acceptance item 3 pins `0x0A` as invalid and a sixth type
would need a second amendment to the same frozen header.

**The repair uses the free bits this amendment's own rule already licenses.**
`AM_PKT_DEV_STATUS` (`0x09`, renamed from `PTR_STATUS` because it is no longer
the pointer's alone) carries the device class in ARG bit 1: `0x00` pointing
detached, `0x01` pointing attached, `0x02` switch detached, `0x03` switch
attached. **No new type, the bound unchanged at `0x09`, acceptance item 3
unchanged.** On a detach the model clears that device's state only — buttons
and switches released, the other device untouched — and presents its port's
reset posture per A1.2(11).

**5. ARG validation and encoding rules.** The decoder masks ARG with `0x7F`
for MAKE/BREAK (`am_input_bridge.c:78,82`, pinned by
`test_input_bridge.c:120-135`). **The five new types must NOT be masked** — an
int8 displacement needs its sign bit. **Reserved bits are sent zero and IGNORED
on receipt**, not rejected, so a future sender may use them — which is the rule
(4) above relies on.

**6. Mixed versions are undetectable by construction.** `AM_PKT_FRAME_VER` is
`0xA1`: **the frame marker and the version nibble are the same byte**, so a
frame of another version fails the start gate as `bad_sync`, and `bad_version`
is — in the bridge's own words — *"never incremented in v1"*
(`am_input_bridge.c:179-192`). The new types ship **inside v1**, so there is no
version difference to detect.

**What a mismatched pair actually does**, traced: an un-upgraded decoder
rejects a new type at `am_pkt_valid`, `resync()` slides the window and returns,
and `process()` — the sole writer of `last_seq` — is never reached, so
`last_seq` stays **stale** and the next valid keyboard packet raises a SEQ gap
and a `release_all()`. **The declared detection mechanism is therefore the
existing `kbd_seq_gaps` counter** already printed on every Kickstart status
line and pinned by `check_input_integration.sh:152-162`: a mismatched pair
shows as a *rising* `kbd_seq_gaps` with `kbd_bad_frame` rising in step. Owner:
R0471's Gate 1. **Trigger: any capture showing both counters climbing together
on a link that was previously clean.** Whether to spend the v2 bump after all
is put to Francesco at A1.6(5) (C-6).

**7. Bit → seam routing, complete, with polarity on all three surfaces.**

| wire bit | pin | seam argument | polarity |
|---|---|---|---|
| `PTR_BTN` bit0 / `SW_STATE` bit4 | pin 6 | CIA-A PA6 (port 0) / PA7 (port 1), via `am_chipset_fire_pins` | **active low** — node0183, *"A 0 here indicates the switch is closed"* |
| `PTR_BTN` bit1 (right) / `SW_STATE` bit5 (button 2) | pin 9 | **POT Y** → `pot_pin` index 1 (port 0) / 3 (port 1) | active low — `pot_pin` *"0 = pulling low / pressed"* |
| `PTR_BTN` bit2 (middle) | pin 5 | **POT X** → `pot_pin` index 0 / 2 | active low, same |
| `SW_STATE` bit0 forward | pin 1 | **V** → `am_chipset_joy_pins(…, y, …)` | active low — node0183 |
| `SW_STATE` bit1 back | pin 2 | **H** → `…(…, x, …)` | active low |
| `SW_STATE` bit2 left | pin 3 | **VQ** → `…(…, yq)` | active low |
| `SW_STATE` bit3 right | pin 4 | **HQ** → `…(…, xq)` | active low |

Pins from node00FF, which carries **all seven** including *"6 FIRE/button1"*
(C-5), and node017D's Table 8-1 (pin 9 = Button 2). Indices from ADR-0033 D1's
`i = port*2 + axis`, axis 1 = Y.

**8. One model, owning all four pot pins and both ports**, selected by TYPE;
the wire carries no device index. **The model sits OUTSIDE `am_machine_t`**, as
its keyboard sibling `g_kbd_model` does, which keeps the whole-struct
`machine_state_equal` comparisons valid with no new instrument.

**9. THE BRIDGE→MODEL PATH IS NAMED (C-4).** A1 makes normative statements
about what the bridge does to the pointing device's state, but
`am_input_bridge_t`'s two sinks are `am_kbd_event_t`-typed
(`am_input_bridge.h:33-34`, `:51-53`) and `held[16]`/`present` are keyboard
state. Alternative (D) rejects widening `am_kbd_event_t`. **The decision here:
a THIRD SINK on the existing bridge, carrying a typed pointing event** —
one bridge, one SEQ stream, one framing path, and the keyboard's sinks
untouched. The event type's spelling is Gate 1's; that there is a third sink
and not a second bridge is fixed here, because §16.3 requires the coupling be
explicit in the decision that creates it.

**10. §15.6 from ownership.** `pot_pin` is *"the EXTERNAL drive on each pot
pin"* (`am_chipset.h:2300`): the model is its **owner**, not its mirror.
*(`pot_pin`'s idle-high `$0F` is **CC-32, a rowed convention** — ADR-0033 D1
row 7 — not a transcription.)*

**11. THE RE-ASSERTION CADENCE, IN FIELDS.** The poll and tick run on the field
hook (`main.c:1583-1588`, `AM_KS_FIELD_US 19967u`, **50.08 fields/s**).

> **The model presents the full pin state of both ports on every field tick**,
> whether or not a packet arrived and whether or not anything changed.

That is **four re-assertion writes per field (≈200/s) plus the expansion**. The
expansion's true unit, corrected (C-2): `am_chipset_joy_pins(c, port, x, xq, y,
xq)` takes a **port** and steps **both axes in one call**
(`am_chipset.c:3665-3699`), so a diagonally-moving mouse needs at most **128
calls per PORT per field = 6,411 calls/s, carrying 12,822 transitions/s**. The
call ratio against the re-assertion writes is **32×**, not the 64× revision 5
gave by setting writes against transitions. Performance is a non-issue either
way (ADR-0033 D6: no bus cycle, no slot).

**The walk and the expansion are ATOMIC within the field hook (C-8):**
`ks_field` runs between fields, so no guest instruction interleaves with a
128-call expansion or a three-call walk. That is what makes the intermediate
phases unobservable, and it is the premise A1.5's batched-expansion row rests
on.

**12. THE PHASE WALK: ONE CASE, ONE DIRECTION, AND A CRITERION THAT CAN BE MET
(B-1).** `am_chipset_reset` zeroes `joy_cnt` and sets `joy_pins = 0xFF`
(`am_chipset.c:799-803`), desynchronising the stored phase from the model's.
Revision 5's remedy was right in diagnosis and wrong in three particulars, all
recomputed here against the shipped seam:

| held phase | direct re-present | walk **upward** | walk downward |
|---|---|---|---|
| p=0 idle | `0` [upper6 **0**] | `0` [**0**] | `252` [63] ✗ |
| p=1 forward | `1` [**0**] | `1` [**0**] | `253` [63] ✗ |
| p=2 fwd+left | `2` [**0**] | `2` [**0**] | `254` [63] ✗ |
| p=3 left/right | `255` [63] ✗ | `3` [**0**] | `255` [63] ✗ |

- **The walk is needed for `p = 3` ONLY** — the phase a lone `VQ`/`HQ` pull
  produces. For `p = 0, 1, 2` direct re-presentation already leaves the upper
  six bits at zero, `p = 2` because CC-35's `d == 2` branch writes
  `(joy_cnt & 0xFC) | p` (`am_chipset.c:3696`).
- **The direction is UPWARD** (`0 → 1 → 2 → 3`), stated because it was not:
  downward is the shorter route to `p = 3` and **injects −1 in every case**,
  idle included.
- **The criterion is the UPPER SIX BITS, not "no injected count"** (C-7).
  ADR-0033's invariant makes `joy_cnt & 3` **be** the live phase
  (`am_chipset.h:2302-2309`; the seam calls it an invariant holding *"at every
  instant"*), so a held forward **must** read `1`. Revision 5's acceptance
  item 8 asked Gate 3 for a test that no correct implementation can pass.

**13. THE CPI CONVERSION, ITS RESIDUAL, AND THE CAP — CORRECTED (B-2).**
`acc += delta * 200; out = clamp(acc / cpi, -127, +127); acc -= out * cpi`,
the clamp feeding back so clamped counts are delivered next report. **`acc`'s
unit is Amiga counts × cpi**, so one report's worth is `127 × cpi` and four
reports' worth is **`4 × 127 × cpi`**. Revision 5 wrote `4 × 127 × cpi/200`,
which is **1/200 of it and independent of the device**: recomputed, it pins the
accumulator at **2.54 Amiga counts at 400, 1000 and 1600 CPI alike**, a
sustained ceiling of **1.59 in/s** against a PAL design point of 32.05. **The
cap is `acc` clamped to ±`4 × 127 × cpi` in an `int32_t`; counts beyond it are
DISCARDED, not queued.** Motion is delayed by at most four reports (≈32 ms).
The decision — delay then discard — is unchanged and correct under §7.3. The
residual is cleared **on device unmount** and at no other time: clearing it on
a SEQ gap is not implementable, the link being unidirectional (contract §1).

**14. Saturation and an unconditional report floor.** The payload saturates at
±127 and never wraps. **The firmware sends a sample at least every 8 ms while a
device is attached**, moving or still.

**15. The unpopulated port** is presented in its reset posture — `pot_pin` bits
**1**, `joy_pins` nibble `0xF`, PA bit **1** — all of which read as *open / not
pressed*.

**16. The gap rule.** The bridge detects a gap on the packet **after** the loss
and records nothing about the lost one, so the lost TYPE is unknowable. **On
any SEQ gap: release-all for the keyboard's held set, clear both devices'
button and switch state, resynchronise; no motion is ever synthesised.** A
button can be wrong for at most **one field plus one report interval ≈ 28 ms**.
Its cost to the keyboard — one SEQ over one link — is registered in A1.5.

**17. The ports are a PAIR.** Two constants, one per device, at `bind` time:
which device on port 0 (left, J12) and which on port 1 (right, J11). A
**declared convention**: the AHRM names both ports and fixes neither, the RKRMs
are absent by a recorded project condition, node000A names the software stack.

**18. ADR-0033 D9's COHERENCE QUESTION, RESTATED CORRECTLY (C-3).** Revision 5
said the two views go incoherent *"after `am_chipset_reset` … until the next
POTGO"*. **Both halves are false**, and the code says so: reset leaves
`pot_open = 0x0F` **and** `pot_pin = 0x0F` (`am_chipset.c:794`, `:798`) —
**coherent**, and ADR-0033 D1 row 3 chooses them to be. And a POTGO write
cannot restore coherence: `pot_open` is written only by
`am_chipset_pot_target` (`:3618`, `:3621`) and by init/reset.

**The real incoherence:** it arises whenever the model drives a pot pin **low**
for a pressed button while `pot_open` still marks that channel open — reset or
no reset, and for as long as the button is held.

**Both branches with their cost, so the decision is a choice and not a
question:**
- **ENFORCE** — the model calls `am_chipset_pot_target(…, AM_CHIPSET_POT_OPEN)`
  or a crossing count alongside each pot-pin change. Cost: **a fourth seam call
  per button per field**, which changes A1.2(11)'s write count, A1.2(15)'s
  unpopulated-port posture and acceptance item 9.
- **LEAVE STATED** — as D9 has it today. Cost: a guest that reads POTGOR and
  POTxDAT sees two different devices for as long as a button is held.

**A1 leans to ENFORCE**, on §7.3's first priority: the guest-visible
disagreement is a fidelity defect, and the fourth call costs nothing measurable
(ADR-0033 D6). Francesco's to settle.

### A1.3 — Evidence and acceptance

**The bound, at the shipping machine's standard.** node010A derives at
`.017 sec` — **NTSC**. PAL, with the project's own field period (19 967 µs):
128 / 200 / 0.019967 = **32.05 in/s → 6,411 transitions/s per axis**, and per
field **exactly 128 per axis**. The 7,600 figure is conservative on PAL.

**What the cadence bounds is latency, not counts — for displacements.** For
`SW_STATE` it is false and **CC-35 governs**. A1 accepts CC-35 on D3's own two
reasons: for the JOYSTICK observable the choice is invisible (Table 8-3 reads
only the low two bits, exact either way), and presenting intermediates would
assert the very sample order the sources do not state.

**The link budget, for both devices.** 115200 8N1 = 11,520 B/s. Mouse alone:
3 packets × 125 Hz × 5 B = 1,875 B/s, **16.3 %**. With R0472's joystick also
attached, `SW_STATE` adds a fourth packet — ~2,500 B/s, **≈21.7 %**,
continuously, since the floor is unconditional.

**Acceptance owed by the Gate 3 addendum.**
1. `am_packet.h` named normative, **its enum gaining the five enumerators and
   its bound raised to `AM_PKT_DEV_STATUS`** — both edits; the contract
   document's §6 block annotated as a copy; the three frozen `specs/` copies
   listed as historical and **left byte-identical**.
2. Round-trip tests over the five new types, ARG `0x80`/`0x7F`, and that they
   are **not** `0x7F`-masked; reserved bits ignored on receipt.
3. The bound bites: `TYPE = 0x0A` rejected and counted.
4. A structural guard pinning the type set across the two live spellings.
5. The gap rule on both families, with the **28 ms** bound measured.
6. `DEV_STATUS` detach releases a held button **for each device class
   independently** — ARG `0x00` and `0x02` tested separately.
7. The CPI residual: 1000 CPI slow motion non-zero, no drift over 10,000
   reports, the clamp feeding back, and **the cap at `4 × 127 × cpi`** shown by
   a 200 in/s run leaving no coasting.
8. **RESET**: a held button restored within one field, and a held joystick
   direction re-established by an **upward** walk with **no change in
   `joy_cnt`'s upper six bits**.
9. The empty port: three surfaces reading *open* on every field.
10. A mutation set showing each clause bites, each mutation verified to have
    changed the file first.

**What Gate 4 measures:** the field hook's sustained cadence under load and the
input-to-guest latency.

### A1.4 — Alternatives

- **(B) Packet v2** — declined for now; v2 stays in reserve, and whether to
  spend it is put to Francesco at A1.6(5).
- **(C) A second link** — spends the Pi's pin budget; R0470's second sitting
  proved the receive pin contended.
- **(D) Widen `am_kbd_event_t`** — the keyboard model is the contract *of a
  keyboard*. A third sink replaces it (A1.2(9)).
- **(E) Send phase transitions** — 7,600/s is per axis, so a diagonal gives
  ~15,200/s × 5 B = **76,000 B/s against 11,520, over by 6.6×**.
- **(F) A masked `am_chipset_pot_pins`** — a §6.3 change where one model solves
  the same problem (§6.5).
- **(G) WITHDRAWN** — its premise (*"no reader exists"*) was false; and by
  A1.2(10) the model is the owner, so there is nobody to ask.
- **(H) A sixth type for the switch device's presence** — considered for B-4
  and declined: it would raise the bound to `0x0A`, re-point acceptance item 3,
  and spend a type where two reserved ARG bits already carry the class.

### A1.5 — Register

- **ADR-0033's two fired triggers** — D3's seam contract, D9's coherence (A1
  leans to enforcing; A1.2(18) gives both branches their cost). Owner:
  Francesco.
- **Mixed-version deployment is undetectable by construction** (A1.2(6)); the
  declared detection mechanism is `kbd_seq_gaps` rising with `kbd_bad_frame`.
  Owner: R0471's Gate 1. **Trigger: both counters climbing together on a link
  previously clean.**
- **The keyboard's exposure to pointing traffic**, ≈21.7 % duty with two
  devices. Owner: Francesco; trigger: any phantom key release on hardware.
- **PA6/PA7 are a cache, not a derivation** — unlike bits 2-5, re-derived
  before every PRA read. Owner: Francesco; trigger: a guest reading a stale
  button.
- **`am_kbd_out_t` carries a pointing sample under a keyboard name**; the
  rename is the Gate 3 addendum's, or the name is recorded as historical.
  Owner: R0471's Gate 1.
- **The batched-expansion convention**; **CC-35 accepted**; **the light pen and
  paddles** as future `pot_pin` claimants. Owners as before.
- **Carried into Gate 1 intact:** §16.4 ordering between the two families over
  one link; `am_hid_mount`'s device class; the CPI default.

### A1.6 — Decisions for Francesco

1. **Ratify A1 revision 6 and ADR-0055 Amendment A1 together** — or name the
   alternative.
2. **ADR-0033 D9's coherence obligation**: **enforce** (a fourth seam call per
   button per field, changing three other clauses) or **leave stated** (a guest
   reading POTGOR and POTxDAT sees two different devices while a button is
   held). A1 leans to enforcing; A1.2(18) gives each branch its consequence.
3. **The controller ports, as a pair** (A1.2(17)).
4. **The keyboard's exposure** (A1.5): accept it with the deferred per-family
   SEQ, or require the mitigation now.
5. **Whether to spend the v2 bump after all** (C-6). A1 declines it — the
   budget does not need the packing and v2 is worth more held in reserve — but
   mixed-version pairs are undetectable by construction, and that is a §6.3
   call rather than this amendment's.
