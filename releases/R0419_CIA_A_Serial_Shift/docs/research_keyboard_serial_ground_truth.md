# R0419 (R-a) — Gate 0 Research Record — CIA-A Serial Shift

**Revision 2 (2026-08-29).** Revision 1 is superseded in place. R0419's
Gate 2 found four defects in revision 1 *as a record* — none of which
moved a modelled behaviour, and one of which handed the release better
evidence than it had used:

1. the sweep returned **35** nodes and the record said 34, with
   **node019A–node019D undispositioned** (A-ii: an undispositioned node
   is not a consulted source);
2. a blanket disposition claimed thirteen nodes carry no keyboard-serial
   content, and **node0117 does** — it is the node chapter 8 hyperlinks
   under the words "the CNT line" and "the SP line";
3. **node0174's disposition quoted a sentence from node0199**, and
   node0174 turned out to contain the AHRM's own **worked example** of
   the very transform F-KB2 derives;
4. the A-iv-quater discharge was stated more broadly than it was
   verified.

Corpus: the 745-node AHRM cache (`ahrm_full/`, ISO-8859-1). Corpus: the 745-node AHRM cache
(`ahrm_full/`, ISO-8859-1); all searches `LC_ALL=C /bin/grep -a`
(A-iv-bis), phrase-absence claims flattened first (A-iv-ter), and
figure nodes reached by following links out of USED nodes
(**A-iv-quater**, installed at R0418). Family B secondary source:
DiagROM, approved as a cross-check at R0415 — never a primary
source and never a code donor.

This record serves the Input milestone as a whole: it discharges
every `[G0]` tag in draft ADR-0034 and in `am_kbd_model.h`. R0419
(R-a) consumes the CIA half; R-b consumes the keyboard half.

## The sweep (A-i), executed

```
$ cd ahrm_full && LC_ALL=C /bin/grep -la -iE \
    "KDAT|KCLK|keycode|key code|handshake|SPMODE|serial data register|SDR" *.html | wc -l
35
```
*(Revision 1 printed 34. The miscount is what hid node019A–node019D.)*

Plus the whole of **Appendix G** by title enumeration (node0172-node017B,
ten nodes) and chapter 8's keyboard section (node0197-node019E), and
the Appendix F serial/ICR/control leaves the model already names.
Every node below was opened.

## Dispositions

