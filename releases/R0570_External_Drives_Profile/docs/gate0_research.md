R0570 Gate 0 - research record: the external drives DF1-DF3 as a machine profile (P1 of the proposed milestone "External Drives"), and what the F12 menu's tabs and drive icon need

Date: 2026-11-24.
Branch: r0570-gate0, from main at 2b1a3c27 (R0567's freeze merge). Worktree /home/francesco/aminds-build/r0570-gate0-wt.
Tree read: every file:line below was opened at 2b1a3c27.
Model in force: Opus 5.5 (claude-opus-5-5), the session in force. The Gate Model Policy default for Gate 0 is Sonnet (docs/guides/CONCURRENT_RELEASE_PROTOCOL.md rules 11, 13), so this is a recorded rule-14 deviation (CLAUDE.md, "Model changes are never a reason to stop"), as R0566 and R0569 recorded theirs. Effort: not observable from this session.
Host use: reading only (git, grep, sed, sha256sum, and one `patch --dry-run` that writes nothing). No build, no host experiment: the Mac's full verify held the timing lock (/home/francesco/aminds-build/.timing.lock, HELD at 07:22). Every host figure below is the 2026-11-16 research's, measured at main 47e73207, and is cited as such.
No src/ change. No ADR placed. No Roadmap file made current. No board action. The ROM and the ADFs were not opened.
Revision 2 (2026-11-24): his answers to the Roadmap questions R1-R6 applied (docs/roadmap/risposte_roadmap.md): a milestone of its own, "External Drives"; in parallel with Native USB Input now; THREE releases - P1 = R0570 the drives in the machine, P2 the drives on the board and the configuration (proved on the PC), P3 the F1-F4 tabs, the lights and the one sitting; up to three external drives; the four-boot acceptance. Where this record said "P2" for the menu, the tabs, the lights, the shipped image's switch or the sitting, it now says P3.
Status: a proposal for Francesco. Architectural Authority (Manifest §6.3): every decision below is his; where this record says "proposed" it means proposed.

Companion files (this folder):
  docs/gate0/sources_r0570.md                         - the sweep and the new extracts (node018F, node0114, node0192, node0193, node01AA)
  docs/roadmap/roadmap_v2_4_delta_draft.txt             - the Roadmap v2.4 draft, as a delta against v2.3
  docs/roadmap/roadmap_v2_4_covering_note_draft.txt     - its covering note: R1-R6 answered, his approval of the text open
  docs/roadmap/risposte_roadmap.md                     - his answers to R1-R6, as received
  docs/gate0_sintesi.txt                                - the Italian summary

======================================================================
0. WHAT OPENS IT
======================================================================

His request, 2026-11-24, as received:
  "nel frattempo pensa pure a creare nel panello F12: 1. la gestione di almento 4 floppy (pensavo ad un sistema tipo tab, selezionalbili con F1, F2, F3, F4). 2. accoanto al titolo del tab un piccolla icona a forma di  floppy che indica in qualche modo (es. lampeggio intemittente?)  se Aminds sta leggendo/scrivendo sul floppy."

His answers to four questions the coordinating session put, 2026-11-24, as received (each the first option):
  Q "Come entrano DF1-DF3 nelle regole del progetto?"                -> "a: profilo di macchina (Recommended)"
  Q "Quanti floppy sono collegati per default?"                      -> "a: solo DF0, gli altri a scelta (Recommended)"
  Q "Cosa indica l'icona del floppy accanto al nome della scheda?"   -> "a: motore, più segno di scrittura (Recommended)"
  Q "L'icona si vede solo col menu F12 aperto, o anche durante il gioco?" -> "a: solo nel menu, per ora (Recommended)"
The options' texts are as the coordinating session's brief gives them; this record does not have the dialog itself. Read together they fix four premises:
  P-a  DF1-DF3 enter as a machine profile; the Oracle stays on the DF0-only profile; the drive code is the same for all four; for DF1-DF3 only the board-against-host equality is checked, not correctness against the Reference.
  P-b  The shipped image stays as today (same free memory, Oracle intact); DF1-DF3 are connected by a configuration on the SD card; tabs F2-F4 read "not connected" until then.
  P-c  The icon is lit while that drive's motor runs, like the A500's light; it blinks while the Amiga writes; the motor part is faithful to the hardware, the blink is an Aminds addition, declared as such.
  P-d  The icon is drawn only with the menu open; with the menu closed the picture and the board checks stay as they are.

The 2026-11-16 research (docs/research/osd_drives/findings.md, commit 5873ec17) offered options A-D; he chose A then (DF0 only; Roadmap v2.2 §9B Disk Menu, Aminds_Strategic_Roadmap_v2.3.md:333), and the row R-DM-DRIVES carried the rest (SIMD_PATHS_MILESTONE_STATE.md:309, re-homed from DISK_MENU_MILESTONE_STATE.md:73). P-a is that research's option B. This release is the row's trigger firing.

Release number: R0570 is the next free number (R0568 is Native USB Input's P3, at its Gate 3; R0569 is frozen; NATIVE_USB_INPUT_MILESTONE_STATE.md, "Where it stands").

Where it sits: no milestone of Roadmap v2.3 covers it (Disk Menu is closed and was "DF0 only", :333; Native USB Input and SIMD Paths are about other things; §12, Aminds_Strategic_Roadmap_v2.3.md:825, says v2.2's Disk Menu "adds no device"). So a Roadmap revision is proposed first (docs/roadmap/), with one new milestone, and R0570 as its P1. If he prefers it as releases inside SIMD Paths, the covering note's question R1 offers that.

======================================================================
1. WHAT THE MANIFEST TEXT ALLOWS (the profile question, answered from the text)
======================================================================

The passages, Aminds_Development_Manifest_v2.2.md:
  §2.3 :433     "Future machines must be introduced as explicit machine profiles and not as modifications of the original reference implementation."
  §2.3.1 :437   the Frozen Reference "is touched only through an ordinary release, and only to correct a behaviour shown wrong against the Authorized Technical Ground Truth (§4.3.1) - never to follow the new machine."
  §2.4 :445-458 "Every supported Amiga configuration must be represented through explicit machine profiles." ... examples include "- connected devices." ... "Machine profiles must represent real historical configurations. They must not become arbitrary collections of features."
  §4.3 :696     "From v2.0 the original hardware remains the specification of behaviour, and the Frozen Reference (§2.3.1) is the specification of output: an implementation is correct when the Perceptual Oracle (§17.8) finds its frames and audio equivalent to the Reference's for the acceptance set."
  §4.4 :729-738 determinism "Given the same: - machine profile; - system software; - configuration; - input sequence".
  §15.1 :1715   the Virtual Machine "defines the behavior of: ... - connected devices; - machine configuration."
  §15.2 :1728-1750 a profile "includes: ... storage devices; peripheral configuration; ..." and "must represent a real historical computer configuration".
  §15.3 :1754-1768 "A machine profile must describe a complete and internally consistent machine." ... the prohibited "Enable every available feature" ... and the question "What real computer configuration did this represent?"
  §17.8 :2062, :2071 the Oracle compares "for the same ROM, disk image and input sequence"; "No release ships against the acceptance set without it."

What the text carries, plainly:
  1. A profile with connected storage devices is provided for, twice (§2.4 :456, §15.2 :1740). An Amiga 500 with one, two or three external standard 3.5" drives is a real historical configuration: the A500 has the external disk port (node00FB, "For A1000, A500, A2000 and A3000"), the interface takes "A maximum of 3 external devices" (node0112), the Amiga supports "up to three additional disk drives" (node0003). So §15.3's question has an answer: "an Amiga 500 with n external Amiga-standard 3.5-inch drives". Nothing in §2.4 or §15 needs to change to build such a profile.
  2. §2.3.1 forbids giving the Reference the new drives (it is not a correction). So the Reference cannot measure a DF1-DF3 profile; this is why P-a says "only board-against-host".
  3. §4.4 covers the DF1-DF3 profiles' determinism without change: the profile and the configuration are named inputs, so the board-against-host hash (ADR-0070) with the same profile is the Manifest's own determinism test.
  4. §17.8 is satisfied without change as long as the acceptance set is run on the profile the Reference has (DF0 only): its verdict on the shipped image is unchanged by construction if the DF0 profile's output is byte-identical (section 8).

What the text does NOT carry, plainly:
  5. A definition of "correct" for a profile the Reference cannot run. §4.3 :696 defines correctness under v2.x only through the Oracle on the acceptance set. For DF1-DF3 the claim that can be made is weaker: "behaves as its ADRs specify from the AHRM, shown by host tests and by Kickstart 1.3 on the model; deterministic; the board equal to the host". The Manifest neither forbids shipping a profile on that claim nor says that it is enough.
  6. §2.3's "Future machines" is about other machines (it introduces profiles as the means); it does not speak to a variant of the reference machine. Read strictly it neither requires nor forbids a profile of the same A500.
  7. The profile mechanism in code (ADR-0020, below) says "storage devices | none modelled yet" (docs/adr/0020-machine-profiles.md:128). That is an ADR, not the Manifest; it needs an amendment, not a Manifest change.

So: a Manifest amendment is NOT needed to build and ship the profiles, if he accepts the weaker claim of point 5 for DF1-DF3 and it is written down where it binds (the Roadmap and the release's ADR). If he wants the rule constitutional (so that a later profile, a memory expansion for instance, follows it without a new argument), it is a Manifest change of §4.3/§17.8 (a v2.3 or an erratum). That is question G1 (section 14).

The code's profile mechanism, ADR-0020 (RATIFIED 2026-08-26), and what it implies:
  - D1 (docs/adr/0020-machine-profiles.md:52-56): "A machine profile is a read-only descriptor, not a settings object ... `const`, has no setters, and is never copied into the machine - the machine holds a pointer to it."
  - D2 (:58-78): "The profile carries exactly what it controls. No exception." ... "Today the controlled set is the video standard alone."
  - D3 (:80-82): two profiles ship, a500_pal and a500_ntsc. include/aminds/am_machine.h:54-76 is the struct (revision 3, N2-3: said :54-79): one member, video_standard.
  - D4 (:84-88): am_machine_init means "the reference machine" (PAL).
  - §15.2's table (:121-129): "storage devices | none modelled yet", "peripheral configuration | none modelled yet".
  Consequence for the design (proposed): the profile gains one member, the number of external drives (0..3), and that member CONTROLS something (the wiring of DF1..DFn), so D2's rule holds. The configuration on the card does not set a field: it chooses one of a fixed set of const profile objects, each named for the machine it describes (for PAL: the A500 with DF0 only - today's am_machine_profile_a500_pal, its new member 0 - and with DF1, DF1-DF2, DF1-DF3). That keeps D1 ("not a settings object") and answers §15.3 by the object, as D2 does today. The external drives are always consecutive from DF1, because the daisy chain shifts the selects (node0110: "the signal that appears as drive 2 select at the first drive shows up as drive 1 select at the second drive"), so four objects per video standard cover every real chain [INF: that a user cannot wire a DF2 without a DF1 is a reading of node0110's shift, not a sentence]. Whether NTSC objects ship too is question M3.
  This is an ADR-0020 amendment (its first own; ADR-0045 A1 only annotated it).

======================================================================
2. THE GROUND TRUTH FOR THE DRIVES (unchanged from 2026-11-16; cited, not repeated)
======================================================================

docs/research/osd_drives/sources_ground_truth.txt, sections A1-A6, holds the verbatim extracts with sha256 pins. The facts this release builds on:
  G1 three external units at most (node0003, node0006, node0112). That all three selects reach the A500's DB23 is [INF] from node00FB's pin table, which notes A2000/A3000 differences and no A500 one; node00FB itself warns "Not all select lines may be implemented" (:35). *(Revision 2, 2026-11-24, Gate 2 N-2: this said "all three selects reach the A500's DB23 (node00FB)" as a fact. Fixed, not worked around.)*
  G2 selects: CIA-B PB4-PB6 = SEL1*-SEL3* (node0117, node014A, node018F; node012E line 57).
  G3 each unit latches MTRXD* on the falling edge of its own select (node018F PB7; node01AA MTRXD-); "All drive motors turn off after system reset" (node018F).
  G4 the sense lines, DKRD and INDEX are shared; only a SELECTED unit drives them (node01AA lines 27, 41, 47, 71; node01A9's "1k pullup"). What two units selected at once put on a line: [INF] the AND (open collector), no sentence says it.
  G5 identification: 32 select/read RDY*/deselect cycles with the motor off; "$FFFF FFFF - Amiga standard"; "The serial input data is active low" (node0111); an absent port reads its pull-ups, "no drive present" (node0111 after inversion; RKRM disk.h DRT_EMPTY, V37 edition). A standard drive therefore needs no shift register: motor off, RDY* low. A $5555 5555 (5.25") unit would need one; it is out of scope (proposed). *(Revision 2, 2026-11-24, Gate 2 B-2: node01AB carries the 32-iteration sequence only (:20-32); its table reads "Reserved ($0000 0000)" (:45-51) and states no inversion, so the two ID nodes conflict on the label: SRC-DK1 (ADR-0055 :384). Resolved for node0111 by rule B-ii in ADR-0091 Context 3 (node0111 alone states the polarity; RKRM disk.h's raw bits agree with it at V37 grade; node01AB read literally decodes an absent port as "Amiga standard"; [MODEL] Kickstart mounts a drive whose RDY* is low on every bit). "A standard drive needs no shift register: motor off, RDY* low" is a reading of the all-ones identification, [INF], not [SRC]. Fixed, not worked around.)*
  G6 PBON on CIA-B timer A drives PB6 = SEL3* with no PRB write (node0135), so ADR-0061 A1's closure row P7 ("PB6 only (SEL3*, never read) | irrelevant", docs/adr/0061-drive-and-medium.md:1158) stops being irrelevant once a DF3 exists.
  G7 "Data is written only to selected drives" and the write gate starts "a selected drive" writing (node01AA lines 76-84).

======================================================================
3. WHAT THE A500'S DRIVE LIGHT SHOWS
======================================================================

3.1 Sourced (Authorized Technical Ground Truth, Manifest §4.3.1).
  - node018F (Table 8-5), PB7 DSKMOTOR*, lines 48-53: "Each drive will latch the motor signal at the time its select signal turns on. The disk drive motor will stay in this state until the next time select turns on. DSKMOTOR* also controls the activity light on the front of the disk drive." (sources_r0570.md 2.1; also releases/R0462_Drive_And_Medium/docs/sources/ahrm_disk_nodes.txt:312-317.)
  - node0114 (the internal drive's J10), lines 23 and 35: "4   MTR0D*(led)" and "16  MTR0D*": the internal connector carries the drive-0 motor line twice, once labelled for the LED (sources_r0570.md 2.2).
  - node01AA, MTRXD-: "All external drives must have logic equivalent to a D flip-flop, whose D input is the MTRXD- signal ... Thus, the system can control all four motors using only one signal on the cable" (sources_ground_truth.txt A4).
  So: the drive's light is controlled by the motor signal. That is a sentence, and it is the whole of what the Authorized sources say about the light.

3.2 Reading (marked, not sourced as such).
  [INF] The light follows each drive's LATCHED motor state, not the raw PB7 line. Reason: PB7 is one line for all four drives, and node018F says each drive keeps its own state until its next select; a light on the raw PB7 would light every drive whenever any motor command is set up. node0114 supports the reading for DF0: its LED pin carries MTR0D*, the drive-0 line, not MTRXD*. For an external drive the AHRM says only "the activity light on the front of the disk drive"; that the drive's own flip-flop drives its own light is the natural reading of node01AA, not a sentence.
  [INF] Because the motor stays on between a read and the motor-off that trackdisk issues later, the light is a "motor" light, not a "data moving" light: it is lit while the drive spins, whether or not a sector is being read.

3.3 Unsourced, stated so it is not mistaken for sourced.
  - Whether the A500 CASE's front-panel drive LED (beside the power LED) is wired to J10 pin 4: not in any Authorized source or in the repository (the A500 owner's and service manuals are not admitted ground truth). The AHRM says "the activity light on the front of the disk drive" and labels pin 4 "(led)"; the case wiring is not described.
  - The light's colour: not in any source read. The icon's colour is therefore a design choice from the menu's existing palette (ADR-0086 D5.2), his, not a fidelity claim.
  - The power LED is a different light: CIA-A PA1, "led light (0=bright)" (node0117 line 26), "the red "power" LED" (node00EE line 46). The model already drives it (ADR-0045 A1; ADR-0020's annotated chipset row, :126). It is not the drive light and is not proposed for the icon.

3.4 What follows for the icon (P-c).
  - "Lit while that drive's motor runs" has an Authorized basis (3.1) and a marked reading for "that drive" (3.2). It is read from the model's own per-drive latch, am_drive_t.motor (include/aminds/am_drive.h:166, "the motor latch, taken at SEL0*'s falling edge"), which the scratch of 2026-11-16 generalised to the unit's own select (osd_drives_scratch.patch).
  - "Blinks while the Amiga writes" has no hardware basis: the light of a real drive does not blink on a write (no source says it does, and 3.1 says it follows the motor). It is an Aminds addition, declared in the ADR and in the menu's help text if he wishes (question I3).

======================================================================
4. HOW THE WRITE ACTIVITY CAN BE OBSERVED IN THE MODEL
======================================================================

4.1 What the hardware defines (sources_r0570.md 2.4-2.6).
  - DSKLEN bit 14 WRITE "Disk write (RAM -> disk if 1)", bit 15 DMAEN (node0192 lines 26-27).
  - The idle value is $4000: "set the DSKLEN register back to $4000, to prevent accidental writes to the disk" (node0192 lines 44-45). So THE WRITE BIT ALONE IS SET WHILE THE CONTROLLER IS IDLE, and cannot be the indicator.
  - DSKBYTR bit 14 DMAON "Indicates when DMA is actually enabled. All the various DMA bits must be true. This means the DMAEN bit in DSKLEN, and the DSKEN & DMAEN bits in DMACON"; bit 13 DISKWRITE "The disk write bit (in DSKLEN) is enabled" (node0193 lines 35-40). So "the controller is writing" = DMAON and DISKWRITE, an Authorized definition.
  - But the controller does not know which drive receives the data: "Data is written only to selected drives" (node01AA line 78). A write with no drive selected, or with the selected drive stopped or empty, writes nowhere.

4.2 What the model holds (read at 2b1a3c27).
  - The chipset answers "writing" to the drive at each word boundary through am_chipset_disk_write_state (src/machine/am_drive.c:520).
  - The drive stores a word only when it is selected, spinning and loaded (am_drive.c:526-551, "the drive only STORES, and only here - selected, spinning and loaded. A write armed with DF0 deselected, stopped, empty or ejected mid-write still completes, and its words are simply not recorded anywhere."). At each stored word it sets trk_dirty, opens or extends the written run (`recording`, wspan_*), and sets last_write_cck = now (am_drive.c:543-551; the field's declaration, am_drive.h, "The colour clock at which the last word was stored").
  - A driver already reads last_write_cck for DF0 through am_machine_disk_writes_quiet (include/aminds/am_machine.h:705-712), between steps.

4.3 Candidates for "this drive is being written", per drive:
  W1 the controller's state, DMAON and DISKWRITE: exact for the chip, but it cannot name the drive (4.1), and it is true for a write that lands nowhere. Rejected for a per-drive icon.
  W2 the drive's own `recording` flag at the field boundary: per drive, but a write that started and ended inside one field is never seen at a boundary.
  W3 the drive's own last_write_cck advanced since the previous field: per drive, and catches every stored word, however short the write (proposed). Read once a field, with the menu open only (P-d), through a new read-only accessor beside am_machine_disk_writes_quiet (a unit argument; its name is Gate 1's).
  The blink itself (proposed, his to set, question I2): the icon alternates between lit and a "write" form every K fields while W3 was true in any of the last H fields, so that one track's write is visible however it falls. Arithmetic, not a measurement: a PAL track is 6,334 words (AM_DRIVE_TRACK_WORDS_PAL, include/aminds/am_drive.h:92) of 112 colour clocks each (am_drive.h:100, "ONE WORD EVERY 112 COLOUR CLOCKS") = 709,408 colour clocks = 0.2000 s at 3,546,895 Hz (AM_TIMING_CCK_HZ_PAL, include/aminds/am_timing.h:58), about 10 fields; trackdisk writes a whole track buffer [INF from node00DF's "Each disk drive on the system has its own buffer which holds the track data going to and from the drive", RKRM Devices, already in the repository], so one write lasts at least one revolution [INF]. K = 4, H = 8 would give at least two visible toggles per track write [arithmetic on the INF].

4.4 Why this costs nothing to the machine or the checks.
  - The accessor READS between steps, like am_machine_disk_writes_quiet and am_machine_medium_id do today; it writes nothing; the machine's state, the barrier hash and the board hash are untouched.
  - The panel is drawn after the frame hash, which stays fb_on_line's first statement (ADR-0086 D4.1, D9; tests/check_board_hash.sh (12)); the icon never reaches a hash.
  - With the menu closed nothing is read (P-d): ks_menu_step already skips its view and render when the menu is closed and hidden (src/hal/rpi4/main.c:3219-3228, the view; 3233-3265, the render).

======================================================================
5. THE MODEL CHANGE, THE 2026-11-16 OUTLINE REVISITED AGAINST TODAY'S MAIN
======================================================================

5.1 What changed in the drive's code since the research (git log 47e73207..2b1a3c27).
  - src/machine/am_drive.c, include/aminds/am_drive.h: no commit. The drive the scratch patched is the drive of today.
  - src/machine/am_bus.c: R0563 (fd7ba175, 69bb3bab: cpu_req_cck / cpu_req_end, ADR-0023 A2-A3) and R0565 (df21fe79: am_bus_field_flop_write, ADR-0040 A1 G1). Neither touches the drive's compare at am_bus.c:176 ("if (bus->timing->cck == am_drive_next_boundary_cck(bus->drive))") or am_bus_drive_attach / am_bus_drive_sense_bits / am_bus_drive_pins_event (am_bus.c:1021-1078).
  - src/machine/am_chipset.c: R0565's seven corrections (+256 lines), among them A, "the DSKLEN write that starts DMA closes the WORDSYNC gate" (ADR-0031 A3; releases/R0565_Games_Corrections/docs/gate5_freeze.md:16). The sense and pins functions the scratch touched are the same (am_chipset_disk_sense :3650, am_chipset_disk_drive_pins :3690).
  - src/machine/am_machine.c: R0563 and R0565 (+135 lines); the drive's init/reset/attach sites the scratch touched are the same.
  - R0565 G made every non-interlaced field after Kickstart's VPOSW write 313 lines (gate5_freeze.md:16). The 2026-11-16 figures (the ID burst "at field 104", the field-105 Oracle row, the 3,056 differing Workbench fields, the free-memory totals) were taken BEFORE R0563 and R0565 and are not re-measured here. The qualitative results (one ID burst per external line; a non-answering unit is inert; an answering unit is mounted; Workbench shows DF1's volume; the DF0 profile byte-inert on the goldens) do not depend on a field length [INF], but the numbers are 47e73207's and Gate 3 re-measures them at its own commit.
  - A dry run of the scratch patch on today's tree (patch -p1 --dry-run --fuzz=0 < docs/research/osd_drives/scratch/osd_drives_scratch.patch, in the worktree; nothing written): 19 of 20 hunks apply, at offsets (am_chipset.c +205 lines, am_machine.c +12/+93, am_bus.h +23); ONE fails, am_bus.c hunk 3, at the point where R0565 inserted am_bus_field_flop_write just before am_bus_trace_compare (am_bus.c:1080-1090) - a context conflict, not a semantic one. The scratch is not the implementation (it uses environment variables, hashes nothing new, and has no unit argument on the taps); the dry run shows only that the outline still fits the code.

5.2 The outline, item by item, as it stands today (proposed; Gate 1 writes the specification).
  M1 am_machine_t gains three am_drive_t (about 12,856 B each; +38,608 B for three, measured at 47e73207) beside `drive` (include/aminds/am_machine.h:125), with R0541's placement rule respected (am_machine.h:137, :178-179: "drive, PADDING TO 128, Denise" - the _Static_assert that Denise starts on a 128-byte boundary after the drive; three more drives move Denise's offset, which the assert re-checks).
  M2 Each drive tests its own select bit (PB3..PB6) wherever am_drive.c tests SEL0* today (motor latch :799-830, step, the boundary's work gate :942-952, the run end on deselect :869-872); a per-unit pin constant replaces AM_DRIVE_PIN_SEL0 as a field set at attach (am_drive.h:135).
  M3 The standard external unit answers the identification: motor off -> RDY* low (G5) [INF, Gate 2 B-2]; DF0 keeps today's behaviour (C-DK2 unsourced: whether the internal drive answers an ID; Kickstart 1.3 never asks it, 2026-11-16 experiment 2.1).
  M4 am_chipset_disk_drive_pins returns PB4-PB6 too; am_bus_drive_sense_bits returns the AND of every SELECTED unit's answer, $3C with none selected (G4 [INF]); the sense constant's history (am_chipset.c:3636) is annotated.
  M5 The read data and the index: each selected, spinning, loaded unit calls am_chipset_disk_input / am_chipset_disk_index at its own boundary (am_drive.c:575, :592), as DF0 does. With two such units selected at once, both deliver: the model would hand the controller two word streams. No source says what the wire carries then (G4); Kickstart selects one unit at a time in the 2026-11-16 runs [model evidence]. Proposed: a stated convention (C-row), for instance "the lowest-numbered selected unit delivers", with a counter of the cases; Gate 1 to choose, Gate 2 to review.
  M6 The schedule: ONE merged "earliest boundary" word in the bus (the scratch's v2, osd_drives_scratch_v2_on_v1.patch), recomputed only where a schedule can move (after a boundary, after every pins event); the per-colour-clock cost stays one load and one compare (ADR-0061 A1, "the always-paid cost here is ONE LOAD AND ONE COMPARE"). The naive per-unit loop cost +2.8 % host time with nothing attached and is rejected (section 9).
  M7 PBON on SEL3* (G6): with a DF3 attached, CIA-B timer A's PBON can move PB6 with no PRB write, so the pins event must also be raised on that path; ADR-0061 A1's closure table row P7 is amended. With no DF3 it stays irrelevant.
  M8 The machine API takes a unit: insert, eject, writes-quiet, medium identity (include/aminds/am_machine.h:705-718), the medium's write tap and the track-write tap (am_drive.h, am_drive_set_write_tap, "Process-wide, like am_memory's"; ADR-0063 D2(e); ADR-0069 D3). Today's unit-less entries stay as DF0's, so every existing caller and test is unchanged (the ADR-0020 D4 pattern).
  M9 The hashes: ADR-0069's groups that cover the drive (findings: "Hash groups 0 and 5 need the same coverage for every drive") cover each attached unit, and cover NOTHING for an unattached one, so the DF0 profile's hash stream is unchanged byte for byte (proposed; this is what lets the board hash images of today keep their host runs).
  M10 The profile: one member added (section 1), the four PAL objects, am_machine_init_with_profile wiring DF1..DFn; am_machine_init unchanged ("the reference machine", ADR-0020 D4).
  M11 The host exporter (tools/refexport/refexport.c, shared by the Reference build and the new machine's build): a profile argument for the new machine's build only; the script's "disk insert" event (refexport.c:277-286) gains a unit, DF0 when absent, so every existing script and golden reads as today; the Reference build refuses a unit other than DF0.
  M12 The Frozen Reference (reference/) is not touched, and its exporter path stays byte-identical in output.

5.3 ADR clauses touched (the 2026-11-16 list, re-checked against the ADRs at 2b1a3c27).
  - ADR-0020: D2's "Today the controlled set is the video standard alone" (:78), D3's "two profiles ship" (:80), §15.2's table rows "storage devices" and "peripheral configuration" (:128-129). An amendment (A1).
  - ADR-0055: D1 and its option (iii) "Out of scope" (the configuration, RATIFIED 2026-09-10: "DF0 present and empty, no external drives"); the register row "D1's configuration ... Francesco adding a drive" (its trigger fires). Amendment A2 (A1 exists).
  - ADR-0061: D3.1 (wire the internal drive), D3.4-D3.6, D4.4, D6 (the three entries), A1's closure row P7, the "Future implications" line on DF1-DF3. Amendment A3 (A1, A2 exist).
  - ADR-0069 (the hash groups, D3, D4) and ADR-0063 D2(e) (the medium's write tap): amendments; their letters at Gate 1.
  - ADR-0031 (disk DMA): only if M5's convention lands in the controller rather than in the bus; else untouched.
  - P2's and P3's, listed so nothing is missed. P2's: ADR-0059 D6 ("/aminds/disks/ ... spelled once") and D4's call list (a configuration read); ADR-0070 (the board hash: the record names the profile; the "disk insert" grammar has no drive number); ADR-0071 (the swap: D3, D6, D11 per drive; the new rule that one image is never in two drives). P3's: ADR-0086 (D3.2 keys, D3.3 rows, D3.4 the view, D7 the swap and the drive word, D8): Amendment A3.
  A new ADR is proposed for the decision itself, ADR-0091 "External drives as machine profiles" (ADR-0090 is R0568's, RATIFIED 2026-11-23; revision 1 of this record said ADR-0090 with "docs/adr/ ends at 0089", true only on main at 2b1a3c27, which did not yet carry R0568's number. Fixed, not worked around.), carrying P-a..P-d, the profile objects, the Oracle rule and the amendment list, as ADR-0086 did for the Disk Menu.

======================================================================
6. THE PROFILE MECHANISM ON THE BOARD (P2's; researched now because P-b fixes it)
======================================================================

6.1 Where the configuration can live (candidates).
  C1 A small text file in the project's own folder on the card, for example /aminds/drives.txt (name Gate 1's), one line naming the number of external drives ("external 1", or "df1 df2"), read once at boot. Absent, empty or malformed -> the DF0-only profile and a printed line, never a halt. The read uses only calls ADR-0059 D4 already lists (f_open with FA_READ, f_read, f_close; docs/adr/0059-sd-storage-path.md:281-286) at the boot's stop point, before any colour clock (D3, :172-175); D6 (:413-416) is amended to spell a second path. The parser is a portable HAL unit with host tests.
  C2 The Raspberry Pi firmware's config.txt (src/hal/rpi4/config.txt): rejected as proposed. It is the firmware's file; how the firmware treats a key it does not know is not in any source read; and Aminds would parse a file whose grammar it does not own.
  C3 The presence of directories (/aminds/df1/ ...): no parser, but it says less (no future keys), and an empty directory left by mistake connects a drive.
  C4 A build option: not "on the card" (P-b), so not a candidate; it remains what hash and research images may use.
  Proposed: C1. Question B1 for the name and the grammar; question B2 for whether the file may also name a power-on diskette per drive (section 6.3).

6.2 A finding: the card is read today AFTER the machine is composed.
  - The board composes the machine at src/hal/rpi4/main.c:3605 (am_machine_init(&g_machine)). *(DATED CORRECTION 2026-11-25, ADR-0092 D12.1, RATIFIED 2026-11-24: the Kickstart stage's machine is composed at src/hal/rpi4/guest.c:858, inside guest_run_kickstart; main.c:3605 is the boot self-test, shut down at :3706 (R0571 Gate 0 section 1). Fixed, not worked around.)*
  - The card is first touched in ks_on_start (main.c:2382-2385, "THE LOAD STOP, before the prime"), which calls ks_storage_load (main.c:1990), where the SD controller is initialised (main.c:2049) and the catalogue walked (main.c:2095).
  - A profile is fixed at composition (ADR-0020 D1, D5). So a profile chosen from the card needs the card read before am_machine_init: either the SD bring-up and the configuration read move ahead of the composition, or the machine is composed with the four slots and the externals are attached later, which ADR-0020 D1 does not allow (the profile pointer cannot change after init) and ADR-0015 D8 calls wiring "set once at init".
  - Proposed: move the SD bring-up and the configuration read ahead of the composition, inside the same stop (no colour clock has run), keep the catalogue walk and the DF0 load where they are. It is a boot-order change in main.c, P2's, to be specified at P2's Gate 1 and checked against ADR-0059 D3 and ADR-0084's initialisation order (the mailbox is core 0's until core 2 takes it; the SD's clock query is a mailbox call, main.c:1735-1739).

6.3 The default and what DF1-DF3 hold at power-on.
  - Default (P-b): no file -> the DF0-only profile, which is today's object (am_machine_profile_a500_pal, its new member 0); the shipped image then composes today's machine (the same drives, the same wiring; its output proved equal by section 8.1, not by cmp).
  - With a file connecting DF1-DFn: the drives are connected and EMPTY at power-on; the menu inserts into them (P3). Kickstart 1.3 mounts an empty standard drive, polls it and steps it to test its change latch (2026-11-16 experiment 2.2, 47e73207), and it costs about 19.1 KB of chip RAM and 4 KB of other RAM per mounted drive (experiment 2.4; Workbench 1.3's free memory 887,200 -> 864,056 bytes with one). This is the real A500's behaviour as far as the ROM on the model shows it; he will see less free memory with drives connected [model evidence].
  - A power-on diskette per drive (question B2): useful for the board's DF1 determinism row, because the board-hash images refuse a swap (ADR-0070 D1; ADR-0086 D8.3), so in a hash image DF1 can hold a diskette only if it is there at power-on.
  - Changing the file takes a reboot (the profile is fixed for the machine's life). The real hardware's "connect a drive with the power on" is not proposed and not sourced.

======================================================================
7. THE MENU'S TABS AND THE ICON (P3's, with T4-T5 P2's; outline so the milestone's scope is honest)
======================================================================

Read at 2b1a3c27: src/hal/rpi4/am_disk_menu.h, src/hal/rpi4/main.c ks_menu_step (:3181-3272), ADR-0086 D2-D8 and A1, A2.
  T1 F1-F4 are free inside the menu: while it is open "No key event reaches the queue" (ADR-0086 D2.5) and "Every other key is ignored by the menu and still withheld from the guest" (D3.2). They arrive as Amiga raw codes 0x50-0x53 (src/hal/usbhid/am_keymap.c:50-51). So F1-F4 need no new packet, no firmware change and no change to the input filter: only the menu unit's key decode (D3.2) and its keys table (am_disk_menu.h:62-68) grow. With the menu closed they reach the guest as today.
  T2 The title row (D3.3) becomes the tab row: four tabs "F1 DF0", "F2 DF1", "F3 DF2", "F4 DF3", each with its icon cell; the selected tab inverse. The drive row, the list, the status row and the help row serve the selected tab's drive. A tab whose drive is not in the profile reads "not connected" in its drive row, and Return does nothing there (P-b). The language: the menu's texts are English today ("DF0: empty", "not in the catalogue"); he wrote "non collegato"; question I4.
  T3 The view (am_dm_view_t, am_disk_menu.h:99) and the request carry a drive number; the drive word becomes one per drive (g_df0_drive, main.c:1834, ADR-0086 D7.6); the catalogue's `current` becomes one per drive (am_disk_select.h:82). The owner-tag discipline (D3.4, check_component_observation.sh) is kept: every new member one tag.
  T4 The swap per drive (ADR-0071): the 100-field interval and its refusal per drive; a new rule: an image already in one drive cannot be inserted in another (two writers of one card file); the menu shows such an entry as "in DFn" and Return on it is a refusal with its own status text. Whether two drives may swap at once, or one swap at a time machine-wide, is question I5.
  T5 The disk-image I/O per drive (am_disk_io, include/aminds/am_disk_io.h:85-93): a mirror of 901,120 B per drive and its counters; about 2.7 MB per drive in all (findings, "HAL"), 8.1 MB for three against a .bss of 10,248,224 B today (R0565 gate5_freeze.md:26). The write-back to the card per drive under ADR-0059 A2's rule; the stop it takes is per drive.
  T6 The icon: one 8x8 cell (or two) drawn by the project under ADR-0086 D5.3's provenance procedure (drawn in am_menu_font.txt's form, generated, compared against the installed fonts, approved by him on his screen). The cell must not collide with a name's bytes: the renderer today maps every byte outside 0x20..0x7E to the substitute glyph (D5.1; AM_DM_CELL_CUT 0x7F, am_disk_menu.h:164-167), so the icon needs a code the catalogue can never hand it, or a separate cell attribute. Gate 1's choice [whether FAT long names can carry bytes below 0x20 was not checked here: open item for Gate 1].
  T7 The render: the panel already composes its 16 rows each field while open and draws only the rows that changed (am_fb_panel_set_row / am_fb_panel_render, am_fb_rpi4.h:547-555; ADR-0086 D4.6). A toggle of an icon redraws the tab row in the back buffer, and the other buffer's copy at the next change. Computed from D4.6's own figures (whole panel 170-187 us at the measured draw rate, 340-375 us with the assumed x2): one text row about 10.6-11.7 us, 21-23 us with the x2; with K = 4 that is at most one row every 4 fields per buffer. Computed, not measured.
  T8 The Ctrl + Left-Amiga + Left-Alt gesture stays DF0's (proposed), as today.

======================================================================
8. THE ORACLE CONSEQUENCE, AND THE BYTE-IDENTITY OF THE DEFAULT IMAGES
======================================================================

8.1 The DF0 profile's output (the Oracle's object).
  - 2026-11-16, at 47e73207: the patched machine with nothing attached reproduced all three goldens' F lines exactly (workbench_13 6,000 fields, state_of_the_art 12,800, capricorn_one 12,000), and so did the v2 merged compare (docs/research/osd_drives/experiment_results.txt, sections 1 and 4; scratch/logs/v2_correctness.txt). That is evidence of the outline, at an older commit, on a scratch.
  - What must be PROVED at Gate 3, at the release's own commit: (i) the host Oracle on the three titles at epsilon = 0 with the DF0 profile, against today's goldens (regenerated at R0565, golden/ commit 33757fb1); (ii) the per-cycle bus trace of the DF0 profile equal to the pre-change machine's, as Manifest §4.4's v2.1 note asks of a release that reorders the bus process's internal work (ADR-0064 D5), since the merged compare is such a reordering; (iii) the board-hash host runs of the DF0 profile unchanged (M9).

8.2 The images. Two ways, his choice (question M1):
  (a) The machine always carries the four slots; the DF0 profile is proved by 8.1. The default images CHANGE at P1 (the struct, the bus's compare, the code): not byte-identical, so rule L on Spooky Town must be read on the board in the release that ships it, and the claim "the shipped image's behaviour is unchanged" rests on 8.1, not on cmp.
  (b) The change sits behind a build option, off by default (in src/machine like AM_CORES, the precedent of R0541: "the cores schedule built behind AM_CORES (default images byte-identical)", CLAUDE.md item 1), until the release that switches it on in the shipped image (P3; P2's board images under test build it on). Until then the default images are cmp-identical to 2b1a3c27's (provable at Gate 3 by building both and comparing, as R0567 did: "the default images cmp-identical at B and R", git log 2b1a3c27). The host builds the option ON for its tests and its Oracle runs. Cost: two shapes of the bus's drive compare for one or two releases, and #ifdef in am_bus.c, am_drive.c, am_machine.c, am_chipset.c.
  Either way, once the shipped image carries the capability (P3), it is not byte-identical to today's: P-b's "the shipped image stays as today" can only mean "the same machine, the same free memory, the same Oracle verdict when no drive is configured", shown by 8.1 and by the board rows of section 13, not by cmp. This is stated plainly so the claim is not over-read.

8.3 The DF1-DF3 profiles.
  - They fail the Oracle against the Reference by construction (2026-11-16: Workbench 1.3 3,056 frame fields differ, the demos one row of field 105; experiment 3) and are not run against it (P-a).
  - What checks them: host tests of each AHRM fact (G1-G7) on the drive and the bus; Kickstart 1.3 on the model (one ID burst per line, a non-answering unit inert, a standard unit mounted, Workbench's volume icon for a diskette in DF1, the free memory); determinism (two host runs equal at every barrier, §4.4); the board against the host (ADR-0070's hash stream with the DF1 profile, P2's sitting).

======================================================================
9. COSTS
======================================================================

  - Bus process, host (2026-11-16, 47e73207, refexport single thread, State of the Art 3,000 fields, three runs each; experiment_results.txt section 4): base 16,906 ms; per-unit compare loop, none attached +2.8 %; ONE merged compare, none attached +0.3 %; merged compare, DF1-DF3 attached and idle -0.1 %. Host figures; THE BOARD WAS NOT MEASURED. *(Revision 2, Gate 2 N-4: these are [HOST-T], wall-time measurements of a scratch build, not [MODEL] evidence; the base runs spread 16,886-16,933 ms (0.28 %), so the merged compare's +0.3 % lies within the base's own spread and reads as "not measurable", not as a cost.)*
  - Rule L on Spooky Town (core 0): its last reading, R0565 boot 3, held in all 79 windows, worst t = 110 at -2,385 us against the -5,000 us bound (releases/R0565_Games_Corrections/docs/gate5_freeze.md:23). If the host's +0.3 % carried over to core 0's whole field (19,967 us) it would be about 60 us a field [arithmetic on an unproven host-to-board transfer]; the board reads it (section 13, boot 1).
  - Machine memory: +38,608 B in am_machine_t (three drives, measured 47e73207), +24 B in am_bus_t (pointers; the merged word adds 8).
  - Board memory (P2): about 2.7 MB per external drive (medium, mirror, card image), 8.1 MB for three; .bss today 10,248,224 B (R0565 gate5_freeze.md:26) on a 1 GB board.
  - Guest memory: only with drives connected, about 23 KB per mounted drive (6.3).
  - The menu (P3): with the menu closed, zero (P-d); open, one row render per icon toggle (7, T7).

======================================================================
10. RISKS
======================================================================

  K1 Rule L on Spooky Town with the merged compare: unmeasured on the board; the margin is 2,615 us at the worst window. If it fails, the release returns to Gate 1 (the precedent of R0563's D-A3.8 and R0565's D-A3.1: a code layout difference GCC produces can move rule L more than the arithmetic says).
  K2 GCC layout of the per-colour-clock function (enter_one_cck): R0559's F1 and R0563's D-A3.8 show that a small change near the hot loop can change its generated code. Gate 3 diffs the object code of the hot function against the pre-change build (ADR-0086 D4.6's T-ID precedent).
  K3 Two units selected at once (M5): no source; a convention. A title that does it would see the convention, not the hardware.
  K4 The figures of 2026-11-16 predate R0563 and R0565; a number may move (5.1). Gate 3 re-measures.
  K5 The boot-order change (6.2) touches the board's initialisation, the most fragile code on the board (SD, mailbox, cores release). P2's Gate 1 specifies it; a board boot proves it.
  K6 Two writers: one ADF in two drives would corrupt the card file; the rule T4 prevents it in the HAL; a host test pins it.
  K7 The guest's free memory falls by about 23 KB per connected drive: a title that needs every byte could fail with drives connected. That is also the real machine's behaviour [model evidence]; the default is DF0 only.
  K8 The write blink can be read as a hardware claim; it is declared an addition (P-c) in the ADR and, if he wishes, in the menu's help row.

======================================================================
11. REGISTER ROWS (proposed; owners and triggers his to confirm)
======================================================================

  R-XD-PROFILE  (new) DF1-DF3 are validated by host tests against the AHRM, Kickstart on the model, determinism and the board against the host, not by the Oracle against the Reference (P-a; §4.3 :696 has no criterion for a profile the Reference cannot run). Owner: Francesco. Trigger: a Manifest revision, or a Reference-extension ruling (2026-11-16 option C).
  R-XD-TWOSEL   (new) two units selected at once: the wire's value is an [INF] AND for the sense lines and a convention for DKRD/INDEX (M5). Owner: the milestone. Trigger: a title that selects two drives, or a source.
  R-XD-PBON     (new, Gate 2 attempt 1, his D-PBON (b), 2026-11-24) a SEL3* edge made by CIA-B timer A alone (PBON) is not a drive event, by convention; DF3 reads its select live at its boundaries. Owner: Francesco. Trigger: the saturating counter pbon_sel3 non-zero on a run, or a source showing software that drives SEL3* with PBON; it reopens option (a), designed (ADR-0091 Alternatives; spec Annex A). Declared consequences, restated at Gate 2 attempt 2 (B2-2): DF3's motor latch on a timer-made SEL3* fall is late (latched at the next PRB/DDRB write, on MTRXD* as it is then, only if the select stored at the last event is high and the live select low then) or otherwise lost (a fall pending at a RESET; a fall following a timer-made rise) (mechanical check N3-3); a timer-made rise during a write ends DF3's run at DF3's next word boundary (the bus passes live_sel = 0 and the drive calls end_run there; C3-1), so no run carries a gap. The evidence (no PBON in the four runs) holds IN THOSE RUNS: DF0 only, no input (N2-5).
  R-XD-LIGHT    (new) the drive light follows the motor (node018F) and the LATCHED state per drive [INF]; the A500 case's LED wiring and the light's colour are unsourced (3.3). Owner: Francesco. Trigger: an admitted source on the A500 case.
  R-XD-BLINK    (new) the write blink is an Aminds addition, not hardware (P-c). Owner: Francesco. Trigger: his word.
  R-XD-NUMBERS  (new) the 2026-11-16 figures (field 104, the Oracle rows, free memory, host cost) are 47e73207's; Gate 3 re-measures at its commit (5.1). Owner: R0570. Trigger: R0570's Gate 3; closes there.
  R-XD-BOOTORDER (new) the card is read after the machine is composed today (6.2). Owner: P2. Trigger: P2's Gate 1.
  R-XD-525      (new) 5.25-inch ($5555 5555) and other non-standard external units need the identification shift register (G5); out of scope. Owner: Francesco. Trigger: his word.
  R-XD-HOTPLUG  (new) connecting a drive while the machine runs is not modelled; the configuration takes a reboot (6.3). Owner: Francesco. Trigger: his word.
  R-XD-PERSIST  (new) the write-back stop per drive (ADR-0059 A2) with up to four drives written: its frequency and cost on the board are unmeasured (T5). Owner: P2. Trigger: a sitting row that writes to two drives.
  Rows read and carried: R-DM-DRIVES (SIMD_PATHS_MILESTONE_STATE.md:309) closes into the milestone when it opens; R-DM-WPROT (:310, write protect per diskette) stays where it is, unaffected; C-DK2 (ADR-0055, whether the internal drive answers an ID) stays unsourced and moot for Kickstart 1.3; C-DM14 (am_drive.c:708, the "write-protect flip-flops" at reset, not modelled) extends to the externals by node01AA's DRESB- sentence ("External disk drives should respond to DRESB- by shutting off their motor flip-flops and write protecting themselves"): the motor part is modelled, the write-protect part is not, as for DF0; whether DRESB clears an external change latch stays a source gap (findings, "Source gaps").

======================================================================
12. GENUINELY NEW ARCHITECTURE? (the Gate Model Policy decision, rule 13)
======================================================================

  - P1 (R0570): YES, in the rule's sense. It adds machine state (three drive instances, the selects PB4-PB6, the sense AND, the identification answer), a new element carried by the profile (ADR-0020's first since its ratification), a change of the bus process's per-colour-clock schedule (the merged compare), and new taps' arguments. It is a singleton release (rule 3). Proposed: Gates 2 and 3 on Opus (rule 13), Gates 0, 1, 5 on Sonnet; Gate 2 a blind review, as ADR-0086's and ADR-0089's were.
  - P2: the board's per-drive HAL and the configuration read before composition (6.2): extends established patterns (ADR-0071, ADR-0059), but the boot-order change touches initialisation. Proposed: its own Gate 0 decides; the default is Sonnet, Opus if that Gate 0 finds the boot order to be new architecture.
  - P3: the menu's tabs and lights (ADR-0086 A3): an established pattern; Sonnet unless its own Gate 0 finds otherwise.
  - The decision is his to confirm (question M2).

======================================================================
13. PROOF, AND THE BOARD (his rule: "dobbiamo ridurre al minimo e all'essenziale i run sulla board")
======================================================================

What the host proves (R0570, Gate 3; no sitting):
  - the host Oracle at epsilon = 0 on the three titles with the DF0 profile; the per-cycle bus trace equal; the board-hash host runs unchanged (8.1);
  - with option (b), the default images cmp-identical to 2b1a3c27's (8.2);
  - each G-fact as a host test on the drive and the bus: the selects, the per-unit latch, the sense AND, the ID answer, the absent unit, PBON on SEL3*;
  - Kickstart 1.3 on the model with each profile: the burst, the mount, the polling, the free memory, a DF1 volume for a diskette (counts and hashes only, no pixel, no ROM or ADF byte, as 2026-11-16 did);
  - determinism: two host runs with the DF1-DF3 profile equal at every barrier.

What only the board can say (P3's one sitting, the milestone's only one, his R5 a; a table of kernel / log / outcome will lead the run sheet, his rule):
  boot 1  the candidate shipped image, no configuration file, Spooky Town: rule L in every window, menu closed and opened once (the merged compare's cost, K1).
  boot 2  the board-hash image, DF0 profile, Workbench 1.3: the board Oracle PASS (the DF0 profile unchanged on the board).
  boot 3  the same kernel as boot 1, the configuration file connecting DF1, Workbench 1.3: his eyes - tab F2 shows DF1, F3-F4 "not connected"; a diskette inserted into DF1 from the menu; Workbench shows its volume; the F2 icon lit while DF1 spins and off after; a write to DF1 (a copy onto a disposable ADF of his choice) blinks it; the card file updated.
  boot 4  a board-hash image with the DF1 profile (an empty DF1, or a power-on diskette if B2 allows): the board against the host, the only check P-a gives DF1.
  All four boots stand: his R5 a chose the four-boot acceptance (S1 settled).

======================================================================
14. QUESTIONS FOR HIM (neutral; each option with its reason and its cost)
======================================================================

GATE 2 ATTEMPT 1 (2026-11-24, BLOCKED; docs/gate2/blind_review_1.md, response docs/gate2/response_1.md): one new question for him, D-PBON (PBON's path to SEL3*, ADR-0091 D4.6), asked in Italian in docs/gate2/domande.md. His R6 a ("fino a tre, DF1-DF3") made a DF3 real, and with it the route; it did not choose one. ANSWERED 2026-11-24, as received: "b: convenzione dichiarata (Recommended)" (docs/gate2/risposte.md): a declared convention with a trigger (register row R-XD-PBON); option (a), the PB6 watch, kept as designed under ADR-0091's Alternatives.

The milestone-level questions R1-R6 are ANSWERED (docs/roadmap/risposte_roadmap.md); the Roadmap's one open question is his approval of the v2.4 text. G1 bears on that text: answered (b), three places of it change (the delta draft's section "G1 and this text").

The questions below now sit with their owner release:
  - R0570 (P1), to be put to him now: G1, M1, M2, M3, M4;
  - P2, put at P2's Gate 0: B1, B2 (kept here, researched now);
  - P3, put at P3's Gate 0: I1-I5 (kept here, researched now); S1 is settled by his R5 a (the four boots).

--- R0570 (P1) ---

ANSWERED 2026-11-24 (dated note; docs/roadmap/risposte_roadmap.md, "ADDED 2026-11-24"), his selections as received:
  G1 -> "a: nessuna modifica (Recommended)"         : no Manifest change; the DF1-DF3 criterion lives in Roadmap v2.4 §9B and ADR-0091.
  M1 -> "b: dietro un'opzione spenta (Recommended)"  : the machine change behind a build option off by default until P3; default images cmp-identical through P1 and P2.
  M3 -> "a: solo PAL, quattro (Recommended)"         : four PAL profile objects (DF0, +DF1, +DF1-DF2, +DF1-DF3).
  M4 -> "a: una convenzione dichiarata (Recommended)": the lowest-numbered selected drive delivers read data and index; the sense lines are the AND; a counter records the cases.
  M2 was not put to him: the coordinating session decided Opus at Gates 2 and 3 under rule 13 (new machine state). The session's decision, not his.
  Roadmap v2.4 APPROVED the same day: "a: approvo (Recommended)".
The options below are kept as put, for the record.


G1  The Manifest and the profiles the Reference cannot run (section 1, point 5).
    a) No Manifest change; the Roadmap v2.4 text and ADR-0090 state that DF1-DF3 are checked by host tests, Kickstart on the model, determinism and board-against-host, not by the Oracle. Reason: §2.4 and §15.2 already provide for the profile; §17.8 binds the acceptance set, which stays on DF0. Cost: the weaker claim lives in an ADR and a non-normative Roadmap, so the next profile (memory, for instance) argues it again. *(2026-11-24, Gate 2 N2-8: this option is kept as it was put; the sheet he read said ADR-0090, which is R0570's ADR renumbered ADR-0091 since (ADR-0090 is R0568's). Revision 2 had changed the number inside the quoted option; restored. Fixed, not worked around.)*
    b) A Manifest amendment (§4.3 and §17.8) stating how a profile without a Reference run is validated. Reason: the rule becomes constitutional for every later profile. Cost: a Manifest revision with its blind review and ratification before R0570's Gate 1.

M1  How the machine change enters (section 8.2).
    a) The machine always carries the four slots; the DF0 profile proved by the host Oracle, the bus trace and the board rows. Reason: one code shape, no #ifdef in the machine. Cost: the default images change at P1, so rule L must be read on the board before P1 ships, or P1 is merged unshipped.
    b) Behind a build option, off by default until P3 switches it on in the shipped image. Reason: the default images stay cmp-identical through P1 and P2, as R0541 (AM_CORES) and Native USB (U8) did; the one sitting at P3 reads everything. Cost: two shapes of the drive's compare in src/machine for a while, and the option's own structure checks.

M2  The model for P1 (section 12).
    a) Opus at Gates 2 and 3 of P1, by rule 13 (new machine state, a schedule change in the bus process). Reason: the rule's own trigger. Cost: model time.
    b) Sonnet throughout, the escalation left to a Gate 4 finding. Reason: the outline was prototyped on 2026-11-16. Cost: the prototype hashed nothing new, had no unit argument and no PBON path; those are the parts not yet tried.

M3  Which profile objects ship.
    a) PAL only: DF0, DF0+DF1, DF0+DF1-DF2, DF0+DF1-DF3. Reason: the board is PAL; the host's NTSC profile stays DF0-only. Cost: an NTSC machine with drives would need another release.
    b) PAL and NTSC, eight objects. Reason: symmetry with ADR-0020 D3's two standards. Cost: four objects no board image uses, each needing a test.

M4  Two drives selected at once (M5).
    a) A convention: the lowest-numbered selected unit delivers read data and index; the sense lines are the AND; a counter records how often it happens. Reason: deterministic, simple, and observable. Cost: a convention, not hardware; register row R-XD-TWOSEL.
    b) Every selected unit delivers and the controller sees the AND of the streams. Reason: closer to an open-collector wire [INF]. Cost: more work per boundary, still unsourced, and a stream no software can use.

--- P2 (asked at P2's Gate 0) ---

B1  Where the configuration lives (section 6.1).
    a) A text file in the project's folder, for example /aminds/drives.txt, read once at boot. Reason: Aminds owns its grammar; only calls ADR-0059 already lists. Cost: a parser and a second spelled path (ADR-0059 D6).
    b) Directories as markers (/aminds/df1/ ...). Reason: no parser. Cost: says only "connected", nothing more later; an empty directory left by mistake connects a drive.
    c) The Pi firmware's config.txt. Reason: one file for everything. Cost: Aminds parses a file it does not own; how the firmware treats unknown keys is unsourced.

