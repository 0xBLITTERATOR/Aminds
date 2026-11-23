# ADR-0073 — SMP Substrate's sources: the Cortex-A72 manual, the GIC manual and the firmware's boot code

- **Status:** **RATIFIED by Francesco 2026-10-08** — *"ratifico ADR-0073: 1 sì, 2 sì, 3 sì, 4 no"*: (1) S2, the GIC documents are the GIC-400 TRM **and** the GICv2 architecture specification; (2) S3, the firmware's boot code is hypothesis-grade, a fact about the board confirmed only by observation on the board; (3) S3, its terms: read and cited at a pin, **never copied** into the tree; (4) S0, **no** Manifest amendment — the A72 TRM and the GIC documents are admitted by this record, as ADR-0060 and ADR-0027 A1.6(2) did, without entering §4.3.1's list. Every item marked **PROPOSED** below is adopted as written, read with these answers. *(History: drafted by the session (Sonnet) as "RULED by Francesco 2026-10-08; not yet ratified as to its wording".)*
  - **What he ruled**, verbatim, in the message that closed Independent
    Components (the first letter of the first word of that message was lost in
    transmission; it is "Chiudo"):
    *"Per sbloccare il milestone SMP Substrate, autorizzo formalmente l'uso del
    Cortex-A72 Technical Reference Manual e del manuale Arm GIC come fonti per
    la configurazione di SMPEN e dell'interrupt controller, e del codice di
    boot del firmware Raspberry Pi come riferimento per il core parking."*
  - **What is his, and stands as written:** the three sources, and the three
    subjects each is authorised for (S1–S3 "Admitted").
  - **What is the session's proposal, for him to confirm or change** (marked
    **PROPOSED** below): the grades (S3 especially), which Arm documents "the
    GIC manual" means (S2), the pins (S4), and the route (S0).