| Node | Title | Disposition |
|---|---|---|
| node0172 | G Keyboard Interface (opener) | **USED (promoted at rev 2)** — not a roster. It states the pull-up DIRECTLY, which `am_cia.c` had recorded as an inference: "Both signals are open-collector; there are pullup resistors in both the keyboard (inside the keyboard microprocessor) and the computer." It also carries the appendix's scope sentence — "This appendix contains the keyboard interface specification for A1000, A500, A2000 and A3000" — which A-v requires stating next to F-KB10, since the specific carve-outs in node0178/node0179 govern it. |
| node0173 | G / Keyboard Communications | **USED — definitional.** F-KB1, F-KB2, F-KB6. |
| node0174 | G / Keycodes | **USED — and it carries the manual's OWN WORKED EXAMPLE of the transform**, which revision 1 missed by quoting a node0199 sentence here instead. Verbatim: "Keycodes are always 7 bits long. The eighth bit is a 'key-up'/'key-down' flag; **a 0 (high level) means that the key was pushed down, and a 1 (low level) means the key was released**" — a SECOND explicit statement of the active-low mapping, this time tying logical bit values to electrical levels. Then: "The keycode for 'B' is $35 = 00110101; due to the rotation of the byte, the bits transmitted are 01101010", and for the release "a code of $B5 = 10110101. After rotating, the transmission will be 01101011", each with its own KDAT/KCLK waveform. See F-KB2's leg 4. |
| node0175 | G / Caps Lock Key | USED — F-KB9. |
| node0176 | G / Out-of-Sync Condition | **USED.** F-KB7. |
| node0177 | G / Power-Up Sequence | **USED.** F-KB8. |
| node0178 | G / Reset Warning | **USED.** F-KB10 — and its own applicability caveat. |
| node0179 | G / Hard Reset | **USED.** F-KB10 — "Valid for all keyboards except the Amiga 500." |
| node017A | G / Matrix Table | CONSULTED — the keyboard's internal matrix; keyboard-side, not guest-observable. |
| node017B | G / Special Codes | **USED.** F-KB5. |
| node0197 | 8 / The Keyboard | **USED — the wiring.** F-KB3. |
| node0198 | 8 / How the Keyboard Data is Received | **USED.** F-KB2, F-KB4, F-KB6, F-KB11. |
| node0199 | 8 / Type of Data Received | USED — keycodes, not ASCII; up = value + $80. |
| node019E | 8 / Limitations Of The Keyboard | CONSULTED — key-rollover/ghosting, keyboard-side. |
| node00F7 | E / Keyboard (connector pins) | CONSULTED — KCLK/KDAT/+5V/GND pinout; no register content. |
| node013E | F / Serial Shift Register (SDR) | **USED** — "one shift register is used for the keyboard"; CRA6 selects input/output. |
| node013F | F / SDR / Input Mode | **USED — definitional for R-a.** F-KB4. |
| node0140 | F / SDR / Output Mode | **USED** — F-KB2's second half ("SDR data is shifted out MSB first. Serial input data should appear in this same format"); also the Timer-A baud generator and the CNT-output loop, both out of R-a's scope. |
| node0141 | F / SDR / Bidirectional Feature | USED — CNT and SP outputs are **open drain**; the SDR bitmap S7..S0. |
| node0142 | F / Interrupt Control Register (ICR) | **USED** — five sources incl. "Serial port full/empty"; read clears DATA and releases /IRQ; the set/clear mask protocol. |
| node0143 | F / Read ICR | **USED** — the bitmap: `IR 0 0 FLG SP ALRM TB TA`, so **SP is bit 3**. |
| node0144 | F / Write ICR Mask | USED — `S/C x x FLG SP ALRM TB TA`. |
| node0146 | F / Control Register A | **USED** — bit 5 INMODE ("1 = Timer A counts positive CNT transitions"). |
| node0147 | F / Bitmap of Register CRA | **USED** — bit 6 **SPMODE**, `0=input / 1=output`. |
| node0117 | E / Port Signal Assignments for 8520 CIAS | **USED (promoted at rev 2)** — the CIA-A assignment table, and the node chapter 8 hyperlinks under the words "the CNT line" and "the SP line": `SP... KDAT  keyboard data` / `CNT.. KCLK  keyboard clock`. A second Family-A witness for F-KB3. *Revision 1 swept it into a blanket "None carries keyboard-serial content", which was false; the claim is retracted.* |
| node019A | 8 / RAW Keycodes 00-3F hex | **USED (rev 2)** — the raw-code table for $00-$3F. Also the node whose links reach Figures 8-10/8-11; see the figure section. |
| node019B | 8 / RAW Keycodes 40-5F hex | **USED (rev 2)** — codes common to all keyboards. |
| node019C | 8 / RAW Keycodes 60-67 hex | **USED (rev 2) — the source for the qualifier codes three artifacts assert without citation**: `62 Caps Lock`, `63 Control`, `66 Left Amiga (or Commodore key)`, `67 Right Amiga`. ADR-0034 D3.5's `0x62`, the packet contract's raw-code space, and `test_cia_serial.c`'s Caps Lock case all now have a source. The Ctrl-Amiga-Amiga combo R-d must detect is $63/$66/$67. |
| node019D | 8 / F0-FF hex | **USED (rev 2)** — a SECOND Family-A statement of the special codes ($78/$F9/$FA/$FC/$FD/$FE), independently corroborating node017B (the B-i cross-check revision 1 did not claim). Also carries "(Not available on all keyboard models)", which narrows F-KB10 further. |
| node0153 | F / 8520 reset state | **USED (rev 2)** — cited by the spec and by `am_cia.c` for the reset state, and absent from revision 1's table entirely. "All other registers are reset to zero" is what covers `sdr_shift`/`sdr_bits`. |
| node0102, node012E, node012F, node014A, node0146, node01AC, node0271, node02AA, node02B5, node0011, node0031, node0060 | remaining sweep hits | CONSULTED — Paula's own UART (chapter 8 serial), the CIA-B port assignment table, register-summary and index pages. Individually opened; none adds a keyboard-serial statement beyond those already cited. |