B2  Whether the configuration may also name a power-on diskette per drive.
    a) No: DF1-DF3 start empty; the menu fills them. Reason: the smallest change. Cost: the board-hash row for DF1 runs with an empty DF1 (the polling and stepping only, no reads).
    b) Yes: a name per drive, looked up in the catalogue. Reason: the DF1 board-hash row then exercises reads and a mount; Workbench boots with DF1 already in. Cost: a lookup at boot and its refusals; the same-image rule (T4) applied at boot too.

--- P3 (asked at P3's Gate 0) ---

S1  The board rows for DF1 (section 13). SETTLED by his R5 a ("a: sì, come proposto (Recommended)": the four-boot acceptance in one sitting), i.e. option (a) below; kept for the record, not to be put again.
    a) Boots 3 and 4 both: his eyes on the tabs and the icon, and the board-hash row for DF1. Reason: the eyes row is the request itself; the hash row is the only check P-a gives DF1. Cost: four boots in the sitting.
    b) Boot 4 only, the eyes row read on the host's frame dumps. Reason: one boot less. Cost: the icon, the blink and the swap into DF1 are never seen on his screen before the freeze.

I1  The keys: F1-F4 select the tab; arrows, Return, Esc, F12 as today.
    a) Yes. Reason: his request. Cost: none.
    b) Also Tab / Shift-Tab to cycle. Reason: one key for all. Cost: one more key to teach; Tab is a key some guests use, withheld anyway while the menu is open.

