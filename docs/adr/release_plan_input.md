# Input Milestone — Gate 0 checklist & release briefs (R-a … R-e)

> **CLOSED 2026-09-19.** All five briefs are delivered and their releases frozen; see §4. This document is kept as the record of what was planned and what each brief became — it is not a resumption point.

*Operational companion to draft ADR-0034 (rev 1). DRAFT / pre-Gate-0. This is
the document you hand the Aminds release agent, one brief at a time.*

---

## 0. How to feed the Aminds Claude agent (read first)

The agent is the repository's **autonomous release agent**, and it works
**only** through its own process. You do not hand it code; you land the right
inputs where it auto-loads them and then name one release. Concretely:

1. **Land the approved artifacts in the repo, in the shapes it already reads:**
   - the ratified **ADR-0034** in `docs/adr/0034-...md`;
   - this file and the **packet contract** as ADR companions (or copied into
     each release's `specs/`);
   - the **host oracle** kit (`am_kbd_model.h`, `am_kbd_model_ref.c`,
     `test_am_kbd_model.c`, `spec_am_kbd_model.md`) into R-a/R-b's `tests/host`
     and `specs/`;
   - the **keymap** (`am_keymap.*` + `test_am_keymap.c`) into R-d's tree.
2. **Open the milestone by updating the active state file.** `CLAUDE.md` item 1
   names the active state file as the resumption point; today that is
   `CUSTOM_CHIPSET_MILESTONE_STATE.md`. Add an "Input milestone" section (or a
   new state file and repoint `CLAUDE.md` item 1) whose opening names: ADR-0034,
   this plan, the packet contract, and **the exact next action** ("execute
   R-a"). The agent reads `CLAUDE.md` → the active state file → these documents
   on every session start; that chain *is* how it gets fed.
3. **Give it one release at a time**, in words like: *"Execute R-a per its brief
   in `release_plan_input.md`. Ground truth comes from the Gate 0 checklist §1.
   Acceptance = the host oracle green. Follow Gates 0–5."* Then let its
   COMPREHENSIVE AUTONOMY run the Gates without pausing between releases.
4. **Keep exactly two things for yourself** (they are in the ADR and every
   brief): **ratifying ADR-0034** (an Architectural-Authority decision, §6.3)
   and **bare-metal validation on real RPi4** (yours alone). The agent stops
   and hands off cleanly at the latter.
5. **Hold the [G0] discipline.** The agent must close the Gate 0 record (§1)
   and confirm the single encoding knob (`am_kbd_wire_encode`) against Appendix
   G **before** relying on any SDR value. A `[G0]` item used without a source is
   a No-Fabricated-Knowledge defect that a Gate will bounce.

Do **not** paste `am_usb_key_adapter.c` at it as "code to adapt": hand it the
*spec + oracle*, which its process can digest. (This same box is repeated at the
foot of each brief in one line, so a brief is self-contained.)

---

## 1. Gate 0 research checklist (the record the agent must produce)

Per `docs/guides/GATE0_RESEARCH_PROTOCOL.md` (two-family discipline:
completeness, then source weighting). Every answer becomes an `F-KB…`
finding with its node/source, and each **discharges a `[G0]` tag** in
`spec_am_kbd_model.md` / ADR-0034.

**Family A — primary (Authorized Technical Ground Truth):**
- **AHRM, Appendix G (keyboard)** — fetch and record:
  - G-1 The exact **SDR value transform**: the transmission-order rotation
    *and* the KDAT active-low polarity, i.e. what a real CIA holds in SDR and
    what recovery the guest performs (NOT/ROR order and polarity). → discharges
    spec row 1, the `am_kbd_wire_encode/decode` knob.
  - G-2 **SP interrupt** timing: when it asserts relative to the 8th bit. → row 2.
  - G-3 The **handshake** sequence and the **143 ms** deadline, incl. the
    resync behaviour and where `$F9` sits relative to the retransmit. → rows 3,5.
  - G-4 The **special codes** `$78/$F9/$FA/$FC/$FD/$FE`: meanings, and whether
    they travel through the same rotation. → rows 4,6.
  - G-5 The **power-up key stream** framing (`$FD`, keys-down, `$FE`). → row 4.
  - G-6 The **A500-specific reset** path (`/KBRST`): the proposal itself warns
    the keep-KCLK-low path is *not* the A500's — establish the real A500
    mechanism. → row 6.
- **AHRM, Appendix F (CIA leaves the model already names)** — confirm against:
  `node013E` (serial line, input mode), `node0140` (SDR-out→CNT loop),
  `node0142` (ICR sources incl. SP), `node0147/0149` (CRA/CRB, SPMODE),
  `node0141` (CNT/SP open-drain / idle level). → underpins R-a's register
  semantics (SP set/clear via ICR, handshake = SPMODE toggle).

**Family B — corroborating (weighed, never overriding Family A):** candidate
sources to consult and weight per the protocol — the Kickstart keyboard.device
observable behaviour; DiagROM's keyboard checks (already an evaluated oracle,
R0415); A500 schematics for the `/KBRST` line. Record agreements/conflicts;
a Family-A/Family-B conflict is resolved on stated grounds, as ADR-0032 did.

**Open modelling questions to close in the record:**
- The exact **buffer-overflow** trigger (what fills, when `$FA` is emitted, what
  is dropped) → spec row 6 drop-policy.
- The exact interaction between the guest handshake (SPMODE toggle) and the
  model's readiness to present the next byte → rows 3–4.

Gate 0 is **not** done until every `[G0]` tag in the spec/ADR maps to an `F-KB`
finding with a node/source.

---

## 2. Release briefs

Each brief is Smallest-Correct-Change and names its own acceptance. The agent
runs Gates 0–5 on each; the model policy is the repo default (Sonnet, escalate
per the Gate Model Policy only if Gate 0 finds genuinely new architecture).

### R-a — CIA-A serial shift (SDR / CNT / SP)
- **Objective:** make the CIA-A serial receiver real in `am_cia.c` — SDR shifts
  under a CNT clock in input mode, SP (ICR bit 3) asserts after 8 bits and
  clears per the ICR-read rule, the handshake is the guest's SPMODE toggle.
  Discharges ADR-0022's deferred "SDR shifting".
- **Depends on:** Gate 0 §1 (G-1, G-2, F-nodes). Prerequisite of all the rest.
- **Scope IN:** the register-level serial mechanics and their interrupt.
  **OUT:** the keyboard behaviour (power-up/$F9/$FA/serialization) — that is R-b;
  any HAL/host wiring — that is R-c.
- **Acceptance:** a host test (state-injection, the existing CIA test style)
  that drives the shift and asserts SDR content (via the `am_kbd_wire_*` knob),
  SP set/clear timing, and the SPMODE-toggle handshake path. No hardware.
- **Deliverables:** `RXXXX_CIA_A_Serial_Shift/` with Release Document, `specs/`,
  `tests/host/`, `docs/`. Updates `am_cia.c`/`.h` only.

### R-b — Keyboard receive model
- **Objective:** the guest-observable keyboard behaviour of ADR-0034 D3, behind
  the Deterministic Event Boundary, fed by Ordered Input Events: serialization
  (one code per handshake), power-up `$FD/$FE`, lost-sync `$F9` + retransmit,
  overflow `$FA`, and the `/KBRST` reset event.
- **Depends on:** R-a; Gate 0 §1 (G-3, G-4, G-5, overflow question).
- **Scope IN:** the keyboard input model + its event-boundary seam. **OUT:** the
  physical link/HAL (R-c), Caps Lock/reset-combo detection (R-d, RP2040).
- **Acceptance:** **`test_am_kbd_model.c` green** against the real model (the
  delivered `am_kbd_model_ref.c` is the golden reference; the real code must
  pass the same oracle). No hardware.
- **Deliverables:** `RXXXX_Keyboard_Receive_Model/` full release folder; the
  oracle kit lives in its `tests/host/`.

### R-c — HAL platform driver + event-boundary wiring (RPi4)
- **Objective:** on RPi4, ingest the packet stream (per the **packet contract**)
  over UART, decode it, and emit Ordered Input Events into the boundary → the
  R-b model. First hardware-touching release.
- **Depends on:** R-b; the frozen packet contract.
- **Scope IN:** the Pi-side platform driver + decoder + boundary wiring.
  **OUT:** the RP2040 firmware (R-d); any CIA behaviour (R-a/R-b).
- **Acceptance:** host round-trip test of the decoder against the packet
  contract's reference codec (encode → byte-wise resync + decode → events);
  then **hand off to Francesco** for the on-hardware UART-ingest check. The
  agent prepares the validation artifact and **stops** at the bare-metal step.
- **Deliverables:** `RXXXX_Input_HAL_Bridge/` + `src/hal/rpi4/` additions;
  `host/validation_report.md` skeleton for Francesco to fill.

### R-d — RP2040 firmware for Solution B
- **Objective:** the second codebase — USB HID host → keymap → **packetizer**
  (packet contract) over UART. Owns Caps Lock locking and the Ctrl-Amiga-Amiga
  combo → RESET packet (ADR-0034 D3.5/D3.6, D5).
- **Depends on:** the packet contract; reuses `am_keymap.*` (+ its host test)
  wholesale, and the proposal's Caps Lock / combo logic as behavioural spec.
- **Scope IN:** the RP2040 firmware, its own provenance/versioning, its own
  tests. **OUT:** anything Pi-side.
- **Acceptance:** host tests — `test_am_keymap.c` (already green) + a packetizer
  round-trip against the contract codec + a Caps Lock/reset-combo state test;
  then **hand off to Francesco** for on-device USB validation. Reentrancy bug
  from the proposal (`tuh_task()` inside the reset path) must not be carried in.
- **Deliverables:** a separate firmware tree (its own `CMakeLists.txt`,
  `tusb_config.h`), release-documented like the rest.

### R-e — Integration + bare-metal validation
- **Objective:** the two halves together on real hardware: USB keyboard →
  RP2040 → UART → RPi4 → Aminds → a guest that reads keystrokes.
- **Depends on:** R-c, R-d.
- **Scope IN:** integration glue + the end-to-end validation plan. **OUT:** new
  behaviour (everything is already specified and unit-verified upstream).
- **Acceptance:** **Bare-metal validation on physical RPi4 — Francesco alone.**
  The agent produces the validation plan and captures template, and **stops**.
- **Deliverables:** `RXXXX_Input_Integration/` + `host/validation_report.md`.

---

## 3. Sequencing and what stays with Francesco

Order: **R-a → R-b** (both host-verifiable, the fidelity core) → **R-c ∥ R-d**
(can proceed in parallel behind the frozen packet contract) → **R-e**. The
agent runs Gates 0–5 autonomously throughout. **Yours, and only yours:**
ratify ADR-0034 before R-a starts; perform the bare-metal validations at R-c,
R-d and R-e. Everything else the agent can close on host oracles alone — which
is exactly why the fidelity was specified as guest-observable behaviour with a
host test attached to each release.

*(Feeding reminder, per brief: land the artifact in the repo where the agent
auto-loads it, update the active state file to name the next action, then ask
for one release at a time; keep ADR ratification and bare-metal validation.)*

---

## 4. Closure — the decomposition is complete (2026-09-18)

**R-a … R-e are all delivered**, and this plan's job is done:

| brief | release | state |
|---|---|---|
| **R-a** CIA-A serial shift | R0419 | frozen |
| **R-b** keyboard receive model | R0420 | frozen |
| **R-c** HAL driver + bridge | R0422 | frozen, on-hardware ingest validated 2026-09-03 |
| **R-d** RP2040 firmware | R0424 | frozen, seven on-device checks 2026-09-03 |
| **R-e** integration + bare-metal validation | R0470 | **FROZEN 2026-09-19** (Gate 5); accepted 2026-09-18 at the fourth sitting |

**What R-e's acceptance proves**, and it is narrower than "the input milestone
is done": a keystroke crosses the whole chain into a *running Kickstart guest*
— USB → RP2040 → UART → bridge → model → CIA-A → AmigaDOS — photographed at the
`1>` prompt. The 2026-09-03 validations had proved the same chain in the
**R0422 bring-up stage of the standard image**; nobody had bridged it to the
Kickstart image until now, and the plan never said who would. That gap is what
R-e closed.

**What it does not close.** The milestone's objective is *"make the
reconstructed machine driveable, and fed"* — keyboard, mouse, joystick and
floppy drives. This plan covered the **keyboard** alone. The mouse and joystick
are R0471 and R0472, behind ADR-0034 Amendment A1 and ADR-0055 Amendment A1;
the floppies shipped at R0462 and R0463.

**One residual leaves this plan open at its edge: R-KB3**, registered in
`PLATFORM_INPUT_MILESTONE_STATE.md`. The reset combo produces its packet, the
bridge routes it, and `am_kbd_post_reset` raises the `/KBRST` line — and
nothing in `src/` reads it, while `am_kbd_model_reset` has no caller either.
D3.6 assigns the model *"the event and the line"* and nobody to consume them,
and R-e's scope was the poll site and the event boundary for keystrokes. Owner:
Francesco.
