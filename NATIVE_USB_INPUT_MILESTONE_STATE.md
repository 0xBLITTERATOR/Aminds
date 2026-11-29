# NATIVE USB INPUT MILESTONE — Persistent State

**Read this file first** when working on Native USB Input. It is the resumption point for this milestone. It is not normative: where this file and the Manifest, the Roadmap or an ADR disagree, **they win** (§11.1), and this file is the one to fix.

**OPENED 2026-11-22 at Gate 0.** It is the milestone that Roadmap v2.3 adds (§7, §8, §9B *Native USB Input*). Francesco approved v2.3 the same day, in the session's question dialog. His words, as received:
- to "Roadmap v2.3, milestone \"Native USB Input\" … La approvi?": *"a: approvo (Recommended)"*;
- to the bundled question on N1-N7 (the recommended choices N1 a, N2 a, N3 a, N4 a, N5 a, N6 a, N7 b): *"a: tutte raccomandate (Recommended)"*.

It opens **beside SIMD Paths**, with its own state file, by his Q1 a of the research (*"tutte raccomandate"*, 2026-11-21: "a new milestone ... beside SIMD Paths, with its own state file, as Disk Menu"), and N1 a names this file.
- **SIMD Paths stays open:** `SIMD_PATHS_MILESTONE_STATE.md` is still active (R0561 held; R0565, the games, FROZEN 2026-11-22). *(2026-11-23: this said R0565 was at the end of its Gate 3, true only until its freeze. Fixed, not worked around.)*
- **Release numbers** continue in one sequence across both milestones. P1 is **R0566** (R0565 is SIMD Paths').
- **Integration** into `main` is serialized under `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, rule 4. Francesco does the merges to `main` himself, or authorises the session's: **R0566's merge was the session's**, under his *"ok avvia automaticamente e non chiedermi conferma"* (2026-11-22) to the plan that named the freeze and the merge. *(2026-11-23: this said only that he does the merges himself. Fixed, not worked around.)*

**Where it stands (2026-11-26):** P3 is **R0568, FROZEN 2026-11-25** and merged to `main` (`releases/R0568_USB_Enumeration/docs/gate5_freeze.md`); the shipped image stays `kernel8-r0569-shipped.img`. **P4 is R0573** (`releases/R0573_USB_Keyboard/`, branch `r0573-gate0`), **RATIFIED 2026-11-26** (`docs/gate2/ratifica.md`: spec rev 5, ADR-0093 draft 5, ADR-0090 A3 draft 5, ADR-0086 A4 draft 4); its Gate 3 is cut from `main` after R0572's freeze-merge. **P5 is R0574**, RATIFIED 2026-11-26; its Gate 3 after R0573's freeze-merge. The file's earlier states, with every dated note, are in `docs/history/native_usb_state_until_2026-11-25.md`.


## How to resume

1. Read this file, then `SIMD_PATHS_MILESTONE_STATE.md`'s ledger head (the other active file), so that a sitting or an integration of the two milestones is not planned blind.
2. Find the current release in the ledger below and open its Release Document (`releases/RXXXX_*/`). Its Gate notes say what is next.
3. Before any board step: the sitting is Francesco's alone. Prepare its boots, log names and expected outcomes as a table (his rule, "dobbiamo ridurre al minimo e all'essenziale i run sulla board"), and stop there.

## What to read, and in what order

1. `Aminds_Strategic_Roadmap_v2.3.md` §9B *Native USB Input*, and `docs/roadmap_v2_3_covering_note.md`: the decisions (Q1-Q10, N1-N7) and why.
2. The research, `docs/research/usb_native/`:
   - `findings.md` (F, A, P, U items), `sources.md` (the S-names, pins and licences), `ev_spec_extracts.md` (E-numbers), `ev_repo_sweep.md` (X-numbers);
   - `domande.md` and `decisione.md` (Q1-Q10, his "tutte raccomandate"), `roadmap_v2_3_domande.md` (N1-N7).
3. `Aminds_Development_Manifest_v2.2.md`:
   - §4.3.1 (the sources' route; ADR-0073 S0 used it), §6.3 (HAL boundaries and repository structure are Francesco's), §6.5;
   - §4.4 (scanline determinism), §13.2 (the Pi 4's "official, freely available datasheet" premise, which the VL805 does not meet: recorded, not changed), §13.5, §17.3.
4. **The ADRs this milestone touches** (findings A8; ev_repo_sweep X2):
   - ADR-0034 (variant B; D1-D5; A1) and `docs/adr/packet_contract_rp2040_pi.md`: **Amendment A2, variant D**, drafted at P1;
   - ADR-0068 (D3 step 2, D4, A1.D1, A1.D3), ADR-0070 (the record is transport-blind), ADR-0086 (D1.1, D2.5, D8);
   - ADR-0073 (S0, S5) and ADR-0060 (S3, S4): the source ruling extends them;
   - ADR-0079 (D1.3, D2.3, D3) and ADR-0084 (D1.1, D2, D3.5, row 1): the worker on core 3 and the mailbox;
   - ADR-0085 A4 (the core-0 probe); ADR-0008 (no amendment needed, A8); ADR-0002 (the Pi 5's PCIe argument, F3.1).
5. The code the milestone starts from: `firmware/rp2040/` (the portable units, F3.3), `src/hal/am_input_bridge.c`, `src/hal/rpi4/kbd_input.c`, `src/hal/rpi4/mmu.c` (R0374, no ADR), `src/hal/rpi4/smp_entry.S`, `tools/check_rpi4_driver_syntax.sh`, `CMakeLists.txt`'s firmware-unit tests.
6. `docs/guides/GATE0_RESEARCH_PROTOCOL.md` and `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`; `docs/research/usb_native/` is Circle-consult-only territory (his "decisione b"): no line of Circle, Linux or U-Boot is copied, translated or paraphrased line by line.

## The objective, from the Roadmap

*"The board reads the keyboard, the mouse and the joystick through its own USB-A sockets, with no RP2040, and the guest receives the same events, in the same order and through the same boundary, as it does from the RP2040 today (A2, A6)."* (`Aminds_Strategic_Roadmap_v2.3.md` §9B *Native USB Input*, **Objective**.)

His decisions, each a premise (Roadmap v2.3 §9B):
- **Circle consult-only** ("decisione b", 2026-11-21);
- **Q1-Q10 as recommended** ("tutte raccomandate", 2026-11-21): ADR-0034 A2 variant D (Q2 a); the source grades (Q3); no Manifest amendment (Q4 a); the RP2040 chosen at build time (Q5 a); the same devices as today (Q6 a); core 3 to the USB stack (Q7 a); the Caps Lock LED by SET_REPORT (Q8 a); the shared modules in a common HAL folder, a small release of its own (Q9 a); six releases, Opus at Gates 2-3 of P1-P3 (Q10 a);
- **N1-N7 as recommended** ("a: tutte raccomandate (Recommended)", 2026-11-22): N1 a the name; **N2 a: P1's only code is the move, the virtual wire is born in P4**; N3 a the rollback until the closure of the first milestone opened after P6's freeze; **N4 a: the acceptance requires the joystick too**; N5 a the board Oracle on *Workbench 1.3* alone; **N6 a: Intel's adopter terms read at P1's Gate 0, back to him only if they bind**; N7 b §9B's governing line corrected.

## The acceptance, as the Roadmap states it

*"Read at S3 on the image P6 ships, with USB the input and the RP2040 not used:* in *Workbench 1.3*, the keyboard types, Caps Lock locks and its LED follows, the reset combo resets, F12 opens the disk menu and a swap is made from it; the mouse moves the pointer and clicks; a joystick moves and fires in a title that reads it (R-DM-JOY's trigger, *Pang* among R0565's games); unplugging a device releases its keys; the **board Oracle PASSES** on *Workbench 1.3*'s board-hash form with typed input, the `[BI]` record replayed on the host (A7; ADR-0070); **rule L holds** on *Spooky Town* with USB on and a keyboard and a mouse attached (A1, U9); **core 0's drain cost** is measured by the core-0 probe (ADR-0085 A4; A1); the RP2040 image still builds from the moved units, the rollback (Q5 a); until P6, the default images are byte-identical to the images before the milestone (U8)."*

## Standing constraints

- **No machine code, no device added** (Roadmap v2.3 §12). Drivers under `src/hal/rpi4/`, portable units under `src/hal/`; nothing enters `src/machine/`. The Frozen Reference and the Oracle are not touched.
- **Architecture before implementation.** ADR-0034 A2 and each companion text (Roadmap v2.3 §9B, the ADR-0034 A2 paragraph) is drafted at the release that first needs it, put to a blind Gate 2, and ratified by him before code (§6.3).
- **Default images byte-identical until P6** (U8; the ADR-0086 D8 precedent): every USB addition, the MMU changes included, behind a build option that is off by default.
- **One input source per image** (A5): UART0 (the RP2040) or the virtual wire (USB), chosen at build time.
- **The RP2040 is never reflashed in this milestone** [INF: the move changes no behaviour]; its firmware is shown unchanged by the host tests and the compiled objects, not by hash (R-DM-FWHASH).
- **Circle, Linux, U-Boot: read and cited at the pin, never copied**; the implementation is written from the primary specifications.
- **Bare-Metal Target Validation is Francesco's alone.** Three sittings planned (S1 probe, S2 enumeration, S3 the rest with the acceptance), four to six with contingency.
- **Core 3 to the USB worker, polled, paced, no interrupt** (Q7 a; A1): G-GIC stays trigger-only.

## The model policy (Q10 a)

Opus at Gates 2 and 3 of P1, P2 and P3; Sonnet for P4-P6 unless their own Gate 0 finds new architecture or state (`CONCURRENT_RELEASE_PROTOCOL.md` rules 10-14). Each release records the decision at its Gate 0. A model that cannot be arranged is a recorded deviation, never a stop.

## Release ledger

| | release | scope (Roadmap v2.3 §9B) | state |
|---|---|---|---|
| P1 | **R0566** | Sources, design and the move: the source ruling (an ADR in ADR-0073's shape), ADR-0034 A2 drafted at Gate 1 and ratified at Gate 2, the portable units moved to a common HAL folder with the RP2040 build pointed at them; host only, 0 sittings | **FROZEN 2026-11-23** (`releases/R0566_USB_Sources_And_Move/docs/gate5_freeze.md`; its progression in the history file) |
| P2 | **R0567** | The board probe (research option, off by default): MMU additions, PCIe bring-up, the VL805's identity and firmware, the notify, one command round trip; sitting S1 | **FROZEN 2026-11-24**, his "a: congela e unisci (Recommended)", merged to `main`: sitting S1b PASSED (`releases/R0567_USB_Board_Probe/docs/gate5_freeze.md`) |
| P3 | **R0568** | Enumeration on core 3: the worker, the internal hub and its TT, the devices behind it, plug and unplug; sitting S2 | **FROZEN 2026-11-25**, his "a: congela e unisci (Recommended)", merged to `main` after R0571 (ADR-0092 D13.3; `releases/R0568_USB_Enumeration/docs/gate5_freeze.md`): S2b PASS under spec revision 7 (RATIFIED 2026-11-25), the verify on the integrated tree 35,290 PASS, VERIFY_EXIT=0, the shipped image cmp-identical (`kernel8-r0569-shipped.img`). The two joystick identities (0079:181C, 0738:2217) go to P5. |
| P4 | **R0573**, RATIFIED, **Gate 3 DONE on the host 2026-11-28** (`releases/R0573_USB_Keyboard/docs/gate3_record.txt`; the code behind AMINDS_USB_KBD, OFF byte-identical, F = kernel8-r0572-shipped.img; the two S3a images and the run sheet ready; S3a first sitting 2026-11-29: FAIL by two defects of R0573's own (the wire drained before kbd_input_init: kbd_present false, I3/I6; the reader not following the guest's resets: boot 1 INVALID), his "a: correggo dentro R0573 (Recommended)": **Gate 3b** (spec section 21 N-8, `docs/gate3_record.txt` section 14: the fix under AM_CORES_USB_KBD only, T-PREINIT, the reader, new images and run sheet, default images unchanged); Gate 4 = the sitting S3a repeated, his) | The keyboard end to end: boot protocol, the portable units on core 3, **the virtual wire** (N2 a), F12, the Caps Lock LED, hot-plug. His answers (`docs/gate0/risposte.md`, `docs/gate1/risposte.md`): D1 *"a: solo tastiera (Recommended)"*, D2 *"a: rinvio a P6 (Recommended)"* (the USB+drives pair), D3 *"a: rinvio a P6 (Recommended)"* (the board Oracle with the USB keyboard), D4 *"a: dischetto con la Shell (Recommended)"* | `releases/R0573_USB_Keyboard/` |
| P5 | **R0574**, RATIFIED 2026-11-26 (spec rev 3, ADR-0090 A4, ADR-0093 A1; `docs/gate2/ratifica.md`) | Mouse and joystick in one release (his D2 a). His answers (`docs/gate0/risposte.md`, `docs/gate1/risposte.md`): D1 *"a: mai la richiesta (Recommended)"* (the Competition Pro 0079:181C never asked its report descriptor), D2 *"a: una release (Recommended)"*, E1 *"a: solo Competition Pro (Recommended)"* (other joysticks logged, not driven: R-USB-OTHERPAD). Gate 3 after R0573's freeze-merge | `releases/R0574_USB_Mouse_Joystick/` |
| P6 | not opened | The default switch and the acceptance; sitting S3 (frozen without a boot only by his decision at P6's freeze). **P6 delivers two images** (his "a", 2026-11-28, to the question "a. P6 resta com'è: l'immagine di serie passa all'USB, e un'immagine RP2040 viene sempre costruita e consegnata accanto, per chi usa il Pico; b. anche l'immagine di serie resta sull'RP2040, e l'USB diventa un'immagine alternativa"): the shipped image switches to USB, and an RP2040-input image is built and delivered beside it at every freeze from P6 on (one input source per image, A5, unchanged) | — |

Release numbers for P2-P6 are assigned when each opens, in the one sequence.

## Register

| row | what | owner | trigger |
|---|---|---|---|
| **R-USB-OTHERPAD** (new, 2026-11-26, R0574 E1 a) | joysticks other than the Competition Pro, read from their descriptor as the Pico does (his Q6 a "gli stessi di oggi"), are not driven by R0574: their descriptor bytes are logged (at most 256). His E1 a was given with the price "gli altri joystick arrivano in una release prima della fine della milestone" | session | his words of 2026-11-26, after R0574's ratification: *"Ok comunque vorrei che alla fine funzionino tutti i joystick usb standard"*. So the milestone closes only with every standard USB HID joystick driven: any whose report descriptor describes it as a joystick (the Pico's rule today: a hat or an X/Y pair and at least two buttons, `am_hid_descriptor.h:119-122`). Planned as its own release after R0574 and before P6, so that P6's acceptance reads it. It uses the descriptors R0574 logs, and the receiver 3151:4011's two unknown 3/0/0 interfaces are read first so they cannot take the joystick's place. Controllers that are not HID class (e.g. XInput pads) are outside "standard" unless he says otherwise; he is asked when that release opens |
| **R-USB-NATIVE** *(re-homed from SIMD Paths' register 2026-11-22, Roadmap v2.3 approved: "a: approvo (Recommended)")* | USB input on the Pi 4's own controller in place of the RP2040: the research (`docs/research/usb_native/`), his "decisione b" and "tutte raccomandate" (Q1-Q10), his trigger of 2026-11-22 ("appena la soluzione è consolidata avvia in parallelo la release per portare tutto sull'USB dell'RPi4"; "a: a fine Gate 3 (Recommended)"), met when R0565's Gate 3 was done. **CLOSED INTO THE MILESTONE 2026-11-22**: its content is this milestone's objective; the work is tracked by the ledger above, not by this row. | closed | closed (the milestone opened) |
| **R-USB-SRC** (new) | the four sources owed before P1's Gate 2 (Roadmap v2.3 §9B, "Owed before P1's Gate 2"; findings F7 A-ii, F1.7): USB 2.0 chapters 9 and 11 read; HUT 1.7's keyboard page re-checked; a public source for the PCI configuration header sought; Intel's xHCI adopter terms read (N6 a) | R0566 (closed) | R0566's Gate 2: the record must show all four dispositioned. **CLOSED at R0566's Gate 2 (2026-11-22)**, the reviewer accepting the dispositions (`releases/R0566_USB_Sources_And_Move/docs/gate2/blind_review_1.md`: "R-USB-SRC closes with that residual moved to P3"); recorded at R0566's freeze, 2026-11-23. The residual is P3's (below). **Discharged at R0566's Gate 0 (2026-11-22)**, `releases/R0566_USB_Sources_And_Move/docs/gate0/sources_r0566.md`; closes at its Gate 2 if the reviewer accepts the dispositions; **one residual moves to P3** (Gate 2 attempt 1, C-5): four USB 2.0 package files on chapter 9/11 subjects (the LPM ECN and errata, the IAD ECN, the TEST_MODE ECN; ADR-0088 S1), owed before P3's Gate 2 |
| **R-USB-REINIT** (new) | re-initialising the VL805 at runtime after a controller error needs the mailbox after core 2 owns it (U3, F3.7); out of scope (Roadmap v2.3 §9B), recorded, not scheduled | the milestone | a controller error seen on the board that only a re-initialisation clears |
| **R-USB-INTXHCI** (new) | the BCM2711's own xHCI on the USB-C socket: the fallback if the PCIe path fails (A9, U4); no better documented, and the socket is the board's power input | Francesco | P2's probe fails in a way no corrective release can retire |
| **R-USB-DATASHEET** (new) | Manifest §13.2 chose the Pi 4 partly for peripherals "documented in an official, freely available datasheet"; the VL805 behind PCIe is the first peripheral that premise does not cover (A8). Recorded, not changed (Q4 a) | Francesco | a Manifest revision, or his word |
| **R-MMU-LOWPERI** (new, ADR-0089 Register; entered at its ratification 2026-11-23) | 0xFC00_0000..0xFDFF_FFFF, main peripherals in Low Peripheral mode (BCM2711 §1.2.2), is mapped Normal cacheable in every image (`mmu.c`, `MMU_DEVICE_BASE` 0xFE000000); no driver uses it; R0567 maps one 2 MiB block of it Device in the probe image only | P6 (the default switch) or the first release that uses another peripheral below 0xFE000000 | that release's Gate 0 |
| **R-USBP-FWEVID** (new, ADR-0089 Register; entered at its ratification 2026-11-23) | the probe reads the controller's memory only with configuration-space evidence of its firmware (ADR-0089 D6.2, H9a, H9b); if w50 gives none, S1 ends at S7 without reading the controller; with pre=1 the read is made without a proven load | P2's corrective release, if any | S1 shows FAIL S7 "no firmware evidence", or pre=1 |
| **R-USBP-RCRESET** (new, ADR-0089 Amendment A1; entered at its ratification 2026-11-23) | A1.2's rule (no root-complex offset other than SW_INIT_1 accessed while the bridge reset may be set) rests on the lineage's order and on S1's association, not on a source that names which offsets answer with the bridge in reset (the BCM2711 datasheet is silent); I-H1 is not confirmed and S1b does not test it. P3's driver inherits the rule | P3 | P3's Gate 0, or a source found later that states the BCM2711's behaviour in reset |
| **R-USB-RP2040-OUT** | removing the RP2040 path after the rollback period (Q5 a, N3 a). **HELD by his words of 2026-11-28: "no lascerei sempre l'imput RP2040 sino a quando possibile"**: the RP2040 path, its firmware and its build stay; the removal is NOT proposed at any milestone's closure. With P6's two images (his "a", P6 row) the RP2040 image is a delivered image, not only a rollback | Francesco | his word alone (nothing reopens it automatically) |

**Rows read from SIMD Paths' register, not re-homed** (they stay where their triggers are; this list is a pointer, not a copy):
- **R-DM-JOY** (the joystick untested on R0564's RP2040 firmware): its trigger is R0565's sitting on the RP2040. By N4 a this milestone's acceptance requires the joystick on the Pi's USB; R0565's reading is the "today" against which "the same devices" is judged.
- **R-DM-FWHASH** (the RP2040 firmware build not reproducible against its last recorded hash): why P1 shows the firmware unchanged by host tests and compiled objects, not by hash (A3).
- **R-KBD-SOTA** (a 16-byte receive FIFO against the drain's gaps): a USB image removes that bound by construction (A2); the row's trigger is unchanged.
- **R-PRES-CORE3** (the presentation worker on core 3): **HELD**, annotated 2026-11-22 in SIMD Paths' register: core 3 is this milestone's (Q7 a); if its trigger fires, the presentation worker looks elsewhere.
- **G-GIC** and **R-SMP-ASYNC**: the worker is polled and nothing is unmasked; if P2's Gate 0 chooses to unmask SError for the probe (U11), R-SMP-ASYNC's trigger fires there.
- **R-DM-PROBE-L** (no rule-L criterion on a probe image): binds S3's three boots (rule L on the candidate image, never on the core-0 probe image).
