## Amendment A2 (R0566, PROPOSED, revision 1) — variant D: the HID decode on the Pi and the same event stream over an in-memory link; the virtual keyboard MCU; one set of portable units for two producers

*This text is appended to `docs/adr/0034-keyboard-serial-input-and-external-input-offload.md` after Amendment A1 once ratified; its dated notes go into the clauses the table of A2.8 names. Until then it lives here, in R0566's records.*

**Status: PROPOSED, revision 2 (2026-11-22, after Gate 2 attempt 1). Not ratified.** Gate 2 attempt 1 (blind, Opus) returned BLOCKED (`releases/R0566_USB_Sources_And_Move/docs/gate2/blind_review_1.md`); revision 2 applies its findings that touch this text (C-1, C-2, C-3, N-9; `docs/gate2/response_1.md`). It goes next to a narrow blind re-review on Opus (`gate-architecture-review`, R0566's Gate 0 model decision), with ADR-0088 (the source ruling), and then to Francesco for ratification, **before any code** (Roadmap v2.3 §9B, *ADR-0034 Amendment A2*: "Drafted at P1's Gate 1, put to a blind Gate 2 and ratified by him before any code").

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

Each row was checked against the text it cites, at `50b54669`. Applied inline at ratification in the project's form, `> **[Amended by ADR-0034 A2 (R0566), RATIFIED by Francesco <date> ("<his words>").]** ...` (or *Annotated*).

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
