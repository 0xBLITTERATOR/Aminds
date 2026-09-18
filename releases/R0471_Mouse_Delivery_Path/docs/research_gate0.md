# R0471 — Gate 0: the mouse's delivery path, and the decision that is Francesco's

**2026-09-18.** Opened under §28.3 on the register's own provision —
`PLATFORM_INPUT_MILESTONE_STATE.md` names "the mouse/joystick HAL path" as
*"named here so they cannot be forgotten"*. Same reason R0470 was opened:
**because the record names it.**

**The short version.** The machine side of the mouse is *entirely built and
entirely unreached*: three seams, zero callers outside tests. Nothing about
Amiga hardware needs deciding — ADR-0033 ratified it. What needs deciding is
**how a USB mouse's motion crosses the wire**, because the packet contract
that carries the keyboard is keyboard-shaped by construction and is frozen,
host-tested, and shared verbatim with the RP2040 firmware. **That is
Francesco's, under §6.3.**

---

## 1. The gap, restated exactly

| piece | state | read from |
|---|---|---|
| quadrature counters, `JOY0DAT`/`JOY1DAT`/`JOYTEST` | **built** (R0418) | `am_chipset.c:3639-3700` |
| pot pins, `POTGO`/`POTGOR`, the wired-AND read | **built** (R0418) | `am_chipset.c:1025-1043`, `:1204-1224` |
| CIA-A PRA input wiring | **built** (R0452) | `am_cia.c:435-455` |
| `am_chipset_joy_pins` / `pot_pins` / `pot_target` callers | **none outside `tests/machine/test_ports.c`** | mechanical grep across `src/` and `include/` |
| host test surface | **838 lines, inherited** — `test_quadrature`, `test_table_8_3` already drive full phase tables | `tests/machine/test_ports.c` |
| USB mouse → Pi | **does not exist** | — |

So R0471 is not a chipset release. It is a **delivery** release.

## 2. Family A — the corpus sweep, with dispositions

Per `GATE0_RESEARCH_PROTOCOL.md`, run with `LC_ALL=C /bin/grep -a` (A-iv-bis),
bare pattern for the node **list** with context printed separately
(A-iv-quinquies), and newline-flattened before any absence claim (A-iv-ter).

**Corpus: 746 nodes.** Matches: `mouse` 30, `proportional` 19, `quadrature` 4,
`mouse button` 9, `XBUT` 1 (node010D), `pulses per inch` 1 (node0181).

**A claim of mine withdrawn, before it could stand.** This section first said
that extracting ADR-0033's citations mechanically (26 node ids) left **19
nodes with no disposition**, and presented three of them as on-topic findings
the protocol requires resolving before Gate 2. **That is false, and the error
was mine in the choice of instrument:** per-node dispositions do not live in
an ADR's text, they live in the release's research record. R0418's
`docs/research_ports_ground_truth.md` carries a section headed *"Dispositions
(all 56 swept nodes, each opened)"*, and **every one of the 41 nodes in this
release's union appears in it** — verified by diffing the two id sets, which
returns empty. The three I had flagged are disposed there explicitly:
node00FF *"USED — DB9 pins: 1 FORWARD/V, 2 BACK/H, 3 LEFT/VQ, 4 RIGHT/HQ,
5 POTX/button3, 6 FIRE/button1, 9 POTY/button2"*; node0109 *"USED — J11 =
right port (JOY1DAT/POT1DAT), J12 = left port (JOY0DAT/POT0DAT)"*; node0184
*"USED — paddle pair wiring (Figure 8-4); X-Y proportional joystick."*

**What this sweep is worth, stated at its true value:** it independently
reproduced a ratified release's disposition set and reached the same readings
of the same nodes. That is corroboration, and corroboration is not nothing —
but it is **not** the discovery of a research gap, and this record claimed one.
The dispositions below are therefore recorded as *this release's own reading*
of nodes R0418 had already opened, not as debt being repaid:

- **Navigation, no content (11):** node01AD (List of Figures), node01AE
  (Glossary), node01D6 (Glossary/controller), node0207 (Glossary/mouse),
  node023F (List of Tables), node025B, node025C, node026F, node0272,
  node0278, node027D (indices).
- **False positives (2):** node00DD, node00EC — chapter 5 audio, where
  "proportional" carries an unrelated sense.