I2  The blink's rhythm (section 4.3).
    a) Half-period 4 fields (about 6 toggles a second), held 8 fields after the last written word. Reason: one track's write shows at least two toggles [arithmetic on an INF]. Cost: a row render every 4 fields while writing (T7).
    b) Half-period 8 fields, held 16. Reason: calmer, half the renders. Cost: a short write shows fewer toggles.

I3  Whether the help row says the blink is not hardware.
    a) No; the ADR says it. Reason: the panel stays clean. Cost: the declaration is only in the documents.
    b) Yes, a short legend. Reason: the addition is declared where it is seen. Cost: the help row's cells.

I4  The tab text for an unconnected drive.
    a) English, "not connected", like the menu's other texts. Reason: one language in the panel. Cost: none.
    b) Italian, "non collegato", his word. Reason: his request's wording. Cost: two languages on one panel, or a translation of every text.

I5  Swaps across drives (T4).
    a) One swap at a time, machine-wide: a request into any drive is refused while another drive's interval runs. Reason: one am_disk_swap, the smallest change to ADR-0071. Cost: changing two diskettes takes two intervals one after the other (about 2 s each, 100 fields).
    b) One swap per drive, concurrently. Reason: closer to two hands. Cost: four swap units and their refusals, more tests.

======================================================================
15. NOT DONE, AND CLAIMS NOT SOURCED
======================================================================

  - No host experiment was run (the timing lock was held by the Mac's verify). Every host number is 47e73207's (2026-11-16) and predates R0563 and R0565 (R-XD-NUMBERS).
  - No release document (RXXXX_ShortName.md) is written: the Roadmap revision and the release's opening are his first. The release's short name "External_Drives_Profile" is a proposal.
  - Unsourced, stated: the A500 case's LED wiring and the light's colour (3.3); the light following the LATCHED state per external drive [INF] (3.2); two units selected at once (G4, M5); whether DRESB clears an external change latch; what an ID stream does after bit 32 (moot for $FFFF FFFF); the real polling rate (the model's only); that a user cannot connect DF2 without DF1 [INF from node0110]; that trackdisk's write lasts at least a revolution [INF]; whether FAT long names can hold bytes below 0x20 (T6, not checked).
  - WinUAE and vAmiga were not consulted (sources_r0570.md section 3).