**Figures (A-iv-quater) — restated at rev 2 to exactly what was
verified.** Revision 1 claimed "there is no unopened image in this
release's source set." That claim was broader than its evidence and is
withdrawn.

What IS verified, with the command pasted rather than described:

```
$ for n in node0173 node0174 node0175 node0176 node0177 node0178 node0179 \
           node017B node0197 node0198 node0199 node013E node013F node0140 \
           node0141 node0142 node0143 node0146 node0147; do
    printf "%s -> " $n
    LC_ALL=C /bin/grep -ao 'href="[^"]*"' $n.html \
      | LC_ALL=C /bin/sed 's/.*node/node/;s/\.html.*//' | sort -u | tr '\n' ' '
    echo
  done | LC_ALL=C /bin/grep -E "node02[A-F0-9]{2}"
(no output — no figure node is DIRECTLY linked from any of these)
```

Note the case: this corpus writes `href`, not `HREF`. A case-sensitive
pattern returns nothing for every node and would read as a false "no
figures linked" — worth recording, since the point of A-iv-quater is
that the tool, not the corpus, is what hides figures.

**But one hop further out, figures do exist**, and rev 2 opened the one
that is cached:

| Figure | Node | Reached via | Disposition |
|---|---|---|---|
| Inline KCLK/KDAT waveform | — | inline ASCII in node0173 | USED — transcribed under F-KB2. |
| Two more inline waveforms | — | inline ASCII in node0174 | **USED (rev 2)** — the "B" key down and up examples; F-KB2 leg 4. |
| **8-10 The Amiga 1000 Keyboard** | node02E8 | node0199 → node019A → node02E8 | **USED (rev 2): opened and read.** A keyboard layout with the raw keycode printed on every key. It is a THIRD independent source for the qualifier codes — `Caps Lock 62`, `CTRL 63`, the two Amiga keys `66`/`67`, `Shift 60`/`61` — and it cross-checks node0174's worked example directly: the **B** key is printed **35**. |
| 8-11 The Amiga 500/2000/3000 Keyboard | — | node019A's sibling link | **NOT OPENED — its GIF is not in the cache.** Out of R-a's scope (a key *layout*, which is R-d's keymap, not the CIA's serial mechanics) and **owed at R-d**, where the layout is load-bearing. Named here rather than left for a later reviewer to find. |

*(Revision 1 reached none of these, because node019A — the node that
links them — was one of the four the miscounted sweep left
undispositioned. The two defects were the same defect.)*

## Findings

### F-KB1 — The rotation, transcribed
node0173, verbatim:

> "All codes transmitted to the computer are rotated one bit before
> transmission. The transmitted order is therefore 6-5-4-3-2-1-0-7.
> The reason for this is to transmit the **up/down flag** last, in
> order to cause a key-up code to be transmitted in case the keyboard
> is forced to restore **lost sync**."

### F-KB2 — The SDR value: `SDR = ~rol(code,1)`. **THE `[G0]` KNOB, CONFIRMED**
Three independent legs, two of them Family A:

1. **Bit order (node0173).** Transmitted order `6-5-4-3-2-1-0-7`, with
   the manual's own waveform:
   ```
        KDAT    \_____X_____X_____X_____X_____X_____X_____X_____/
                  (6)   (5)   (4)   (3)   (2)   (1)   (0)   (7)
                 First                                     Last
   ```
2. **MSB-first framing (node0140).** "SDR data is shifted out MSB
   first. **Serial input data should appear in this same format.**"
   So the first bit received lands in SDR bit 7. Composing with (1):
   SDR bit 7 = code bit 6, bit 6 = code bit 5, … bit 1 = code bit 0,
   bit 0 = code bit 7 — which is exactly **rotate-left-by-one**.
3. **Polarity (node0173 + node0197).** "The KDAT line is active low;
   that is, a high level (+5V) is interpreted as 0, and a low level
   (0V) is interpreted as 1", and KDAT is wired to the CIA's **SP
   pin** (node0197). The CIA shifts in the pin's logic level
   (node013F), so a data bit of 1 arrives as an electrical low and
   shifts in as 0: **SDR holds the one's complement** of the rotated
   code.

**Leg 4 (added at rev 2) — the manual's own worked example.** node0174,
which revision 1 mis-dispositioned, does the arithmetic itself:

