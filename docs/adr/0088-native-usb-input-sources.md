# ADR-0088 — Native USB Input's sources: the USB, HID and xHCI specifications, the PCIe implementations, the vendor documents

- **Status:** **IMPLEMENTED and FROZEN 2026-11-23 (R0566)**, by the plan Francesco approved with *"ok avvia automaticamente e non chiedermi conferma"* (2026-11-22), merged to `main` (`releases/R0566_USB_Sources_And_Move/docs/gate5_freeze.md`); no text changes at the freeze; the dated notes of Amends rows 1-2 placed in ADR-0060 S4 and ADR-0073 S5 (row 4, D3 a, was placed at Gate 3). *(2026-11-23: this status began "RATIFIED", true until the freeze. Fixed, not worked around.)* **RATIFIED by Francesco 2026-11-22, revision 2.** His words, as received, in the session's question dialog: *"a: ratifico (Recommended)"* (ADR-0034 A2, ADR-0088 and the move spec) and, to Question 2 below, *"a: D3 a, D4 a (Recommended)"*: **D3 a**, the one-line pointer of Amends row 4 is added to the Gate 0 protocol (`releases/R0566_USB_Sources_And_Move/docs/gate0/risposte.md`, *Ratification*). The text ratified is the one at commit `463b4ec4`; the ratification covers the items marked PROPOSED below, which were listed in the sheet he was shown. Gate 2 ran blind on Opus in two attempts: attempt 1 BLOCKED (`releases/R0566_USB_Sources_And_Move/docs/gate2/blind_review_1.md`), attempt 2 PASS WITH CONDITIONS C2-1..C2-4, applied in `9c664c09` (`docs/gate2/blind_review_2.md`). Placed here at R0566's Gate 3 from `releases/R0566_USB_Sources_And_Move/docs/adr_0088_draft.md`, unchanged below this line. *(2026-11-22, R0566 Gate 3: this line said "PROPOSED, revision 2 ... Not ratified", true only until his ratification. Fixed, not worked around.)* Before it: **PROPOSED, revision 2 (2026-11-22, after Gate 2 attempt 1). Not ratified.** Gate 2 attempt 1 (blind, Opus) returned BLOCKED (B-1..B-3, C-1..C-8, N-1..N-9; `releases/R0566_USB_Sources_And_Move/docs/gate2/blind_review_1.md`); revision 2 applies them (`docs/gate2/response_1.md`). It goes next to a narrow blind re-review on Opus (`gate-architecture-review`, R0566's Gate 0 model decision), together with ADR-0034 Amendment A2, and then to Francesco for ratification. No code rests on it before then.
  - **What is his already, and stands as written** (each a premise, not reopened here):
    - *"ok prepara la ricerca di Gate 0, decisione b"* (2026-11-21): Circle is consulted at a pinned commit, never linked, never a code donor (`docs/research/usb_native/findings.md:42-44`).
    - *"tutte raccomandate"* (2026-11-21) to the research's Q3 and Q4 (`docs/research/usb_native/decisione.md:13-14`), read against their recommended answers: **Q3 3a** xHCI 1.2c, USB 2.0, HID 1.11 and HID Usage Tables 1.7 primary for the host-platform USB questions; **Q3 3b** Linux v6.12 and rpi-6.12.y, U-Boot v2026.10, Circle Step51.1.1 hypothesis-grade, only for the BCM2711 PCIe registers, tag `0x00030058` and the VL805 quirks, read and cited at a pinned commit, never copied, every fact confirmed on the board, counted as one witness on the PCIe; **Q3 3c** the Raspberry Pi documentation and rpi-eeprom vendor secondary (ADR-0060 S4 extended); **Q3 3d** the PCI configuration header a hypothesis confirmed on the board; **Q4 a** no Manifest amendment, the sources enter by ADR-0073 S0.
    - *"a: approvo (Recommended)"* and *"a: tutte raccomandate (Recommended)"* (2026-11-22): Roadmap v2.3 approved, with **N6 a**: Intel's xHCI adopter terms read at P1's Gate 0, back to him only if they bind.
    - *"a: D1 a, D2 a (Recommended)"* (2026-11-22, R0566 Gate 0): **D2 a**, Intel 615212-003 admitted as vendor-secondary evidence for the positions of the standard PCI header fields only; Q3 3d stands (`releases/R0566_USB_Sources_And_Move/docs/gate0/risposte.md`).
  - **What is the session's proposal**, marked **PROPOSED** below, for him to confirm or change: the pins (S7, from R0566's Gate 0), the subject boundaries as worded (S1-S4, including the reading of "the VL805 quirks" in S2 and Intel's guards in S3), the practice for extracts (S7), the one pin still owed (S3, the mailbox wiki, whose admission comes from the approved Roadmap's §9B rather than from his 3c), the independence rule on the tag and the VL805 quirks (S2, Gate 2 N-7), and one optional pointer in the Gate 0 protocol (Amends row 4; Question 2).
