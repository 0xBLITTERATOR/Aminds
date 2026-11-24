R0570 / Roadmap v2.4 - HIS ANSWERS TO THE DRAFT'S QUESTIONS R1-R6 (2026-11-24)

Source of the answers: the coordinating session's message of 2026-11-24, relaying his
selections in the session's question dialog (AskUserQuestion). This record does not hold the
dialog itself; the dialog's wording was the coordinating session's. The answers are entered
as received; where the coordinator gave the option's meaning, it is quoted as relayed.

These ANSWER the questions. They are NOT his approval of the Roadmap v2.4 text, which is put
to him after this revision (covering note draft, "Open question for Francesco").

======================================================================
THE ANSWERS, AS RECEIVED
======================================================================

R3 (the order against Native USB Input's P3-P6)
  answer: "a: in parallelo ora (Recommended)"
  (the coordinator's brief also wrote it "a: in parallel ora (Recommended)"; the exact text
  received, it says, is "a: in parallelo ora (Recommended)")
  the option, as relayed: P1 (machine, host only) starts at once; it touches code disjoint
  from USB; the menu part and USB both amend ADR-0086 and main.c, so the second to land
  re-reads rule L on an image carrying both.

R4 (the release split)
  answer: "b: tre (Recommended)"
  the option, as relayed: P1 the drives in the machine; P2 the drives on the board and the
  configuration, proved on the PC; P3 the F1-F4 tabs, the lights and the sitting; one
  sitting in all; the boot-order change reviewed alone.

R6 (how many external drives the first profiles carry)
  answer: "a: fino a tre, DF1-DF3 (Recommended)"

R1, R2, R5 (answered together)
  answer: "a: sì, come proposto (Recommended)"
  meaning, as relayed: R1 a (a new milestone with its own state file beside SIMD Paths and
  Native USB Input), R2 a ("External Drives"), R5 a (the four-boot acceptance in one sitting).

======================================================================
THE QUESTIONS AS PUT IN REVISION 1 OF THE COVERING NOTE DRAFT (commit 98304ed3), verbatim
======================================================================
(The dialog's "(Recommended)" labels were the coordinating session's; the draft's own text
was written neutral.)

R1  Where the work sits.
    a) A new milestone in this Roadmap revision, beside SIMD Paths and Native USB Input, with its own state file (EXTERNAL_DRIVES_MILESTONE_STATE.md), as Disk Menu and Native USB Input had. Reason: it adds devices to the machine (a §12 statement) and has its own board acceptance. Cost: a third active state file; CLAUDE.md item 1 names three.
    b) Releases inside SIMD Paths, with only §12's clause changed in a smaller v2.4. Reason: no new state file. Cost: SIMD Paths' objective (NEON) does not describe it; its register and ledger mix two subjects, which the Disk Menu precedent avoided.

R2  The milestone's name.
    a) "External Drives". Reason: names what is added to the machine. Cost: the menu's tabs and lights are not in the name.
    b) "Four Drives" ("Quattro drive"). Reason: his "almeno 4 floppy". Cost: DF0 is not new; the name counts what was already there.
    c) "Drives and Lights". Reason: both halves of his request. Cost: longer; "lights" can be read as the always-visible light that is out of scope.

R3  The order against Native USB Input's P3-P6 (P3, R0568, at its Gate 3; P4-P6 and sittings S2-S3 to come).
    a) In parallel now: P1 (src/machine/, host only) at once; P2 integrated after it, serially with whatever USB release lands first; P2's sitting joins a USB sitting when they fall together. Reason: P1 and USB touch disjoint code (USB has no machine code); nothing waits. Cost: P2 and USB's P4 both amend ADR-0086 and both touch main.c, so the second to merge re-reads its rule-L row on an image carrying both; core 0's two new costs (the merged compare, the USB drain) are read together, which is honest but cannot tell them apart without a probe image.
    b) P1 now; P2 after USB's P4 has frozen (the F12 path and ADR-0086's wording settled). Reason: one ADR-0086 amendment at a time, P2 built on the final input path. Cost: P2 waits for P3 and P4 and their sittings.
    c) The whole milestone after USB's P6. Reason: no overlap at all, one active milestone less. Cost: the longest wait; P1, which could be done now, waits too.