- **Chapter/appendix front matter (3):** node0003, node0006, node017C.
- **On-topic, READ (3):**
  - **node00FF** — the DB9 pin table: `1 FORWARD* (MOUSE V)`, `2 BACK* (MOUSE
    H)`, `3 LEFT* (MOUSE VQ)`, `4 RIGHT* (MOUSE HQ)`, `5 POT X (or button 3)`,
    `6 FIRE* (or button 1)`, `9 POT Y (or button 2)`.
  - **node0109** — *"Mouse or trackball, **3 buttons max**"*; and the
    connector naming: *"J11 is the **right** controller port connector
    (JOY1DAT, POT1DAT). J12 is the **left** controller port connector
    (JOY0DAT, POT0DAT)."*
  - **node0184** — the parent *Reading Proportional Controllers*, whose four
    children ADR-0033 cites but whose own text it does not: paddle pair and
    X-Y proportional joystick. **No constraint on the mouse beyond its
    children's.** Recorded because an on-topic node left undisposed is, in the
    protocol's words, *"a finding the record must resolve before Gate 2"*.

Additionally read in full for this release, all already cited by ADR-0033:
node0180, node0182, node0183, node018B, node017E, node010C, node012E.

## 3. Family B — the weighing, and a primary-source conflict resolved

**The conflict.** Two primary nodes disagree on which CIA-A PRA bit belongs to
which controller port:

- **node0182** (ch. 8, *Mouse Buttons*): *"The left button on the Amiga mouse
  is connected to CIAAPRA ($BFE001). **Port 1 uses bit 6 and port 2 uses bit
  7.**"*
- **node010C** (App. E, *Fire Buttons*), prose: *"PRA0 bit **7** = Fire\*
  **left** controller port; PRA0 bit **6** = Fire\* **right** controller
  port."*

Getting this backwards puts the mouse's left button on the wrong port — a
defect **no host test would catch**, because either assignment is internally
consistent.

**Resolved, on five witnesses:**

1. **node0183** states it outright: *"The fire buttons for **ports 0 and 1**
   are connected to bits **6 and 7** of CIAAPRA ($BFE001)."*
2. **node012E** — Appendix F's register table, the authority node0182 itself
   points to (*"See Appendix F"*):
   `BFE001 pra /FIR1 /FIR0 /RDY /TK0 /WPRO /CHNG /LED OVL`, bits 7…0. So
   **bit 7 = /FIR1, bit 6 = /FIR0**.
3. **node010C's own Figure E-1**, read from the unflattened HTML rather than
   the squashed text layer: the PRA row's two labelled cells are
   `|FIRE 1\|FIRE 0\|` immediately under the `7 … 0` ruler. **The figure
   contradicts the prose printed above it.**
4. **node0182** agrees once its naming is resolved: it counts ports 1-based
   ("port 1", "port 2"), so its "port 1" is port 0 → bit 6.
5. **node017E** is consistent: *"CIAAPRA ($BFE001) Input and output for pin 6
   (port 1 & 2 fire buttons)"*.

**Ruling: bit 6 = /FIR0 = port 0 = left connector J12 = JOY0DAT; bit 7 =
/FIR1 = port 1 = right connector J11 = JOY1DAT. Active low (0 = pressed).**
node010C's prose sentence is the lone dissenter and is contradicted by its own
figure — recorded, not deleted. Following it would have been mechanism **B2**,
*trusted isolation*, which has already cost this project twice (SRC-1, F-13).

**A naming trap, recorded because it nearly caught this record.** The same
manual uses **two port numberings**: node0183 says "ports 0 and 1" (0-based);
node018B and node0182 say "port 1 / port 2" (1-based) for the same two
physical connectors. A record that mixes them produces a mouse on the wrong
port. Every port number below is **0-based**, matching the model.

**And the attribution is corrected here rather than left flattering:** this
trap is **already a ratified finding — `F-PT11`**, ADR-0033 D1: *"Port 0 is
the manual's "port 1" (LEFT, J12, JOY0DAT/POT0DAT); port 1 is its "port 2"
(RIGHT, J11) — F-PT11."* This sweep reproduced it independently and reached
the same answer, which is worth something as corroboration but is **not a
discovery**, and the first draft of this record presented it as one. D1 also
pins the index convention this record derived arithmetically from
`pot_pin_level`: **`i = port*2 + axis`, axis 0 = X, 1 = Y**, with the
POTGO/POTGOR bit for channel `i` at DAT `8+2i` / OUT `9+2i` — and D1's own
worked example, *"i=0 → DATLX bit 8 = port 1 pin 5 = middle mouse button"*,
confirms §4's mapping. **The ratified ADR, not this record's arithmetic, is
the citation for both.**