> "The keycode for 'B' is $35 = 00110101; due to the rotation of the
> byte, the bits transmitted are 01101010."

and for the release of the same key:

> "The keycode is still $35, except that bit 7 is set to indicate
> 'key-up,' resulting in a code of $B5 = 10110101. After rotating, the
> transmission will be 01101011."

`rol($35,1) = $6A = 01101010` ✔ and `rol($B5,1) = $6B = 01101011` ✔.
The same node states the polarity a second time, and this time it binds
logical values to electrical levels rather than describing the line:
"a 0 (**high level**) means that the key was pushed down, and a 1
(**low level**) means the key was released." Composed with node013F
(the CIA shifts the SP pin's level), `SDR = ~rol(code,1)` follows.

**This materially upgrades leg 3.** With node0174 in hand the polarity
is no longer carried by a single "active low" sentence about the line —
it is stated twice, once as a line property (node0173) and once as a
bit-value-to-level mapping (node0174), with a worked example whose
numbers check. The label "derivation" is kept, honestly, because the
corpus still never writes "SDR holds the complement"; but the
derivation now rests on two independent statements plus an example,
not one statement.

Legs 1 and 2 are transcriptions; **leg 3 is a derivation** — the
corpus states the polarity and the wiring but never writes "SDR holds
the complement". A flattened absence check confirms it:
```
$ for f in node0173 node0198 node013F node0140 node0197; do sed -e 's/<[^>]*>//g' $f.html \
    | tr '\n' ' ' | tr -s ' ' | LC_ALL=C /bin/grep -oa -iE ".{70}(invert|complement|one's comp).{90}"; done
   (no output — only node0173's "active low" sentence and node0198's
    "active low pulse" about KCLK match the wider pattern)
```

**Family B corroboration (DiagROM, R0415-approved cross-check).** Its
own keyboard read, on hardware that boots real Amigas:
```c
uint8_t raw = *(volatile uint8_t *)0xbfec01;   /* CIA-A SDR   */
raw = ~((raw >> 1) | (raw << 7));              /* ror.b #1, not.b */
```
i.e. `code = ~ror(SDR,1)`. Complement and rotation commute, so this
inverts to `SDR = ~rol(code,1)` — **identical to the derived value**.
A Family-A derivation and an independent Family-B implementation
agree, so the knob is confirmed rather than assumed.

**Verdict on `am_kbd_wire_encode`, as delivered:**
```c
uint8_t rotated = (uint8_t)((logical << 1) | (logical >> 7));
return (uint8_t)(~rotated);              /* = ~rol(logical,1)  */
```
**CORRECT. No change.** `am_kbd_wire_decode` is its exact inverse and
matches DiagROM's recovery. *(Per the user's instruction, no SDR value
is relied on anywhere in R0419 except through this confirmed knob.)*

### F-KB3 — The wiring
node0197: "The keyboard is interfaced to the system via the serial
shift register on one of the 8520 CIA chips. The keyboard data line
(KDAT) is connected to the **SP pin**, the keyboard clock (KCLK) is
connected to the **CNT pin**." node013E: "In the Amiga system one
shift register is used for the keyboard, and the other is unassigned."
→ CIA-**A**.

### F-KB4 — Input-mode shift semantics and the SP interrupt (`[G0]` G-2)
node013F, verbatim and complete:

> "In input mode, data on the SP pin is shifted into the shift
> register on the **rising edge** of the signal applied to the CNT
> pin. After **eight** CNT pulses, the data in the shift register is
> **dumped into the serial data register** and an **interrupt is
> generated**."

