# Roadmap v2.4: covering note

**Status:** proposed and **APPROVED by Francesco 2026-11-24**. His words, as received, in the session's question dialog, the same day:
- to the approval of the Roadmap v2.4 text (summarised to him as: v2.3 plus the milestone External Drives, beside SIMD Paths and Native USB Input with its own state file, in parallel now; DF1-DF3 as PAL machine profiles, DF0 alone by default, the others connected by a configuration on the SD card; the F12 menu with four tabs on F1-F4, beside each a floppy icon lit with that drive's motor that blinks while the Amiga writes, the blink our addition, menu-only; P1 = R0570 the drives in the machine behind an option off by default, host only; P2 the drives on the board and the configuration, proved on the PC; P3 the tabs, the icons, the shipped image switch and the one four-boot sitting; criterion for DF1-DF3 host tests against the AHRM, determinism, board equal to host; no Manifest change; an always-visible light excluded for now): **"a: approvo (Recommended)"**;
- before it, to the draft's questions R1-R6 (the decision record below), and to R0570's G1 (the Manifest): **"a: nessuna modifica (Recommended)"**.

The verbatim record of every answer is `releases/R0570_External_Drives_Profile/docs/roadmap/risposte_roadmap.md`; the drafts this text was made from are in `releases/R0570_External_Drives_Profile/docs/roadmap/` (revision 1 at commit 98304ed3, revision 2 at 98611b49).

== What happened ==

On 2026-11-24 Francesco asked, as received:
  "nel frattempo pensa pure a creare nel panello F12: 1. la gestione di almento 4 floppy (pensavo ad un sistema tipo tab, selezionalbili con F1, F2, F3, F4). 2. accoanto al titolo del tab un piccolla icona a forma di  floppy che indica in qualche modo (es. lampeggio intemittente?)  se Aminds sta leggendo/scrivendo sul floppy."

Four questions were put to him the same day; his answers, as received, each the first option:

| question | his answer | meaning |
|---|---|---|
| How DF1-DF3 enter the project's rules | "a: profilo di macchina (Recommended)" | machine profiles (Manifest §2.4, §15.2); the Oracle stays on the DF0-only profile; the drive code is the same for all four; for DF1-DF3 only board against host is checked, not correctness against the Reference |
| How many drives are connected by default | "a: solo DF0, gli altri a scelta (Recommended)" | the shipped image as today (same free memory, Oracle intact); DF1-DF3 connected by a configuration on the SD card; tabs F2-F4 "not connected" until then |
| What the icon beside the tab's name shows | "a: motore, più segno di scrittura (Recommended)" | lit while that drive's motor runs, like the A500's light; blinking while the Amiga writes; the motor part faithful, the blink an addition, declared |
| Whether the icon shows only with the menu open | "a: solo nel menu, per ora (Recommended)" | menu only; with the menu closed the picture and the board checks as today; an always-visible light a later step |

The research it rests on:
  - docs/research/osd_drives/ (2026-11-16, commit 5873ec17): the AHRM ground truth for DF1-DF3, Kickstart 1.3 on a scratch-patched host model, the Oracle and the governance options A-D. He chose A then (DF0 only; Roadmap v2.2 §9B Disk Menu); his first answer above is its option B.
  - releases/R0570_External_Drives_Profile/docs/gate0_research.md (2026-11-24): the same outline re-checked against main 2b1a3c27, the drive light's sources (AHRM node018F, node0114), the write's observation (node0192, node0193, node01AA), the profile mechanism (ADR-0020), the card configuration, the costs, the risks, the register rows. No host experiment was run on 2026-11-24 (the host was held by a full verify); every host number is 2026-11-16's.

== Why a milestone ==

- No milestone of v2.3 covers it. Disk Menu is closed (2026-11-21) and was "DF0 only" (v2.3 §9B, :333). SIMD Paths' objective is NEON. Native USB Input changes the input transport and, by its §12 clause, touches no machine code.
- It is the first v2.x work that ADDS DEVICES TO THE MACHINE: three drives in src/machine/, a new element in the machine profile (ADR-0020's table still reads "storage devices | none modelled yet"), a change of the bus process's per-colour-clock schedule. That is a scope statement §12 should make, not a release-level detail.
- It has an acceptance of its own on the board (rule L with the new schedule; the board against the host for a DF1 profile; his eyes on the tabs and the lights).

== The Manifest position ==

- The Manifest provides for profiles with connected devices (§2.4, Aminds_Development_Manifest_v2.2.md:445-458, "connected devices"; §15.2, :1728-1750, "storage devices"); an A500 with external standard drives is a real configuration (AHRM node0003, node00FB, node0112). §15.3's question is answered by the profile object ("an Amiga 500 with n external Amiga-standard 3.5-inch drives").
- §2.3.1 (:437) forbids giving the Reference the drives: it is not a correction. So DF1-DF3 cannot be Oracle-measured.
- §4.3 (:696) defines correctness under v2.x only through the Oracle on the acceptance set. For DF1-DF3 the Manifest gives no criterion of its own. The text does not forbid shipping them on a weaker claim (host tests against the AHRM, Kickstart on the model, determinism under §4.4, the board against the host), and does not say it is enough. Whether to write that rule into the Manifest is R0570's question G1; he answered G1 (a), "a: nessuna modifica (Recommended)" (2026-11-24): no Manifest change; the rule is stated in the Roadmap's §9B and in ADR-0091.

== What v2.4 changes, and what it does not ==

- Changes: the banner and version lines, the revision entry, §7's diagram (one branch), §8's table (one row), §9B (one milestone description, External Drives, placed after Native USB Input), §12 (one clause: devices added, as profiles).
- Unchanged: every other milestone; the Reference's rule; §10's policies; §13; §14. §9B Disk Menu's "DF0 only" and §9A Platform Input's exclusion of external drives are kept as written: they were right for their scope; the revision entry records that External Drives reverses them for its own.
- Not included: an always-visible drive light (his "per ora"); 5.25-inch or other non-standard drives; connecting a drive while the machine runs; write protection per diskette (R-DM-WPROT stays where it is).

== Register ==

- R-DM-DRIVES (SIMD_PATHS_MILESTONE_STATE.md:309, re-homed there from Disk Menu at its closure) closes INTO the milestone when it opens: its content becomes the milestone's objective, as R-USB-NATIVE did for Native USB Input.
- The new rows are R0570's (gate0_research.md section 11): R-XD-PROFILE, R-XD-TWOSEL, R-XD-LIGHT, R-XD-BLINK, R-XD-NUMBERS, R-XD-BOOTORDER, R-XD-525, R-XD-HOTPLUG, R-XD-PERSIST.

== The decision record of R1-R6 (2026-11-24) ==

Revision 1 of the draft put six questions (R1-R6), each with options, reasons and costs; the full texts as put are in releases/R0570_External_Drives_Profile/docs/roadmap/risposte_roadmap.md. His answers, as received, as selections in the session's question dialog:

| question | his answer, as received | what it means for the text |
|---|---|---|
| R1, where the work sits | "a: sì, come proposto (Recommended)" (R1, R2 and R5 answered together) | a new milestone in this revision, beside SIMD Paths and Native USB Input, with its own state file |
| R2, the name | (the same answer) | **External Drives**; the state file EXTERNAL_DRIVES_MILESTONE_STATE.md |
| R3, the order against Native USB Input's P3-P6 | "a: in parallelo ora (Recommended)" | P1 starts at once (code disjoint from USB); P2/P3 and USB's releases merged in order; the menu part and USB both amend ADR-0086 and main.c, so the second to land re-reads rule L on an image carrying both |
| R4, the release split | "b: tre (Recommended)" | P1 (R0570) the drives in the machine; P2 the drives on the board and the configuration, proved on the PC, the boot-order change reviewed alone; P3 the F1-F4 tabs, the lights and the one sitting |
| R5, the acceptance | (the R1 answer) | the four boots in one sitting (rule L; the board Oracle on the DF0 profile; his eyes with DF1 connected; the DF1 board-hash row), and the host rows |
| R6, how many external drives | "a: fino a tre, DF1-DF3 (Recommended)" | four profile objects (DF0 alone, +DF1, +DF1-DF2, +DF1-DF3); PBON's path to SEL3* in P1 |

These answered the questions; his approval of the text followed (below). On approval: EXTERNAL_DRIVES_MILESTONE_STATE.md opens with R0570 as P1 and its Gate 0 as the first ledger entry; CLAUDE.md item 1 names three active files; R-DM-DRIVES closes into the milestone.

== Open questions for Francesco ==

1. ~~Approval of v2.4~~: approved 2026-11-24 ("a: approvo (Recommended)").
2. ~~R1-R6~~: answered 2026-11-24; the record is above.
3. ~~The Manifest (R0570's G1)~~: answered 2026-11-24, "a: nessuna modifica (Recommended)"; the three places of the text that its option (b) would have changed stay as written.
4. ~~The active state file~~: settled by R1 a and R2 a. The milestone opens at Gate 0 on 2026-11-24 beside SIMD_PATHS_MILESTONE_STATE.md and NATIVE_USB_INPUT_MILESTONE_STATE.md, with its own state file EXTERNAL_DRIVES_MILESTONE_STATE.md; release numbers continue in one sequence (P1 is R0570); integration into main is serialized under docs/guides/CONCURRENT_RELEASE_PROTOCOL.md rule 4; CLAUDE.md item 1 names three active files; R-DM-DRIVES closes into the milestone.

The release questions still open sit with their owner: P2 (B1, B2) and P3 (I1-I5), in releases/R0570_External_Drives_Profile/docs/gate0_research.md section 14. R0570's M1, M3 and M4 are answered (M1 b, M3 a, M4 a); M2 was decided by the coordinating session under the Gate Model Policy (Opus at Gates 2-3), not put to him.