## 4. The wiring map — every element sourced, and the model's own conventions

> **A FOURTH CLAIM OF MINE WITHDRAWN, AND IT ENLARGES THE RELEASE.** This
> section first described the mouse as *"a local composition in `main.c`"*
> calling the three seams at the drain site. **ADR-0034 D2 excludes that
> shape**, and it is a Decision, not a note: *"The invariant 'No physical
> input driver directly changes CIA state' holds: the driver produces
> ordered events only; the CIA model is mutated solely at the event
> boundary."* The shipped keyboard path honours it **literally** — a sweep
> of `src/hal/` finds **no** call to any `am_cia_*` or `am_chipset_*` seam,
> and `main.c`'s input path is `am_kbd_model_init` → `am_kbd_bind` →
> `am_kbd_post_event` → `am_kbd_model_tick`, with the **model**, never the
> driver, holding the CIA pointer.
>
> **So R0471 needs a mouse MODEL, the analogue of `am_kbd_model`** — bind,
> post_event, tick — not a driver that pokes the seams. That is new
> architecture, it enlarges this release, and it is a further reason the
> ratification below is real rather than procedural. A sweep confirms none
> exists today (`am_mouse*`, `*mouse_model*`, `*joy*_model*`: no hits in
> `src/`, `include/`, `tests/`, `firmware/`).
>
> **The apparent third voice, reconciled rather than chosen between.**
> ADR-0033 D9 says *"A host-input bridge (real mouse/joystick → the three
> seams) is **tools-side**, the R0417 D5 shape."* That sentence sits under
> **`## Future implications`**, a non-normative section; ADR-0034 D2's
> invariant is a **Decision** in a ratified ADR. Under Manifest §11.1 the
> Decision governs, so D9's sentence records an expectation about a host
> instrument and does not constrain the shipped path. What D9 *does* bind,
> and this release inherits, is the obligation it names in the same breath:
> *"the call-granularity contract in D3 — one seam call per distinct pin
> state … so the bridge inherits it rather than rediscovering it as lost
> counts."*
>
> The map below therefore says **which seam carries what**; it no longer
> says who calls it. The caller is the mouse model, and D2 fixes that.

Read from the code, not inferred from the manual:

| what | how it reaches the machine | convention, read from |
|---|---|---|
| **motion** | `am_chipset_joy_pins(c, port, x, xq, y, yq)` | `port > 1` rejected; `base = port*4`; JOY0DAT read passes `port = 0` → **port 0 = JOY0DAT = left**. Within the word: `base+0`=X, `+1`=XQ, `+2`=Y, `+3`=YQ (`am_chipset.c:3646-3661`) |
| **counters** | `joy_cnt[port*2+0]` = horizontal, `[port*2+1]` = vertical | `am_chipset.c:1192-1193`, matching node0180 (*"Bits 15-8 vertical, Bits 7-0 horizontal"*) |
| **left button** | `am_cia_port_a_input_bits(cia, 0x40, …)` for port 0 | bit 6 = /FIR0 (§3). The seam exists and is **free**: its one caller is `am_chipset_disk_sense` with literal mask `0x3C`, so PA6/PA7 *"cannot be reached from the disk path"* (`am_cia.c:435-447`) |
| **right button** | `am_chipset_pot_pins`, bit **1** (LY) | `pot_pin_level(i)` reads `potgo >> (9+2i)` / `>> (8+2i)`; against node018B's table, i=1 → DATLY/OUTLY = *"port 1, pin 9 (**right mouse button**)"* |
| **middle button** | `am_chipset_pot_pins`, bit **0** (LX) | same derivation, i=0 → DATLX = *"pin 5 (**middle mouse button**)"* |

`pot_pin` is documented *"0 = pulling low / pressed"* — already the polarity a
pressed button needs, and the pull-up idiom (`OUT=1, DAT=1`) is node018B's only
documented way to read those two buttons.

**The decode is not ours to write.** ADR-0033 D3 puts the step *inside* the
seam: `D1 = NOT VQ`, `D0 = V XOR VQ`, `p = (D1<<1)|D0`, `d = (p-q)&3`,
`d==1`→`++`, `d==3`→`--`. **The pins are the counter's clock**, so the driver
delivers *phase states*, never counts.

## 5. The bound, and the margin — measured, not recalled