- **Date:** 2026-11-22.
- **Release:** R0566 (P1 of *Native USB Input*, `NATIVE_USB_INPUT_MILESTONE_STATE.md`). **Serves** the milestone's P1-P6.
- **Satisfies:** Roadmap v2.3 §9B *Native USB Input*, P1's row ("The source ruling, an ADR in ADR-0073's shape (Q3, Q4 a)") and the paragraph *The sources and their grades (Q3, Q4 a)*; register row **R-USB-SRC** (the four sources owed before P1's Gate 2), whose dispositions are recorded here (S1, S4, S6).
- **Amends:** nothing. **Annotates:** ADR-0060 S4 (extended beyond EMMC2); ADR-0073 S5 (its "each needs asking" answered for three subjects). See the table near the end.
- **Form:** a new decision record in `docs/adr/`, as ADR-0060 (Platform Input's sources) and ADR-0073 (SMP Substrate's sources) were: grades stated, each source pinned, no Manifest text changed. *The repository's precedent, checked:* a ruling that opens sources for a new milestone is a new ADR (ADR-0060, ADR-0073); a later widening of an existing ruling is an addendum or amendment of it (ADR-0073 Addenda A1, A2; ADR-0027 A1.6 (2); ADR-0060 S6 for WinUAE/vAmiga). This ruling opens a new milestone's sources, so it is a new ADR, and the Roadmap names that shape.
- **Model in force:** Opus 5.5 (`claude-opus-5-5`); `.claude/settings.json` carries no model key, `~/.claude/settings.json` sets effort high for this model. The Gate Model Policy puts Gate 1 on Sonnet even in an escalated release (rule 13): **this Gate 1 ran on Opus, a recorded deviation** (rule 14; CLAUDE.md, "Model changes are never a reason to stop").
- **Manifest §6.3:** a source admission is his (Preface; §4.3.1). He ratifies it.

## Context

1. **The Manifest's ground truth for the host platform.** Manifest v2.2 §4.3.1 (`Aminds_Development_Manifest_v2.2.md:700-719`) names the primary host-platform references (the Arm Architecture Reference Manual and the BCM2711 ARM Peripherals) and adds: *"Additional information sources may be considered only when their reliability is evaluated."* (`:719`). ADR-0060 S0 and ADR-0073 S0 admitted sources by that sentence, with no Manifest text change; his Q4 a chooses the same route.
2. **What the BCM2711 datasheet does not cover.** It gives the PCIe address range and the interrupt rows, and nothing of the PCIe controller's registers (research F1.1, S-BCM). The VL805 has no public datasheet (S-VL805). The PCI-SIG specifications are distributed to members and were not obtained (S-PCISIG; R0566 `docs/gate0/ev_pci_header.md`). The three implementation sources agree on one bring-up sequence and are one lineage: Circle's bridge is "ported from the Linux driver" (S-CIRCLE; F2.4).
3. **A fact recorded, not changed** (Q4 a): Manifest §13.2 chose the Pi 4 partly for peripherals *"documented in an official, freely available datasheet"* (`Aminds_Development_Manifest_v2.2.md:1501`). The VL805 behind PCIe is the first peripheral that premise does not cover. Register row R-USB-DATASHEET holds it, his.
4. **The existing admissions this ruling builds on.**
   - ADR-0060 S4 (`docs/adr/0060-platform-input-sources-and-third-party-code.md:313-329`): vendor-published description artifacts admitted as hypothesis-grade evidence, "for the controller's address, supplies and access quirks only" (EMMC2), pinned, quoted, never copied.
   - ADR-0073 S5 (`docs/adr/0073-smp-substrate-sources.md:164-171`): the Linux kernel's GIC driver and device trees, and every source not named, "**each needs asking**".
   - ADR-0073 Addendum A1: the Raspberry Pi `config.txt` documentation, hypothesis-grade, for the firmware's settings only.
   - The Gate 0 protocol's emulator-source admission (`docs/guides/GATE0_RESEARCH_PROTOCOL.md:200-220`): hypothesis grade only; never a code donor; cited at a pinned commit; reliability evaluated in writing; independence not presumed.
5. **The four sources owed before P1's Gate 2** (Roadmap v2.3 §9B; R-USB-SRC) were located, pinned and read at R0566's Gate 0 (`releases/R0566_USB_Sources_And_Move/docs/gate0/sources_r0566.md`): USB 2.0 chapters 9 and 11 read, both errata of the package read (`ev_usb2_ch9_ch11.md`); HUT 1.7's keyboard page re-checked against `am_keymap.c`, 90 usages, no discrepancy (`ev_hut_keyboard_recheck.md`); the PCI header's public witnesses (`ev_pci_header.md`); Intel's xHCI adopter terms read in full (`ev_intel_xhci_adopters.md`).

## Decisions

### S0 — The route

Every source below enters under Manifest §4.3.1's "additional information sources" sentence, each with its reliability evaluated here, as ADR-0060 S0 and ADR-0073 S0 did. **No Manifest text changes** (Q4 a, his). No source below has any authority over Amiga or MC68000 behaviour: they are host-platform sources (§4.3.1's boundary). The Frozen Reference, the machine and the Oracle are outside every subject named here.

### S1 — Primary, for the host-platform USB questions (Q3 3a, his)