R4  The release split.
    a) Two: P1 the machine's drives behind the profile (host, 0 sittings); P2 the board (configuration, per-drive mirror and swap, board-hash record), the menu's tabs and lights, the shipped image switched (one sitting). Reason: one sitting for the whole milestone. Cost: P2 is large (boot order, HAL, menu, font glyph), so its Gate 2 and Gate 3 are long.
    b) Three: P1 as (a); P2 the board's drives and the configuration (host-proved, no sitting); P3 the menu's tabs and lights and the sitting. Reason: smaller reviews; the boot-order change reviewed alone. Cost: one more release cycle; the shipped image switch waits for P3.
    c) One release for everything. Reason: one freeze. Cost: a machine change, a board change and a menu change in one Gate 2; against Smallest Correct Change (Manifest §6.5).

R5  The milestone's acceptance.
    a) As drafted: the four boots (rule L; board Oracle on the DF0 profile; his eyes with DF1 connected; the DF1 board-hash row) and the host rows. Reason: each row is one only the board can decide. Cost: four boots in one sitting.
    b) Without the DF1 eyes boot (read on host frame dumps instead). Reason: one boot fewer. Cost: the tabs, the lights and a swap into DF1 never seen on his screen before the freeze.

R6  How many external drives the first profiles carry.
    a) Up to three (DF1-DF3), four profile objects per video standard. Reason: his "almeno 4"; the interface's maximum (node0112). Cost: four objects to test, PBON's path to SEL3* (node0135) needed for DF3.
    b) DF1 only first, DF2-DF3 a later release. Reason: smaller P1, no PBON path. Cost: the menu's F3-F4 tabs read "not connected" always until then; a second machine release later.


======================================================================
ADDED 2026-11-24 (later the same day): HIS ANSWERS TO R0570'S QUESTIONS, AND HIS APPROVAL OF v2.4
======================================================================
Source: the coordinating session's message of 2026-11-24, relaying his selections in the
session's question dialog (AskUserQuestion), verbatim as relayed. The question texts are those of
releases/R0570_External_Drives_Profile/docs/gate0_research.md section 14 (commit 98611b49) and
the Italian summary gate0_sintesi.txt; the dialog's own wording was the coordinating session's.

R0570 (P1):
  G1 (the Manifest and the profiles the Reference cannot run)  -> "a: nessuna modifica (Recommended)"
  M1 (how the machine change enters)                           -> "b: dietro un'opzione spenta (Recommended)"
  M3 (which profile objects ship)                              -> "a: solo PAL, quattro (Recommended)"
  M4 (two drives selected at once)                             -> "a: una convenzione dichiarata (Recommended)"
  M2 (the model for P1): NOT put to him. It is the Gate Model Policy's call
     (docs/guides/CONCURRENT_RELEASE_PROTOCOL.md rule 13): the COORDINATING SESSION decided
     Opus at Gates 2 and 3 (P1 adds new machine state). Recorded as the session's decision,
     not his.

Roadmap v2.4 (approval of the text, the one Roadmap question left after R1-R6)
  answer: "a: approvo (Recommended)"
  the question's summary of the text, as relayed: v2.3 plus the milestone External Drives,
  beside SIMD Paths and Native USB Input with its own state file, in parallel now; DF1-DF3 as
  PAL machine profiles, DF0 alone by default, the others connected by a configuration on the
  SD card; the F12 menu with four tabs on F1-F4, beside each a floppy icon lit with that
  drive's motor that blinks while the Amiga writes (the blink our addition), menu-only;
  P1 = R0570 the drives in the machine behind an option off by default, host only; P2 the
  drives on the board and the configuration, proved on the PC; P3 the tabs, the icons, the
  shipped image switch and the one four-boot sitting; criterion for DF1-DF3 host tests
  against the AHRM, determinism, board equal to host; no Manifest change; an always-visible
  light excluded for now.
  Consequence of G1 a: the three places of the text that G1 (b) would have changed stay as
  drafted.