- **Date:** 2026-10-08
- **Releases served:** SMP Substrate (Roadmap v2.1 §9B, `Aminds_Strategic_Roadmap_v2.1.md`
  lines 300–306; the milestone's Gate 0 is **R0533**).
- **Satisfies:** the sentence at Roadmap v2.1 line 304, "It cannot open without
  a source ruling from Francesco".
- **Amends:** nothing. **Annotates:** nothing (see S0 on the Manifest and the
  Roadmap).
- **Form:** follows ADR-0060 (Platform Input's sources), the project's
  precedent for a source admission: a decision record in `docs/adr/`, grades
  stated, pins required, no Manifest text changed. WinUAE and vAmiga were
  admitted the same way (ADR-0027 A1.6(2), 2026-09-11; extended by ADR-0060 S6).

## Context

- Manifest v2.1 §4.3.1 names the primary references for the host platform:
  Arm Architecture Reference Manual for A-profile (DDI 0487) and the BCM2711
  ARM Peripherals datasheet (`Aminds_Development_Manifest_v2.1.md:695` onward;
  the boundary: host-platform questions only, no authority over Amiga or
  MC68000 behaviour). It adds that "Additional information sources may be
  considered only when their reliability is evaluated."
- Roadmap v2.1 line 304: the two admitted host sources "do not cover the
  firmware's core parking (which `boot.S` itself calls undocumented),
  `CPUECTLR_EL1.SMPEN` (the Cortex-A72 TRM) or the GIC (its own Arm manual)".
  `src/hal/rpi4/boot.S:6-9` says the cores 1–3 are parked by `MPIDR_EL1` "rather
  than relying on the firmware's own undocumented spin-table parking behavior".
- The Cortex-A72 TRM is already an evidence source of the project at one
  revision: R0460 extracted passages of the r0p3 manual (document
  ARM 100095_0003_06_en) under `releases/R0460_Image_Layout_Policy/docs/sources/`
  (its README; the PDF itself not committed, the excerpts are).
- On Francesco's instruction the project's earlier multi-core design document
  is **not** an input (Roadmap line 304). This ADR does not change that.

## Decisions

### S0 — The route

**PROPOSED:** as ADR-0060 S0: the sources are admitted under §4.3.1's
"additional information sources" sentence, each with its reliability
evaluated below. **No Manifest text changes.**

**For Francesco, if he wants more than that:** §4.3.1's *list* of primary
host-platform references was extended once by an amendment (2026-08-25,
DDI 0487 and BCM2711, when R0374 needed it). If he wants the A72 TRM and the
GIC documents to stand in that list as primary references, that is a Manifest
amendment, which is his to order and which this session does not draft or
apply. Likewise the Roadmap's sentence at line 304 is satisfied by this
ruling; whether to annotate it is his. Neither edit was made.

### S1 — Admitted (a): the Arm Cortex-A72 MPCore Processor Technical Reference Manual

- **Authorised for** (his words): `CPUECTLR_EL1.SMPEN` and, with it, the core's
  coherency configuration — **PROPOSED reading of the scope:** the registers
  and sequences the TRM defines for a core joining the coherency domain
  (`CPUECTLR_EL1`, the cache and snoop behaviour the TRM states for the
  cluster, the order in which a secondary core must enable them). Questions
  about the A-profile architecture generally stay with DDI 0487.
- **Grade — PROPOSED: primary, for the Cortex-A72 implementation's own
  behaviour only.** It is the implementer's manual for the exact core on the
  BCM2711, the document the architecture manual itself defers to for
  implementation-defined registers.
- **Limit:** a host-platform source; it settles nothing about the Amiga
  (§4.3.1's boundary). The TRM's revision must match the silicon: R0460 used
  r0p3; the silicon's revision is `MIDR_EL1`'s to say and is a Gate 0 check,
  not an assumption.

### S2 — Admitted (b): the Arm GIC manual

- **Authorised for** (his words): the interrupt controller's configuration.
- **PROPOSED identification — for Francesco to confirm, because "the Arm GIC
  manual" names more than one document:** the BCM2711 carries an Arm **GIC-400**
  (to be confirmed from the BCM2711 datasheet at Gate 0, not assumed here). A
  GIC-400 is a GICv2 implementation, so two documents are needed together:
  the **Arm GIC-400 Technical Reference Manual** (what this implementation
  does and which options the BCM2711 integrator chose) and the **Arm GIC
  Architecture Specification, version 2** (the programming model: the
  distributor, the CPU interface, the registers). The session's recollection
  of the document numbers (DDI 0471 for the GIC-400 TRM, IHI 0048 for the GICv2
  specification) is from memory and is **not** a citation: Gate 0 verifies
  numbers and revisions from the documents themselves (§6.4). The GICv3/v4
  specification is not admitted by this proposal; it does not describe this
  controller.
- **Grade — PROPOSED: primary on the controller's programming model and on the
  GIC-400's behaviour; the BCM2711 datasheet remains primary on how the SoC
  wires it** (interrupt numbers, the base address, the legacy routing). Where
  the two disagree, the question goes to Francesco, not to a vote (Gate 0
  protocol, Family B).
- **Related:** the parked R0510-B named "GIC source ruling, or the legacy
  routing to verify in the datasheet" as a way to a timer interrupt
  (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md`, carried table). This ruling
  makes the GIC available as a source; **Francesco's decision of 2026-10-02
  (R0510-B waits for presentation on another core, *Components on Cores*)
  stands unchanged.**

### S3 — Admitted (c): the Raspberry Pi firmware's boot code, as the reference for core parking

- **Authorised for** (his words): core parking. **PROPOSED reading:** the
  secondary-core park-and-release protocol the firmware's stub implements (the
  spin table's location and word layout and how a parked core is released), as
  the reference for how `boot.S` and the SMP Substrate release cores 1–3. The
  session's recollection is that the stub is `armstubs/armstub8.S` in the
  `raspberrypi/tools` repository and that its spin table lies in the low words
  of RAM near `0xd8`; **both are unverified recollections, not facts** —
  Gate 0 verifies them from the pinned source.
- **Grade — PROPOSED: hypothesis-grade, as a source of facts about the
  interface; reference for design; not a source of authority.** Why:
  1. It is **code, not a specification**. The project grades code sources
     hypothesis-grade (WinUAE and vAmiga, ADR-0027 A1.6(2); vendor-published
     description artifacts, ADR-0060 S4), however good, because they show what
     one implementation does, not what is guaranteed.
  2. It is, unlike those, **the code that runs on the board**, which argues for
     weight. But the stub the board actually runs is whatever the bootloader and
     the `armstub=` line in `config.txt` select, and the bootloader itself is
     closed; the open source may not be what is on Francesco's card. Which stub
     is in effect is a Gate 0 question (observable on the board).
  3. `boot.S:6-9` calls the behaviour undocumented. An undocumented interface is
     a convention to be **confirmed by observation on the board** (a released
     core observed running, by Francesco's sitting, as always), after which the
     fact is a validated observation (§4.3.1), the class that may become an
     architectural dependency. Until then it is a hypothesis and must be marked
     so (§4.3.1: "Behavioral assumptions not supported by primary documentation
     or physical hardware trace validation must be explicitly marked as
     hypotheses").
- **Terms — PROPOSED, as ADR-0060 S4:** pinned to one commit; quoted, never
  copied, never a code donor; every file used searched with a disposition.
  "As reference" is read as reading and citing. **If Francesco intends the
  stub's code to be copied or adapted into `src/hal/rpi4/`, that is third-party
  code and a separate ruling:** the third-party code policy admits FatFs alone
  and states it is not a precedent (ADR-0060 S2–S3; Roadmap v2.1 line 318). The
  stub's licence must be read and recorded at Gate 0 in any case.

### S4 — Pins and extracts

- **Each source is pinned at Gate 0 (R0533), before any citation:** the Arm
  documents by document number and revision (as R0460 recorded "ARM
  100095_0003_06_en"); the firmware stub by repository commit and file hash.
- **Obtained and stored as R0460 did:** the sources themselves are not
  committed (the Arm documents are Arm's; the stub is cited at a pin); the
  **excerpts** a decision cites are committed under the release's
  `docs/sources/`, each with its section, with a quote-checking script of
  `verify_quotes.sh`'s kind (`releases/R0460_Image_Layout_Policy/docs/sources/README.md`).
  Obtaining the documents (a download from Arm, a clone of the firmware
  repository) is a step of R0533's Gate 0; the session records how, and if a
  document is click-through or otherwise cannot be fetched by the session, it
  is a hand-off to Francesco (ADR-0060's SDA precedent).
- The GATE0 protocol's two families apply to every Gate 0 record that cites
  them (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`: completeness; source
  weighting).

### S5 — What is not admitted

Nothing else. In particular: the earlier multi-core design document (excluded
by his instruction); the Linux kernel's GIC driver and device trees, the
firmware's closed binaries, QEMU, and any Arm document other than those named,
**each needs asking** (ADR-0060 S4 admitted Linux sources for EMMC2 only); and
no Arm or Raspberry Pi source has any authority over Amiga behaviour.

> **[Annotated by ADR-0088 (R0566), RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"); placed 2026-11-23.]** (ADR-0088 S2; its Amends row 2) "Each needs asking" is answered by ADR-0088 S2 for Linux v6.12, `rpi-6.12.y`, U-Boot v2026.10 and Circle Step51.1.1, for three subjects only: the BCM2711 PCIe root complex's registers and bring-up order, the mailbox tag `0x00030058` (the VL805 notify) and its payload, and the VL805's quirks. Everything else this paragraph names still needs asking.

## Consequences

- R0533 (SMP Substrate's Gate 0) may open. Its first steps include these pins,
  the include audit, and the reading of the three sources against the
  questions of the milestone.
- Where a Gate 0 question needs a document beyond S1–S3, it is asked, not
  assumed.

## Register

| item | class | owner | trigger |
|---|---|---|---|
| S2: which GIC documents | **DECIDED 2026-10-08**: GIC-400 TRM + GICv2 specification (ratification item 1) | Francesco | — |
| S3: the grade and the terms | **DECIDED 2026-10-08**: hypothesis-grade, board-confirmed; quote, never copy (items 2, 3) | Francesco | — |
| S0: §4.3.1 amendment | **DECIDED 2026-10-08: no** (item 4) | Francesco | — |
| Pins: Arm documents by number and revision; the stub by commit and file hash; the silicon's A72 revision from `MIDR_EL1` | pins | R0533 | Gate 0 |
| The stub in effect on the board (built-in or `armstub=`) | fact to establish | R0533 | Gate 0 |
| The stub's licence | fact to establish | R0533 | Gate 0, and any intent to copy code |
| Park-and-release protocol confirmed on silicon | hypothesis → validated observation | Francesco's sitting | the release that first releases a core |
| The `SCTLR_EL1` / unaligned-access check against DDI 0487 left open by R-MEMCPY-UNALIGNED (b) | human fetch | Francesco / R0533 | may ride with the pins; its owner is *Components on Cores* **[Annotated at the closure of SMP Substrate, 2026-10-10, by Francesco's words "Chiudo SMP Substrate. Accetto le proposte: …": carried to *Components on Cores* as R-MEMCPY-UNALIGNED (b); its owner is that milestone.]** |

> **[Annotated by ADR-0074 (R0535), RATIFIED by Francesco 2026-10-09 ("atifico ADR-0074, A-Q3 a"; first letter lost in transmission).]** On the row "Park-and-release protocol confirmed on silicon" (hypothesis → validated observation; owner Francesco's sitting; trigger the release that first releases a core): **R0535's sitting is that sitting** (ADR-0074 Amends 5; SPEC §6). The row is **not closed here**; it closes at R0535's Gate 4 **if P1 holds** (every secondary arrives at EL2 and joins), together with R-SMP-STUB in the milestone register. A non-arrival leaves it a hypothesis and stops the release at Gate 4 with the step markers as its diagnosis.

> **[Annotated at R0535's freeze, 2026-10-10: the row "Park-and-release protocol confirmed on silicon" is CLOSED.]** Francesco's sitting of 2026-10-09 (`NEXT_BENCH_SITTING.md` §000000000000; three cold boots) is the observation. In boot 2, cores 1, 2 and 3 each arrived at EL2, released through the spin word at `0xD8 + 8n`, with `x0` = 0, DAIF masked and `SCTLR_EL2` = `0x30C50830`, and joined core 0's tables (`releases/R0535_Secondary_Release/tests/target/02-k-smp.log`, the three `[SMP] core n: arrived … el=2 … hyp=ABC … fault=none` lines). Boot 3 adds `SCR_EL3.HCE` = 1: core 3's `hvc` was taken to EL2, `esr=0x5A000000 el=2 vec=8` (`03-k-smp-fault.log`). R0535's pass rule P1 holds (`releases/R0535_Secondary_Release/docs/gate4_board_sitting.md` §3, §8). The protocol is now a **validated observation** on this card and firmware (`start4.elf` 2026-06-18, no `armstub*.bin`). Every effect observed matches the source at `fc0e73c1` (Addendum A2), which stays hypothesis-grade for anything not observed. R-SMP-STUB closes with it in the milestone register. R-PROBE-FWREV's trigger (a firmware change) would reopen the question.

## Addendum A1 — the Raspberry Pi `config.txt` documentation (2026-10-08)

**Decided by Francesco 2026-10-08**, R0533's Q1 (`releases/R0533_SMP_Substrate_Gate0/docs/gate0_research.md` §5), with the words *"Q1 sì, Q2 sì, Q3 sì, Q4 b con a come minimo, Q5 dopo, Q6 a, Q7 misurare prima"*.

**What is admitted.** The Raspberry Pi documentation of `config.txt`, for the firmware's settings: which stub the firmware selects, `enable_gic`'s default, and what `armstub=` means. Nothing beyond that is admitted.

**Terms.** It is a **hypothesis-grade** source, on S3's terms:
- pinned by repository commit at its first citation;
- quoted, never copied;
- a fact it states about the board counts only once the board confirms it.

S3's own text points there ("refer to raspberrypi.com documentation for further details"). S5's "each needs asking" is answered for this one source.

## Addendum A2: the stub's pin moves to the revision the board runs (2026-10-09)

**Decided by Francesco on 2026-10-09**, R0534's NO-MATCH option (b): *"b), with (a) if it finds no match."* Option (b) as put to him reads: if a public revision matches, "I'd pin that revision in place of the current one".

**What the search found.** A search of all 11 revisions of `raspberrypi/tools` `armstubs/armstub8.S` (`releases/R0534_Substrate_Probe/docs/stub_revision_search.md`) found one revision that matches the board's capture in all 15 digest windows: **`fc0e73c13865450e95edd046200e42a6e52d8256`** (2020-09-24, "armstub8: Initialize ACTLR here too"), built as the `-DGIC=1 -DBCM2711=1` variant. Its `armstub8.S` has sha256 `af6ed222708c9227591165a5c8cdcf0e4be252122b3bd065fcd42c15f7ee9bf8`.

**The new pin.** S3's source is pinned at that revision from now on. Its terms are unchanged: hypothesis-grade, quoted, never copied.

**The old pin.** `439b6198` remains R0533's historical pin. It differs only in the `CPTR_EL3` write (`msr CPTR_EL3, xzr` against `mov x0, #0x33ff; msr CPTR_EL3, x0`), which shifts every later address by 4 bytes. Both revisions agree on the spin table (`0xD8`/`0xE0`/`0xE8`/`0xF0`), the secondary loop, `CPUECTLR_EL1 = 0x40` and the GIC setup.

**What still follows the old pin.** R0534's comparison tool keeps its own constant. Moving it is a later release's change.

**Caveats.**
- The match covers 15 windows, not every byte.
- Release on silicon is still R0535's sitting to confirm.