| source | pin (sha256 of the local copy) | primary for |
|---|---|---|
| **xHCI** — Intel 868295, *eXtensible Host Controller Interface for USB, Revision 1.2c*, October 2025 | `0b06318005c3e0c8b896f2a002c2a3c78426b5fdacac4ad1cc02ffec15835190` | the xHC programming model: capability, operational and runtime registers, rings, contexts, commands and events, polling without interrupts, the PCI Type 0 header an xHC implements (§5.2) |
| **USB 2.0** — usb.org package `usb_20_20250603.zip`, document *Universal Serial Bus Specification, Revision 2.0* (April 27, 2000) and the package's two errata | package `5fe9c53c04033818af396e8852b3acbca5c3a76ba92fab549fd81cd0ea7b3692`; `usb_20.pdf` `d39698a33486c399124af92bd02e4f978fd9a836b5cf4e52e6e4633eb1d89f61`; errata `1b94cd1c…`, `0d5d8aa0…` (full hashes in `sources_r0566.md` and `ev_usb2_ch9_ch11.md`) | the device framework (chapter 9: requests, descriptors, states) and the hub (chapter 11: the hub class, the transaction translator), and the timings chapter 9 refers to (§7.1.7.5). **Owed before P3's Gate 2** (revision 2, Gate 2 C-5): four further files of the same package touch chapter 9 or 11's subjects and are not yet read: `USB2_LinkPowerMangement_ECN[final].pdf` (`9774dc93323695b44c7781d2bc18bdd4dddefb936c185eea9fa792d92a3bd75d`), `USB2-LPM-Errata-final.pdf` (`824c06e7cc05cc189a8e0039d3c8dc39f82caf32f603c63363cb24a6efe205f7`), `InterfaceAssociationDescriptor_ecn.pdf` (`494239252b46aed214ef4a22828c0a623b0ec0dac812ef249dc49a1d995c08a7`), `ECN for Core Spec TEST_MODE selector values.pdf` (`12fe237ad69f8d217892f4b48a7f64d022f2f73e71fce8996e8638b5058cc68b`); P1 builds nothing from chapter 9 or 11 |
| **HID 1.11** — *Device Class Definition for HID, Firmware Specification, Version 1.11* | `206272dacaf01ff34beda038b8ed59abbb02f028394896345c393bc026795d36` | the HID class: the boot protocol (Appendix B), the boot keyboard (Appendix F), the class requests (SET_PROTOCOL, SET_IDLE, SET_REPORT) |
| **HUT 1.7** — *HID Usage Tables, Version 1.7* (2026-01-27) | `65e85bd8cb146a7ee5c905bf5ab0a12a6d6925d1c866bad609a772fbdfeb8df5` | usage codes: the keyboard page `0x07`, the generic desktop page for pads |

> **[Annotated by ADR-0090 (R0568) and its Amendment A1, RATIFIED by Francesco 2026-11-23 and 2026-11-24 ("a: ratifico (Recommended)", both); placed 2026-11-24.]** (ADR-0090 Amends row 12) The USB 2.0 row's residual (the four USB 2.0 package files on chapter 9/11 subjects, owed before P3's Gate 2) is discharged at R0568's Gate 0 (`releases/R0568_USB_Enumeration/docs/gate0/sources_r0568.md` §2) and accepted by R0568's Gate 2 (attempt 1, N-13: "AT-11 Accepted", `docs/gate2/blind_review_1.md`); the dispositions: one parser rule (IAD), nothing else. Row 12a (ADR-0090 A1): Addendum A2 below adds one S2 subject, for A1.3.5. The table above is not changed.

**Reading limits — PROPOSED wording of his 3a:**
- Each is primary **for its own subject only**, the subjects in the table. A question outside them (the BCM2711's PCIe controller, the VL805's own registers, the mailbox) is not answered by them.
- **The VL805 is an xHCI 1.0 controller** [HYP: its `HCIVERSION` reads `0x100` in the implementations; confirmed on the board at P2]. xHCI 1.2c is read accordingly: a 1.1 or 1.2 feature is used only behind the capability bit that announces it (research F1.6). Revision 1.0 itself was not located.
- The BCM2711 ARM Peripherals, release 4, is primary already (§4.3.1) and keeps its own subject; where it and an S2 source disagree, the datasheet wins; where it is silent, S2 applies on S2's terms.

### S2 — Hypothesis-grade: the implementations (Q3 3b, his; "decisione b", his)

| source | pin |
|---|---|
| Linux mainline v6.12 | commit `adc218676eef25575469234709c2d87185ca223a` |
| Raspberry Pi downstream Linux, branch `rpi-6.12.y` | commit `dcc3a57b713fe33c33a9eba7e0704bc87aed6698` |
| U-Boot v2026.10 | commit `5508406582f6f7120dce0c4b3059819a41788db2` |
| Circle, tag Step51.1.1 | commit `7a81e1b480fe7d19fc1fc695b89bff0a0848f44b` |