Two structural consequences R0419 must honour: the shift register and
SDR are **separate** (SDR changes only on the 8th pulse, not
progressively), and the interrupt is raised **with** that transfer.
ICR bit 3 = SP (node0143's bitmap). node0198 corroborates: "After a
data byte has been received from the keyboard, an interrupt from the
8520 is issued to the processor."

**One intra-node tension, resolved (Family B discipline within a
single node).** node0198 opens "On each transition of this line, one
bit of data is clocked in" and then states "The clock is an active low
pulse. **The rising edge of this pulse clocks in the data.**" The
specific sentence governs, and it agrees with node013F's "rising
edge", which is Appendix F's normative register description. Modelled:
**rising edge only.** Recorded so the loose sentence is not later read
as a second source.

### F-KB5 — The special codes, and that they share the rotation (`[G0]` G-4)
node017B, verbatim: "The special codes are 8-bit numbers; there is no
**up/down flag** associated with them. However, the **transmission bit
order** is the same as previously described." → they pass through the
SAME `am_kbd_wire_encode`. Values: `$78` reset warning, `$F9` last
code bad/next is retransmitted, `$FA` keyboard output buffer overflow,
`$FB` unused, `$FC` selftest failed, `$FD` initiate power-up key
stream, `$FE` terminate power-up key stream, `$FF` unused.

### F-KB6 — The handshake (`[G0]` G-3, first half)
node0173: "When the computer has received the eighth bit, it must
pulse KDAT low for at least 1 (one) microsecond… **Software MUST pulse
the line low for 85 microseconds** to ensure compatibility with all
keyboard models." node0198 gives the mechanism from the CIA side:
"This handshake is issued by the processor **pulsing the SP line low
then high**."

Since KDAT *is* the SP pin (F-KB3) and SP is **open drain** (node0141),
the processor drives it by switching the shift register to **output**
mode — CRA bit 6 SPMODE, `1 = output` (node0147) — and back.
**Family B confirms the exact idiom**: DiagROM sets CRA bit 6, waits,
clears it (`$BFEE01 |= 1<<6` … `&= ~(1<<6)`), which is precisely the
"SPMODE toggle" ADR-0034 assumed without a source. Now sourced.

### F-KB7 — Lost sync and `$F9` (`[G0]` G-3, second half)
node0176: no handshake within **143 ms** of the last clock ⇒ the
keyboard enters resync mode, clocking out single `1` bits and waiting
143 ms between each until a handshake arrives; sync restored leaves
"a garbage character" in the computer, which appears as a **key
release** precisely because the up/down flag is transmitted last
(the F-KB1 rationale, closing the loop). Then: "it is the keyboard's
responsibility to inform the computer… It does this by transmitting a
'lost sync' code (value $F9…) to the computer. **Then it retransmits
the code that had been garbled.**" Order is therefore **`$F9` first,
then the retransmit** — which is what the delivered reference model
does (`fifo_push_front` of the byte, then of `$F9`).

### F-KB8 — Power-up stream (`[G0]` G-5)
node0177: after self-test, sync is achieved by slowly clocking out 1
bits until a handshake arrives; then, if the self-test **succeeded**,
`$FD` "initiate power-up key stream", the codes of all keys currently
down (with up/down set to *down*), then `$FE` "terminate key stream".
"The usual sequence of events will therefore be: power-up;
synchronize; transmit `$FD`; transmit `$FE`." — so the empty-keyboard
case really is just the two codes, as the reference model queues.
On failure, `$FC` instead, **without waiting for a handshake**, then a
blink-code loop. Explicit warning transcribed: "The keyboard must not
transmit a **lost sync** code after re-synchronizing due to a power-up
or **restart**; only after re-synchronizing due to a handshake
time-out."

### F-KB9 — Caps Lock (ADR-0034 D3.5)
node0175: the key "generates a keycode only when it is pushed down,
never when it is released. However, the up/down bit is still used.
When pushing the Caps Lock key turns on the Caps Lock LED, the up/down
bit will be 0; when pushing Caps Lock shuts off the LED, the up/down
bit will be 1." **Confirms ADR-0034 rev 1's placement**: the lock is a
keyboard-side decision, and the Amiga side sees an ordinary
make/break-shaped code — the CIA model needs no Caps Lock logic.

### F-KB10 — The reset path: **the A500 is NOT documented** (`[G0]` G-6)
This is the one `[G0]` item the Authorized Technical Ground Truth
**does not close**, and it must not be invented.

- node0178 (Reset Warning) opens with its own applicability caveat:
  "This feature is available on **some A1000 and A2000 keyboards**.
  You cannot rely on this feature for all Amigas." It then describes
  the `$78` warning, the two warning codes, the 250 ms KDAT-low
  requirement and the 10-second window.
- node0179 (Hard Reset) opens: "Hard Reset happens after Reset
  Warning. **Valid for all keyboards except the Amiga 500.**" It then
  describes the keyboard pulling **KCLK low for 500 ms**.

So for the **A500 — this project's only in-scope machine (Roadmap
§12)** — the AHRM documents neither the reset-warning handshake nor
the KCLK-low hard reset. The draft ADR's suspicion was right, and the
gap is wider than it assumed: it is not that the A500 uses a
*different* documented path, it is that **Appendix G excludes the A500
from the path it documents and offers no replacement**.