**The bound.** node0181 and node010A both give 200 count pulses per inch;
node010A derives 38 in/s — and the provenance matters and is stated here
exactly, because it is easy to inherit it wrong: *"with a 200 count-per-inch
mouse sampling during each vertical blanking interval, the maximum velocity …
becomes: Velocity < (128 Counts \* 1 inch/200 Counts) / .017 sec = 38 in/sec"*.
**That is not a physical limit on the device.** It is the velocity ceiling
imposed by an 8-bit counter read once per vertical blank. It is nonetheless the
right design bound, for a better reason than "the maximum": **above it the
guest's own reading model saturates, so motion delivered faster is
uninterpretable by definition.** 200 × 38 = **7,600 phase transitions/s**.

**The margin, measured.** The guest loop calls its drain hook every
`DRAIN_EVERY 32` steps (`guest.c:345`, `:408`, `:530`). From R0446's Gate 5
reading — a committed board capture with an identical workload on both arms —
the timed guest ran **26,916,013 steps** with median `wall_ms` **29,681.5**
(base arm, the conservative one):

```
906,800 steps/s  ÷  32  =  ~28,300 drain calls/s      vs  7,600 transitions/s
                                                          → 3.7x margin
```

**Caveat, stated rather than buried:** that measurement is the R0446 image, not
the Kickstart stage, so it characterises the guest loop rather than the
shipping image. It is a committed measurement on this hardware, not arithmetic
from memory — and Gate 4 owes the figure on the actual image.

Per-vertical-blank sampling is **not** sufficient (ADR-0033 D3: short by ~127×).
The drain site is; no change to `guest.c` is implied.

## 6. The wire — and why the frozen contract does not fit

`include/aminds/am_packet.h` is **5 fixed bytes**: `FRAME_VER(0xA1)`, `SEQ`,
`TYPE`, **one** `ARG`, `CHK`. Its own header states the terms: *"nothing here
is a decision a release makes, it is an input both consume"*, and it is shared
**verbatim** with the RP2040 firmware. `am_pkt_valid` currently rejects any
`TYPE > 0x04`. §5 of the contract document lists what it *deliberately does not
carry*; §3 maps every TYPE to an `am_kbd_*` call.