- **Subjects, only these three** (his 3b; *a fourth by Addendum A2, R0568, RATIFIED 2026-11-24: the Slot Context Speed a driver writes for an LS/FS device behind a HS hub*): the BCM2711 PCIe root complex's registers and bring-up order (reset, link-up, the outbound and inbound windows); the mailbox tag `0x00030058` (the VL805 notify) and its payload; the VL805's quirks. **PROPOSED reading:** "the VL805's quirks" covers what the implementations do differently for the VL805 than for a generic xHC (the firmware load and its notify, the quirk flags the drivers set for its PCI IDs), and nothing of the generic xHCI programming model, which is S1's.
- **On PCIe the four count as ONE witness** (his 3b; F2.4): Circle's bridge is ported from Linux, U-Boot's follows the same sequence, and the downstream tree is Linux. Agreement among them is not corroboration.
- **PROPOSED (the session's, Gate 2 N-7): on the tag `0x00030058` and the VL805 quirks, independence is not presumed either** (the emulator-source admission's rule, `GATE0_RESEARCH_PROTOCOL.md:214-216`): before two of them are counted as two witnesses on either subject, the record shows in writing that neither took the fact from the other.
- **Terms**, the emulator-source admission's, restated for these four (`GATE0_RESEARCH_PROTOCOL.md:200-220`):
  - read and cited at the pin (a commit, not a branch or a tag object), file and line;
  - **never copied, translated or paraphrased line by line, never linked, never a code donor**; Circle is consult-only by "decisione b" and is never linked; the implementation is written from the primary specifications, and an S2 source is cited for a fact, never for a code shape (F2.2);
  - **every fact is confirmed on the board before anything is built on it** (his 3b; §4.3.1's rule that an assumption not supported by primary documentation or hardware is marked as a hypothesis). Once observed on the board, the fact is a validated observation for this card and firmware, as ADR-0073 S3's park-and-release protocol became at R0535;
  - their licences (GPL-2.0, GPL-2.0+, GPL-3.0-or-later) are recorded in `docs/research/usb_native/sources.md`; nothing of them enters the tree but short attributed quotations in release records (S7).
- **This answers ADR-0073 S5's "each needs asking"** for these four sources and these three subjects only. ADR-0060 S4's admission of the Raspberry Pi Linux tree for EMMC2 (`rpi-6.6.y` `bba53a11`) is unchanged and keeps its own pin.

### S3 — Vendor secondary (Q3 3c, his; D2 a, his)

ADR-0060 S4's class (vendor-published description artifacts), **extended beyond EMMC2** to these documents and subjects:

| source | pin | for |
|---|---|---|
| `raspberrypi/documentation` | commit `97485d9742bcd15765f208d8c01735d74d542650` (CC BY-SA 4.0) | board facts: the USB 2.0 hub inside the VL805, the VL805 firmware's EEPROM rule by board revision, PCIe on the Pi 4 |
| `raspberrypi/rpi-eeprom` | commit `439fc2e934737cb6b718b837ec0870ac85bf7409` (BSD-3-Clause) | board facts: the dedicated VL805 EEPROM rule, the VL805 firmware versions in the release notes |
| the Raspberry Pi firmware wiki, *Mailbox property interface* — **admitted by the approved Roadmap, not by Q3 3c**: Roadmap v2.3 §9B lists it among the vendor-secondary sources (`Aminds_Strategic_Roadmap_v2.3.md:411`), approved by his "a: approvo (Recommended)"; his 3c named the documentation and rpi-eeprom only | **pin owed — PROPOSED:** the wiki's git revision, recorded at the first release that cites it for a fact built on (P2's Gate 0); until then cited by its last-edit date, 2023-12-07 | the mailbox tags it lists, and its silence on `NOTIFY_XHCI_RESET` |
| **Intel 615212-003**, *10th Generation Intel Core Processor Datasheet, Volume 2 of 2*, May 2020 | sha256 `0b4936ca7eeed4fbcdfd741cdf4c0a138b70d07041cba73c8c1aab8af633c345`, from `https://cdrdv2-public.intel.com/615212/615212-003.pdf` (D2 a) | **only the offsets and bit positions of standard PCI configuration-header fields**: the Type 1 (bridge) header's fields (bus numbers, memory base and limit, capabilities pointer, bridge control), the Command register's enable bits (memory space, bus master), a memory BAR's type and prefetch bits (`ev_pci_header.md` W2) |