**Consequence, binding on R-b and on ADR-0034 D3.6:** no A500
`/KBRST` mechanism may be modelled from this corpus. Family B (A500
schematics) lies outside the Authorized Technical Ground Truth (§4.3.1)
and cannot settle it alone. **RESET is therefore carried as an
out-of-band Ordered Input Event with no SDR encoding** — which is what
ADR-0034 D3.6 already specifies, and which is exactly the shape that
survives the gap, since it asserts a line rather than transmitting a
documented byte. What must NOT be done is to model `$78` + the
two-code/250 ms/10 s A1000-A2000 dance as if it were the A500's.
**Owner: Francesco. Trigger: an A500 schematic or primary source for
`/KBRST`, or a decision to accept the A1000/A2000 sequence explicitly
as a documented divergence.**

### F-KB11 — The keyboard's type-ahead buffer, and the `$FA` trigger
node0198: "If another keystroke is received before the previous one
has been accepted by the processor, the keyboard microprocessor holds
keys in a **10 keycode type-ahead buffer**." That is the source for
the overflow question the plan asked to close: the depth is **ten
keycodes**, and `$FA` (F-KB5) is what announces the overflow.

**Divergence flagged for R-b, not for R0419:** the delivered reference
model uses a 16-slot FIFO with 15 usable (`AM_KBD_FIFO_LOG2 4`). Ten is
the sourced depth. What the corpus does **not** state is which entry
is dropped when the buffer fills, or whether `$FA` displaces or
follows the queue — so the depth is now sourced while the drop policy
remains a convention to row at R-b. Recorded here; R0419 does not
contain the keyboard FIFO and is unaffected.

## Family B — weighting

DiagROM is used twice above (F-KB2, F-KB6) and in both cases it
**corroborates** a Family A derivation rather than overriding a Family
A statement — the protocol's B-i shape. Where the two families could
have conflicted (the composed SDR transform), they agree exactly. No
Family A statement was set aside in favour of a Family B one.

## `[G0]` discharge table

| `[G0]` tag (ADR-0034 / `am_kbd_model.h`) | Finding | Status |
|---|---|---|
| G-1 SDR value transform (rotation + polarity) | F-KB1, F-KB2 | **CLOSED — knob confirmed unchanged** |
| G-2 SP interrupt timing | F-KB4 | **CLOSED** |
| G-3 handshake + 143 ms + resync/`$F9` | F-KB6, F-KB7 | **CLOSED** |
| G-4 special codes + whether they rotate | F-KB5 | **CLOSED — they do** |
| G-5 power-up stream framing | F-KB8 | **CLOSED** |
| G-6 A500 `/KBRST` mechanism | F-KB10 | **NOT CLOSED — source gap, owner Francesco** |
| Buffer-overflow trigger | F-KB11 | **PARTIALLY CLOSED** — depth sourced (10), drop policy still a convention for R-b |
| Handshake ↔ next-byte readiness | F-KB6, F-KB7 | **CLOSED** |
| `AM_KBD_HANDSHAKE_TIMEOUT_US` = 143000 | F-KB7 | **CLOSED — value confirmed** |
| Special-code values `$78/$F9/$FA/$FC/$FD/$FE` | F-KB5 | **CLOSED — all six confirmed verbatim** |

## Scope handed to Gate 1 (R0419 / R-a only)

The CIA-A **serial receive** mechanics and nothing else: a shift
register distinct from SDR, shifting the SP pin on CNT rising edges;
the 8th-pulse transfer to SDR with ICR bit 3; the ICR read-to-clear
rule already implemented; SPMODE (CRA bit 6) governing input vs
output, and the guest's SPMODE toggle as the handshake the model can
observe. **OUT:** every keyboard behaviour (F-KB5, F-KB7-F-KB11) —
that is R-b; any HAL or host wiring — that is R-c. **OUT** also: SDR
*output* mode (node0140's Timer-A baud generator and CNT-output loop),
which stays deferred with its own ADR-0022 note.