The bridge is keyboard-shaped in every field: `held[16]` is 128 bits of raw key
codes, both sinks are typed `am_kbd_event_t`, and it includes `am_kbd_model.h`.
A mouse sample — two signed deltas plus three buttons — **does not fit one ARG
byte**, and the firmware's own emit type `am_kbd_out_t` is `{uint8_t type;
uint8_t arg;}`.

**This is not an unforeseen problem.** ADR-0034's *Future Implications* names
this exact route: *"USB mouse/joystick offload is wanted (**extend the packet
type set and the bridge**); or the packet contract needs a **v2** (the version
field exists for exactly this)."*

### Costs, measured on the files

| | |
|---|---|
| RP2040 firmware total | **614 lines**, five files |
| `am_packetizer.c` | **28 lines, TYPE-agnostic** — forwards `out.type`/`out.arg` without interpreting them. **No change needed for a new TYPE.** |
| `am_hid_report.c` | **176 lines, boot *keyboard* report only** — reasons in HID key usages. A mouse boot report (3 bytes: buttons, dx, dy) is a **new path**, not an extension |
| `main.c` `tuh_hid_mount_cb` | filters `!= HID_ITF_PROTOCOL_KEYBOARD` and returns. A mouse is `HID_ITF_PROTOCOL_MOUSE`: **same callback, a second branch** |
| `am_hid_mount.h` | **keyboard-specific by contract** — *"Returns true only when this is the FIRST one tracked"*, built because multiple interfaces sent three STATUS packets (Francesco saw it on the board, 2026-09-03). **A mouse routed through it would corrupt the keyboard's STATUS transitions and release all held keys.** Needs its own counter or a device-class field |
| link budget | 115200 8N1 = 11,520 B/s. A 125 Hz USB boot mouse at 3 packets/sample = **1,875 B/s, 16 % of the link** |

## 7. The options

**(A) Extend the TYPE set inside the frozen v1 frame.** New TYPEs carry dx, dy
and buttons as separate 5-byte packets; the Pi expands deltas into the phase
sequence at the drain site.
*Touches:* `am_pkt_valid`'s upper bound in the frozen shared header; the
contract document; a non-keyboard sink path in the bridge. *Does not touch:*
framing, checksum, SEQ, resync — or the packetizer at all.

**(B) Packet v2.** Bump the version nibble, define a longer frame carrying a
whole mouse sample in one packet.
*Touches:* the framing loop on both sides (`buf[AM_PKT_LEN]`, the fixed length
assumption), plus a v1/v2 coexistence or a flag day for the keyboard.
*Cleaner result, larger blast radius.*

**(C) A second, independent link.** The mouse gets its own UART and decoder;
the contract is untouched.
*Touches:* the Pi's pin budget — and R0470's second sitting already proved the
receive pin is contended (the Pi was hearing its own console). *Cost lands on
the board, where sittings are the scarcest resource.*

**My recommendation: (A).** It is the route ADR-0034 pre-named, it leaves the
framing machinery and the packetizer untouched, and it keeps **v2 in reserve**
for a change that genuinely needs a different frame shape. (B) spends the
version field now, to buy packing efficiency the link budget shows is not
needed.

## 8. What is Francesco's

1. **The delivery option (A / B / C).** It changes a frozen, host-tested
   artifact shared by two codebases — Manifest §6.3, a public surface and a
   cross-release contract. **Ratification required before Gate 1.**
2. **ADR-0033 D9's harness-coherence trigger has fired.** D9: *"`pot_pin` and
   `pot_target`/`pot_open` are two views of one physical pin … keeping them
   coherent is the harness's obligation, stated rather than enforced. Owner:
   Francesco … trigger: **the first release that drives both views from one
   device model**."* R0471 is that release — the mouse's right and middle
   buttons are `pot_pin`, and the same pins carry `pot_target`/`pot_open`. His
   ruling: does R0471 **enforce** coherence, or does it stay stated?
3. **ADR-0033's SEAM-CONTRACT trigger has also fired, and this record named
   only one of the two.** D3's row reads: *"Row: owner Francesco (it binds a
   future HAL surface); trigger: the first real input bridge, whose own
   release must restate this contract and measure against it."* R0471 **is**
   that bridge. A sweep of every `trigger:` line in ADR-0033 — **five**, at
   lines 69, 73, 184, 392 and 601 — shows R0471 fires exactly **392 and
   601**; the other three await a source or hardware. Swept rather than
   recalled, which is how the omission was found. The obligation is the
   ADR's own wording: Gate 1 restates the contract in the specification,
   Gate 4 measures the delivered rate against 7,600 transitions/s.

## 8bis. Scope note for the joystick — a claim withdrawn within the hour

Francesco extended the scope to the joystick. On reading **node010B** alone
(*"5 Unused … 9 Unused"*) this session told him a joystick needs only
`joy_pins` plus the PRA fire bit, touches no pot pin, and so does not fire
D9's coherence trigger — that mouse and joystick "separate cleanly".

**Table 8-1 (node017D) governs and says otherwise.** Its Joystick column
gives **pin 9 as Button 2**, marked optional, and pin 9 is a pot pin (LY/RY);
node0183 corroborates (*"Some, but not all, joysticks have a second
button"*). node010B is not wrong — it describes the **four-switch** joystick,
and the optional second button lies outside that description.

**Consequence: a two-button joystick touches `pot_pin` exactly as the mouse
does, and D9's coherence obligation covers it too.** The defect's shape —
concluding from one node before cross-checking the table that governs it — is
the one this record has now logged three times in a day.

**§28.3, decided and recorded rather than bundled:** the mouse and the
joystick are two changes each meeting a release-creation criterion, so they
take **two releases in sequence over one contract extension** — R0471 the
mouse, **R0472** the joystick (verified free) — not one release carrying
both. The contract amendment they share is drafted once, in ADR-0034.

## 9. The one research question still open, and it is mine

**Which controller port does the mouse occupy?** node0109 fixes the connector
names (J12 = left = port 0 = JOY0DAT/POT0DAT; J11 = right = port 1), but which
port the Amiga's *own software* treats as the mouse port is a question for the
ROM Kernel manuals, and this sweep covered the AHRM only. **Owner: this
session. To close at Gate 1, on sources — not by symmetry and not by
recollection.** Everything in §4 is written port-parametrically so the answer
changes a constant, not a design.

## 10. What Gate 1 owes

- the delivery format, once Francesco has ruled (§8.1);
- the mouse port (§9), closed on RKM sources;
- the delta→phase expansion: how many phase presentations per delta, and the
  bound restated against the drain cadence measured on the shipping image;
- the coherence obligation, per §8.2;
- a structural guard, since — exactly as in R0470 — the HAL path compiles only
  in the cross target and **no host test can execute it**.