> **[Annotated by ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (D1 a) (Recommended)"); placed 2026-11-23.]** (ADR-0089 Amends row 4) The mailbox wiki's pin, owed above, is recorded by R0567's Gate 0 (its record, section 4.2): the mailbox wiki at `73641bb3` (blob `5b80b6a8`), sha256 `1197d7f5...60dd8b`, equal to R0440's copy. The pin owed is DISCHARGED; the row's subject is unchanged.

**Terms**, ADR-0060 S4's (`:320-329`), for every row:
- pinned (above); quoted, never copied; every file or section used is searched with a disposition;
- **secondary**: each states how its vendor builds or describes its own product, not a specification. A board fact it states is a hypothesis until the board confirms it, before anything is built on it;
- **Intel 615212-003, its guards** (`ev_pci_header.md`, *Failure modes*): it describes Intel's own devices' implementation of the standard header; only a field that xHCI 1.2c §5.2 or the S2 lineage also names is taken from it; the Type 0 layout is taken from xHCI 1.2c (S1), the Type 1 layout from it; it has no authority on any Intel-specific field or on any behaviour of the BCM2711 or the VL805. Its own terms ("No license ... is granted by this document"; not for infringement or legal analysis of Intel products, PDF p.2) do not touch this use.

### S4 — The PCI configuration header: a hypothesis confirmed on the board (Q3 3d, his; D2 a)

The layout of the PCI configuration header (Type 0 for the VL805, Type 1 for the BCM2711's root port) **stays a hypothesis, confirmed on the board before it is built on** (P2 reads the root port's header and the VL805's IDs among its first readings). Its witnesses, each cited only for the fields it covers, none voting on another's (protocol B-ii, B-iii):

| witness | grade | covers |
|---|---|---|
| xHCI 1.2c §5.2 (S1) | primary | the Type 0 header an xHC implements: offsets of the IDs, Command, Status, Class Code (`0C0330h`), BAR0/BAR1, Subsystem IDs, Capabilities Pointer, SBRN, FLADJ |
| Intel 615212-003 (S3) | vendor secondary | the Type 1 header's standard fields, the Command bits, the BAR type bits |
| the S2 lineage (Linux, U-Boot, Circle) | hypothesis-grade, **one** witness | the fields the bring-up uses |

**What remains unobtained** (stated, not assumed absent from the world): the PCI-SIG texts themselves, and with them the PCIe CEM "100 ms after PERST#" rule, which reaches the record only through Linux's citation of it (F1.2 [HYP]). **Not found publicly in R0566's search.** A public copy found later is a further source and needs asking.

### S5 — Not admitted

- **TinyUSB** as a source for the Pi stack (S-TUSB). *(It stays third-party code inside the RP2040 firmware's own SDK build, as today; this ruling changes nothing there.)*
- Forums and mailing lists beyond a pointer to a commit (S-UBML, S-FBSD).
- The unofficial VL805 datasheet copy (S-VL805) and **any third-party copy of a vendor document**: only a copy from its publisher's own server is taken (`ev_pci_header.md`, *Search*).
- Every other source not named in S1-S4 *(or in Addenda A1 and A2 below, R0568)*: it needs asking, as ADR-0073 S5 says. In particular no source above has authority over the Amiga (S0).

### S6 — Terms read and recorded (N6 a, his)

- **Intel's xHCI adopters agreement** (`USB XHCI Adopter Agmt (12.08.08)`, sha256 `dcde8199055aeedba0866734b0870ffe6c216ffc595fbbf1f228364e0c3d39ec`): read cover to cover at R0566's Gate 0 (`ev_intel_xhci_adopters.md`). An opt-in, reciprocal, royalty-free patent licence among signatories, with a licence to reproduce the specification. **It binds no party that has not signed it**, and reading the specification or writing a driver is not conditioned on it. By N6 a it is therefore **not** a question for him. **Its one residual, recorded:** without signing, Aminds receives no patent licence under it, the position of anyone who implements a published standard without signing.
- **The USB 2.0 adopters agreement** in the usb.org package (sha256 `ee6f829e…`, `sources_r0566.md` §1): the same shape; read; binds no non-signatory.
- The specifications' own notices govern their copies: "All rights reserved", "no license ... to any intellectual property rights" (`sources_r0566.md`). S7's practice follows from them.
- **R-USB-SRC's item 4 is discharged by this section.**

### S7 — Pins and extracts — PROPOSED

- **Pins are those of R0566's Gate 0** (`sources_r0566.md`; `docs/research/usb_native/sources.md`), as in S1-S3. A source is cited at its pin.
- **Local copies stay outside the repository** (`/home/francesco/aminds-build/ref-notes-usb/`, the clones under `/home/francesco/aminds-build/`), each identified by its sha256 or commit. **Only short attributed extracts are committed**, in a release's records, each with its section and page (R0460's practice; ADR-0073 S4).
- **No code is taken from any S2 or S3 source**; the S2 sources are never compiled, linked or vendored (S2, "decisione b").
- Every Gate 0 record that cites these sources is checked against the Gate 0 protocol's two families at Gate 2 (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`).

## What does not change

- **The Manifest** (Q4 a). §4.3.1's list of primary references is not extended; §13.2's premise is recorded (R-USB-DATASHEET), not edited.
- **ADR-0060's** S1-S3 and S5-S6, and S4's EMMC2 admission at its own pin; **ADR-0073's** S1-S4 and its addenda; ADR-0027 A1.6 (2) (WinUAE and vAmiga, chipset behaviour). None is widened beyond what S1-S4 say.
- The third-party code policy: FatFs alone is admitted as code in the image (ADR-0060 S2-S3). This ruling admits no code.
- Every subject outside S1-S4. In particular nothing here grades a source for the Amiga, the 68000, the Frozen Reference or the Oracle.

## Consequences

- R0566's Gate 2 can check the four owed sources' dispositions against a ruling (R-USB-SRC's trigger). P2-P6 cite S1-S4 at their pins and need no new ruling for these subjects.
- Every PCIe and VL805 fact the milestone builds on is read on the board first (S2, S4): P2's probe exists for that (Roadmap v2.3 §9B, P2's row).
- Easier: one place that says what may be read for what. Harder: an S2 fact cannot be built on before a sitting confirms it, which is the cost the Roadmap already counts (three planned sittings).

## Amends / Annotates (dated notes applied at ratification)

Each row was checked against the text it cites (tree at `50b54669`). *(2026-11-23: rows 1 and 2 were applied at R0566's freeze, after Gate 3 left them (its record, D-5), each marked "placed 2026-11-23"; row 4 at Gate 3, `4e700201`.)* Applied inline at ratification in the project's form, `> **[Annotated by ADR-0088 (R0566), RATIFIED by Francesco <date> ("<his words>").]** ...`.

| # | text | kind | change |
|---|---|---|---|
| 1 | ADR-0060 S4 (`0060:313-329`): vendor artifacts admitted "for the controller's address, supplies and access quirks only" (EMMC2) | annotation | the class is extended by ADR-0088 S3 to the Raspberry Pi documentation, rpi-eeprom, the mailbox wiki and Intel 615212-003, each for its subject; the EMMC2 admission and its pin unchanged |
| 2 | ADR-0073 S5 (`0073:164-171`): "each needs asking" | annotation | answered by ADR-0088 S2 for Linux v6.12, rpi-6.12.y, U-Boot v2026.10 and Circle Step51.1.1, for three subjects only (the BCM2711 PCIe registers and bring-up, tag `0x00030058`, the VL805 quirks) |
| 3 | Manifest v2.2 §4.3.1, §13.2 | not edited | Q4 a; §13.2's premise recorded as R-USB-DATASHEET |
| 4 | `docs/guides/GATE0_RESEARCH_PROTOCOL.md`, after the emulator-source admission and its disk-format extension (`:200-235`) | **optional pointer — PROPOSED, Question 2** | **a pointer only**, one sentence: *"Native USB Input's sources (the USB, HID and xHCI specifications, the PCIe implementations, the vendor documents) are graded by ADR-0088 (Francesco's rulings of 2026-11-21 and 2026-11-22)."* It restates no grade and no term, and no rule of the protocol changes; the grades live in this ADR only. ADR-0073 added no such pointer; ADR-0027 A1.6 (2) and ADR-0060 S6 wrote paragraphs |
| 5 | Roadmap v2.3 §9B *The sources and their grades* | not edited | satisfied by this ruling |

## Register

| item | class | owner | trigger |
|---|---|---|---|
| R-USB-SRC (the four owed sources) | discharged at R0566's Gate 0; recorded here (S1, S4, S6) | R0566 | **closes at R0566's Gate 2** if the reviewer accepts the dispositions, **with one residual moved to P3**: the four USB 2.0 package files of S1's row, owed before P3's Gate 2 |
| the four USB 2.0 package files on chapter 9/11 subjects (S1; Gate 2 C-5) | owed | P3 | P3's Gate 2 |
| The mailbox wiki's pin (S3) | pin owed | the first release that cites it for a fact built on (P2) | that release's Gate 0 |
| `HCIVERSION` = `0x100` on the board's VL805 (S1) | hypothesis → observation | Francesco's sitting S1 | P2 |
| The PCI header layout on the board (S4) | hypothesis → observation | Francesco's sitting S1 | P2's first readings |
| R-USB-DATASHEET (Manifest §13.2's premise) | recorded, not changed | Francesco | a Manifest revision, or his word |
| A public PCI-SIG text found later (S4) | needs asking | Francesco | its discovery |

> **[Annotated by ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"); placed 2026-11-24.]** (ADR-0090 Amends row 12) The row "the four USB 2.0 package files on chapter 9/11 subjects" is discharged at R0568's Gate 0 and accepted by its Gate 2 (attempt 1, N-13); CLOSED. The table above is not changed.

> **[Annotated by ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (D1 a) (Recommended)"); placed 2026-11-23.]** (ADR-0089 Amends row 4) "The mailbox wiki's pin (S3)": DISCHARGED at R0567's Gate 0 (`73641bb3`, blob `5b80b6a8`, sha256 `1197d7f5...60dd8b`, equal to R0440's copy). "`HCIVERSION` = `0x100` on the board's VL805" and "The PCI header layout on the board": owned by R0567's sitting S1, read on its lines L11 (HCIVERSION) and L7, L8 (the root port's Type 1 and the device's Type 0 halves), and closed by S1's reading whatever the values.

## Addendum A1 — USB 3.2 Revision 1.1, section 8.9 only (2026-11-23)

**RATIFIED by Francesco 2026-11-23 with ADR-0090** ("a: ratifico (Recommended)", texts at `48c9159a`). **Decided by Francesco 2026-11-23**, R0568's D1, his word as received: *"A"* (`releases/R0568_USB_Enumeration/docs/gate0/risposte.md`; the option it names, `docs/gate0/domande.md` D1 (a)): **USB 3.2 Specification, Revision 1.1 (June 2022, usb.org), `USB 3.2 Revision 1.1.pdf` sha256 `26e025a56ce0352f4f91fcaaca67b622d8e9e030ca429804bf7da98f52e674fd` (from `usb_32_202206_1.zip`, sha256 `a0bd7833e466f8be4e7b2466efa8d051fc6934e4651d588efb72d98144755ddd`; `releases/R0568_USB_Enumeration/docs/gate0/sources_r0568.md` §3), is admitted as PRIMARY for section 8.9 (8.9-8.9.3, the Route String Field's format) only, for the xHCI Slot Context's Route String, and for nothing else; every other section stays "needs asking" (S5), and S7's terms apply (local copy outside the repository, short attributed extracts only).**

## Addendum A2 — one more S2 subject: the Slot Context Speed a driver writes for a low- or full-speed device behind a high-speed hub (2026-11-24)

**Decided by Francesco 2026-11-24**, his answer as received to B-2 of ADR-0090 A1's blind Gate 2 attempt 1: *"a: aggiunta
all'ADR-0088 (Recommended)"* (`releases/R0568_USB_Enumeration/docs/gate3/risposte_a1_impact.md`, the question and its two
options recorded there; the finding, `docs/gate3/a1_blind_review_1.md` B-2). **RATIFIED by Francesco 2026-11-24 with ADR-0090 Amendment A1** ("a: ratifico (Recommended)"; draft 2 at `1aeed184`;
`releases/R0568_USB_Enumeration/docs/gate3/risposte_a1_impact.md`, "The ratification"). Placed here at R0568's Gate 3 from
`releases/R0568_USB_Enumeration/docs/adr_0088_a2_draft.txt`, unchanged below this line.

**The ruling.** The four implementations of S2 - Linux mainline v6.12 (`adc218676eef25575469234709c2d87185ca223a`), the
Raspberry Pi downstream tree `rpi-6.12.y` (`dcc3a57b713fe33c33a9eba7e0704bc87aed6698`), U-Boot v2026.10
(`5508406582f6f7120dce0c4b3059819a41788db2`) and Circle Step51.1.1 (`7a81e1b480fe7d19fc1fc695b89bff0a0848f44b`), at
EXACTLY S2's pins - are admitted, HYPOTHESIS-GRADE, for ONE more subject beside S2's three:

- **the value a driver writes into an xHCI Slot Context's Speed field (dword 0, bits 23:20) for a low-speed or
  full-speed device attached behind a high-speed hub, and whether the driver consults the Supported Protocol
  capability's PSI dwords to choose it.**

Nothing else of the generic xHCI programming model enters S2 by this addendum: that stays S1's (xHCI 1.2c), and every other
subject stays "needs asking" (S5).

**Why the subject is needed.** xHCI 1.2c does not state that value when the USB 2 capability's PSIC is non-zero: p.481
forbids implied Speed ID mappings then; the p.482-483 note gives an integrated hub's single PSI dword (PSIV 3) and no ID
for the LS/FS devices behind it; Table 6-4 (p.408) refers the Speed field to the PORTSC Port Speed values, which are PSIVs
(Table 5-27, p.376) (`docs/gate3/x3_psic_investigation.md`, items 2-6). R0567's sitting S1b read PSIC = 1 on the VL805's USB 2
capability. ADR-0090 Amendment A1 (A1.3.5) therefore declares a convention, FS 1 and LS 2, and states its grounds; this
addendum admits the one ground that is not S1.

**The primary text cited beside it (S1, no admission needed).** xHCI 1.2c's own Appendix I.4.8 (p.597), the record of the
changes in revision 1.2 ("removed text is marked with strikethrough", p.596), shows the pre-1.2 Slot Context MTT text "Low-
/Full-speed device (Speed = '1' or '2', and Hub = '0')" as removed. Grades: that the text EXISTED, [PRIMARY] (xHCI 1.2c is
S1, and the words are in it); that it is MARKED REMOVED, [INF], because the strikethrough is read from the PDF's geometry
(pdfminer rectangles through the lines at y 533, 523 and 512), not from a rendered page (`x3_psic_investigation.md` item
10); that the xHCI 1.0 text the VL805 reports (HCIVERSION 0x0100) carried the same values, [INF]. The removal is not read as forbidding the values; it is read only as the specification
having given them once and giving nothing now.

**Terms: S2's, unchanged, for this subject too.**
- read and cited at the pin, file and line; where a held extract's commit cannot be verified, cited by its git blob hash
  as well (the rpi tree: `drivers/usb/host/xhci-mem.c` blob `3613d9b6`, `xhci-pci.c` blob `0757c969`; the review's
  `git hash-object`, `a1_blind_review_1.md` N-3); the Linux v6.12 files fetched at the pin are identified by the sha256s
  `x3_psic_investigation.md` lists;
- **never copied, translated or paraphrased line by line, never linked, never a code donor**; Circle is consult-only by
  "decisione b"; an S2 source is cited for a fact, never for a code shape;
- **counted as ONE witness**: Circle's and U-Boot's xHCI drivers follow the same model as Linux, and the rpi tree is Linux;
  their agreement on 1/2 is not corroboration (S2's PCIe rule, applied here; the emulator-source admission's independence
  rule, `GATE0_RESEARCH_PROTOCOL.md:214-216`, not met in writing);
- S2's term, VERBATIM (ADR-0088:65): "**every fact is confirmed on the board before anything is built on it** (his 3b;
  §4.3.1's rule that an assumption not supported by primary documentation or hardware is marked as a hypothesis). Once
  observed on the board, the fact is a validated observation for this card and firmware, as ADR-0073 S3's park-and-release
  protocol became at R0535". THE READING APPLIED HERE IS THE TERM'S ESTABLISHED APPLICATION, not a change of it: the image
  whose sitting READS a fact may carry the code that rests on it, the fact [HYP] until read; nothing beyond that image is
  built on it. Precedents, both ratified: ADR-0089's probe image carried the PCIe bring-up resting on S2 facts (its H1,
  "Linux bcm2711.dtsi:552-557", and H3, "Linux :152, :155", docs/adr/0089-native-usb-board-probe.md:521, :523), read at
  S1; ADR-0090's S2 image carries the VLI_HUB_TT_QUIRK at [HYP] (its H27, "[HYP] rpi-6.12.y xhci-pci.c:30, :471-472,
  xhci-ring.c:3696-3736", adr_0090_draft.md:920), read at S2. So here: the S2 image carries the convention, ADR-0090
  A1's H31 is the reading, and nothing beyond S2 (P4 included) is built on it before that reading; until it is read the
  convention is [CONV] and its witness [HYP]. The board check is stated in
  ADR-0090 A1.6, with the limit the review found: an Address Device failure of every LS/FS device behind the hub is "H20/H31
  NOT SEPARABLE", not a refutation of this subject's fact alone;
- the licences stay as recorded in `docs/research/usb_native/sources.md`; nothing of them enters the tree but short
  attributed quotations in release records (S7).

**What the lineage says on the subject, as read for R0568** (`x3_psic_investigation.md`, "What the lineage does"; the facts
ADR-0090 A1 Context 5 cites): Linux v6.12 writes 3/1/2 for HS/FS/LS from the USB core's device speed
(`drivers/usb/host/xhci-mem.c:1096-1106`; `xhci-port.h:43-45`, `:58-60`), the speed behind a hub from the hub's port status
(`drivers/usb/core/hub.c:2994-2999`), and reads the PSI dwords from 10h but uses them only for USB 3 (`xhci-mem.c:2043-2074`;
`xhci-hub.c:72-211`); the rpi tree the same (`xhci-mem.c:1085-1104`, `:2074-2105`); U-Boot the same fixed values
(`drivers/usb/host/xhci-mem.c:795-806`; `include/usb/xhci.h:286-298`), no PSI read found; Circle FULL 1, LOW 2, HIGH 3 outside
every RASPPI branch (`include/circle/usb/xhciconfig.h:95-104`; `lib/usb/xhciusbdevice.cpp:228`). Circle's comment describing
the VL805's own capability content (`xhciconfig.h:78`) is NOT under this subject (it is a fact about the controller, not
about the value a driver writes) and is not used.

**Alternatives (Manifest §7.5).**
- (b) ground the convention on the specification alone (Appendix I.4.8 and Table 7-13), the lineage removed from ADR-0090
  A1: refused by his B-2 a. Its cost, stated: Table 7-13's values cannot be cited while PSIC != 0 (p.481), so the
  convention would rest on removed text only.
- A wider subject ("the generic xHCI programming model as the lineage implements it"): not proposed; S2's exclusion of it
  (S2, the PROPOSED reading of its third subject) stands, and one value needs one subject.
- No admission, the convention resting on nothing but the session's declaration: against Manifest §6.4 and §7.2 (a chosen
  value with its reason); not proposed.

**What does not change.** S1 (xHCI 1.2c stays primary for every generic xHCI fact); S2's pins, its three subjects, its
terms and its one-witness rule; S3-S7; Addendum A1 (USB 3.2 §8.9); the Manifest; ADR-0073 S5 for every other subject.

**Register.** No new row of ADR-0088's. ADR-0090 A1 opens R-USB-LSFS-SPEED (the convention, read at S2) and R-USB-XHCI-ERRATA
(no xHCI errata document held or searched for), and those rows carry this subject's open questions.

## Questions for Francesco

1. **Ratify ADR-0088 as written**, S0-S7: the grades are his already (3a-3d, D2 a); what is new is the wording of each subject's boundary, the pins and the practice. **Recommended: yes.**
2. **The pointer in the Gate 0 protocol** (Amends row 4, one sentence; D3 of `releases/R0566_USB_Sources_And_Move/docs/gate1/ratifica.md`): (a) add it, so that the protocol every Gate 0 is checked against points to the native-USB grades beside WinUAE/vAmiga; (b) do not add it (ADR-0073's precedent; the ADR is enough). **Recommended: (a)**, because the grades bind five more releases' Gate 0 records and the protocol is where Gate 2 checks them.

## Revision log

- **Revision 2 (2026-11-22, after Gate 2 attempt 1, BLOCKED):** B-3 (S1's clause on revision 1.0 and S7's clause on later revisions dropped: neither was his, and S7's cited precedent says the opposite, ADR-0073 A2 being his decision); C-4 (the mailbox wiki's admission traced to the Roadmap, `:411`, and named as such); C-5 (the four package files owed before P3's Gate 2; R-USB-SRC's residual); N-3 (the protocol paragraph reduced to a one-sentence pointer); N-7 (independence not presumed on the tag and the VL805 quirks). Each disposition: `releases/R0566_USB_Sources_And_Move/docs/gate2/response_1.md`.
- **Revision 1 (2026-11-22, R0566 Gate 1):** drafted from R0566's Gate 0 outline (`releases/R0566_USB_Sources_And_Move/docs/gate0_research.md` §6), with D2 a applied (S3, S4) and the repository's form precedent checked (*Form*).
